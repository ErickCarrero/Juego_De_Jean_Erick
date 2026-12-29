// Parte de RedVeta.cpp. -GiroRedQA -UserDir=<perfil>: dos procesos, y al menos uno juega con ?ClaseVeta=Giro. Con dos Giro actúa el
// anfitrión, o el invitado con -GiroRedInvitado. Busca GIRO_RED_FIN en los dos registros. La latencia se simula con -PktLag=60 -PktLoss=2.
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarGiroRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M)
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("GiroRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(!Activa) return;
	static const bool PideInvitado=FParse::Param(FCommandLine::Get(),TEXT("GiroRedInvitado"));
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
		if(It->Papel==4 && (!Suyo || It->EsInvitado==PideInvitado)) Suyo=*It;
	}
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(*It!=Suyo) Otro=*It;
	auto Piezas=[&](const TCHAR* Nombre)
	{
		int32 N=0;
		for(TObjectIterator<UStaticMeshComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->IsVisible() && It->GetStaticMesh() && It->GetStaticMesh()->GetName().StartsWith(Nombre)) ++N;
		return N;
	};
	if(Manda && Inicio>=0 && Hora-Inicio>48.f)
	{
		// El invitado ya salió. Si era Giro, no debe quedar nada suyo.
		const int32 Restos=Suyo ? 0 : Piezas(TEXT("SM_Giro"));
		UE_LOG(LogTemp,Display,TEXT("GIRO_RED salida ok=%d restos=%d jugadores=%d"),!Restos && Listos==1,Restos,Listos);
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
		UE_LOG(LogTemp,Display,TEXT("GIRO_RED %s ok=%d valor=%.1f autoridad=%d actua=%d"),Caso,Ok,Medida,Manda,Actua);
	};
	auto* KG=IsValid(Suyo->Cuerpo) ? Suyo->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
	auto* Jefe=Capitan();
	if(!KG || !Jefe) return;
	// Los dos procesos siguen la misma hora del servidor. En esta prueba no hay cocina: su turno lleva la hora de inicio.
	constexpr int32 Sello=1000000;
	if(Inicio<0 && Manda && Listos==2 && Jefe->TurnoCocina<Sello) Jefe->TurnoCocina=Sello+FMath::RoundToInt((HoraServidor()+3.f)*100);
	// HoraServidor se corrige despacio: tras un tiron de cualquiera de los dos, el invitado iria decimas corrido el resto de la prueba.
	// Aqui cuenta el pulso mas fiel de los ultimos dos segundos, y se reajusta siempre.
	static float Pulsos[8], Pulso=0, Mejor=-1e9f, TAntes=0;
	static int32 Cuantos=0;
	const float Empieza=(Jefe->TurnoCocina-Sello)*.01f;
	if(!Manda && Latido!=Pulso)
	{
		Pulso=Latido;
		Pulsos[Cuantos++%8]=Latido-Hora;
		Mejor=-1e9f;
		for(int32 I=0;I<FMath::Min(Cuantos,8);++I) Mejor=FMath::Max(Mejor,Pulsos[I]);
		if(Inicio>=0 && Inicio<1e8f && Jefe->TurnoCocina>=Sello) Inicio=FMath::Max(.01f,Empieza-Mejor);
	}
	if(Inicio<0 || (Hora<Inicio && TAntes<=0))
	{
		if(Jefe->TurnoCocina>=Sello && Listos==2 && (Manda || Latidos>1))
		{
			Inicio=FMath::Max(.01f,Manda ? Hora+Empieza-HoraServidor() : Mejor>-1e8f ? Empieza-Mejor : Hora+1.f);
		}
		Antes=Cuerpo->GetActorLocation();
		return;
	}
	const float t=TAntes=FMath::Max(TAntes,Hora-Inicio);	// nunca hacia atras
	auto En=[&](int32 Id,float T){ const uint64 Bit=1ull<<Id; if(t<T || (Hechos&Bit)) return false; Hechos|=Bit; return true; };
	auto Entre=[&](float A,float B){ return t>=A && t<B; };
	auto Foto=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Giro_%s.png"),N),true,false); };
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
	if(En(3,2.f)) { Verificar(TEXT("es_giro"),KG->EsGiro() && Piezas(TEXT("SM_GiroVara"))>=2,Piezas(TEXT("SM_GiroVara"))); Foto(TEXT("quieto")); }
	// Redoble: uno y luego la serie.
	if(Actua && Entre(3.f,3.1f)) M|=1;
	if(!Actua && Entre(3.05f,3.6f) && Piezas(TEXT("SM_GiroChispa")) && En(4,3.05f)) { Foto(TEXT("golpe")); Verificar(TEXT("rayo_visto"),true,t); }
	if(Manda && En(5,3.9f)) { Verificar(TEXT("golpe"),Quitado()>=20 && Quitado()<90,Quitado()); if(Rival.IsValid()) Vida=Rival->VidaActual(); }
	if(!Actua && En(6,3.95f)) Verificar(TEXT("rayo_en_companero"),(Hechos&(1ull<<4))!=0,0);
	if(Actua && Entre(4.4f,5.9f)) M|=1;
	if(Manda && En(7,6.6f)) Verificar(TEXT("serie"),Quitado()>85,Quitado());
	// Punta de lanza: 9 m atravesando al rival.
	if(En(8,7.f)) { Situar(); Poner(600); }
	if(Actua && Entre(8.f,8.12f)) M|=4;
	if(!Actua && En(9,8.4f)) Foto(TEXT("lanza"));
	if(En(10,9.1f))
	{
		Verificar(TEXT("lanza_llega"),Donde().X>760 && Donde().X<1150 && Donde().Z>60 && Donde().Z<130,Donde().X);
		if(Manda) Verificar(TEXT("lanza_dana"),Quitado()>=60 && Quitado()<330,Quitado());
	}
	// Taladro: salta y pulsa F.
	if(En(11,9.4f)) { Situar(); Poner(250); }
	if(Entre(9.6f,12.2f)) Cabeceo=-18;
	if(Actua && En(12,10.3f)) Cuerpo->Jump();
	if(Actua && t>10.6f && En(13,10.6f)) Cuerpo->StopJumping();
	if(Actua && Entre(10.6f,10.75f)) M|=4;
	if(!Actua && En(14,10.85f)) Foto(TEXT("taladro"));
	if(En(15,12.2f))
	{
		Verificar(TEXT("taladro_suelo"),Donde().Z>60 && Donde().Z<130,Donde().Z);
		if(Manda) Verificar(TEXT("taladro_dana"),Quitado()>=70 && Quitado()<330,Quitado());
	}
	// Doble quiebro hacia delante.
	if(En(16,12.4f)) { Situar(); Poner(0); }
	if(Actua && Entre(13.4f,14.3f)) Cuerpo->AddMovementInput(FVector::ForwardVector);
	if(Actua && (Entre(13.6f,13.72f) || Entre(13.95f,14.07f))) M|=32;
	if(!Actua && En(17,13.8f)) Foto(TEXT("quiebro"));
	if(En(18,14.8f)) Verificar(TEXT("doble_quiebro"),Donde().X>1000 && Donde().X<1800 && Rapidez>1500,Donde().X);
	// A fondo: atraviesa al rival.
	if(En(19,15.f)) { Situar(); Poner(900); }
	if(Actua && Entre(15.8f,15.95f)) M|=8;
	if(Actua && Entre(15.9f,17.6f)) Cuerpo->AddMovementInput(FVector::ForwardVector);
	if(!Actua && En(20,16.6f)) Foto(TEXT("fondo"));
	if(En(21,17.6f))
	{
		Verificar(TEXT("fondo_rapidez"),Rapidez>1150 && Donde().X>1200,Rapidez);
		Verificar(TEXT("fondo_tambores"),KG->TamboresGiro()>5.5f,KG->TamboresGiro());
		if(Manda) Verificar(TEXT("fondo_dana"),Quitado()>=15 && Quitado()<120,Quitado());
	}
	// Pasados mas de 4 s sigue a fondo en los dos equipos, y la misma tecla lo apaga.
	if(En(40,19.98f)) { Verificar(TEXT("fondo_sigue"),KG->AFondoGiro(),KG->CdPaso); Verificar(TEXT("tambores_flotan"),Piezas(TEXT("SM_GiroTambor"))>=6,Piezas(TEXT("SM_GiroTambor"))); }
	if(Actua && Entre(20.2f,20.33f)) M|=8;
	if(En(41,20.95f)) Verificar(TEXT("fondo_se_apaga"),!KG->AFondoGiro(),1);
	// Imagen.
	auto Copias=[&]()
	{
		int32 N=0;
		for(TObjectIterator<UPoseableMeshComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->GetSkinnedAsset() && It->GetSkinnedAsset()->GetName()==TEXT("SKM_Giro")) ++N;
		return N;
	};
	if(En(22,20.55f)) { Situar(); Poner(230); }
	if(Actua && Entre(21.f,21.13f)) M|=2;
	if(En(23,22.f)) { Verificar(TEXT("imagen_se_ve"),Copias()==1,Copias()); if(!Actua) Foto(TEXT("imagen")); }
	if(En(24,24.6f))
	{
		Verificar(TEXT("imagen_se_va"),Copias()==0,Copias());
		if(Manda) Verificar(TEXT("imagen_dana"),Quitado()>=50 && Quitado()<200,Quitado());
	}
	// Vórtice: corre el cuerpo, no la cápsula.
	if(En(25,25.f)) { Situar(); Poner(500); }
	if(Actua && Entre(26.f,26.13f)) M|=16;
	if(En(26,26.9f)) { Verificar(TEXT("vortice_gira"),Fuera()>220 && FMath::Abs(Donde().X)<120,Fuera()); if(!Actua) Foto(TEXT("vortice")); }
	if(!Actua && En(27,27.75f)) Foto(TEXT("vortice_final"));
	if(En(28,28.4f))
	{
		Verificar(TEXT("vortice_vuelve"),Fuera()<25,Fuera());
		if(Manda) Verificar(TEXT("vortice_dana"),Quitado()>=120 && Quitado()<500,Quitado());
	}
	// Sin nadie delante no gira nada, y después puede moverse.
	if(En(29,28.6f)) { Situar(); Poner(0); }
	if(Actua && Entre(29.f,29.13f)) M|=16;
	if(En(30,29.6f)) Verificar(TEXT("vortice_sin_blanco"),Fuera()<25,Fuera());
	if(Actua && Entre(30.f,30.8f)) Cuerpo->AddMovementInput(FVector::ForwardVector);
	if(En(31,30.9f)) Verificar(TEXT("camina_despues"),Donde().X>200,Donde().X);
	// A fondo durante mas de 10 s, y un TeleportTo del anfitrion sin avisar no se deshace aunque siga encendido.
	if(En(36,31.4f)) Situar();
	if(Actua && Entre(31.9f,32.05f)) M|=8;
	if(Actua && Entre(32.2f,33.5f)) Cuerpo->AddMovementInput(FVector::ForwardVector);
	if(Actua && Entre(36.5f,41.2f)) Cuerpo->AddMovementInput(t<38.f ? FVector::BackwardVector : FVector::ForwardVector);
	if(En(37,39.f)) Verificar(TEXT("fondo_sin_limite"),KG->AFondoGiro() && KG->TamboresGiro()>5.5f && Suyo->Cuerpo->GetVelocity().Size2D()>1150,Suyo->Cuerpo->GetVelocity().Size2D());
	if(Manda && En(38,40.f)) Suyo->Cuerpo->TeleportTo(P+FVector(-3000,900,Medio),FRotator::ZeroRotator,false,true);
	if(En(39,41.3f)) Verificar(TEXT("traslado_se_queda"),FMath::Abs(Donde().Y-900)<140 && Donde().X<-600,Donde().Y);
	// Muere corriendo a fondo: se apaga todo.
	if(Manda && En(32,43.f)) { KG->FijarVida(0); KG->Morir(); }
	if(En(33,44.5f))
	{
		const int32 N=Piezas(TEXT("SM_GiroChispa"))+Piezas(TEXT("SM_GiroAnillo"))+Copias();
		Verificar(TEXT("muerte_apaga"),N==0 && !KG->AFondoGiro(),N);
		Verificar(TEXT("tirones"),MayorSalto<100,MayorSalto);
		UE_LOG(LogTemp,Display,TEXT("GIRO_RED_FIN ok=%d casos=%d errores=%d autoridad=%d actua=%d tirones=%d"),!Errores,Casos,Errores,Manda,Actua,Saltos);
	}
	if(!Manda && En(34,45.3f)) GEngine->Exec(GetWorld(),TEXT("quit"));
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
	if(Actua && (Entre(8.f,8.9f) || Entre(13.6f,14.4f) || Entre(16.f,17.5f) || Entre(38.6f,39.5f)) && Aqui.X<Antes.X-30)
	{
		++Saltos;
		MayorSalto=FMath::Max(MayorSalto,1000.f);
		UE_LOG(LogTemp,Display,TEXT("GIRO_RED tiron atras=%.0f t=%.2f"),Antes.X-Aqui.X,t);
	}
	if(Entre(7.9f,9.05f) || Entre(13.3f,14.6f) || Entre(15.7f,19.9f) || Entre(25.9f,28.2f) || Entre(38.4f,39.5f))
	{
		if(Dudoso>0)
		{
			const double Neto=FVector::Dist(Aqui,Origen);
			if(Neto>Dudoso+Normal)
			{
				++Saltos;
				MayorSalto=FMath::Max(MayorSalto,Neto);
				UE_LOG(LogTemp,Display,TEXT("GIRO_RED tiron=%.0f t=%.2f dt=%.3f vel=%.0f %s -> %s"),Neto,t,GetWorld()->GetDeltaSeconds(),Cuerpo->GetVelocity().Size(),*(Origen-P).ToCompactString(),*(Aqui-P).ToCompactString());
			}
			Dudoso=0;
		}
		else if(Paso>Normal) { Dudoso=Normal; Origen=Antes; }
	}
	else Dudoso=0;	// fuera quedan los traslados de la propia prueba: el reloj del invitado puede ir unas décimas atrás
	Antes=Aqui;
}
#endif
