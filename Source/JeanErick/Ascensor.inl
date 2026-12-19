// Dimensiones en cm. Coordenadas compartidas con Arte/Minas/Operaciones.py.
namespace
{
	const FVector Muelle(6150,1850,0);
	constexpr double CotasIzado[]={0.,3620.,-4236.066,-6087.605,-7729.884};
}

void APlanetaMinas::MontarAscensor()
{
	auto* Cubo=MallaMinas(TEXT("Cube"));
	auto* Cristal=Lote(TEXT("Mirador"),Cubo,FLinearColor::White,0,0,.1f,true).M;
	if(auto* Vidrio=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_VidrioNave.MI_Nave_VidrioNave")))
		Cristal->SetMaterial(0,Vidrio);
	Cristal->SetCastShadow(false);
	// El borde superior sobresale hacia el pozo. Una sola lámina entre montantes.
	CajaMinas(Cristal,FVector(8330,-276,3920),FVector(2590,9,679),FRotator(0,0,27.45));
	Luz(FVector(8330,-1250,4070),FLinearColor(.38f,.77f,1),66,1660);
	Luz(FVector(6150,1850,470),FLinearColor(1,.48f,.11f),56,1140);
	Luz(FVector(6150,1850,4120),FLinearColor(.35f,1,.89f),72,1300);

	// Base móvil de CharacterMovement. La cabina lleva a los pasajeros y a los objetos apoyados.
	PisoElevador=NewObject<UStaticMeshComponent>(this,TEXT("MetalElevador"));
	PisoElevador->SetupAttachment(Raiz);
	PisoElevador->SetStaticMesh(Cubo);
	PisoElevador->SetMobility(EComponentMobility::Movable);
	PisoElevador->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	PisoElevador->SetRelativeLocation(Muelle-FVector(0,0,28));
	PisoElevador->SetRelativeScale3D(FVector(5.98,5.98,.56f));
	if(auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_PisoNave.MI_Nave_PisoNave")))
		PisoElevador->SetMaterial(0,Metal);
	PisoElevador->RegisterComponent();
	Baranda=Lote(TEXT("JaulaMovil"),Cubo,FLinearColor(.8f,.19f,.028f),0,.65f,.38f,true).M;
	GuiaMovil=Lote(TEXT("BandasMoviles"),Cubo,FLinearColor(.021f,.051f,.081f),0,.61f,.48f,false).M;
	Piloto=Lote(TEXT("PilotoMontacargas"),Cubo,FLinearColor(.14f,1,.88f),2,0,.35f,false).M;
	RejaSur=Lote(TEXT("PuertaPuente"),Cubo,FLinearColor(.89f,.33f,.04f),0,.55f,.41f,true).M;
	Reja=Lote(TEXT("PuertasMontacargas"),Cubo,FLinearColor(.89f,.33f,.04f),0,.55f,.41f,true).M;
	for(auto* L : {Baranda,GuiaMovil,Piloto,Reja,RejaSur}) L->SetRelativeLocation(Muelle);
	for(int S : {-1,1})
	{
		for(int J : {-1,1})
		{
			CajaMinas(Baranda,FVector(S*271,J*271,195),FVector(27,27,390));
			CajaMinas(Piloto,FVector(S*271,J*271,331),FVector(30,30,27));
		}
		if(S>0)
		{
			for(int H : {38,108,379})
			{
				CajaMinas(Baranda,FVector(277,0,H),FVector(20,563,17));
				CajaMinas(Baranda,FVector(0,277,H),FVector(552,20,17));
				CajaMinas(Reja,FVector(-280,0,H),FVector(16,556,16));
				CajaMinas(RejaSur,FVector(0,-280,H),FVector(556,16,16));
			}
		}
		CajaMinas(GuiaMovil,FVector(S*253,0,1),FVector(18,560,2));
		CajaMinas(Piloto,FVector(0,S*243,2),FVector(351,7,3));
		for(int J=-4;J<=4;++J)
			CajaMinas(GuiaMovil,FVector(S*224,J*55,2),FVector(43,18,3),FRotator(0,S*28,0));
	}
	Reja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Reja->SetVisibility(false);
	CajaMinas(GuiaMovil,FVector(201,0,58),FVector(55,95,116));
	CajaMinas(Piloto,FVector(171,0,85),FVector(9,58,32));
	CajaMinas(Baranda,FVector(201,0,58),FVector(52,92,115));
	// Selector inferior a la derecha de la consola.
	CajaMinas(GuiaMovil,FVector(201,155,58),FVector(55,88,116));
	CajaMinas(Piloto,FVector(171,155,81),FVector(9,48,26));
	for(int I=0;I<5;++I)
	{
		auto* G=Lote(*FString::Printf(TEXT("PortonIzado%d"),I),Cubo,FLinearColor(.92f,.29f,.03f),.1f,.5f,.4f,true).M;
		Portones[I]=G;
		const FVector Lugar=I==1?FVector(6150,1525,3620):FVector(5825,1850,CotasIzado[I]);
		for(int H:{50,105}) CajaMinas(G,Lugar+FVector(0,0,H),I==1?FVector(420,11,16):FVector(11,420,16));
		CerrarMuelle(I,I!=0);
		if(I>=2) Luz(FVector(5650,1810,CotasIzado[I]+260),FLinearColor(.23f,.73f,1.f),45,680);
	}
}

void APlanetaMinas::CerrarMuelle(int32 Nivel,bool Cerrar)
{
	Portones[Nivel]->SetVisibility(Cerrar);
	Portones[Nivel]->SetCollisionEnabled(Cerrar?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
}

bool APlanetaMinas::UsarElevador(APawn* P,bool Usar,FString& Ayuda)
{
	if(!PisoElevador || EnMarcha) return false;
	const FVector Pie=GetActorTransform().InverseTransformPosition(P->GetActorLocation())-FVector(0,0,P->GetSimpleCollisionHalfHeight());
	const FVector D=Pie-Muelle;
	const bool Dentro=FMath::Abs(D.X)<221 && FMath::Abs(D.Y)<221 && FMath::Abs(D.Z-AlturaElevador)<26;
	int32 Destino=INDEX_NONE;
	if(Dentro)
	{
		// En el centro se conserva el viaje original. El panel lateral baja.
		const bool Baja=D.Y>90 || PisoDestino==1;
		if(Baja) Destino=PisoDestino==1?0:PisoDestino==0?2:FMath::Min(PisoDestino+1,4);
		else Destino=PisoDestino==0?1:PisoDestino==2?0:PisoDestino-1;
		if(Destino==PisoDestino) Destino=3;
		static const TCHAR* Nombres[]={TEXT("Entrada"),TEXT("Operaciones"),TEXT("Galería I"),TEXT("Galería II"),TEXT("Galería III")};
		Ayuda=FString::Printf(TEXT("[E] %s · %s"),CotasIzado[Destino]>AlturaElevador?TEXT("Subir"):TEXT("Bajar"),Nombres[Destino]);
		if(PisoDestino!=1 && PisoDestino!=4) Ayuda+=D.Y>90?TEXT(" · Centro para subir"):TEXT(" · Panel lateral para bajar");
	}
	else
	{
		for(int I=0;I<5;++I)
		{
			const FVector Boton=I==1?FVector(6315,1410,3620):FVector(I==0?5720:5670,2010,CotasIzado[I]);
			if(I!=PisoDestino && FVector::Dist(Pie,Boton)<215) Destino=I;
		}
		if(Destino==INDEX_NONE) return false;
		Ayuda=TEXT("[E] Llamar ascensor");
	}
	if(Usar && HasAuthority()) IniciarViaje(PisoDestino,Destino);
	return true;
}

void APlanetaMinas::IniciarViaje(int32 Origen,int32 Destino)
{
	PisoOrigen=Origen;
	PisoDestino=Destino;
	EnMarcha=true;
	AvanceElevador=0;
	for(int I=0;I<5;++I) CerrarMuelle(I,true);
	for(auto* R:{Reja,RejaSur})
	{
		R->SetVisibility(true);
		R->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	AudioJE::Mundo(this,TEXT("Cabina_Instalar"),PisoElevador->GetComponentLocation(),.55f);
}

void APlanetaMinas::MoverElevador(float Dt)
{
	if(!EnMarcha) return;
	AvanceElevador=FMath::Min(1.,AvanceElevador+Dt/FMath::Max(4.,FMath::Abs(CotasIzado[PisoDestino]-CotasIzado[PisoOrigen])/452.5));
	const double T=FMath::SmoothStep(0.,1.,AvanceElevador);
	AlturaElevador=FMath::Lerp(CotasIzado[PisoOrigen],CotasIzado[PisoDestino],T);
	const FVector Centro=Muelle+FVector(0,0,AlturaElevador);
	PisoElevador->SetRelativeLocation(Centro-FVector(0,0,28));
	for(auto* L : {Baranda,GuiaMovil,Piloto,Reja,RejaSur}) L->SetRelativeLocation(Centro);
	if(AvanceElevador>=1)
	{
		EnMarcha=false;
		CerrarMuelle(PisoDestino,false);
		auto* Salida=PisoDestino==1?RejaSur:Reja;
		Salida->SetVisibility(false);
		Salida->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		AudioJE::Mundo(this,TEXT("Cabina_Instalar"),PisoElevador->GetComponentLocation(),.38f);
	}
}
