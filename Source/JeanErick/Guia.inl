// Luz que guía: tachas ámbar en los bordes del camino y un haz turquesa sobre la próxima estación de la historia.
// No aclara la mina. Las tachas brillan solas y no suman luces dinámicas.
void APlanetaMinas::MontarGuia()
{
	if(!bPozo || HazGuia || FParse::Param(FCommandLine::Get(),TEXT("GuiaOriginal"))) return;
	// En patrulla el suelo recibe su colisión un instante después de aparecer: se reintenta hasta encontrarlo.
	Tachas=Lote(TEXT("TachasGuia"),MallaMinas(TEXT("Cube")),FLinearColor(1.f,.36f,.035f),7.f,0,.4f,false).M;
	Tachas->SetCastShadow(false);
	ColocarTachas(12);
	if(auto* Luces=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Minas/M_Guia.M_Guia")))
	{
		HazGuia=NewObject<UStaticMeshComponent>(this,TEXT("HazGuia"));
		HazGuia->SetupAttachment(Raiz);
		HazGuia->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		HazGuia->SetMaterial(0,Luces);
		HazGuia->SetRelativeScale3D(FVector(.62,.62,AltoHaz/100.));
		HazGuia->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HazGuia->SetCastShadow(false);
		HazGuia->SetVisibility(false);
		HazGuia->RegisterComponent();
		LuzGuia=Luz(FVector::ZeroVector,FLinearColor(.08f,.95f,.84f),30,900);
		LuzGuia->SetVisibility(false);
	}
}

void APlanetaMinas::ColocarTachas(int32 Intentos)
{
	TArray<TPair<FVector,FVector>> Paso;
	for(double X=2250;X<3900;X+=330) Paso.Emplace(FVector(X,0,0),FVector::ForwardVector);
	for(double I=.7;I<=12.;I+=.28)
	{
		const FVector P=EnPozo(I,4500,-300*FMath::Clamp(I-1.,0.,10.));
		const FVector Q=EnPozo(I+.05,4500,-300*FMath::Clamp(I-.95,0.,10.));
		Paso.Emplace(P,(Q-P).GetSafeNormal());
	}
	for(double X=13100;X<22300;X+=360) Paso.Emplace(FVector(X,0,-3000+FMath::Clamp((14700-X)*.5,-700.,0.)),FVector::ForwardVector);
	const FTransform M=GetActorTransform();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(GuiaVeta),false);
	auto Suelo=[&](const FVector& P,double& Z)
	{
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByChannel(H,M.TransformPosition(P+FVector(0,0,130)),M.TransformPosition(P-FVector(0,0,130)),ECC_Visibility,Q) || H.ImpactNormal.Z<.8) return false;
		Z=M.InverseTransformPosition(H.ImpactPoint).Z;
		return true;
	};
	int32 Puestas=0;
	for(const auto& T:Paso) for(int32 S:{-1,1})
	{
		const FVector Lado=FVector(-T.Value.Y,T.Value.X,0).GetSafeNormal()*S;
		double Z=0,Borde=0,Zb=0;
		if(!Suelo(T.Key,Z)) continue;
		// Avanzar hacia fuera hasta el primer escalón o vacío y quedarse un paso antes.
		for(double D=40;D<=430;D+=26)
		{
			double Zd;
			if(!Suelo(T.Key+Lado*D,Zd) || FMath::Abs(Zd-Z)>16) break;
			Z=Zb=Zd; Borde=D;
		}
		if(Borde<150) continue;
		FVector P=T.Key+Lado*(Borde-62);
		P.Z=Zb+1.8;
		CajaMinas(Tachas,P,FVector(58,13,4),T.Value.Rotation());
		++Puestas;
	}
	if(Puestas<60 && Intentos>0)
	{
		Tachas->ClearInstances();
		FTimerHandle Otra;
		GetWorldTimerManager().SetTimer(Otra,FTimerDelegate::CreateWeakLambda(this,[this,Intentos](){ ColocarTachas(Intentos-1); }),.5f,false);
		return;
	}
	UE_LOG(LogTemp,Display,TEXT("GUIA_VETA tachas=%d haz=%d"),Puestas,HazGuia!=nullptr);
}

/** Pie de la próxima estación o, si está en otro nivel, el mando del ascensor más cercano. */
bool APlanetaMinas::MetaGuia(const FVector& Local,FVector& Meta) const
{
	if(BalizasHistoria.IsEmpty() || Historia>=HistoriaVeta::Fin) return false;
	Meta=HistoriaVeta::Ruta[Historia].Pie;
	if(Local.Z<CotaPaso) return Historia>=5;
	if(Historia>=5)
	{
		if(SegundosSondeo>=0) return false;
		Meta=FVector(BotonVeta.X,BotonVeta.Y,CotasIzado[1]);
	}
	if(FMath::Abs(Meta.Z-Local.Z)<700) return true;
	int32 Nivel=0;
	for(int32 I=1;I<int32(UE_ARRAY_COUNT(CotasIzado));++I)
		if(FMath::Abs(CotasIzado[I]-Local.Z)<FMath::Abs(CotasIzado[Nivel]-Local.Z)) Nivel=I;
	// Desde la espiral se vuelve a la entrada: los muelles de las galerías solo se alcanzan con el ascensor.
	if(FMath::Abs(CotasIzado[Nivel]-Local.Z)>500) Nivel=0;
	Meta=BotonIzado(Nivel);
	return true;
}

void APlanetaMinas::ActualizarGuia(const FVector& Local)
{
	if(!HazGuia) return;
	FVector Meta;
	const bool Hay=MetaGuia(Local,Meta);
	const double D=FVector::Dist2D(Local,Meta);
	const bool Ver=Hay && (D>420 || FMath::Abs(Meta.Z-Local.Z)>400);
	if(Ver!=HazGuia->IsVisible())
	{
		HazGuia->SetVisibility(Ver);
		LuzGuia->SetVisibility(Ver);
	}
	if(!Ver) return;
	HazGuia->SetRelativeLocation(Meta+FVector(0,0,AltoHaz*.5));
	LuzGuia->SetRelativeLocation(Meta+FVector(0,0,190));
}
