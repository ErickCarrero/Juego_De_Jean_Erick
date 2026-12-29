// -PruebaInterfaz -PruebaGiro -UserDir=... en un perfil aislado. Teclas reales sobre una plataforma vacia.
if(HayParametro(TEXT("PruebaGiro")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoGiro
	{
		FVector P;
		TWeakObjectPtr<AMonstruoPrueba> Rival, Otro;
		TWeakObjectPtr<ACameraActor> Vigia;
		TWeakObjectPtr<AActor> Muro;
		float Vida=0, Vida2=0, Vista=0, Vista2=0;
		int32 Errores=0, Casos=0;
	};
	auto B=MakeShared<FBancoGiro>();
	auto Verificar=[B](const TCHAR* Caso,bool Ok,float Medida){
		++B->Casos;
		if(!Ok) ++B->Errores;
		UE_LOG(LogTemp,Display,TEXT("GIRO_QA %s ok=%d valor=%.2f"),Caso,int(Ok),Medida);
	};
	auto TeclaGiro=[Kit](FKey K,bool Abajo){
		if(!Kit()) return;
		auto* PC=CastChecked<APlayerController>(Kit()->Personaje()->GetController());
		PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
			Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
	};
	auto PulsarGiro=[En,TeclaGiro](float T,FKey K,float Dura=.09f){
		En(T,[TeclaGiro,K](){TeclaGiro(K,true);});
		En(T+Dura,[TeclaGiro,K](){TeclaGiro(K,false);});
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
	auto Tres=[B,Poner](float X,float Y){
		B->Rival=Poner(AMonstruoPrueba::StaticClass(),X,Y,true);
		B->Otro=Poner(AMonstruoPrueba::StaticClass(),X+230,Y+160,true);
		B->Vida=B->Rival->VidaActual();
		B->Vida2=B->Otro->VidaActual();
	};
	auto Uno=[B](){return B->Vida-B->Rival->VidaActual();};
	auto Dos=[B](){return B->Vida2-B->Otro->VidaActual();};
	En(1.6f,[this,Ver](){if(Menu.IsValid()) Menu->VistaPersonaje=4;Ver(EPantallaMenu::Personajes);});
	En(3.2f,[Foto](){Foto(TEXT("G00_ficha"));});
	En(3.4f,[Kit,Verificar](){Verificar(TEXT("elegir"),Kit() && Kit()->ElegirPersonaje(4) && Kit()->EsGiro() && !Kit()->EsVado() && !Kit()->EsArcher() && !Kit()->EsFilo(),1);});
	En(3.5f,[this](){PedirJugar();});
	En(4.5f,[Kit,B,Bloque](){
		B->P=Kit()->Personaje()->GetActorLocation()+FVector(0,0,8500);
		Bloque(B->P-FVector(0,0,25),FVector(3200,2200,25),true);
	});
	En(4.6f,Situar);
	En(4.8f,[Mirar](){Mirar(FVector(300,-130,110),FVector(0,0,92));});
	En(5.5f,[Foto](){Foto(TEXT("G01_frente"));});
	En(5.55f,[Mirar](){Mirar(FVector(-260,-190,130),FVector(0,0,95));});
	En(5.9f,[Foto,Kit,Verificar](){Foto(TEXT("G02_espalda"));Verificar(TEXT("tambores_apagados"),Kit()->TamboresGiro()<1,Kit()->TamboresGiro());
		// Sueltos y repartidos a su alrededor.
		int32 N=0;
		FVector Suma=FVector::ZeroVector;
		double Cerca=1e9, Largo=0;
		TArray<UStaticMeshComponent*> Piezas;
		Kit()->Personaje()->GetComponents(Piezas);
		for(auto* M:Piezas) if(M->GetStaticMesh() && M->GetStaticMesh()->GetName()==TEXT("SM_GiroTambor") && M->IsVisible())
		{
			const FVector D=M->GetComponentLocation()-Kit()->Personaje()->GetActorLocation();
			++N; Suma+=D; Cerca=FMath::Min(Cerca,D.Size2D()); Largo=FMath::Max(Largo,D.Size2D());
		}
		Verificar(TEXT("tambores_flotan"),N==6 && Cerca>50 && Largo<130 && Suma.Size2D()<60,Cerca);});
	// Correr enciende los tambores.
	En(6.f,[Mirar](){Mirar(FVector(620,-470,115),FVector(620,0,90));});
	PulsarGiro(6.05f,EKeys::W,1.5f);
	PulsarGiro(6.2f,EKeys::LeftShift,.1f);
	En(7.05f,[Foto,Verificar,Kit](){Foto(TEXT("G03_carrera"));const float V=Kit()->Personaje()->GetVelocity().Size2D();Verificar(TEXT("corre"),V>450,V);});
	En(7.5f,[Kit,Verificar](){Verificar(TEXT("tambores_encienden"),Kit()->TamboresGiro()>.6f,Kit()->TamboresGiro());});
	// Redoble a 4 m. El tercero salta al otro.
	En(7.8f,[Situar,Tres,Mirar](){Situar();Tres(400,0);Mirar(FVector(210,430,165),FVector(230,0,100));});
	PulsarGiro(8.2f,EKeys::LeftMouseButton);
	En(8.36f,[Foto](){Foto(TEXT("G04_redoble"));});
	En(8.5f,[Uno,Verificar](){Verificar(TEXT("golpe_uno"),Uno()>=20,Uno());});
	PulsarGiro(8.55f,EKeys::LeftMouseButton);
	PulsarGiro(8.95f,EKeys::LeftMouseButton);
	En(9.18f,[Foto](){Foto(TEXT("G05_remate"));});
	En(9.4f,[Uno,Dos,Verificar,Limpiar](){Verificar(TEXT("serie"),Uno()>=90,Uno());Verificar(TEXT("remate_salta"),Dos()>=20,Dos());Limpiar();});
	// La misma serie vista por el jugador.
	En(9.5f,[Situar,Jugador,Tres](){Situar();Jugador();Tres(380,0);});
	PulsarGiro(9.8f,EKeys::LeftMouseButton);
	En(9.96f,[Foto](){Foto(TEXT("G06_redoble_jugador"));});
	En(10.3f,Limpiar);
	// Detras de un muro no llega.
	En(10.32f,[B,Situar,Bloque,Tres](){Situar();Tres(430,0);B->Muro=Bloque(B->P+FVector(230,0,250),FVector(15,900,250),true);});
	PulsarGiro(10.5f,EKeys::LeftMouseButton);
	En(10.9f,[Uno,Verificar,Limpiar](){Verificar(TEXT("golpe_muro"),Uno()<=0,Uno());Limpiar();});
	// Dos quiebros seguidos y ninguno mas.
	En(11.f,[Situar,Mirar](){Situar();Mirar(FVector(380,-620,150),FVector(380,0,90));});
	PulsarGiro(11.2f,EKeys::Q);
	En(11.29f,[Foto,Kit,Verificar](){Foto(TEXT("G07_quiebro"));Verificar(TEXT("quiebro_invulnerable"),Kit()->Esquivando(),1);});
	En(11.44f,[Lejos,Verificar,B](){B->Vista=Lejos();Verificar(TEXT("quiebro_uno"),Lejos()>280,Lejos());});
	PulsarGiro(11.5f,EKeys::Q);
	En(11.76f,[Lejos,Verificar,B,Foto](){Verificar(TEXT("quiebro_dos"),Lejos()-B->Vista>280,Lejos()-B->Vista);B->Vista=Lejos();Foto(TEXT("G08_quiebro_dos"));});
	PulsarGiro(11.85f,EKeys::Q);
	En(12.15f,[Lejos,Verificar,B,Bien](){Verificar(TEXT("quiebro_se_agota"),Lejos()-B->Vista<120 && Bien(),Lejos()-B->Vista);});
	// Contra un muro se queda delante.
	En(13.9f,[Situar,Bloque,B](){Situar();B->Muro=Bloque(B->P+FVector(200,0,250),FVector(15,900,250),true);});
	PulsarGiro(14.1f,EKeys::Q);
	En(14.45f,[Lejos,Bien,Verificar,Limpiar](){Verificar(TEXT("quiebro_muro"),Lejos()<190 && Bien(),Lejos());Limpiar();});
	// A fondo: atraviesa y descarga.
	En(14.6f,[Situar,Tres,Mirar](){Situar();Tres(900,0);Mirar(FVector(900,-760,190),FVector(900,0,100));});
	PulsarGiro(14.8f,EKeys::C);
	PulsarGiro(14.9f,EKeys::W,1.5f);
	En(15.55f,[Foto](){Foto(TEXT("G09_fondo"));});
	En(15.95f,[Kit,Verificar,Foto](){Foto(TEXT("G10_fondo"));const float V=Kit()->Personaje()->GetVelocity().Size2D();Verificar(TEXT("fondo_rapidez"),V>1200 && Kit()->TamboresGiro()>5.9f,V);});
	En(16.45f,[Uno,Lejos,Verificar](){Verificar(TEXT("fondo_roza"),Uno()>=15,Uno());Verificar(TEXT("fondo_atraviesa"),Lejos()>1100,Lejos());});
	En(16.5f,[Situar,Mirar,Limpiar](){Limpiar();Situar();Mirar(FVector(-330,-230,170),FVector(260,0,90));});
	PulsarGiro(16.55f,EKeys::W,.8f);
	En(16.95f,[Foto](){Foto(TEXT("G11_fondo_espalda"));});
	// No se acaba solo: pasados mas de 4 s sigue, y la misma tecla lo apaga.
	En(19.f,[Kit,Verificar](){Verificar(TEXT("fondo_sigue"),Kit()->AFondoGiro() && Kit()->Movimiento->bFondo && Kit()->CdPaso<=0,1);});
	PulsarGiro(19.05f,EKeys::C);
	En(19.3f,[Kit,Verificar](){Verificar(TEXT("fondo_se_apaga"),!Kit()->AFondoGiro() && !Kit()->Movimiento->bFondo,1);});
	// Punta de lanza: cruza a los dos y gasta los tambores.
	En(19.4f,[Situar,B,Tres,Mirar](){Situar();Tres(450,0);B->Otro->SetActorLocation(B->P+FVector(700,0,B->Otro->GetActorLocation().Z-B->P.Z));Mirar(FVector(430,-640,175),FVector(430,0,95));});
	PulsarGiro(19.7f,EKeys::F);
	En(19.95f,[Foto](){Foto(TEXT("G12_lanza"));});
	En(20.03f,[Foto](){Foto(TEXT("G13_lanza"));});
	En(20.6f,[Uno,Dos,Lejos,Bien,Kit,Verificar,Limpiar](){
		Verificar(TEXT("lanza_uno"),Uno()>=65,Uno());
		Verificar(TEXT("lanza_dos"),Dos()>=65,Dos());
		Verificar(TEXT("lanza_llega"),Lejos()>780 && Bien(),Lejos());
		Verificar(TEXT("lanza_gasta"),Kit()->TamboresGiro()<1,Kit()->TamboresGiro());
		Limpiar();
	});
	// Taladro.
	En(20.8f,[Situar,Tres,Mirar](){Situar();Tres(260,-60);Mirar(FVector(120,-620,210),FVector(130,0,130));});
	PulsarGiro(21.f,EKeys::SpaceBar);
	PulsarGiro(21.35f,EKeys::F);
	En(21.52f,[Foto](){Foto(TEXT("G14_taladro"));});
	En(21.68f,[Foto](){Foto(TEXT("G15_impacto"));});
	En(22.3f,[Uno,Bien,Verificar,Limpiar](){Verificar(TEXT("taladro"),Uno()>=75 && Bien(),Uno());Limpiar();});
	// Imagen: el doble queda donde estaba y estalla.
	En(22.5f,[Situar,Tres,Mirar](){Situar();Tres(200,0);Mirar(FVector(-60,-560,190),FVector(-60,0,100));});
	PulsarGiro(22.7f,EKeys::RightMouseButton);
	PulsarGiro(22.95f,EKeys::S,.6f);
	En(23.5f,[Foto](){Foto(TEXT("G16_imagen"));});
	En(24.6f,[Uno,Verificar](){Verificar(TEXT("imagen_espera"),Uno()<=0,Uno());});
	En(25.27f,[Foto](){Foto(TEXT("G17_imagen_estalla"));});
	En(25.7f,[Uno,Verificar,Limpiar](){Verificar(TEXT("imagen_estalla"),Uno()>=60,Uno());Limpiar();});
	// Un enemigo que persigue deja de verlo y va a la imagen.
	En(25.8f,[B,Poner,Situar,Kit](){Situar();B->Rival=Poner(AMonstruoPrueba::StaticClass(),900,0,false);B->Rival->Despistar(Kit()->Personaje(),B->P+FVector(900,0,90),2.f);});
	En(27.f,[Kit,Verificar,Limpiar](){Verificar(TEXT("despistar_no_golpea"),Kit()->VidaActual()>=Kit()->VidaMaxima()-1,Kit()->VidaActual());Limpiar();});
	// Vortice.
	En(27.2f,[Situar,Tres,Mirar](){Situar();Tres(520,0);Mirar(FVector(430,-760,330),FVector(520,0,120));});
	PulsarGiro(27.4f,EKeys::R);
	En(28.05f,[Foto](){Foto(TEXT("G18_vortice"));});
	En(28.5f,[Foto,Kit,B,Verificar](){Foto(TEXT("G19_vortice"));const float Z=B->Rival->GetActorLocation().Z-B->P.Z;Verificar(TEXT("vortice_levanta"),Z>120,Z);Verificar(TEXT("vortice_invulnerable"),Kit()->Esquivando(),1);});
	En(29.09f,[Foto](){Foto(TEXT("G20_vortice_fin"));});
	En(29.7f,[Uno,Dos,Bien,Kit,Lejos,Verificar,Limpiar](){
		Verificar(TEXT("vortice_uno"),Uno()>=100,Uno());
		Verificar(TEXT("vortice_dos"),Dos()>=60,Dos());
		const float Desvio=Kit()->Personaje()->GetMesh()->GetRelativeLocation().Size2D();
		Verificar(TEXT("vortice_vuelve"),Bien() && Desvio<1 && FMath::Abs(Lejos())<30,Desvio);
		Limpiar();
	});
	// El mismo, visto por el jugador.
	En(29.8f,[Situar,Jugador,Tres](){Situar();Jugador();Tres(520,0);});
	PulsarGiro(30.f,EKeys::R);
	En(30.8f,[Foto](){Foto(TEXT("G21_vortice_jugador"));});
	En(31.9f,Limpiar);
	// Cambiar de personaje a medio A fondo no deja nada.
	En(32.f,Situar);
	PulsarGiro(32.1f,EKeys::C);
	En(32.5f,[Kit,Verificar](){
		const bool Cambio=Kit()->ElegirPersonaje(0);
		int32 Restos=0;
		TArray<UStaticMeshComponent*> Piezas;
		Kit()->Personaje()->GetComponents(Piezas);
		for(auto* M:Piezas) if(M->GetStaticMesh() && M->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Giro")) && M->IsVisible()) ++Restos;
		Verificar(TEXT("cambio_limpio"),Cambio && Kit()->EsFilo() && !Restos && !Kit()->Movimiento->bFondo,Restos);
	});
	En(32.7f,[Kit,Verificar](){Verificar(TEXT("vado_y_vuelta"),Kit()->ElegirPersonaje(2) && Kit()->EsVado() && Kit()->ElegirPersonaje(4) && Kit()->EsGiro(),1);});
	// La lanza sin nadie delante: se ve entera y llega sin chocar.
	En(33.f,[Situar,Mirar](){Situar();Mirar(FVector(330,-560,150),FVector(330,0,100));});
	PulsarGiro(33.4f,EKeys::F);
	En(33.72f,[Foto](){Foto(TEXT("G22_lanza_sola"));});
	En(34.3f,[Lejos,Bien,Verificar](){Verificar(TEXT("lanza_sola"),Lejos()>780 && Lejos()<1050 && Bien(),Lejos());});
	En(34.5f,[this,B,Limpiar](){
		Limpiar();
		UE_LOG(LogTemp,Display,TEXT("GIRO_QA_FIN ok=%d casos=%d errores=%d"),int(!B->Errores),B->Casos,B->Errores);
		PedirSalir();
	});
	return;
}
