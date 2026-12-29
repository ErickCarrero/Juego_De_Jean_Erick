// -PruebaInterfaz -PruebaBrasa -UserDir=... en un perfil aislado. Teclas reales sobre una plataforma vacia.
if(HayParametro(TEXT("PruebaBrasa")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoBrasa
	{
		FVector P;
		TWeakObjectPtr<AMonstruoPrueba> Rival, Otro;
		TWeakObjectPtr<ACameraActor> Vigia;
		TWeakObjectPtr<AActor> Muro;
		float Vida=0, Vida2=0, Vista=0, Alto=0;
		int32 Errores=0, Casos=0;
	};
	auto B=MakeShared<FBancoBrasa>();
	auto Verificar=[B](const TCHAR* Caso,bool Ok,float Medida){
		++B->Casos;
		if(!Ok) ++B->Errores;
		UE_LOG(LogTemp,Display,TEXT("BRASA_QA %s ok=%d valor=%.2f"),Caso,int(Ok),Medida);
	};
	auto TeclaBrasa=[Kit](FKey K,bool Abajo){
		if(!Kit()) return;
		auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
		PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
			Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
	};
	auto PulsarBrasa=[En,TeclaBrasa](float T,FKey K,float Dura=.09f){
		En(T,[TeclaBrasa,K](){TeclaBrasa(K,true);});
		En(T+Dura,[TeclaBrasa,K](){TeclaBrasa(K,false);});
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
		Kit()->CalentarQA(0);
		Kit()->FijarVida(Kit()->VidaMaxima());
		Kit()->Invulnerable=0;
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
	auto Tres=[B,Poner](float X,float Y){
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),X,Y,true);
		B->Otro=Poner(AMonstruoPrueba::StaticClass(),X+230,Y+160,true);
		B->Vida=B->Rival->VidaActual();
		B->Vida2=B->Otro->VidaActual();
	};
	auto Uno=[B](){return B->Vida-B->Rival->VidaActual();};
	auto Dos=[B](){return B->Vida2-B->Otro->VidaActual();};
	auto Vigilar=[B,Kit,En](float A,float Z){ for(float T=A;T<Z;T+=.03f) En(T,[B,Kit](){B->Alto=FMath::Max(B->Alto,float(Kit()->Personaje()->GetActorLocation().Z-B->P.Z-90));}); };
	auto Herir=[B,Kit](float Dano,bool Imparable){ Kit()->Invulnerable=0; const float Antes=Kit()->VidaActual(); Kit()->RecibirGolpe(B->Rival.Get(),Dano,Imparable); return Antes-Kit()->VidaActual(); };
	En(1.6f,[this,Ver](){if(Menu.IsValid()) Menu->VistaPersonaje=3;Ver(EPantallaMenu::Personajes);});
	En(3.2f,[Foto](){Foto(TEXT("B00_ficha"));});
	En(3.4f,[Kit,Verificar](){
		Kit()->FijarVida(50);
		Verificar(TEXT("elegir"),Kit()->ElegirPersonaje(3) && Kit()->EsBrasa() && !Kit()->EsFilo() && !Kit()->EsGiro(),1);
		Verificar(TEXT("vida_maxima"),FMath::IsNearlyEqual(Kit()->VidaMaxima(),180.f,.5f),Kit()->VidaMaxima());
		Verificar(TEXT("vida_fraccion"),FMath::IsNearlyEqual(Kit()->VidaActual(),90.f,1.f),Kit()->VidaActual());
		Verificar(TEXT("un_salto"),Kit()->Personaje()->JumpMaxCount==1,Kit()->Personaje()->JumpMaxCount);
	});
	En(3.5f,[this](){PedirJugar();});
	En(4.5f,[Kit,B,Bloque](){
		B->P=Kit()->Personaje()->GetActorLocation()+FVector(0,0,8500);
		Bloque(B->P-FVector(0,0,25),FVector(3200,2200,25),true);
	});
	En(4.6f,Situar);
	En(4.8f,[Mirar](){Mirar(FVector(330,-150,120),FVector(0,0,95));});
	En(5.5f,[Foto](){Foto(TEXT("B01_frente"));});
	En(5.55f,[Mirar,Kit](){Kit()->CalentarQA(75);Mirar(FVector(-290,-210,140),FVector(0,0,100));});
	En(6.1f,[Foto](){Foto(TEXT("B02_espalda_caliente"));});
	// Trote y carrera.
	En(6.2f,[Mirar,Situar](){Situar();Mirar(FVector(520,-520,125),FVector(520,0,92));});
	PulsarBrasa(6.25f,EKeys::W,1.9f);
	En(6.95f,[Foto,Verificar,Kit](){Foto(TEXT("B03_trote"));const float V=Kit()->Personaje()->GetVelocity().Size2D();Verificar(TEXT("trote"),V>440 && V<560,V);});
	PulsarBrasa(7.f,EKeys::LeftShift,.1f);
	En(8.f,[Foto,Verificar,Kit](){Foto(TEXT("B04_carrera"));const float V=Kit()->Personaje()->GetVelocity().Size2D();Verificar(TEXT("carrera"),V>600 && V<730,V);});
	// Salto mantenido: un solo salto, casi tan alto como el doble de Filo. Un segundo toque en el aire no hace nada.
	En(8.5f,[Situar,Mirar,B](){Situar();B->Alto=0;Mirar(FVector(120,-900,330),FVector(0,0,330));});
	PulsarBrasa(8.7f,EKeys::SpaceBar,1.3f);
	Vigilar(8.7f,11.f);
	En(9.4f,[Foto](){Foto(TEXT("B05_salto"));});
	PulsarBrasa(10.06f,EKeys::SpaceBar,.2f);
	En(10.75f,[Foto](){Foto(TEXT("B06_cae"));});
	En(11.6f,[B,Verificar](){Verificar(TEXT("salto_mantenido"),B->Alto>520 && B->Alto<680,B->Alto);});
	En(11.7f,[Situar,B](){Situar();B->Alto=0;});
	PulsarBrasa(11.9f,EKeys::SpaceBar,.05f);
	Vigilar(11.9f,12.9f);
	En(13.f,[B,Bien,Verificar](){Verificar(TEXT("salto_toque"),B->Alto>70 && B->Alto<190 && Bien(),B->Alto);});
	// Punos.
	En(13.1f,[Situar,B,Tres,Mirar](){Situar();Tres(170,0);B->Otro->SetActorLocation(B->P+FVector(150,110,B->Otro->GetActorLocation().Z-B->P.Z));Mirar(FVector(120,-480,170),FVector(110,0,100));});
	PulsarBrasa(13.5f,EKeys::LeftMouseButton);
	En(13.72f,[Foto](){Foto(TEXT("B07_golpe"));});
	En(13.95f,[Uno,Dos,Kit,Verificar](){Verificar(TEXT("golpe"),Uno()>=35,Uno());Verificar(TEXT("golpe_a_varios"),Dos()>=35,Dos());Verificar(TEXT("golpe_calienta"),Kit()->CalorBrasa()>=4,Kit()->CalorBrasa());});
	PulsarBrasa(14.f,EKeys::LeftMouseButton);
	PulsarBrasa(14.45f,EKeys::LeftMouseButton);
	En(14.86f,[Foto](){Foto(TEXT("B08_remate"));});
	En(15.3f,[Uno,Verificar,Limpiar](){Verificar(TEXT("serie"),Uno()>=150,Uno());Limpiar();});
	// Puerta en el brazo.
	En(15.4f,[Situar,Tres,Mirar](){Situar();Tres(200,0);Mirar(FVector(260,-330,150),FVector(40,0,100));});
	PulsarBrasa(15.6f,EKeys::RightMouseButton,2.2f);
	En(16.2f,[Foto,Herir,Kit,Verificar](){
		Foto(TEXT("B09_guardia"));
		const float P=Herir(25,false);
		Verificar(TEXT("bloquea"),P<=0,P);
		Verificar(TEXT("bloqueo_calienta"),Kit()->CalorBrasa()>=15,Kit()->CalorBrasa());
	});
	En(16.25f,[Foto](){Foto(TEXT("B10_bloqueo"));});
	En(16.7f,[Herir,Verificar](){const float P=Herir(20,true);Verificar(TEXT("imparable_pasa"),P>10,P);});
	En(17.2f,[B,Herir,Verificar](){B->Rival->SetActorLocation(B->P+FVector(-250,0,B->Rival->GetActorLocation().Z-B->P.Z));const float P=Herir(20,false);Verificar(TEXT("espalda_pasa"),P>10 && P<18,P);});
	En(18.f,Limpiar);
	// Puerta plantada.
	En(18.1f,[Situar,Mirar](){Situar();Mirar(FVector(300,-420,190),FVector(60,0,100));});
	PulsarBrasa(18.3f,EKeys::C);
	En(18.95f,[Foto,Kit,Verificar](){Foto(TEXT("B11_puerta"));Verificar(TEXT("planta"),Kit()->PuertaQA() && Kit()->CdPaso>8,Kit()->CdPaso);});
	En(19.1f,[Tres,Herir,Verificar,B](){
		Tres(400,0);
		float P=Herir(20,false);
		Verificar(TEXT("puerta_cubre"),P<=0,P);
		B->Rival->SetActorLocation(B->P+FVector(0,400,B->Rival->GetActorLocation().Z-B->P.Z));
		P=Herir(20,false);
		Verificar(TEXT("puerta_lado_pasa"),P>10,P);
	});
	PulsarBrasa(19.6f,EKeys::C);
	En(19.9f,[Kit,Verificar,Limpiar](){Verificar(TEXT("recoge"),!Kit()->PuertaQA(),1);Limpiar();});
	// Escoria.
	En(20.f,[Situar,Tres,Mirar](){Situar();Tres(900,0);Mirar(FVector(480,-900,260),FVector(480,0,110));});
	PulsarBrasa(20.3f,EKeys::F);
	En(20.74f,[Foto](){Foto(TEXT("B12_escoria"));});
	En(20.98f,[Foto](){Foto(TEXT("B13_escoria_estalla"));});
	En(21.7f,[Uno,Dos,Verificar,Limpiar](){Verificar(TEXT("escoria"),Uno()>=55,Uno());Limpiar();});
	// Embestida: se lleva al rival y lo aplasta.
	En(21.9f,[Situar,Mirar,B,Poner,Bloque](){Situar();B->Rival=Poner(AMonstruoPrueba::StaticClass(),350,0,false);B->Rival->Aturdir(3.f);B->Vida=B->Rival->VidaActual();B->Muro=Bloque(B->P+FVector(800,0,250),FVector(15,900,250),true);Mirar(FVector(400,-900,260),FVector(400,0,100));});
	PulsarBrasa(22.2f,EKeys::Q);
	En(22.45f,[Foto](){Foto(TEXT("B14_embestida"));});
	for(float T=22.2f;T<23.2f;T+=.05f) En(T,[B,Lejos](){UE_LOG(LogTemp,Verbose,TEXT("BRASA_RASTRO yo=%.0f rival=%.0f"),Lejos(),B->Rival.IsValid() ? float(B->Rival->GetActorLocation().X-B->P.X) : 0.f);});
	En(22.75f,[B](){B->Vista=B->Rival->GetActorLocation().X-B->P.X;});
	En(23.2f,[Kit,Uno,Lejos,B,Verificar,Limpiar](){
		Verificar(TEXT("embestida_llega"),Lejos()>560 && Lejos()<760 && Kit()->Personaje()->GetCharacterMovement()->IsMovingOnGround(),Lejos());
		Verificar(TEXT("embestida_no_atraviesa"),B->Rival->GetActorLocation().X-B->P.X>Lejos()+30,B->Rival->GetActorLocation().X-B->P.X-Lejos());
		Verificar(TEXT("embestida_lleva"),B->Vista>450,B->Vista);
		Verificar(TEXT("embestida_pared"),Uno()>=70,Uno());
		Limpiar();
	});
	En(23.3f,[Situar,Mirar](){Situar();Mirar(FVector(450,-800,170),FVector(450,0,100));});
	PulsarBrasa(23.5f,EKeys::Q);
	En(24.6f,[Lejos,Bien,Verificar](){Verificar(TEXT("embestida_libre"),Lejos()>750 && Lejos()<1150 && Bien(),Lejos());});
	// Martillazo.
	En(24.8f,[Situar,Tres,Mirar](){Situar();Tres(260,-60);Mirar(FVector(120,-760,260),FVector(130,0,170));});
	PulsarBrasa(25.f,EKeys::SpaceBar,.6f);
	PulsarBrasa(25.65f,EKeys::F);
	En(25.95f,[Foto](){Foto(TEXT("B15_martillo"));});
	En(26.16f,[Foto](){Foto(TEXT("B16_impacto"));});
	En(27.f,[Uno,Bien,Verificar,Limpiar](){Verificar(TEXT("martillo"),Uno()>=80 && Bien(),Uno());Limpiar();});
	// Desafio.
	En(27.1f,[Situar,B,Poner,Mirar](){Situar();B->Rival=Poner(AMonstruoPrueba::StaticClass(),800,500,false);Mirar(FVector(500,-700,420),FVector(100,0,90));});
	PulsarBrasa(27.4f,EKeys::R);
	En(27.85f,[Foto](){Foto(TEXT("B17_desafio"));});
	En(28.3f,[B,Kit,Verificar,Limpiar](){Verificar(TEXT("desafio"),B->Rival->ApuntaA(Kit()->Personaje()),1);Verificar(TEXT("desafio_recarga"),Kit()->CdCirculo>10,Kit()->CdCirculo);Limpiar();});
	// Rojo blanco.
	En(28.5f,[Situar,Kit,Tres,Mirar](){Situar();Tres(170,0);Kit()->CalentarQA(100);Mirar(FVector(330,-430,170),FVector(60,0,100));});
	PulsarBrasa(28.8f,EKeys::R);
	En(29.6f,[Foto,Kit,Uno,B,Verificar](){Foto(TEXT("B18_rojo_blanco"));Verificar(TEXT("rojo_blanco"),Kit()->BlancoBrasa(),Kit()->CalorBrasa());B->Vida=B->Rival->VidaActual();});
	En(29.65f,[B](){B->Rival->SetActorLocation(B->P+FVector(170,0,B->Rival->GetActorLocation().Z-B->P.Z));});
	PulsarBrasa(29.7f,EKeys::LeftMouseButton);
	En(29.95f,[Foto](){Foto(TEXT("B19_punetazo_explota"));});
	En(30.3f,[Uno,Verificar,Limpiar](){Verificar(TEXT("explota"),Uno()>=95,Uno());Limpiar();});
	// Visto por el jugador.
	En(30.4f,[Situar,Jugador,Kit,Tres](){Situar();Jugador();Tres(260,40);Kit()->CalentarQA(65);});
	En(31.f,[Foto](){Foto(TEXT("B20_jugador"));});
	PulsarBrasa(31.1f,EKeys::RightMouseButton,.8f);
	En(31.6f,[Foto](){Foto(TEXT("B21_jugador_guardia"));});
	En(32.f,Limpiar);
	// Cambiar de personaje con la puerta plantada no deja nada.
	En(32.1f,Situar);
	PulsarBrasa(32.2f,EKeys::C);
	En(33.f,[Kit,Verificar](){
		const bool Cambio=Kit()->ElegirPersonaje(0);
		int32 Restos=0;
		TArray<UMeshComponent*> Piezas;
		Kit()->Personaje()->GetComponents(Piezas);
		for(auto* M:Piezas)
		{
			const auto* S=Cast<UStaticMeshComponent>(M);
			const auto* E=Cast<USkeletalMeshComponent>(M);
			const FString N=S && S->GetStaticMesh() ? S->GetStaticMesh()->GetName() : E && E->GetSkeletalMeshAsset() ? E->GetSkeletalMeshAsset()->GetName() : FString();
			if(M->IsVisible() && N.Contains(TEXT("Brasa"))) ++Restos;
		}
		Verificar(TEXT("cambio_limpio"),Cambio && Kit()->EsFilo() && !Restos,Restos);
		Verificar(TEXT("cambio_vida"),FMath::IsNearlyEqual(Kit()->VidaMaxima(),100.f,.5f) && Kit()->VidaActual()<=100.f && Kit()->Personaje()->JumpMaxCount==2,Kit()->VidaMaxima());
	});
	// Filo conserva su doble salto.
	En(33.2f,[Situar,B](){Situar();B->Alto=0;});
	PulsarBrasa(33.4f,EKeys::SpaceBar,.1f);
	PulsarBrasa(34.15f,EKeys::SpaceBar,.1f);
	Vigilar(33.4f,35.2f);
	En(35.4f,[B,Verificar](){Verificar(TEXT("filo_doble_salto"),B->Alto>520 && B->Alto<700,B->Alto);});
	En(35.5f,[Kit,Verificar](){Verificar(TEXT("giro_y_vuelta"),Kit()->ElegirPersonaje(4) && Kit()->EsGiro() && Kit()->ElegirPersonaje(3) && Kit()->EsBrasa(),1);});
	En(36.f,[this,B,Limpiar](){
		Limpiar();
		UE_LOG(LogTemp,Display,TEXT("BRASA_QA_FIN ok=%d casos=%d errores=%d"),int(!B->Errores),B->Casos,B->Errores);
		PedirSalir();
	});
	return;
}
