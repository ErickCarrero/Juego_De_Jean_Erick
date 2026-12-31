// -PruebaInterfaz -PruebaCarrera -UserDir=... : Giro trota, corre, va a fondo, traza una S, frena, salta y ataca corriendo.
// Deja Saved/Carrera/datos.csv con la pose de cada cuadro. Con -CarreraFotos=espalda o =lado guarda ademas todos los cuadros.
// Con -CarreraCombo hace solo el Redoble: quieto, golpe a golpe, andando, corriendo, tras un quiebro, en el aire y a fondo.
// Usalo con -benchmark -fps=30 (fotos) o -fps=60 (medida): cada cuadro dura siempre lo mismo.
if(HayParametro(TEXT("PruebaCarrera")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoCarrera
	{
		FVector P=FVector::ZeroVector;
		FString Tramo, Vista, Datos;
		TWeakObjectPtr<ACameraActor> Vigia;
		int32 Cuadro=0;
		float Hora=0, Rumbo0=0, InicioCurva=-1;
		FDelegateHandle Asa;
	};
	auto B=MakeShared<FBancoCarrera>();
	FParse::Value(FCommandLine::Get(),TEXT("CarreraFotos="),B->Vista);
	auto TeclaC=[Kit](FKey K,bool Abajo){
		if(!Kit()) return;
		auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
		PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
	};
	auto Baja=[En,TeclaC](float T,FKey K){ En(T,[TeclaC,K](){TeclaC(K,true);}); };
	auto Sube=[En,TeclaC](float T,FKey K){ En(T,[TeclaC,K](){TeclaC(K,false);}); };
	auto Fase=[En,B](float T,const TCHAR* N){ En(T,[B,N=FString(N)](){B->Tramo=N;}); };
	En(1.6f,[this,Ver](){if(Menu.IsValid()) Menu->VistaPersonaje=4;Ver(EPantallaMenu::Personajes);});
	En(3.4f,[Kit](){Kit()->ElegirPersonaje(4);});
	En(3.5f,[this](){PedirJugar();});
	En(4.5f,[this,Kit,B](){
		auto* C=Kit()->Personaje();
		B->P=C->GetActorLocation()+FVector(0,0,8500);
		auto* A=GetWorld()->SpawnActor<AActor>();
		auto* Caja=NewObject<UBoxComponent>(A);
		A->SetRootComponent(Caja);
		Caja->SetBoxExtent(FVector(32000,32000,25));
		Caja->SetCollisionProfileName(TEXT("BlockAll"));
		Caja->SetWorldLocation(B->P-FVector(0,0,25));
		Caja->RegisterComponent();
		auto* M=NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(Caja);
		M->SetRelativeScale3D(FVector(640,640,.5));
		M->RegisterComponent();
		C->GetCharacterMovement()->StopMovementImmediately();
		C->SetActorLocationAndRotation(B->P+FVector(-25000,0,C->GetSimpleCollisionHalfHeight()+2),FRotator::ZeroRotator);
		C->GetController()->SetControlRotation(FRotator(-6,0,0));
	});
	En(5.f,[this,Kit,B](){
		if(B->Vista==TEXT("lado"))
		{
			B->Vigia=GetWorld()->SpawnActor<ACameraActor>();
			B->Vigia->GetCameraComponent()->SetConstraintAspectRatio(false);
			B->Vigia->GetCameraComponent()->SetFieldOfView(50.f);
			CastChecked<APlayerController>(Kit()->Personaje()->GetController())->SetViewTarget(B->Vigia.Get());
		}
		B->Asa=FWorldDelegates::OnWorldPostActorTick.AddLambda([B,Kit](UWorld* W,ELevelTick,float Dt)
		{
			if(!Kit() || Kit()->GetWorld()!=W) return;
			auto* C=Kit()->Personaje();
			auto* M=C->GetMesh();
			B->Hora+=Dt;
			// Curva en S: el rumbo oscila con la camara, como con el raton.
			if(B->InicioCurva>=0) C->GetController()->SetControlRotation(FRotator(-6,B->Rumbo0+55.f*FMath::Sin((B->Hora-B->InicioCurva)*2.4f),0));
			if(B->Vigia.IsValid())
			{
				const FVector Yo=C->GetActorLocation()+FVector(0,0,8);
				B->Vigia->SetActorLocationAndRotation(Yo+FVector(0,-430,15),FRotator(-2,90,0));
			}
			static const TCHAR* Huesos[]={TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("neck_01"),TEXT("head"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
				TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("ball_l"),TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("ball_r")};
			static const TCHAR* Formas[]={TEXT("HombroAlto_l"),TEXT("HombroAtras_l"),TEXT("HombroAlto_r"),TEXT("HombroAtras_r"),TEXT("CuernoAtras"),TEXT("CuernoLado")};
			const FVector V=C->GetVelocity();
			FString& S=B->Datos;
			S+=FString::Printf(TEXT("%d,%.4f,%s,%.2f,%.2f,%.2f,%d,%.3f"),B->Cuadro,B->Hora,B->Tramo.IsEmpty() ? TEXT("nada") : *B->Tramo,V.Size2D(),V.Z,C->GetActorRotation().Yaw,int(!C->GetCharacterMovement()->IsFalling()),
				C->GetActorLocation().Z-C->GetSimpleCollisionHalfHeight());
			for(auto* F:Formas) S+=FString::Printf(TEXT(",%.4f"),M->GetMorphTarget(F));
			for(auto* H:Huesos)
			{
				const FTransform T=M->GetSocketTransform(H,RTS_World);
				const FQuat Q=M->GetSocketQuaternion(H), R=C->GetActorQuat().Inverse()*Q;
				const FVector L=T.GetLocation(), A=C->GetActorQuat().UnrotateVector(L-C->GetActorLocation());
				S+=FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.5f,%.5f,%.5f,%.5f"),L.X,L.Y,L.Z,A.X,A.Y,A.Z,R.X,R.Y,R.Z,R.W);
			}
			const auto* An=Cast<UFiloAnimInstance>(M->GetAnimInstance());
			S+=FString::Printf(TEXT(",0|%s|%s|%.2f|%.2f\n"),An ? *An->EstadoLocomocion().ToString() : TEXT("-"),An && An->GetCurrentActiveMontage() ? *An->GetCurrentActiveMontage()->GetName() : TEXT("-"),
				An ? An->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) : 0.f,An ? An->GetSlotMontageGlobalWeight(TEXT("CuerpoCompleto")) : 0.f);
			if(!B->Vista.IsEmpty() && !B->Tramo.IsEmpty() && B->Tramo!=TEXT("fin"))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Carrera/%s_%04d_%s.png"),*B->Vista,B->Cuadro,*B->Tramo),false,false);
			++B->Cuadro;
		});
	});
	const bool SoloCombo=HayParametro(TEXT("CarreraCombo"));
	if(SoloCombo)
	{
		// El clic mantenido encadena: cuatro golpes, 1,38 s.
		auto Clic=[Baja,Sube](float T,float Dura){ Baja(T,EKeys::LeftMouseButton); Sube(T+Dura,EKeys::LeftMouseButton); };
		Fase(5.6f,TEXT("quieto"));   Clic(5.8f,1.2f);
		for(int32 I=0;I<3;++I) { Fase(8.f+2.2f*I,*FString::Printf(TEXT("corte%d"),I+1)); Clic(8.1f+2.2f*I,I ? .1f+.26f*I : .08f); }
		Fase(14.8f,TEXT("andando"));  Baja(14.8f,EKeys::W); Clic(15.4f,1.2f);
		Fase(17.4f,TEXT("uno"));      Clic(17.6f,.08f);
		Fase(18.6f,TEXT("sprint"));   Baja(18.6f,EKeys::LeftShift); Clic(19.4f,2.6f);
		Fase(23.f,TEXT("quiebro"));   Clic(23.2f,.08f); Baja(23.5f,EKeys::Q); Sube(23.6f,EKeys::Q); Clic(23.75f,1.2f);
		Fase(25.8f,TEXT("aire"));     Baja(26.f,EKeys::SpaceBar); Sube(26.3f,EKeys::SpaceBar); Clic(26.15f,1.f);
		Fase(28.f,TEXT("fondo"));     Baja(28.1f,EKeys::C); Sube(28.2f,EKeys::C); Clic(28.5f,.8f);
	}
	else
	{
	Fase(5.6f,TEXT("reposo"));
	Fase(6.f,TEXT("trote"));   Baja(6.f,EKeys::W);
	Fase(9.f,TEXT("sprint"));  Baja(9.f,EKeys::LeftShift);
	Fase(12.f,TEXT("frena"));  Sube(12.f,EKeys::LeftShift); Sube(12.f,EKeys::W);
	Fase(13.5f,TEXT("arranca")); Baja(13.5f,EKeys::W);
	Fase(14.2f,TEXT("fondo")); Baja(14.2f,EKeys::C); Sube(14.3f,EKeys::C);
	Fase(18.4f,TEXT("trasfondo")); Sube(19.f,EKeys::W);
	Fase(20.f,TEXT("curvas")); Baja(20.f,EKeys::W); Baja(20.05f,EKeys::LeftShift);
	En(20.8f,[B](){B->InicioCurva=B->Hora;});
	En(26.03f,[B](){B->InicioCurva=-1;});
	Fase(26.05f,TEXT("salto")); Baja(26.1f,EKeys::SpaceBar); Sube(26.3f,EKeys::SpaceBar);
	Fase(27.8f,TEXT("ataque"));
	for(float T:{27.9f,28.35f,28.8f}) { Baja(T,EKeys::LeftMouseButton); Sube(T+.09f,EKeys::LeftMouseButton); }
	}
	Fase(29.6f,TEXT("fin")); Sube(29.6f,EKeys::W); Sube(29.6f,EKeys::LeftShift);
	En(30.2f,[this,B](){
		FWorldDelegates::OnWorldPostActorTick.Remove(B->Asa);
		FFileHelper::SaveStringToFile(B->Datos,*(FPaths::ProjectSavedDir()/TEXT("Carrera/datos.csv")));
		UE_LOG(LogTemp,Display,TEXT("CARRERA_FIN cuadros=%d"),B->Cuadro);
		PedirSalir();
	});
	return;
}
