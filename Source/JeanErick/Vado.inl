// Vado, el navegante de niebla (PROVISIONAL). Lo incluye KitFilo.cpp. Las habilidades son las de la lamina 2 (Docs/Vado.md).
// En la patrulla online el anfitrion decide dano, puertas, saltos y esperas. El invitado que juega a Vado adelanta gestos y
// aros; al companero le llegan los efectos ya confirmados (Emitir y VerTrazos). Las puertas van como estado en AExploradorVeta.
struct FEstadoVado
{
	/** Medio Aro con su fondo turquesa y los jirones cobrizos del borde. */
	struct FPortal
	{
		TWeakObjectPtr<UStaticMeshComponent> Aro, Fondo, Jirones;
		FVector Lugar=FVector::ZeroVector, Frente=FVector::ForwardVector;
		float Tam=1, Edad=0, Vida=0;
	};
	/** Antebrazo que sale por un aro. Crece desde el plano del portal. */
	struct FBrazo
	{
		TWeakObjectPtr<UStaticMeshComponent> Pieza;
		FVector Lugar, Hacia;
		float Tam=1, Edad=0, Golpe=.16f, Vida=0;
	};
	enum EPortal { PuertaA, PuertaB, Mano, Lejos, EscudoA, EscudoB, CaeA, CaeB, Cruce0, NumPortales=Cruce0+6 };
	enum class ECaida : uint8 { Nada, Entrando, Cayendo };
	struct FDevuelta
	{
		TWeakObjectPtr<UStaticMeshComponent> Bola, Cola;
		TWeakObjectPtr<AEnemigoJE> Marca;
		FVector P, V;
		float Dano=0, Vida=2.f, Espera=.16f;
	};
	/** Lo que se cuenta al companero. Aro y Puno son el efecto tal cual; el resto lo termina su propia copia. */
	enum class ETrazo : uint8 { Aro, Puno, Gesto, Nube, Sonido, Cierre, Escudo, FinEscudo, Niebla, Devuelta, Impacto, Cruceta, Cruce };
	struct FCruce
	{
		TWeakObjectPtr<UKitFilo> Quien;
		bool Dentro=true;
	};

	UKitFilo* K=nullptr;
	FPortal Portales[NumPortales];
	FBrazo Brazos[8];
	TWeakObjectPtr<UStaticMeshComponent> AroEspalda, AgujaVisor;
	TStrongObjectPtr<UStaticMesh> Punos[2];
	TMap<FName,TStrongObjectPtr<UAnimSequence>> Clips;
	FTransform SitioAguja;
	float Aguja=25.f;
	int32 Paso=0;
	float Ventana=0, FinDesvio=-1.f, ProximaBruma=0;
	bool Pedido=false, Serie=false;
	// Cierre: los dos aros se juntan sobre el blanco.
	TWeakObjectPtr<AEnemigoJE> Presa;
	FVector CentroPresa=FVector::ZeroVector, LadoPresa=FVector::RightVector;
	float RadioPresa=60, TiempoCierre=-1.f;
	// Caida.
	ECaida Caida=ECaida::Nada;
	FVector Aterriza=FVector::ZeroVector, Boquete=FVector::ZeroVector;
	float TiempoCaida=0;
	// Niebla.
	FVector Huida=FVector::ZeroVector;
	float TiempoNiebla=0;
	bool SinCuerpo=false;
	TArray<FDevuelta> Devueltas;
	TArray<FCruce> Cruces;
	FVector CentroPuerta[2]={FVector::ZeroVector,FVector::ZeroVector};
	FVector FrentePuerta[2]={FVector::ForwardVector,FVector::ForwardVector};
	/** Paso doble: 0 nada, 1 la primera, 2 conectadas. */
	int32 Abiertas=0;
	// Patrulla online.
	int32 ZonaVista=-1;
	float EsperaVista[4]={0,0,0,0}, Adelantada[4]={-10,-10,-10,-10};

	AExploradorVeta* Red() const { return K->Explorador.Get(); }
	bool Manda() const { return K->Personaje()->HasAuthority(); }
	/** El invitado que juega a Vado: adelanta gestos, pero no pone puertas ni se teletransporta solo. */
	bool Invitado() const { return Red() && !Manda(); }
	/** Vado de otro jugador visto desde el invitado: solo dibuja. */
	bool Ajeno() const { return K->Personaje()->GetLocalRole()==ROLE_SimulatedProxy; }
	/** Al que juega en otro equipo hay que avisarle cuando se le mueve. */
	static bool EnOtroEquipo(const UKitFilo* Kit)
	{
		const auto* C=Kit->Personaje();
		return Kit->Explorador.IsValid() && C->HasAuthority() && !C->IsLocallyControlled();
	}
	static const TCHAR* Gesto(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Vado_Golpe"),TEXT("Vado_GolpeIzq"),TEXT("Vado_Cierre"),TEXT("Vado_Caida"),TEXT("Vado_Impacto"),
			TEXT("Vado_Escudo"),TEXT("Vado_Niebla"),TEXT("Vado_Abre"),TEXT("Vado_Encrucijada")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	static const TCHAR* Ruido(int32 I)
	{
		static const TCHAR* Nombres[]={TEXT("Filo_Barrido"),TEXT("Filo_Ligero"),TEXT("Eclipse_Silbido"),TEXT("Eclipse_Cortina"),TEXT("Eclipse_Retorno"),
			TEXT("Eclipse_Raudal"),TEXT("Eclipse_Seda"),TEXT("Filo_Martillo")};
		return I>=0 && I<UE_ARRAY_COUNT(Nombres) ? Nombres[I] : nullptr;
	}
	static uint8 Indice(const TCHAR* (*Lista)(int32),const TCHAR* Nombre)
	{
		for(int32 I=0;Lista(I);++I) if(!FCString::Strcmp(Lista(I),Nombre)) return uint8(I);
		return 255;
	}
	void Emitir(ETrazo Tipo,int32 Cual,const FVector& Lugar,const FVector& Frente=FVector::ForwardVector,float A=0,float B=0,float C=0,AActor* Quien=nullptr) const
	{
		auto* R=Red();
		if(!R || !Manda() || R->TrazosVado.Num()>=48) return;
		auto& T=R->TrazosVado.AddDefaulted_GetRef();
		T.Tipo=uint8(Tipo);
		T.Cual=uint8(Cual);
		T.Lugar=Lugar;
		T.Frente=Frente;
		T.A=A; T.B=B; T.C=C;
		T.Quien=Quien;
	}
	void Nube(const FVector& P,float Tam,float Vida,int32 N) const
	{
		Bruma(P,Tam,Vida,N);
		Emitir(ETrazo::Nube,N,P,FVector::ForwardVector,Tam,Vida);
	}
	void Sonar(const TCHAR* Nombre,const FVector& P,float Volumen) const
	{
		AudioJE::Mundo(K->Personaje(),Nombre,P,Volumen);
		Emitir(ETrazo::Sonido,Indice(&Ruido,Nombre),P,FVector::ForwardVector,Volumen);
	}

	UWorld* Mundo() const { return K->GetWorld(); }
	FVector Pecho() const { return K->Personaje()->GetActorLocation()+FVector(0,0,34); }

	/** Niebla cobriza del traje. */
	void Bruma(const FVector& P,float Tam,float Vida,int32 N) const
	{
		if(auto* E=AEfectoNiebla::Crear(Mundo(),P,Tam,Vida,N))
			for(int32 I=0;I<E->Mats.Num();++I)
				E->Mats[I]->SetVectorParameterValue(TEXT("Color"),FLinearColor(.62f,.25f,.085f)*(.6f+.4f*(I%3)));
	}
	UStaticMeshComponent* Nueva(UStaticMesh* M,bool Suelta=true) const
	{
		auto* C=K->Personaje();
		auto* P=NewObject<UStaticMeshComponent>(C);
		P->SetStaticMesh(M);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->SetCastShadow(false);
		if(Suelta)
		{
			P->SetVisibility(false);
			P->SetupAttachment(C->GetRootComponent());
			P->SetAbsolute(true,true,true);
			P->RegisterComponent();
		}
		return P;
	}
	bool Tocar(const TCHAR* Nombre,float Velocidad=1.f,float Entrada=.05f,float Salida=.16f)
	{
		Emitir(ETrazo::Gesto,Indice(&Gesto,Nombre),FVector::ZeroVector,FVector::ForwardVector,Velocidad,Entrada,Salida);
		auto& Clip=Clips.FindOrAdd(Nombre);
		if(!Clip.IsValid()) Clip.Reset(LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Vado/%s.%s"),Nombre,Nombre)));
		return K->TocarAnim(Clip.Get(),Velocidad,Entrada,Salida);
	}
	void Soltar(float Salida=.16f) const
	{
		if(auto* A=K->Personaje()->GetMesh()->GetAnimInstance()) A->StopSlotAnimation(Salida,TEXT("DefaultSlot"));
	}

	bool Preparar()
	{
		if(Portales[0].Aro.IsValid()) return true;
		auto *MAro=VadoJE::Malla(TEXT("SM_VadoAroMitad")), *MFondo=VadoJE::Malla(TEXT("SM_VadoPortal")), *MJirones=VadoJE::Malla(TEXT("SM_VadoBruma"));
		Punos[0].Reset(VadoJE::Malla(TEXT("SM_VadoPuno")));
		Punos[1].Reset(VadoJE::Malla(TEXT("SM_VadoPunoIzq")));
		if(!K->Personaje() || !MAro || !MFondo || !MJirones || !Punos[0].IsValid() || !Punos[1].IsValid()) return false;
		for(auto& P:Portales)
		{
			P.Aro=Nueva(MAro);
			P.Fondo=Nueva(MFondo);
			P.Jirones=Nueva(MJirones);
		}
		for(auto& B:Brazos) B.Pieza=Nueva(Punos[0].Get());
		return true;
	}
	/** El Aro a la espalda y la aguja en el visor. Se llama cuando la malla ya es la de Vado. */
	void Vestir()
	{
		auto* Cuerpo=K->Personaje()->GetMesh();
		auto Colgar=[&](TWeakObjectPtr<UStaticMeshComponent>& Pieza,const TCHAR* Nombre,FName Hueso,const FTransform& Sitio)
		{
			if(!Pieza.IsValid())
			{
				auto* P=Nueva(VadoJE::Malla(Nombre),false);
				P->SetCastShadow(true);
				P->SetupAttachment(Cuerpo,Hueso);
				P->RegisterComponent();
				Pieza=P;
			}
			Pieza->SetRelativeTransform(Sitio);
			Pieza->SetVisibility(true);
		};
		SitioAguja=VadoJE::EnHueso(Cuerpo->GetSkeletalMeshAsset(),TEXT("head"),VadoJE::Visor());
		Colgar(AgujaVisor,TEXT("SM_VadoAguja"),TEXT("head"),FTransform(FRotator(0,Aguja,0))*SitioAguja);
		Colgar(AroEspalda,TEXT("SM_VadoAro"),TEXT("spine_04"),VadoJE::EnHueso(Cuerpo->GetSkeletalMeshAsset(),TEXT("spine_04"),VadoJE::EnEspalda()));
	}

	void Abrir(int32 Cual,const FVector& Lugar,const FVector& Frente,float Tam,float Vida,float Edad=0)
	{
		Colocar(Cual,Lugar,Frente,Tam,Vida,Edad);
		Emitir(ETrazo::Aro,Cual,Lugar,Frente,Tam,Vida,Edad);
	}
	void Colocar(int32 Cual,const FVector& Lugar,const FVector& Frente,float Tam,float Vida,float Edad=0)
	{
		auto& P=Portales[Cual];
		P.Lugar=Lugar;
		P.Frente=Frente.GetSafeNormal();
		P.Tam=Tam;
		P.Edad=Edad;
		P.Vida=Vida;
	}
	void Cerrar(int32 Cual)
	{
		auto& P=Portales[Cual];
		P.Vida=FMath::Min(P.Vida,P.Edad+.14f);
	}
	void Asomar(const FVector& Lugar,const FVector& Hacia,float Tam,float Golpe,float Vida,bool Izquierdo=false)
	{
		Emitir(ETrazo::Puno,Izquierdo ? 1 : 0,Lugar,Hacia,Tam,Golpe,Vida);
		int32 Libre=0;
		for(int32 I=0;I<UE_ARRAY_COUNT(Brazos);++I) if(Brazos[I].Vida<=0) { Libre=I; break; }
		auto& B=Brazos[Libre];
		B.Lugar=Lugar;
		B.Hacia=Hacia.GetSafeNormal();
		B.Tam=Tam;
		B.Golpe=Golpe;
		B.Edad=0;
		B.Vida=Vida;
		if(B.Pieza.IsValid()) B.Pieza->SetStaticMesh(Punos[Izquierdo ? 1 : 0].Get());
	}

	// ---------- Punteria ----------
	void Camara(FVector& Ojo,FVector& Mira) const
	{
		FRotator R;
		// Con otra camara a la vista (pruebas, escenas) manda el giro del control.
		auto* Control=K->Personaje()->GetController();
		const auto* PC=Cast<APlayerController>(Control);
		if(PC && PC->GetViewTarget()!=K->Personaje()) { Ojo=Pecho(); R=PC->GetControlRotation(); }
		else if(Control) Control->GetPlayerViewPoint(Ojo,R);
		else { Ojo=Pecho(); R=K->Personaje()->GetActorRotation(); }
		Mira=R.Vector();
		// Empezar a la altura del cuerpo: nada entre la camara y Vado puede tapar la mira.
		Ojo+=Mira*FMath::Max(0.,FVector::DotProduct(Pecho()-Ojo,Mira));
	}
	static bool Cuerpo(const AEnemigoJE* E,FVector& Centro,float& Radio)
	{
		FVector A,B;
		if(!E || !E->EstaVivo() || !E->CuerpoGolpeJE(A,B,Radio)) return false;
		Centro=(A+B)*.5;
		return true;
	}
	bool Tapado(const FVector& A,const FVector& B) const
	{
		return Mundo()->LineTraceTestByChannel(A,B,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(VadoVista),false,K->GetOwner()));
	}
	AEnemigoJE* Buscar(float Alcance,float Grados) const
	{
		FVector Ojo,Mira;
		Camara(Ojo,Mira);
		const FVector Yo=Pecho();
		AEnemigoJE* Mejor=nullptr;
		float Puntos=Grados;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector P;
			float R;
			if(!Cuerpo(*It,P,R)) continue;
			const float Dist=FVector::Dist(Yo,P)-R;
			if(Dist>Alcance) continue;
			// Descontar el ancho del cuerpo: uno pegado ocupa media pantalla.
			const FVector D=P-Ojo;
			const float Angulo=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(D.GetSafeNormal(),Mira),-1.,1.))
				-FMath::Atan2(R,FMath::Max(1.f,float(D.Size()))));
			const float Nota=Angulo+Dist*.008f;
			if(Angulo>Grados || Nota>=Puntos+8.f || (Mejor && Nota>=Puntos) || Tapado(Yo,P)) continue;
			Puntos=Nota;
			Mejor=*It;
		}
		return Mejor;
	}
	FVector PuntoMira(float Alcance) const
	{
		FVector Ojo,Mira;
		Camara(Ojo,Mira);
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoMira),false,K->GetOwner());
		return Mundo()->LineTraceSingleByChannel(H,Ojo,Ojo+Mira*Alcance,ECC_Visibility,Q) ? H.ImpactPoint : Ojo+Mira*Alcance;
	}
	float Pegar(AEnemigoJE* E,float Dano,FGameplayTag Tipo,float Aturde,float Empuje,const FVector& Desde) const
	{
		return K->Combate ? K->Combate->GolpeDirecto(E,Dano,Tipo,Aturde,Empuje,FImpactoJE(),Desde,true) : 0.f;
	}
	static void Anotar(const TCHAR* Que,float Valor)
	{
#if !UE_BUILD_SHIPPING
		static const bool Prueba=FParse::Param(FCommandLine::Get(),TEXT("VadoQA")) || FParse::Param(FCommandLine::Get(),TEXT("VadoRedQA"));
		if(Prueba) UE_LOG(LogTemp,Display,TEXT("VADO %s valor=%.2f"),Que,Valor);
#endif
	}

	/** Sitio para un aro cerca de P: si hay pared entre Centro y P, se queda antes de ella. */
	FVector AntesDePared(const FVector& Centro,const FVector& P,float Margen) const
	{
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoAro),false,K->GetOwner());
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It) Q.AddIgnoredActor(*It);
		const FVector D=(P-Centro).GetSafeNormal();
		return Mundo()->LineTraceSingleByChannel(H,Centro,P+D*Margen,ECC_Visibility,Q) ? H.ImpactPoint-D*Margen : P;
	}

	/** Hasta donde llega el cuerpo que se ve en una direccion. La capsula de golpe no cuenta el largo de las criaturas. */
	static float Orilla(const AEnemigoJE* E,const FVector& Centro,const FVector& D,float Radio)
	{
		if(!E) return Radio;
		TInlineComponentArray<USkeletalMeshComponent*> Pieles(E);
		for(const auto* M:Pieles)
		{
			if(!M->GetSkeletalMeshAsset() || !M->IsVisible()) continue;
			const FBox Caja=M->Bounds.GetBox();
			if(!Caja.IsInsideOrOn(Centro)) continue;
			double Sale=UE_BIG_NUMBER;
			for(int32 I=0;I<3;++I) if(FMath::Abs(D[I])>.01) Sale=FMath::Min(Sale,((D[I]>0 ? Caja.Max[I] : Caja.Min[I])-Centro[I])/D[I]);
			return FMath::Clamp(float(Sale)*.9f,Radio,Radio+230.f);
		}
		return Radio;
	}

	// ---------- Golpe lejano ----------
	void Golpear(bool ConCarga)
	{
		auto* C=K->Personaje();
		const int32 Golpe=Ventana>0 ? Paso : 0;
		const bool Remate=Golpe==2, Izquierdo=Golpe==1 && !ConCarga;
		AEnemigoJE* Blanco=Buscar(VadoJE::AlcanceGolpe,26.f);
		FVector Centro=PuntoMira(VadoJE::AlcanceGolpe);
		float Radio=20.f;
		if(Blanco) Cuerpo(Blanco,Centro,Radio);
		const FVector Yo=Pecho();
		if(!Blanco && FVector::Dist(Centro,Yo)>VadoJE::AlcanceGolpe) Centro=Yo+(Centro-Yo).GetSafeNormal()*VadoJE::AlcanceGolpe;
		K->MirarHacia(Centro);
		const FVector D=(Centro-Yo).GetSafeNormal();
		FVector Plano=D.GetSafeNormal2D();
		if(Plano.IsNearlyZero()) Plano=C->GetActorForwardVector();
		const float Ritmo=Remate ? 1.f : 1.2f, Contacto=.16f/Ritmo;
		Tocar(Izquierdo ? TEXT("Vado_GolpeIzq") : TEXT("Vado_Golpe"),Ritmo,.04f,.14f);
		K->Ocupado=Remate ? .46f : .32f;
		Ventana=K->Ocupado+.75f;
		Paso=(Golpe+1)%3;
		Pedido=false;
		// Su aro queda delante del puno. El otro nace entre los dos, algo ladeado y fuera del cuerpo del rival, por donde no haya pared.
		const FVector Alto=C->GetActorLocation()+FVector(0,0,52);
		Abrir(Mano,AntesDePared(Alto,Alto+Plano*74.,6.f),-Plano,.62f,Contacto+.27f);
		const float Separa=Remate ? 122.f : 98.f, Grados[]={Golpe==1 ? -30.f : 30.f, Golpe==1 ? 78.f : -78.f, 0.f, 180.f};
		FVector Lugar=Centro, Hacia=D;
		float Mejor=0, Borde=Radio;
		for(const float G:Grados)
		{
			const FVector Atras=(-Plano).RotateAngleAxis(G,FVector::UpVector)+FVector(0,0,Remate ? .62f : .30f);
			const float Medida=Orilla(Blanco,Centro,Atras.GetSafeNormal(),Radio), Lejano=Medida+Separa;
			const FVector P=AntesDePared(Centro,Centro+Atras.GetSafeNormal()*Lejano,14.f);
			const float Hueco=FVector::Dist(P,Centro);
			if(Hueco<=Mejor+8.f) continue;
			Mejor=Hueco;
			Borde=Medida;
			Lugar=P;
			Hacia=(Centro-P).GetSafeNormal();
			if(Hueco>Lejano-10.f) break;
		}
		Abrir(Lejos,Lugar,Hacia,Remate ? .86f : .66f,Contacto+.30f);
		Asomar(Lugar,Hacia,FMath::Clamp((Mejor-Borde+16.f)/46.f,.7f,Remate ? 2.9f : 2.4f),Contacto,Contacto+.24f,Izquierdo);
		Nube(Lugar,.32f,.4f,3);
		Sonar(Remate ? TEXT("Filo_Barrido") : TEXT("Filo_Ligero"),Yo,.5f);
		Sonar(TEXT("Eclipse_Silbido"),Lugar,.45f);
		TWeakObjectPtr<AEnemigoJE> Quien(Blanco);
		K->Despues(Contacto,[Kit=K,Quien,Centro,Lugar,Golpe]()
		{
			if(!Kit->bVado || Kit->EstaMuerto()) return;
			auto& V=*Kit->Vado;
			for(TActorIterator<AEnemigoJE> It(V.Mundo());It;++It)
			{
				FVector A,B,P,Q;
				float R;
				if(!It->EstaVivo() || !It->CuerpoGolpeJE(A,B,R)) continue;
				FMath::SegmentDistToSegmentSafe(Lugar,Centro,A,B,P,Q);
				if(*It!=Quien.Get() && (FVector::Dist(P,Q)>R+34.f || V.Tapado(Lugar,Q))) continue;
				if(*It==Quien.Get() && FVector::Dist(P,Q)>R+170.f) continue;	// se aparto a tiempo
				Anotar(Golpe==2 ? TEXT("golpe_remate") : TEXT("golpe"),V.Pegar(*It,VadoJE::Golpe[Golpe],EtiquetasJE::Ataque_Ligero.GetTag(),0,Golpe==2 ? 1.f : 0.f,Lugar));
			}
		});
	}

	/** Suelo firme cerca de un punto, con sitio para una capsula de jugador. Devuelve el centro de la capsula. */
	bool Cabe(const FVector& Junto,FVector& Centro,float Baja) const
	{
		auto* C=K->Personaje();
		const auto* Capsula=C->GetCapsuleComponent();
		const auto Forma=Capsula->GetCollisionShape();
		const auto Canal=Capsula->GetCollisionObjectType();
		const FCollisionResponseParams R(Capsula->GetCollisionResponseToChannels());
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoCabe),false,C);
		FHitResult H;
		const FVector Alto=Junto+FVector(0,0,Forma.GetCapsuleHalfHeight()+12);
		if(Mundo()->OverlapBlockingTestByChannel(Alto,FQuat::Identity,Canal,Forma,Q,R)) return false;
		if(!Mundo()->SweepSingleByChannel(H,Alto,Alto-FVector(0,0,Baja),FQuat::Identity,Canal,Forma,Q,R)) return false;
		if(!C->GetCharacterMovement()->IsWalkable(H) || Cast<APawn>(H.GetActor()) || Cast<AEnemigoJE>(H.GetActor())) return false;
		Centro=H.Location+FVector(0,0,2);
		return !Mundo()->OverlapBlockingTestByChannel(Centro,FQuat::Identity,Canal,Forma,Q,R);
	}

	/** Punto del suelo al que apunta, con sitio para un jugador. Barre por el canal de los jugadores: no cruza cierres ni limites. */
	bool Hallar(float Maximo,float Minimo,FVector& Centro) const
	{
		auto* C=K->Personaje();
		const float Media=C->GetSimpleCollisionHalfHeight();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoPuerta),false,C);
		FHitResult H;
		const FVector Yo=Pecho(), D=(PuntoMira(Maximo)-Yo).GetSafeNormal();
		float Largo=Maximo;
		if(Mundo()->SweepSingleByChannel(H,Yo,Yo+D*Largo,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(16.f),Q)) Largo=H.Distance;
		for(float L=Largo;L>=Minimo;L-=70.f)
		{
			FVector X=Yo+D*L;
			// Apuntando al suelo el punto queda a ras: sube hasta que un jugador quepa de pie.
			const FVector Bajo=X-D*8.;
			if(Mundo()->LineTraceSingleByChannel(H,Bajo,Bajo-FVector(0,0,Media),ECC_Pawn,Q))
			{
				const FVector Pies=H.ImpactPoint+FVector(0,0,Media+4);
				if(Mundo()->SweepTestByChannel(Bajo,Pies,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(7.f),Q)) continue;
				X=Pies+D*8.;
			}
			// El ultimo tramo hasta el suelo tambien tiene que estar libre.
			if(Cabe(X-FVector(0,0,Media),Centro,620.f) && FVector::Dist(Yo,Centro)<=Maximo+60.f &&
				!Mundo()->SweepTestByChannel(X-D*8.,Centro,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(14.f),Q)) return true;
		}
		return false;
	}
	bool SinSitio() const
	{
		K->Mensaje(TEXT("Sin sitio para el aro"),FLinearColor(1.f,.6f,.35f),.9f);
		return false;
	}

	// ---------- Cierre ----------
	bool Juntar()
	{
		auto* E=Buscar(VadoJE::AlcanceCierre,17.f);
		FVector P;
		float R=0;
		if(!E || !Cuerpo(E,P,R))
		{
			K->Mensaje(TEXT("Apunta a un enemigo"),FLinearColor(1.f,.6f,.35f),.9f);
			return false;
		}
		K->MirarHacia(P);
		Tocar(TEXT("Vado_Cierre"));
		K->Ocupado=.5f;
		K->CdPicada=K->Enfriamiento(VadoJE::RecargaCierre);
		Presa=E;
		CentroPresa=P;
		RadioPresa=R;
		LadoPresa=FVector::CrossProduct(FVector::UpVector,(P-Pecho()).GetSafeNormal2D()).GetSafeNormal();
		if(LadoPresa.IsNearlyZero()) LadoPresa=K->Personaje()->GetActorRightVector();
		TiempoCierre=0;
		const float Tam=FMath::Clamp((R+42.f)/46.f,1.1f,3.4f);
		Abrir(Mano,P,LadoPresa,Tam,.62f);
		Abrir(Lejos,P,-LadoPresa,Tam,.62f);
		ColocarCierre();
		Emitir(ETrazo::Cierre,0,P,LadoPresa,R,0,0,E);
		Sonar(TEXT("Eclipse_Cortina"),P,.7f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		return true;
	}
	void ColocarCierre()
	{
		constexpr float Contacto=.33f;
		if(auto* E=Presa.Get(); E && E->EstaVivo()) Cuerpo(E,CentroPresa,RadioPresa);
		const float A=FMath::Clamp((TiempoCierre-.16f)/(Contacto-.16f),0.f,1.f);
		const float Hueco=FMath::Lerp(RadioPresa+120.f,FMath::Max(9.f,RadioPresa*.22f),A*A*A);
		Portales[Mano].Lugar=AntesDePared(CentroPresa,CentroPresa-LadoPresa*Hueco,8.f);
		Portales[Lejos].Lugar=AntesDePared(CentroPresa,CentroPresa+LadoPresa*Hueco,8.f);
	}
	void Cerrarse(float Dt)
	{
		if(TiempoCierre<0) return;
		const float Antes=TiempoCierre;
		TiempoCierre+=Dt;
		ColocarCierre();
		if(Antes<.33f && TiempoCierre>=.33f)
		{
			if(auto* E=Presa.Get(); E && E->EstaVivo())
				Anotar(TEXT("cierre"),Pegar(E,VadoJE::DanoCierre,EtiquetasJE::Ataque_Habilidad.GetTag(),VadoJE::AturdeCierre,0,Pecho()));
			Bruma(CentroPresa,.8f,.55f,8);
			AudioJE::Mundo(K->Personaje(),TEXT("Filo_Martillo"),CentroPresa,.65f);
		}
		if(TiempoCierre>.62f) { TiempoCierre=-1.f; Presa.Reset(); }
	}

	// ---------- Caida ----------
	bool Lanzarse()
	{
		auto* C=K->Personaje();
		FVector Suelo;
		if(!Hallar(VadoJE::AlcanceCaida,0.f,Suelo)) return SinSitio();
		// Altura libre sobre el sitio: nunca aparece dentro de un techo.
		const auto* Capsula=C->GetCapsuleComponent();
		const FCollisionResponseParams R(Capsula->GetCollisionResponseToChannels());
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoCaida),false,C);
		FHitResult H;
		FVector Arriba=Suelo+FVector(0,0,460);
		if(Mundo()->SweepSingleByChannel(H,Suelo,Arriba,FQuat::Identity,Capsula->GetCollisionObjectType(),Capsula->GetCollisionShape(),Q,R)) Arriba=H.Location-FVector(0,0,18);
		if(Arriba.Z-Suelo.Z<90.f || Mundo()->OverlapBlockingTestByChannel(Arriba,FQuat::Identity,Capsula->GetCollisionObjectType(),Capsula->GetCollisionShape(),Q,R)) return SinSitio();
		Aterriza=Suelo;
		Boquete=Arriba;
		Caida=ECaida::Entrando;
		// El invitado empezo antes: hasta llevarlo al aro de arriba no se le corrige el salto.
		if(EnOtroEquipo(K)) Red()->Holgar(.6f,true);
		TiempoCaida=0;
		K->MirarHacia(Suelo);
		Tocar(TEXT("Vado_Caida"),1.f,.06f,.1f);
		K->Ocupado=2.f;
		K->Invulnerable=FMath::Max(K->Invulnerable,.35f);
		K->CdPicada=K->Enfriamiento(VadoJE::RecargaCaida);
		const FVector Pie=C->GetActorLocation()-FVector(0,0,C->GetSimpleCollisionHalfHeight());
		Abrir(CaeA,Pie-FVector(0,0,14),FVector::UpVector,1.5f,.42f);
		Abrir(CaeB,Boquete+FVector(0,0,C->GetSimpleCollisionHalfHeight()+20),FVector::DownVector,1.5f,.7f);
		Sonar(TEXT("Eclipse_Retorno"),Pie,.7f);
		Sonar(TEXT("Eclipse_Raudal"),Aterriza,.6f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		return true;
	}
	void TerminarCaida()
	{
		Caida=ECaida::Nada;
		K->Ocupado=0;
		Soltar(.1f);
	}
	void Descender(float Dt)
	{
		if(Caida==ECaida::Nada) return;
		auto* C=K->Personaje();
		auto* Mov=C->GetCharacterMovement();
		TiempoCaida+=Dt;
		if(K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga) { TerminarCaida(); return; }
		if(Caida==ECaida::Entrando)
		{
			Mov->Velocity=FVector(0,0,-120);
			if(TiempoCaida<.13f) return;
			// El invitado espera a que el anfitrion lo lleve al aro de arriba (Llevado).
			if(Invitado()) { if(TiempoCaida>1.f) TerminarCaida(); return; }
			const auto* Capsula=C->GetCapsuleComponent();
			FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoCaida),false,C);
			// Algo pudo moverse al sitio mientras entraba: entonces no viaja.
			if(Mundo()->OverlapBlockingTestByChannel(Boquete,FQuat::Identity,Capsula->GetCollisionObjectType(),Capsula->GetCollisionShape(),Q,
				FCollisionResponseParams(Capsula->GetCollisionResponseToChannels())) || !C->SetActorLocation(Boquete,false,nullptr,ETeleportType::TeleportPhysics)) { TerminarCaida(); return; }
			if(auto* PC=Cast<APlayerController>(C->GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
			Mov->SetMovementMode(MOVE_Falling);
			if(EnOtroEquipo(K)) K->Explorador->Trasladar(Boquete,Aterriza,true);
			Nube(Boquete,.8f,.5f,6);
			Caida=ECaida::Cayendo;
			TiempoCaida=0;
			return;
		}
		if(Mov->IsMovingOnGround())
		{
			Caida=ECaida::Nada;
			K->Ocupado=.3f;
			Mov->Velocity=FVector::ZeroVector;
			Tocar(TEXT("Vado_Impacto"),1.f,.03f,.2f);
			const FVector Pie=C->GetActorLocation()-FVector(0,0,C->GetSimpleCollisionHalfHeight());
			Anotar(TEXT("caida"),Barrer(Pie,VadoJE::RadioCaida,VadoJE::DanoCaida,.8f));
			Impactar(Pie);
			Emitir(ETrazo::Impacto,0,Pie);
			return;
		}
		if(TiempoCaida>1.6f) { TerminarCaida(); return; }
		K->Invulnerable=FMath::Max(K->Invulnerable,.12f);
		const FVector Falta=Aterriza-C->GetActorLocation();
		Mov->Velocity=FVector(FMath::Clamp(Falta.X*6.,-300.,300.),FMath::Clamp(Falta.Y*6.,-300.,300.),-2100);
	}
	void Impactar(const FVector& Pie) const
	{
		for(int32 I=0;I<6;++I) Bruma(Pie+FVector(120,0,20).RotateAngleAxis(60*I,FVector::UpVector),.75f,.6f,3);
		K->Orla(Pie+FVector(0,0,6),FVector::UpVector,VadoJE::RadioCaida,.3f);
		AudioJE::Mundo(K->Personaje(),TEXT("Filo_Martillo"),Pie,.8f);
	}
	/** El anfitrion ya puso a este jugador en otro sitio. */
	void Llevado(const FVector& Suelo)
	{
		auto* C=K->Personaje();
		Boquete=C->GetActorLocation();
		Aterriza=Suelo;
		Caida=ECaida::Cayendo;
		TiempoCaida=0;
		K->Ocupado=2.f;
		C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Bruma(Boquete,.8f,.5f,6);
	}
	/** Dana y aturde a los que haya en una zona del suelo. */
	int32 Barrer(const FVector& Suelo,float Radio,float Dano,float Aturde) const
	{
		int32 N=0;
		TArray<AEnemigoJE*> Dentro;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			FVector P;
			float R;
			if(!Cuerpo(*It,P,R)) continue;
			const FVector D=P-Suelo;
			if(D.Size2D()<=Radio+R*.6f && D.Z>-140. && D.Z<330. && !Tapado(Suelo+FVector(0,0,70),P)) Dentro.Add(*It);
		}
		for(auto* E:Dentro) if(Pegar(E,Dano,EtiquetasJE::Ataque_Habilidad.GetTag(),Aturde,1.f,Suelo)>0) ++N;
		return N;
	}

	// ---------- Desvio ----------
	void Desviar()
	{
		FinDesvio=K->Reloj+VadoJE::Desvio;
		K->CdHumo=K->Enfriamiento(VadoJE::RecargaDesvio);
		K->Ocupado=.2f;
		K->MirarComoLaCamara();
		Tocar(TEXT("Vado_Escudo"),1.f,.07f,.15f);
		Abrir(EscudoA,Pecho(),K->Personaje()->GetActorForwardVector(),1.05f,VadoJE::Desvio);
		Emitir(ETrazo::Escudo,0,Pecho());
		Sonar(TEXT("Eclipse_Cortina"),Pecho(),.7f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
	}
	void CerrarDesvio()
	{
		if(FinDesvio<=0) return;
		FinDesvio=-1.f;
		Emitir(ETrazo::FinEscudo,0,FVector::ZeroVector);
		Cerrar(EscudoA);
		Soltar(.12f);
	}
	/** Lo tragado sale por el otro aro, a un lado y mas alto, ya mirando a quien lo disparo. */
	void Devolver(AEnemigoJE* Quien,const FVector& Sale,const FVector& Hacia,float Dano,float Espera)
	{
		auto& D=Devueltas.AddDefaulted_GetRef();
		D.Marca=Quien;
		D.Dano=Dano;
		D.P=Sale;
		D.V=Hacia*2100.f;
		D.Espera=Espera;
		auto Fuego=[&](const TCHAR* Forma)
		{
			auto* B=Nueva(LoadObject<UStaticMesh>(nullptr,Forma));
			if(auto* M=B->CreateDynamicMaterialInstance(0,Portales[0].Fondo->GetMaterial(0)))
				for(const TCHAR* Tono:{TEXT("Honda"),TEXT("Media"),TEXT("Base"),TEXT("Clara")}) M->SetVectorParameterValue(Tono,FLinearColor(1.f,.42f,.055f));
			return B;
		};
		D.Bola=Fuego(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		D.Cola=Fuego(TEXT("/Engine/BasicShapes/Cone.Cone"));
	}
	void Cubrir(const FVector& Mira)
	{
		auto& P=Portales[EscudoA];
		P.Lugar=Pecho()+Mira*70.-FVector(0,0,14);
		P.Frente=Mira;
	}
	void Tragar()
	{
		// Al Vado de otro equipo solo se le ve el aro delante.
		if(Ajeno()) { Cubrir(K->Personaje()->GetBaseAimRotation().Vector()); return; }
		FVector Ojo,Mira;
		Camara(Ojo,Mira);
		K->MirarComoLaCamara();
		auto& P=Portales[EscudoA];
		Cubrir(Mira);
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It)
		{
			float Dano=0;
			const int32 N=It->TragarDisparos(P.Lugar,Mira,105.f,Dano);
			for(int32 I=0;I<N;++I)
			{
				const FVector Lado=FVector::CrossProduct(FVector::UpVector,Mira).GetSafeNormal();
				const FVector Yo=Pecho(), Sale=AntesDePared(Yo,Yo+Lado*118.+Mira*62.+FVector(0,0,66),20.f);
				FVector Centro;
				float R;
				const FVector Hacia=Cuerpo(*It,Centro,R) ? (Centro-Sale).GetSafeNormal() : Mira;
				Abrir(EscudoB,Sale,Hacia,.8f,.62f);
				Devolver(*It,Sale,Hacia,Dano,.16f+.07f*I);
				Emitir(ETrazo::Devuelta,I,Sale,Hacia,0,0,0,*It);
				Sonar(TEXT("Eclipse_Seda"),P.Lugar,.7f);
				Nube(P.Lugar,.3f,.35f,3);
				Anotar(TEXT("tragado"),Dano);
			}
		}
	}
	void VolarDevueltas(float Dt)
	{
		for(int32 I=Devueltas.Num()-1;I>=0;--I)
		{
			auto& D=Devueltas[I];
			bool Fin=(D.Vida-=Dt)<=0;
			if(D.Espera>0) D.Espera-=Dt;
			else if(!Fin)
			{
				FVector C;
				float R;
				if(Cuerpo(D.Marca.Get(),C,R)) D.V=(C-D.P).GetSafeNormal()*2100.f;
				const FVector B=D.P+D.V*Dt;
				FHitResult H;
				const bool Pared=Mundo()->LineTraceSingleByChannel(H,D.P,B,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(VadoDevuelta),false,K->GetOwner()));
				const FVector Hasta=Pared ? H.ImpactPoint : B;
				for(TActorIterator<AEnemigoJE> It(Mundo());It && !Fin;++It)
				{
					if(!Cuerpo(*It,C,R) || FMath::PointDistToSegment(C,D.P,Hasta)>R+30.f) continue;
					Anotar(TEXT("devuelto"),Pegar(*It,D.Dano,EtiquetasJE::Ataque_Contraataque.GetTag(),0,0,D.P));
					Fin=true;
				}
				if(!Fin && Pared) { Bruma(Hasta,.25f,.35f,3); Fin=true; }
				D.P=Hasta;
				const FVector U=D.V.GetSafeNormal();
				if(D.Bola.IsValid()) { D.Bola->SetVisibility(true); D.Bola->SetWorldTransform(FTransform(FQuat::Identity,D.P,FVector(.24))); }
				if(D.Cola.IsValid()) { D.Cola->SetVisibility(true); D.Cola->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(-U).ToQuat(),D.P-U*46.,FVector(.2,.2,.9))); }
			}
			if(Fin)
			{
				if(D.Bola.IsValid()) D.Bola->DestroyComponent();
				if(D.Cola.IsValid()) D.Cola->DestroyComponent();
				Devueltas.RemoveAt(I);
			}
		}
	}

	// ---------- Niebla ----------
	void Deshacerse(const FVector& Hacia)
	{
		auto* C=K->Personaje();
		auto* Mov=C->GetCharacterMovement();
		CerrarDesvio();
		Huida=Hacia.GetSafeNormal2D();
		// La direccion pedida no viaja: el anfitrion usa la aceleracion con que se mueve el invitado.
		if(EnOtroEquipo(K)) if(const FVector A=Mov->GetCurrentAcceleration().GetSafeNormal2D(); !A.IsNearlyZero()) Huida=A;
		TiempoNiebla=VadoJE::Niebla;
		if(Red())
		{
			// Por red el tramo va dentro del movimiento: al corregir una posicion el invitado lo vuelve a recorrer entero.
			auto Tramo=MakeShared<FRootMotionSource_ConstantForce>();
			Tramo->InstanceName=TEXT("VadoNiebla");
			Tramo->AccumulateMode=ERootMotionAccumulateMode::Override;
			Tramo->Priority=650;
			Tramo->Duration=VadoJE::Niebla;
			Tramo->Force=Huida*1500.;
			Tramo->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
			auto* Freno=NewObject<UCurveFloat>(C);
			Freno->FloatCurve.AddKey(0.f,1.f);
			Freno->FloatCurve.AddKey(1.f,520.f/1500.f);
			Tramo->StrengthOverTime=Freno;
			Tramo->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::ClampVelocity;
			Tramo->FinishVelocityParams.ClampVelocity=520.f;
			Mov->ApplyRootMotionSource(Tramo);
			// El aviso y los pasos no llegan a la vez: durante el tramo vale la posicion del invitado.
			if(EnOtroEquipo(K)) Red()->Holgar(VadoJE::Niebla+.45f,true);
		}
		if(K->Movimiento) { K->Movimiento->CortarSprint(); K->Movimiento->BloquearGiro(.35f); }
		C->SetActorRotation(FRotator(0,Huida.Rotation().Yaw,0));
		Tocar(TEXT("Vado_Niebla"),1.f,.03f,.16f);
		K->Invulnerable=.42f;
		K->bVentanaEsquiva=true;
		K->bPremioEsquiva=false;
		K->CdEsquivar=VadoJE::RecargaNiebla;
		K->Ocupado=.32f;
		K->Avisar(EtiquetasJE::Evento_Esquivar);
		Nube(C->GetActorLocation(),1.25f,.6f,11);
		Emitir(ETrazo::Niebla,0,C->GetActorLocation(),Huida);
		Sonar(TEXT("Eclipse_Seda"),C->GetActorLocation(),.6f);
	}
	void MostrarCuerpo(bool Si)
	{
		if(SinCuerpo!=Si) return;
		SinCuerpo=!Si;
		K->Personaje()->GetMesh()->SetVisibility(Si,false);
		if(AgujaVisor.IsValid()) AgujaVisor->SetVisibility(Si);
	}
	void Flotar(float Dt)
	{
		if(TiempoNiebla<=0) { MostrarCuerpo(true); return; }
		auto* C=K->Personaje();
		TiempoNiebla-=Dt;
		if(K->EstaMuerto() || K->bPasajero || K->bEmpujaCarga)
		{
			TiempoNiebla=0;
			if(Red() && !Ajeno()) C->GetCharacterMovement()->RemoveRootMotionSource(TEXT("VadoNiebla"));
		}
		else if(Red()) Bruma(C->GetActorLocation()+FVector(0,0,FMath::FRandRange(-45.f,45.f)),.75f,.42f,4);
		else
		{
			// Movimiento normal del personaje: choca con paredes y enemigos y no salta barrancos.
			const float A=TiempoNiebla/VadoJE::Niebla;
			auto* Mov=C->GetCharacterMovement();
			const FVector V=Huida*FMath::Lerp(520.f,1500.f,FMath::Clamp(A,0.f,1.f));
			Mov->Velocity=FVector(V.X,V.Y,Mov->Velocity.Z);
			Bruma(C->GetActorLocation()+FVector(0,0,FMath::FRandRange(-45.f,45.f)),.75f,.42f,4);
		}
		MostrarCuerpo(TiempoNiebla<=.05f || TiempoNiebla>VadoJE::Niebla-.035f);
		if(TiempoNiebla<=0) Bruma(C->GetActorLocation()+FVector(0,0,20),.7f,.45f,6);
	}

	// ---------- Paso doble ----------
	/** Tres pulsaciones: abre la primera, abre la segunda donde este y las conecta, y cierra las dos. Sin alcance ni caducidad. */
	bool PonerPuertas()
	{
		auto* C=K->Personaje();
		auto Listo=[&]()
		{
			// Sin recarga: no avisa a los objetos, o pulsar C sin parar los activaria gratis.
			K->CdPaso=VadoJE::PausaPuerta;
			return true;
		};
		if(Abiertas>=2)
		{
			// Al invitado el cierre le llega del anfitrion, como las puertas.
			if(!Invitado()) CerrarPuertas();
			K->Mensaje(TEXT("Portales cerrados"),FLinearColor(.45f,.95f,.9f),1.f);
			return Listo();
		}
		FVector Ojo,Mira;
		Camara(Ojo,Mira);
		FVector Rumbo=FVector(Mira.X,Mira.Y,0).GetSafeNormal();
		if(Rumbo.IsNearlyZero()) Rumbo=C->GetActorForwardVector();
		const float Media=C->GetSimpleCollisionHalfHeight();
		const FVector Pie=C->GetActorLocation()-FVector(0,0,Media), Yo=Pecho();
		const FVector Derecha=FVector::CrossProduct(FVector::UpVector,Rumbo);
		FVector A;
		bool Cabida=false;
		// Delante de el, para entrar andando. Si ahi no cabe, a un lado.
		for(const FVector2D& L : {FVector2D(175,0),FVector2D(135,0),FVector2D(100,0),FVector2D(60,-178),FVector2D(60,178)})
			if(!Cabida) Cabida=Cabe(Pie+Rumbo*L.X+Derecha*L.Y,A,130.f) && !Tapado(Yo,A);
		if(!Cabida) return SinSitio();
		if(Abiertas==1)
		{
			// Portales[PuertaA] la conocen los dos equipos; CentroPuerta solo quien manda.
			if(FVector::Dist2D(A,Portales[PuertaA].Lugar)<VadoJE::SeparaPuerta && FMath::Abs(A.Z-Portales[PuertaA].Lugar.Z)<300.)
			{
				K->Mensaje(TEXT("Aléjate del primer portal"),FLinearColor(1.f,.6f,.35f),1.2f);
				return false;
			}
		}
		Tocar(TEXT("Vado_Abre"),1.15f);
		K->Mensaje(Abiertas ? TEXT("Portales conectados") : TEXT("Primer portal abierto. Pulsa otra vez donde quieras el segundo"),
			FLinearColor(.45f,.95f,.9f),Abiertas ? 1.2f : 2.4f);
		// Al invitado las puertas le llegan del anfitrion: aqui solo adelanta el gesto y la espera.
		if(!Invitado())
		{
			// Apoyada en el suelo. Bajo un techo bajo la puerta se encoge: no lo atraviesa.
			FHitResult H;
			float Tam=VadoJE::TamPuerta;
			const FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoTecho),false,C);
			if(Mundo()->LineTraceSingleByChannel(H,A,A+FVector(0,0,Tam*106.f-Media),ECC_Visibility,Q))
				Tam=FMath::Clamp((H.Distance+Media-4.f)/106.f,1.7f,Tam);
			const FVector Alto=A+FVector(0,0,Tam*53.f-Media-4.f);
			const int32 Cual=Abiertas;
			CentroPuerta[Cual]=A;
			FrentePuerta[Cual]=Rumbo;
			FPuertasVado P=Puertas;
			(Cual ? P.Lejos : P.Cerca)=Alto;
			(Cual ? P.FrenteLejos : P.Frente)=Rumbo;
			(Cual ? P.TamLejos : P.TamCerca)=Tam;
			P.Abiertas=uint8(Cual+1);
			Cruces.Reset();
			// Conectar no arrastra a quien ya estaba dentro de un marco: primero tiene que salir.
			if(Cual) for(UKitFilo* Otro:UKitFilo::Kits())
				if(auto* O=Otro->Personaje(); O && O->GetWorld()==Mundo() && EnMarco(O->GetActorLocation())!=INDEX_NONE) Cruces.Add({Otro,true});
			VerPuertas(P);
			Publicar();
			if(Cual) Anotar(TEXT("puerta"),FVector::Dist(CentroPuerta[0],CentroPuerta[1]));
		}
		K->Ocupado=.3f;
		return Listo();
	}
	/** Lo que hay abierto ahora mismo. En la patrulla quien manda lo copia a AExploradorVeta. */
	FPuertasVado Puertas;
	void Publicar()
	{
		auto* R=Red();
		if(!R || !Manda()) return;
		const uint8 N=R->PuertasVado.Numero;
		R->PuertasVado=Puertas;
		R->PuertasVado.Numero=N==255 ? 1 : N+1;
		R->ForceNetUpdate();
	}
	void VerPuertas(const FPuertasVado& P)
	{
		for(int32 I=0;I<2;++I)
		{
			const int32 Cual=I ? PuertaB : PuertaA;
			const FVector Sitio=I ? FVector(P.Lejos) : FVector(P.Cerca);
			const bool Estaba=I<Abiertas;
			if(I>=P.Abiertas) { if(Estaba) Cerrar(Cual); continue; }
			// La que ya estaba abierta no se vuelve a abrir.
			if(Estaba && FVector::Dist(Portales[Cual].Lugar,Sitio)<5.) continue;
			Colocar(Cual,Sitio,-(I ? FVector(P.FrenteLejos) : FVector(P.Frente)),I ? P.TamLejos : P.TamCerca,VadoJE::VidaPuerta);
			Bruma(Sitio,.8f,.7f,8);
			AudioJE::Mundo(K->Personaje(),I ? TEXT("Eclipse_Retorno") : TEXT("Eclipse_Cortina"),Sitio,.8f);
		}
		Abiertas=P.Abiertas;
		Puertas=P;
	}
	void CerrarPuertas()
	{
		if(!Abiertas) return;
		VerPuertas(FPuertasVado());
		Publicar();
	}
	/** Marco en el que esta ese punto. Solo lo sabe quien manda. */
	int32 EnMarco(const FVector& Punto) const
	{
		for(int32 I=0;I<2;++I)
		{
			const FVector D=Punto-CentroPuerta[I];
			if(FMath::Abs(D|FrentePuerta[I])<42. && FMath::Abs(D|FVector::CrossProduct(FVector::UpVector,FrentePuerta[I]))<84. && FMath::Abs(D.Z)<120.) return I;
		}
		return INDEX_NONE;
	}
	/** Gira la marcha, y la vista de quien juega en este equipo: se sale del marco de frente, no contra la pared de detras. */
	static void Girar(ACharacter* C,float Grados)
	{
		if(FMath::Abs(Grados)<1.f) return;
		const FRotator G(0,Grados,0);
		C->GetCharacterMovement()->Velocity=G.RotateVector(C->GetCharacterMovement()->Velocity);
		C->SetActorRotation(FRotator(0,C->GetActorRotation().Yaw+Grados,0),ETeleportType::TeleportPhysics);
		if(auto* PC=Cast<APlayerController>(C->GetController()); PC && C->IsLocallyControlled())
			PC->SetControlRotation((PC->GetControlRotation()+G).GetNormalized());
	}
	void Cruzar()
	{
		// Solo mueve quien manda. Al invitado le avisa LlevarVado.
		if(Abiertas<2 || !Manda()) return;
		for(UKitFilo* Otro:UKitFilo::Kits())
		{
			auto* C=Otro->Personaje();
			if(!C || C->GetWorld()!=Mundo() || Otro->EstaMuerto() || Otro->bPasajero || Otro->bEmpujaCarga || Otro->FinCenit>0) continue;
			const int32 En=EnMarco(C->GetActorLocation());
			FCruce* Marca=Cruces.FindByPredicate([Otro](const FCruce& X){return X.Quien.Get()==Otro;});
			// Quien acaba de cruzar tiene que salir del marco antes de poder volver.
			// Por red su posicion aun se esta poniendo al dia tras el salto: todavia no cuenta como salir.
			if(En==INDEX_NONE) { if(Marca && !(Otro->Explorador.IsValid() && Otro->Explorador->FinHolgura>0)) Marca->Dentro=false; continue; }
			if(Marca && Marca->Dentro) continue;
			const FVector Otra=CentroPuerta[1-En], Antes=C->GetActorLocation();
			FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoCruce),false,C);
			const auto* Capsula=C->GetCapsuleComponent();
			const FCollisionResponseParams Respuesta(Capsula->GetCollisionResponseToChannels());
			if(Mundo()->OverlapBlockingTestByChannel(Otra,FQuat::Identity,Capsula->GetCollisionObjectType(),Capsula->GetCollisionShape(),Q,Respuesta)) continue;
			// El suelo pudo irse (elevador, vagon): esa puerta no suelta a nadie al vacio.
			FHitResult Piso;
			if(!Mundo()->LineTraceSingleByChannel(Piso,Otra,Otra-FVector(0,0,Capsula->GetScaledCapsuleHalfHeight()+60.),Capsula->GetCollisionObjectType(),Q,Respuesta)) continue;
			if(!C->SetActorLocation(Otra,false,nullptr,ETeleportType::TeleportPhysics)) continue;
			if(Marca) Marca->Dentro=true;
			else Cruces.Add({Otro,true});
			// Entrar de cara a una es salir de cara por la otra.
			const float Giro=FRotator::NormalizeAxis(FrentePuerta[1-En].Rotation().Yaw+180.-FrentePuerta[En].Rotation().Yaw);
			Girar(C,Giro);
			if(auto* PC=Cast<APlayerController>(C->GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
			if(EnOtroEquipo(Otro)) Otro->Explorador->Trasladar(Otra,FVector::ZeroVector,false,Giro);
			for(const FVector& X:{Antes,Otra})
			{
				Bruma(X,.7f,.6f,7);
				Emitir(ETrazo::Cruce,0,X);
			}
			AudioJE::Local(C,TEXT("Eclipse_Retorno"),.55f);
			Anotar(En ? TEXT("cruce_vuelta") : TEXT("cruce_ida"),FVector::Dist(Antes,Otra));
		}
	}

	// ---------- Encrucijada ----------
	bool Convocar()
	{
		auto* C=K->Personaje();
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(VadoCruceta),false,C);
		FVector P;
		float R=0;
		// Con un rival en la mira la zona nace a sus pies; si no, donde apunta la camara.
		auto* E=Buscar(VadoJE::AlcanceCruce,12.f);
		if(!E || !Cuerpo(E,P,R)) P=PuntoMira(VadoJE::AlcanceCruce);
		if(FVector::Dist(P,Pecho())>VadoJE::AlcanceCruce) P=Pecho()+(P-Pecho()).GetSafeNormal()*VadoJE::AlcanceCruce;
		for(TActorIterator<AEnemigoJE> It(Mundo());It;++It) Q.AddIgnoredActor(*It);
		if(!Mundo()->LineTraceSingleByChannel(H,P+FVector(0,0,25),P-FVector(0,0,700),ECC_Visibility,Q) || H.ImpactNormal.Z<.7f)
		{
			K->Mensaje(TEXT("Apunta al suelo"),FLinearColor(1.f,.6f,.35f),.9f);
			return false;
		}
		const FVector Suelo=H.ImpactPoint;
		K->MirarHacia(Suelo);
		Tocar(TEXT("Vado_Encrucijada"));
		K->Ocupado=.72f;
		K->CdCirculo=K->Enfriamiento(VadoJE::RecargaCruce);
		FVector Lado=FVector::CrossProduct(FVector::UpVector,(Suelo-Pecho()).GetSafeNormal2D()).GetSafeNormal();
		if(Lado.IsNearlyZero()) Lado=C->GetActorRightVector();
		const FVector Medio=Suelo+FVector(0,0,FMath::Max(75.f,R*.8f));
		const float Arco=FMath::Max(250.f,R+150.f);
		for(int32 I=0;I<6;++I)
		{
			// Medio circulo sobre la zona, como en la lamina: dos a ras, dos a media altura y dos encima.
			const float A=FMath::DegreesToRadians(I*36.f);
			const FVector X=AntesDePared(Medio,Medio-Lado*FMath::Cos(A)*Arco+FVector(0,0,FMath::Sin(A)*Arco),22.f);
			const FVector D=(Medio-X).GetSafeNormal();
			Abrir(Cruce0+I,X,D,.95f,.95f,-.05f*I);
			Asomar(X,D,FMath::Clamp(float((Medio-X).Size()-R*.6f)/46.f,.9f,3.2f),.56f,.80f);
		}
		Sonar(TEXT("Eclipse_Raudal"),Suelo,.8f);
		K->Avisar(EtiquetasJE::Evento_UsarHabilidad);
		K->Despues(.56f,[Kit=K,Suelo,Medio]()
		{
			if(!Kit->bVado || Kit->EstaMuerto()) return;
			auto& V=*Kit->Vado;
			Anotar(TEXT("encrucijada"),V.Barrer(Suelo,VadoJE::RadioCruce,VadoJE::DanoCruce,1.2f));
			V.Estallar(Suelo,Medio);
			V.Emitir(ETrazo::Cruceta,0,Suelo,FVector::UpVector,Medio.Z-Suelo.Z);
		});
		return true;
	}

	void Estallar(const FVector& Suelo,const FVector& Medio) const
	{
		Bruma(Medio,1.2f,.6f,10);
		K->Orla(Suelo+FVector(0,0,6),FVector::UpVector,VadoJE::RadioCruce,.32f);
		AudioJE::Mundo(K->Personaje(),TEXT("Filo_Martillo"),Suelo,.9f);
	}

	// ---------- Patrulla online ----------
	void VerTrazos(const TArray<FTrazoVado>& Trazos)
	{
		auto* C=K->Personaje();
		for(const auto& T:Trazos)
		{
			const auto Tipo=ETrazo(T.Tipo);
			// Al dueno le basta con ver pasar a los demas: lo suyo ya lo adelanto.
			if(!Ajeno() && Tipo!=ETrazo::Cruce) continue;
			switch(Tipo)
			{
			case ETrazo::Aro: if(T.Cual<NumPortales) Colocar(T.Cual,T.Lugar,T.Frente,T.A,T.B,T.C); break;
			case ETrazo::Puno: Asomar(T.Lugar,T.Frente,T.A,T.B,T.C,T.Cual==1); break;
			case ETrazo::Gesto: if(const TCHAR* N=Gesto(T.Cual)) Tocar(N,T.A,T.B,T.C); break;
			case ETrazo::Nube: Bruma(T.Lugar,T.A,T.B,FMath::Min<int32>(T.Cual,12)); break;
			case ETrazo::Sonido: if(const TCHAR* N=Ruido(T.Cual)) AudioJE::Mundo(C,N,T.Lugar,T.A); break;
			case ETrazo::Cierre:
				Presa=Cast<AEnemigoJE>(T.Quien);
				CentroPresa=T.Lugar;
				LadoPresa=T.Frente;
				RadioPresa=T.A;
				TiempoCierre=0;
				break;
			case ETrazo::Escudo: FinDesvio=K->Reloj+VadoJE::Desvio+.2f; break;
			case ETrazo::FinEscudo: CerrarDesvio(); break;
			case ETrazo::Niebla: Huida=T.Frente; TiempoNiebla=VadoJE::Niebla; break;
			case ETrazo::Devuelta:
				if(auto* E=Cast<AEnemigoJE>(T.Quien))
				{
					// Quitar de la vista el disparo que el aro ya se trago.
					float Dano=0;
					if(T.Cual==0) E->TragarDisparos(Portales[EscudoA].Lugar,Portales[EscudoA].Frente,260.f,Dano);
					Devolver(E,T.Lugar,T.Frente,0,.16f+.07f*T.Cual);
				}
				break;
			case ETrazo::Impacto: Impactar(T.Lugar); break;
			case ETrazo::Cruceta: Estallar(T.Lugar,T.Lugar+FVector(0,0,T.A)); break;
			case ETrazo::Cruce: Bruma(T.Lugar,.7f,.6f,7); break;
			}
		}
	}
	/** Las esperas las cuenta el anfitrion. El invitado adelanta la suya y a los 0,7 s se queda con la del anfitrion. */
	void Conciliar()
	{
		auto* R=Red();
		if(!R || Ajeno()) return;
		float* Esperas[]={&K->CdPaso,&K->CdPicada,&K->CdHumo,&K->CdCirculo};
		const float Ahora=R->HoraServidor();
		for(int32 I=0;I<4;++I)
		{
			float& Cd=*Esperas[I];
			if(Manda())
			{
				const float Fin=Cd>0 ? Ahora+Cd : 0.f;
				if(FMath::Abs(Fin-R->EsperasVado[I])>.25f && (Cd>0 || R->EsperasVado[I]>Ahora)) R->EsperasVado[I]=Fin;
				continue;
			}
			if(Cd>EsperaVista[I]+.05f) Adelantada[I]=K->Reloj;
			const float Resta=FMath::Max(0.f,R->EsperasVado[I]-Ahora);
			if(K->Reloj-Adelantada[I]>.7f && FMath::Abs(Cd-Resta)>.2f) Cd=Resta;
			EsperaVista[I]=Cd;
		}
	}

	// ---------- Cada cuadro ----------
	void Pintar(float Dt)
	{
		bool Fuera=false;
		// Al salir por una puerta la camara queda detras: ese aro no debe tapar la vista.
		FVector Vista=FVector::ZeroVector;
		FVector Cabeza=Pecho();
		// En la patrulla mira quien juega en este equipo, que tambien puede salir por la puerta de su companero.
		const auto* PC=Red() ? Mundo()->GetFirstPlayerController() : Cast<APlayerController>(K->Personaje()->GetController());
		const APawn* Mio=PC ? PC->GetPawn() : nullptr;
		if(Mio) Cabeza=Mio->GetActorLocation()+FVector(0,0,34);
		if(Mio && PC->GetViewTarget()==Mio)
		{
			FRotator R;
			PC->GetPlayerViewPoint(Vista,R);
		}
		for(auto& P:Portales)
		{
			if(!P.Aro.IsValid() || !P.Fondo.IsValid() || !P.Jirones.IsValid() || P.Vida<=0) continue;
			P.Edad+=Dt;
			bool Ver=P.Edad>=0 && P.Edad<P.Vida;
			if(!Vista.IsZero() && (&P==&Portales[PuertaA] || &P==&Portales[PuertaB]))
			{
				const double A=(Vista-P.Lugar)|P.Frente, B=(Cabeza-P.Lugar)|P.Frente;
				if(A*B<0) { const FVector X=FMath::Lerp(Vista,Cabeza,A/(A-B)); Ver&=FVector::Dist(X,P.Lugar)>P.Tam*62.f; }
			}
			if(P.Edad>=P.Vida) P.Vida=0;
			// Las puertas quedan abiertas mucho rato: pasado el gesto, Vado recupera el Aro de la espalda.
			Fuera|=P.Vida>0 && ((&P!=&Portales[PuertaA] && &P!=&Portales[PuertaB]) || P.Edad<.6f);
			if(Ver)
			{
				// Se abre con un pequeno rebote y se cierra de golpe.
				const float A=FMath::Clamp(P.Edad/.14f,0.f,1.f), Z=FMath::Clamp((P.Vida-P.Edad)/.12f,0.f,1.f);
				const float Abre=FMath::Max(.01f,(FMath::Sin(A*HALF_PI)+.12f*FMath::Sin(A*PI))*Z)*P.Tam;
				const FQuat Giro=FRotationMatrix::MakeFromZ(P.Frente).ToQuat(), Rueda(FVector::UpVector,P.Edad*.55f);
				P.Aro->SetWorldTransform(FTransform(Giro,P.Lugar,FVector(Abre,Abre,FMath::Min(Abre,1.5f))));
				P.Fondo->SetWorldTransform(FTransform(Giro,P.Lugar,FVector(Abre)));
				P.Jirones->SetWorldTransform(FTransform(Giro*Rueda,P.Lugar,FVector(Abre,Abre,FMath::Min(Abre,1.4f))));
			}
			P.Aro->SetVisibility(Ver);
			P.Fondo->SetVisibility(Ver);
			P.Jirones->SetVisibility(Ver);
		}
		for(auto& B:Brazos)
		{
			if(!B.Pieza.IsValid() || B.Vida<=0) continue;
			B.Edad+=Dt;
			const float Sale=FMath::Clamp((B.Edad-B.Golpe+.07f)/.07f,0.f,1.f), Vuelve=FMath::Clamp((B.Vida-B.Edad)/.08f,0.f,1.f);
			const float A=FMath::Square(Sale)*Vuelve;
			const bool Ver=B.Edad<B.Vida && A>.03f;
			if(B.Edad>=B.Vida) B.Vida=0;
			if(Ver)
			{
				const float Grueso=FMath::Clamp(B.Tam,1.f,1.7f);
				B.Pieza->SetWorldTransform(FTransform(B.Hacia.Rotation(),B.Lugar,FVector(B.Tam*A,Grueso,Grueso)));
			}
			B.Pieza->SetVisibility(Ver);
		}
		if(AroEspalda.IsValid()) AroEspalda->SetVisibility(!Fuera && !SinCuerpo);
		if(AgujaVisor.IsValid())
		{
			// La aguja busca la salida, o el norte del mundo si no hay ninguna.
			TArray<UKitFilo::FMarcaRumbo> Marcas;
			FVector Hacia(1,0,0);
			if(K->Reloj>=ProximaMarca)
			{
				ProximaMarca=K->Reloj+.25f;
				K->RumboVado(Marcas);
				if(const auto* S=Marcas.FindByPredicate([](const auto& M){return M.Clase==2;})) Hacia=S->Sitio-K->Personaje()->GetActorLocation();
				MetaAguja=(Hacia.Rotation()-K->Personaje()->GetActorRotation()).GetNormalized().Yaw;
			}
			Aguja+=FMath::FindDeltaAngleDegrees(Aguja,MetaAguja+6.f*FMath::Sin(5.f*K->Reloj))*(1.f-FMath::Exp(-5.f*Dt));
			AgujaVisor->SetRelativeTransform(FTransform(FRotator(0,Aguja,0))*SitioAguja);
		}
	}
	float ProximaMarca=0, MetaAguja=25.f;

	void Avanzar(float Dt)
	{
		auto* C=K->Personaje();
		Ventana=FMath::Max(0.f,Ventana-Dt);
		if(Ventana<=0) Paso=0;
		if(K->EstaMuerto())
		{
			CerrarPuertas();
			if(FinDesvio>0) CerrarDesvio();
			Serie=Pedido=false;
		}
		if(FinDesvio>0)
		{
			if(K->Reloj>=FinDesvio || K->bPasajero || K->bEmpujaCarga) CerrarDesvio();
			else Tragar();
		}
		// La zona cambia al viajar o al pasar por la escotilla: las puertas no siguen al otro lado.
		if(const int32 Z=K->Zona ? int32(K->Zona()) : ZonaVista; Z!=ZonaVista)
		{
			if(ZonaVista>=0 && Manda()) CerrarPuertas();
			ZonaVista=Z;
		}
		Cerrarse(Dt);
		Descender(Dt);
		Flotar(Dt);
		VolarDevueltas(Dt);
		Cruzar();
		Pintar(Dt);
		if(K->Reloj>=ProximaBruma && !K->EstaMuerto() && !SinCuerpo && C->GetVelocity().Size2D()>500.)
		{
			// Al correr deja niebla del casco atras.
			ProximaBruma=K->Reloj+.16f;
			Bruma(C->GetActorLocation()-C->GetActorForwardVector()*46.+FVector(0,0,104),.22f,.6f,2);
		}
		Conciliar();
		if(auto* R=Red(); R && Manda() && !R->TrazosVado.IsEmpty())
		{
			R->VerVado(R->TrazosVado);
			R->TrazosVado.Reset();
		}
	}
	void Acciones(bool Libre,int32 Manos,bool Golpe,bool NuevoGolpe,bool Fuerte,bool Tapa,bool Puerta,bool Cruz)
	{
		if(!Libre || Manos>=2) { Serie=Pedido=false; return; }
		const bool Pronto=K->Ocupado<=0 && Caida==ECaida::Nada && TiempoNiebla<=0;
		if(!Manos && Pronto)
		{
			if(Puerta && K->CdPaso<=0) { CerrarDesvio(); if(PonerPuertas()) return; }
			if(Cruz && K->CdCirculo<=0) { CerrarDesvio(); if(Convocar()) return; }
			if(Tapa && K->CdHumo<=0) { Desviar(); return; }
			if(Fuerte && K->CdPicada<=0) { CerrarDesvio(); if(K->Personaje()->GetCharacterMovement()->IsFalling() ? Lanzarse() : Juntar()) return; }
		}
		// Un flanco valido inicia la serie; mantener la continua. Una pulsacion adelantada se guarda.
		if(NuevoGolpe) Serie=Pedido=true;
		if(!Golpe) Serie=false;
		if(Pronto && (Pedido || Serie)) { CerrarDesvio(); Golpear(Manos>0); }
	}
	/** Al cambiar de personaje o al terminar no queda nada de Vado en el mundo. */
	void Recoger()
	{
		if(K->Personaje()) CerrarPuertas();
		for(auto& D:Devueltas)
		{
			if(D.Bola.IsValid()) D.Bola->DestroyComponent();
			if(D.Cola.IsValid()) D.Cola->DestroyComponent();
		}
		Devueltas.Reset();
		Cruces.Reset();
		Presa.Reset();
		TiempoCierre=FinDesvio=-1.f;
		TiempoNiebla=0;
		Caida=ECaida::Nada;
		Serie=Pedido=false;
		Paso=0;
		if(K->Personaje() && K->Personaje()->GetMesh()) MostrarCuerpo(true);
		for(auto& P:Portales)
		{
			P.Vida=0;
			for(auto* M:{P.Aro.Get(),P.Fondo.Get(),P.Jirones.Get()}) if(M) M->SetVisibility(false);
		}
		for(auto& B:Brazos) { B.Vida=0; if(B.Pieza.IsValid()) B.Pieza->SetVisibility(false); }
		if(AroEspalda.IsValid()) AroEspalda->SetVisibility(false);
		if(AgujaVisor.IsValid()) AgujaVisor->SetVisibility(false);
	}
};

bool UKitFilo::DesvioAbierto() const { return bVado && Vado && Vado->FinDesvio>0; }
void UKitFilo::VerTrazosVado(const TArray<FTrazoVado>& Trazos) { if(bVado && Vado) Vado->VerTrazos(Trazos); }
void UKitFilo::VerPuertasVado(const FPuertasVado& P)
{
	if(!bVado || !Vado || !Explorador.IsValid()) return;
	Vado->VerPuertas(P);
}
void UKitFilo::LlevadoVado(const FVector& Destino,const FVector& Suelo,bool Caida,float Giro)
{
	auto* C=Personaje();
	if(!C) return;
	// Los pasos dados antes del salto ya no valen: repetirlos al otro lado daria un tiron.
	if(auto* D=C->GetCharacterMovement()->GetPredictionData_Client_Character())
	{
		D->SavedMoves.Reset();
		D->PendingMove=nullptr;
		D->LastAckedMove=nullptr;
	}
	// La correccion del movimiento puede llegar antes que este aviso: entonces ya esta alli.
	if(FVector::Dist(C->GetActorLocation(),Destino)>(Caida ? 520. : 260.)) C->SetActorLocation(Destino,false,nullptr,ETeleportType::TeleportPhysics);
	if(auto* PC=Cast<APlayerController>(C->GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
	if(!Caida) FEstadoVado::Girar(C,Giro);
	if(Caida) { if(bVado && Vado) Vado->Llevado(Suelo); }
	else AudioJE::Local(C,TEXT("Eclipse_Retorno"),.55f);
}
int32 UKitFilo::PuertasQA() const { return Vado ? Vado->Abiertas : 0; }
void UKitFilo::CerrarPuertasQA() { if(Vado) Vado->CerrarPuertas(); }
int32 UKitFilo::DevueltasQA() const { return Vado ? Vado->Devueltas.Num() : 0; }

void UKitFilo::RumboVado(TArray<FMarcaRumbo>& Salida) const
{
	const auto* Yo=GetOwner();
	if(!bVado || !Yo) return;
	const FVector Aqui=Yo->GetActorLocation();
	auto Cerca=[&](const FVector& P){ return FVector::DistSquared(P,Aqui)<FMath::Square(VadoJE::Rumbo); };
	for(UKitFilo* Otro:Kits())
		if(const auto* C=Otro->Personaje(); C && Otro!=this && C->GetWorld()==GetWorld() && Cerca(C->GetActorLocation()))
			Salida.Add({C->GetActorLocation()+FVector(0,0,30),0,TEXT("Compañero")});
	for(TActorIterator<APlanetaMinas> It(GetWorld());It;++It)
	{
		if(!Zona || Zona()!=EZona::Veta) break;
		if(It->Carretilla.IsValid() && Cerca(It->Carretilla->GetActorLocation())) Salida.Add({It->Carretilla->GetActorLocation()+FVector(0,0,90),1,TEXT("Vagón")});
		TArray<const AMuestraVendible*> Sueltas;
		if(Explorador.IsValid())
		{
			// En la patrulla las muestras viven en el anfitrion: aqui se marcan las que llegan por red.
			TArray<const ACargaPatrulla*> Cargas;
			for(TActorIterator<ACargaPatrulla> G(GetWorld());G;++G) if(!G->Mano && !G->EnVagon && Cerca(G->Lugar)) Cargas.Add(*G);
			Cargas.Sort([&](const ACargaPatrulla& A,const ACargaPatrulla& B){ return FVector::DistSquared(A.Lugar,Aqui)<FVector::DistSquared(B.Lugar,Aqui); });
			for(int32 I=0;I<FMath::Min(3,Cargas.Num());++I) Salida.Add({Cargas[I]->Lugar+FVector(0,0,20),1,TEXT("Carga")});
		}
		else
		for(const auto& M:It->RecursosVeta) if(M.IsValid() && !M->EstaCargada() && !M->bEnJaula && !M->IsHidden() && Cerca(M->GetActorLocation())) Sueltas.Add(M.Get());
		Sueltas.Sort([&](const AMuestraVendible& A,const AMuestraVendible& B){ return FVector::DistSquared(A.GetActorLocation(),Aqui)<FVector::DistSquared(B.GetActorLocation(),Aqui); });
		for(int32 I=0;I<FMath::Min(3,Sueltas.Num());++I) Salida.Add({Sueltas[I]->GetActorLocation()+FVector(0,0,20),1,TEXT("Carga")});
		Salida.Add({It->PosicionRampa()+FVector(0,0,150),2,TEXT("Salida")});
	}
}
