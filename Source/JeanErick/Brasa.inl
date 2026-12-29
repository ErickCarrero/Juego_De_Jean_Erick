// Brasa, el horno que camina (PROVISIONAL). Lo incluye KitFilo.cpp despues de Giro.inl. Concepto y teclas: Docs/Brasa.md.
// En la patrulla online el anfitrion decide dano, bloqueos, Calor y esperas, y los cuenta en AExploradorVeta::Brasa. El invitado
// que juega a Brasa adelanta sus gestos y sus tramos; al companero le llegan avisos cortos (Emitir y VerTrazos).
struct FEstadoBrasa
{
	/** Pieza de fuego: crece de Desde a Hasta y se consume. */
	struct FFuego
	{
		TWeakObjectPtr<UStaticMeshComponent> Pieza;
		TStrongObjectPtr<UMaterialInstanceDynamic> Mat;
		FVector P=FVector::ZeroVector;
		FQuat Giro=FQuat::Identity;
		FVector Desde=FVector::OneVector, Hasta=FVector::OneVector;
		float Edad=0, Vida=0;
	};
	/** Escoria en vuelo. Cada equipo mueve la suya; solo hace dano la del anfitrion. */
	struct FRoca
	{
		TWeakObjectPtr<UStaticMeshComponent> Pieza;
		FVector P=FVector::ZeroVector, V=FVector::ZeroVector;
		float Vida=0, Fuerza=1, Estela=0;
	};
	enum EMalla { Llama, Aro, Grietas, Roca, NumMallas };
	/** Lo que se cuenta al companero. Viaja en FTrazoVado. */
	enum class ETrazo : uint8 { Gesto, Sonido, Estalla, Roca, Bloqueo, Desafio, Escudo, Corta };

	UKitFilo* K=nullptr;
	/** Punteria y consultas del mundo: las mismas de Vado, que solo dependen del kit. */
	FEstadoVado Util;
	FFuego Fuegos[36];
	FRoca Rocas[4];
	TStrongObjectPtr<UStaticMesh> Mallas[NumMallas];
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Pintura;
	TWeakObjectPtr<USkeletalMeshComponent> EnBrazo;
	TWeakObjectPtr<UStaticMeshComponent> Plantada;
	TMap<FName,TStrongObjectPtr<UAnimSequence>> Clips;
	// Calor.
	float Calor=0, SinPelea=0, RestaBlanco=0, RestaFrio=0;
	float CalorVisto=-1, BlancoVisto=0;
	bool Aviso=false;
	// Punos.
	int32 Paso=0;
	float Ventana=0, FinPuno=0, FinEntero=0;
	bool Pedido=false, Serie=false;
	// Puerta en el brazo.
	bool Guarda=false, Tapa=false;
	float RetomaGuardia=0;
	// Puerta plantada.
	bool EnSuelo=false;
	FVector Lugar=FVector::ZeroVector;
	float Yaw=0, RestaPuerta=0;
	// Embestida.
	bool Embiste=false, Choco=false;
	float TiempoEmbiste=0, Parado=0;
	/** Cuadros seguidos en que alguien que lleva delante ya no avanza. */
	int32 Trabado=0;
	TMap<TWeakObjectPtr<AEnemigoJE>,FVector> Sitios;
	FVector Rumbo=FVector::ForwardVector, PuntoEmbiste=FVector::ZeroVector;
	TArray<TWeakObjectPtr<AEnemigoJE>> Tocados, Lleva, Atraviesa;
	// Martillazo.
	bool Cae=false;
	float TiempoCae=0, VelCaida=0;
	bool Callado=false;
	float ProximaChispa=0;

	UWorld* Mundo() const { return K->GetWorld(); }
	ACharacter* Yo() const { return K->Personaje(); }
	FVector Pecho() const { return Yo()->GetActorLocation()+FVector(0,0,34); }
	FVector Pie() const { return Yo()->GetActorLocation()-FVector(0,0,Yo()->GetSimpleCollisionHalfHeight()); }
	AExploradorVeta* Red() const { return Util.Red(); }
	bool Manda() const { return Util.Manda(); }
	bool Ocupa() const { return Embiste || Cae; }
	bool Blanco() const { return RestaBlanco>0; }
	bool Entero() const { return Ocupa() || K->Reloj<FinEntero; }
	float Potencia() const { return BrasaJE::Potencia(Calor); }
	/** Lo lee UKitFilo para el tope de velocidad. */
	float Factor() const
	{
		return Blanco() ? .95f : BrasaJE::Paso*(RestaFrio>0 ? .65f : Guarda ? .52f : K->Reloj<FinPuno ? .7f : 1.f);
	}
	/** Mientras protege de frente: con la puerta alzada o detras de ella en la embestida. */
	bool Alzada() const { return (Guarda && !EnSuelo) || Embiste; }

	static const TCHAR* Gesto(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Brasa_Golpe"),TEXT("Brasa_GolpeIzq"),TEXT("Brasa_Remate"),TEXT("Brasa_Bloqueo"),TEXT("Brasa_Embestida"),
			TEXT("Brasa_Escoria"),TEXT("Brasa_Martillo"),TEXT("Brasa_Impacto"),TEXT("Brasa_Plantar"),TEXT("Brasa_Desafio"),TEXT("Brasa_Herida"),TEXT("Brasa_Aterrizar")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	static const TCHAR* Ruido(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Filo_Barrido"),TEXT("Filo_Ligero"),TEXT("Filo_Carga"),TEXT("Filo_Salida"),TEXT("Filo_Picada"),TEXT("Filo_Martillo"),
			TEXT("Eclipse_Descarga"),TEXT("Eclipse_Impulso"),TEXT("Eclipse_Raudal"),TEXT("Archer_Espejo")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	void Emitir(ETrazo Tipo,int32 Cual,const FVector& Donde,const FVector& Hacia=FVector::ForwardVector,float A=0,float B=0,float C=0,AActor* Quien=nullptr) const
	{
		if(!Callado) Util.Emitir(FEstadoVado::ETrazo(Tipo),Cual,Donde,Hacia,A,B,C,Quien);
	}
	void Sonar(const TCHAR* Nombre,const FVector& P,float Volumen) const
	{
		AudioJE::Mundo(Yo(),Nombre,P,Volumen);
		Emitir(ETrazo::Sonido,FEstadoVado::Indice(&Ruido,Nombre),P,FVector::ForwardVector,Volumen);
	}
	bool Tocar(const TCHAR* Nombre,float Velocidad=1.f,float Entrada=.06f,float Salida=.16f)
	{
		if(const uint8 I=FEstadoVado::Indice(&Gesto,Nombre); I<255) Emitir(ETrazo::Gesto,I,FVector::ZeroVector,FVector::ForwardVector,Velocidad,Entrada,Salida);
		auto& Clip=Clips.FindOrAdd(Nombre);
		if(!Clip.IsValid()) Clip.Reset(LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Brasa/%s.%s"),Nombre,Nombre)));
		const bool Bucle=Clip.IsValid() && (Clip->GetFName()==TEXT("Brasa_Guardia") || Clip->GetFName()==TEXT("Brasa_Embestida") || Clip->GetFName()==TEXT("Brasa_Martillo"));
		return K->TocarAnim(Clip.Get(),Velocidad,Entrada,Salida,Bucle ? 1000 : 1);
	}
	void Soltar(float Salida=.14f) const
	{
		if(auto* A=Yo()->GetMesh()->GetAnimInstance()) A->StopSlotAnimation(Salida,TEXT("DefaultSlot"));
	}
	static void Anotar(const TCHAR* Que,float Valor)
	{
#if !UE_BUILD_SHIPPING
		static const bool Prueba=FParse::Param(FCommandLine::Get(),TEXT("BrasaQA")) || FParse::Param(FCommandLine::Get(),TEXT("BrasaRedQA"));
		if(Prueba) UE_LOG(LogTemp,Display,TEXT("BRASA %s valor=%.2f"),Que,Valor);
#endif
	}

	// ---------- Cuerpo y fuego ----------
	bool Preparar()
	{
		Util.K=K;
		if(Fuegos[0].Pieza.IsValid()) return true;
		static const TCHAR* Nombres[]={TEXT("SM_BrasaLlama"),TEXT("SM_BrasaAro"),TEXT("SM_BrasaGrietas"),TEXT("SM_BrasaRoca")};
		for(int32 I=0;I<NumMallas;++I) Mallas[I].Reset(BrasaJE::Malla(Nombres[I]));
		auto* Luz=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Brasa/M_BrasaFuego.M_BrasaFuego"));
		auto* Puerta=BrasaJE::Malla(TEXT("SM_Brasa_Puerta"));
		if(!Yo() || !Luz || !Puerta) return false;
		for(const auto& M:Mallas) if(!M.IsValid()) return false;
		for(auto& F:Fuegos)
		{
			F.Pieza=Util.Nueva(Mallas[Llama].Get());
			F.Mat.Reset(UMaterialInstanceDynamic::Create(Luz,Yo()));
			F.Pieza->SetMaterial(0,F.Mat.Get());
		}
		for(auto& R:Rocas) R.Pieza=Util.Nueva(Mallas[Roca].Get());
		Plantada=Util.Nueva(Puerta);
		Plantada->SetCastShadow(true);
		return true;
	}
	/** Puerta en el brazo y materiales que siguen al Calor. Se llama cuando la malla ya es la de Brasa. */
	void Vestir()
	{
		auto* C=Yo();
		auto* Cuerpo=C->GetMesh();
		if(!EnBrazo.IsValid())
		{
			auto* P=NewObject<USkeletalMeshComponent>(C);
			P->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Personajes/Brasa/SKM_Brasa_Puerta.SKM_Brasa_Puerta")));
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetupAttachment(Cuerpo);
			P->RegisterComponent();
			EnBrazo=P;
		}
		EnBrazo->SetLeaderPoseComponent(Cuerpo);
		EnBrazo->SetVisibility(true);
		Pintura.Reset();
		auto Vivo=[&](UPrimitiveComponent* P)
		{
			for(int32 I=0;I<P->GetNumMaterials();++I) if(auto* M=P->CreateDynamicMaterialInstance(I)) Pintura.Add(M);
		};
		Vivo(Cuerpo);
		Vivo(EnBrazo.Get());
		Vivo(Plantada.Get());
		Calor=RestaBlanco=RestaFrio=0;
		CalorVisto=-1;
	}
	void Encender(EMalla Cual,const FVector& P,const FQuat& Giro,const FVector& Desde,const FVector& Hasta,float Vida)
	{
		FFuego* F=&Fuegos[0];
		for(auto& Otro:Fuegos)
		{
			if(Otro.Vida<=0) { F=&Otro; break; }
			if(Otro.Vida-Otro.Edad<F->Vida-F->Edad) F=&Otro;
		}
		if(!F->Pieza.IsValid()) return;
		F->P=P; F->Giro=Giro; F->Desde=Desde; F->Hasta=Hasta;
		F->Edad=0; F->Vida=Vida;
		F->Pieza->SetStaticMesh(Mallas[Cual].Get());
		F->Pieza->SetMaterial(0,F->Mat.Get());
		F->Mat->SetScalarParameterValue(TEXT("Queda"),1.f);
		F->Mat->SetScalarParameterValue(TEXT("Blanco"),Blanco() ? 1.f : 0.f);
		F->Pieza->SetWorldTransform(FTransform(Giro,P,Desde));
		F->Pieza->SetVisibility(true);
	}
	/** Estallido de fuego en el suelo. Con Marca deja grietas encendidas un momento. */
	void Estallar(const FVector& Suelo,float Radio,bool Marca=true)
	{
		Emitir(ETrazo::Estalla,Marca ? 1 : 0,Suelo,FVector::UpVector,Radio);
		const float R=Radio/50.f;
		const FQuat Vuelta(FVector::UpVector,FMath::FRandRange(0.f,2.f*PI));
		Encender(Aro,Suelo+FVector(0,0,8),Vuelta,FVector(R*.2f,R*.2f,1.3f),FVector(R,R,1.f),.34f);
		if(Marca) Encender(Grietas,Suelo+FVector(0,0,2),Vuelta,FVector(R*.75f,R*.75f,1),FVector(R*.8f,R*.8f,1),1.1f);
		for(int32 I=0;I<7;++I)
		{
			const FVector D=FVector(1,0,0).RotateAngleAxis(360.f/7*I+FMath::FRandRange(-15.f,15.f),FVector::UpVector);
			const float T=FMath::Clamp(Radio/260.f,.5f,1.5f)*FMath::FRandRange(.75f,1.2f);
			Encender(Llama,Suelo+D*Radio*FMath::FRandRange(.25f,.6f),FRotationMatrix::MakeFromZ(FVector::UpVector+D*.6f).ToQuat(),FVector(T*.5f,T*.5f,T*.3f),FVector(T*.9f,T*.9f,T*1.6f),FMath::FRandRange(.26f,.42f));
		}
		AudioJE::Mundo(Yo(),TEXT("Eclipse_Descarga"),Suelo,.55f);
	}
	void Llamarada(const FVector& P,const FVector& Hacia,float Tam,float Vida)
	{
		Encender(Llama,P,FRotationMatrix::MakeFromZ(Hacia).ToQuat(),FVector(Tam*.5f,Tam*.5f,Tam*.35f),FVector(Tam*.8f,Tam*.8f,Tam*1.3f),Vida);
	}
	void Pintar(float Dt)
	{
		for(auto& F:Fuegos)
		{
			if(F.Vida<=0 || !F.Pieza.IsValid()) continue;
			F.Edad+=Dt;
			if(F.Edad>=F.Vida) { F.Vida=0; F.Pieza->SetVisibility(false); continue; }
			const float T=F.Edad/F.Vida;
			F.Pieza->SetWorldTransform(FTransform(F.Giro,F.P,FMath::Lerp(F.Desde,F.Hasta,1.f-FMath::Square(1.f-T))));
			F.Mat->SetScalarParameterValue(TEXT("Queda"),1.f-FMath::Square(T));
		}
		auto* C=Yo();
		auto* Cuerpo=C->GetMesh();
		const float Meta=Blanco() ? 1.f : 0.f;
		BlancoVisto=FMath::FInterpTo(BlancoVisto,Meta,Dt,6.f);
		if(BlancoVisto<.01f && Meta<=0) BlancoVisto=0;
		const float Cv=CalorVisto<0 ? Calor : FMath::FInterpTo(CalorVisto,Calor,Dt,5.f);
		if(!FMath::IsNearlyEqual(Cv,CalorVisto,.05f) || (BlancoVisto>0 && BlancoVisto<.995f) || Meta<=0)
		{
			CalorVisto=Cv;
			for(const auto& M:Pintura) if(M.IsValid())
			{
				M->SetScalarParameterValue(TEXT("Calor"),Cv/BrasaJE::Calor);
				M->SetScalarParameterValue(TEXT("Blanco"),BlancoVisto);
			}
		}
		// Botas y chimeneas: empujan mientras sube. Las chimeneas siguen al Calor.
		const auto* Mov=C->GetCharacterMovement();
		const bool Sube=!K->EstaMuerto() && Mov->IsFalling() && !Cae && C->GetVelocity().Z>220.;
		const auto Morph=[&](const TCHAR* Nombre,float Hasta,float Rapidez){ Cuerpo->SetMorphTarget(Nombre,FMath::FInterpTo(Cuerpo->GetMorphTarget(Nombre),Hasta,Dt,Rapidez)); };
		Morph(TEXT("Chorro"),Sube ? 1.f : 0.f,Sube ? 16.f : 9.f);
		Morph(TEXT("Apagar"),K->EstaMuerto() ? 1.f : Sube || Blanco() ? -.55f : RestaFrio>0 ? 1.f : .75f*(1.f-Calor/BrasaJE::Calor),7.f);
		if((Sube || Embiste || Blanco()) && K->Reloj>=ProximaChispa)
		{
			ProximaChispa=K->Reloj+(Sube || Embiste ? .06f : .11f);
			if(Sube) for(const TCHAR* H:{TEXT("foot_l"),TEXT("foot_r")}) Llamarada(Cuerpo->GetSocketLocation(H)-FVector(0,0,12),-FVector::UpVector,FMath::FRandRange(.3f,.5f),.2f);
			else if(Embiste) Llamarada(Pecho()-Rumbo*40.+FMath::VRand()*30.,-Rumbo+FVector(0,0,.35),FMath::FRandRange(.5f,.8f),.26f);
			else Llamarada(Pecho()+FMath::VRand()*FVector(38,38,60),FVector::UpVector,FMath::FRandRange(.25f,.45f),.3f);
		}
		if(EnBrazo.IsValid() && EnBrazo->IsVisible()==EnSuelo) EnBrazo->SetVisibility(!EnSuelo);
		if(Plantada.IsValid())
		{
			if(EnSuelo) Plantada->SetWorldTransform(FTransform(FRotator(0,Yaw-90.f,0),Lugar+FVector(0,0,BrasaJE::AltoPuerta),FVector(BrasaJE::TamPuerta)));
			if(Plantada->IsVisible()!=EnSuelo) Plantada->SetVisibility(EnSuelo);
		}
	}

	// ---------- Calor ----------
	void Ganar(float Cuanto)
	{
		if(!Manda() || Cuanto<=0) return;
		SinPelea=0;
		if(!Blanco() && RestaFrio<=0) Calor=FMath::Min(BrasaJE::Calor,Calor+Cuanto);
	}
	void Templar(float Dt)
	{
		const auto* R=Red();
		if(R && !Manda())
		{
			const auto& S=R->Brasa;
			Calor=S.Calor;
			RestaBlanco=(S.Estado&2) ? 1.f : 0.f;
			RestaFrio=(S.Estado&8) ? 1.f : 0.f;
			if(Util.Ajeno()) Mostrar((S.Estado&1)!=0);
			const bool Hay=(S.Estado&4)!=0;
			if(Hay && !EnSuelo) { Lugar=S.Puerta; Yaw=S.Yaw; }
			EnSuelo=Hay;
		}
		else
		{
			SinPelea+=Dt;
			if(RestaBlanco>0 && (RestaBlanco-=Dt)<=0) { RestaBlanco=0; Calor=0; RestaFrio=BrasaJE::Frio; Anotar(TEXT("blanco_fin"),RestaFrio); }
			else if(RestaFrio>0) RestaFrio=FMath::Max(0.f,RestaFrio-Dt);
			if(!Blanco() && SinPelea>BrasaJE::EsperaEnfria) Calor=FMath::Max(0.f,Calor-BrasaJE::Enfria*Dt);
		}
		const bool Listo=Calor>=BrasaJE::Calor && !Blanco();
		if(Listo && !Aviso && Yo()->IsLocallyControlled())
		{
			K->Mensaje(TEXT("Rojo blanco listo"),FLinearColor(1.f,.62f,.22f),1.4f);
			AudioJE::Local(Yo(),TEXT("Archer_Lista"),.5f);
		}
		Aviso=Listo;
	}
	void Contar() const
	{
		auto* R=Red();
		if(!R || !Manda()) return;
		auto& S=R->Brasa;
		const uint8 C=uint8(FMath::Clamp(FMath::FloorToInt(Calor),0,100));
		const uint8 E=uint8((Guarda && !EnSuelo ? 1 : 0)|(Blanco() ? 2 : 0)|(EnSuelo ? 4 : 0)|(RestaFrio>0 ? 8 : 0));
		if(S.Calor!=C) S.Calor=C;
		if(S.Estado!=E) { S.Estado=E; R->ForceNetUpdate(); }
		if(EnSuelo) { S.Puerta=Lugar; S.Yaw=Yaw; }
	}
	void Fiar(float Segundos) const
	{
		if(Red() && FEstadoVado::EnOtroEquipo(K)) Red()->Holgar(Segundos,true);
	}
	void Tramo(FName Nombre,const FVector& Hacia,float Velocidad,float Dura,float Sale) const
	{
		auto T=MakeShared<FRootMotionSource_ConstantForce>();
		T->InstanceName=Nombre;
		T->AccumulateMode=ERootMotionAccumulateMode::Override;
		T->Priority=650;
		T->Duration=Dura;
		T->Force=Hacia*Velocidad;
		T->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
		// Sin esto el ultimo cuadro va entero a toda velocidad y a pocos fps se pasa metros.
		T->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
		T->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::SetVelocity;
		T->FinishVelocityParams.SetVelocity=Hacia*Sale;
		Yo()->GetCharacterMovement()->ApplyRootMotionSource(T);
		Fiar(Dura+.45f);
	}
	void Orientar(const FVector& Hacia)
	{
		Yo()->SetActorRotation(FRotator(0,Hacia.Rotation().Yaw,0));
	}
	FVector Frente() const
	{
		FVector Ojo,Mira;
		Util.Camara(Ojo,Mira);
		const FVector D=Mira.GetSafeNormal2D();
		return D.IsNearlyZero() ? Yo()->GetActorForwardVector() : D;
	}
	/** Dano a todos los de un circulo, de centro a afuera. */
	int32 Repartir(const FVector& P,float Radio,float Dano,float Aturde,float Empuje,const AEnemigoJE* Menos=nullptr) const
	{
		TArray<AEnemigoJE*> Dentro;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector Q;
			float R;
			if(*It!=Menos && FEstadoVado::Cuerpo(*It,Q,R) && FVector::Dist(P,Q)<=Radio+R*.6f && !Util.Tapado(P+FVector(0,0,40),Q)) Dentro.Add(*It);
		}
		int32 N=0;
		for(auto* E:Dentro) if(Util.Pegar(E,Dano,EtiquetasJE::Ataque_Habilidad.GetTag(),Aturde,Empuje,P)>0) ++N;
		return N;
	}

	// ---------- Punos de forja ----------
	void Golpear(bool ConCarga)
	{
		const int32 Golpe=Ventana>0 ? Paso : 0;
		const bool Remate=Golpe==2;
		auto* Presa=Util.Buscar(420.f,32.f);
		FVector Centro=Pecho()+Frente()*BrasaJE::AlcancePuno;
		float Radio=0;
		if(Presa) FEstadoVado::Cuerpo(Presa,Centro,Radio);
		K->MirarHacia(Centro);
		Bajar();
		// Sin la puerta en el brazo pega mas rapido.
		const float Ritmo=(EnSuelo ? 1.3f : 1.1f)*(Blanco() ? 1.1f : 1.f);
		Tocar(Remate ? TEXT("Brasa_Remate") : Golpe==1 && !ConCarga ? TEXT("Brasa_GolpeIzq") : TEXT("Brasa_Golpe"),Ritmo,.05f,.16f);
		K->Ocupado=(Remate ? .70f : .43f)/Ritmo;
		FinPuno=K->Reloj+K->Ocupado;
		Ventana=K->Ocupado+.7f;
		Paso=(Golpe+1)%3;
		Pedido=false;
		Sonar(Remate ? TEXT("Filo_Barrido") : TEXT("Filo_Ligero"),Pecho(),.5f);
		if(Presa && !ConCarga && Yo()->GetCharacterMovement()->IsMovingOnGround())
			if(const float Falta=FVector::Dist2D(Centro,Pecho())-Radio-120.f; Falta>20.f)
				Tramo(TEXT("BrasaPaso"),(Centro-Pecho()).GetSafeNormal2D(),FMath::Min(Falta,190.f)/.16f,.16f,150.f);
		K->Despues((Remate ? .38f : .22f)/Ritmo,[Kit=K,Golpe]()
		{
			if(Kit->bBrasa && !Kit->EstaMuerto()) Kit->EstadoBrasa->Conectar(Golpe);
		});
	}
	void Conectar(int32 Golpe)
	{
		const bool Remate=Golpe==2;
		const FVector D=Yo()->GetActorForwardVector(), Punto=Pecho()+D*130.;
		const float Fuerza=Potencia();
		TArray<AEnemigoJE*> Dentro;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector P;
			float R;
			if(!FEstadoVado::Cuerpo(*It,P,R)) continue;
			const FVector A=P-Pecho();
			if(A.Size()-R>BrasaJE::AlcancePuno || (A.Size2D()>R+60.f && FVector::DotProduct(A.GetSafeNormal2D(),D)<.35f) || Util.Tapado(Pecho(),P)) continue;
			Dentro.Add(*It);
		}
		for(auto* E:Dentro)
			Anotar(Remate ? TEXT("remate") : TEXT("golpe"),Util.Pegar(E,BrasaJE::Puno[Golpe]*Fuerza,(Remate ? EtiquetasJE::Ataque_Pesado : EtiquetasJE::Ataque_Ligero).GetTag(),Remate ? BrasaJE::AturdePuno : 0.f,Remate ? 650.f : 0.f,Pecho()));
		if(Dentro.Num())
		{
			Ganar(BrasaJE::PorPuno);
			Llamarada(Punto,D+FVector(0,0,.3),Remate ? 1.3f : .8f,.22f);
			Sonar(TEXT("Filo_Martillo"),Punto,Remate ? .6f : .32f);
		}
		if(Blanco())
		{
			Anotar(TEXT("blanco"),Repartir(Punto,BrasaJE::RadioBlanco,BrasaJE::DanoBlanco,Remate ? .5f : .2f,300.f));
			Estallar(Punto*FVector(1,1,0)+FVector(0,0,Pie().Z),BrasaJE::RadioBlanco,Remate);
		}
	}

	// ---------- Puerta del horno ----------
	void Alzar(bool Quiere)
	{
		if(!Quiere) { if(Guarda) { Bajar(); Soltar(); } return; }
		if(!Guarda)
		{
			K->MirarComoLaCamara();
			if(K->Movimiento) K->Movimiento->CortarSprint();
		}
		Mostrar(true);
	}
	void Bajar() { Guarda=Tapa=false; }
	/** Guardia y su gesto. La copia del companero la llama con el estado que cuenta el anfitrion. */
	void Mostrar(bool Si)
	{
		if(!Si) { if(Guarda) { Bajar(); if(K->Reloj>=FinEntero) Soltar(); } return; }
		Guarda=true;
		if(Tapa || K->Reloj<RetomaGuardia) return;
		Tapa=true;
		Tocar(TEXT("Brasa_Guardia"),1.f,.09f,.16f);
	}
	void Frenar(AEnemigoJE* Rival,float Dano,const FVector& Choque)
	{
		Ganar(FMath::Max(BrasaJE::MinBloqueo,Dano*BrasaJE::PorDano));
		Anotar(TEXT("bloqueo"),Dano);
		Emitir(ETrazo::Bloqueo,EnSuelo ? 1 : 0,Choque);
		Parar(Choque);
		if(Rival && !EnSuelo && FVector::Dist2D(Rival->GetActorLocation(),Pecho())<330.f) Rival->Arrastrar((Rival->GetActorLocation()-Pecho()).GetSafeNormal2D()*420.);
	}
	void Parar(const FVector& Choque)
	{
		K->ChispasGuardia(Choque);
		AudioJE::Mundo(Yo(),TEXT("Archer_Espejo"),Choque,.75f);
		if(!Guarda || EnSuelo || K->Reloj<RetomaGuardia) return;
		Tapa=false;
		RetomaGuardia=K->Reloj+.28f;
		const TGuardValue<bool> Solo(Callado,true);
		Tocar(TEXT("Brasa_Bloqueo"),1.f,.02f,.12f);
	}
	/** Busca a un Brasa cuya puerta quede entre el rival y la victima. Solo la llama el anfitrion. */
	static bool Cubre(UKitFilo* Victima,AEnemigoJE* Rival,float Dano)
	{
		if(!Rival || !Victima->Personaje()) return false;
		const FVector A=Rival->GetActorLocation(), B=Victima->Personaje()->GetActorLocation();
		const auto Cruza=[&](const FVector& P,const FVector& N,float Ancho,FVector& Choque)
		{
			const double Da=FVector::DotProduct((A-P)*FVector(1,1,0),N), Db=FVector::DotProduct((B-P)*FVector(1,1,0),N);
			if(Da*Db>=0) return false;
			Choque=FMath::Lerp(A,B,Da/(Da-Db));
			return FVector::Dist2D(Choque,P)<Ancho && FMath::Abs(B.Z-P.Z)<220.;
		};
		for(auto* Kit:UKitFilo::Kits())
		{
			if(!Kit->bBrasa || !Kit->EstadoBrasa || Kit->EstaMuerto() || Kit->GetWorld()!=Victima->GetWorld()) continue;
			auto& S=*Kit->EstadoBrasa;
			FVector Choque;
			if(S.EnSuelo && FVector::Dist2D(B,S.Lugar)<600. && Cruza(S.Lugar+FVector(0,0,BrasaJE::AltoPuerta),FRotator(0,S.Yaw,0).Vector(),BrasaJE::AnchoPuerta,Choque))
			{
				Choque.Z=S.Lugar.Z+110.;
				S.Frenar(Rival,Dano,Choque);
				return true;
			}
			if(!S.Alzada()) continue;
			const FVector P=S.Yo()->GetActorLocation(), N=S.Yo()->GetActorForwardVector();
			const bool Propia=Kit==Victima && FVector::DotProduct((A-P).GetSafeNormal2D(),N)>.2;
			const bool Ajena=Kit!=Victima && FVector::Dist2D(B,P)<350. && FVector::DotProduct(A-P,N)>0 && Cruza(P+N*45.,N,BrasaJE::AnchoGuardia,Choque);
			if(!Propia && !Ajena) continue;
			S.Frenar(Rival,Dano,P+N*62.+FVector(0,0,30));
			return true;
		}
		return false;
	}

	// ---------- Plantar la puerta ----------
	void Plantar()
	{
		if(EnSuelo) { Recobrar(); return; }
		if(K->CdPaso>0 || Yo()->GetCharacterMovement()->IsFalling()) return;
		Bajar();
		const FVector D=Frente();
		Orientar(D);
		if(K->Movimiento) K->Movimiento->BloquearGiro(.5f);
		Tocar(TEXT("Brasa_Plantar"),1.f,.05f,.16f);
		K->Ocupado=.5f;
		FinEntero=K->Reloj+.5f;
		K->CdPaso=K->Enfriamiento(BrasaJE::RecargaPuerta);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		K->Despues(.27f,[Kit=K,D]()
		{
			if(!Kit->bBrasa || Kit->EstaMuerto()) return;
			auto& S=*Kit->EstadoBrasa;
			if(!S.Manda()) return;
			FHitResult H;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(BrasaPuerta),false,S.Yo());
			for(TActorIterator<APawn> It(S.Mundo());It;++It) Q.AddIgnoredActor(*It);
			for(TActorIterator<AEnemigoJE> It(S.Mundo());It;++It) Q.AddIgnoredActor(*It);
			FVector P=S.Pecho()+D*95.;
			if(S.Mundo()->LineTraceSingleByChannel(H,S.Pecho(),P,ECC_Visibility,Q)) P=H.ImpactPoint-D*12.;
			// Sin suelo delante la planta a sus pies.
			S.Lugar=S.Mundo()->LineTraceSingleByChannel(H,P,P-FVector(0,0,260),ECC_Visibility,Q) ? H.ImpactPoint : S.Pie()+D*30.;
			S.Yaw=D.Rotation().Yaw;
			S.EnSuelo=true;
			S.RestaPuerta=BrasaJE::VidaPuerta;
			Anotar(TEXT("puerta"),S.Repartir(S.Lugar+FVector(0,0,40),200.f,25.f*S.Potencia(),.5f,350.f));
			S.Estallar(S.Lugar,150.f);
			S.Sonar(TEXT("Filo_Martillo"),S.Lugar,.7f);
		});
	}
	void Recobrar()
	{
		if(!EnSuelo || !Manda()) return;
		EnSuelo=false;
		RestaPuerta=0;
		Llamarada(Lugar+FVector(0,0,60),FVector::UpVector,1.4f,.3f);
		Sonar(TEXT("Filo_Salida"),Pecho(),.4f);
	}
	void Aguantar(float Dt)
	{
		if(!EnSuelo || !Manda()) return;
		if((RestaPuerta-=Dt)<=0 || FVector::Dist(Lugar,Yo()->GetActorLocation())>3000.) Recobrar();
	}

	// ---------- Escoria ----------
	void Lanzar()
	{
		Bajar();
		K->MirarHacia(Util.PuntoMira(BrasaJE::AlcanceEscoria));
		Tocar(TEXT("Brasa_Escoria"),1.15f,.05f,.16f);
		K->Ocupado=.48f;
		FinPuno=K->Reloj+.48f;
		K->CdPicada=K->Enfriamiento(BrasaJE::RecargaEscoria);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		Sonar(TEXT("Filo_Carga"),Pecho(),.45f);
		K->Despues(.29f,[Kit=K]()
		{
			if(!Kit->bBrasa || Kit->EstaMuerto()) return;
			auto& S=*Kit->EstadoBrasa;
			const FVector Mano=S.Pecho()+S.Yo()->GetActorForwardVector()*70.+FVector(0,0,25);
			FVector Meta=S.Util.PuntoMira(BrasaJE::AlcanceEscoria), P;
			float R;
			if(auto* E=S.Util.Buscar(BrasaJE::AlcanceEscoria,5.f)) if(FEstadoVado::Cuerpo(E,P,R)) Meta=P;
			// Un poco por encima para compensar la caida.
			const float T=FVector::Dist(Meta,Mano)/BrasaJE::VelEscoria;
			const FVector V=(Meta-Mano).GetSafeNormal()*BrasaJE::VelEscoria+FVector(0,0,.5f*500.f*T);
			S.Arrojar(Mano,V);
			S.Emitir(ETrazo::Roca,0,Mano,V.GetSafeNormal(),V.Size());
			S.Sonar(TEXT("Eclipse_Impulso"),Mano,.55f);
		});
	}
	void Arrojar(const FVector& P,const FVector& V)
	{
		int32 Cual=0;
		for(int32 I=0;I<UE_ARRAY_COUNT(Rocas);++I) if(Rocas[I].Vida<=0) { Cual=I; break; }
		auto& R=Rocas[Cual];
		R.P=P; R.V=V; R.Vida=1.4f; R.Fuerza=Potencia(); R.Estela=0;
		if(R.Pieza.IsValid()) { R.Pieza->SetWorldTransform(FTransform(FQuat::Identity,P,FVector(1.1f))); R.Pieza->SetVisibility(true); }
	}
	void Volar(float Dt)
	{
		for(auto& R:Rocas)
		{
			if(R.Vida<=0) continue;
			R.Vida-=Dt;
			R.V.Z-=500.f*Dt;
			const FVector Q=R.P+R.V*Dt;
			AEnemigoJE* Presa=nullptr;
			FVector Donde=Q;
			double Cerca=UE_BIG_NUMBER;
			FCollisionQueryParams Par(SCENE_QUERY_STAT(BrasaRoca),false,Yo());
			for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
			{
				Par.AddIgnoredActor(*It);
				FVector A,B,U,W;
				float Radio;
				if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,Radio)) continue;
				FMath::SegmentDistToSegmentSafe(R.P,Q,A,B,U,W);
				if(FVector::Dist(U,W)<Radio+22.f && FVector::Dist(U,R.P)<Cerca) { Cerca=FVector::Dist(U,R.P); Presa=*It; Donde=U; }
			}
			for(auto* Kit:UKitFilo::Kits()) if(Kit->GetOwner()) Par.AddIgnoredActor(Kit->GetOwner());
			FHitResult H;
			const bool Muro=Mundo()->LineTraceSingleByChannel(H,R.P,Donde,ECC_Visibility,Par);
			if(Muro) { Presa=nullptr; Donde=H.ImpactPoint+H.ImpactNormal*6.; }
			if(Muro || Presa || R.Vida<=0)
			{
				R.Vida=0;
				if(R.Pieza.IsValid()) R.Pieza->SetVisibility(false);
				if(!Util.Ajeno())
				{
					if(Presa) Anotar(TEXT("escoria"),Util.Pegar(Presa,BrasaJE::DanoEscoria*R.Fuerza,EtiquetasJE::Ataque_Habilidad.GetTag(),.35f,250.f,R.P));
					Repartir(Donde,BrasaJE::RadioEscoria,BrasaJE::SalpicaEscoria*R.Fuerza,.2f,200.f,Presa);
				}
				const TGuardValue<bool> Solo(Callado,true);	// cada copia hace estallar la suya
				Estallar(Donde-FVector(0,0,20),BrasaJE::RadioEscoria*.8f,Muro && H.ImpactNormal.Z>.7);
				continue;
			}
			R.P=Q;
			if(R.Pieza.IsValid()) { R.Pieza->SetWorldLocation(Q); R.Pieza->AddLocalRotation(FRotator(620.f*Dt,410.f*Dt,0)); }
			if((R.Estela-=Dt)<=0) { R.Estela=.035f; Llamarada(Q,-R.V.GetSafeNormal(),.55f,.22f); }
		}
	}

	// ---------- Embestida ----------
	void Atravesar(AEnemigoJE* E)
	{
		if(!E || Atraviesa.Contains(E)) return;
		Yo()->GetCapsuleComponent()->IgnoreActorWhenMoving(E,true);
		Atraviesa.Add(E);
	}
	void Separar(bool Todos=false)
	{
		for(int32 I=Atraviesa.Num()-1;I>=0;--I)
		{
			auto* E=Atraviesa[I].Get();
			FVector P;
			float R=0;
			if(E && !Todos && FEstadoVado::Cuerpo(E,P,R) && (Embiste || FVector::Dist2D(P,Yo()->GetActorLocation())<R+Yo()->GetSimpleCollisionRadius()+6.f)) continue;
			if(E) Yo()->GetCapsuleComponent()->IgnoreActorWhenMoving(E,false);
			Atraviesa.RemoveAtSwap(I);
		}
	}
	void Embestir()
	{
		if(Ocupa()) return;
		Bajar();
		Rumbo=Frente();
		Orientar(Rumbo);
		if(K->Movimiento) K->Movimiento->BloquearGiro(BrasaJE::DuraEmbestida+.15f);
		Embiste=true;
		Choco=false;
		TiempoEmbiste=Parado=0;
		PuntoEmbiste=Yo()->GetActorLocation();
		Tocados.Reset();
		Lleva.Reset();
		Sitios.Reset();
		Trabado=0;
		Tocar(TEXT("Brasa_Embestida"),1.4f,.05f,.14f);
		Tramo(TEXT("BrasaEmbestida"),Rumbo,BrasaJE::LargoEmbestida/BrasaJE::DuraEmbestida,BrasaJE::DuraEmbestida,300.f);
		K->Ocupado=BrasaJE::DuraEmbestida+.1f;
		K->CdEsquivar=K->Enfriamiento(BrasaJE::RecargaEmbestida);
		K->Avisar(EtiquetasJE::Evento_Esquivar);
		Sonar(TEXT("Eclipse_Impulso"),Pecho(),.7f);
	}
	void Empujar(float Dt)
	{
		if(!Embiste) return;
		TiempoEmbiste+=Dt;
		auto* C=Yo();
		if(K->bPasajero || K->bEmpujaCarga) { FinEmbestida(); return; }
		const FVector Ahora=C->GetActorLocation(), Antes=FVector::Dist(Ahora,PuntoEmbiste)<700. ? PuntoEmbiste : Ahora;
		PuntoEmbiste=Ahora;
		const float Fuerza=Potencia();
		TArray<AEnemigoJE*> Nuevos;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector P;
			float R;
			if(!FEstadoVado::Cuerpo(*It,P,R) || Tocados.Contains(*It)) continue;
			if(FMath::PointDistToSegment(P*FVector(1,1,0),Antes*FVector(1,1,0),(Ahora+Rumbo*90.)*FVector(1,1,0))<R+62.f && FMath::Abs(P.Z-Ahora.Z)<R+130.f) Nuevos.Add(*It);
		}
		for(auto* E:Nuevos)
		{
			Tocados.Add(E);
			const auto* Datos=E->DatosVivos();
			const bool Pesado=!Datos || Datos->Tipo==ETipoEnemigoJE::Jefe || Datos->ResistenciaEmpuje>=.7f;
			Anotar(TEXT("embestida"),Util.Pegar(E,BrasaJE::DanoEmbestida*Fuerza*(Pesado ? 1.6f : 1.f),EtiquetasJE::Ataque_Habilidad.GetTag(),Pesado ? .9f : .7f,0,Antes));
			Ganar(BrasaJE::PorPuno);
			Llamarada(Pecho()+Rumbo*70.,Rumbo+FVector(0,0,.5),1.2f,.25f);
			Sonar(TEXT("Filo_Martillo"),Pecho(),.5f);
			if(Pesado) { Choco=true; continue; }
			Atravesar(E);
			Lleva.Add(E);
		}
		const float V=FVector::Dist2D(Antes,Ahora)/FMath::Max(Dt,.001f);
		bool Topa=false;
		if(Manda()) for(const auto& Q:Lleva) if(auto* E=Q.Get(); E && E->EstaVivo())
		{
			// Delante de la puerta y a su paso.
			const FVector Falta=(Ahora+Rumbo*105.-E->GetActorLocation())*FVector(1,1,0);
			// Si algo frena al que lleva, Brasa se para detras y no lo atraviesa.
			const FVector Sitio=E->GetActorLocation();
			if(const FVector* Previo=Sitios.Find(Q))
				Topa|=FVector::DotProduct(Sitio-Ahora,Rumbo)<112. && FVector::DotProduct(Sitio-*Previo,Rumbo)<380.*Dt;
			Sitios.Add(Q,Sitio);
			E->Aturdir(.3f);
			E->Arrastrar(Rumbo*1500.+Falta.GetClampedToMaxSize(120.)*6.);
		}
		// Un tiron del juego da un cuadro largo con poco avance: solo no cuenta como pared, hacen falta dos seguidos.
		Parado=TiempoEmbiste>.12f && V<380.f ? Parado+FMath::Min(Dt,.03f) : 0.f;
		// Contra una pared, los que lleva quedan aplastados. El invitado llega a tirones: ahi se espera un poco mas.
		Trabado=Topa ? Trabado+1 : 0;
		if(Trabado>1 || Parado>(FEstadoVado::EnOtroEquipo(K) ? .16f : .05f))
		{
			for(const auto& Q:Lleva) if(auto* E=Q.Get()) Anotar(TEXT("pared"),Util.Pegar(E,BrasaJE::DanoPared*Fuerza,EtiquetasJE::Ataque_Habilidad.GetTag(),1.3f,0,Antes));
			if(K->Combate) K->Combate->Sacudir(4.f,.18f);
			Sonar(TEXT("Filo_Martillo"),Pecho(),.8f);
			Choco=true;
		}
		if(Choco || TiempoEmbiste>=BrasaJE::DuraEmbestida) FinEmbestida();
	}
	void FinEmbestida()
	{
		if(!Embiste) return;
		Embiste=false;
		Anotar(TEXT("embestida_fin"),TiempoEmbiste);
		Lleva.Reset();
		auto* Mov=Yo()->GetCharacterMovement();
		if(Choco) { Mov->RemoveRootMotionSource(TEXT("BrasaEmbestida")); Mov->Velocity*=.15f; }
		K->Ocupado=FMath::Min(K->Ocupado,.12f);
		Soltar();
		Emitir(ETrazo::Corta,0,FVector::ZeroVector);
	}

	// ---------- Martillazo ----------
	void Caer()
	{
		Bajar();
		Cae=true;
		TiempoCae=0;
		Yo()->StopJumping();
		Fiar(2.2f);
		Tocar(TEXT("Brasa_Martillo"),1.f,.08f,.08f);
		K->Ocupado=2.f;
		K->CdPicada=K->Enfriamiento(BrasaJE::RecargaMartillo);
		Sonar(TEXT("Filo_Picada"),Pecho(),.7f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
	}
	void FinCaida()
	{
		if(!Cae) return;
		Cae=false;
		K->Ocupado=0;
		Soltar(.1f);
		Emitir(ETrazo::Corta,0,FVector::ZeroVector);
	}
	void Bajando(float Dt)
	{
		auto* Mov=Yo()->GetCharacterMovement();
		if(!Cae)
		{
			// Una caida larga se nota en las rodillas.
			if(Mov->IsFalling()) VelCaida=Yo()->GetVelocity().Z;
			else
			{
				if(VelCaida<-850.f && K->Ocupado<=0 && !K->EstaMuerto() && !Guarda && Yo()->GetVelocity().Size2D()<200.) Tocar(TEXT("Brasa_Aterrizar"),1.3f,.03f,.2f);
				VelCaida=0;
			}
			return;
		}
		TiempoCae+=Dt;
		VelCaida=0;
		if(K->bPasajero || K->bEmpujaCarga || TiempoCae>1.8f) { FinCaida(); return; }
		if(Mov->IsMovingOnGround())
		{
			const float Fuerza=BrasaJE::DanoMartillo*Potencia();
			FinCaida();
			K->Ocupado=.42f;
			FinEntero=K->Reloj+.42f;
			Mov->Velocity=FVector::ZeroVector;
			Tocar(TEXT("Brasa_Impacto"),1.15f,.02f,.18f);
			const int32 N=Util.Barrer(Pie(),BrasaJE::RadioMartillo,Fuerza,BrasaJE::AturdeMartillo);
			Anotar(TEXT("martillo"),N);
			if(N) Ganar(BrasaJE::PorPuno);
			Estallar(Pie(),BrasaJE::RadioMartillo);
			Sonar(TEXT("Filo_Martillo"),Pie(),.9f);
			if(K->Combate) K->Combate->Sacudir(5.f,.2f);
			return;
		}
		K->Invulnerable=FMath::Max(K->Invulnerable,.12f);
		if(TiempoCae<.18f) { Mov->Velocity=FVector(0,0,80); return; }
		FVector Lado=Frente()*300.;
		if(auto* E=Util.Buscar(1100.f,24.f)) { FVector P; float R; if(FEstadoVado::Cuerpo(E,P,R)) Lado=(P-Pecho())*FVector(1,1,0)*4.; }
		Lado=Lado.GetClampedToMaxSize(800.);
		Mov->Velocity=FVector(Lado.X,Lado.Y,-2400);
		Llamarada(Pecho()+FMath::VRand()*30.,FVector::UpVector,.7f,.2f);
	}

	// ---------- Desafio y rojo blanco ----------
	void Retar()
	{
		Bajar();
		const bool Estalla=Calor>=BrasaJE::Calor && !Blanco();
		if(!Estalla && (K->CdCirculo>0 || Blanco())) return;
		Tocar(TEXT("Brasa_Desafio"),1.2f,.06f,.18f);
		K->Ocupado=.55f;
		FinEntero=K->Reloj+.55f;
		if(!Estalla) K->CdCirculo=K->Enfriamiento(BrasaJE::RecargaDesafio);
		else K->Invulnerable=FMath::Max(K->Invulnerable,.5f);
		Sonar(TEXT("Eclipse_Raudal"),Pecho(),.8f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		K->Despues(.27f,[Kit=K,Estalla]()
		{
			if(!Kit->bBrasa || Kit->EstaMuerto()) return;
			auto& S=*Kit->EstadoBrasa;
			if(Estalla)
			{
				if(S.Manda()) { S.RestaBlanco=BrasaJE::Blanco; S.Calor=BrasaJE::Calor; S.SinPelea=0; }
				Anotar(TEXT("blanco_inicio"),S.Repartir(S.Pie()+FVector(0,0,40),320.f,45.f*S.Potencia(),.6f,450.f));
				S.Estallar(S.Pie(),320.f);
				return;
			}
			S.Emitir(ETrazo::Desafio,0,S.Pie());
			S.Rugir(S.Pie());
			if(!S.Manda()) return;
			int32 N=0;
			for(TActorIterator<AEnemigoJE> It(S.Mundo());It;++It)
				if(It->EstaVivo() && FVector::Dist(It->GetActorLocation(),S.Pecho())<BrasaJE::AlcanceDesafio) { It->Provocar(S.Yo(),BrasaJE::Desafio); ++N; }
			Anotar(TEXT("desafio"),N);
			for(auto* Otro:UKitFilo::Kits())
			{
				if(Otro==Kit || Otro->EstaMuerto() || Otro->GetWorld()!=Kit->GetWorld() || !Otro->Personaje() || FVector::Dist(Otro->Personaje()->GetActorLocation(),S.Pecho())>BrasaJE::AlcanceDesafio) continue;
				Otro->EscudoBrasa=BrasaJE::EscudoAliado;
				Otro->FinEscudoBrasa=Otro->Reloj+BrasaJE::DuraEscudo;
				S.Emitir(ETrazo::Escudo,0,Otro->Personaje()->GetActorLocation(),FVector::UpVector,0,0,0,Otro->Personaje());
				S.Amparar(Otro->Personaje());
				Anotar(TEXT("escudo"),Otro->EscudoBrasa);
			}
		});
	}
	void Rugir(const FVector& Suelo)
	{
		const float R=BrasaJE::AlcanceDesafio/50.f;
		Encender(Aro,Suelo+FVector(0,0,10),FQuat::Identity,FVector(1.5f,1.5f,1.4f),FVector(R,R,.5f),.5f);
		Encender(Aro,Suelo+FVector(0,0,60),FQuat::Identity,FVector(1,1,1),FVector(R*.5f,R*.5f,.6f),.36f);
	}
	void Amparar(ACharacter* Amigo)
	{
		if(!Amigo) return;
		Encender(Aro,Amigo->GetActorLocation()-FVector(0,0,70),FQuat::Identity,FVector(2.4f,2.4f,1),FVector(1.1f,1.1f,2.6f),.5f);
		if(auto* Kit=Amigo->FindComponentByClass<UKitFilo>(); Kit && Amigo->IsLocallyControlled())
			Kit->Mensaje(TEXT("Brasa te protege"),FLinearColor(1.f,.62f,.22f),1.4f);
	}

	// ---------- Golpes que recibe ----------
	/** Cuanto del empujon le llega. */
	float Peso() const { return Blanco() || Ocupa() || Guarda ? 0.f : .4f; }
	void Dolerse()
	{
		if(K->Ocupado<=0 && !Blanco() && !Guarda && !Ocupa()) Tocar(TEXT("Brasa_Herida"),1.f,.03f,.14f);
	}

	// ---------- Cada cuadro ----------
	void Avanzar(float Dt)
	{
		Ventana=FMath::Max(0.f,Ventana-Dt);
		if(Ventana<=0) Paso=0;
		if(K->EstaMuerto()) Cortar();
		Templar(Dt);
		Empujar(Dt);
		Bajando(Dt);
		Volar(Dt);
		Aguantar(Dt);
		Separar();
		Pintar(Dt);
		Contar();
		if(!Red()) return;
		Util.Conciliar();
		if(Manda() && !Red()->TrazosVado.IsEmpty())
		{
			Red()->VerVado(Red()->TrazosVado);
			Red()->TrazosVado.Reset();
		}
	}
	/** Brasa de otro jugador visto desde el invitado: solo dibuja. */
	void AvanzarAjeno(float Dt)
	{
		Templar(Dt);
		if(Embiste && (TiempoEmbiste+=Dt)>BrasaJE::DuraEmbestida+.2f) Embiste=false;
		if(Cae && (TiempoCae+=Dt)>1.8f) Cae=false;
		Volar(Dt);
		Pintar(Dt);
	}
	void VerTrazos(const TArray<FTrazoVado>& Trazos)
	{
		// Al dueno le sobra casi todo: lo suyo ya lo adelanto. Los bloqueos los decide el anfitrion.
		const bool Ajeno=Util.Ajeno();
		for(const auto& T:Trazos)
		{
			if(ETrazo(T.Tipo)==ETrazo::Bloqueo) { Parar(T.Lugar); continue; }
			if(ETrazo(T.Tipo)==ETrazo::Escudo) { Amparar(Cast<ACharacter>(T.Quien)); continue; }
			if(!Ajeno) continue;
			switch(ETrazo(T.Tipo))
			{
			case ETrazo::Gesto:
				if(const TCHAR* N=Gesto(T.Cual))
				{
					Tapa=false;
					RetomaGuardia=K->Reloj+.2f;
					FinEntero=K->Reloj+(T.Cual>=7 && T.Cual<=9 ? .45f : 0.f);
					if(T.Cual==4) { Embiste=true; TiempoEmbiste=0; Rumbo=Yo()->GetActorForwardVector(); }
					if(T.Cual==6) { Cae=true; TiempoCae=0; }
					Tocar(N,T.A,T.B,T.C);
				}
				break;
			case ETrazo::Sonido: if(const TCHAR* N=Ruido(T.Cual)) AudioJE::Mundo(Yo(),N,T.Lugar,T.A); break;
			case ETrazo::Estalla: Estallar(T.Lugar,FMath::Min(T.A,600.f),T.Cual!=0); break;
			case ETrazo::Roca: Arrojar(T.Lugar,FVector(T.Frente)*FMath::Min(T.A,4000.f)); break;
			case ETrazo::Desafio: Rugir(T.Lugar); break;
			case ETrazo::Corta: Embiste=Cae=false; Soltar(.12f); break;
			default: break;
			}
		}
	}
	void Acciones(bool Libre,int32 Manos,bool Golpe,bool NuevoGolpe,bool Fuerte,bool Escudo,bool Planta,bool Reto)
	{
		if(!Libre || Manos>=2) { Serie=Pedido=false; Alzar(false); return; }
		const bool Pronto=K->Ocupado<=0 && !Ocupa();
		if(!Manos && Pronto)
		{
			if(Reto && (K->CdCirculo<=0 || Calor>=BrasaJE::Calor) && !Blanco()) { Retar(); return; }
			if(Planta) { Plantar(); if(K->Ocupado>0) return; }
			if(Fuerte && K->CdPicada<=0) { if(Yo()->GetCharacterMovement()->IsFalling()) Caer(); else Lanzar(); return; }
		}
		if(NuevoGolpe) Serie=Pedido=true;
		if(!Golpe) Serie=false;
		if(Pronto && (Pedido || Serie)) { Golpear(Manos>0); return; }
		if(Pronto) Alzar(Escudo && !Manos && !EnSuelo);
	}
	/** Corta lo que este a medias, sin efectos. */
	void Cortar()
	{
		Serie=Pedido=false;
		if(Guarda) { Bajar(); Soltar(); }
		FinEmbestida();
		if(Cae) FinCaida();
		if(Manda()) { EnSuelo=false; Calor=RestaBlanco=RestaFrio=0; }
	}
	/** Al cambiar de personaje o al terminar no queda nada de Brasa en el mundo. */
	void Recoger()
	{
		if(!Yo() || !Yo()->GetMesh()) return;
		Cortar();
		EnSuelo=false;
		Separar(true);
		for(auto& F:Fuegos) { F.Vida=0; if(F.Pieza.IsValid()) F.Pieza->SetVisibility(false); }
		for(auto& R:Rocas) { R.Vida=0; if(R.Pieza.IsValid()) R.Pieza->SetVisibility(false); }
		if(EnBrazo.IsValid()) EnBrazo->SetVisibility(false);
		if(Plantada.IsValid()) Plantada->SetVisibility(false);
		Pintura.Reset();
		Calor=RestaBlanco=RestaFrio=0;
	}
};

bool UKitFilo::CuerpoEnteroBrasa() const { return bBrasa && EstadoBrasa && EstadoBrasa->Entero(); }
void UKitFilo::VerTrazosBrasa(const TArray<FTrazoVado>& Trazos) { if(bBrasa && EstadoBrasa) EstadoBrasa->VerTrazos(Trazos); }
float UKitFilo::CalorBrasa() const { return bBrasa && EstadoBrasa ? EstadoBrasa->Calor : 0.f; }
bool UKitFilo::BlancoBrasa() const { return bBrasa && EstadoBrasa && EstadoBrasa->Blanco(); }
bool UKitFilo::DolerBrasa() { if(!bBrasa || !EstadoBrasa) return false; EstadoBrasa->Dolerse(); return true; }
/** Vida, defensa y salto propios de cada personaje. La vida conserva su fraccion: cambiar de personaje no cura. */
void UKitFilo::AjustarCuerpo(bool Antes)
{
	auto* C=Personaje();
	if(!C || bBrasa==Antes) return;
	const float F=VidaActual()/FMath::Max(1.f,VidaMaxima());
	if(Progresion) Progresion->FijarBase(UAtributosJE::GetVidaMaxAttribute(),bBrasa ? BrasaJE::Vida : VidaMax);
	FijarVida(F*VidaMaxima());
	C->JumpMaxCount=bBrasa ? 1 : 2;
	C->JumpMaxHoldTime=bBrasa ? BrasaJE::SaltoDura : 0.f;
	C->GetCharacterMovement()->bApplyGravityWhileJumping=!bBrasa;
}
#if !UE_BUILD_SHIPPING
void UKitFilo::CalentarQA(float Calor) { if(EstadoBrasa) { EstadoBrasa->Calor=Calor; EstadoBrasa->SinPelea=0; if(Calor<=0) EstadoBrasa->RestaBlanco=EstadoBrasa->RestaFrio=0; } }
bool UKitFilo::PuertaQA() const { return EstadoBrasa && EstadoBrasa->EnSuelo; }
#endif
