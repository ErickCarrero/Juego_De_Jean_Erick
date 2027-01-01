// Giro, la tormenta que aprendio a correr (PROVISIONAL). Lo incluye KitFilo.cpp despues de Vado.inl. Concepto y teclas: Docs/Giro.md.
// En la patrulla online el anfitrion decide dano, blancos y esperas. El invitado que juega a Giro adelanta sus gestos y sus tramos;
// al companero le llegan avisos cortos (Emitir y VerTrazos) y su copia termina los efectos. El vortice va como estado en AExploradorVeta.
struct FEstadoGiro
{
	/** Un relampago entre dos puntos. Cambia de forma a tirones mientras dura. */
	struct FChispa
	{
		TWeakObjectPtr<UStaticMeshComponent> Pieza;
		FVector A=FVector::ZeroVector, B=FVector::ZeroVector;
		float Grueso=1, Edad=0, Vida=0, Vuelta=0;
		int32 Forma=0;
		/** El color se decide al nacer: el rayo final del Vortice sigue dorado aunque la carga ya se acabe. */
		bool Oro=false;
	};
	struct FAnillo
	{
		TWeakObjectPtr<UStaticMeshComponent> Pieza;
		FVector P=FVector::ZeroVector;
		float Desde=0, Hasta=0, Edad=0, Vida=0;
		bool Oro=false;
	};
	enum class ELanza : uint8 { Nada, Prepara, Cruza };
	/** Lo que se cuenta al companero. Viaja en FTrazoVado. */
	enum class ETrazo : uint8 { Gesto, Sonido, Descarga, Estalla, Fondo, Imagen };

	UKitFilo* K=nullptr;
	/** Punteria y consultas del mundo: las mismas de Vado, que solo dependen del kit. */
	FEstadoVado Util;
	FChispa Chispas[40];
	FAnillo Anillos[6];
	TStrongObjectPtr<UStaticMesh> Rayos[3];
	TStrongObjectPtr<UMaterialInstanceDynamic> Azul, Oro, AzulFijo, OroFijo;
	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Pintura;
	TWeakObjectPtr<UStaticMeshComponent> Varas[2];
	FTransform EnMano[2];
	TWeakObjectPtr<UDagasGiro> Dagas;
	/** Hasta cuando deja estela el ultimo ataque, y si las dagas ya van en dorado. */
	float FinTajo=0;
	bool Dorada=false;
	/** Hombreras (izquierda y derecha) y cuernos: una masa con resorte que persigue su sitio y llega tarde. */
	struct FPlaca { FVector Masa=FVector::ZeroVector, Vel=FVector::ZeroVector, Antes=FVector::ZeroVector; bool Lista=false; };
	FPlaca Placas[3];
	/** Mueven la energia: Fase adelanta su reloj sin saltos y Brio (0 a 1) sube al correr. */
	float Fase=0, Brio=0;
	TMap<FName,TStrongObjectPtr<UAnimSequence>> Clips;
	/** Lo que lleva cargado al correr, 0 a 6. */
	float Carga=0, Dorado=0, SinCorrer=0;
	float CargaVista=-1, DoradoVisto=-1;
	int32 Paso=0;
	float Ventana=0;
	bool Pedido=false, Serie=false;
	/** Golpe de cuerpo entero en marcha (0 a 3, o -1) y hasta cuando manda en las piernas. */
	int32 Combo=-1;
	float FinCombo=0;
	int32 Quiebros=2;
	float Repone=0, FinQuiebro=0;
	float ProximaChispa=0;
	// A fondo.
	bool Fondo=false;
	float RestaFondo=0, CambioFondo=-9;
	FVector PuntoFondo=FVector::ZeroVector;
	TMap<TWeakObjectPtr<AEnemigoJE>,float> Rozados;
	// Punta de lanza.
	ELanza Lanza=ELanza::Nada;
	float TiempoLanza=0, FuerzaLanza=0;
	FVector RumboLanza=FVector::ForwardVector, PuntoLanza=FVector::ZeroVector;
	TArray<TWeakObjectPtr<AEnemigoJE>> Clavados;
	/** Enemigos que la capsula deja de tocar mientras los atraviesa. */
	TArray<TWeakObjectPtr<AEnemigoJE>> Atraviesa;
	// Taladro.
	bool Cae=false;
	float TiempoCae=0;
	// Imagen.
	TWeakObjectPtr<UPoseableMeshComponent> Imagen;
	FVector LugarImagen=FVector::ZeroVector;
	float RestaImagen=0, ProximaImagen=0;
	// Vortice.
	TWeakObjectPtr<AEnemigoJE> Presa;
	FVector CentroVortice=FVector::ZeroVector, SitioPresa=FVector::ZeroVector, MallaAntes=FVector::ZeroVector;
	float TiempoVortice=-1.f, RadioOrbita=200, FaseVortice=0, ProximoPulso=0;
	bool Alza=false;
	// Patrulla online.
	bool Callado=false, Confirmado=false;
	int32 VorticeVisto=-1;
	float SinUnir=0;
	bool Unida=false;
	// Estela.
	TArray<FVector> Rastro;
	float ProximoRastro=0, ProximaEstela=0;

	UWorld* Mundo() const { return K->GetWorld(); }
	ACharacter* Yo() const { return K->Personaje(); }
	FVector Pecho() const { return Yo()->GetActorLocation()+FVector(0,0,34); }
	FVector Pie() const { return Yo()->GetActorLocation()-FVector(0,0,Yo()->GetSimpleCollisionHalfHeight()); }
	bool Ocupa() const { return Lanza!=ELanza::Nada || Cae || TiempoVortice>=0; }
	float Potencia() const { return 1.f+GiroJE::PorCarga*FMath::FloorToFloat(Carga+.01f); }
	bool Rapido() const { return Fondo; }
	/** Lo lee UKitFilo para el tope de velocidad. El sprint a este factor da VelFondo. */
	float Factor() const { return TiempoVortice>=0 && Red() ? 0.f : Rapido() ? GiroJE::VelFondo/800.f : Clavado() ? .5f : 1.f; }
	/** Tras la voltereta las dagas estan en el suelo: frena a medias hasta que se levanta. */
	bool Clavado() const { return Combo==3 && K->Reloj<FinCombo && K->Reloj>FinCombo-.24f; }
	AExploradorVeta* Red() const { return Util.Red(); }
	bool Manda() const { return Util.Manda(); }
	static const TCHAR* Gesto(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Giro_Golpe"),TEXT("Giro_GolpeIzq"),TEXT("Giro_Redoble"),TEXT("Giro_Quiebro"),TEXT("Giro_Lanza"),
			TEXT("Giro_Taladro"),TEXT("Giro_Impacto"),TEXT("Giro_Combo1"),TEXT("Giro_Combo2"),TEXT("Giro_Combo3"),TEXT("Giro_Combo4")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	static const TCHAR* Ruido(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Filo_Barrido"),TEXT("Filo_Ligero"),TEXT("Filo_Carga"),TEXT("Filo_Salida"),TEXT("Filo_Picada"),TEXT("Filo_Martillo"),
			TEXT("Eclipse_Chispa"),TEXT("Eclipse_Descarga"),TEXT("Eclipse_Impulso"),TEXT("Eclipse_Raudal"),TEXT("Archer_Blink"),TEXT("Archer_Espejo")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	void Emitir(ETrazo Tipo,int32 Cual,const FVector& Lugar,const FVector& Frente=FVector::ForwardVector,float A=0,float B=0,float C=0) const
	{
		if(!Callado) Util.Emitir(FEstadoVado::ETrazo(Tipo),Cual,Lugar,Frente,A,B,C);
	}
	void Sonar(const TCHAR* Nombre,const FVector& P,float Volumen) const
	{
		AudioJE::Mundo(Yo(),Nombre,P,Volumen);
		Emitir(ETrazo::Sonido,FEstadoVado::Indice(&Ruido,Nombre),P,FVector::ForwardVector,Volumen);
	}

	bool Tocar(const TCHAR* Nombre,float Velocidad=1.f,float Entrada=.05f,float Salida=.14f,int32 Vueltas=1)
	{
		if(const uint8 I=FEstadoVado::Indice(&Gesto,Nombre); I<255) Emitir(ETrazo::Gesto,I,FVector::ZeroVector,FVector::ForwardVector,Velocidad,Entrada,Salida);
		if(FCString::Strcmp(Nombre,TEXT("Giro_Impacto")) && FCString::Strcmp(Nombre,TEXT("Giro_Quiebro"))) FinTajo=FMath::Max(FinTajo,K->Reloj+.34f);
		// Tambien en la copia del companero, que solo recibe el gesto.
		Combo=FCString::Strncmp(Nombre,TEXT("Giro_Combo"),10) ? -1 : FMath::Clamp(int32(Nombre[10]-TEXT('1')),0,3);
		if(Combo>=0)
		{
			FinCombo=K->Reloj+GiroJE::Combo[Combo].Dura+.05f;
			FinTajo=FMath::Max(FinTajo,FinCombo);
		}
		auto& Clip=Clips.FindOrAdd(Nombre);
		if(!Clip.IsValid()) Clip.Reset(LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Giro/%s.%s"),Nombre,Nombre)));
		return K->TocarAnim(Clip.Get(),Velocidad,Entrada,Salida,Vueltas);
	}
	static void Anotar(const TCHAR* Que,float Valor)
	{
#if !UE_BUILD_SHIPPING
		static const bool Prueba=FParse::Param(FCommandLine::Get(),TEXT("GiroQA")) || FParse::Param(FCommandLine::Get(),TEXT("GiroRedQA"));
		if(Prueba) UE_LOG(LogTemp,Display,TEXT("GIRO %s valor=%.2f"),Que,Valor);
#endif
	}

	// ---------- Cuerpo y relampagos ----------
	bool Preparar()
	{
		Util.K=K;
		if(Chispas[0].Pieza.IsValid()) return true;
		for(int32 I=0;I<3;++I) Rayos[I].Reset(GiroJE::Malla(*FString::Printf(TEXT("SM_GiroChispa%d"),I)));
		auto* Aro=GiroJE::Malla(TEXT("SM_GiroAnillo"));
		auto* Luz=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Giro/M_GiroRayo.M_GiroRayo"));
		if(!Yo() || !Rayos[0].IsValid() || !Rayos[1].IsValid() || !Rayos[2].IsValid() || !Aro || !Luz || !GiroJE::Daga(TEXT("SM_Dagger_Hilt")) || !GiroJE::Daga(TEXT("SM_Dagger_Energy"))) return false;
		Azul.Reset(UMaterialInstanceDynamic::Create(Luz,Yo()));
		Oro.Reset(UMaterialInstanceDynamic::Create(Luz,Yo()));
		AzulFijo.Reset(UMaterialInstanceDynamic::Create(Luz,Yo()));
		OroFijo.Reset(UMaterialInstanceDynamic::Create(Luz,Yo()));
		for(auto* M:{Oro.Get(),OroFijo.Get()}) M->SetScalarParameterValue(TEXT("Dorado"),1.f);
		// 0: rayos sueltos, ondulan. 2: anillos y el doble, que ya se mueven por su cuenta.
		for(auto* M:{Azul.Get(),Oro.Get()}) M->SetScalarParameterValue(TEXT("Modo"),0.f);
		for(auto* M:{AzulFijo.Get(),OroFijo.Get()}) M->SetScalarParameterValue(TEXT("Modo"),2.f);
		for(auto& C:Chispas) C.Pieza=Util.Nueva(Rayos[0].Get());
		for(auto& A:Anillos) A.Pieza=Util.Nueva(Aro);
		return true;
	}
	/** Dagas en los punos y materiales que siguen a la carga. Se llama cuando la malla ya es la de Giro. */
	void Vestir()
	{
		auto* Cuerpo=Yo()->GetMesh();
		Pintura.Reset();
		auto Vivo=[&](UPrimitiveComponent* P)
		{
			for(int32 I=0;I<P->GetNumMaterials();++I) if(auto* M=P->CreateDynamicMaterialInstance(I)) Pintura.Add(M);
		};
		Vivo(Cuerpo);
		for(int32 I=0;I<2;++I)
		{
			const FName Hueso=I ? TEXT("hand_r") : TEXT("hand_l");
			if(!Varas[I].IsValid())
			{
				auto* P=Util.Nueva(GiroJE::Daga(TEXT("SM_Dagger_Hilt")),false);
				P->SetCastShadow(true);
				P->SetupAttachment(Cuerpo,Hueso);
				P->RegisterComponent();
				Varas[I]=P;
			}
			EnMano[I]=VadoJE::EnHueso(Cuerpo->GetSkeletalMeshAsset(),Hueso,GiroJE::Vara(I==1));
			Varas[I]->SetVisibility(true);
			Vivo(Varas[I].Get());
		}
		if(!Dagas.IsValid())
		{
			auto* D=NewObject<UDagasGiro>(Yo());
			D->RegisterComponent();
			Dagas=D;
		}
		Dagas->Montar(Varas[0].Get(),Varas[1].Get());
		FinTajo=0;
		Dorada=false;
		Unir(false);
		CargaVista=DoradoVisto=-1;
		Carga=Dorado=0;
		Quiebros=2;
	}
	/** Las dos dagas pomo con pomo en la mano derecha, o una en cada mano. */
	void Unir(bool Si)
	{
		Unida=Si;
		SinUnir=0;
		if(!Varas[0].IsValid() || !Varas[1].IsValid()) return;
		auto* Cuerpo=Yo()->GetMesh();
		Varas[1]->SetRelativeTransform(EnMano[1]);
		Varas[0]->AttachToComponent(Cuerpo,FAttachmentTransformRules::KeepRelativeTransform,Si ? TEXT("hand_r") : TEXT("hand_l"));
		Varas[0]->SetRelativeTransform(Si ? FTransform(FQuat(FVector::ForwardVector,PI),FVector(0,0,-15))*EnMano[1] : EnMano[0]);
	}
	void Rayo(const FVector& A,const FVector& B,float Grueso,float Vida)
	{
		int32 Cual=0;
		for(int32 I=0;I<UE_ARRAY_COUNT(Chispas);++I)
		{
			if(Chispas[I].Vida<=0) { Cual=I; break; }
			if(Chispas[I].Vida-Chispas[I].Edad<Chispas[Cual].Vida-Chispas[Cual].Edad) Cual=I;
		}
		auto& C=Chispas[Cual];
		C.A=A; C.B=B;
		C.Grueso=Grueso;
		C.Edad=0;
		C.Vida=Vida;
		C.Oro=Dorado>.5f;
	}
	/** Rayo que se parte a medio camino: los largos no salen rectos. */
	void Descarga(const FVector& A,const FVector& B,float Grueso,float Vida)
	{
		Emitir(ETrazo::Descarga,0,A,(B-A).GetSafeNormal(),FVector::Dist(A,B),Grueso,Vida);
		const int32 N=FMath::Clamp(FMath::RoundToInt(FVector::Dist(A,B)/220.),1,5);
		FVector P=A;
		for(int32 I=1;I<=N;++I)
		{
			const FVector Q=I==N ? B : FMath::Lerp(A,B,double(I)/N)+FMath::VRand()*24.;
			Rayo(P,Q,Grueso,Vida);
			P=Q;
		}
	}
	void Anillo(const FVector& P,float Desde,float Hasta,float Vida)
	{
		for(auto& A:Anillos)
		{
			if(A.Vida>0) continue;
			A.P=P; A.Desde=Desde; A.Hasta=Hasta; A.Edad=0; A.Vida=Vida; A.Oro=Dorado>.5f;
			return;
		}
	}
	void Estallar(const FVector& Suelo,float Radio)
	{
		Emitir(ETrazo::Estalla,0,Suelo,FVector::UpVector,Radio);
		Anillo(Suelo+FVector(0,0,12),Radio*.15f,Radio,.30f);
		Anillo(Suelo+FVector(0,0,70),Radio*.10f,Radio*.72f,.24f);
		for(int32 I=0;I<8;++I)
		{
			const FVector D=FVector(1,0,0).RotateAngleAxis(45.f*I+FMath::FRandRange(-14.f,14.f),FVector::UpVector);
			Rayo(Suelo+FVector(0,0,26),Suelo+D*Radio*FMath::FRandRange(.7f,1.f)+FVector(0,0,FMath::FRandRange(8.f,120.f)),2.2f,.26f);
		}
		AudioJE::Mundo(Yo(),TEXT("Eclipse_Descarga"),Suelo,.8f);
	}
	void Pintar(float Dt)
	{
		for(auto& C:Chispas)
		{
			if(C.Vida<=0 || !C.Pieza.IsValid()) continue;
			C.Edad+=Dt;
			if(C.Edad>=C.Vida) { C.Vida=0; C.Pieza->SetVisibility(false); continue; }
			{
				// Conserva su forma toda la vida: el material lo hace ondular. Aqui solo adelgaza.
				if(C.Edad<=Dt) { C.Forma=FMath::RandRange(0,2); C.Vuelta=FMath::FRandRange(0.f,2.f*PI); }
				const FVector D=C.B-C.A;
				const float Largo=D.Size();
				if(Largo<1.f) continue;
				const float Queda=1.f-FMath::Square(C.Edad/C.Vida);
				C.Pieza->SetStaticMesh(Rayos[C.Forma].Get());
				C.Pieza->SetMaterial(0,C.Oro ? Oro.Get() : Azul.Get());
				C.Pieza->SetWorldTransform(FTransform(FRotationMatrix::MakeFromX(D).ToQuat()*FQuat(FVector::ForwardVector,C.Vuelta),C.A,
					FVector(Largo/100.f,C.Grueso*Queda,C.Grueso*Queda)));
				C.Pieza->SetVisibility(true);
			}
		}
		for(auto& A:Anillos)
		{
			if(A.Vida<=0 || !A.Pieza.IsValid()) continue;
			A.Edad+=Dt;
			const bool Ver=A.Edad<A.Vida;
			if(Ver)
			{
				const float T=A.Edad/A.Vida, R=FMath::Lerp(A.Desde,A.Hasta,1.f-FMath::Square(1.f-T))/50.f;
				A.Pieza->SetMaterial(0,A.Oro ? OroFijo.Get() : AzulFijo.Get());
				A.Pieza->SetWorldTransform(FTransform(FRotator(0,FMath::FloorToFloat(A.Edad/.05f)*67.f,0),A.P,FVector(R,R,FMath::Max(.2f,(1.f-T)*2.f))));
			}
			else A.Vida=0;
			A.Pieza->SetVisibility(Ver);
		}
	}

	// ---------- Inercia de hombreras y cuernos ----------
	/** Las formas HombroAlto, HombroAtras y Cuerno* de SKM_Giro giran cada pieza 14 grados con peso 1 (Arte/Giro/giro.py, inercia). */
	void MoverPlacas(float Dt)
	{
		auto* M=Yo()->GetMesh();
		if(!M || Dt<=0) return;
		static const FName Huesos[3]={TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("head")};
		static const FName Formas[6]={TEXT("HombroAlto_l"),TEXT("HombroAtras_l"),TEXT("HombroAlto_r"),TEXT("HombroAtras_r"),TEXT("CuernoAtras"),TEXT("CuernoLado")};
		const FQuat Gira=M->GetComponentQuat();
		for(int32 I=0;I<3;++I)
		{
			FPlaca& P=Placas[I];
			const FVector Sitio=M->GetSocketLocation(Huesos[I]);
			if(!P.Lista || FVector::DistSquared(Sitio,P.Antes)>FMath::Square(250.f)) { P.Masa=P.Antes=Sitio; P.Vel=FVector::ZeroVector; P.Lista=true; }
			const float Lapso=FMath::Min(Dt,.1f);
			const FVector VelSitio=(Sitio-P.Antes)/Dt;
			const float Rigidez=I<2 ? 330.f : 420.f, Freno=I<2 ? 13.f : 15.f;
			for(float T=Lapso;T>0;)
			{
				const float H=FMath::Min(T,.006f);
				// El sitio avanza con el cuerpo dentro del cuadro: a velocidad constante la masa no se queda atras.
				const FVector Aqui=Sitio-VelSitio*T;
				P.Vel+=((Aqui-P.Masa)*Rigidez+(VelSitio-P.Vel)*Freno)*H;
				P.Masa+=P.Vel*H;
				T-=H;
			}
			P.Antes=Sitio;
			// Espacio de la malla: +Y adelante, +X izquierda, +Z arriba.
			const FVector D=Gira.UnrotateVector(P.Masa-Sitio)/(8.*GiroJE::Talla);
			const float Lado=I==0 ? 1.f : -1.f;
			const float A=I<2 ? D.Z+.5*Lado*D.X : -D.Z-.5*D.Y, B=I<2 ? -D.Y : D.X;
			// Tope suave: nunca se dobla mas de unos 18 grados.
			M->SetMorphTarget(Formas[2*I],1.3f*FMath::Tanh(A/1.3f));
			M->SetMorphTarget(Formas[2*I+1],1.3f*FMath::Tanh(B/1.3f));
		}
	}

	// ---------- Carga ----------
	void Cargar(float Dt)
	{
		const float V=Yo()->GetVelocity().Size2D();
		if(Fondo || TiempoVortice>=0) { Carga=GiroJE::Cargas; SinCorrer=0; }
		else if(V>430.f) { Carga=FMath::Min(GiroJE::Cargas,Carga+Dt*(V>680.f ? 1.6f : .8f)); SinCorrer=0; }
		else if((SinCorrer+=Dt)>3.f) Carga=FMath::Max(0.f,Carga-Dt*.8f);
		const float Meta=Fondo || TiempoVortice>=0 ? 1.f : FMath::Clamp((V-150.f)/900.f,0.f,.6f);
		Brio=FMath::FInterpTo(Brio,Meta,Dt,5.f);
		Fase+=Dt*(.1f+1.1f*Brio);
		auto Mover=[&](UMaterialInstanceDynamic* M){ if(M) { M->SetScalarParameterValue(TEXT("Fase"),Fase); M->SetScalarParameterValue(TEXT("Brio"),Brio); } };
		for(const auto& M:Pintura) Mover(M.Get());
		Mover(Azul.Get());
		Mover(Oro.Get());
		if(Dagas.IsValid()) Dagas->Animar(Fase,Brio);
		Dorado=FMath::FInterpTo(Dorado,Fondo || TiempoVortice>=0 ? 1.f : 0.f,Dt,9.f);
		if(Dorado<.01f) Dorado=0;
		if(Dagas.IsValid())
		{
			const bool Sube=Fondo || TiempoVortice>=0;
			if(Sube!=Dorada) { Dorada=Sube; Dagas->Mantener(Sube); }
			Dagas->Trazar(!K->EstaMuerto() && (Fondo || Ocupa() || K->Reloj<FinTajo));
		}
		const float C=FMath::FloorToFloat(Carga+.01f);
		if(C==CargaVista && FMath::Abs(Dorado-DoradoVisto)<.01f) return;
		if(C>CargaVista && CargaVista>=0 && Yo()->IsLocallyControlled()) AudioJE::Local(Yo(),TEXT("Eclipse_Chispa"),.16f+.03f*C);
		CargaVista=C;
		DoradoVisto=Dorado;
		for(const auto& M:Pintura) if(M.IsValid())
		{
			M->SetScalarParameterValue(TEXT("Carga"),C);
			M->SetScalarParameterValue(TEXT("Dorado"),Dorado);
		}
	}
	/** La carga se nota en el cuerpo: cuantas mas lleva, mas rayos cortos le corren por encima. */
	void Chispear()
	{
		const int32 N=FMath::FloorToInt(Carga+.01f);
		if(N<1 || TiempoVortice>=0 || K->Reloj<ProximaChispa) return;
		ProximaChispa=K->Reloj+FMath::FRandRange(.8f,1.2f)*FMath::Lerp(.55f,.09f,(N-1)/(GiroJE::Cargas-1.f));
		const FVector D=FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector();
		const FVector A=Yo()->GetActorLocation()+D*27.+FVector(0,0,FMath::FRandRange(-62.f,58.f));
		Rayo(A,A+D.RotateAngleAxis(FMath::FRandRange(60.f,120.f),FVector::UpVector)*24.+FVector(0,0,FMath::FRandRange(-42.f,42.f)),.8f+.06f*N,.13f);
	}
	void Estela(float Dt)
	{
		if(TiempoVortice>=0) return;
		const FVector P=Yo()->GetActorLocation();
		if(!Rastro.IsEmpty() && FVector::Dist(P,Rastro.Last())>700.) Rastro.Reset();	// un salto de sitio no deja estela
		if(K->Reloj>=ProximoRastro) { ProximoRastro=K->Reloj+.03f; Rastro.Add(P); if(Rastro.Num()>9) Rastro.RemoveAt(0); }
		const float V=Yo()->GetVelocity().Size();
		if(V<520.f || Rastro.Num()<4 || K->Reloj<ProximaEstela) return;
		ProximaEstela=K->Reloj+(Rapido() || Lanza==ELanza::Cruza ? .022f : V>690.f ? .045f : .08f);
		const FVector Atras=(Rastro[0]-P).GetSafeNormal(), Lado=FVector::CrossProduct(FVector::UpVector,Atras).GetSafeNormal();
		const FVector Suelto=Lado*FMath::FRandRange(-26.f,26.f)+FVector(0,0,FMath::FRandRange(-78.f,62.f));
		const int32 Hasta=Rapido() ? 0 : V>690.f ? 1 : 3;
		Rayo(P+Atras*24.+Suelto,Rastro[FMath::Min(Hasta,Rastro.Num()-1)]+Suelto+FMath::VRand()*10.,Rapido() ? 1.9f : 1.3f,.2f);
	}

	// ---------- Atravesar ----------
	void Atravesar(AEnemigoJE* E)
	{
		if(!E || Atraviesa.Contains(E)) return;
		Yo()->GetCapsuleComponent()->IgnoreActorWhenMoving(E,true);
		Atraviesa.Add(E);
	}
	void Separar(bool Todos=false)
	{
		const bool Cruza=Lanza==ELanza::Cruza || Rapido();
		for(int32 I=Atraviesa.Num()-1;I>=0;--I)
		{
			auto* E=Atraviesa[I].Get();
			FVector P;
			float R=0;
			// Se vuelve a chocar con el cuando ya no hay ningun solape.
			if(E && !Todos && FEstadoVado::Cuerpo(E,P,R) && (Cruza || FVector::Dist2D(P,Yo()->GetActorLocation())<R+Yo()->GetSimpleCollisionRadius()+6.f)) continue;
			if(E) Yo()->GetCapsuleComponent()->IgnoreActorWhenMoving(E,false);
			Atraviesa.RemoveAtSwap(I);
		}
	}
	/** El aviso y los pasos del invitado no llegan a la vez: durante un tramo suyo vale la posicion que el dice. */
	void Fiar(float Segundos) const
	{
		if(Red() && FEstadoVado::EnOtroEquipo(K)) Red()->Holgar(Segundos,true);
	}
	/** Tramo recto por el suelo. Va como fuente de movimiento: respeta paredes y no depende del tope de velocidad. */
	void Tramo(FName Nombre,const FVector& Hacia,float Velocidad,float Dura,float Sale) const
	{
		auto T=MakeShared<FRootMotionSource_ConstantForce>();
		T->InstanceName=Nombre;
		T->AccumulateMode=ERootMotionAccumulateMode::Override;
		T->Priority=650;
		T->Duration=Dura;
		T->Force=Hacia*Velocidad;
		T->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
		// Sin esto el ultimo cuadro va entero a toda velocidad y a pocos fps se pasa metros. Al frenar justo, la salida se fija aparte.
		T->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
		T->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::SetVelocity;
		T->FinishVelocityParams.SetVelocity=Hacia*Sale;
		Yo()->GetCharacterMovement()->ApplyRootMotionSource(T);
		Fiar(Dura+.45f);
	}

	// ---------- Redoble ----------
	/** Sigue el combo de cuerpo entero. Si despues se mueve sin volver a pegar, suelta la recuperacion y corre. */
	void SeguirCombo()
	{
		if(Combo<0 || K->Reloj<FinCombo) return;
		if(K->Reloj<FinCombo+.6f && Yo()->GetVelocity().Size2D()<140.f) return;
		Combo=-1;
		if(K->Reloj<FinCombo+.6f) if(auto* A=Yo()->GetMesh()->GetAnimInstance()) A->StopSlotAnimation(.16f,TEXT("DefaultSlot"));
	}
	/** Avanza con el golpe: hacia donde se mueve el jugador o, si esta quieto, hacia el rival. No se tira por un borde el solo. */
	void Entrar(const GiroJE::FGolpeCombo& G,const FVector& Centro,float Radio,bool HayBlanco)
	{
		auto* Mov=Yo()->GetCharacterMovement();
		if(!Mov->IsMovingOnGround()) return;
		const FVector Al=(Centro-Pecho()).GetSafeNormal2D(), Pide=Mov->GetCurrentAcceleration().GetSafeNormal2D();
		const float Falta=HayBlanco ? FMath::Max(0.f,float(FVector::Dist2D(Centro,Pecho()))-Radio-105.f) : 1e6f;
		const float Dura=FMath::Min(G.Dura,.30f);
		FVector Hacia=Al;
		float Largo=G.Avance;
		if(!Pide.IsNearlyZero())
		{
			// Con la palanca no pierde velocidad; solo se frena para no pasarse del rival.
			Hacia=Pide;
			Largo=FMath::Max(Largo,640.f*Dura);
			if(FVector::DotProduct(Pide,Al)>.7f) Largo=FMath::Min(Largo,Falta);
		}
		else
		{
			Largo=HayBlanco ? FMath::Min(Largo,Falta) : Largo*.45f;
			const FVector Fin=Pie()+Hacia*(Largo+20.f);
			FHitResult Suelo;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(GiroCombo),false,Yo());
			if(!Mundo()->LineTraceSingleByChannel(Suelo,Fin+FVector(0,0,70),Fin-FVector(0,0,90),ECC_Pawn,Q)) return;
		}
		if(Largo<15.f) return;
		Tramo(TEXT("GiroPaso"),Hacia,Largo/Dura,Dura,Pide.IsNearlyZero() ? 60.f : 420.f);
	}
	void Golpear(bool ConCarga)
	{
		const bool Entero=!ConCarga && !Rapido();
		const int32 Golpe=Ventana>0 ? Paso%(Entero ? 4 : 3) : 0;
		const bool Remate=Golpe==(Entero ? 3 : 2);
		auto* Blanco=Util.Buscar(GiroJE::AlcanceRedoble,34.f);
		FVector Centro=Util.PuntoMira(GiroJE::AlcanceRedoble);
		float Radio=0;
		if(Blanco) FEstadoVado::Cuerpo(Blanco,Centro,Radio);
		else if(FVector::Dist(Centro,Pecho())>GiroJE::AlcanceRedoble) Centro=Pecho()+(Centro-Pecho()).GetSafeNormal()*GiroJE::AlcanceRedoble;
		if(!Rapido()) K->MirarHacia(Centro);
		TWeakObjectPtr<AEnemigoJE> Quien(Blanco);
		auto Tocara=[&](float Cuando,float Dano,int32 Mano)
		{
			K->Despues(Cuando,[Kit=K,Quien,Centro,Dano,Mano,Remate]()
			{
				if(!Kit->bGiro || Kit->EstaMuerto()) return;
				Kit->EstadoGiro->Descargar(Quien.Get(),Centro,Dano,Mano,Remate);
			});
		};
		if(Entero)
		{
			const auto& G=GiroJE::Combo[Golpe];
			static const TCHAR* Nombres[]={TEXT("Giro_Combo1"),TEXT("Giro_Combo2"),TEXT("Giro_Combo3"),TEXT("Giro_Combo4")};
			// Cada clip empieza en la postura donde se corto el anterior; el primero sale de la guardia o de la carrera.
			Tocar(Nombres[Golpe],1.f,Golpe ? .035f : .07f,.14f);
			K->Ocupado=G.Dura;
			Entrar(G,Centro,Radio,Blanco!=nullptr);
			for(int32 I=0;I<G.Toques;++I) Tocara(G.Toque[I].Cuando,G.Toque[I].Dano,G.Toque[I].Mano);
		}
		else
		{
			Tocar(Remate ? TEXT("Giro_Redoble") : Golpe==1 && !ConCarga ? TEXT("Giro_GolpeIzq") : TEXT("Giro_Golpe"),1.f,.03f,.12f);
			K->Ocupado=Remate ? .38f : .21f;
			Tocara(Remate ? .19f : .12f,GiroJE::Redoble[Golpe],Golpe==1 ? 0 : 1);
		}
		Ventana=K->Ocupado+.7f;
		Paso=Remate ? 0 : Golpe+1;
		Pedido=false;
		Sonar(Remate || (Entero && Golpe==2) ? TEXT("Filo_Barrido") : TEXT("Filo_Ligero"),Pecho(),.45f);
	}
	void Descargar(AEnemigoJE* E,FVector Centro,float Dano,int32 Vara,bool Remate)
	{
		FVector P;
		float R=0;
		const FVector Punta=Dagas.IsValid() ? Dagas->Punta(Vara) : Pecho();
		if(E && FEstadoVado::Cuerpo(E,P,R) && FVector::Dist(P,Pecho())-R<GiroJE::AlcanceRedoble+120.f && !Util.Tapado(Pecho(),P)) Centro=P;
		else E=nullptr;
		Descarga(Punta,Centro,Remate ? 3.4f : 2.4f,Remate ? .24f : .17f);
		if(!E) return;
		const float Fuerza=Potencia();
		Anotar(Remate ? TEXT("remate") : TEXT("golpe"),Util.Pegar(E,Dano*Fuerza,EtiquetasJE::Ataque_Ligero.GetTag(),Remate ? GiroJE::AturdeRedoble : 0.f,0,Pecho()));
		Sonar(TEXT("Eclipse_Chispa"),Centro,.5f);
		if(!Remate) return;
		// El ultimo salta a dos mas.
		int32 Saltos=0;
		TArray<AEnemigoJE*> Cerca;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
			if(*It!=E && FEstadoVado::Cuerpo(*It,P,R) && FVector::Dist(P,Centro)-R<GiroJE::SaltoRedoble && !Util.Tapado(Centro,P)) Cerca.Add(*It);
		for(auto* Otro:Cerca)
		{
			if(!FEstadoVado::Cuerpo(Otro,P,R)) continue;
			Descarga(Centro,P,2.2f,.24f);
			Util.Pegar(Otro,GiroJE::Redoble[0]*Fuerza,EtiquetasJE::Ataque_Ligero.GetTag(),GiroJE::AturdeRedoble*.6f,0,Centro);
			if(++Saltos>=2) break;
		}
	}

	// ---------- Doble quiebro ----------
	void Quebrar(const FVector& Hacia)
	{
		auto* C=Yo();
		FVector D=Hacia.GetSafeNormal2D();
		// La direccion pedida no viaja: el anfitrion usa la aceleracion con que se mueve el invitado.
		if(FEstadoVado::EnOtroEquipo(K)) if(const FVector A=C->GetCharacterMovement()->GetCurrentAcceleration().GetSafeNormal2D(); !A.IsNearlyZero()) D=A;
		--Quiebros;
		if(Repone<=0) Repone=GiroJE::RecargaQuiebro;
		if(K->Movimiento) K->Movimiento->BloquearGiro(.2f);
		C->SetActorRotation(FRotator(0,D.Rotation().Yaw,0));
		const FVector Antes=Pecho();
		Tramo(TEXT("GiroQuiebro"),D,GiroJE::LargoQuiebro/GiroJE::Quiebro,GiroJE::Quiebro,Rapido() ? GiroJE::VelFondo : 620.f);
		Tocar(TEXT("Giro_Quiebro"),1.25f,.02f,.12f);
		// El combo vuelve a empezar: los demas golpes nacen a media vuelta y desde el quiebro entrarian de golpe.
		Ventana=0;
		Paso=0;
		K->Invulnerable=FMath::Max(K->Invulnerable,.30f);
		K->bVentanaEsquiva=true;
		K->bPremioEsquiva=false;
		K->CdEsquivar=Quiebros>0 ? .06f : Repone;
		K->Ocupado=GiroJE::Quiebro;
		FinQuiebro=K->Reloj+GiroJE::Quiebro+.04f;
		K->Avisar(EtiquetasJE::Evento_Esquivar);
		Carga=FMath::Min(GiroJE::Cargas,Carga+.5f);
		Sonar(TEXT("Archer_Blink"),Antes,.4f);
		K->Despues(GiroJE::Quiebro,[Kit=K,Antes]()
		{
			if(!Kit->bGiro || Kit->EstaMuerto()) return;
			auto& G=*Kit->EstadoGiro;
			for(int32 I=0;I<3;++I) G.Descarga(Antes+FVector(0,0,44-48*I),G.Pecho()+FVector(0,0,30-44*I),1.7f,.2f);
		});
	}

	// ---------- A fondo ----------
	void Soltarse()
	{
		Fondo=true;
		RestaFondo=GiroJE::DuraFondo;
		CambioFondo=K->Reloj;
		PuntoFondo=Yo()->GetActorLocation();
		K->CdPaso=K->Enfriamiento(GiroJE::RecargaFondo);
		Rozados.Reset();
		Fiar(1.f);
		Arrancar();
		Emitir(ETrazo::Fondo,0,Pecho());
		Sonar(TEXT("Eclipse_Impulso"),Pecho(),.8f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		Anotar(TEXT("fondo"),1);
	}
	void Arrancar()
	{
		Anillo(Pie()+FVector(0,0,14),40,260,.3f);
		for(int32 I=0;I<6;++I) Rayo(Pecho(),Pecho()+FVector(130,0,FMath::FRandRange(-70.f,90.f)).RotateAngleAxis(60*I,FVector::UpVector),1.8f,.25f);
	}
	void Frenar()
	{
		if(Fondo) CambioFondo=K->Reloj;
		Fondo=false;
		RestaFondo=0;
		if(K->Movimiento) K->Movimiento->bFondo=false;
	}
	/** El anfitrion manda si va a fondo: una pulsacion perdida no deja a cada equipo con una idea distinta. */
	void AcordarFondo()
	{
		auto* R=Red();
		if(!R) return;
		if(Manda()) { if(R->FondoGiro!=Fondo) { R->FondoGiro=Fondo; R->ForceNetUpdate(); } }
		else if(Util.Ajeno()) Fondo=R->FondoGiro;
		else if(Fondo && !R->FondoGiro && K->Reloj-CambioFondo>.9f) Frenar();
	}
	void Correr(float Dt)
	{
		if(Fondo && ((RestaFondo-=Dt)<=0 || K->bPasajero || K->bEmpujaCarga || K->ManosOcupadas()>=2)) Frenar();
		AcordarFondo();
		if(K->Movimiento) K->Movimiento->bFondo=Fondo;
		if(!Fondo) return;
		// Mientras se mueve vale su posicion. Parado no hace falta, y tras un traslado del anfitrion Confiar espera un segundo.
		if(FEstadoVado::EnOtroEquipo(K) && (Yo()->GetVelocity().Size()>50. || !Yo()->GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero())) Red()->Confiar();
		// Todo lo recorrido desde el cuadro anterior: con un tiron pasaria de largo sin rozar. Un traslado no cuenta.
		const FVector Ahora=Yo()->GetActorLocation(), Antes=FVector::Dist(Ahora,PuntoFondo)<700. ? PuntoFondo : Ahora;
		PuntoFondo=Ahora;
		// Si al anfitrion le llegan varios pasos juntos, su copia choca con el rival y marca velocidad cero aunque el invitado ya paso.
		const float V=FMath::Max(Yo()->GetVelocity().Size2D(),FVector::Dist2D(Antes,Ahora)/FMath::Max(Dt,.001f));
		if(V<700.f) return;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector P;
			float R;
			if(!FEstadoVado::Cuerpo(*It,P,R)) continue;
			const float D=FVector::Dist2D(P,FMath::ClosestPointOnSegment(P,Antes,Ahora))-R;
			if(D>150.f || FMath::Abs(P.Z-Ahora.Z)>R+130.f) continue;
			Atravesar(*It);
			float& Hasta=Rozados.FindOrAdd(*It);
			if(D>70.f || K->Reloj<Hasta) continue;
			Hasta=K->Reloj+.6f;
			Descarga(Pecho(),P,2.f,.2f);
			Anotar(TEXT("roce"),Util.Pegar(*It,GiroJE::DanoFondo*Potencia(),EtiquetasJE::Ataque_Habilidad.GetTag(),.35f,0,Pecho()));
		}
	}

	// ---------- Punta de lanza ----------
	void Apuntar()
	{
		FVector Ojo,Mira;
		Util.Camara(Ojo,Mira);
		RumboLanza=Mira.GetSafeNormal2D();
		if(auto* E=Util.Buscar(GiroJE::LargoLanza,14.f)) { FVector P; float R; if(FEstadoVado::Cuerpo(E,P,R)) RumboLanza=(P-Pecho()).GetSafeNormal2D(); }
		if(RumboLanza.IsNearlyZero()) RumboLanza=Yo()->GetActorForwardVector();
		Lanza=ELanza::Prepara;
		TiempoLanza=0;
		PuntoLanza=Pecho();
		Clavados.Reset();
		FuerzaLanza=GiroJE::DanoLanza+GiroJE::LanzaPorCarga*FMath::FloorToFloat(Carga+.01f);
		Yo()->SetActorRotation(FRotator(0,RumboLanza.Rotation().Yaw,0));
		if(K->Movimiento) { K->Movimiento->CortarSprint(); K->Movimiento->BloquearGiro(.6f); }
		// Desde la preparacion: si la tecla llega tarde, los primeros pasos del tramo ya vienen de camino.
		Fiar(.9f);
		Unir(true);
		Tocar(TEXT("Giro_Lanza"),1.f,.04f,.16f);
		K->Ocupado=.6f;
		K->CdPicada=K->Enfriamiento(GiroJE::RecargaLanza);
		Sonar(TEXT("Filo_Carga"),Pecho(),.5f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
	}
	void Cruzar(float Dt)
	{
		if(Lanza==ELanza::Nada) return;
		TiempoLanza+=Dt;
		auto* C=Yo();
		constexpr float Espera=.18f, Dura=.2f;
		if(Lanza==ELanza::Prepara)
		{
			C->GetCharacterMovement()->Velocity*=FMath::Exp(-14.f*Dt);
			if(TiempoLanza<Espera) return;
			Lanza=ELanza::Cruza;
			// El invitado puede llegar ya lanzado si el anfitrion dio un tiron: entonces cuenta desde donde se preparo.
			if(!FEstadoVado::EnOtroEquipo(K)) PuntoLanza=Pecho();
			K->Invulnerable=FMath::Max(K->Invulnerable,Dura+.08f);
			for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
			{
				FVector P;
				float R;
				if(FEstadoVado::Cuerpo(*It,P,R) && FMath::PointDistToSegment(P,PuntoLanza,PuntoLanza+RumboLanza*(GiroJE::LargoLanza+80.))<R+90.f) Atravesar(*It);
			}
			Tramo(TEXT("GiroLanza"),RumboLanza,GiroJE::LargoLanza/Dura,Dura,350.f);
			if(!K->SinRecargaLab) Carga=0;
			Sonar(TEXT("Filo_Salida"),PuntoLanza,.7f);
			return;
		}
		const FVector Ahora=Pecho();
		if(Clavados.Num()<GiroJE::BlancosLanza)
		{
			TArray<AEnemigoJE*> Toca;
			for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
			{
				FVector A,B,P,Q;
				float R;
				if(Clavados.Contains(*It) || !It->EstaVivo() || !It->CuerpoGolpeJE(A,B,R)) continue;
				FMath::SegmentDistToSegmentSafe(PuntoLanza,Ahora+RumboLanza*90.,A,B,P,Q);
				if(FVector::Dist(P,Q)<R+50.f) Toca.Add(*It);
			}
			for(auto* E:Toca)
			{
				if(Clavados.Num()>=GiroJE::BlancosLanza) break;
				Clavados.Add(E);
				FVector P;
				float R=0;
				if(FEstadoVado::Cuerpo(E,P,R)) Descarga(P-RumboLanza*70.,P+RumboLanza*130.,3.2f,.26f);
				Anotar(TEXT("lanza"),Util.Pegar(E,FuerzaLanza,EtiquetasJE::Ataque_Habilidad.GetTag(),.5f,0,PuntoLanza));
			}
		}
		Rayo(PuntoLanza,Ahora,2.4f,.24f);
		PuntoLanza=Ahora;
		// Termina cuando acaba el tramo, no por reloj: en un cuadro largo volveria a chocar con quien esta atravesando.
		const bool Sigue=C->GetCharacterMovement()->GetRootMotionSource(TEXT("GiroLanza")).IsValid() && TiempoLanza<Espera+Dura+.6f;
		if(!Sigue && TiempoLanza>=Espera+Dura) FinLanza();
	}
	void FinLanza()
	{
		if(Lanza==ELanza::Nada) return;
		Lanza=ELanza::Nada;
		K->Ocupado=FMath::Min(K->Ocupado,.14f);
		K->Despues(.18f,[Kit=K](){ if(Kit->bGiro && Kit->EstadoGiro->Lanza==ELanza::Nada && !Kit->EstadoGiro->Cae) Kit->EstadoGiro->Unir(false); });
	}

	// ---------- Taladro ----------
	void Barrenar()
	{
		Cae=true;
		TiempoCae=0;
		Unir(true);
		Fiar(2.2f);
		Tocar(TEXT("Giro_Taladro"),1.f,.05f,.08f);
		K->Ocupado=2.f;
		K->CdPicada=K->Enfriamiento(GiroJE::RecargaTaladro);
		Sonar(TEXT("Filo_Picada"),Pecho(),.7f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
	}
	void FinCaida()
	{
		if(!Cae) return;
		Cae=false;
		K->Ocupado=0;
		Unir(false);
		if(auto* A=Yo()->GetMesh()->GetAnimInstance()) A->StopSlotAnimation(.1f,TEXT("DefaultSlot"));
	}
	void Caer(float Dt)
	{
		if(!Cae) return;
		auto* Mov=Yo()->GetCharacterMovement();
		TiempoCae+=Dt;
		if(K->bPasajero || K->bEmpujaCarga || TiempoCae>1.8f) { FinCaida(); return; }
		if(Mov->IsMovingOnGround())
		{
			const float Fuerza=GiroJE::DanoTaladro*Potencia();
			FinCaida();
			K->Ocupado=.28f;
			Mov->Velocity=FVector::ZeroVector;
			Tocar(TEXT("Giro_Impacto"),1.f,.02f,.18f);
			Anotar(TEXT("taladro"),Util.Barrer(Pie(),GiroJE::RadioTaladro,Fuerza,GiroJE::AturdeTaladro));
			Estallar(Pie(),GiroJE::RadioTaladro);
			Sonar(TEXT("Filo_Martillo"),Pie(),.7f);
			return;
		}
		K->Invulnerable=FMath::Max(K->Invulnerable,.12f);
		// Un instante suspendido y despues a plomo hacia el rival de debajo o el punto de la mira.
		if(TiempoCae<.12f) { Mov->Velocity=FVector(0,0,60); return; }
		FVector Lado=FVector::ZeroVector;
		if(auto* E=Util.Buscar(1100.f,24.f)) { FVector P; float R; if(FEstadoVado::Cuerpo(E,P,R)) Lado=(P-Pecho())*FVector(1,1,0)*5.; }
		else Lado=Yo()->GetControlRotation().Vector().GetSafeNormal2D()*260.;
		Lado=Lado.GetClampedToMaxSize(900.);
		Mov->Velocity=FVector(Lado.X,Lado.Y,-2500);
		Espiral();
	}
	void Espiral()
	{
		const float A=K->Reloj*24.f;
		for(int32 I=0;I<2;++I)
		{
			const FVector D(FMath::Cos(A+PI*I),FMath::Sin(A+PI*I),0);
			Rayo(Pecho()+D*46.+FVector(0,0,-70),Pecho()+FVector(-D.Y,D.X,0)*58.+FVector(0,0,70),1.6f,.12f);
		}
	}

	// ---------- Imagen ----------
	void Dejar()
	{
		auto* C=Yo();
		Reflejar(C->GetActorLocation());
		Emitir(ETrazo::Imagen,0,LugarImagen);
		K->CdHumo=K->Enfriamiento(GiroJE::RecargaImagen);
		K->Invulnerable=FMath::Max(K->Invulnerable,.25f);
		if(Manda())
		{
			int32 N=0;
			for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
				if(It->EstaVivo() && FVector::Dist(It->GetActorLocation(),LugarImagen)<GiroJE::AtraeImagen) { It->Despistar(C,LugarImagen,GiroJE::VidaImagen); ++N; }
			Anotar(TEXT("imagen"),N);
		}
		Sonar(TEXT("Archer_Espejo"),LugarImagen,.7f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
	}
	void Reflejar(const FVector& Lugar)
	{
		auto* C=Yo();
		Borrar();
		LugarImagen=Lugar;
		if(auto* M=NewObject<UPoseableMeshComponent>(C))
		{
			M->SetSkinnedAssetAndUpdate(C->GetMesh()->GetSkeletalMeshAsset());
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCanEverAffectNavigation(false);
			M->SetCastShadow(false);
			M->SetupAttachment(C->GetRootComponent());
			M->SetAbsolute(true,true,true);
			M->RegisterComponent();
			M->SetWorldTransform(C->GetMesh()->GetComponentTransform()*FTransform(Lugar-C->GetActorLocation()));
			M->CopyPoseFromSkeletalComponent(C->GetMesh());
			for(int32 I=0;I<M->GetNumMaterials();++I) M->SetMaterial(I,AzulFijo.Get());
			Imagen=M;
		}
		RestaImagen=GiroJE::VidaImagen;
		ProximaImagen=0;
		Anillo(LugarImagen-FVector(0,0,C->GetSimpleCollisionHalfHeight()-14),30,170,.25f);
	}
	void Borrar()
	{
		if(Imagen.IsValid()) Imagen->DestroyComponent();
		Imagen.Reset();
		RestaImagen=0;
	}
	void Aguardar(float Dt)
	{
		if(RestaImagen<=0) return;
		RestaImagen-=Dt;
		if(K->Reloj>=ProximaImagen)
		{
			ProximaImagen=K->Reloj+.09f;
			const FVector A=LugarImagen+FMath::VRand()*FVector(44,44,80);
			Rayo(A,A+FMath::VRand()*FMath::FRandRange(40.f,90.f),1.1f,.14f);
		}
		if(RestaImagen>0) return;
		const FVector Suelo=LugarImagen-FVector(0,0,Yo()->GetSimpleCollisionHalfHeight());
		Borrar();
		if(!Util.Ajeno()) Anotar(TEXT("imagen_estalla"),Util.Barrer(Suelo,GiroJE::RadioImagen,GiroJE::DanoImagen*Potencia(),.8f));
		// Cada copia lleva su propia cuenta de la imagen y la hace estallar sola.
		const TGuardValue<bool> Solo(Callado,true);
		Estallar(Suelo,GiroJE::RadioImagen);
	}

	// ---------- Vortice ----------
	bool Rodear()
	{
		auto* E=Util.Buscar(GiroJE::AlcanceVortice,17.f);
		FVector P;
		float R=0;
		if(!E || !FEstadoVado::Cuerpo(E,P,R)) { K->Mensaje(TEXT("Apunta a un enemigo"),FLinearColor(1.f,.6f,.35f),.9f); return false; }
		Envolver(E,P,E->GetActorLocation(),R+125.f);
		if(auto* V=Red(); V && Manda())
		{
			auto& S=V->VorticeGiro;
			S.Numero=S.Numero==255 ? 1 : S.Numero+1;
			S.Activo=true;
			S.Quien=E;
			S.Centro=CentroVortice;
			S.Sitio=SitioPresa;
			S.Radio=RadioOrbita;
			V->ForceNetUpdate();
		}
		Fiar(GiroJE::Vortice+.5f);
		K->MirarHacia(P);
		K->Ocupado=GiroJE::Vortice+.3f;
		K->CdCirculo=K->Enfriamiento(GiroJE::RecargaVortice);
		Sonar(TEXT("Eclipse_Raudal"),P,.9f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		return true;
	}
	void Envolver(AEnemigoJE* E,const FVector& P,const FVector& Sitio,float Radio)
	{
		auto* C=Yo();
		Presa=E;
		SitioPresa=Sitio;
		CentroVortice=P;
		RadioOrbita=Radio;
		TiempoVortice=0;
		Confirmado=false;
		ProximoPulso=.25f;
		MallaAntes=C->GetMesh()->GetComponentLocation();
		const FVector D=C->GetActorLocation()-P;
		FaseVortice=FMath::Atan2(D.Y,D.X);
		const auto* Datos=E ? E->DatosVivos() : nullptr;
		Alza=Datos && Datos->Tipo!=ETipoEnemigoJE::Jefe && Datos->ResistenciaEmpuje<.7f && !E->EnVuelo();
		// La capsula se queda en su sitio y solo corre el cuerpo: asi la camara no da vueltas.
		if(!Util.Ajeno())
		{
			auto* Mov=C->GetCharacterMovement();
			Mov->StopMovementImmediately();
			// Por red el modo de movimiento tiene que coincidir en los dos equipos: ahi basta con velocidad cero (Factor) y sin salto.
			if(Red()) Mov->SetJumpAllowed(false);
			else Mov->DisableMovement();
		}
		Tocar(TEXT("Giro_Fondo"),1.f,.04f,.12f,8);
	}
	/** El vortice confirmado por el anfitrion. El invitado que lo adelanto toma su blanco, o lo suelta si no hubo tal. */
	void SeguirVortice()
	{
		const auto* R=Red();
		if(!R || Manda()) return;
		const auto& V=R->VorticeGiro;
		if(V.Numero!=VorticeVisto)
		{
			VorticeVisto=V.Numero;
			if(V.Activo)
			{
				auto* E=Cast<AEnemigoJE>(V.Quien);
				if(TiempoVortice<0)
				{
					Envolver(E,V.Centro,V.Sitio,V.Radio);
					if(!Util.Ajeno()) K->Ocupado=GiroJE::Vortice+.3f;
				}
				Presa=E;
				CentroVortice=V.Centro;
				SitioPresa=V.Sitio;
				RadioOrbita=V.Radio;
				Confirmado=true;
			}
		}
		if(TiempoVortice<0 || (Confirmado ? V.Activo : TiempoVortice<.9f)) return;
		if(Confirmado && TiempoVortice>GiroJE::Vortice-.4f) Rematar();
		else FinVortice();
	}
	void Bajar()
	{
		if(auto* E=Presa.Get(); E && Alza && Manda()) E->SetActorLocation(SitioPresa);
		Alza=false;
	}
	void FinVortice()
	{
		if(TiempoVortice<0) return;
		TiempoVortice=-1.f;
		if(auto* R=Red(); R && Manda()) { R->VorticeGiro.Activo=false; R->ForceNetUpdate(); }
		Bajar();
		Presa.Reset();
		auto* C=Yo();
		C->GetMesh()->SetRelativeLocationAndRotation(C->GetBaseTranslationOffset(),C->GetBaseRotationOffset());
		if(Red()) C->GetCharacterMovement()->SetJumpAllowed(true);
		else if(C->GetCharacterMovement()->MovementMode==MOVE_None) C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		if(auto* A=C->GetMesh()->GetAnimInstance()) A->StopSlotAnimation(.1f,TEXT("DefaultSlot"));
		K->Ocupado=.15f;
	}
	void Girar(float Dt)
	{
		if(TiempoVortice<0) return;
		auto* C=Yo();
		TiempoVortice+=Dt;
		if(K->bPasajero || K->bEmpujaCarga) { FinVortice(); return; }
		K->Invulnerable=FMath::Max(K->Invulnerable,.2f);
		auto* E=Presa.Get();
		if(E && !E->EstaVivo()) { Bajar(); Presa.Reset(); E=nullptr; }
		const float T=TiempoVortice/GiroJE::Vortice;
		if(E && Manda())
		{
			E->Aturdir(.35f);
			if(Alza) E->SetActorLocation(SitioPresa+FVector(0,0,150.f*FMath::Sin(FMath::Clamp(T*1.1f,0.f,1.f)*HALF_PI)*FMath::Clamp((1.f-T)*12.f,0.f,1.f)));
		}
		// Dos vueltas y media por segundo. Entra desde donde estaba.
		FaseVortice+=Dt*2.f*PI*2.5f;
		const FVector D(FMath::Cos(FaseVortice),FMath::Sin(FaseVortice),0);
		FVector Aqui=CentroVortice+D*RadioOrbita;
		Aqui.Z=SitioPresa.Z+2.f;
		Aqui=FMath::Lerp(MallaAntes,Aqui,FMath::SmoothStep(0.f,.14f,TiempoVortice));
		const FVector Tangente(-D.Y,D.X,0);
		// En la pantalla del companero el suavizado de red devolveria la malla a la capsula en este mismo cuadro.
		if(Red()) C->GetCharacterMovement()->bNetworkSmoothingComplete=true;
		C->GetMesh()->SetWorldLocationAndRotation(Aqui,FRotator(0,Tangente.Rotation().Yaw,0).Quaternion()*C->GetBaseRotationOffset());
		if(K->Reloj>=ProximaEstela)
		{
			ProximaEstela=K->Reloj+.03f;
			for(int32 I=0;I<2;++I)
			{
				const float Atras=FMath::FRandRange(.5f,1.1f), Z=FMath::FRandRange(15.f,170.f);
				Rayo(Aqui+FVector(0,0,Z),CentroVortice*FVector(1,1,0)+FVector(FMath::Cos(FaseVortice-Atras),FMath::Sin(FaseVortice-Atras),0)*RadioOrbita+FVector(0,0,Aqui.Z+Z+FMath::FRandRange(-20.f,20.f)),1.9f,.2f);
			}
		}
		if(TiempoVortice>=ProximoPulso)
		{
			ProximoPulso+=.25f;
			const FVector Suelo(CentroVortice.X,CentroVortice.Y,SitioPresa.Z);
			Anillo(Suelo+FVector(0,0,20+100*T),GiroJE::RadioVortice*.7f,RadioOrbita,.28f);
			TArray<AEnemigoJE*> Todos;
			for(TActorIterator<AEnemigoJE> It(Mundo());It;++It) if(It->EstaVivo() && (Manda() || *It==E)) Todos.Add(*It);
			for(auto* Otro:Todos)
			{
				const FVector Falta=(Suelo-Otro->GetActorLocation())*FVector(1,1,0);
				if(Otro==E) { Rayo(Aqui+FVector(0,0,90),CentroVortice+FVector(0,0,Alza ? 110 : 0),2.f,.16f); if(Manda()) Anotar(TEXT("vortice"),Util.Pegar(E,GiroJE::PulsoVortice*Potencia(),EtiquetasJE::Ataque_Habilidad.GetTag(),0,1.f,Suelo)); continue; }
				if(Falta.Size()>GiroJE::RadioVortice || FMath::Abs(Otro->GetActorLocation().Z-Suelo.Z)>260.) continue;
				if(Falta.Size()>RadioOrbita) Otro->Arrastrar(Falta.GetSafeNormal()*FMath::Min(Falta.Size()*5.,1300.));
				else Util.Pegar(Otro,GiroJE::PulsoVortice*Potencia(),EtiquetasJE::Ataque_Habilidad.GetTag(),.2f,1.f,Suelo);
			}
		}
		// La copia del companero va un poco atrasada: su final lo da el anfitrion.
		if(TiempoVortice>=GiroJE::Vortice+(Util.Ajeno() ? .3f : 0.f)) Rematar();
	}
	void Rematar()
	{
		const TGuardValue<bool> Solo(Callado,true);	// cada copia pinta su final
		const FVector Suelo(CentroVortice.X,CentroVortice.Y,SitioPresa.Z);
		FinVortice();
		if(Manda()) Anotar(TEXT("vortice_fin"),Util.Barrer(Suelo,FMath::Max(330.f,RadioOrbita+120.f),GiroJE::DanoVortice*(1.f+GiroJE::PorCarga*GiroJE::Cargas),1.f));
		Estallar(Suelo,FMath::Max(330.f,RadioOrbita+120.f));
		Descarga(Suelo+FVector(0,0,620),Suelo,4.5f,.3f);
		Sonar(TEXT("Filo_Martillo"),Suelo,.7f);
	}

	// ---------- Cada cuadro ----------
	void Avanzar(float Dt)
	{
		Ventana=FMath::Max(0.f,Ventana-Dt);
		if(Ventana<=0) Paso=0;
		SeguirCombo();
		if(Quiebros<2 && (Repone-=Dt)<=0) { ++Quiebros; Repone=Quiebros<2 ? GiroJE::RecargaQuiebro : 0.f; }
		if(K->EstaMuerto()) { Cortar(); Carga=0; }
		Correr(Dt);
		Cruzar(Dt);
		Caer(Dt);
		Aguardar(Dt);
		SeguirVortice();
		Girar(Dt);
		Separar();
		Cargar(Dt);
		if(!K->EstaMuerto()) { Estela(Dt); Chispear(); }
		Pintar(Dt);
		MoverPlacas(Dt);
		if(!Red()) return;
		Util.Conciliar();
		if(Manda() && !Red()->TrazosVado.IsEmpty())
		{
			Red()->VerVado(Red()->TrazosVado);
			Red()->TrazosVado.Reset();
		}
	}
	/** Giro de otro jugador visto desde el invitado: solo dibuja, con los avisos del anfitrion y su velocidad. */
	void AvanzarAjeno(float Dt)
	{
		// El kit del companero no se entera de que cayo: aqui lo dice su vida.
		const bool Caido=K->EstaMuerto() || (Red() && Red()->Salud<=0);
		if(Caido) { Cortar(); Carga=0; }
		SeguirCombo();
		AcordarFondo();
		if(Lanza!=ELanza::Nada)
		{
			TiempoLanza+=Dt;
			if(Lanza==ELanza::Prepara && TiempoLanza>=.18f) { Lanza=ELanza::Cruza; PuntoLanza=Pecho(); Carga=0; }
			if(Lanza==ELanza::Cruza) { Rayo(PuntoLanza,Pecho(),2.4f,.24f); PuntoLanza=Pecho(); }
			if(TiempoLanza>.45f) Lanza=ELanza::Nada;
		}
		if(Cae)
		{
			TiempoCae+=Dt;
			if(TiempoCae>1.8f) Cae=false;
			else if(TiempoCae>.12f) Espiral();
		}
		if(Unida && Lanza==ELanza::Nada && !Cae && (SinUnir+=Dt)>.2f) Unir(false);
		Aguardar(Dt);
		SeguirVortice();
		Girar(Dt);
		Cargar(Dt);
		if(!Caido) { Estela(Dt); Chispear(); }
		Pintar(Dt);
		MoverPlacas(Dt);
	}
	void VerTrazos(const TArray<FTrazoVado>& Trazos)
	{
		// Al dueno le sobra: lo suyo ya lo adelanto.
		if(!Util.Ajeno()) return;
		for(const auto& T:Trazos) switch(ETrazo(T.Tipo))
		{
		case ETrazo::Gesto:
			if(const TCHAR* N=Gesto(T.Cual))
			{
				Tocar(N,T.A,T.B,T.C);
				if(T.Cual==3) FinQuiebro=K->Reloj+GiroJE::Quiebro+.04f;
				if(T.Cual==4) { Lanza=ELanza::Prepara; TiempoLanza=0; Unir(true); }
				if(T.Cual==5) { Cae=true; TiempoCae=0; Unir(true); }
				if(T.Cual==6) Cae=false;
			}
			break;
		case ETrazo::Sonido: if(const TCHAR* N=Ruido(T.Cual)) AudioJE::Mundo(Yo(),N,T.Lugar,T.A); break;
		case ETrazo::Descarga: Descarga(T.Lugar,FVector(T.Lugar)+FVector(T.Frente)*FMath::Min(T.A,2000.f),T.B,T.C); break;
		case ETrazo::Estalla: Estallar(T.Lugar,T.A); break;
		case ETrazo::Fondo: Arrancar(); break;
		case ETrazo::Imagen: Reflejar(T.Lugar); break;
		}
	}
	void Acciones(bool Libre,int32 Manos,bool Golpe,bool NuevoGolpe,bool Fuerte,bool Copia,bool Corre,bool Remolino)
	{
		if(!Libre || Manos>=2) { Serie=Pedido=false; return; }
		if(!Manos && Corre && K->CdPaso<=0 && !Ocupa()) Soltarse();
		if(!Manos && Copia && K->CdHumo<=0 && !Ocupa()) Dejar();
		const bool Pronto=K->Ocupado<=0 && !Ocupa();
		if(!Manos && Pronto)
		{
			if(Remolino && K->CdCirculo<=0 && Rodear()) return;
			if(Fuerte && K->CdPicada<=0) { if(Yo()->GetCharacterMovement()->IsFalling()) Barrenar(); else Apuntar(); return; }
		}
		if(NuevoGolpe) Serie=Pedido=true;
		if(!Golpe) Serie=false;
		if(Pronto && (Pedido || Serie)) Golpear(Manos>0);
	}
	/** Corta lo que este a medias, sin efectos. */
	void Cortar()
	{
		Serie=Pedido=false;
		Combo=-1;
		Frenar();
		if(Lanza!=ELanza::Nada) { Lanza=ELanza::Nada; Unir(false); }
		if(Cae) FinCaida();
		FinVortice();
		Borrar();
	}
	/** Al cambiar de personaje o al terminar no queda nada de Giro en el mundo. */
	void Recoger()
	{
		if(!Yo() || !Yo()->GetMesh()) return;
		Cortar();
		Separar(true);
		for(auto& C:Chispas) { C.Vida=0; if(C.Pieza.IsValid()) C.Pieza->SetVisibility(false); }
		for(auto& A:Anillos) { A.Vida=0; if(A.Pieza.IsValid()) A.Pieza->SetVisibility(false); }
		for(auto& V:Varas) if(V.IsValid()) V->SetVisibility(false);
		if(Dagas.IsValid()) Dagas->Ver(false);
		Pintura.Reset();
		Rastro.Reset();
		Carga=Dorado=0;
	}
};

void UKitFilo::VerTrazosVado(const TArray<FTrazoVado>& Trazos)
{
	if(bVado && Vado) Vado->VerTrazos(Trazos);
	else if(bGiro && EstadoGiro) EstadoGiro->VerTrazos(Trazos);
	else VerTrazosBrasa(Trazos);
}
bool UKitFilo::CuerpoEnteroGiro() const { return bGiro && EstadoGiro && (EstadoGiro->Ocupa() || Reloj<EstadoGiro->FinQuiebro || (EstadoGiro->Combo>=0 && Reloj<EstadoGiro->FinCombo)); }
bool UKitFilo::AFondoGiro() const { return bGiro && EstadoGiro && EstadoGiro->Fondo; }
float UKitFilo::CargaGiro() const { return bGiro && EstadoGiro ? EstadoGiro->Carga : 0.f; }
