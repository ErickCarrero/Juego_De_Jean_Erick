// -PruebaInterfaz -PruebaCuerpo -UserDir=... : recorre andar, correr, curvas, saltos, caidas, rampa, ataques, golpe y muerte con un personaje y
// deja la pose de cada cuadro en Saved/Cuerpo/<nombre>.csv. Lo lee Tools/MedirCuerpo.py.
//   -CuerpoPersonaje=0..4  Filo, Archer, Vado, Brasa, Giro       -CuerpoNombre=texto  nombre del archivo
//   -CuerpoApagado         je.Cuerpo 0, para comparar             -CuerpoFotos=muerte+golpe  guarda los cuadros de esos tramos, vistos de lado
// Usalo con -benchmark -fps=60: cada cuadro dura siempre lo mismo.
if(HayParametro(TEXT("PruebaCuerpo")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoCuerpo
	{
		FVector P=FVector::ZeroVector;
		FString Tramo, Datos, Nombre=TEXT("datos");
		TArray<FString> Fotos;
		TWeakObjectPtr<ACameraActor> Vigia;
		int32 Cuadro=0, Quien=0;
		float Hora=0, Rumbo0=0, InicioCurva=-1;
		FDelegateHandle Asa;
	};
	auto B=MakeShared<FBancoCuerpo>();
	FParse::Value(FCommandLine::Get(),TEXT("CuerpoPersonaje="),B->Quien);
	FParse::Value(FCommandLine::Get(),TEXT("CuerpoNombre="),B->Nombre);
	FString Lista;
	FParse::Value(FCommandLine::Get(),TEXT("CuerpoFotos="),Lista);
	Lista.ParseIntoArray(B->Fotos,TEXT("+"));
	if(HayParametro(TEXT("CuerpoApagado")))
		if(auto* V=IConsoleManager::Get().FindConsoleVariable(TEXT("je.Cuerpo"))) V->Set(0,ECVF_SetByConsole);
	auto TeclaCu=[Kit](FKey K,bool Abajo){
		if(!Kit()) return;
		auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
		PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
	};
	auto Baja=[En,TeclaCu](float T,FKey K){ En(T,[TeclaCu,K](){TeclaCu(K,true);}); };
	auto Sube=[En,TeclaCu](float T,FKey K){ En(T,[TeclaCu,K](){TeclaCu(K,false);}); };
	auto Fase=[En,B](float T,const TCHAR* N){ En(T,[B,N=FString(N)](){B->Tramo=N;}); };
	auto Poner=[En,Kit,B](float T,FVector D,float Yaw){ En(T,[Kit,B,D,Yaw](){
		auto* C=Kit()->Personaje();
		C->GetCharacterMovement()->StopMovementImmediately();
		C->SetActorLocationAndRotation(B->P+D+FVector(0,0,C->GetSimpleCollisionHalfHeight()+2),FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
		C->GetController()->SetControlRotation(FRotator(-6,Yaw,0));
	}); };
	En(1.6f,[this,Ver,B](){if(Menu.IsValid()) Menu->VistaPersonaje=B->Quien;Ver(EPantallaMenu::Personajes);});
	En(3.4f,[Kit,B](){if(Kit()) Kit()->ElegirPersonaje(B->Quien);});
	En(3.5f,[this](){PedirJugar();});
	En(4.5f,[this,Kit,B](){
		B->P=Kit()->Personaje()->GetActorLocation()+FVector(0,0,8500);
		auto Bloque=[this](const FVector& Centro,const FVector& Medio,const FRotator& Giro)
		{
			auto* A=GetWorld()->SpawnActor<AActor>();
			auto* Caja=NewObject<UBoxComponent>(A);
			A->SetRootComponent(Caja);
			Caja->SetBoxExtent(Medio);
			Caja->SetCollisionProfileName(TEXT("BlockAll"));
			Caja->SetWorldLocationAndRotation(Centro,Giro);
			Caja->RegisterComponent();
			auto* M=NewObject<UStaticMeshComponent>(A);
			M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetupAttachment(Caja);
			M->SetRelativeScale3D(Medio/50.);
			M->RegisterComponent();
		};
		Bloque(B->P-FVector(0,0,25),FVector(32000,32000,25),FRotator::ZeroRotator);
		// Rampa de 20 grados que sube hacia +X: su cara de arriba pasa por (0,8000,0).
		const FRotator Cuesta(20,0,0);
		Bloque(B->P+FVector(0,8000,0)+Cuesta.RotateVector(FVector(1500,0,-25)),FVector(1600,600,25),Cuesta);
	});
	Poner(4.8f,FVector(-20000,0,0),0);
	En(5.1f,[this,Kit,B](){
		if(!B->Fotos.IsEmpty())
		{
			B->Vigia=GetWorld()->SpawnActor<ACameraActor>();
			B->Vigia->GetCameraComponent()->SetConstraintAspectRatio(false);
			B->Vigia->GetCameraComponent()->SetFieldOfView(50.f);
			CastChecked<APlayerController>(Kit()->Personaje()->GetController())->SetViewTarget(B->Vigia.Get());
		}
		B->Datos=TEXT("cuadro,hora,tramo,vel,vz,yaw,suelo,piso,sep_l,sep_r,cam_z,estado,montaje,ranura,cuerpo,fisica");
		static const TCHAR* Huesos[]={TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05"),TEXT("head"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),
			TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("ball_l"),TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("ball_r")};
		for(auto* H:Huesos) for(auto* E:{TEXT("wx"),TEXT("wy"),TEXT("wz"),TEXT("ax"),TEXT("ay"),TEXT("az"),TEXT("qx"),TEXT("qy"),TEXT("qz"),TEXT("qw")}) B->Datos+=FString::Printf(TEXT(",%s_%s"),H,E);
		B->Datos+=TEXT("\n");
		B->Asa=FWorldDelegates::OnWorldPostActorTick.AddLambda([B,Kit](UWorld* W,ELevelTick,float Dt)
		{
			if(!Kit() || Kit()->GetWorld()!=W || W->IsPaused()) return;
			auto* C=Kit()->Personaje();
			auto* M=C->GetMesh();
			auto* PC=Cast<APlayerController>(C->GetController());
			if(!PC) return;
			B->Hora+=Dt;
			if(B->InicioCurva>=0) PC->SetControlRotation(FRotator(-6,B->Rumbo0+55.f*FMath::Sin((B->Hora-B->InicioCurva)*2.4f),0));
			if(B->Vigia.IsValid()) B->Vigia->SetActorLocationAndRotation(C->GetActorLocation()+FVector(0,-430,15),FRotator(-2,90,0));
			const float Piso=float(C->GetActorLocation().Z-C->GetSimpleCollisionHalfHeight());
			float Sep[2]={-999,-999};
			const TCHAR* Bolas[2]={TEXT("ball_l"),TEXT("ball_r")};
			for(int32 I=0;I<2;++I)
			{
				FHitResult H;
				const FVector Q=M->GetSocketLocation(Bolas[I]);
				if(W->LineTraceSingleByChannel(H,Q+FVector(0,0,60),Q-FVector(0,0,120),ECC_Pawn,FCollisionQueryParams(NAME_None,false,C))) Sep[I]=float((Q-H.ImpactPoint)|H.ImpactNormal);
			}
			const auto* An=Cast<UFiloAnimInstance>(M->GetAnimInstance());
			const auto* Mt=An ? An->GetCurrentActiveMontage() : nullptr;
			const FBodyInstance* Cab=M->GetBodyInstance(TEXT("head"));
			FString& S=B->Datos;
			S+=FString::Printf(TEXT("%d,%.4f,%s,%.2f,%.2f,%.2f,%d,%.3f,%.3f,%.3f,%.3f,%s,%s,%.3f,%.3f,%.3f"),B->Cuadro,B->Hora,B->Tramo.IsEmpty() ? TEXT("nada") : *B->Tramo,C->GetVelocity().Size2D(),
				C->GetVelocity().Z,C->GetActorRotation().Yaw,int(!C->GetCharacterMovement()->IsFalling()),Piso,Sep[0],Sep[1],PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation().Z : 0.,
				An ? *An->EstadoLocomocion().ToString() : TEXT("-"),Mt ? *Mt->GetName() : TEXT("-"),An ? An->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) : 0.f,
				An ? An->GetSlotMontageGlobalWeight(TEXT("CuerpoCompleto")) : 0.f,Cab && M->IsSimulatingPhysics(TEXT("head")) ? Cab->PhysicsBlendWeight : 0.f);
			for(auto* H:Huesos)
			{
				const FVector L=M->GetSocketLocation(H), A=C->GetActorQuat().UnrotateVector(L-C->GetActorLocation());
				const FQuat R=C->GetActorQuat().Inverse()*M->GetSocketQuaternion(H);
				S+=FString::Printf(TEXT(",%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.5f,%.5f,%.5f,%.5f"),L.X,L.Y,L.Z,A.X,A.Y,A.Z,R.X,R.Y,R.Z,R.W);
			}
			S+=TEXT("\n");
			if(B->Fotos.Contains(B->Tramo))
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Cuerpo/%s_%s_%04d.png"),*B->Nombre,*B->Tramo,B->Cuadro),false,false);
			++B->Cuadro;
		});
	});
	Fase(5.6f,TEXT("reposo"));
	Fase(6.4f,TEXT("trote"));    Baja(6.4f,EKeys::W);
	Fase(8.4f,TEXT("lateral"));  Sube(8.4f,EKeys::W); Baja(8.4f,EKeys::D);
	Fase(9.9f,TEXT("atras"));    Sube(9.9f,EKeys::D); Baja(9.9f,EKeys::S);
	Fase(11.f,TEXT("sprint"));   Sube(11.f,EKeys::S); Baja(11.f,EKeys::W); Baja(11.05f,EKeys::LeftShift);
	Fase(13.f,TEXT("curvas"));   En(13.f,[B](){B->InicioCurva=B->Hora;}); En(15.62f,[B](){B->InicioCurva=-1;});
	Fase(15.7f,TEXT("vuelta"));  En(15.7f,[Kit](){Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-6,180,0));});
	Fase(16.7f,TEXT("frena"));   Sube(16.7f,EKeys::W); Sube(16.7f,EKeys::LeftShift);
	Fase(17.8f,TEXT("salto"));   Baja(17.8f,EKeys::W); Baja(18.1f,EKeys::SpaceBar); Sube(18.25f,EKeys::SpaceBar); Sube(19.4f,EKeys::W);
	Fase(19.9f,TEXT("caida3"));  Poner(19.9f,FVector(0,0,300),0);
	Fase(21.4f,TEXT("caida9"));  Poner(21.4f,FVector(0,0,900),0);
	Fase(23.6f,TEXT("rampa_pie")); Poner(23.6f,FVector(500,8000,185),0);
	Fase(24.4f,TEXT("sube"));    Baja(24.4f,EKeys::W);
	Fase(26.f,TEXT("baja"));     En(26.f,[Kit](){Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-6,180,0));});
	Sube(27.4f,EKeys::W);
	Fase(27.6f,TEXT("prepara")); Poner(27.6f,FVector(-10000,0,0),0);
	Fase(28.4f,TEXT("combo"));
	for(float T:{28.5f,28.95f,29.4f}) { Baja(T,EKeys::LeftMouseButton); Sube(T+.09f,EKeys::LeftMouseButton); }
	Fase(31.f,TEXT("combo_mov")); Baja(31.f,EKeys::W);
	for(float T:{31.5f,31.95f,32.4f}) { Baja(T,EKeys::LeftMouseButton); Sube(T+.09f,EKeys::LeftMouseButton); }
	Sube(33.6f,EKeys::W);
	auto Herir=[En,Kit](float T,FVector Desde,float Dano){ En(T,[Kit,Desde,Dano](){
		auto* K=Kit(); auto* C=K->Personaje();
		K->Gracia=K->Invulnerable=0;
		K->RecibirGolpe(nullptr,Dano,true,C->GetActorLocation()+C->GetActorQuat().RotateVector(Desde));
	}); };
	Fase(34.6f,TEXT("golpe"));      Herir(34.6f,FVector(150,0,0),6);
	Fase(35.8f,TEXT("golpe_lado")); Herir(35.8f,FVector(0,150,0),6);
	Fase(37.f,TEXT("muerte"));      Herir(37.f,FVector(150,0,0),99999);
	Fase(39.9f,TEXT("revive"));
	En(41.4f,[this,B](){
		FWorldDelegates::OnWorldPostActorTick.Remove(B->Asa);
		FFileHelper::SaveStringToFile(B->Datos,*(FPaths::ProjectSavedDir()/TEXT("Cuerpo")/(B->Nombre+TEXT(".csv"))));
		UE_LOG(LogTemp,Display,TEXT("CUERPO_FIN personaje=%d cuadros=%d"),B->Quien,B->Cuadro);
		PedirSalir();
	});
	return;
}
