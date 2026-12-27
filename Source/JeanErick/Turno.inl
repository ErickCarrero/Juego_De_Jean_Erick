// El último turno. Todo en coordenadas de la galería, sin cambiar la ruta ni sus colisiones.
void APlanetaMinas::MontarTurno()
{
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("SinTurno"))) return;
#endif
	if (GetNetMode()==NM_DedicatedServer) return;
	auto* Rack=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/Turno/SM_Turno_Rescate.SM_Turno_Rescate"));
	auto* Puente=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/Turno/SM_Turno_Valvula.SM_Turno_Valvula"));
	if (!Rack || !Puente) return;
	auto Montar=[this](UStaticMesh* M,int I,FVector P,double Giro,FVector Escala=FVector::OneVector)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Raiz);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		C->SetRelativeLocationAndRotation(P,FRotator(0,180.+15.*I+FMath::RadiansToDegrees(.035)+Giro,0));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetRelativeScale3D(Escala);
		C->SetCullDistance(6700.f);
		C->RegisterComponent();
		Piezas3D.Add(C);
	};
	for(int I : {5,8})
	{
		const int S=I==5 ? 1 : -1;
		Montar(Rack,I,EnGaleria(I,1660,1106*S,-2),S==1 ? 0. : 180.);
		Luz(EnGaleria(I,1660,982*S,218),S==1 ? FLinearColor(1,.52f,.18f) : FLinearColor(.24f,.87f,1),4,326);
	}
	Montar(Puente,5,EnGaleria(5,2580,0,355),-90.);
	Luz(EnGaleria(5,2395,0,395),FLinearColor(1,.47f,.16f),9,471);
#if !UE_BUILD_SHIPPING
	if(!FParse::Param(FCommandLine::Get(),TEXT("SinGaleriasVivas")))
#endif
	{
		auto Cargar=[](FString Nombre)
		{
			return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/GaleriasVivas/SM_GV_%s.SM_GV_%s"),*Nombre,*Nombre));
		};
		auto* Acceso=Cargar(TEXT("Acceso"));
		auto* Casco=Cargar(TEXT("Casco"));
		for(int I : {5,8,10})
		{
			auto* Equipo=Cargar(FString::FromInt(I));
			if(!ensure(Equipo && Acceso && Casco)) continue;
			const FVector Origen=EnGaleria(I,0,0,0);
			const FVector Centro=I==10 ? EnGaleria(I,660,0,0) : Origen;
			const FVector Escala=I==10 ? FVector(.45,.8,.8) : FVector::OneVector;
			Montar(Acceso,I,Origen,0);
			Montar(Casco,I,Centro,0,Escala);
			Montar(Equipo,I,Centro,0,Escala);
			const FLinearColor Color=I==5 ? FLinearColor(1,.41f,.09f) : I==8 ? FLinearColor(.08f,.82f,1) : FLinearColor(.53f,.28f,1);
			Luz(EnGaleria(I,1870,0,730),Color,23,873);
			Luz(EnGaleria(I,3490,0,901),Color,14,658);
			UE_LOG(LogTemp,Display,TEXT("GALERIA_VIVA %d"),I);
		}
	}
	bSonidoTurno=true;
	UE_LOG(LogTemp,Display,TEXT("TURNO_MINA puestos=2 valvula=1"));
}

void APlanetaMinas::EscucharTurno()
{
	ProximaEscucha=Tiempo+.6f;
	const APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
	if (!P || !P->IsLocallyControlled() || IsHidden()) return;
	const FVector Oyente=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
	// Una toma ocasional de la maquinaria. No atraviesa el pozo ni sigue al jugador.
	for(int I : {5,8,10})
	{
		const FVector Fuente=EnGaleria(I,I==5 ? 2520 : 2040,I==8 ? -960 : 0,I==10 ? 505 : 330);
		if(FVector::DistSquared(Oyente,Fuente)>FMath::Square(1150.)) continue;
		AudioJE::Mundo(this,I==8 ? TEXT("Fondo_Gruta") : TEXT("Fondo_Ventilacion"),
			GetActorTransform().TransformPosition(Fuente),I==5 ? .19f : .14f);
		ProximaEscucha=Tiempo+FMath::FRandRange(29.f,54.f);
		// El modificador expira solo y multiplica el volumen elegido en Opciones.
		if(!PausaTurno)
		{
			if(auto* Canal=AudioJE::Clase(TEXT("Musica")))
			{
				PausaTurno=NewObject<USoundMix>(this);
				PausaTurno->FadeInTime=.35f;
				PausaTurno->Duration=1.4f;
				PausaTurno->FadeOutTime=1.7f;
				auto& Ajuste=PausaTurno->SoundClassEffects.AddDefaulted_GetRef();
				Ajuste.SoundClassObject=Canal;
				Ajuste.VolumeAdjuster=.77f;
			}
		}
		if(PausaTurno) UGameplayStatics::PushSoundMixModifier(this,PausaTurno);
		UE_LOG(LogTemp,Verbose,TEXT("TURNO_AUDIO galeria=%d"),I);
		break;
	}
}
