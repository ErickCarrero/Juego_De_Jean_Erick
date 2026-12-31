// Veta-9. Sima.py usa centímetros y el mismo marco local que el planeta.
namespace
{
	const FVector BocaSima(3600,0,-14900);

	constexpr double CotaPaso=-12000;
	UStaticMesh* PiezaSima(const TCHAR* Nombre)
	{
		const FString Ruta=FString::Printf(TEXT("/Game/Minas/SM_M_%s.SM_M_%s"),Nombre,Nombre);
		return LoadObject<UStaticMesh>(nullptr,*Ruta);
	}
}

void APlanetaMinas::MontarSima()
{
	auto Colocar=[this](const TCHAR* Nombre,FVector Punto,bool Solido)
	{
		auto* C=NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Raiz);
		C->SetRelativeLocation(Punto);
		C->SetStaticMesh(PiezaSima(Nombre));
		if(Solido) C->SetCollisionProfileName(TEXT("BlockAll"));
		else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		return C;
	};
	Garganta=Colocar(TEXT("Fauces"),FVector(8450,0,-4810),false);
	Garganta->SetVisibility(false);
	Garganta->SetCastShadow(false);
	Colocar(TEXT("Cierre"),FVector::ZeroVector,true);
	Colocar(TEXT("UltimaOrden"),FVector::ZeroVector,false);
	Luz(FVector(2030,-420,364),FLinearColor(1,.14f,.045f),31,910);
	Luz(FVector(7710,-1400,3875),FLinearColor(1,.5f,.26f),33,720);
	Luz(FVector(9120,-1340,3950),FLinearColor(.42f,.63f,1),36,790);
	// La navegación y los barridos de combate conservan el volumen original.
	auto* Volumen=Colocar(TEXT("Sima"),BocaSima,true);
	Volumen->SetVisibility(false);
	Volumen->SetHiddenInGame(true);
	Volumen->SetCastShadow(false);
	for(const TCHAR* Nombre : {TEXT("E9Risco"),TEXT("E9Piso"),TEXT("E9Colonia")})
		Colocar(Nombre,BocaSima,false);
	Colocar(TEXT("E9Hilo"),BocaSima,false)->SetCastShadow(false);
	// Dos puestos abandonados. Cada cono sigue el eje de la lente de Blender.
	auto Guardia=[&](FVector Pie,float Yaw)
	{
		const FVector Base=BocaSima+Pie;
		const FRotator Giro(0,Yaw,0);
		auto* Tripode=Colocar(TEXT("Guardia"),Base,false);
		Tripode->SetRelativeRotation(Giro);
		auto* Haz=NewObject<USpotLightComponent>(this);
		Haz->SetupAttachment(Raiz);
		Haz->SetRelativeLocationAndRotation(Base+Giro.RotateVector(FVector(30,0,114)),FRotator(-12,Yaw,0));
		Haz->SetMobility(EComponentMobility::Movable);
		Haz->SetLightColor(FLinearColor(1.f,.43f,.135f));
		Haz->SetIntensityUnits(ELightUnits::Candelas);
		Haz->SetIntensity(580.f);
		Haz->SetAttenuationRadius(1330);
		Haz->SetInnerConeAngle(16);
		Haz->SetOuterConeAngle(38);
		Haz->SetCastShadows(true);
		Haz->RegisterComponent();
		Luz(Base+Giro.RotateVector(FVector(49,0,106)),FLinearColor(1,.41f,.13f),5,278);
	};
	Guardia(FVector(880,1010,1),-145);
	Guardia(FVector(3750,-1020,1),-146);
	for(int S:{-1,1})
	{
		for(int I=0;I<5;++I)
		{
			const FVector Sitio=BocaSima+FVector(265+1980*I,S*1325,456);
			const auto Color=S==1?FLinearColor(.19f,.78f,.86f):FLinearColor(.55f,.31f,.93f);
			Luz(Sitio,Color,I%2 ? 69 : 102,1640);
		}
	}
	for(double X:{-615.,9200.}) Luz(BocaSima+FVector(X,0,290),FLinearColor(.05f,.94f,.82f),62,1380);
	Luz(BocaSima+FVector(7140,0,771),FLinearColor(1,.32f,.17f),183,2630);
	Luz(BocaSima+FVector(8640,0,680),FLinearColor(.35f,.22f,1),175,1870);
	for(int S : {-1,1})
	{
		Luz(BocaSima+FVector(693,365*S,238),FLinearColor(.48f,.18f,.98f),28,741);
		Luz(BocaSima+FVector(5170,748*S,238),FLinearColor(.09f,.93f,.76f),39,888);
	}
	// Grupos de crías inofensivas y murciélagos sin colisión.
	for(int I=0;I<8;++I)
	{
		auto* Madre=Colocar(TEXT("Huso"),BocaSima+FVector(410+670*I,I%2?1340:-1340,2),false);
		Madre->SetRelativeScale3D(FVector(.34));
		Cria.Add(Madre);
		for(int J=0;J<8;++J)
		{
			auto* Pata=Colocar(TEXT("Pata"),BocaSima,false);
			Pata->AttachToComponent(Madre,FAttachmentTransformRules::KeepRelativeTransform);
			Pata->SetRelativeLocation(FVector(18-11*(J%4),J<4?13:-13,27));
			Pata->SetRelativeRotation(FRotator(0,(J<4?1:-1)*(39+(J%4)*34),0));
		}
		auto* Mur=Colocar(TEXT("Murcielago"),BocaSima+FVector(340+836*I,I%2?1260:-1260,620),false);
		Mur->SetRelativeScale3D(FVector(1.55));
		ColoniaAerea.Add(Mur);
		for(int S:{-1,1})
		{
			auto* Ala=Colocar(TEXT("Ala"),BocaSima,false);
			Ala->AttachToComponent(Mur,FAttachmentTransformRules::KeepRelativeTransform);
			Ala->SetRelativeLocation(FVector::ZeroVector);
			Ala->SetRelativeScale3D(FVector(1,S,1));
			AlasSima.Add(Ala);
		}
	}
	for(int I=0;I<24;++I)
	{
		auto* Cascote=Colocar(TEXT("Prisma"),Geoda,false);
		Cascote->SetVisibility(false);
		Cascote->SetCastShadow(false);
		Fragmentos.Add(Cascote);
	}
}

void APlanetaMinas::PoblarSima()
{
	if(bPacifico || bSinNuevos || JugadoresNido>=MaxJugadores) return;
	using ECasta=AAracnidoVeta::ECasta;
	auto Crear=[this](FVector Punto,ECasta Casta)
	{
		const FTransform T(FRotator(0,180,0),GetActorTransform().TransformPosition(BocaSima+Punto+FVector(0,0,32)));
		auto* A=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if(!A) return;
		A->Casta=Casta;
		A->FinishSpawning(T);
		A->EscalarNivel(FMath::Clamp(NivelActual,1,8));
		Aranas.Add(A);
		if(Casta==ECasta::Matriarca) Matriarca=A;
	};
	if(!bNidoPoblado)
	{
		bNidoPoblado=true;
		for(int S:{-1,1})
		{
			Crear(FVector(1950,S*1360,0),ECasta::Huso);
			Crear(FVector(3350,S*1270,0),ECasta::Viuda);
			Crear(FVector(4490,S*1410,0),ECasta::Huso);
		}
		Crear(FVector(7660,0,0),ECasta::Matriarca);
		JugadoresNido=1;
	}
	// Por cada compañero, tres arañas adicionales en los laterales del nido.
	while(JugadoresNido<MaxJugadores)
	{
		++JugadoresNido;
		for(int32 I=0;I<3;++I)
			for(int32 J=0;J<12;++J)
			{
				const double S=AzarFauna.RandRange(0,1)?1.:-1.;
				FVector Pie=BocaSima+FVector(1480+1690*I+AzarFauna.FRandRange(0.f,710.f),S*AzarFauna.FRandRange(585.f,1030.f),0);
				if(!LugarFauna(Pie,63)) continue;
				const FVector W=GetActorTransform().TransformPosition(Pie);
				if(Aranas.ContainsByPredicate([&](const auto& A){return A.IsValid() && FVector::Dist(A->GetActorLocation(),W)<390;})) continue;
				Crear(Pie-BocaSima,I==1?ECasta::Viuda:ECasta::Huso);
				break;
			}
	}
	UE_LOG(LogTemp,Display,TEXT("SIMA poblacion=%d"),Aranas.Num());
}

void APlanetaMinas::ActualizarSima(APawn* P,FVector Local)
{
	if(!CoronaVeta || !P) return;
	const double T=SegundosSondeo-60;
	if(T>=0)
	{
		if(!Garganta->IsVisible()) Garganta->SetVisibility(true);
		if(T>=.18 && CoronaVeta->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
			CoronaVeta->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if(T<3)
		{
			CoronaVeta->SetRelativeLocation(Geoda-FVector(0,0,2950*T*T));
			CoronaVeta->SetVisibility(T<1.55);
			for(int I=0;I<Fragmentos.Num();++I)
			{
				auto* C=Fragmentos[I];
				const double A=I*137.508;
				const double R=559+(I%6)*438;
				const double H=FMath::Max(0.,T-.043*(I%6));
				const double Tam=1.2+.52*(I%5);
				C->SetVisibility(H<2.27);
				C->SetRelativeScale3D(FVector(Tam,Tam,.52*Tam));
				C->SetRelativeLocationAndRotation(Geoda+FRotator(0,A,0).Vector()*(R+H*239)+FVector(0,0,320*H-1670*H*H-350),
					FRotator(23+H*(56+I*5),A+H*31,49*H));
			}
		}
		else if(CoronaVeta->IsVisible() || (Fragmentos.Num() && Fragmentos.Last()->IsVisible()))
		{
			CoronaVeta->SetVisibility(false);
			for(auto* C:Fragmentos) C->SetVisibility(false);
		}
	}
	const bool Dentro=Local.Z<CotaPaso && FMath::Abs(Local.Y)<3000 && Local.X>1800 && Local.X<14300;
	auto* K=P->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto() || !K->Zona || K->Zona()!=UKitFilo::EZona::Veta || !Contiene(P->GetActorLocation())) return;
	// La fauna decorativa se mueve en cada cliente. No depende del combate
	// ni de que el servidor haya terminado la perforación.
	if(Dentro && P->IsLocallyControlled())
	{
		for(int I=0;I<Cria.Num();++I)
		{
			const double F=Tiempo*1.42+I*4.241;
			const FVector N=I<4?FVector(587,(I%2?1:-1)*(292+93*I),0):FVector(1640+(I-4)*890,I%2?1320:-1320,0);
			Cria[I]->SetRelativeLocationAndRotation(BocaSima+N+FVector(155*cos(F),93*sin(F),1.8+.95*sin(13*F)),FVector(-155*sin(F),93*cos(F),0).Rotation());
			const double B=Tiempo*1.34+I*2.126;
			ColoniaAerea[I]->SetRelativeLocationAndRotation(BocaSima+FVector((I<4?134:7150)+965*cos(B),1180*sin(B),529+132*sin(B*3.2)),FVector(-sin(B),cos(B),0).Rotation());
			for(int J=0;J<2;++J) AlasSima[2*I+J]->SetRelativeRotation(FRotator(0,0,(J?1:-1)*51*sin(Tiempo*17+I)));
		}
	}
	if(GetNetMode()==NM_Client) return;
	if(!Dentro && T>=1.4 && Local.Z < -3450 && Local.Z > -8900 && FVector::Dist2D(Local,FVector(8450,0,0))<3740)
	{
		if(P->TeleportTo(GetActorTransform().TransformPosition(BocaSima+FVector(0,GetNetMode()==NM_ListenServer && !P->IsLocallyControlled()?190:0,425)),FRotator::ZeroRotator))
		{
			if(P->GetMovementComponent()) P->GetMovementComponent()->StopMovementImmediately();
			if(P->GetController()) P->GetController()->SetControlRotation(FRotator(-9,0,0));
			AudioJE::Mundo(this,TEXT("Mina_Estallido"),P->GetActorLocation(),.38f);
			UE_LOG(LogTemp,Display,TEXT("SIMA descenso"));
		}
		return;
	}
	if(!Dentro || T<1.4) return;
	PoblarSima();
}

bool APlanetaMinas::SalidaSima(APawn* P,bool Usar,FString& Ayuda)
{
	const FVector L=GetActorTransform().InverseTransformPosition(P->GetActorLocation())-BocaSima;
	if(FMath::Abs(L.Z)>260 || FMath::Abs(L.Y)>235 || (FMath::Abs(L.X+615)>235 && FMath::Abs(L.X-9200)>235)) return false;
	Ayuda=TEXT("[E] Volver al pozo");
	if(Usar && P->TeleportTo(GetActorTransform().TransformPosition(FVector(3950,0,119)),FRotator::ZeroRotator))
	{
		if(P->GetMovementComponent()) P->GetMovementComponent()->StopMovementImmediately();
		if(P->GetController()) P->GetController()->SetControlRotation(FRotator(-12,0,0));
		AudioJE::Mundo(this,TEXT("Cabina_Instalar"),P->GetActorLocation());
		UE_LOG(LogTemp,Display,TEXT("SIMA regreso"));
	}
	return true;
}
