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
	LuzCasco=Luz(Geoda,FLinearColor(.29f,.82f,.86f),0,880);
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
	for(int I=0;I<Prismas.Num();++I) Prismas[I]->SetRelativeTransform(FormaInicial[I]);
	if(ZumbidoTaladro) ZumbidoTaladro->Stop();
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
	else if(SegundosSondeo<CicloVeta) Ayuda=FString::Printf(TEXT("Perforando   ·   %02d s"),FMath::CeilToInt(CicloVeta-SegundosSondeo));
	else Ayuda=TEXT("Sima abierta   ·   Salta al pozo");
	return true;
}

void APlanetaMinas::IniciarMotor()
{
	if(!ZumbidoTaladro)
	{
		ZumbidoTaladro=NewObject<UAudioComponent>(this);
		ZumbidoTaladro->SetupAttachment(Raiz);
		ZumbidoTaladro->SetRelativeLocation(BotonVeta);
		ZumbidoTaladro->bAutoActivate=false;
		ZumbidoTaladro->AttenuationSettings=AudioJE::Espacio();
		ZumbidoTaladro->RegisterComponent();
	}
	auto* Onda=NewObject<USoundWaveProcedural>(this);
	Onda->SetSampleRate(16000);
	Onda->NumChannels=1;
	Onda->Duration=CicloVeta;
	ZumbidoTaladro->SetSound(Onda);
	MuestraMotor=0;
	AlimentarMotor();
	ZumbidoTaladro->Play();
}

void APlanetaMinas::AlimentarMotor()
{
	auto* Onda=Cast<USoundWaveProcedural>(ZumbidoTaladro->Sound);
	if(!Onda || Onda->GetAvailableAudioByteCount()>10000) return;
	TArray<int16> PCM;
	PCM.Reserve(8000);
	for(int I=0;I<8000 && MuestraMotor<960000;++I,++MuestraMotor)
	{
		const double T=MuestraMotor/16000.;
		const double F=2*UE_DOUBLE_PI*(44*T+.34*T*T);
		const double Golpe=FMath::Pow(.5+.5*FMath::Sin(F*.073),9.);
		const double Nivel=FMath::Min(1.,T*.55)*FMath::Min(1.,(60-T)*3);
		PCM.Add(int16(Nivel*(2600*FMath::Sin(F)+1350*FMath::Sin(F*2.02)+
			(270+Golpe*1350)*RuidoMotor.FRandRange(-1.f,1.f)+410*FMath::Sin(F*6.03))));
	}
	if(PCM.Num()) Onda->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
}

void APlanetaMinas::ActualizarSondeo(float Dt)
{
	if(!BrocaMovil) return;
	auto* P=UGameplayStatics::GetPlayerPawn(this,0);
	if(!P) return;
	const FVector Local=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
	ActualizarSima(P,Local);
	if(GetNetMode()==NM_ListenServer && SegundosSondeo>=61.4f)
		for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
			if(APawn* Otro=It->IsValid()?It->Get()->GetPawn():nullptr; Otro && Otro!=P)
				ActualizarSima(Otro,GetActorTransform().InverseTransformPosition(Otro->GetActorLocation()));
	const float Interior=FMath::Abs(Local.Y)>10000 || Local.X>25600 ? 0.f : FMath::SmoothStep(1880.f,3640.f,float(Local.X));
	const float Profundidad=Interior*(.26f+.74f*FMath::SmoothStep(400.f,3650.f,float(-Local.Z)));
	// Mantener despejados el exterior y la cabina de control.
	const float Polvo=.205f*Profundidad*(1-FMath::SmoothStep(320.f,2200.f,float(Local.Z)));
	if(PolvoVeta) PolvoVeta->SetScalarParameterValue(TEXT("Descenso"),Polvo);
	LuzCasco->SetRelativeLocation(Local+FVector(0,0,100)+GetActorTransform().InverseTransformVectorNoScale(P->GetActorForwardVector())*130);
	LuzCasco->SetIntensity(89*Profundidad);
	if(AmbienteVeta)
	{
		auto& S=AmbienteVeta->Settings;
		AmbienteVeta->BlendWeight=FMath::SmoothStep(0.f,.145f,Polvo);
		S.AutoExposureBias=.7f-Polvo*.65f;
		S.SceneColorTint=FLinearColor(1-.31f*Polvo,1-.17f*Polvo,1-.06f*Polvo);
		S.VignetteIntensity=.36f+.14f*Profundidad;
		S.ColorSaturation=FVector4(1,1,1,1.1f-.36f*Profundidad);
	}
	const bool Marcha=SegundosSondeo>=0 && SegundosSondeo<CicloVeta;
	if(Marcha)
	{
		SegundosSondeo=FMath::Min(CicloVeta,SegundosSondeo+Dt);
		if(SegundosSondeo>59.999f) SegundosSondeo=CicloVeta;
		GiroSondeo+=Dt*FMath::SmoothStep(0.f,2.f,SegundosSondeo)*(173+SegundosSondeo*4);
		AlimentarMotor();
		while(Progreso.M->GetInstanceCount()<int(SegundosSondeo/2))
			CajaMinas(Progreso.M,FVector(8025.5+21*Progreso.M->GetInstanceCount(),-1846,3756),FVector(17,6,16));
		if(SegundosSondeo>=CicloVeta)
		{
			ZumbidoTaladro->Stop();
			for(const auto& Sitio:{BotonVeta,Geoda})
				AudioJE::Mundo(this,TEXT("Mina_Estallido"),GetActorTransform().TransformPosition(Sitio),.8f);
			UE_LOG(LogTemp,Display,TEXT("SONDEO fractura %.3f"),GetWorld()->GetTimeSeconds());
		}
	}
	else if(SegundosSondeo>=CicloVeta) SegundosSondeo=FMath::Min(63.f,SegundosSondeo+Dt);
	const float T=FMath::Max(0.f,SegundosSondeo);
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
	LuzGema->SetIntensity((T>=60?62+3940*FMath::Max(0.f,1-(T-60)*2):390*Pulso+T*6)*1.f);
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
	RelojSensor-=Dt;
	if(RelojSensor<=0 && FVector::Dist(Local,BotonVeta)<2410)
	{
		RelojSensor=Marcha || (T>=60 && T<63)?.055f:.16f;
		Sensor->CaptureScene();
	}
}
