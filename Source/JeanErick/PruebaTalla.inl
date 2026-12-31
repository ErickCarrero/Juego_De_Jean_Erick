// -PruebaInterfaz -PruebaTalla -UserDir=... : los cinco personajes en el mismo sitio y con la misma cámara, uno tras otro. Mide altura y escala,
// y con Filo y con Giro, dónde quedan las manos en el carro y con carga. Fotos en Saved/Vistas/interfaz_T*.
if(HayParametro(TEXT("PruebaTalla")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBancoTalla { FVector P; TWeakObjectPtr<ACameraActor> Vigia; TWeakObjectPtr<AMuestraVendible> Carga; };
	auto B=MakeShared<FBancoTalla>();
	// Sin interfaz, para poder juntarlas en una sola imagen.
	auto Limpia=[](const FString& N){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Vistas/interfaz_")+N+TEXT(".png"),false,false);};
	auto Medir=[Kit](const FString& Caso){
		auto* C=Kit()->Personaje();
		auto* M=C->GetMesh();
		const double Piso=C->GetActorLocation().Z-C->GetSimpleCollisionHalfHeight();
		const FVector I=C->GetActorTransform().InverseTransformPosition(M->GetSocketLocation(TEXT("middle_01_l"))), D=C->GetActorTransform().InverseTransformPosition(M->GetSocketLocation(TEXT("middle_01_r")));
		UE_LOG(LogTemp,Display,TEXT("TALLA %s escala=%.3f cabeza=%.1f hombro=%.1f cadera=%.1f mano_i=%s mano_d=%s"),*Caso,M->GetRelativeScale3D().Z,M->GetSocketLocation(TEXT("head")).Z-Piso,
			M->GetSocketLocation(TEXT("upperarm_l")).Z-Piso,M->GetSocketLocation(TEXT("pelvis")).Z-Piso,*I.ToCompactString(),*D.ToCompactString());
	};
	En(1.6f,[Ver](){Ver(EPantallaMenu::Personajes);});
	En(3.f,[Foto](){Foto(TEXT("T00_ficha_filo"));});
	En(3.1f,[this,Ver](){if(Menu.IsValid()) Menu->VistaPersonaje=4;Ver(EPantallaMenu::Personajes);});
	En(4.6f,[Foto](){Foto(TEXT("T01_ficha_giro"));});
	En(5.f,[this](){PedirJugar();});
	En(6.f,[this,Kit,B](){
		auto* C=Kit()->Personaje();
		B->P=C->GetActorLocation()+FVector(0,0,8500);
		auto* A=GetWorld()->SpawnActor<AActor>();
		auto* Caja=NewObject<UBoxComponent>(A);
		A->SetRootComponent(Caja);
		Caja->SetBoxExtent(FVector(4000,4000,25));
		Caja->SetCollisionProfileName(TEXT("BlockAll"));
		Caja->SetWorldLocation(B->P-FVector(0,0,25));
		Caja->RegisterComponent();
		auto* M=NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(Caja);
		M->SetRelativeScale3D(FVector(80,80,.5));
		M->RegisterComponent();
		C->GetCharacterMovement()->StopMovementImmediately();
		C->SetActorLocationAndRotation(B->P+FVector(0,0,C->GetSimpleCollisionHalfHeight()+2),FRotator::ZeroRotator);
		C->GetController()->SetControlRotation(FRotator::ZeroRotator);
		B->Vigia=GetWorld()->SpawnActor<ACameraActor>();
		B->Vigia->GetCameraComponent()->SetConstraintAspectRatio(false);
		B->Vigia->GetCameraComponent()->SetFieldOfView(38.f);
		const FVector Desde(640,-230,115);
		B->Vigia->SetActorLocationAndRotation(B->P+Desde,(FVector(0,0,100)-Desde).Rotation());
		CastChecked<APlayerController>(C->GetController())->SetViewTarget(B->Vigia.Get());
	});
	static const TCHAR* Nombres[]={TEXT("filo"),TEXT("archer"),TEXT("vado"),TEXT("brasa"),TEXT("giro"),TEXT("filo_otra_vez"),TEXT("giro_otra_vez")};
	static const int32 Cuales[]={0,1,2,3,4,0,4};
	float T=6.4f;
	for(int32 I=0;I<7;++I,T+=2.4f)
	{
		En(T,[Kit,I](){Kit()->ElegirPersonaje(Cuales[I]);});
		En(T+2.f,[Medir,Limpia,I](){Medir(Nombres[I]);Limpia(FString::Printf(TEXT("T1%d_%s"),I,Nombres[I]));});
	}
	// Giro como era antes, solo para la foto.
	En(T,[Kit](){Kit()->Personaje()->GetMesh()->SetRelativeScale3D(FVector(1));});
	En(T+1.f,[Medir,Limpia](){Medir(TEXT("giro_antes"));Limpia(TEXT("T17_giro_antes"));});
	T+=1.3f;
	for(const int32 Cual:{0,4})
	{
		const FString N=Cual ? TEXT("giro") : TEXT("filo");
		En(T,[Kit,Cual](){Kit()->ElegirPersonaje(2);Kit()->ElegirPersonaje(Cual);Kit()->bEmpujaCarga=true;});
		En(T+1.2f,[Kit,Medir,Foto,N](){Medir(N+TEXT("_carro"));Foto(*(TEXT("T2_carro_")+N));});
		En(T+1.4f,[Kit](){Kit()->bEmpujaCarga=false;});
		for(int32 J=0;J<2;++J)
		{
			const float U=T+1.7f+1.7f*J;
			En(U,[this,Kit,B,J](){
				auto* C=Kit()->Personaje();
				auto* M=GetWorld()->SpawnActor<AMuestraVendible>(C->GetActorLocation()+FVector(60,0,0),FRotator::ZeroRotator);
				M->Configurar(J ? TEXT("Jaula de prueba") : TEXT("Muestra de prueba"),1,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
					LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_FrascoVerde.MI_Nave_FrascoVerde")),J ? FVector(.42,.36,.48) : FVector(.3));
				M->Recoger(C,false);
				Kit()->TomarCarga(M);
				B->Carga=M;
			});
			En(U+1.3f,[Medir,Foto,N,J](){Medir(N+(J ? TEXT("_dos_manos") : TEXT("_una_mano")));Foto(*(FString(J ? TEXT("T4_dos_") : TEXT("T3_una_"))+N));});
			En(U+1.5f,[Kit,B](){Kit()->TomarCarga(nullptr);if(B->Carga.IsValid()) B->Carga->Destroy();});
		}
		T+=5.4f;
	}
	// Pies: un escalón de 20 cm con un solo pie encima y una rampa de 20 grados. La bola de cada pie debe quedar igual de cerca del suelo que en Filo.
	En(T,[this,B](){
		auto Bloque=[this](FVector P,FVector Medio,FRotator R){
			auto* A=GetWorld()->SpawnActor<AActor>();
			auto* C=NewObject<UBoxComponent>(A);
			A->SetRootComponent(C);
			C->SetBoxExtent(Medio);
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetWorldLocationAndRotation(P,R);
			C->RegisterComponent();
			auto* M=NewObject<UStaticMeshComponent>(A);
			M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
			M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetupAttachment(C);
			M->SetRelativeScale3D(Medio/50.);
			M->RegisterComponent();
		};
		Bloque(B->P+FVector(0,1100,10),FVector(200,100,10),FRotator::ZeroRotator);
		const FRotator Cuesta(20,0,0);
		Bloque(B->P+FVector(0,2000,60)+Cuesta.RotateVector(FVector(0,0,-25)),FVector(400,250,25),Cuesta);
		B->Vigia->GetCameraComponent()->SetFieldOfView(26.f);
	});
	for(const int32 Cual:{0,4}) for(int32 J=0;J<2;++J)
	{
		const FString N=FString(J ? TEXT("rampa_") : TEXT("escalon_"))+(Cual ? TEXT("giro") : TEXT("filo"));
		En(T+.2f,[Kit,B,Cual,J](){
			auto* C=Kit()->Personaje();
			Kit()->ElegirPersonaje(Cual);
			const FVector Q=B->P+(J ? FVector(0,2000,75) : FVector(0,1001,22));
			C->GetCharacterMovement()->StopMovementImmediately();
			C->SetActorLocationAndRotation(Q+FVector(0,0,C->GetSimpleCollisionHalfHeight()+4),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
			const FVector Desde=Q+(J ? FVector(120,-560,110) : FVector(480,-330,60));
			B->Vigia->SetActorLocationAndRotation(Desde,(Q+FVector(0,0,35)-Desde).Rotation());
		});
		En(T+1.7f,[Kit,Foto,N](){
			auto* C=Kit()->Personaje();
			float Sep[2]={-999,-999};
			for(int32 I=0;I<2;++I)
			{
				FHitResult H;
				const FVector Q=C->GetMesh()->GetSocketLocation(I ? TEXT("ball_r") : TEXT("ball_l"));
				if(C->GetWorld()->LineTraceSingleByChannel(H,Q+FVector(0,0,60),Q-FVector(0,0,120),ECC_Pawn,FCollisionQueryParams(NAME_None,false,C))) Sep[I]=float((Q-H.ImpactPoint)|H.ImpactNormal);
			}
			UE_LOG(LogTemp,Display,TEXT("TALLA %s pie_i=%.1f pie_d=%.1f"),*N,Sep[0],Sep[1]);
			Foto(*(TEXT("T5_")+N));
		});
		T+=1.9f;
	}
	En(T+.4f,[this](){UE_LOG(LogTemp,Display,TEXT("TALLA_FIN"));PedirSalir();});
	return;
}
