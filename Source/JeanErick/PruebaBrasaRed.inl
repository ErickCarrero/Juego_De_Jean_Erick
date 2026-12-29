// Parte de RedVeta.cpp. -BrasaRedQA -UserDir=<perfil>: dos procesos, y al menos uno juega con ?ClaseVeta=Brasa. Con dos Brasa actúa el
// anfitrión, o el invitado con -BrasaRedInvitado. Busca BRASA_RED_FIN en los dos registros. La latencia se simula con -PktLag=60 -PktLoss=2.
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarBrasaRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M)
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("BrasaRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(!Activa) return;
	static const bool PideInvitado=FParse::Param(FCommandLine::Get(),TEXT("BrasaRedInvitado"));
	static float Inicio=-1, Vida=0, MayorSalto=0, Rapidez=0;
	static uint64 Hechos=0;
	static int32 Casos=0, Errores=0, Saltos=0;
	static double Dudoso=0;
	static FVector Origen=FVector::ZeroVector, Antes=FVector::ZeroVector;
	static TWeakObjectPtr<AMonstruoPrueba> Rival;
	const bool Manda=HasAuthority();
	AExploradorVeta *Suyo=nullptr,*Otro=nullptr;
	int32 Listos=0;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(It->Iniciado && IsValid(It->Cuerpo)) ++Listos;
		if(It->Papel==3 && (!Suyo || It->EsInvitado==PideInvitado)) Suyo=*It;
	}
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(*It!=Suyo) Otro=*It;
	auto Piezas=[&](const TCHAR* Nombre)
	{
		int32 N=0;
		for(TObjectIterator<UStaticMeshComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->IsVisible() && It->GetStaticMesh() && It->GetStaticMesh()->GetName().StartsWith(Nombre)) ++N;
		return N;
	};
	if(Manda && Inicio>=0 && Hora-Inicio>36.f)
	{
		// El invitado ya salió. Si era Brasa, no debe quedar nada suyo.
		const int32 Restos=Suyo ? 0 : Piezas(TEXT("SM_Brasa"));
		UE_LOG(LogTemp,Display,TEXT("BRASA_RED salida ok=%d restos=%d jugadores=%d"),!Restos && Listos==1,Restos,Listos);
		GEngine->Exec(GetWorld(),TEXT("quit"));
		Inicio=1e9f;
		return;
	}
	if(!Suyo) return;
	const bool Actua=Suyo==this;
	auto Verificar=[&](const TCHAR* Caso,bool Ok,float Medida)
	{
		++Casos;
		if(!Ok) ++Errores;
		UE_LOG(LogTemp,Display,TEXT("BRASA_RED %s ok=%d valor=%.1f autoridad=%d actua=%d"),Caso,Ok,Medida,Manda,Actua);
	};
	auto* KG=IsValid(Suyo->Cuerpo) ? Suyo->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
	auto* Jefe=Capitan();
	if(!KG || !Jefe) return;
	// Los dos procesos siguen la misma hora del servidor. En esta prueba no hay cocina: su turno lleva la hora de inicio.
	constexpr int32 Sello=1000000;
	// Doce segundos: el que entra puede quedarse varios congelado mientras carga.
	if(Inicio<0 && Manda && Listos==2 && Jefe->TurnoCocina<Sello) Jefe->TurnoCocina=Sello+FMath::RoundToInt((HoraServidor()+12.f)*100);
	if(Inicio<0 || Hora<Inicio)
	{
		if(Jefe->TurnoCocina>=Sello && Listos==2 && (Manda || Latidos>1)) Inicio=FMath::Max(.01f,Hora+(Jefe->TurnoCocina-Sello)*.01f-HoraServidor());
		Antes=Cuerpo->GetActorLocation();
		return;
	}
	// Cada tiron de carga atrasa el reloj del invitado. HoraServidor se corrige sola: la prueba la sigue, o mediria tarde.
	const float t=!Manda && Jefe->TurnoCocina>=Sello ? HoraServidor()-(Jefe->TurnoCocina-Sello)*.01f : Hora-Inicio;
	static int32 Segundo=-1;
	if(Segundo!=int32(t)) { Segundo=int32(t); UE_LOG(LogTemp,Verbose,TEXT("BRASA_RED reloj t=%.2f hora=%.2f servidor=%.2f suyo=%.2f jefe=%.2f latido=%.2f"),t,Hora,HoraServidor(),DesfaseHora,Jefe->DesfaseHora,Latido); }
	auto En=[&](int32 Id,float T){ const uint64 Bit=1ull<<Id; if(t<T || (Hechos&Bit)) return false; Hechos|=Bit; return true; };
	auto Entre=[&](float A,float B){ return t>=A && t<B; };
	auto Foto=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Brasa_%s.png"),N),true,false); };
	const FVector P=Mina->GetActorTransform().TransformPosition(FVector(-4345,105,9000));
	const float Medio=Cuerpo->GetDefaultHalfHeight()+2;
	auto Donde=[&](){ return Suyo->Cuerpo->GetActorLocation()-P; };
	// Lo que se aparta el cuerpo visible de su cápsula.
	auto Fuera=[&](){ return float(FVector::Dist2D(Suyo->Cuerpo->GetMesh()->GetComponentLocation(),Suyo->Cuerpo->GetActorLocation())); };
	if(En(1,.6f))
	{
		auto* A=GetWorld()->SpawnActor<AActor>();
		auto* Caja=NewObject<UBoxComponent>(A);
		A->SetRootComponent(Caja);
		Caja->SetMobility(EComponentMobility::Static);
		Caja->SetBoxExtent(FVector(4200,2200,25));
		Caja->SetCollisionProfileName(TEXT("BlockAll"));
		Caja->SetWorldLocation(P-FVector(0,0,25));
		Caja->RegisterComponent();
		auto* V=NewObject<UStaticMeshComponent>(A);
		V->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		V->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
		V->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		V->SetupAttachment(Caja);
		V->SetRelativeScale3D(FVector(84,44,.5));
		V->RegisterComponent();
	}
	// Solo el anfitrión coloca y mide el daño.
	auto Situar=[&]()
	{
		Rapidez=0;
		if(!Manda) return;
		Suyo->Desconfiar();	// como las puertas de la nave
		Suyo->Cuerpo->TeleportTo(P+FVector(0,0,Medio),FRotator::ZeroRotator,false,true);
		if(Otro && IsValid(Otro->Cuerpo)) Otro->Cuerpo->TeleportTo(P+FVector(-120,-560,Medio),FRotator::ZeroRotator,false,true);
		KG->CdPaso=KG->CdPicada=KG->CdHumo=KG->CdCirculo=KG->CdEsquivar=0;
	};
	auto Poner=[&](float X)
	{
		if(!Manda) return;
		if(Rival.IsValid()) Rival->Destroy();
		if(X<=0) return;
		const FTransform Lugar(FRotator(0,180,0),P+FVector(X,0,0));
		auto* R=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(AMonstruoPrueba::StaticClass(),Lugar,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		R->VidaMax=2500.f;
		R->FinishSpawning(Lugar);
		R->SetActorTickEnabled(false);
		Rival=R;
		Vida=R->VidaActual();
	};
	auto Quitado=[&](){ return Rival.IsValid() ? Vida-Rival->VidaActual() : -1.f; };
	float Cabeceo=-4;
	Rapidez=FMath::Max(Rapidez,float(Suyo->Cuerpo->GetVelocity().Size2D()));

	if(En(2,1.f)) { Situar(); Poner(400); }
	// Con tiempo de sobra: la foto para el juego casi medio segundo y se tragaria el primer golpe.
	if(En(3,2.f)) { Verificar(TEXT("es_brasa"),KG->EsBrasa() && KG->VidaMaxima()>179,KG->VidaMaxima()); Foto(TEXT("quieto")); }
	auto* KO=Otro && IsValid(Otro->Cuerpo) ? Otro->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
	static float Alto=0;
	Alto=FMath::Max(Alto,float(Donde().Z));
	// Lo que pierde un jugador al recibir un golpe del rival. Solo el anfitrion lo aplica.
	auto Herir=[&](UKitFilo* Quien,float Dano)
	{
		Quien->Invulnerable=0;
		Quien->Gracia=0;
		const float A=Quien->VidaActual();
		Quien->RecibirGolpe(Rival.Get(),Dano,false);
		return A-Quien->VidaActual();
	};
	// Punos.
	if(En(4,2.3f)) { Situar(); Poner(170); }
	if(Actua && Entre(3.f,3.1f)) M|=1;
	if(!Actua && En(5,3.3f)) Foto(TEXT("golpe"));
	if(Manda && En(6,3.9f)) { Verificar(TEXT("golpe"),Quitado()>=35 && Quitado()<90,Quitado()); if(Rival.IsValid()) Vida=Rival->VidaActual(); }
	if(Actua && Entre(4.4f,6.4f)) M|=1;
	if(Manda && En(7,6.9f)) Verificar(TEXT("serie"),Quitado()>=150,Quitado());
	// Puerta en el brazo: cubre a Brasa y al companero que tiene detras.
	if(En(8,7.2f)) { Situar(); Poner(260); if(Manda && KO) Otro->Cuerpo->TeleportTo(P+FVector(-170,0,Medio),FRotator::ZeroRotator,false,true); }
	if(Actua && Entre(8.f,9.9f)) M|=2;
	if(Manda && En(9,8.9f) && KO)
	{
		float D=Herir(KG,25);
		Verificar(TEXT("bloquea"),D<=0,D);
		D=Herir(KO,20);
		Verificar(TEXT("cubre_companero"),D<=0,D);
	}
	if(!Actua && En(10,9.2f)) Foto(TEXT("guardia"));
	if(En(11,9.7f)) Verificar(TEXT("calor_en_los_dos"),KG->CalorBrasa()>=20,KG->CalorBrasa());
	if(Manda && En(12,10.6f) && KO) { const float D=Herir(KO,10); Verificar(TEXT("sin_puerta_pasa"),D>5,D); }
	// Puerta plantada: se ve en los dos equipos y cubre.
	if(En(13,11.f)) { Situar(); Poner(500); }
	if(Actua && Entre(11.8f,11.95f)) M|=8;
	if(En(14,13.f))
	{
		Verificar(TEXT("puerta_se_ve"),KG->PuertaQA() && Piezas(TEXT("SM_Brasa_Puerta"))==1,Piezas(TEXT("SM_Brasa_Puerta")));
		if(!Actua) Foto(TEXT("puerta"));
		if(Manda) { const float D=Herir(KG,20); Verificar(TEXT("puerta_cubre"),D<=0,D); }
	}
	if(Actua && Entre(13.4f,13.55f)) M|=8;
	if(En(15,14.4f)) Verificar(TEXT("puerta_recoge"),!KG->PuertaQA() && !Piezas(TEXT("SM_Brasa_Puerta")),1);
	// Escoria.
	if(En(16,14.7f)) { Situar(); Poner(900); }
	if(Actua && Entre(15.6f,15.72f)) M|=4;
	if(!Actua && En(17,16.15f)) Foto(TEXT("escoria"));
	if(Manda && En(18,17.1f)) Verificar(TEXT("escoria"),Quitado()>=50 && Quitado()<200,Quitado());
	// Embestida.
	if(En(19,17.3f)) { Situar(); Poner(0); }
	if(Actua && Entre(18.2f,18.32f)) M|=32;
	if(!Actua && En(20,18.6f)) Foto(TEXT("embestida"));
	if(En(21,19.8f)) Verificar(TEXT("embestida"),Donde().X>700 && Donde().X<1300 && Donde().Z<130,Donde().X);
	if(En(22,20.f)) { Situar(); Poner(450); }
	if(Manda) KG->CdEsquivar=t>20.f && t<20.5f ? 0.f : KG->CdEsquivar;
	if(Actua && En(23,20.5f)) K->CdEsquivar=0;
	if(Actua && Entre(20.9f,21.02f)) M|=32;
	if(Manda && En(24,22.1f)) Verificar(TEXT("embestida_dana"),Quitado()>=40 && Quitado()<250,Quitado());
	// Salto que flota.
	if(En(25,22.3f)) { Situar(); Poner(250); Alto=0; }
	if(Actua && En(26,23.2f)) Cuerpo->Jump();
	if(!Actua && En(27,24.f)) Foto(TEXT("salto"));
	if(Actua && t>24.6f && En(28,24.6f)) Cuerpo->StopJumping();
	if(Actua && Entre(24.65f,24.8f)) M|=4;
	if(Entre(23.f,26.f)) Cabeceo=-30;
	if(En(29,26.4f))
	{
		Verificar(TEXT("salto_alto"),Alto>520 && Alto<800,Alto);
		Verificar(TEXT("martillo_suelo"),Donde().Z>60 && Donde().Z<130,Donde().Z);
		if(Manda) Verificar(TEXT("martillo_dana"),Quitado()>=80 && Quitado()<300,Quitado());
	}
	// Desafio: el companero recibe un escudo.
	if(En(30,26.6f)) { Situar(); Poner(500); if(Manda && KO) KO->EscudoBrasa=0; }
	if(Actua && Entre(27.4f,27.53f)) M|=16;
	if(!Actua && En(31,27.9f)) Foto(TEXT("desafio"));
	if(Manda && En(32,28.6f) && KO)
	{
		Verificar(TEXT("escudo_companero"),KO->EscudoBrasa>=29,KO->EscudoBrasa);
		Otro->Cuerpo->TeleportTo(P+FVector(100,-900,Medio),FRotator::ZeroRotator,false,true);
		const float D=Herir(KO,20);
		Verificar(TEXT("escudo_absorbe"),D<=0,D);
	}
	// Rojo blanco.
	if(Manda && En(33,28.9f)) KG->CalentarQA(100);
	if(Actua && Entre(29.8f,29.93f)) M|=16;
	if(En(35,31.f)) { Verificar(TEXT("rojo_blanco"),KG->BlancoBrasa(),KG->CalorBrasa()); if(!Actua) Foto(TEXT("rojo_blanco")); }
	// Muere: se apaga todo.
	if(Actua && Entre(31.2f,31.35f)) M|=8;
	if(Manda && En(36,32.2f)) { KG->FijarVida(0); KG->Morir(); }
	if(En(37,33.4f))
	{
		const int32 N=Piezas(TEXT("SM_Brasa"));
		Verificar(TEXT("muerte_apaga"),N==0 && !KG->BlancoBrasa(),N);
		Verificar(TEXT("tirones"),MayorSalto<100,MayorSalto);
		UE_LOG(LogTemp,Display,TEXT("BRASA_RED_FIN ok=%d casos=%d errores=%d autoridad=%d actua=%d tirones=%d"),!Errores,Casos,Errores,Manda,Actua,Saltos);
	}
	if(!Manda && En(34,33.8f)) GEngine->Exec(GetWorld(),TEXT("quit"));
	PC->SetControlRotation(Actua ? FRotator(Cabeceo,0,0) : FRotator(-8,38,0));
	// Una corrección se ve como ida y vuelta en dos cuadros. Cuenta lo que queda desplazado, no el intermedio.
	const FVector Aqui=Cuerpo->GetActorLocation();
	// La posición leída puede ser del cuadro anterior: vale el más largo y el más rápido de los dos.
	static double DtAntes=0,VelAntes=0;
	const double DtAhora=GetWorld()->GetDeltaSeconds(), VelAhora=Cuerpo->GetVelocity().Size();
	const double Paso=FVector::Dist(Aqui,Antes), Normal=FMath::Max3(700.,VelAhora,VelAntes)*FMath::Max(DtAhora,DtAntes)*1.5+15;
	DtAntes=DtAhora;
	VelAntes=VelAhora;
	// En los tramos rectos hacia +X no se retrocede nunca, ni un cuadro.
	if(Actua && (Entre(18.2f,19.4f)) && Aqui.X<Antes.X-30)
	{
		++Saltos;
		MayorSalto=FMath::Max(MayorSalto,1000.f);
		UE_LOG(LogTemp,Display,TEXT("BRASA_RED tiron atras=%.0f t=%.2f"),Antes.X-Aqui.X,t);
	}
	if(Entre(18.f,19.8f) || Entre(23.f,24.6f))
	{
		if(Dudoso>0)
		{
			const double Neto=FVector::Dist(Aqui,Origen);
			if(Neto>Dudoso+Normal)
			{
				++Saltos;
				MayorSalto=FMath::Max(MayorSalto,Neto);
				UE_LOG(LogTemp,Display,TEXT("BRASA_RED tiron=%.0f t=%.2f dt=%.3f vel=%.0f %s -> %s"),Neto,t,GetWorld()->GetDeltaSeconds(),Cuerpo->GetVelocity().Size(),*(Origen-P).ToCompactString(),*(Aqui-P).ToCompactString());
			}
			Dudoso=0;
		}
		else if(Paso>Normal) { Dudoso=Normal; Origen=Antes; }
	}
	else Dudoso=0;
	Antes=Aqui;
}
#endif
