// Parte de RedVeta.cpp. -VadoRedQA -UserDir=<perfil>: dos procesos, y al menos uno juega con ?ClaseVeta=Vado. Con dos Vado actúa el
// anfitrión, o el invitado con -VadoRedInvitado. Busca VADO_RED_FIN en los dos registros. -VadoTardeQA: el anfitrión abre puertas antes de
// que entre el invitado. La latencia se simula con -PktLag=60 -PktLoss=2.
#if !UE_BUILD_SHIPPING
void AExploradorVeta::ProbarVadoRed(float Hora,UKitFilo* K,APlayerController* PC,uint8& M)
{
	static const bool Activa=FParse::Param(FCommandLine::Get(),TEXT("VadoRedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(!Activa) return;
	static const bool Tarde=FParse::Param(FCommandLine::Get(),TEXT("VadoTardeQA")), PideInvitado=FParse::Param(FCommandLine::Get(),TEXT("VadoRedInvitado"));
	static float Inicio=-1, Turno=0, Cruzo=0;
	static uint64 Hechos=0;
	static int32 Casos=0, Errores=0, Cruces=0, Saltos=0;
	static float Vida=0, MayorSalto=0;
	static double Dudoso=0;
	static FVector Origen=FVector::ZeroVector, Antes=FVector::ZeroVector, Marca=FVector::ZeroVector;
	static TWeakObjectPtr<AMonstruoPrueba> Rival;
	const bool Manda=HasAuthority();
	AExploradorVeta *Suyo=nullptr,*Otro=nullptr;
	int32 Listos=0;
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It)
	{
		if(It->Iniciado && IsValid(It->Cuerpo)) ++Listos;
		if(It->Papel==2 && (!Suyo || It->EsInvitado==PideInvitado)) Suyo=*It;
	}
	for(TActorIterator<AExploradorVeta> It(GetWorld());It;++It) if(*It!=Suyo) Otro=*It;
	if(Manda && Inicio>=0 && Hora-Inicio>43.5f)
	{
		// El invitado ya salió. Si era Vado, no debe quedar nada suyo.
		int32 Restos=0;
		if(!Suyo) for(TObjectIterator<UStaticMeshComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->IsVisible() && It->GetStaticMesh() && It->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Vado"))) ++Restos;
		UE_LOG(LogTemp,Display,TEXT("VADO_RED salida ok=%d restos=%d jugadores=%d"),!Restos && Listos==1,Restos,Listos);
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
		UE_LOG(LogTemp,Display,TEXT("VADO_RED %s ok=%d valor=%.1f autoridad=%d actua=%d"),Caso,Ok,Medida,Manda,Actua);
	};
	auto Portales=[&]()
	{
		int32 N=0;
		for(TObjectIterator<UStaticMeshComponent> It;It;++It)
			if(It->GetWorld()==GetWorld() && It->IsRegistered() && It->IsVisible() && It->GetStaticMesh() && It->GetStaticMesh()->GetName()==TEXT("SM_VadoPortal")) ++N;
		return N;
	};
	auto* KV=IsValid(Suyo->Cuerpo) ? Suyo->Cuerpo->FindComponentByClass<UKitFilo>() : nullptr;
	if(!KV) return;
	// Los dos procesos siguen la misma hora del servidor. En esta prueba no hay cocina: su turno lleva la hora de inicio.
	constexpr int32 Sello=1000000;
	static float Entrada=-1;
	if(Listos==2 && Entrada<0) Entrada=Hora;
	auto* Jefe=Capitan();
	if(!Jefe) return;
	if(Inicio<0)
	{
		if(Manda && Listos==2 && Jefe->TurnoCocina<Sello) Jefe->TurnoCocina=Sello+FMath::RoundToInt((HoraServidor()+(Tarde ? 7.f : 3.f))*100);
	}
	if(Inicio<0 || Hora<Inicio)
	{
		// Se ajusta hasta el ultimo momento: el reloj comun mejora con cada pulso.
		if(Jefe->TurnoCocina>=Sello && Listos==2 && (Manda || Latidos>1)) Inicio=FMath::Max(.01f,Hora+(Jefe->TurnoCocina-Sello)*.01f-HoraServidor());
	}
	if(Tarde && !Manda && Entrada>0 && Hora>Entrada+.8f && !(Hechos&1))
	{
		Hechos|=1;
		Verificar(TEXT("entrada_tarde"),Portales()>=1,Suyo->PuertasVado.Abiertas);
	}
	if(Inicio<0 || Hora<Inicio)
	{
		if(Tarde && Manda && Actua && Hora>4)
		{
			if(Hora>Turno) { Turno=Hora+6.3f; K->CdPaso=0; }
			if(Hora<Turno-6.1f) M|=8;
			PC->SetControlRotation(FRotator(-7,0,0));
		}
		Antes=Cuerpo->GetActorLocation();
		return;
	}
	const float t=Hora-Inicio;
	auto En=[&](int32 Id,float T){ const uint64 Bit=1ull<<Id; if(t<T || (Hechos&Bit)) return false; Hechos|=Bit; return true; };
	auto Entre=[&](float A,float B){ return t>=A && t<B; };
	auto Foto=[&](const TCHAR* N){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Red_%s.png"),N),true,false); };
	const FVector P=Mina->GetActorTransform().TransformPosition(FVector(-4345,105,9000));
	const float Medio=Cuerpo->GetDefaultHalfHeight()+2;
	if(En(1,.6f))
	{
		// La que esperaba en la entrada tarde sería la primera de esta ronda.
		if(Tarde && Manda) KV->CerrarPuertasQA();
		auto* A=GetWorld()->SpawnActor<AActor>();
		auto* Caja=NewObject<UBoxComponent>(A);
		A->SetRootComponent(Caja);
		Caja->SetMobility(EComponentMobility::Static);
		Caja->SetBoxExtent(FVector(3200,2200,25));
		Caja->SetCollisionProfileName(TEXT("BlockAll"));
		Caja->SetWorldLocation(P-FVector(0,0,25));
		Caja->RegisterComponent();
		auto* V=NewObject<UStaticMeshComponent>(A);
		V->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
		V->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")));
		V->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		V->SetupAttachment(Caja);
		V->SetRelativeScale3D(FVector(64,44,.5));
		V->RegisterComponent();
	}
	// Solo el anfitrión coloca y mide.
	auto Situar=[&]()
	{
		if(!Manda) return;
		Suyo->Cuerpo->TeleportTo(P+FVector(0,0,Medio),FRotator::ZeroRotator,false,true);
		if(Otro && IsValid(Otro->Cuerpo)) Otro->Cuerpo->TeleportTo(P+FVector(-120,-520,Medio),FRotator::ZeroRotator,false,true);
		KV->CdPaso=KV->CdPicada=KV->CdHumo=KV->CdCirculo=KV->CdEsquivar=0;
	};
	auto Poner=[&](TSubclassOf<AMonstruoPrueba> Tipo,float X,bool Quieto)
	{
		if(!Manda) return;
		if(Rival.IsValid()) Rival->Destroy();
		const FTransform Lugar(FRotator(0,180,0),P+FVector(X,0,0));
		auto* R=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(Tipo,Lugar,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		R->VidaMax=1500.f;
		R->FinishSpawning(Lugar);
		if(Quieto) R->SetActorTickEnabled(false);
		Rival=R;
		Vida=R->VidaActual();
	};
	auto Quitado=[&](){ return Rival.IsValid() ? Vida-Rival->VidaActual() : -1.f; };
	float Cabeceo=-4, Rumbo=0;

	if(En(2,1.f)) { Situar(); Poner(AMonstruoPrueba::StaticClass(),600,true); }
	// Golpe lejano: uno y luego la serie.
	if(Actua && Entre(3.f,3.1f)) M|=1;
	if(!Actua && En(3,3.14f)) Foto(TEXT("golpe"));
	if(Manda && En(4,3.9f)) { Verificar(TEXT("golpe"),Quitado()>30 && Quitado()<100,Quitado()); if(Rival.IsValid()) Vida=Rival->VidaActual(); }
	if(Actua && Entre(4.4f,5.8f)) M|=1;
	if(Manda && En(5,6.6f)) { Verificar(TEXT("serie"),Quitado()>150,Quitado()); if(Rival.IsValid()) Vida=Rival->VidaActual(); }
	// Cierre.
	if(Actua && Entre(7.f,7.12f)) M|=4;
	if(!Actua && En(6,7.25f)) Foto(TEXT("cierre"));
	if(Manda && En(7,7.95f)) Verificar(TEXT("cierre"),Quitado()>45 && Quitado()<150 && Rival.IsValid() && Rival->EstaAturdido(),Quitado());
	// Caida: salta y pulsa F apuntando al rival.
	if(En(8,9.f)) { Situar(); Poner(AMonstruoPrueba::StaticClass(),800,true); }
	if(Actua && En(9,10.f)) Cuerpo->Jump();
	if(Actua && t>10.3f && En(10,10.3f)) Cuerpo->StopJumping();
	if(Entre(9.6f,11.6f)) Cabeceo=-17;
	if(Actua && Entre(10.25f,10.4f)) M|=4;
	if(!Actua && En(11,10.5f)) Foto(TEXT("caida"));
	if(En(12,12.2f))
	{
		const FVector D=Suyo->Cuerpo->GetActorLocation()-P;
		Verificar(TEXT("caida_llega"),D.X>250 && D.X<1100 && D.Z>60 && D.Z<130,D.X);
		if(Manda) Verificar(TEXT("caida_dana"),Quitado()>70 && Quitado()<230,Quitado());
	}
	// Desvio: la polilla dispara y recibe su propio tiro.
	if(En(13,13.f))
	{
		Situar();
		// El companero se aparta para que la polilla elija a Vado.
		if(Manda && Otro && IsValid(Otro->Cuerpo)) Otro->Cuerpo->TeleportTo(P+FVector(-1500,-1500,Medio),FRotator::ZeroRotator,false,true);
		Poner(APolillaVeta::StaticClass(),650,false);
	}
	// Se sostiene como un dedo: una pulsacion de un solo cuadro puede perderse por internet.
	static float Suelta=0;
	if(Actua && Entre(13.3f,18.f))
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
			if(It->EnVuelo() && K->CdHumo<=0 && It->GetDistanceTo(Cuerpo)<900 && int(t*7)%2) Suelta=t+.12f;
	if(t<Suelta) M|=2;
	if(!Actua && KV->DesvioAbierto() && KV->DevueltasQA() && En(14,13.3f)) { Foto(TEXT("desvio")); Verificar(TEXT("desvio_visto"),true,t); }
	if(En(15,18.f))
	{
		if(Manda) Verificar(TEXT("desvio_devuelve"),Quitado()>0,Quitado());
		if(!Actua) Verificar(TEXT("desvio_en_companero"),(Hechos&(1ull<<14))!=0,0);
		if(Rival.IsValid()) Rival->Destroy();
	}
	// Niebla hacia delante.
	if(En(16,18.3f)) Situar();
	if(Actua && Entre(19.f,19.9f)) Cuerpo->AddMovementInput(FVector::ForwardVector);
	if(Entre(19.f,20.2f)) Marca.X=FMath::Max(Marca.X,Suyo->Cuerpo->GetVelocity().Size2D());
	if(Actua && Entre(19.3f,19.45f)) M|=32;
	if(!Actua && En(17,19.45f)) Foto(TEXT("niebla"));
	if(En(18,20.4f))
	{
		const float X=Suyo->Cuerpo->GetActorLocation().X-P.X;
		Verificar(TEXT("niebla"),X>620 && X<1300 && Marca.X>800,X);
	}
	// Paso doble: Vado abre una, el anfitrión lo aleja y abre la otra. El compañero va y vuelve.
	if(En(19,20.8f)) { Situar(); Cruces=0; }
	if(Entre(20.8f,29.f)) Cabeceo=-3.2f;
	if(Actua && Entre(21.1f,21.25f)) M|=8;
	if(Manda && En(34,21.6f)) { Verificar(TEXT("primera_puerta"),Suyo->PuertasVado.Abiertas==1,Suyo->PuertasVado.Abiertas); Suyo->Cuerpo->TeleportTo(P+FVector(1500,0,Medio),FRotator::ZeroRotator,false,true); }
	if(Actua && Entre(22.1f,22.25f)) M|=8;
	if(En(20,22.65f)) { Verificar(TEXT("puertas_vistas"),Portales()>=2,Portales()); Foto(TEXT("puertas")); }
	const auto& Puertas=Suyo->PuertasVado;
	if(!Actua && Entre(22.8f,27.4f))
	{
		if(Hora-Cruzo<.55f) Cuerpo->AddMovementInput(FVector(Puertas.Frente)*(Cruces==1 ? 1 : -1));
		else if(Cruces<2) Cuerpo->AddMovementInput((FVector(Cruces ? Puertas.Lejos : Puertas.Cerca)-Cuerpo->GetActorLocation()).GetSafeNormal2D());
	}
	if(!Actua && En(21,27.5f)) Verificar(TEXT("companero_ida_y_vuelta"),Cruces==2,Cruces);
	// Las puertas siguen ahí: el propio Vado cruza una vez y muere con ellas abiertas.
	if(En(22,28.f)) { Situar(); Cruces=0; }
	if(Actua && Entre(29.5f,31.2f) && !Cruces) Cuerpo->AddMovementInput((FVector(Puertas.Cerca)-Cuerpo->GetActorLocation()).GetSafeNormal2D());
	if(En(23,31.3f))
	{
		const float X=Suyo->Cuerpo->GetActorLocation().X-P.X;
		UE_LOG(LogTemp,Display,TEXT("VADO_RED puertas cerca=%s lejos=%s cruces=%d"),*(FVector(Puertas.Cerca)-P).ToCompactString(),*(FVector(Puertas.Lejos)-P).ToCompactString(),Cruces);
		Verificar(TEXT("vado_cruza"),FMath::Abs(X-(FVector(Puertas.Lejos)-P).X)<120 && X>500,X);
		// La que queda entre la cámara y el jugador se oculta.
		Verificar(TEXT("puertas_antes_de_morir"),Portales()>=1,Portales());
	}
	if(Manda && En(24,31.6f)) { KV->FijarVida(0); KV->Morir(); }
	if(En(25,32.5f)) Verificar(TEXT("muerte_cierra"),Portales()==0,Portales());
	// Encrucijada, ya de vuelta.
	if(En(26,36.f)) { Situar(); Poner(AMonstruoPrueba::StaticClass(),600,true); }
	if(Actua && Entre(37.f,37.15f)) M|=16;
	if(!Actua && En(27,37.6f)) Foto(TEXT("encrucijada"));
	if(Manda && En(28,38.5f)) Verificar(TEXT("encrucijada"),Quitado()>105 && Quitado()<330,Quitado());
	if(!Actua && En(29,38.6f)) Verificar(TEXT("aros_limpios"),Portales()==0,Portales());
	if(En(33,38.7f)) Situar();
	if(Actua && Entre(39.4f,39.55f)) M|=8;
	if(En(30,40.6f))
	{
		Verificar(TEXT("tirones"),MayorSalto<100,MayorSalto);
		UE_LOG(LogTemp,Display,TEXT("VADO_RED_FIN ok=%d casos=%d errores=%d autoridad=%d actua=%d tirones=%d"),!Errores,Casos,Errores,Manda,Actua,Saltos);
	}
	if(!Manda && En(31,41.4f)) GEngine->Exec(GetWorld(),TEXT("quit"));
	if(Actua || Entre(22.4f,27.f)) PC->SetControlRotation(FRotator(Cabeceo,Rumbo,0));
	else PC->SetControlRotation(FRotator(-8,38,0));
	// Un cruce es un salto largo. Lo demás son correcciones que el jugador notaría.
	const FVector Aqui=Cuerpo->GetActorLocation();
	const double Paso=FVector::Dist(Aqui,Antes), Normal=FMath::Max(700.,Cuerpo->GetVelocity().Size())*GetWorld()->GetDeltaSeconds()*1.5+15;
	if(Paso>300 && (Entre(10.2f,12.f) || Entre(22.4f,27.f) || Entre(29.4f,31.2f)))
	{
		if(Hora-Cruzo>.3f) { ++Cruces; Cruzo=Hora; UE_LOG(LogTemp,Display,TEXT("VADO_RED salto=%.0f t=%.2f %s -> %s"),Paso,t,*(Antes-P).ToCompactString(),*(Aqui-P).ToCompactString()); }
		else { MayorSalto=FMath::Max(MayorSalto,Paso); UE_LOG(LogTemp,Display,TEXT("VADO_RED rebote=%.0f t=%.2f %s"),Paso,t,*(Aqui-P).ToCompactString()); }
	}
	else if(Entre(10.2f,12.f) || Entre(18.9f,20.6f) || Entre(22.8f,27.f) || Entre(29.f,31.2f))
	{
		// Una correccion se ve como ida y vuelta en dos cuadros. Cuenta lo que queda desplazado, no el intermedio.
		if(Dudoso>0)
		{
			const double Neto=FVector::Dist(Aqui,Origen);
			if(Neto>Dudoso+Normal)
			{
				++Saltos;
				MayorSalto=FMath::Max(MayorSalto,Neto);
				UE_LOG(LogTemp,Display,TEXT("VADO_RED tiron=%.0f t=%.2f %s -> %s"),Neto,t,*(Origen-P).ToCompactString(),*(Aqui-P).ToCompactString());
			}
			Dudoso=0;
		}
		else if(Paso>Normal) { Dudoso=Normal; Origen=Antes; }
	}
	else Dudoso=0;
	Antes=Aqui;
}
#endif
