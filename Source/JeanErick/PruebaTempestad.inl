// -PruebaInterfaz -PruebaArcher -PruebaTempestad -UserDir=... en un perfil aislado.
if(HayParametro(TEXT("PruebaTempestad")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
{
	struct FBanco
	{
		FVector P;
		TWeakObjectPtr<AMonstruoPrueba> Rival, Vecino;
		TWeakObjectPtr<UBoxComponent> Muro;
		float Vida=0;
		int Errores=0;
	};
	auto B=MakeShared<FBanco>();
	auto Verificar=[B](const TCHAR* Caso,bool Ok,float Medida){
		if(!Ok) ++B->Errores;
		UE_LOG(LogTemp,Display,TEXT("TEMPESTAD %s ok=%d valor=%.2f"),Caso,int(Ok),Medida);
	};
	auto Caja=[this](FVector Centro,FVector Mitad){
		auto* CajaPrueba=NewObject<UBoxComponent>(GetWorld()->SpawnActor<AActor>());
		CajaPrueba->SetMobility(EComponentMobility::Static);
		CajaPrueba->SetBoxExtent(Mitad);
		CajaPrueba->SetCollisionProfileName(TEXT("BlockAll"));
		CajaPrueba->SetWorldLocation(Centro);
		CajaPrueba->RegisterComponent();
		return CajaPrueba;
	};
	En(5.15f,[Kit,B,Caja](){
		auto* P=Kit()->Personaje();
		B->P=P->GetActorLocation()+FVector(0,0,8500);
		Caja(B->P-FVector(0,0,25),FVector(2600,2200,25));
		P->SetActorLocationAndRotation(B->P+FVector(0,0,104),FRotator::ZeroRotator);
		P->GetController()->SetControlRotation(FRotator::ZeroRotator);
	});
	En(5.6f,[this,Kit,B](){
		B->Vida=Kit()->VidaActual();
		B->Rival=GetWorld()->SpawnActor<APolillaVeta>(B->P+FVector(560,0,0),FRotator(0,180,0));
	});
	// Dejar que llegue el primer proyectil antes de levantar la cobertura.
	En(7.95f,[Kit,B,Verificar,Caja](){
		float Herida=B->Vida-Kit()->VidaActual();
		Verificar(TEXT("polilla_en_altura"),Herida>0,Herida);
		B->Vida=Kit()->VidaActual();
		B->Muro=Caja(B->P+FVector(220,0,230),FVector(15,1300,235));
	});
	En(10.3f,[B,Kit,Verificar](){
		Verificar(TEXT("polilla_cobertura"),Kit()->VidaActual()==B->Vida,B->Vida-Kit()->VidaActual());
		if(B->Rival.IsValid()) B->Rival->Destroy();
	});
	auto Situar=[B,Kit](){
		auto* P=Kit()->Personaje();
		P->SetActorLocationAndRotation(B->P+FVector(0,0,P->GetSimpleCollisionHalfHeight()+2),FRotator::ZeroRotator);
		P->GetController()->SetControlRotation(FRotator::ZeroRotator);
	};
	auto Pulsar=[En,Entrada](float T,FKey TeclaPrueba,float Duracion=.1f){
		En(T,[Entrada,TeclaPrueba](){Entrada(TeclaPrueba,true);});
		En(T+Duracion,[Entrada,TeclaPrueba](){Entrada(TeclaPrueba,false);});
	};
	auto Objetivo=[this,B](float X,float Y,float Giro){
		// Las dos dagas, la cadena y la flecha de fuego comparten blanco.
		// Con 200 de vida moría antes de medir la quemadura. La lluvia también
		// puede matarlo antes del último pulso, especialmente con un crítico.
		const FTransform Lugar(FRotator(0,Giro,0),B->P+FVector(X,Y,0));
		auto* M=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(AMonstruoPrueba::StaticClass(),Lugar,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		M->VidaMax=1500.f;
		M->FinishSpawning(Lugar);
		M->SetActorTickEnabled(false);
		return M;
	};
	En(10.45f,Situar);
	Pulsar(10.7f,EKeys::C);
	En(11.1f,[Kit,B,Verificar](){
		const float X=Kit()->Personaje()->GetActorLocation().X-B->P.X;
		Verificar(TEXT("salto_muro"),X>60 && X<200,X);
		B->Muro->DestroyComponent();
		Kit()->CdPaso=0;
	});
	En(11.2f,[B,Situar,Objetivo](){
		Situar();
		B->Rival=Objetivo(770,0,180);
		B->Vecino=Objetivo(720,390,180);
		B->Vida=B->Rival->VidaActual();
	});
	Pulsar(11.65f,EKeys::C);
	En(12.12f,[Kit,B,Verificar](){
		const float X=Kit()->Personaje()->GetActorLocation().X-B->P.X;
		Verificar(TEXT("adelante"),FMath::Abs(X-500)<5,X);
		Verificar(TEXT("hud_aturdir"),Kit()->ImpactosArcher().Aturdido,Kit()->Heridas.Num());
		Verificar(TEXT("aturdir"),B->Rival->EstaAturdido(),B->Vida-B->Rival->VidaActual());
		Kit()->CdPaso=0;
	});
	Pulsar(12.23f,EKeys::S,.27f);
	Pulsar(12.38f,EKeys::C);
	En(12.85f,[B,Kit,Verificar,Situar](){
		const float X=Kit()->Personaje()->GetActorLocation().X-B->P.X;
		Verificar(TEXT("atras"),X<5,X);
		Situar();
	});
	// Cámara fija alineada con el blanco incluso con -nullrhi.
	En(13.f,[B,Kit,this](){
		auto* Cam=GetWorld()->SpawnActor<ACameraActor>();
		Cam->SetActorLocationAndRotation(B->P+FVector(-250,0,90),FRotator::ZeroRotator);
		CastChecked<APlayerController>(Kit()->Personaje()->GetController())->SetViewTarget(Cam);
	});
	Pulsar(13.25f,EKeys::LeftMouseButton,.25f);
	Pulsar(13.58f,EKeys::Q,.3f);
	En(14.f,[B,Kit,Verificar](){
		Verificar(TEXT("hud_rayo_cadena"),Kit()->ImpactosArcher().Saltos==1,Kit()->Heridas.Num());
		Verificar(TEXT("rayo_cadena"),B->Vecino->VidaActual()<B->Vida,B->Vida-B->Vecino->VidaActual());
		Verificar(TEXT("cambiar_en_vuelo"),Kit()->UsaFuego() && Kit()->Heridas.IsEmpty(),Kit()->Heridas.Num());
	});
	Pulsar(14.1f,EKeys::LeftMouseButton,.24f);
	En(14.85f,[Kit,B,Verificar](){
		Verificar(TEXT("vivo_fuego"),B->Rival->EstaVivo(),B->Rival->VidaActual());
		Verificar(TEXT("hud_fuego"),Kit()->ImpactosArcher().Fuego==1,Kit()->Heridas.Num());
		Verificar(TEXT("fuego"),Kit()->Heridas.Num()==1 && Kit()->Heridas[0].Fuego,Kit()->Heridas.Num());
		B->Vida=B->Rival->VidaActual();
	});
	En(17.87f,[Kit,B,Verificar](){
		const float D=B->Vida-B->Rival->VidaActual();
		Verificar(TEXT("hud_quemadura"),Kit()->ImpactosArcher().Fuego==0,Kit()->Heridas.Num());
		Verificar(TEXT("quemadura"),FMath::IsNearlyEqual(D,30.f,.1f) && Kit()->Heridas.IsEmpty(),D);
		B->Rival->Destroy();
		B->Vecino->Destroy();
	});
	En(18.f,[B,Objetivo,Situar](){
		Situar();
		B->Rival=Objetivo(125,0,180);
		B->Vida=B->Rival->VidaActual();
	});
	Pulsar(18.2f,EKeys::F);
	En(18.6f,[B,Kit,Verificar](){
		const float D=B->Vida-B->Rival->VidaActual();
		Verificar(TEXT("hud_frente"),Kit()->ImpactosArcher().Espalda==false,Kit()->Heridas.Num());
		Verificar(TEXT("frente"),D>0 && Kit()->Heridas.IsEmpty(),D);
		B->Rival->SetActorRotation(FRotator::ZeroRotator);
		B->Vida=B->Rival->VidaActual();
	});
	Pulsar(19.f,EKeys::F);
	if(FParse::Param(FCommandLine::Get(),TEXT("FotosImpactos")))
	{
		// Dos blancos casi alineados para revisar la lectura de impactos simultaneos.
		En(28.3f,[B,Situar,Objetivo](){
			if(B->Rival.IsValid()) B->Rival->Destroy();
			Situar();
			B->Rival=Objetivo(600,290,180);
			B->Vecino=Objetivo(900,435,180);
			FInfoDanoJE Golpe;
			Golpe.Origen=B->P;
			Golpe.Cantidad=24.f;
			B->Rival->RecibirDanoJE(Golpe);
			Golpe.bCritico=true;
			Golpe.Cantidad=51.f;
			B->Vecino->RecibirDanoJE(Golpe);
		});
		En(28.53f,[](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("GrupoImpactos.png"),true,false);});
		En(15.1f,[](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Quemadura.png"),true,false);});
		En(19.72f,[](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Espalda.png"),true,false);});
	}
	En(19.44f,[B,Kit,Verificar](){
		const float D=B->Vida-B->Rival->VidaActual();
		Verificar(TEXT("hud_espalda"),Kit()->ImpactosArcher().Espalda && Kit()->ImpactosArcher().Sangrado==1,Kit()->Heridas.Num());
		Verificar(TEXT("espalda"),D>=76 && Kit()->Heridas.Num()==1 && !Kit()->Heridas[0].Fuego,D);
		B->Vida=B->Rival->VidaActual();
	});
	En(22.4f,[B,Kit,Verificar,Objetivo,Situar](){
		const float D=B->Vida-B->Rival->VidaActual();
		Verificar(TEXT("hud_sangrado"),Kit()->ImpactosArcher().Sangrado==0 && !Kit()->ImpactosArcher().Espalda,Kit()->Heridas.Num());
		Verificar(TEXT("sangrado"),FMath::IsNearlyEqual(D,36.f,.1f) && Kit()->Heridas.IsEmpty(),D);
		B->Rival->Destroy();
		Situar();
		B->Rival=Objetivo(700,0,180);
		B->Vida=B->Rival->VidaActual();
	});
	Pulsar(22.95f,EKeys::R);
	En(23.16f,[Verificar,Kit](){
		Verificar(TEXT("doce_dagas"),Kit()->Saetas.Num()==12,Kit()->Saetas.Num());
		Verificar(TEXT("recarga"),FMath::IsNearlyEqual(Kit()->CdCirculo,4.8f,.08f),Kit()->CdCirculo);
	});
	En(24.52f,[Verificar,B,Kit](){
		Verificar(TEXT("vivo_lluvia"),B->Rival->EstaVivo(),B->Rival->VidaActual());
		Verificar(TEXT("hud_lluvia"),Kit()->ImpactosArcher().Sangrado==1,Kit()->Heridas.Num());
		Verificar(TEXT("lluvia"),Kit()->Heridas.Num()==1 && !Kit()->Heridas[0].Fuego,B->Vida-B->Rival->VidaActual());
	});
	En(28.1f,[Verificar,Kit](){
		Verificar(TEXT("lista"),Kit()->CdCirculo==0 && Kit()->Heridas.IsEmpty(),Kit()->CdCirculo);
	});
	En(28.85f,[B,this](){
		UE_LOG(LogTemp,Display,TEXT("TEMPESTAD_FIN errores=%d"),B->Errores);
		PedirSalir();
	});
	return;
}
