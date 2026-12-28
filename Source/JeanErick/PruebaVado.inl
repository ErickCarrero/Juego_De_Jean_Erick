// -PruebaInterfaz -PruebaVado -UserDir=... en un perfil aislado. Teclas reales sobre una plataforma vacia.
if(HayParametro(TEXT("PruebaVado")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoVado
	{
		FVector P;
		TWeakObjectPtr<AMonstruoPrueba> Rival, Otro;
		TWeakObjectPtr<ACameraActor> Vigia;
		TWeakObjectPtr<AActor> Muro;
		float Vida=0, Vida2=0, Vista=0, Vista2=0;
		int32 Errores=0, Casos=0;
	};
	auto B=MakeShared<FBancoVado>();
	auto Verificar=[B](const TCHAR* Caso,bool Ok,float Medida){
		++B->Casos;
		if(!Ok) ++B->Errores;
		UE_LOG(LogTemp,Display,TEXT("VADO_QA %s ok=%d valor=%.2f"),Caso,int(Ok),Medida);
	};
	auto TeclaVado=[Kit](FKey K,bool Abajo){
		if(!Kit()) return;
		auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
		PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
			Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
	};
	auto PulsarVado=[En,TeclaVado](float T,FKey K,float Dura=.09f){
		En(T,[TeclaVado,K](){TeclaVado(K,true);});
		En(T+Dura,[TeclaVado,K](){TeclaVado(K,false);});
	};
	// Camara propia de lado (como la lamina) o la del jugador.
	auto Mirar=[Kit,B](FVector Desde,FVector Hacia){
		auto* C=Kit()->Personaje();
		if(!B->Vigia.IsValid()) B->Vigia=C->GetWorld()->SpawnActor<ACameraActor>();
		B->Vigia->GetCameraComponent()->SetConstraintAspectRatio(false);
		B->Vigia->SetActorLocationAndRotation(B->P+Desde,(Hacia-Desde).Rotation());
		CastChecked<APlayerController>(C->GetController())->SetViewTarget(B->Vigia.Get());
	};
	auto Jugador=[Kit](){auto* C=Kit()->Personaje();CastChecked<APlayerController>(C->GetController())->SetViewTarget(C);};
	auto Situar=[B,Kit](){
		auto* P=Kit()->Personaje();
		P->GetCharacterMovement()->StopMovementImmediately();
		P->SetActorLocationAndRotation(B->P+FVector(0,0,P->GetSimpleCollisionHalfHeight()+2),FRotator::ZeroRotator);
		P->GetController()->SetControlRotation(FRotator(-6,0,0));
		Kit()->CdPaso=Kit()->CdHumo=Kit()->CdCirculo=Kit()->CdPicada=Kit()->CdEsquivar=0;
	};
	auto Limpiar=[B](){
		if(B->Rival.IsValid()) B->Rival->Destroy();
		if(B->Otro.IsValid()) B->Otro->Destroy();
		if(B->Muro.IsValid()) B->Muro->Destroy();
	};
	auto Poner=[this,B](TSubclassOf<AMonstruoPrueba> Clase,float X,float Y,bool Quieto){
		const FTransform Lugar(FRotator(0,180,0),B->P+FVector(X,Y,0));
		auto* M=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(Clase,Lugar,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		M->VidaMax=1500.f;
		M->FinishSpawning(Lugar);
		if(Quieto) M->SetActorTickEnabled(false);
		return M;
	};
	auto Bloque=[this](FVector Centro,FVector Medio,bool Ver){
		auto* A=GetWorld()->SpawnActor<AActor>();
		auto* Caja=NewObject<UBoxComponent>(A);
		A->SetRootComponent(Caja);
		Caja->SetBoxExtent(Medio);
		Caja->SetCollisionProfileName(TEXT("BlockAll"));
		Caja->SetWorldLocation(Centro);
		Caja->RegisterComponent();
		if(Ver)
		{
			auto* M=NewObject<UStaticMeshComponent>(A);
			M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetupAttachment(Caja);
			M->SetRelativeScale3D(Medio/50.);
			M->RegisterComponent();
		}
		return A;
	};
	auto Lejos=[B,Kit](){return float(Kit()->Personaje()->GetActorLocation().X-B->P.X);};
	auto Bien=[B,Kit](){
		// En pie, dentro de la plataforma y sin tocar nada.
		auto* C=Kit()->Personaje();
		const auto* Capsula=C->GetCapsuleComponent();
		const FVector D=C->GetActorLocation()-B->P;
		return D.Z>60 && D.Z<130 && FMath::Abs(D.X)<3200 && FMath::Abs(D.Y)<2200 && !C->GetWorld()->OverlapBlockingTestByChannel(C->GetActorLocation()+FVector(0,0,4),
			FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Capsula->GetScaledCapsuleRadius()-2,Capsula->GetScaledCapsuleHalfHeight()-4),FCollisionQueryParams(NAME_None,false,C));
	};
	En(1.6f,[this,Ver](){if(Menu.IsValid()) Menu->VistaPersonaje=2;Ver(EPantallaMenu::Personajes);});
	En(3.2f,[Foto](){Foto(TEXT("V00_ficha"));});
	En(3.4f,[Kit,Verificar](){Verificar(TEXT("elegir"),Kit() && Kit()->ElegirPersonaje(2) && Kit()->EsVado() && !Kit()->EsArcher() && !Kit()->EsFilo(),1);});
	En(3.5f,[this](){PedirJugar();});
	En(4.3f,[Foto](){Foto(TEXT("V01_puerto"));});
	En(4.5f,[Kit,B,Bloque](){
		B->P=Kit()->Personaje()->GetActorLocation()+FVector(0,0,8500);
		Bloque(B->P-FVector(0,0,25),FVector(3200,2200,25),true);
	});
	En(4.6f,Situar);
	En(4.8f,[Mirar](){Mirar(FVector(300,-130,110),FVector(0,0,92));});
	En(5.5f,[Foto](){Foto(TEXT("V02_frente"));});
	En(5.6f,[Mirar](){Mirar(FVector(-260,-190,130),FVector(0,0,95));});
	En(5.9f,[Foto](){Foto(TEXT("V03_espalda"));});
	// Carrera propia, vista de lado a mitad del recorrido.
	En(6.f,[Mirar](){Mirar(FVector(520,-430,115),FVector(520,0,90));});
	PulsarVado(6.05f,EKeys::W,1.05f);
	En(6.9f,[Foto,Verificar,Kit](){Foto(TEXT("V04_carrera"));const float V=Kit()->Personaje()->GetVelocity().Size2D();Verificar(TEXT("corre"),V>350,V);});
	// Un barrido de memoria no se lleva las mallas de los punos (cierre de las 04:26:59).
	En(7.3f,[](){GEngine->ForceGarbageCollection(true);});
	// Golpe lejano a 7 m, tres seguidos.
	En(7.5f,[B,Poner,Situar,Mirar](){
		Situar();
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),700,0,true);
		B->Vida=B->Rival->VidaActual();
		Mirar(FVector(330,470,165),FVector(335,0,100));
	});
	PulsarVado(7.9f,EKeys::LeftMouseButton);
	En(8.07f,[Foto](){Foto(TEXT("V05_golpe"));});
	En(8.35f,[B,Verificar](){const float D=B->Vida-B->Rival->VidaActual();Verificar(TEXT("golpe_uno"),D>=30,D);});
	PulsarVado(8.4f,EKeys::LeftMouseButton);
	En(8.75f,[B](){B->Vida=B->Rival->VidaActual();});
	PulsarVado(8.9f,EKeys::LeftMouseButton);
	En(9.11f,[Foto](){Foto(TEXT("V06_golpe_tres"));});
	En(9.4f,[B,Verificar,Limpiar](){const float D=B->Vida-B->Rival->VidaActual();Verificar(TEXT("golpe_tres"),D>=60,D);Limpiar();});
	// La misma serie vista por el jugador.
	En(9.42f,[B,Poner,Situar,Jugador](){Situar();Jugador();B->Otro=Poner(AMonstruoPrueba::StaticClass(),600,0,true);});
	PulsarVado(9.6f,EKeys::LeftMouseButton);
	En(9.79f,[Foto](){Foto(TEXT("V20_golpe_jugador"));});
	En(10.1f,Limpiar);
	// Detras de un muro no llega.
	En(10.12f,[B,Poner,Situar,Bloque](){
		Situar();
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),700,0,true);
		B->Muro=Bloque(B->P+FVector(350,0,250),FVector(15,900,250),true);
		B->Vida=B->Rival->VidaActual();
	});
	PulsarVado(10.2f,EKeys::LeftMouseButton);
	En(10.6f,[B,Verificar,Limpiar](){const float D=B->Vida-B->Rival->VidaActual();Verificar(TEXT("golpe_muro"),D<=0,D);Limpiar();});
	// Cierre.
	En(10.62f,[B,Poner,Situar,Mirar](){
		Situar();
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),650,0,false);
		B->Rival->Aturdir(.3f);
		B->Vida=B->Rival->VidaActual();
		Mirar(FVector(330,500,190),FVector(335,0,100));
	});
	PulsarVado(10.8f,EKeys::F);
	En(11.08f,[Foto](){Foto(TEXT("V07_cierre"));});
	En(11.18f,[Foto](){Foto(TEXT("V08_cierre_junto"));});
	En(11.5f,[B,Verificar,Limpiar](){
		const float D=B->Vida-B->Rival->VidaActual();
		Verificar(TEXT("cierre_dano"),D>=50,D);
		Verificar(TEXT("cierre_aturde"),B->Rival->EstaAturdido(),1);
		Limpiar();
	});
	// Desvio: la polilla dispara y recibe su propio tiro.
	En(11.7f,[B,Poner,Situar,Kit,Mirar](){
		Situar();
		B->Rival=Poner(APolillaVeta::StaticClass(),650,0,false);
		B->Vida=B->Rival->VidaActual();
		B->Vida2=Kit()->VidaActual();
		Mirar(FVector(270,380,160),FVector(170,0,115));
	});
	for(int32 I=0;I<30;++I) En(11.9f+I*.12f,[B,Kit,TeclaVado](){
		const AEnemigoJE* E=B->Rival.Get();
		TeclaVado(EKeys::RightMouseButton,Kit() && E && E->EnVuelo() && Kit()->CdHumo<=0);
	});
	for(int32 I=0;I<90;++I) En(11.93f+I*.04f,[B,Kit,Foto](){
		if(!Kit() || !Kit()->DesvioAbierto()) return;
		if(++B->Vista==6) Foto(TEXT("V09_desvio"));
		if(Kit()->DevueltasQA() && ++B->Vista2==6) Foto(TEXT("V10_devuelto"));
	});
	En(15.8f,[B,Kit,Verificar,Limpiar,TeclaVado](){
		TeclaVado(EKeys::RightMouseButton,false);
		Verificar(TEXT("desvio_protege"),Kit()->VidaActual()>=B->Vida2-.1f,B->Vida2-Kit()->VidaActual());
		Verificar(TEXT("desvio_devuelve"),B->Rival->VidaActual()<B->Vida,B->Vida-B->Rival->VidaActual());
		Limpiar();
	});
	// Niebla: avanza y es invulnerable, pero no atraviesa a un enemigo.
	En(16.1f,[Situar,Mirar](){Situar();Mirar(FVector(150,330,125),FVector(120,0,90));});
	PulsarVado(16.3f,EKeys::Q);
	En(16.42f,[Foto,Kit,Verificar](){Foto(TEXT("V11_niebla"));Verificar(TEXT("niebla_invulnerable"),Kit()->Esquivando(),1);});
	En(16.95f,[Lejos,Verificar,Kit](){Verificar(TEXT("niebla_avanza"),Lejos()>180 && Kit()->Personaje()->GetMesh()->IsVisible(),Lejos());});
	En(17.1f,[B,Poner,Situar](){Situar();B->Rival=Poner(AMonstruoPrueba::StaticClass(),220,0,true);});
	PulsarVado(17.6f,EKeys::Q);
	En(18.2f,[Lejos,Verificar,Limpiar](){Verificar(TEXT("niebla_no_atraviesa"),Lejos()<220,Lejos());Limpiar();});
	// Paso doble: C abre una, C en otro sitio la conecta, C cierra las dos. No caduca ni tiene alcance.
	auto Llevar=[Kit](FVector X){
		auto* C=Kit()->Personaje();
		C->GetCharacterMovement()->StopMovementImmediately();
		C->SetActorLocation(X+FVector(0,0,C->GetSimpleCollisionHalfHeight()+2),false,nullptr,ETeleportType::TeleportPhysics);
		C->GetController()->SetControlRotation(FRotator(-1.5,0,0));
	};
	En(18.5f,[Situar,Kit,Jugador](){Situar();Jugador();Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-1.5,0,0));});
	PulsarVado(18.8f,EKeys::C);
	En(19.1f,[Kit,Verificar,Foto](){Verificar(TEXT("paso_primera"),Kit()->PuertasQA()==1,Kit()->PuertasQA());Foto(TEXT("V12_paso_jugador"));});
	En(19.2f,[Llevar,B](){Llevar(B->P+FVector(1500,0,0));});
	PulsarVado(19.4f,EKeys::C);
	En(19.7f,[Kit,Verificar,Foto](){Verificar(TEXT("paso_conecta"),Kit()->PuertasQA()==2,Kit()->PuertasQA());Foto(TEXT("V13_paso"));});
	// Entra de cara a la segunda y sale por la primera, mirando hacia donde Vado la abrio.
	PulsarVado(19.8f,EKeys::W,.6f);
	En(20.5f,[Lejos,Bien,Verificar,Foto,Kit](){
		Verificar(TEXT("paso_ida"),Lejos()<400 && Bien(),Lejos());
		const float Vuelta=FMath::Abs(FMath::FindDeltaAngleDegrees(180.f,float(Kit()->Personaje()->GetControlRotation().Yaw)));
		Verificar(TEXT("paso_gira"),Vuelta<5,Vuelta);
		Foto(TEXT("V14_salida"));
	});
	PulsarVado(20.6f,EKeys::S,1.1f);
	En(21.9f,[Lejos,Bien,Verificar](){Verificar(TEXT("paso_vuelta"),Lejos()>900 && Bien(),Lejos());});
	// Antes duraba 6 s.
	En(26.f,[Kit,Verificar](){Verificar(TEXT("paso_no_caduca"),Kit()->PuertasQA()==2,Kit()->PuertasQA());});
	PulsarVado(26.1f,EKeys::C);
	En(26.4f,[Kit,Verificar](){Verificar(TEXT("paso_cierra"),Kit()->PuertasQA()==0,Kit()->PuertasQA());});
	// Contra un muro la abre antes de el o a un lado. La otra, a 300 m.
	En(26.5f,[Situar,Llevar,B,Bloque](){Situar();B->Muro=Bloque(B->P+FVector(900,0,250),FVector(15,900,250),true);Llevar(B->P+FVector(780,0,0));});
	PulsarVado(26.7f,EKeys::C);
	En(26.95f,[Kit,Verificar,Limpiar](){Verificar(TEXT("paso_muro"),Kit()->PuertasQA()==1,Kit()->PuertasQA());Limpiar();});
	En(27.f,[Llevar,B,Bloque](){B->Muro=Bloque(B->P+FVector(30000,0,-25),FVector(900,900,25),true);Llevar(B->P+FVector(30000,0,0));});
	PulsarVado(27.3f,EKeys::C);
	PulsarVado(27.65f,EKeys::W,.5f);
	En(28.3f,[Lejos,Bien,Kit,Verificar,Limpiar](){Verificar(TEXT("paso_lejos"),Kit()->PuertasQA()==2 && Lejos()<1500 && Bien(),Lejos());Limpiar();});
	// Sin suelo al otro lado nadie cruza: se intenta desde el mismo marco.
	PulsarVado(28.4f,EKeys::S,.6f);
	En(29.2f,[Lejos,Bien,Verificar](){Verificar(TEXT("paso_sin_suelo"),Lejos()<3000 && Bien(),Lejos());});
	PulsarVado(29.3f,EKeys::C);
	// En pleno aire no abre nada.
	En(29.9f,[Llevar,B](){Llevar(B->P+FVector(0,0,900));});
	PulsarVado(29.95f,EKeys::C,.05f);
	En(30.2f,[Kit,Verificar](){Verificar(TEXT("paso_en_aire"),Kit()->PuertasQA()==0,Kit()->PuertasQA());});
	// Ida y vuelta de personaje: cierra las puertas anteriores.
	En(31.6f,[Kit](){Kit()->ElegirPersonaje(0);Kit()->ElegirPersonaje(2);});
	// Encrucijada sobre dos rivales.
	En(31.8f,[B,Poner,Situar,Mirar](){
		Situar();
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),760,-60,true);
		B->Otro=Poner(AMonstruoPrueba::StaticClass(),900,60,true);
		B->Vida=B->Rival->VidaActual();
		B->Vida2=B->Otro->VidaActual();
		Mirar(FVector(-110,-250,235),FVector(700,30,125));
	});
	PulsarVado(32.f,EKeys::R);
	En(32.42f,[Foto](){Foto(TEXT("V15_encrucijada"));});
	En(32.64f,[Foto](){Foto(TEXT("V16_encrucijada_golpe"));});
	En(33.f,[B,Verificar](){
		Verificar(TEXT("encrucijada_uno"),B->Vida-B->Rival->VidaActual()>=110,B->Vida-B->Rival->VidaActual());
		Verificar(TEXT("encrucijada_dos"),B->Vida2-B->Otro->VidaActual()>=110,B->Vida2-B->Otro->VidaActual());
	});
	// Caida: salta y cae junto a los mismos rivales.
	En(33.4f,[B,Situar,Kit,Mirar](){
		Situar();
		B->Otro->Destroy();
		B->Rival->SetActorLocation(B->P+FVector(850,170,0));
		B->Vida=B->Rival->VidaActual();
		Mirar(FVector(400,840,300),FVector(420,0,235));
	});
	PulsarVado(33.6f,EKeys::SpaceBar);
	En(33.75f,[Kit](){Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-17,0,0));});
	PulsarVado(33.85f,EKeys::F);
	En(33.96f,[Foto](){Foto(TEXT("V17_caida_entra"));});
	En(34.12f,[Foto](){Foto(TEXT("V18_caida"));});
	En(34.33f,[Foto](){Foto(TEXT("V19_impacto"));});
	En(35.f,[B,Lejos,Bien,Verificar,Limpiar](){
		Verificar(TEXT("caida_llega"),Lejos()>350 && Bien(),Lejos());
		Verificar(TEXT("caida_dano"),B->Vida-B->Rival->VidaActual()>=70,B->Vida-B->Rival->VidaActual());
		Limpiar();
	});
	// Bajo un techo bajo no puede caer: no gasta la recarga ni entra en el.
	En(35.3f,[B,Situar,Bloque](){Situar();B->Muro=Bloque(B->P+FVector(900,0,215),FVector(420,900,15),true);});
	PulsarVado(35.5f,EKeys::SpaceBar);
	En(35.65f,[Kit](){Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-12,0,0));});
	PulsarVado(35.75f,EKeys::F);
	En(37.2f,[Bien,Lejos,Verificar,Limpiar](){Verificar(TEXT("caida_techo"),Bien(),Lejos());Limpiar();});
	// Cambiar de personaje con puertas abiertas no deja nada.
	En(38.f,[Situar,Jugador](){Situar();Jugador();});
	PulsarVado(38.2f,EKeys::C);
	En(39.2f,[Kit,Verificar](){
		const bool Cambio=Kit()->ElegirPersonaje(0);
		int32 Restos=0;
		TArray<UStaticMeshComponent*> Piezas;
		Kit()->Personaje()->GetComponents(Piezas);
		for(auto* M:Piezas) if(M->GetStaticMesh() && M->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Vado")) && M->IsVisible()) ++Restos;
		Verificar(TEXT("cambio_limpio"),Cambio && Kit()->EsFilo() && !Restos,Restos);
	});
	// Filo y Archer comparten el nodo de los pies: la pose de Vado no debe mezclarse con ellos.
	En(39.4f,[B](){B->Vista=FPoseVado::Mezclas;});
	En(39.8f,[Kit,B,Verificar](){Verificar(TEXT("filo_sin_pose"),FPoseVado::Mezclas==B->Vista,FPoseVado::Mezclas-B->Vista);Kit()->ElegirPersonaje(1);});
	En(40.f,[B](){B->Vista=FPoseVado::Mezclas;});
	En(40.4f,[Kit,B,Verificar](){Verificar(TEXT("archer_sin_pose"),Kit()->EsArcher() && FPoseVado::Mezclas==B->Vista,FPoseVado::Mezclas-B->Vista);});
	En(40.6f,[Kit,Verificar](){Verificar(TEXT("volver_a_vado"),Kit()->ElegirPersonaje(2) && Kit()->EsVado(),1);});
	// Con el detalle mas bajo, que quita huesos, la pose sigue entera.
	En(40.8f,[Kit,B](){B->Vista=FPoseVado::Mezclas;auto* M=Kit()->Personaje()->GetMesh();M->SetForcedLOD(M->GetNumLODs());});
	En(41.4f,[Kit,B,Verificar](){Verificar(TEXT("pose_mezclada"),FPoseVado::Mezclas>B->Vista,Kit()->Personaje()->GetMesh()->GetNumLODs());Kit()->Personaje()->GetMesh()->SetForcedLOD(0);});
	// Las dos puertas juntas, para la foto de la ficha.
	En(41.6f,[Situar,Kit,Mirar](){
		Situar();
		Kit()->CdPaso=0;
		Kit()->Personaje()->GetController()->SetControlRotation(FRotator(-9,17,0));
		Mirar(FVector(-400,-90,190),FVector(300,-10,125));
	});
	PulsarVado(41.8f,EKeys::C);
	En(42.1f,[Llevar,B](){Llevar(B->P+FVector(620,190,0));});
	PulsarVado(42.35f,EKeys::C);
	En(42.8f,[Foto,Kit,Verificar](){Foto(TEXT("V21_paso_doble"));Verificar(TEXT("paso_foto"),Kit()->PuertasQA()==2,Kit()->PuertasQA());});
	En(43.2f,[this,Kit,B,Limpiar](){
		Limpiar();
		UE_LOG(LogTemp,Display,TEXT("VADO_QA_FIN ok=%d casos=%d errores=%d"),int(!B->Errores),B->Casos,B->Errores);
		PedirSalir();
	});
	return;
}
