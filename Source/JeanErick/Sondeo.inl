// Sondeo de Veta-9. Los pivotes coinciden con Pozo.py y Operaciones.py.
namespace
{
	const FVector BotonVeta(8330,-1717,3751);
	const FVector Geoda(8425,855,-4080);
	const FVector Motor(8860,1230,-1290);
	constexpr float CicloVeta=60.f;
}

void APlanetaMinas::MontarSondeo()
{
	auto Pieza=[this](UStaticMesh* M,FVector Pos,bool Solida)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Raiz);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		C->SetRelativeLocation(Pos);
		if(Solida) C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		return C;
	};
	auto* Barrena=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_Broca.SM_M_Broca"));
	auto* Gema=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_Prisma.SM_M_Prisma"));
	auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Minas/M_Sondeo.M_Sondeo"));
	auto* Corona=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/SM_M_Corona.SM_M_Corona"));
	if(!Barrena || !Gema || !Material || !Corona)
	{
		UE_LOG(LogTemp,Error,TEXT("SONDEO faltan recursos de operaciones"));
		return;
	}
	BrocaMovil=Pieza(Barrena,Motor,true);
	CoronaVeta=Pieza(Corona,Geoda,true);
	CoronaVeta->SetCastShadow(false);
	Azurita=CoronaVeta->CreateDynamicMaterialInstance(0);
	for(int I=0;I<19;++I)
	{
		const float A=I*137.508f;
		const FVector D=FRotator(0,A,0).Vector();
		const float R=I==0?0.f:I<7?233.f:450.f;
		auto* C=Pieza(Gema,Geoda+D*R,false);
		C->SetRelativeRotation(FRotator(I==0?0:I<7?-11:-23,A,0));
		const float H=I==0?1.f:I<7?.81f-.055f*(I%4):.32f+.065f*(I%5);
		C->SetRelativeScale3D(FVector(I==0?1.48:.84,I==0?1.48:.84,H));
		Prismas.Add(C);
		FormaInicial.Add(C->GetRelativeTransform());
	}
	LuzCasco=Luz(Geoda,FLinearColor(.48f,.72f,1.f),0,352);
	LuzGema=Luz(Geoda+FVector(0,-442,680),FLinearColor(.12f,1,.83f),125,2250);
	Luz(Motor+FVector(124,-1160,-543),FLinearColor(.92f,.39f,.12f),180,2460);
	Luz(BotonVeta+FVector(0,48,220),FLinearColor(.23f,.56f,.96f),17,850);
	auto* Cubo=MallaMinas(TEXT("Cube"));
	Pulsador=Lote(TEXT("Arranque"),MallaMinas(TEXT("Cylinder")),FLinearColor(1,.16f,.025f),2,0,.35f,false);
	Cil(Pulsador.M,BotonVeta,80,19);
	Progreso=Lote(TEXT("Secuencia"),Cubo,FLinearColor(.13f,1,.75f),2,0,.38f,false);
	auto* Soporte=Lote(TEXT("Carril"),Cubo,FLinearColor(.018f,.043f,.067f),0,.5f,.4f,false).M;
	for(int I=0;I<30;++I) CajaMinas(Soporte,FVector(8025.5+21*I,-1853,3756),FVector(17,10,16));
	auto* Pantalla=Pieza(MallaMinas(TEXT("Plane")),FVector(8330,-1859,3949),false);
	Pantalla->SetRelativeRotation(FRotator(0,0,90));
	Pantalla->SetRelativeScale3D(FVector(6.4,3.6,1));
	Pantalla->SetCastShadow(false);
	Pantalla->SetMaterial(0,Material);
	auto* RT=NewObject<UTextureRenderTarget2D>(this);
	RT->RenderTargetFormat=ETextureRenderTargetFormat::RTF_RGBA8;
	RT->InitAutoFormat(768,432);
	RT->UpdateResourceImmediate(true);
	if(auto* MID=Pantalla->CreateDynamicMaterialInstance(0)) MID->SetTextureParameterValue(TEXT("Senal"),RT);
	Sensor=NewObject<USceneCaptureComponent2D>(this);
	Sensor->SetupAttachment(Raiz);
	Sensor->TextureTarget=RT;
	Sensor->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
	Sensor->bCaptureEveryFrame=false;
	Sensor->bCaptureOnMovement=false;
	Sensor->bAlwaysPersistRenderingState=true;
	Sensor->FOVAngle=79;
	Sensor->HiddenComponents.Add(Pantalla);
	Sensor->SetRelativeLocation(FVector(10230,-2080,-1700));
	Sensor->SetRelativeRotation((Geoda+FVector(0,0,380)-Sensor->GetRelativeLocation()).Rotation());
	Sensor->RegisterComponent();
	// Reflectores industriales, cada vez más aislados bajo el muelle.
	for(int I=0;I<12;++I)
	{
		const FVector Punto=EnPozo(I+.18,4660,-300*FMath::Max(0,I-1)+167);
		Luz(Punto,I%3==0?FLinearColor(1,.15f,.035f):FLinearColor(.08f,.54f,1),11,612);
	}
	// Destellos en la zona de contacto, reutilizados durante todo el minuto.
	Virutas=Lote(TEXT("ChispasSondeo"),Cubo,FLinearColor(1,.42f,.06f),5,0,.3f,false);
	for(int I=0;I<28;++I) CajaMinas(Virutas.M,Geoda,FVector(6,6,22));
	if(auto* M=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/GaleriasVivas/SM_GV_Esquirla.SM_GV_Esquirla")))
	{
		Astillas=Lote(TEXT("AstillasVeta"),M,FLinearColor(.03f,.49f,1.f),1.25f,.26f,.21f,false);
		for(int I=0;I<88;++I) Astillas.M->AddInstance(FTransform(Geoda));
		Astillas.M->SetVisibility(false);
	}
	if(auto* M=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Minas/GaleriasVivas/SM_GV_Arco.SM_GV_Arco")))
	{
		Descargas=Lote(TEXT("ArcosVeta"),M,FLinearColor(.39f,.055f,1.f),4.2f,0.f,.3f,false);
		for(int I=0;I<9;++I) Descargas.M->AddInstance(FTransform(Geoda));
		Descargas.M->SetVisibility(false);
	}
}

void APlanetaMinas::RearmarSondeo()
{
	if(!BrocaMovil) return;
	SegundosSondeo=-1;
	Garganta->SetVisibility(false);
	CoronaVeta->SetRelativeLocation(Geoda);
	CoronaVeta->SetVisibility(true);
	CoronaVeta->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	for(auto* C:Fragmentos) C->SetVisibility(false);
	GiroSondeo=0;
	Progreso.M->ClearInstances();
	Virutas.M->SetVisibility(false);
	Pulsador.M->SetRelativeLocation(FVector::ZeroVector);
	for(int I=0;I<Prismas.Num();++I)
	{
		Prismas[I]->SetRelativeTransform(FormaInicial[I]);
		Prismas[I]->SetVisibility(true);
	}
	if(ZumbidoTaladro) ZumbidoTaladro->Stop();
	FracturaOida=false;
	if(Astillas.M) Astillas.M->SetVisibility(false);
	if(Descargas.M) Descargas.M->SetVisibility(false);
}

bool APlanetaMinas::UsarTaladro(APawn* P,bool Usar,FString& Ayuda)
{
	if(!P) return false;
	if(SalidaSima(P,Usar,Ayuda)) return true;
	if(!BrocaMovil || FVector::Dist(P->GetActorLocation(),GetActorTransform().TransformPosition(BotonVeta))>233) return false;
	if(auto* K=P->FindComponentByClass<UKitFilo>();!K || K->EstaMuerto()) return false;
	if(Usar && SegundosSondeo<0)
	{
		SegundosSondeo=0;
		Pulsador.M->SetRelativeLocation(FVector(0,0,-12));
		AudioJE::Mundo(this,TEXT("Cabina_Instalar"),GetActorTransform().TransformPosition(BotonVeta));
		IniciarMotor();
		UE_LOG(LogTemp,Display,TEXT("SONDEO inicio %.3f"),GetWorld()->GetTimeSeconds());
	}
	if(SegundosSondeo<0) Ayuda=TEXT("[E] Activar taladro   ·   60 s");
	else if(SegundosSondeo<CicloVeta) Ayuda=JE_FORMATO("Perforando   ·   %02d s","Drilling   ·   %02d s",FMath::CeilToInt(CicloVeta-SegundosSondeo));
	else Ayuda=TEXT("Sima abierta   ·   Salta al pozo");
	return true;
}

void APlanetaMinas::IniciarMotor(float Desde)
{
	if(GetNetMode()==NM_DedicatedServer) return;
	if(!ZumbidoTaladro)
	{
		ZumbidoTaladro=NewObject<UAudioComponent>(this);
		ZumbidoTaladro->SetupAttachment(Raiz);
		ZumbidoTaladro->bAutoActivate=false;
		ZumbidoTaladro->bOverrideAttenuation=true;
		auto& A=ZumbidoTaladro->AttenuationOverrides;
		A.bSpatialize=true;
		A.bAttenuate=true;
		A.AttenuationShapeExtents=FVector(1750,0,0);
		A.FalloffDistance=9400;
		ZumbidoTaladro->RegisterComponent();
	}
	auto* Onda=LoadObject<USoundWave>(nullptr,TEXT("/Game/Audio/Sondeo/Barrena.Barrena"));
	if(!ensure(Onda)) return;
	ZumbidoTaladro->SetRelativeLocation(Motor);
	ZumbidoTaladro->SetSound(Onda);
	ZumbidoTaladro->SetVolumeMultiplier(.43f);
	ZumbidoTaladro->Play(Desde);
	UE_LOG(LogTemp,Display,TEXT("SONDEO audio motor %.2f desde %.2f"),Onda->Duration,Desde);
}

void APlanetaMinas::RomperGeoda()
{
	if(FracturaOida) return;
	FracturaOida=true;
	if(!ZumbidoTaladro) return;
	ZumbidoTaladro->Stop();
	auto* Onda=LoadObject<USoundWave>(nullptr,TEXT("/Game/Audio/Sondeo/Fractura.Fractura"));
	if(!ensure(Onda)) return;
	ZumbidoTaladro->SetRelativeLocation(Geoda+FVector(0,0,490));
	ZumbidoTaladro->SetSound(Onda);
	ZumbidoTaladro->SetVolumeMultiplier(.88f);
	ZumbidoTaladro->Play();
	UE_LOG(LogTemp,Display,TEXT("SONDEO audio fractura %.2f"),Onda->Duration);
}

void APlanetaMinas::ActualizarSondeo(float Dt)
{
	if(!BrocaMovil) return;
	auto* P=UGameplayStatics::GetPlayerPawn(this,0);
	if(!P) return;
	const FVector Local=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
	ActualizarSima(P,Local);
	ActualizarGuia(Local);
	if(GetNetMode()==NM_ListenServer && SegundosSondeo>=61.4f)
		for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
			if(APawn* Otro=It->IsValid()?It->Get()->GetPawn():nullptr; Otro && Otro!=P)
				ActualizarSima(Otro,GetActorTransform().InverseTransformPosition(Otro->GetActorLocation()));
	// Sin luz artificial en la colonia. Entradas graduadas en la esclusa y en
	// el túnel del ferrocarril. Las rutas altas siguen dentro de la mina.
	const float X=float(Local.X), Y=float(Local.Y), Z=float(Local.Z);
	const float Mina=FMath::Abs(Y)>10000 || X>25600 ? 0.f : FMath::SmoothStep(1900.f,3450.f,X);
	const float Tunel=FMath::Abs(Y-2350.f)<580.f && FMath::Abs(Z)<940.f && X>-12800.f
		? FMath::SmoothStep(8900.f,9910.f,-X) : 0.f;
	const float Interior=FMath::Max(Mina,Tunel);
	const float Fondo=FMath::SmoothStep(250.f,3780.f,-Z);
	// La consola del taladro y su pasillo conservan luz de trabajo. No aclarar
	// el anillo superior entero al llegar a la altura de operaciones.
	const float Sala=(1-FMath::SmoothStep(1280.f,1740.f,FMath::Abs(X-8330.f)))
		*(1-FMath::SmoothStep(810.f,1260.f,FMath::Abs(Y+1250.f)))
		*FMath::SmoothStep(3100.f,3600.f,Z);
	const float Penumbra=Interior*(1-.72f*Sala);
	const float Polvo=Penumbra*(.071f+.092f*Fondo);
	if(PolvoVeta) PolvoVeta->SetScalarParameterValue(TEXT("Descenso"),Polvo);
	// Sólo un reflejo tenue para separar la silueta. La luz de exploración
	// corresponde al foco de casco que se compra en la nave.
	const FVector Rebote=P->GetActorRotation().RotateVector(FVector(-94,-72,88));
	LuzCasco->SetRelativeLocation(Local+GetActorTransform().InverseTransformVectorNoScale(Rebote));
	LuzCasco->SetIntensity((30.f+34.f*Fondo)*Penumbra);
	if(AmbienteVeta)
	{
		auto& S=AmbienteVeta->Settings;
		AmbienteVeta->BlendWeight=Penumbra;
		S.AutoExposureBias=-.30f-.08f*Fondo;
		S.SceneColorTint=FLinearColor(.89f,.94f,1.f);
		S.VignetteIntensity=.40f;
		S.ColorSaturation=FVector4(1,1,1,1.f+.06f*Fondo);
	}
	const bool Marcha=SegundosSondeo>=0 && SegundosSondeo<CicloVeta;
	if(Marcha)
	{
		SegundosSondeo=FMath::Min(CicloVeta,SegundosSondeo+Dt);
		if(SegundosSondeo>59.999f) SegundosSondeo=CicloVeta;
		GiroSondeo+=Dt*FMath::SmoothStep(0.f,2.f,SegundosSondeo)*(173+SegundosSondeo*4);
		if(SegundosSondeo>=CicloVeta)
		{
			RomperGeoda();
			UE_LOG(LogTemp,Display,TEXT("SONDEO fractura %.3f"),GetWorld()->GetTimeSeconds());
		}
	}
	else if(SegundosSondeo>=CicloVeta) SegundosSondeo=FMath::Min(63.f,SegundosSondeo+Dt);
	const float T=FMath::Max(0.f,SegundosSondeo);
	// El primer estado replicado puede llegar con la perforacion ya terminada.
	const int LucesActivas=FMath::Min(30,int(T/2));
	while(Progreso.M->GetInstanceCount()<LucesActivas)
		CajaMinas(Progreso.M,FVector(8025.5+21*Progreso.M->GetInstanceCount(),-1846,3756),FVector(17,6,16));
	if(T>=63 && !Prismas.IsEmpty() && Prismas[0]->IsVisible())
		for(const auto& Prisma:Prismas) Prisma->SetVisibility(false);
	const float Fin=FMath::SmoothStep(60.f,62.6f,T);
	const FQuat Eje=FRotator(-13,0,11).Quaternion();
	const float Avance=(119*FMath::SmoothStep(0.f,2.f,T)+391*T/60)*(1-Fin);
	BrocaMovil->SetRelativeLocationAndRotation(Motor+Eje.RotateVector(FVector(0,0,-Avance)),Eje*FRotator(0,GiroSondeo,0).Quaternion());
	const float Pulso=1+.22f*FMath::Sin(Tiempo*2+T*.34f);
	if(Azurita)
	{
		const float Destello=FMath::Max(0.f,1.f-FMath::Abs(T-60.f)*2.f);
		Azurita->SetScalarParameterValue(TEXT("Brillo"),T<60?.52f*Pulso+.006f*T:.19f+Destello*1.8f);
	}
	LuzGema->SetLightColor(FMath::Lerp(FLinearColor(.12f,1,.83f),FLinearColor(.68f,.48f,1),
		FMath::SmoothStep(47.f,60.f,T)*(1-FMath::SmoothStep(60.f,62.f,T))));
	LuzGema->SetIntensity((T>=60?62+6850*(1-FMath::SmoothStep(60.f,60.68f,T)):390*Pulso+T*6+990*FMath::SmoothStep(54.f,60.f,T))*1.f);
	if(Pulsador.Mat) Pulsador.Mat->SetVectorParameterValue(TEXT("EmissiveColor"),T>=60?FLinearColor(.04f,.95f,.68f):FLinearColor(1,.19f,.02f)*Pulso);
	if(T>0 && T<63)
	{
		for(int I=0;I<Prismas.Num();++I)
		{
			FTransform F=FormaInicial[I];
			const float Rotura=FMath::SmoothStep(60.f,60.48f+I*.025f,T);
			const float Caida=FMath::Max(0.f,T-60.f-.014f*I);
			F.AddToTranslation(FRotator(0,137.5*I,0).Vector()*Caida*339+FVector(0,0,-1580*Caida*Caida));
			FVector Tam=F.GetScale3D();
			if(!I) Tam.Z-=.43f*T/60;
			Tam.Z*=1-.33f*Rotura;
			F.SetScale3D(Tam);
			F.ConcatenateRotation(FRotator(-46*Rotura+T*.023f*FMath::Sin(T*25+I),0,0).Quaternion());
			Prismas[I]->SetRelativeTransform(F);
		}
	}
	Virutas.M->SetVisibility(T>1 && T<60.42f);
	if(T>1 && T<60.42f) for(int I=0;I<28;++I)
	{
		const float A=FMath::Frac(T*(1.67f+.024f*I)+I*.312f);
		const FVector D=FRotator(0,I*137.5,0).Vector();
		const FVector Q=Motor+Eje.RotateVector(FVector(0,0,-1970-Avance))+D*(81+485*A)+FVector(0,0,817*A-832*A*A);
		Virutas.M->UpdateInstanceTransform(I,FTransform((D+FVector(0,0,1-2*A)).Rotation(),Q,FVector(.39,.048,.048)*(1-.7*A)),false,I==27,true);
	}
	// Chispas de contacto continuas y una segunda nube de prismas al abrirse el pozo.
	const FVector Punta=Motor+Eje.RotateVector(FVector(0,0,-1970-Avance));
	// La corona original envuelve la punta. La descarga nace sobre el labio visible.
	const FVector Foco=Geoda+FVector(0,0,968)+.25*(Punta-Geoda-FVector(0,0,510));
	if(Astillas.M && T>1 && T<63)
	{
		Astillas.M->SetVisibility(true);
		for(int I=0;I<88;++I)
		{
			const bool Rota=T>=60;
			const float Edad=Rota ? FMath::Max(0.f,T-60.f-.003f*I) : FMath::Frac(T*(.62f+.008f*I)+.3819f*I);
			const FVector D=FRotator(0,137.508*I,0).Vector();
			const float R=Rota ? 200+Edad*(790+125*(I%13)) : 100+Edad*(510+107*(I%7));
			const float SaltoZ=Rota ? Edad*(930+125*(I%9)-1430*Edad) : Edad*(671-1150*Edad);
			const float Tam=Rota ? (.52f+.21f*(I%10))*(1-FMath::SmoothStep(1.45f,2.6f,Edad)) :
				(I<25+int(T*.55f) ? .67f*FMath::Sin(Edad*PI) : 0.f);
			Astillas.M->UpdateInstanceTransform(I,FTransform(FRotator(Edad*361+I*22,I*47,Edad*514),
				Foco+D*R+FVector(0,0,SaltoZ),FVector(Tam)),false,I==87,true);
		}
	}
	else if(Astillas.M && Astillas.M->IsVisible()) Astillas.M->SetVisibility(false);
	if(Descargas.M && T>6 && T<60.72f)
	{
		const float Carga=FMath::SmoothStep(45.f,60.f,T);
		const float Fuerza=(1-FMath::SmoothStep(60.13f,60.72f,T))*(.32f+.68f*Carga);
		Descargas.M->SetVisibility(true);
		for(int I=0;I<9;++I)
		{
			const float Salto=FMath::FloorToFloat(T*6.f+I*.32f);
			const float PulsoRayo=FMath::Max(0.f,FMath::Sin(T*5.7f+I*2.4f));
			const FVector Destino=Geoda+FRotator(0,I*137.5+Salto*13,0).Vector()*(790+87*I+764*Carga)
				+FVector(0,0,661+256*(I%3));
			const FVector V=Destino-Foco;
			const float Grosor=I<2+7*Fuerza ? Fuerza*PulsoRayo : 0.f;
			const FVector Escala=Grosor>.05f ? FVector(V.Size()/100.,17*Grosor,22*Grosor) : FVector::ZeroVector;
			FRotator Rot=V.Rotation(); Rot.Roll=23*Salto+I*81;
			Descargas.M->UpdateInstanceTransform(I,FTransform(Rot,Foco,Escala),false,I==8,true);
		}
	}
	else if(Descargas.M && Descargas.M->IsVisible()) Descargas.M->SetVisibility(false);
	RelojSensor-=Dt;
	if(RelojSensor<=0 && FVector::Dist(Local,BotonVeta)<2410)
	{
		RelojSensor=Marcha || (T>=60 && T<63)?.055f:.16f;
		Sensor->CaptureScene();
	}
}

#if !UE_BUILD_SHIPPING
void APlanetaMinas::ProbarSondeoTardio(bool Aplicar)
{
	if(Aplicar)
	{
		// Primer paquete de un invitado que entra tras caer el ultimo trozo.
		SincronizarMaquinas(FIntVector(0,0,63000));
		return;
	}
	int Visibles=0;
	for(const auto& Prisma:Prismas) if(Prisma->IsVisible()) ++Visibles;
	if(SegundosSondeo<0)
	{
		const bool Ok=Visibles==19 && CoronaVeta->IsVisible() && !Garganta->IsVisible() &&
			CoronaVeta->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics && !Progreso.M->GetInstanceCount();
		UE_LOG(LogTemp,Display,TEXT("TARDIO_QA reinicio visibles=%d ok=%d"),Visibles,Ok);
		return;
	}
	const bool Abierta=Garganta->IsVisible() && !CoronaVeta->IsVisible() &&
		CoronaVeta->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
	UE_LOG(LogTemp,Display,TEXT("TARDIO_QA abierta=%d visibles=%d luces=%d ok=%d"),Abierta,Visibles,
		Progreso.M->GetInstanceCount(),Abierta && !Visibles && Progreso.M->GetInstanceCount()==30);
}
#endif
