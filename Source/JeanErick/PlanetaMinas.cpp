#include "PlanetaMinas.h"
#include "Sistema/BotinVeta.h"
#include "DificultadJE.h"
#include "IdiomaJE.h"
#include "EfectosFab.h"
#include "Distrito.h"
#include "EspejoJE.h"
#include "Components/SpotLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "EngineUtils.h"
#include "CarretillaJE.h"
#include "AracnidoVeta.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "MuestraVendible.h"
#include "AudioJE.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundClass.h"
#include "UnrealClient.h"
#include "KitFilo.h"
#include "TimerManager.h"
#include "Sistema/EquipoJE.h"
#include "Sistema/PartidaJE.h"
#include "RedVeta.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Sistema/DatosJE.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

#include "NaveExterior.h"
#include "MonstruoPrueba.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// Medidas (locales; Z = 0 es el piso de arriba). +X va hacia lo profundo.
	constexpr float XFondo = -9600.f;       // pared de atras (detras de la nave)
	constexpr float XBajada = 2200.f;       // donde empieza la bajada
	constexpr float XGruta = 3600.f;        // donde empieza la gruta de abajo
	constexpr float XFin = 7450.f;          // pared del fondo de la gruta
	constexpr float YArriba = 2250.f;       // medio ancho de la zona de arriba
	constexpr float YGruta = 2850.f;        // medio ancho de la gruta
	constexpr float ZGruta = -700.f;        // piso de la gruta
	constexpr float ZTecho = 1800.f;
	constexpr float ZTapa = 6250.f;         // cielo estrellado sobre el pozo
	// Pozo de aterrizaje (hueco en el techo sobre la plataforma).
	constexpr float PozoX0 = -7450.f;
	constexpr float PozoX1 = -4550.f;
	constexpr float PozoY = 1350.f;
	const FVector Plataforma(-6000.f, 0.f, 0.f);
	// Las luces de la cueva necesitan mas fuerza que las de cuartos chicos (en candelas, a mucha distancia).
	constexpr float PotenciaLuz = 8.f;
	constexpr float LimiteCaidaPozo = -8650.f;

	const FVector PuestosMonstruosMinas[] = {
		FVector(-1350,450,0), FVector(1150,-490,0), FVector(2350,390,0),
		FVector(-2400,-520,0), FVector(300,800,0), FVector(4850,-380,ZGruta),
		FVector(5600,420,ZGruta), FVector(6700,300,ZGruta), FVector(8800,-390,ZGruta),
		FVector(8030,340,ZGruta),
		FVector(7300.f, -590.f, ZGruta), FVector(8200.f, 445.f, ZGruta), FVector(9680.f, -560.f, ZGruta) };

	// Mismas coordenadas polares que en Arte/Minas/Galerias.py.
	FVector EnPozo(double Tramo,double Radio,double Altura)
	{
		const double A=Tramo*UE_DOUBLE_PI/12.;
		return FVector(8450-Radio*FMath::Cos(A),-Radio*FMath::Sin(A),Altura);
	}

	FVector EnGaleria(int I,double X,double Y,double H)
	{
		const double T=I+.035*12/UE_DOUBLE_PI;
		if(I==10 && X>=1200) { X=660+.45*X; Y*=.8; H*=.8; }
		return EnPozo(T,5270+X,H-300*(I-1))+FRotator(0,15*T-90,0).Vector()*Y;
	}

	UStaticMesh* MallaMinas(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Nombre, Nombre));
	}

	void CajaMinas(UInstancedStaticMeshComponent* L, const FVector& Centro, const FVector& Tam, const FRotator& Giro = FRotator::ZeroRotator)
	{
		L->AddInstance(FTransform(Giro, Centro, Tam / 100.f));
	}

	// Pieza recta entre dos puntos (vigas, rieles, tubos).
	void Trazo(UInstancedStaticMeshComponent* L, const FVector& P, const FVector& Q, float Ancho, float Alto)
	{
		const FVector D = Q - P;
		L->AddInstance(FTransform(D.Rotation(), (P + Q) * 0.5f, FVector(D.Size(), Ancho, Alto) / 100.f));
	}

	// Cilindro de pie (o girado), con su centro en Centro.
	void Cil(UInstancedStaticMeshComponent* L, const FVector& Centro, float Diametro, float Alto, const FRotator& Giro = FRotator::ZeroRotator)
	{
		L->AddInstance(FTransform(Giro, Centro, FVector(Diametro, Diametro, Alto) / 100.f));
	}

	// Cilindro entre dos puntos.
	void CilEntre(UInstancedStaticMeshComponent* L, const FVector& P, const FVector& Q, float Diametro)
	{
		const FVector D = Q - P;
		const FQuat Giro = FQuat::FindBetweenNormals(FVector::UpVector, D.GetSafeNormal());
		L->AddInstance(FTransform(Giro, (P + Q) * 0.5f, FVector(Diametro, Diametro, D.Size()) / 100.f));
	}
}

APlanetaMinas::APlanetaMinas()
{
	PrimaryActorTick.bCanEverTick = true;
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
}

APlanetaMinas::FLote APlanetaMinas::Lote(const TCHAR* Nombre, UStaticMesh* M, const FLinearColor& Color, float Brillo, float Metal, float Rugosidad, bool bColision)
{
	FLote R;
	UInstancedStaticMeshComponent* L = NewObject<UInstancedStaticMeshComponent>(this, Nombre);
	L->SetMobility(EComponentMobility::Movable);
	L->SetupAttachment(Raiz);
	L->SetStaticMesh(M);
	if (bColision)
	{
		L->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCanEverAffectNavigation(false);
	}
	if (Brillo > 0.f)
	{
		L->SetCastShadow(false);
	}
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_Grafito.MI_Nave_Grafito")))
	{
		L->SetMaterial(0, Base);
		if (UMaterialInstanceDynamic* Mid = L->CreateDynamicMaterialInstance(0))
		{
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
			Mid->SetScalarParameterValue(TEXT("Metallic"), Metal);
			Mid->SetScalarParameterValue(TEXT("Roughness"), Rugosidad);
			Mid->SetVectorParameterValue(TEXT("EmissiveColor"), Color);
			Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), Brillo);
			R.Mat = Mid;
		}
	}
	L->RegisterComponent();
	Lotes.Add(L);
	R.M = L;
	return R;
}

UPointLightComponent* APlanetaMinas::Luz(const FVector& Donde, const FLinearColor& Color, float Candelas, float Radio, bool bSombra)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Raiz);
	L->SetRelativeLocation(Donde);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Candelas * PotenciaLuz);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radio);
	L->SetSourceRadius(30.f);
	L->SetCastShadows(bSombra);
	if(bSombra) L->ContactShadowLength=.025f;
	L->RegisterComponent();
	return L;
}

void APlanetaMinas::FijarPacifico(bool Si)
{
	bPacifico=Si;
	int32 Total=0;
	for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
	{
		It->PausarHostilidad(Si);
		++Total;
	}
	UE_LOG(LogTemp,Display,TEXT("PACIFICO activo=%d enemigos=%d"),Si,Total);
}

#include "Turno.inl"

void APlanetaMinas::BeginPlay()
{
	Super::BeginPlay();
	if(FParse::Param(FCommandLine::Get(),TEXT("Pacifico"))) FijarPacifico(true);
	Armar();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;
	// El inserto pertenece a la pista, incluso mientras la lanzadera está en vuelo.
	Distrito::FKit Atraque(this);
	if (bMallas3D && !FParse::Param(FCommandLine::Get(),TEXT("AlisioOriginal")) &&
		Atraque.Preparar({TEXT("ALDarsena")}))
	{
		Atraque.Poner(TEXT("ALDarsena"),Plataforma,180.f);
		Atraque.Montar();
		UE_LOG(LogTemp,Display,TEXT("ALISIO_ATRAQUE"));
	}
	const FTransform T = LugarNave();
	NaveAterrizada = GetWorld()->SpawnActor<ANaveExterior>(ANaveExterior::StaticClass(), T.GetLocation(), T.Rotator(), Params);
	if (NaveAterrizada.IsValid())
	{
		NaveAterrizada->FijarRampa(1.f);
		NaveAterrizada->FijarColision(true);
	}
	// La nave empieza en Puerto Madera: aqui no hay nada aterrizado hasta que viajes.
	MostrarNave(false);

	PrepararExpedicion();
	EfectosFab::Ambientar(this, false);
	// Rachas rasantes confinadas a la explanada exterior de la nave.
	IntensidadArena=FMath::Clamp(EfectosFab::Numero(TEXT("ArenaIntensidad"),.38f),0.f,.75f);
	if (IntensidadArena>0.f && GetNetMode()!=NM_DedicatedServer)
	{
		auto* Plano=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
		auto* Arena=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Minas/M_ArenaRasante.M_ArenaRasante"));
		if (Plano && Arena)
		{
			for(int32 i=0;i<14;++i)
			{
				auto* C=NewObject<UStaticMeshComponent>(this);
				C->SetStaticMesh(Plano);
				C->SetMaterial(0,Arena);
				C->SetMobility(EComponentMobility::Movable);
				C->SetCastShadow(false);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetupAttachment(GetRootComponent());
				C->SetRelativeRotation(FRotator(0,76.f, i%2 ? 62.f : 29.f));
				C->SetRelativeScale3D(FVector(11.f+(i%4)*2.7f,1.65f+.55f*(i%3),1.f));
				C->RegisterComponent();
				C->CreateDynamicMaterialInstance(0);
				RachasArena.Add(C);
			}
		}
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		SetNetAddressable();
		TInlineComponentArray<UPrimitiveComponent*> Piezas(this);
		for(auto* Pieza:Piezas) if(Pieza->IsCollisionEnabled()) Pieza->SetNetAddressable();
		if(Carretilla.IsValid()) Carretilla->SetNetAddressable();
		if(NaveAterrizada.IsValid())
		{
			NaveAterrizada->SetNetAddressable();
			TInlineComponentArray<UPrimitiveComponent*> Rampa(NaveAterrizada.Get());
			// La rampa se registra con la colisión desactivada hasta MostrarNave(true).
			for(auto* Pieza:Rampa) Pieza->SetNetAddressable();
		}
	}
}

bool APlanetaMinas::UsarVagon(APawn* P,bool Usar,FString& Ayuda,TWeakObjectPtr<AMuestraVendible>& Mano)
{
	if(!P || !bPozo || DepositosVeta.Num()!=4) return false;
	const FVector Centros[]={FVector(-6230,2558,145),FVector(5300,183,145),EnGaleria(5,730,172,145),FVector(14100,581,-2855)};
	for(int I=0;I<4;++I)
	{
		const FVector Lugar=GetActorTransform().TransformPosition(Centros[I]);
		if(FVector::DistSquared(P->GetActorLocation(),Lugar)>FMath::Square(225.)) continue;
		auto& Caja=DepositosVeta[I];
		if(Mano.IsValid() && Caja.IsValid()) return false;
		if(!Mano.IsValid() && !Caja.IsValid())
		{
			Ayuda=TEXT("Vagón vacío · trae una muestra");
			return false;
		}
		Ayuda=Mano.IsValid() ? TEXT("[E] Guardar muestra en el vagón") : TEXT("[E] Retirar muestra del vagón");
		if(Usar && HasAuthority())
		{
			if(Mano.IsValid())
			{
				Caja=Mano;
				Caja->Encerrar(Raiz,Lugar);
				Mano.Reset();
				AudioJE::Local(P,TEXT("Objetos_Tomar"),.46f);
			}
			else
			{
				Mano=Caja;
				Caja.Reset();
				Mano->Recoger(P);
			}
		}
		return true;
	}
	return false;
}

void APlanetaMinas::PrepararExpedicion()
{
	for(int I=0;I<Agujas.Num();++I) SeleccionarVia(I,false);
	const FVector Aparcamiento=bPozo?Apartadero():PosicionRampa();
	if(!Carretilla.IsValid())
	{
		FActorSpawnParameters Datos;
		Datos.Owner=this;
		Datos.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Carretilla=GetWorld()->SpawnActor<ACarretillaJE>(Aparcamiento,GiroLlegada(),Datos);
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")) && bPozo)
	{
		if(!EncuentrosListos) ConstruirEncuentros();
		if(GetNetMode()==NM_Client){RearmarSondeo();return;}
		if(Tiempo==0.f)
		{
			FTimerHandle Inicio;
			GetWorldTimerManager().SetTimer(Inicio,this,&APlanetaMinas::PrepararExpedicion,.14f,false);
			return;
		}
	}
	// La física del escenario importado se registra al terminar BeginPlay.
	if(bPozo && !EncuentrosListos && Tiempo==0.f)
	{
		FTimerHandle Inicio;
		GetWorldTimerManager().SetTimer(Inicio,this,&APlanetaMinas::PrepararExpedicion,.14f,false);
		return;
	}
	if(bPozo && !EncuentrosListos) ConstruirEncuentros();
	RearmarSondeo();
	bSinNuevos=false;
	for(auto M:Aranas) if(M.IsValid()) M->Destroy();
	Aranas.Reset();
	bNidoPoblado=false;
	bNahraVencida=false;
	JugadoresNido=0;
	Matriarca.Reset();
	if(Carretilla.IsValid())
	{
		Carretilla->Aparcar(Aparcamiento,GiroLlegada()+FRotator(0,bPozo?-19.44:0,0));
		// Solo se conserva lo que se descargó en el casillero de la nave.
		while(Carretilla->Cantidad()>0)
			if(auto* CargaAnterior=Carretilla->Sacar()) CargaAnterior->Destroy();
	}
	for(auto M : Monstruos) if(M.IsValid()) M->Destroy();
	Monstruos.Reset();
	FActorSpawnParameters Params;
	Params.Owner=this;
	Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// No retirar las muestras que ya se transportaron a la nave.
	for(auto M:DepositosVeta) if(M.IsValid() && M->bEnJaula) M->Destroy();
	DepositosVeta.Reset();
	DepositosVeta.SetNum(4);
	for(auto M : RecursosVeta)
		if(M.IsValid() && !M->EstaCargada() && !M->bEnJaula && M->GetOwner()==this)
			M->Destroy();
	RecursosVeta.Reset();
	auto Recurso=[&](FVector Local,const TCHAR* Nombre,int32 Precio,bool Vivo,bool EnPozoIndustrial=false)
	{
		if(!EnPozoIndustrial && Local.X>=XGruta) Local+=DesfaseGruta();
		if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>(GetActorTransform().TransformPosition(Local),FRotator::ZeroRotator,Params))
		{
			M->Configurar(Nombre,Precio,MallaMinas(TEXT("Cube")),nullptr,FVector(.32,.32,.41),Vivo);
			RecursosVeta.Add(M);
			if(GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
				if(auto* B=GetWorld()->SpawnActor<ACargaPatrulla>()) B->Vincular(M);
		}
	};
	if(bPozo)
	{
		for(int I : {5,8,10})
			Recurso(EnGaleria(I,3640,0,550)+FVector(0,0,85),TEXT("Cristal raro"),70,false,true);
		Recurso(EnPozo(3.5,4110,3705),TEXT("Huevo de bicho"),95,true,true);
		Recurso(EnPozo(2.5,3960,-7943+85),TEXT("Huevo de bicho"),95,true,true);
	}
	#if !UE_BUILD_SHIPPING
	if((FParse::Param(FCommandLine::Get(),TEXT("RedCargaQA")) || FParse::Param(FCommandLine::Get(),TEXT("DisputaQA"))) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		Recurso(FVector(-4130,1570,80),TEXT("Cristal raro"),70,false);
	if(GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("MuestraCofreQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		Recurso(FVector(-4255,81,65),TEXT("Cristal raro"),70,false);
	if(GetNetMode()==NM_ListenServer && Carretilla.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("RedLlenoQA")) &&
		FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		for(int32 I=0; I<ACarretillaJE::Capacidad; ++I)
		{
			const int32 N=RecursosVeta.Num();
			Recurso(FVector(-4130,1570,80),TEXT("Cristal raro"),70,false);
			if(RecursosVeta.Num()>N) Carretilla->Guardar(RecursosVeta.Last().Get());
		}
		Recurso(FVector(-4130,1570,80),TEXT("Chatarra"),40,false);
	}
#endif
	{
		Recurso(FVector(-1800,280,80),TEXT("Brasa de fundidor"),55,true);
		Recurso(FVector(1140,-190,80),TEXT("Brasa de fundidor"),55,true);
	}
	Recurso(FVector(-1950,280,80),TEXT("Hongo brillante"),35,true);
	Recurso(FVector(1000,-190,80),TEXT("Huevo de bicho"),95,true);
	Recurso(FVector(5200,-270,ZGruta+95),TEXT("Hongo brillante"),35,true);
	Recurso(FVector(9330,200,ZGruta+95),TEXT("Cristal raro"),70,false);
	Recurso(FVector(9800,-180,ZGruta+95),TEXT("Cristal raro"),70,false);
	ReiniciarEncuentros();
#if !UE_BUILD_SHIPPING
	++RepartosQA;
#endif
	UE_LOG(LogTemp, Display, TEXT("VETA9 lista en %s lotes=%d luces=%d monstruos=%d"), *GetActorLocation().ToString(), Lotes.Num(),
		LucesEmergencia.Num() + LucesFalla.Num() + LucesBio.Num(), Monstruos.Num());
}

#if !UE_BUILD_SHIPPING
APlanetaMinas::FRecuentoQA APlanetaMinas::RecuentoQA() const
{
	FRecuentoQA R;
	R.Repartos=RepartosQA;
	for(const auto& M:Monstruos) if(M.IsValid()) ++R.Fauna;
	for(const auto& M:RecursosVeta) if(M.IsValid() && !M->bEnJaula && !M->EstaCargada()) ++R.Recursos;
	for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
		if(It->GetOwner()==this){ ++R.FaunaMundo; R.Piezas.Add(*It); }
	for(TActorIterator<AMuestraVendible> It(GetWorld());It;++It)
		if(It->GetOwner()==this && !It->bEnJaula && !It->EstaCargada()){ ++R.RecursosMundo; R.Piezas.Add(*It); }
	R.Cofres=Cofres.Num();
	for(const auto& C:Cofres) if(C.Abierto) ++R.Abiertos;
	return R;
}

void APlanetaMinas::SaquearQA(int32 Bichos)
{
	for(auto M:Monstruos) if(Bichos>0 && M.IsValid()){ M->Destroy(); --Bichos; }
	for(auto M:RecursosVeta) if(M.IsValid() && !M->bEnJaula && !M->EstaCargada()){ M->Destroy(); break; }
	if(!Cofres.IsEmpty()) Cofres[0].Abierto=true;
}
#endif

void APlanetaMinas::Armar()
{
	bMallas3D = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Minas/SM_M_Cueva.SM_M_Cueva")) != nullptr;
	bPozo = bMallas3D && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Minas/SM_M_Pozo.SM_M_Pozo")) != nullptr;
	ArmarCueva();
	ArmarPlataforma();
	ArmarColonia();
	ArmarGruta();
	ArmarLuces();
	if (bMallas3D)
	{
		PonerMallas3D();
		// Lámina baja de la gruta. Los saltos de agua usan solo el brillo y el reflejo de pantalla.
		if(bPozo) AEspejoJE::Crear(this,DesfaseGruta()+FVector(7695,570,-720),FVector2D(7810,5800),2600.f,6500.f,140.f);
	}

	// Ambiente de la cueva: mas oscuro, frio y con vineta (solo adentro de esta caja).
	UBoxComponent* Volumen = NewObject<UBoxComponent>(this, TEXT("VolumenCueva"));
	Volumen->SetupAttachment(Raiz);
	Volumen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Volumen->SetRelativeLocation(FVector((XFondo + XFin) * 0.5f, 0.f, (ZGruta + ZTapa) * 0.5f));
	Volumen->SetBoxExtent(FVector((XFin - XFondo) * 0.5f + 100.f, 4900.f, (ZTapa - ZGruta) * 0.5f + 200.f));
	if (bPozo)
	{
		Volumen->SetRelativeLocation(FVector(7900,0,0));
		Volumen->SetBoxExtent(FVector(17700,10000,9000));
	}
	Volumen->RegisterComponent();
	UPostProcessComponent* Post = NewObject<UPostProcessComponent>(this, TEXT("AmbienteCueva"));
	Post->SetupAttachment(Volumen);
	Post->bUnbound = bPozo;
	Post->BlendWeight = bPozo ? 0.f : 1.f;
	Post->BlendRadius = 300.f;
	Post->Priority = 15.f;
	FPostProcessSettings& S = Post->Settings;
	S.bOverride_AutoExposureBias = true;
	S.AutoExposureBias = 0.6f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.55f;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 1.2f;
	S.bOverride_ColorSaturation = true;
	S.ColorSaturation = FVector4(1.f, 1.f, 1.f, 1.1f);
	S.bOverride_SceneColorTint = true;
	S.SceneColorTint = FLinearColor(0.93f, 0.98f, 1.05f);
	if(bPozo)
	{
		if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Minas/M_Polvo.M_Polvo")))
		{
			PolvoVeta=UMaterialInstanceDynamic::Create(M,this);
			S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f,PolvoVeta));
		}
	}
	Post->RegisterComponent();
	AmbienteVeta=Post;
}

void APlanetaMinas::PonerMallas3D()
{
	// Las figuras simples quedan escondidas y sin choque; las mallas de Blender
	// traen su propio choque (la forma exacta). El cielo forma parte de la colonia.
	for (UInstancedStaticMeshComponent* L : Lotes)
	{
		if (L)
		{
			L->SetVisibility(false);
			L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	struct FPieza { const TCHAR* Nombre; bool bChoque; bool bSombra; };
	const FPieza Lista[] = { { TEXT("Colonia"), true, true }, { TEXT("Explanada"), true, true },
		{ TEXT("Rayos"), false, false }, { TEXT("Cueva"), true, true }, { TEXT("Industria"), true, true },
		{ TEXT("Gruta"), true, true }, { TEXT("Agua"), false, false }, { TEXT("LuzGruta"), false, false }, { TEXT("Brillo"), false, false },
		{ TEXT("Pozo"), true, true }, { TEXT("Carriles"), false, false }, { TEXT("Socavon"), true, true }, { TEXT("Tolvas"), true, true }, { TEXT("Frentes"), true, true }, { TEXT("Vapor"), false, false } };
	for (const FPieza& P : Lista)
	{
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Minas/SM_M_%s.SM_M_%s"), P.Nombre, P.Nombre));
		if (!M)
		{
			UE_LOG(LogTemp, Warning, TEXT("VETA9 falta la malla SM_M_%s"), P.Nombre);
			continue;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Malla%s"), P.Nombre));
		C->SetupAttachment(Raiz);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(M);
		const FName Pieza(P.Nombre);
		if (Pieza == TEXT("Cueva") || Pieza == TEXT("Industria") || Pieza == TEXT("Gruta") || Pieza == TEXT("Brillo") || Pieza == TEXT("Agua") || Pieza == TEXT("LuzGruta"))
		{
			C->SetRelativeLocation(DesfaseGruta());
		}
		if (Pieza == TEXT("Vapor"))
		{
			// Concentrar las capas bajo la última galería transitable.
			C->SetRelativeScale3D(FVector(1,1,.35));
			C->SetRelativeLocation(FVector(0,0,-7070));
		}
		if (P.bChoque)
		{
			C->SetCollisionProfileName(TEXT("BlockAll"));
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCanEverAffectNavigation(false);
		}
		C->SetCastShadow(P.bSombra);
		C->RegisterComponent();
		Piezas3D.Add(C);
	}
	// La tolva original conserva las trazas y el bloqueo. Todas las nuevas piezas son visuales.
	Distrito::FKit Remache(this);
	if(bPozo && !FParse::Param(FCommandLine::Get(),TEXT("RemacheOriginal")) &&
		Remache.Preparar({TEXT("RMTren"),TEXT("RMDeposito"),TEXT("RMTolva"),TEXT("RMVolquete"),
			TEXT("RMPiedra"),TEXT("RMVeta"),TEXT("RMCierre"),TEXT("RMCuna")}))
	{
		for(UStaticMeshComponent* C:Piezas3D)
		{
			if(!C || !C->GetStaticMesh() || C->GetStaticMesh()->GetFName()!=TEXT("SM_M_Tolvas")) continue;
			C->SetVisibility(false);
			C->SetHiddenInGame(true);
			C->SetCastShadow(false);
		}
		auto TolvaRemache=[&Remache](FVector Pos,float Yaw,const TCHAR* CargaVisual)
		{
			Remache.Poner(TEXT("RMTren"),Pos,Yaw);
			const TCHAR* CajaVisual=!CargaVisual?TEXT("RMDeposito"):
				(FCString::Strcmp(CargaVisual,TEXT("RMVeta"))==0?TEXT("RMVolquete"):TEXT("RMTolva"));
			Remache.Poner(CajaVisual,Pos,Yaw);
			if(CargaVisual) Remache.Poner(CargaVisual,Pos,Yaw);
		};
		#include "PosicionesRemache.inl"
		Remache.Montar();
		UE_LOG(LogTemp,Display,TEXT("REMACHE_FIJOS lotes=%d"),Remache.Grupos.Num());
	}
	// Estos revestimientos exceden los volúmenes de juego. Solo la cámara consulta su silueta.
	auto SoloCamara=[](UStaticMeshComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
	};
	// Los tres originales conservan exactamente su colisión y los impactos de proyectil.
	// Si falta una pieza del lote se dibuja todo el escenario anterior.
	struct FRevestimiento { const TCHAR* Modelo; };
	const FRevestimiento Revestimientos[] = {
		{TEXT("Distrito")}, {TEXT("Cantera")},
		{TEXT("Patio")}, {TEXT("Torre")},
		{TEXT("Estria")}, {TEXT("Cubierta")}, {TEXT("Maquina")},
		{TEXT("Sur")}, {TEXT("Norte")}, {TEXT("Retorno")}, {TEXT("Casetas")},
		{TEXT("Bomba")}, {TEXT("Fondo")}, {TEXT("Motor")}, {TEXT("Reserva")}, {TEXT("Ventilacion")}
	};
	TArray<UStaticMesh*> Legado;
	if(bPozo && !FParse::Param(FCommandLine::Get(),TEXT("VetaOriginal")))
	{
		for(const auto& R : Revestimientos)
		{
			auto* Modelo=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Legado/SM_M_V9%s.SM_M_V9%s"),R.Modelo,R.Modelo));
			if(!Modelo)
			{
				UE_LOG(LogTemp,Warning,TEXT("VETA9 falta revestimiento %s, se conserva el original"),R.Modelo);
				Legado.Reset();
				break;
			}
			Legado.Add(Modelo);
		}
	}
	if(!Legado.IsEmpty())
	{
		for(UStaticMeshComponent* C : Piezas3D)
		{
			if(!C || !C->GetStaticMesh()) continue;
			const FName Nombre=C->GetStaticMesh()->GetFName();
			if(Nombre==TEXT("SM_M_Colonia") || Nombre==TEXT("SM_M_Explanada") || Nombre==TEXT("SM_M_Pozo"))
			{
				C->SetVisibility(false);
				C->SetHiddenInGame(true);
				C->SetCastShadow(false);
			}
		}
		for(int32 I=0;I<Legado.Num();++I)
		{
			auto* C=NewObject<UStaticMeshComponent>(this,*FString::Printf(TEXT("Legado%s"),Revestimientos[I].Modelo));
			C->SetupAttachment(Raiz);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Legado[I]);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false);
			// Las abrazaderas y el cableado del pozo quedan dentro de las sombras de la estructura.
			const FName Sector(Revestimientos[I].Modelo);
			SoloCamara(C);
			C->SetCastShadow(Sector!=TEXT("Norte") && Sector!=TEXT("Sur") && Sector!=TEXT("Fondo"));
			C->RegisterComponent();
			Piezas3D.Add(C);
		}
		UE_LOG(LogTemp,Display,TEXT("VETA9 LEGADO piezas=%d"),Legado.Num());
		MontarTurno();
	}
	// Faro. El mobiliario comparte la base de Operaciones.py, sin modificar la colisión,
	// la cámara de sondeo ni la animación de la consola.
	if(!Legado.IsEmpty() && !FParse::Param(FCommandLine::Get(),TEXT("FaroOriginal")))
	{
		const TCHAR* Nombres[]={TEXT("Portico"),TEXT("Retorno"),TEXT("Techo"),TEXT("Baliza"),TEXT("Pasarela"),TEXT("Piso"),TEXT("Bastidores"),TEXT("Eco"),TEXT("Sismica"),TEXT("Resonancia"),TEXT("Vigia"),TEXT("Senales")};
		TArray<UStaticMesh*> Faro;
		for(const TCHAR* Nombre : Nombres)
		{
			auto* Modelo=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Faro/SM_M_FO%s.SM_M_FO%s"),Nombre,Nombre));
			if(!Modelo)
			{
				UE_LOG(LogTemp, Warning, TEXT("VETA9 falta FO%s, se conserva el observatorio original"),Nombre);
				break;
			}
			Faro.Add(Modelo);
		}
		if(Faro.Num()==UE_ARRAY_COUNT(Nombres))
		{
			for(int32 I=0;I<Faro.Num();++I)
			{
				auto* C=NewObject<UStaticMeshComponent>(this,*FString::Printf(TEXT("Faro%s"),Nombres[I]));
				C->SetupAttachment(Raiz);
				C->SetMobility(EComponentMobility::Movable);
				C->SetStaticMesh(Faro[I]);
				C->SetRelativeLocation(FVector(8330,-1250,3620));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetGenerateOverlapEvents(false);
				C->SetCanEverAffectNavigation(false);
				const FName Sector(Nombres[I]);
				if(Sector!=TEXT("Senales") && Sector!=TEXT("Baliza")) SoloCamara(C);
				C->SetCastShadow(Sector!=TEXT("Senales") && Sector!=TEXT("Piso"));
				C->RegisterComponent();
				Piezas3D.Add(C);
			}
			UE_LOG(LogTemp,Display,TEXT("VETA9 FARO piezas=%d"),Faro.Num());
		}
	}

	// Nácar comparte el origen de la gruta y nunca interviene en las consultas físicas.
	// La cueva original conserva la superficie transitable, los proyectiles y el agua.
	if(bPozo && !FParse::Param(FCommandLine::Get(),TEXT("VetaOriginal")) && !FParse::Param(FCommandLine::Get(),TEXT("GrutaOriginal")))
	{
		const TCHAR* Nombres[]={TEXT("Laja"),TEXT("Risco"),TEXT("Sombreros"),TEXT("Leviatan"),TEXT("Costillas"),TEXT("Orquideas"),TEXT("Nido"),TEXT("Geoda"),TEXT("Velo")};
		TArray<UStaticMesh*> Nacar;
		for(const TCHAR* Nombre : Nombres)
		{
			auto* Modelo=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Nacar/SM_M_NC%s.SM_M_NC%s"),Nombre,Nombre));
			if(!Modelo)
			{
				UE_LOG(LogTemp, Warning, TEXT("VETA9 falta NC%s, se conserva la gruta original"),Nombre);
				break;
			}
			Nacar.Add(Modelo);
		}
		if(Nacar.Num()==UE_ARRAY_COUNT(Nombres))
		{
			for(UStaticMeshComponent* C : Piezas3D)
			{
				if(C && C->GetStaticMesh() && C->GetStaticMesh()->GetFName()==TEXT("SM_M_Gruta"))
				{
					C->SetVisibility(false);
					C->SetHiddenInGame(true);
					C->SetCastShadow(false);
					break;
				}
			}
			for(int32 I=0;I<Nacar.Num();++I)
			{
				auto* C=NewObject<UStaticMeshComponent>(this,*FString::Printf(TEXT("Nacar%s"),Nombres[I]));
				C->SetupAttachment(Raiz);
				C->SetMobility(EComponentMobility::Movable);
				C->SetStaticMesh(Nacar[I]);
				C->SetRelativeLocation(DesfaseGruta());
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetGenerateOverlapEvents(false);
				C->SetCanEverAffectNavigation(false);
				const FName Sector(Nombres[I]);
				if(Sector!=TEXT("Orquideas") && Sector!=TEXT("Velo")) SoloCamara(C);
				C->SetCastShadow(Sector!=TEXT("Orquideas") && Sector!=TEXT("Velo"));
				C->RegisterComponent();
				Piezas3D.Add(C);
			}
			// Rebotes sin sombra. Mantener la salida, el cráneo y el salto legibles desde las dos orillas.
			const FVector BaseGruta=DesfaseGruta()+FVector(0,0,ZGruta);
			Luz(BaseGruta+FVector(8580,1130,1180), FLinearColor(1.f,.74f,.56f), 51, 1640);
			Luz(BaseGruta+FVector(10350,-638,704), FLinearColor(.61f,.26f,1.f), 18, 1210);
			Luz(BaseGruta+FVector(6090,1120,503), FLinearColor(.15f,.88f,.92f), 18, 1130);
			Luz(BaseGruta+FVector(4510,-440,580), FLinearColor(.25f,.73f,1.f), 24, 1240);
			UE_LOG(LogTemp,Display,TEXT("VETA9 NACAR piezas=%d"),Nacar.Num());
		}
	}
	if (bPozo)
	{
		MontarAgujas();
		for (UPointLightComponent* Bio : LucesBio) Bio->AddLocalOffset(DesfaseGruta());
		// Luz fría de la grieta y rebotes locales sobre hueso, agua y basalto.
		const FVector D = DesfaseGruta();
		for(const FVector& Centro : {FVector(-11600,2350,370),FVector(-10200,2350,370),FVector(-9160,2350,372),FVector(5360,0,350),FVector(6770,0,350)})
			Luz(Centro,FLinearColor(1,.63f,.33f),22,1030);
		Luz(D + FVector(7370,1150,2490), FLinearColor(.36f,.67f,1.f), 82, 5350, true);
		Luz(D + FVector(5650,-610,460), FLinearColor(1.f,.78f,.59f), 9, 1480, true);
		Luz(D + FVector(9610,720,900), FLinearColor(.67f,.72f,1.f), 13, 1800);
		Luz(D + FVector(8620,-2070,510), FLinearColor(.42f,.20f,1.f), 11, 1520);
		for (FPlataforma& Pl : Plataformas)
		{
			Pl.Origen += DesfaseGruta() + FVector(4000,0,0);
			if (Pl.Pieza) Pl.Pieza->SetRelativeLocation(Pl.Origen);
		}
		// Balizas del camino, luz fría del derrumbe y rebote turquesa del fondo.
		for (int32 i = 0; i <= 12; i+=2)
		{
			const float A = PI * i / 12.f;
			Luz(FVector(8450-4500*FMath::Cos(A),-4500*FMath::Sin(A),330-300*FMath::Clamp(i-1,0,10)),
				FLinearColor(1,.44f,.10f),9,840);
		}
		for(int I : {5,8,10})
		{
			const FLinearColor Tono=I==8 ? FLinearColor(.12f,.9f,1.f) : FLinearColor(1,.52f,.18f);
			Luz(EnGaleria(I,625,0,396),Tono,20,910);
			Luz(EnGaleria(I,2120,0,1020),FLinearColor(.44f,.74f,1),20,1450);
			Luz(EnGaleria(I,3580,0,1070),Tono,14,1190);
		}
		for(int I : {3,7})
		{
			const bool Sube=I==3;
			const int H=-300*(I-1);
			Luz(EnPozo(I+.15,3600,H+260),Sube ? FLinearColor(1,.54f,.16f) : FLinearColor(.08f,.97f,1),23,1150);

		}
		// Luces de faena sobre los extremos de los anillos.
		for(int Nivel : {1740,3620})
		{
			Luz(EnPozo(2.91,4890,Nivel+316),FLinearColor(1,.49f,.19f),64,1090);
			Luz(EnPozo(19.11,4890,Nivel+347),FLinearColor(1,.59f,.31f),76,1120);
		}
		for(int N : {0,2}) for(int I : {3,5})
		{
			const double Z=-3980-1880*N+300*FMath::Sin(I*UE_DOUBLE_PI/8+N);
			Luz(EnPozo(I,4690-110*N,Z+264),FLinearColor(.31f,.76f,1.f),42,885);
		}
		Luz(FVector(6400,-1200,3000),FLinearColor(.46f,.76f,1),212,9500,true);
		Luz(FVector(8450,0,-5100),FLinearColor(.03f,.92f,.82f),143,7100);
		Luz(FVector(6410,2400,800),FLinearColor(1,.53f,.22f),20,2470);
		Luz(FVector(3100,580,480),FLinearColor(1,.46f,.17f),38,1650);
		Luz(FVector(13900,0,-2500),FLinearColor(.29f,.72f,1),48,1800);
	}
	if (UStaticMesh* Losa = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Minas/SM_M_Losa.SM_M_Losa")))
	{
		for (FPlataforma& Pl : Plataformas)
		{
			if (Pl.Pieza)
			{
				Pl.Pieza->SetStaticMesh(Losa);
				Pl.Pieza->SetRelativeScale3D(FVector::OneVector);
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("VETA9 mallas 3D puestas: %d"), Piezas3D.Num());
}

void APlanetaMinas::ArmarCueva()
{
	UStaticMesh* Cubo = MallaMinas(TEXT("Cube"));
	UStaticMesh* Cono = MallaMinas(TEXT("Cone"));
	FRandomStream Azar(909);

	const FLinearColor ColorRoca(.045f, .038f, .036f);
	FLote Roca = Lote(TEXT("Roca"), Cubo, ColorRoca, 0.f, 0.f, .92f, true);
	FLote RocaOscura = Lote(TEXT("RocaOscura"), Cubo, FLinearColor(.035f, .03f, .03f), 0.f, 0.f, .95f, true);
	FLote PisoArriba = Lote(TEXT("PisoArriba"), Cubo, FLinearColor(.045f, .038f, .034f), 0.f, 0.f, .9f, true);
	FLote PisoGruta = Lote(TEXT("PisoGruta"), Cubo, FLinearColor(.03f, .045f, .05f), 0.f, 0.f, .85f, true);
	FLote Picos = Lote(TEXT("Estalactitas"), Cono, ColorRoca, 0.f, 0.f, .92f, false);
	FLote Cielo = Lote(TEXT("CieloPozo"), Cubo, FLinearColor::Black, 0.f, 0.f, 1.f, false);
	if (UMaterialInterface* Espacio = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_Espacio.MI_Nave_Espacio")))
	{
		Cielo.M->SetMaterial(0, Espacio);
	}
	Cielo.M->SetCastShadow(true);

	// ---------- Pisos ----------
	CajaMinas(PisoArriba.M, FVector((XFondo + XBajada) * 0.5f, 0.f, -50.f), FVector(XBajada - XFondo + 20.f, YArriba * 2.f + 40.f, 100.f));
	{
		// Bajada: rampa que lleva de la zona de arriba a la gruta.
		const FVector P(XBajada, 0.f, 0.f);
		const FVector Q(XGruta, 0.f, ZGruta);
		const FVector D = Q - P;
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(D.Z, D.X));
		const FVector Normal = FRotator(Pitch, 0.f, 0.f).Quaternion().GetUpVector();
		CajaMinas(PisoArriba.M, (P + Q) * 0.5f - Normal * 50.f, FVector(D.Size() + 60.f, YArriba * 2.f + 40.f, 100.f), FRotator(Pitch, 0.f, 0.f));
	}
	CajaMinas(PisoGruta.M, FVector((XGruta + XFin) * 0.5f, 0.f, ZGruta - 50.f), FVector(XFin - XGruta + 40.f, YGruta * 2.f + 40.f, 100.f));

	// ---------- Paredes ----------
	const float AltoPared = ZTecho - ZGruta + 300.f;
	const float ZPared = (ZTecho + ZGruta) * 0.5f;
	for (float S : { -1.f, 1.f })
	{
		CajaMinas(Roca.M, FVector((XFondo + XGruta) * 0.5f, S * (YArriba + 60.f), ZPared), FVector(XGruta - XFondo, 120.f, AltoPared));
		CajaMinas(Roca.M, FVector((XGruta + XFin) * 0.5f, S * (YGruta + 60.f), ZPared), FVector(XFin - XGruta + 120.f, 120.f, AltoPared));
		CajaMinas(Roca.M, FVector(XGruta, S * (YArriba + YGruta) * 0.5f, ZPared), FVector(120.f, YGruta - YArriba + 120.f, AltoPared));
	}
	CajaMinas(Roca.M, FVector(XFondo - 60.f, 0.f, ZPared), FVector(120.f, YArriba * 2.f + 240.f, AltoPared));
	CajaMinas(Roca.M, FVector(XFin + 60.f, 0.f, ZPared), FVector(120.f, YGruta * 2.f + 240.f, AltoPared));

	// ---------- Techo, con el hueco del pozo sobre la plataforma ----------
	const float ZT = ZTecho + 60.f;
	CajaMinas(Roca.M, FVector((PozoX1 + XFin) * 0.5f + 60.f, 0.f, ZT), FVector(XFin - PozoX1 + 120.f, YGruta * 2.f + 240.f, 120.f));
	for (float S : { -1.f, 1.f })
	{
		CajaMinas(Roca.M, FVector((XFondo + PozoX1) * 0.5f, S * (PozoY + YArriba + 120.f) * 0.5f, ZT), FVector(PozoX1 - XFondo + 120.f, YArriba - PozoY + 120.f, 120.f));
	}
	CajaMinas(Roca.M, FVector((XFondo + PozoX0) * 0.5f, 0.f, ZT), FVector(PozoX0 - XFondo + 120.f, PozoY * 2.f, 120.f));
	// Paredes del pozo hasta el cielo.
	const float AltoPozo = ZTapa - ZTecho;
	const float ZPozo = (ZTapa + ZTecho) * 0.5f;
	for (float S : { -1.f, 1.f })
	{
		CajaMinas(RocaOscura.M, FVector((PozoX0 + PozoX1) * 0.5f, S * (PozoY + 60.f), ZPozo), FVector(PozoX1 - PozoX0 + 240.f, 120.f, AltoPozo));
	}
	CajaMinas(RocaOscura.M, FVector(PozoX0 - 60.f, 0.f, ZPozo), FVector(120.f, PozoY * 2.f, AltoPozo));
	CajaMinas(RocaOscura.M, FVector(PozoX1 + 60.f, 0.f, ZPozo), FVector(120.f, PozoY * 2.f, AltoPozo));
	CajaMinas(Cielo.M, FVector((PozoX0 + PozoX1) * 0.5f, 0.f, ZTapa + 40.f), FVector(PozoX1 - PozoX0 + 300.f, PozoY * 2.f + 300.f, 80.f));
	// Salientes de roca en las paredes del pozo (para que no se vea liso al bajar).
	for (int32 i = 0; i < 40; ++i)
	{
		const float Z = Azar.FRandRange(ZTecho + 200.f, ZTapa - 300.f);
		const int32 Lado = Azar.RandRange(0, 3);
		FVector P;
		if (Lado < 2)
		{
			P = FVector(Azar.FRandRange(PozoX0, PozoX1), (Lado == 0 ? -1.f : 1.f) * PozoY, Z);
		}
		else
		{
			P = FVector(Lado == 2 ? PozoX0 : PozoX1, Azar.FRandRange(-PozoY, PozoY), Z);
		}
		CajaMinas(RocaOscura.M, P, FVector(Azar.FRandRange(200.f, 500.f), Azar.FRandRange(120.f, 260.f), Azar.FRandRange(150.f, 400.f)),
			FRotator(Azar.FRandRange(-25.f, 25.f), Azar.FRandRange(0.f, 360.f), Azar.FRandRange(-25.f, 25.f)));
	}

	// ---------- Rocas al pie de las paredes (formas de bloque, estilo facetado) ----------
	auto Penas = [&](float X0, float X1, float Y, float Z, int32 N)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const float X = FMath::Lerp(X0, X1, (i + Azar.FRandRange(0.f, 1.f)) / N);
			const float T = Azar.FRandRange(180.f, 520.f);
			CajaMinas(Roca.M, FVector(X, Y - FMath::Sign(Y) * Azar.FRandRange(0.f, 120.f), Z + T * 0.25f),
				FVector(T * Azar.FRandRange(.8f, 1.6f), T, T * Azar.FRandRange(.6f, 1.3f)),
				FRotator(Azar.FRandRange(-20.f, 20.f), Azar.FRandRange(0.f, 360.f), Azar.FRandRange(-20.f, 20.f)));
		}
	};
	for (float S : { -1.f, 1.f })
	{
		Penas(XFondo, XBajada, S * YArriba, 0.f, 10);
		Penas(XGruta, XFin, S * YGruta, ZGruta, 9);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		CajaMinas(Roca.M, FVector(XFin - Azar.FRandRange(0.f, 150.f), Azar.FRandRange(-YGruta, YGruta), ZGruta + 80.f),
			FVector(Azar.FRandRange(300.f, 600.f), Azar.FRandRange(300.f, 700.f), Azar.FRandRange(200.f, 700.f)), FRotator(0.f, Azar.FRandRange(0.f, 90.f), Azar.FRandRange(-15.f, 15.f)));
	}
	// Rocas sueltas en el medio para cubrirse.
	for (const FVector& P : { FVector(400.f, -1300.f, 0.f), FVector(2000.f, 1500.f, 0.f), FVector(-300.f, -1800.f, 0.f),
		FVector(4300.f, 1900.f, ZGruta), FVector(6100.f, -1700.f, ZGruta), FVector(5000.f, 300.f, ZGruta) })
	{
		const float T = Azar.FRandRange(220.f, 380.f);
		CajaMinas(Roca.M, P + FVector(0.f, 0.f, T * 0.3f), FVector(T * 1.3f, T, T), FRotator(Azar.FRandRange(-15.f, 15.f), Azar.FRandRange(0.f, 360.f), Azar.FRandRange(-15.f, 15.f)));
	}

	// ---------- Estalactitas (techo) y estalagmitas (piso) ----------
	for (int32 i = 0; i < 70; ++i)
	{
		const float X = Azar.FRandRange(XFondo + 100.f, XFin - 100.f);
		const float YMax = X < XGruta ? YArriba : YGruta;
		const float Y = Azar.FRandRange(-YMax + 100.f, YMax - 100.f);
		if (X > PozoX0 - 100.f && X < PozoX1 + 100.f && FMath::Abs(Y) < PozoY + 100.f)
		{
			continue;
		}
		const float Largo = Azar.FRandRange(150.f, X > XGruta ? 700.f : 450.f);
		const float Ancho = Largo * Azar.FRandRange(.25f, .45f);
		Picos.M->AddInstance(FTransform(FRotator(180.f, Azar.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, ZTecho - Largo * 0.5f + 10.f), FVector(Ancho, Ancho, Largo) / 100.f));
	}
	for (int32 i = 0; i < 26; ++i)
	{
		const bool bGruta = i % 2 == 0;
		const float X = bGruta ? Azar.FRandRange(XGruta + 200.f, XFin - 200.f) : Azar.FRandRange(XFondo + 200.f, XBajada);
		const float YMax = (bGruta ? YGruta : YArriba) - 150.f;
		const float Y = FMath::Sign(Azar.FRandRange(-1.f, 1.f)) * Azar.FRandRange(YMax * 0.55f, YMax);
		const float Largo = Azar.FRandRange(120.f, 380.f);
		const float Ancho = Largo * .4f;
		Picos.M->AddInstance(FTransform(FRotator(0.f, Azar.FRandRange(0.f, 360.f), 0.f), FVector(X, Y, (bGruta ? ZGruta : 0.f) + Largo * 0.5f - 10.f), FVector(Ancho, Ancho, Largo) / 100.f));
	}
}

void APlanetaMinas::ArmarPlataforma()
{
	UStaticMesh* Cubo = MallaMinas(TEXT("Cube"));
	UStaticMesh* CilM = MallaMinas(TEXT("Cylinder"));
	FLote Losa = Lote(TEXT("Plataforma"), CilM, FLinearColor(.05f, .055f, .06f), 0.f, .7f, .5f, true);
	FLote Ambar = Lote(TEXT("Ambar"), Cubo, FLinearColor(1.f, .42f, .06f), 1.6f, 0.f, .5f, false);
	FLote Negro = Lote(TEXT("RayasNegras"), Cubo, FLinearColor(.02f, .02f, .02f), 0.f, 0.f, .7f, false);
	FLote Torre = Lote(TEXT("TorresLuz"), Cubo, FLinearColor(.16f, .15f, .13f), 0.f, .8f, .45f, true);
	FLote Foco = Lote(TEXT("Focos"), Cubo, FLinearColor(1.f, .9f, .7f), 6.f, 0.f, .4f, false);

	// Losa redonda con anillo de advertencia (rayas ambar y negras).
	Cil(Losa.M, Plataforma + FVector(0.f, 0.f, 6.f), 3000.f, 12.f);
	for (int32 i = 0; i < 48; ++i)
	{
		const float A = i * 2.f * PI / 48.f;
		const FVector P = Plataforma + FVector(1420.f * FMath::Cos(A), 1420.f * FMath::Sin(A), 13.f);
		CajaMinas(i % 2 ? Ambar.M : Negro.M, P, FVector(70.f, 186.f, 2.f), FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f + 25.f, 0.f));
	}
	// Marca de aterrizaje en el centro.
	for (float G : { 0.f, 90.f })
	{
		CajaMinas(Ambar.M, Plataforma + FVector(0.f, 0.f, 13.f), FVector(900.f, 50.f, 2.f), FRotator(0.f, G + 45.f, 0.f));
	}
	// Cuatro torres de luz alrededor (focos que alumbran la nave).
	for (const FVector& D : { FVector(1300.f, 1250.f, 0.f), FVector(1300.f, -1250.f, 0.f), FVector(-1300.f, 1250.f, 0.f), FVector(-1300.f, -1250.f, 0.f) })
	{
		const FVector B = Plataforma + D * FVector(1.f, 1.f, 0.f) * 1.15f;
		CajaMinas(Torre.M, B + FVector(0.f, 0.f, 350.f), FVector(40.f, 40.f, 700.f));
		CajaMinas(Torre.M, B + FVector(0.f, 0.f, 20.f), FVector(140.f, 140.f, 40.f));
		Trazo(Torre.M, B + FVector(0.f, 0.f, 40.f), B + FVector(0.f, 0.f, 500.f) + D.GetSafeNormal() * 0.f + FVector(-FMath::Sign(D.X) * 80.f, 0.f, 0.f), 14.f, 14.f);
		const FVector Cabeza = B + FVector(0.f, 0.f, 720.f);
		CajaMinas(Torre.M, Cabeza, FVector(120.f, 60.f, 50.f), (Plataforma - B).Rotation() + FRotator(-25.f, 0.f, 0.f));
		CajaMinas(Foco.M, Cabeza + (Plataforma - B).GetSafeNormal() * 32.f, FVector(10.f, 50.f, 36.f), (Plataforma - B).Rotation() + FRotator(-25.f, 0.f, 0.f));
	}
}

void APlanetaMinas::ArmarColonia()
{
	UStaticMesh* Cubo = MallaMinas(TEXT("Cube"));
	UStaticMesh* CilM = MallaMinas(TEXT("Cylinder"));
	UStaticMesh* Cono = MallaMinas(TEXT("Cone"));
	FRandomStream Azar(1977);

	const FLinearColor Oxido(.22f, .085f, .035f);
	FLote Maquina = Lote(TEXT("Maquina"), Cubo, FLinearColor(.55f, .36f, .05f), 0.f, .6f, .55f, true);    // amarillo minero gastado
	FLote MaquinaCil = Lote(TEXT("MaquinaCil"), CilM, FLinearColor(.55f, .36f, .05f), 0.f, .6f, .55f, true);
	FLote Acero = Lote(TEXT("Acero"), Cubo, FLinearColor(.12f, .12f, .13f), 0.f, .85f, .5f, true);
	FLote AceroCil = Lote(TEXT("AceroCil"), CilM, FLinearColor(.12f, .12f, .13f), 0.f, .85f, .5f, false);
	FLote Herrumbre = Lote(TEXT("Herrumbre"), Cubo, Oxido, 0.f, .5f, .8f, true);
	FLote HerrumbreCil = Lote(TEXT("HerrumbreCil"), CilM, Oxido, 0.f, .5f, .8f, false);
	FLote Broca = Lote(TEXT("Broca"), Cono, FLinearColor(.25f, .25f, .27f), 0.f, .9f, .35f, false);
	FLote Lona = Lote(TEXT("Lona"), Cubo, FLinearColor(.5f, .2f, .05f), 0.f, 0.f, .9f, false);
	FLote LonaAzul = Lote(TEXT("LonaAzul"), Cubo, FLinearColor(.05f, .14f, .3f), 0.f, 0.f, .9f, false);
	FLote Madera = Lote(TEXT("MaderaCajas"), Cubo, FLinearColor(.2f, .11f, .05f), 0.f, 0.f, .85f, true);
	FLote Emergencia = Lote(TEXT("LamparasEmergencia"), Cubo, FLinearColor(1.f, .05f, .02f), 6.f, 0.f, .4f, false);
	MatEmergencia = Emergencia.Mat;
	FLote Pantallas = Lote(TEXT("Pantallas"), Cubo, FLinearColor(.2f, 1.f, .4f), 1.5f, 0.f, .4f, false);
	MatsLatido.Add(Pantallas.Mat);

	// ---------- Taladro de excavacion gigante, hundido en la pared izquierda ----------
	{
		const FVector B(1000.f, -1500.f, 0.f);
		// Orugas.
		for (float S : { -1.f, 1.f })
		{
			CajaMinas(Acero.M, B + FVector(S * 330.f, 0.f, 90.f), FVector(180.f, 700.f, 180.f));
			for (int32 k = -2; k <= 2; ++k)
			{
				Cil(AceroCil.M, B + FVector(S * 330.f, k * 140.f, 90.f), 150.f, 190.f, FRotator(0.f, 0.f, 90.f));
			}
		}
		CajaMinas(Maquina.M, B + FVector(0.f, 0.f, 330.f), FVector(760.f, 640.f, 300.f));
		CajaMinas(Maquina.M, B + FVector(0.f, 180.f, 560.f), FVector(420.f, 260.f, 200.f));       // cabina
		CajaMinas(Acero.M, B + FVector(0.f, 312.f, 575.f), FVector(360.f, 8.f, 120.f));            // vidrio roto (oscuro)
		CajaMinas(Herrumbre.M, B + FVector(-250.f, 0.f, 520.f), FVector(160.f, 400.f, 120.f));
		// Brazo y broca contra la pared.
		MaquinaCil.M->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), B + FVector(0.f, -520.f, 380.f), FVector(2.6f, 2.6f, 4.8f)));
		HerrumbreCil.M->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), B + FVector(0.f, -760.f, 380.f), FVector(3.0f, 3.0f, .4f)));
		Broca.M->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), B + FVector(0.f, -960.f, 380.f), FVector(2.6f, 2.6f, 4.2f)));
		// Cartel de peligro.
		CajaMinas(Maquina.M, B + FVector(0.f, 330.f, 360.f), FVector(300.f, 6.f, 110.f));
	}

	// ---------- Rieles y vagonetas ----------
	{
		const float Y = 650.f;
		for (float S : { -1.f, 1.f })
		{
			Trazo(Acero.M, FVector(-100.f, Y + S * 70.f, 8.f), FVector(XBajada + 40.f, Y + S * 70.f, 8.f), 10.f, 14.f);
		}
		for (float X = -80.f; X < XBajada; X += 90.f)
		{
			CajaMinas(Madera.M, FVector(X, Y, 3.f), FVector(26.f, 200.f, 8.f));
		}
		// Rieles que siguen por la bajada (torcidos).
		const FVector P(XBajada, Y, 8.f);
		const FVector Q(XGruta - 200.f, Y + 200.f, ZGruta + 108.f);
		for (float S : { -1.f, 1.f })
		{
			Trazo(Acero.M, P + FVector(0.f, S * 70.f, 0.f), Q + FVector(0.f, S * 70.f, 0.f), 10.f, 14.f);
		}
		auto Vagoneta = [&](const FVector& Donde, const FRotator& Giro)
		{
			const FTransform T(Giro, Donde);
			auto En = [&T](const FVector& L) { return T.TransformPosition(L); };
			CajaMinas(Herrumbre.M, En(FVector(0.f, 0.f, 120.f)), FVector(260.f, 170.f, 20.f), Giro);
			CajaMinas(Herrumbre.M, En(FVector(-125.f, 0.f, 175.f)), FVector(14.f, 170.f, 110.f), Giro);
			CajaMinas(Herrumbre.M, En(FVector(125.f, 0.f, 175.f)), FVector(14.f, 170.f, 110.f), Giro);
			CajaMinas(Herrumbre.M, En(FVector(0.f, 80.f, 175.f)), FVector(260.f, 14.f, 110.f), Giro);
			CajaMinas(Herrumbre.M, En(FVector(0.f, -80.f, 175.f)), FVector(260.f, 14.f, 110.f), Giro);
			for (float SX : { -1.f, 1.f })
			{
				for (float SY : { -1.f, 1.f })
				{
					AceroCil.M->AddInstance(FTransform(Giro.Quaternion() * FRotator(0.f, 0.f, 90.f).Quaternion(), En(FVector(SX * 85.f, SY * 72.f, 55.f)), FVector(.8f, .8f, .14f)));
				}
			}
			// Mineral adentro.
			CajaMinas(Herrumbre.M, En(FVector(0.f, 0.f, 200.f)), FVector(200.f, 120.f, 70.f), Giro + FRotator(4.f, 0.f, 3.f));
		};
		Vagoneta(FVector(300.f, Y, 10.f), FRotator::ZeroRotator);
		Vagoneta(FVector(1500.f, Y + 300.f, 40.f), FRotator(0.f, 25.f, 80.f));     // volcada
	}

	// ---------- Ascensor roto (torre hasta el techo y la jaula caida) ----------
	{
		const FVector B(1700.f, 1700.f, 0.f);
		for (float SX : { -1.f, 1.f })
		{
			for (float SY : { -1.f, 1.f })
			{
				CajaMinas(Acero.M, B + FVector(SX * 200.f, SY * 200.f, ZTecho * 0.5f), FVector(30.f, 30.f, ZTecho));
			}
		}
		for (float Z = 300.f; Z < ZTecho; Z += 300.f)
		{
			for (float S : { -1.f, 1.f })
			{
				Trazo(Acero.M, B + FVector(-200.f, S * 200.f, Z - 300.f), B + FVector(200.f, S * 200.f, Z), 12.f, 12.f);
				Trazo(Acero.M, B + FVector(S * 200.f, -200.f, Z), B + FVector(S * 200.f, 200.f, Z - 300.f), 12.f, 12.f);
			}
		}
		// Jaula caida e inclinada.
		const FVector J = B + FVector(-450.f, -200.f, 150.f);
		const FRotator G(18.f, 30.f, -12.f);
		const FTransform T(G, J);
		for (float SX : { -1.f, 1.f })
		{
			for (float SY : { -1.f, 1.f })
			{
				CajaMinas(Herrumbre.M, T.TransformPosition(FVector(SX * 140.f, SY * 140.f, 0.f)), FVector(16.f, 16.f, 300.f), G);
			}
			CajaMinas(Herrumbre.M, T.TransformPosition(FVector(0.f, SX * 140.f, -150.f)), FVector(300.f, 16.f, 16.f), G);
			CajaMinas(Herrumbre.M, T.TransformPosition(FVector(0.f, SX * 140.f, 150.f)), FVector(300.f, 16.f, 16.f), G);
			for (int32 k = -2; k <= 2; ++k)
			{
				CajaMinas(Herrumbre.M, T.TransformPosition(FVector(k * 55.f, SX * 140.f, 0.f)), FVector(6.f, 6.f, 300.f), G);
			}
		}
		CajaMinas(Acero.M, T.TransformPosition(FVector(0.f, 0.f, -150.f)), FVector(290.f, 290.f, 14.f), G);
		// Cable cortado colgando.
		Trazo(Acero.M, B + FVector(0.f, 0.f, ZTecho - 20.f), B + FVector(30.f, 10.f, 700.f), 6.f, 6.f);
	}

	// ---------- Andamio con pasarela (se sube por una rampa) ----------
	{
		const FVector B(-200.f, -1650.f, 0.f);
		CajaMinas(Acero.M, B + FVector(0.f, 0.f, 400.f), FVector(1000.f, 300.f, 20.f));
		for (float X : { -480.f, 0.f, 480.f })
		{
			for (float S : { -1.f, 1.f })
			{
				CajaMinas(Acero.M, B + FVector(X, S * 140.f, 200.f), FVector(16.f, 16.f, 400.f));
				CajaMinas(Acero.M, B + FVector(X, S * 140.f, 470.f), FVector(10.f, 10.f, 120.f));
			}
		}
		for (float S : { -1.f, 1.f })
		{
			Trazo(Herrumbre.M, B + FVector(-500.f, S * 140.f, 520.f), B + FVector(500.f, S * 140.f, 520.f), 8.f, 8.f);
		}
		// Rampa de subida.
		const FVector P = B + FVector(500.f, 0.f, 400.f);
		const FVector Q = B + FVector(1300.f, 0.f, 0.f);
		const FVector D = Q - P;
		CajaMinas(Acero.M, (P + Q) * 0.5f + FVector(0.f, 0.f, -10.f), FVector(D.Size() + 20.f, 260.f, 20.f), D.Rotation());
		// Cajas de la expedicion arriba.
		CajaMinas(Madera.M, B + FVector(-300.f, 30.f, 460.f), FVector(110.f, 110.f, 100.f));
		CajaMinas(Madera.M, B + FVector(-170.f, -40.f, 450.f), FVector(90.f, 90.f, 80.f));
	}

	// ---------- Tubos por las paredes ----------
	for (float S : { -1.f, 1.f })
	{
		for (float Z : { 900.f, 1020.f })
		{
			CilEntre(HerrumbreCil.M, FVector(XFondo + 100.f, S * (YArriba - 50.f), Z), FVector(XBajada + 400.f, S * (YArriba - 50.f), Z), 50.f);
		}
		for (float X = XFondo + 400.f; X < XBajada; X += 800.f)
		{
			CajaMinas(Acero.M, FVector(X, S * (YArriba - 40.f), 960.f), FVector(20.f, 60.f, 220.f));
		}
	}
	// Tubo roto que cuelga.
	CilEntre(HerrumbreCil.M, FVector(600.f, YArriba - 50.f, 900.f), FVector(800.f, YArriba - 400.f, 150.f), 50.f);

	// ---------- Campamento de la expedicion anterior (cerca de la plataforma) ----------
	{
		const FVector C(-300.f, 1550.f, 0.f);
		// Carpa (dos lonas en A) y otra desarmada.
		for (float S : { -1.f, 1.f })
		{
			CajaMinas(Lona.M, C + FVector(0.f, S * 95.f, 115.f), FVector(320.f, 8.f, 260.f), FRotator(0.f, 0.f, S * 42.f));
		}
		CajaMinas(LonaAzul.M, C + FVector(500.f, -100.f, 10.f), FVector(300.f, 260.f, 6.f), FRotator(0.f, 20.f, 3.f));
		CajaMinas(Acero.M, C + FVector(500.f, -100.f, 60.f), FVector(8.f, 8.f, 120.f), FRotator(40.f, 0.f, 0.f));
		// Cajas de suministros, una abierta.
		CajaMinas(Madera.M, C + FVector(-300.f, -260.f, 50.f), FVector(120.f, 100.f, 100.f));
		CajaMinas(Madera.M, C + FVector(-290.f, -250.f, 145.f), FVector(90.f, 90.f, 90.f), FRotator(0.f, 20.f, 0.f));
		CajaMinas(Madera.M, C + FVector(-160.f, -360.f, 40.f), FVector(110.f, 110.f, 80.f), FRotator(0.f, -15.f, 0.f));
		// Generador portatil y su pantalla parpadeante.
		CajaMinas(Maquina.M, C + FVector(260.f, -330.f, 60.f), FVector(160.f, 100.f, 120.f));
		CajaMinas(Pantallas.M, C + FVector(260.f, -279.f, 90.f), FVector(80.f, 2.f, 40.f));
		// Bandera de la expedicion.
		CajaMinas(Acero.M, C + FVector(-120.f, 200.f, 200.f), FVector(8.f, 8.f, 400.f));
		CajaMinas(Lona.M, C + FVector(-60.f, 200.f, 350.f), FVector(110.f, 4.f, 80.f), FRotator(0.f, 0.f, 4.f));
	}

	// ---------- Lamparas de emergencia (cajas rojas en las paredes) ----------
	for (int32 i = 0; i < 8; ++i)
	{
		const float X = FMath::Lerp(XFondo + 500.f, XBajada + 600.f, i / 7.f);
		const float S = i % 2 ? 1.f : -1.f;
		const FVector P(X, S * (YArriba - 70.f), 1250.f);
		CajaMinas(Emergencia.M, P, FVector(40.f, 30.f, 40.f));
		CajaMinas(Acero.M, P + FVector(0.f, S * 20.f, 0.f), FVector(60.f, 10.f, 60.f));
		LucesEmergencia.Add(Luz(bMallas3D ? FVector(X, S * 1870.f, 1240.f) : P - FVector(0.f, S * 80.f, 0.f), FLinearColor(1.f, .08f, .03f), 30.f, 1600.f));
	}

	(void)Azar;
}

void APlanetaMinas::ArmarGruta()
{
	UStaticMesh* Cubo = MallaMinas(TEXT("Cube"));
	UStaticMesh* CilM = MallaMinas(TEXT("Cylinder"));
	UStaticMesh* Esf = MallaMinas(TEXT("Sphere"));
	FRandomStream Azar(4242);

	const FLinearColor Cian(.05f, .9f, .85f);
	const FLinearColor Violeta(.55f, .12f, 1.f);
	const FLinearColor Verde(.25f, 1.f, .2f);
	FLote Tallo = Lote(TEXT("Tallos"), CilM, FLinearColor(.32f, .3f, .24f), 0.f, 0.f, .8f, true);
	FLote SombreroCian = Lote(TEXT("SombreroCian"), Esf, Cian, 2.f, 0.f, .5f, true);
	FLote SombreroVioleta = Lote(TEXT("SombreroVioleta"), Esf, Violeta, 2.f, 0.f, .5f, true);
	FLote CristalCian = Lote(TEXT("CristalCian"), Cubo, Cian, 4.f, .2f, .15f, false);
	FLote CristalVioleta = Lote(TEXT("CristalVioleta"), Cubo, Violeta, 4.f, .2f, .15f, false);
	FLote Musgo = Lote(TEXT("Musgo"), CilM, FLinearColor(.05f, .3f, .08f), 0.35f, 0.f, .9f, false);
	FLote Lianas = Lote(TEXT("Lianas"), CilM, FLinearColor(.2f, .7f, .35f), 1.2f, 0.f, .8f, false);
	FLote Costillas = Lote(TEXT("Costillas"), CilM, FLinearColor(.45f, .4f, .32f), 0.f, 0.f, .7f, false);
	FLote Charco = Lote(TEXT("Charco"), CilM, FLinearColor(.02f, .5f, .6f), 3.f, 0.f, .05f, false);
	FLote Huevos = Lote(TEXT("Huevos"), Esf, FLinearColor(.9f, .35f, .6f), 1.5f, 0.f, .4f, false);
	for (UMaterialInstanceDynamic* M : { SombreroCian.Mat, SombreroVioleta.Mat, CristalCian.Mat, CristalVioleta.Mat, Musgo.Mat, Lianas.Mat, Charco.Mat, Huevos.Mat })
	{
		MatsLatido.Add(M);
	}

	auto Hongo = [&](const FVector& Base, float Alto, bool bCian)
	{
		const float Grosor = Alto * 0.16f;
		Cil(Tallo.M, Base + FVector(0.f, 0.f, Alto * 0.5f), Grosor, Alto, FRotator(Azar.FRandRange(-6.f, 6.f), 0.f, Azar.FRandRange(-6.f, 6.f)));
		const float Ancho = Alto * Azar.FRandRange(.8f, 1.15f);
		(bCian ? SombreroCian : SombreroVioleta).M->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0.f, 0.f, Alto), FVector(Ancho, Ancho, Ancho * .38f) / 100.f));
	};
	auto Cristales = [&](const FVector& Base, float Tam, bool bCian)
	{
		const int32 N = Azar.RandRange(3, 6);
		for (int32 k = 0; k < N; ++k)
		{
			const float L = Tam * Azar.FRandRange(.5f, 1.2f);
			const FRotator G(Azar.FRandRange(-35.f, 35.f), Azar.FRandRange(0.f, 360.f), Azar.FRandRange(-35.f, 35.f));
			(bCian ? CristalCian : CristalVioleta).M->AddInstance(FTransform(G, Base + G.RotateVector(FVector(0.f, 0.f, L * 0.4f)), FVector(L * .22f, L * .22f, L) / 100.f));
		}
	};

	// La bajada ya empieza a tener vida: cristales en las orillas.
	for (int32 i = 0; i < 6; ++i)
	{
		const float T = Azar.FRandRange(0.f, 1.f);
		const float S = i % 2 ? 1.f : -1.f;
		Cristales(FVector(FMath::Lerp(XBajada, XGruta, T), S * Azar.FRandRange(1500.f, 2000.f), FMath::Lerp(0.f, ZGruta, T)), Azar.FRandRange(120.f, 220.f), i % 3 != 0);
	}
	// Hongos grandes y chicos en la gruta.
	const FVector HongosGrandes[] = { FVector(4830,-1490,0), FVector(6030,2150,0), FVector(7340,-2250,0), FVector(9500,2920,0), FVector(8210,1920,0) };
	for (int32 i = 0; i < UE_ARRAY_COUNT(HongosGrandes); ++i)
	{
		const FVector B = HongosGrandes[i] + FVector(0.f, 0.f, ZGruta);
		Hongo(B, Azar.FRandRange(500.f, 900.f), i % 2 == 0);
		LucesBio.Add(Luz(B + FVector(0.f, 0.f, 350.f), i % 2 == 0 ? Cian : Violeta, 60.f, 1800.f));
		for (int32 k = 0; k < 5; ++k)
		{
			const FVector D(Azar.FRandRange(-500.f, 500.f), Azar.FRandRange(-500.f, 500.f), 0.f);
			Hongo(B + D, Azar.FRandRange(60.f, 180.f), (Azar.FRand() < 0.5f));
		}
	}
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector B(Azar.FRandRange(XGruta + 200.f, XFin - 200.f), FMath::Sign(Azar.FRandRange(-1.f, 1.f)) * Azar.FRandRange(1200.f, YGruta - 150.f), ZGruta);
		Cristales(B, Azar.FRandRange(150.f, 380.f), (Azar.FRand() < 0.5f));
	}
	// Musgo luminoso en el piso.
	for (int32 i = 0; i < 40; ++i)
	{
		const float R = Azar.FRandRange(150.f, 500.f);
		Cil(Musgo.M, FVector(Azar.FRandRange(XGruta, XFin - 100.f), Azar.FRandRange(-YGruta + 100.f, YGruta - 100.f), ZGruta + 1.f), R, 2.f);
	}
	// Lianas que cuelgan del techo.
	for (int32 i = 0; i < 45; ++i)
	{
		const FVector Arriba(Azar.FRandRange(XGruta - 400.f, XFin - 100.f), Azar.FRandRange(-YGruta + 100.f, YGruta - 100.f), ZTecho);
		const float Largo = Azar.FRandRange(500.f, 1500.f);
		CilEntre(Lianas.M, Arriba, Arriba - FVector(Azar.FRandRange(-80.f, 80.f), Azar.FRandRange(-80.f, 80.f), Largo), Azar.FRandRange(8.f, 18.f));
	}
	// Costillas enormes de algo que vivia aqui (arcos sobre el centro de la gruta).
	for (int32 i = 0; i < 5; ++i)
	{
		const float X = 4600.f + i * 450.f;
		const float Radio = 1500.f - i * 80.f;
		const int32 Seg = 9;
		for (int32 k = 0; k < Seg; ++k)
		{
			const float A0 = PI * k / Seg;
			const float A1 = PI * (k + 1) / Seg;
			const FVector P(X, Radio * FMath::Cos(A0), ZGruta + Radio * 0.9f * FMath::Sin(A0));
			const FVector Q(X + 40.f, Radio * FMath::Cos(A1), ZGruta + Radio * 0.9f * FMath::Sin(A1));
			CilEntre(Costillas.M, P, Q, 90.f - k * 3.f);
		}
	}
	// Charco luminoso y nido de huevos.
	Cil(Charco.M, FVector(6100.f, 1300.f, ZGruta + 2.f), 1100.f, 3.f);
	LucesBio.Add(Luz(FVector(5620,1310,ZGruta + 390), Cian, 50.f, 1500.f));
	for (int32 i = 0; i < 9; ++i)
	{
		const float A = i * 2.f * PI / 9.f;
		const float T = Azar.FRandRange(70.f, 120.f);
		Huevos.M->AddInstance(FTransform(FRotator(Azar.FRandRange(-15.f, 15.f), 0.f, Azar.FRandRange(-15.f, 15.f)),
			FVector(6900.f + 180.f * FMath::Cos(A), -900.f + 180.f * FMath::Sin(A), ZGruta + T * 0.5f), FVector(T * .8f, T * .8f, T) / 100.f));
	}
	LucesBio.Add(Luz(FVector(10900,-1030,ZGruta + 440), FLinearColor(1.f, .35f, .6f), 40.f, 1000.f));

	// ---------- Plataformas inestables hacia la repisa del fondo ----------
	{
		FLote Repisa = Lote(TEXT("Repisa"), Cubo, FLinearColor(.06f, .055f, .05f), 0.f, 0.f, .9f, true);
		const FVector R(7000.f, 0.f, ZGruta);
		CajaMinas(Repisa.M, R + FVector(0.f, 0.f, 260.f), FVector(800.f, 1300.f, 520.f));
		Cristales(R + FVector(100.f, -300.f, 520.f), 300.f, true);
		Cristales(R + FVector(150.f, 350.f, 520.f), 260.f, false);
		LucesBio.Add(Luz(R + FVector(4100,0,800), Cian, 45.f, 1400.f));

		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Nave/Materiales/MI_Nave_Grafito.MI_Nave_Grafito"));
		const FVector Pasos[] = { FVector(6150.f, -50.f, ZGruta + 170.f), FVector(6400.f, 200.f, ZGruta + 300.f), FVector(6620.f, -60.f, ZGruta + 430.f) };
		for (int32 i = 0; i < UE_ARRAY_COUNT(Pasos); ++i)
		{
			UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("PlataformaInestable%d"), i));
			P->SetupAttachment(Raiz);
			P->SetMobility(EComponentMobility::Movable);
			P->SetStaticMesh(Cubo);
			P->SetCollisionProfileName(TEXT("BlockAll"));
			const FVector Tam(240.f, 240.f, 30.f);
			P->SetRelativeLocation(Pasos[i]);
			P->SetRelativeScale3D(Tam / 100.f);
			if (Base)
			{
				P->SetMaterial(0, Base);
				if (UMaterialInstanceDynamic* Mid = P->CreateDynamicMaterialInstance(0))
				{
					Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.2f, .09f, .04f));
					Mid->SetScalarParameterValue(TEXT("Metallic"), .6f);
					Mid->SetScalarParameterValue(TEXT("Roughness"), .7f);
					Mid->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.f, .3f, .05f));
					Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.f);
				}
			}
			P->RegisterComponent();
			FPlataforma Pl;
			Pl.Pieza = P;
			Pl.Origen = Pasos[i];
			Pl.Tam = Tam;
			Plataformas.Add(Pl);
		}
	}
}

void APlanetaMinas::ArmarLuces()
{
	if (bMallas3D)
	{
		// Sol local del boquete y rebote del cielo sobre los actores móviles.
		Luz(FVector(-1800, -3450, 4850), FLinearColor(1.f,.68f,.39f), 1480.f, 12100.f, true);
		Luz(FVector(-3900, 2700, 2100), FLinearColor(.56f,.7f,1.f), 90.f, 6200.f);
		Luz(FVector(1700, 0, 660), FLinearColor(1.f,.38f,.08f), 28.f, 1450.f);
	}
	// Focos de la plataforma: luz calida y fuerte sobre la nave.
	for (const FVector& D : { FVector(1.f, 1.f, 0.f), FVector(1.f, -1.f, 0.f), FVector(-1.f, 1.f, 0.f), FVector(-1.f, -1.f, 0.f) })
	{
		Luz(Plataforma + D * FVector(1150.f, 1000.f, 0.f) + FVector(0.f, 0.f, 650.f), FLinearColor(1.f, .85f, .65f), bMallas3D ? 12.f : 55.f, 2600.f, !bMallas3D);
	}
	// Luz fria que cae por el pozo.
	Luz(Plataforma + FVector(0.f, 0.f, 4200.f), FLinearColor(.5f, .65f, 1.f), 140.f, 4500.f);
	// Lamparas de trabajo de la colonia; algunas fallan.
	const FVector Trabajo[] = { FVector(700.f, -500.f, 1300.f), FVector(1600.f, 400.f, 1300.f), FVector(300.f, 1200.f, 1300.f), FVector(2100.f, -1200.f, 1300.f) };
	UStaticMesh* Cubo = MallaMinas(TEXT("Cube"));
	FLote Lampara = Lote(TEXT("LamparaTrabajo"), Cubo, FLinearColor(1.f, .8f, .5f), 5.f, 0.f, .4f, false);
	FLote Cable = Lote(TEXT("Cables"), Cubo, FLinearColor(.02f, .02f, .02f), 0.f, 0.f, .8f, false);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Trabajo); ++i)
	{
		CajaMinas(Lampara.M, Trabajo[i], FVector(70.f, 70.f, 20.f));
		CajaMinas(Cable.M, Trabajo[i] + FVector(0.f, 0.f, (ZTecho - Trabajo[i].Z) * 0.5f), FVector(4.f, 4.f, ZTecho - Trabajo[i].Z));
		UPointLightComponent* L = Luz(Trabajo[i] - FVector(0.f, 0.f, 60.f), FLinearColor(1.f, .78f, .5f), bMallas3D ? 14.f : 70.f, 2300.f, i == 0);
		if (!bMallas3D && i % 2 == 1)
		{
			LucesFalla.Add(L);
		}
	}
	// Bajada: luz de los cristales.
	LucesBio.Add(Luz(FVector((XBajada + XGruta) * 0.5f, 0.f, 600.f), FLinearColor(.2f, .8f, .9f), 35.f, 2200.f));
}

void APlanetaMinas::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	if (bSonidoTurno && Tiempo>=ProximaEscucha) EscucharTurno();
#if !UE_BUILD_SHIPPING
	static const bool FotosTurno=FParse::Param(FCommandLine::Get(),TEXT("ValidarVeta")) && FParse::Param(FCommandLine::Get(),TEXT("FotosTurno")) &&
		FParse::Param(FCommandLine::Get(),TEXT("FotosLegado")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
	if(FotosTurno && Tiempo<5.5f)
	{
		auto Cruza=[&](float T){return Tiempo>=T && Tiempo-DeltaSeconds<T;};
		if(Cruza(1.f) || Cruza(3.f))
		{
			const int I=Tiempo<3.f ? 5 : 8;
			const int S=I==5 ? 1 : -1;
			if(auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->GetPawn())
			{
				const FVector Pie=EnGaleria(I,1460,S*614,105);
				PC->GetPawn()->TeleportTo(GetActorTransform().TransformPosition(Pie),FRotator(0,182+15*I+90*S,0));
				PC->SetControlRotation(FRotator(-2,182+15*I+86*S,0));
			}
		}
		if(Cruza(2.6f) || Cruza(4.7f))
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Tiempo<3.f ? TEXT("Turno5.png") : TEXT("Turno8.png")),true,false);
	}
#endif
	for(int32 i=0;i<RachasArena.Num();++i)
	{
		auto* C=RachasArena[i].Get();
		const float F=FMath::Frac(Tiempo*(.098f+.008f*(i%4))+.618034f*i);
		const float V=FMath::Sin(PI*F);
		const float X=-4870.f+236.f*i+600.f*(F-.5f);
		const float Y=5400.f*(F-.5f);
		const float Z=36.f+13.f*FMath::Sin(.85f*Tiempo+i*4.f);
		C->SetRelativeLocation(FVector(X,Y,Z));
		if(auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
			M->SetScalarParameterValue(TEXT("Fuerza"),IntensidadArena*V*V*(.8f+.2f*FMath::Cos(Tiempo*1.35f+i)));
	}
	AnimarPalancas(DeltaSeconds);

	// Luces de emergencia: giran como balizas (latido) y a veces se cortan.
	for (int32 i = 0; i < LucesEmergencia.Num(); ++i)
	{
		const float Fase = Tiempo * 3.2f + i * 1.3f;
		float V = FMath::Pow(FMath::Max(0.f, FMath::Sin(Fase)), 3.f);
		if (FMath::Frac(Tiempo * 0.37f + i * 0.23f) < 0.06f)
		{
			V = 0.f;
		}
		LucesEmergencia[i]->SetIntensity(45.f * PotenciaLuz * V);
	}
	if (MatEmergencia)
	{
		MatEmergencia->SetScalarParameterValue(TEXT("EmissiveStrength"), 2.f + 8.f * FMath::Pow(FMath::Max(0.f, FMath::Sin(Tiempo * 3.2f)), 3.f));
	}
	// Lamparas que fallan: parpadeo electrico irregular.
	for (int32 i = 0; i < LucesFalla.Num(); ++i)
	{
		const float Ruido = FMath::PerlinNoise1D(Tiempo * 4.f + i * 17.f);
		const bool bCorte = Ruido < -0.25f || FMath::Frac(Tiempo * 1.7f + i * 0.5f) < 0.04f;
		LucesFalla[i]->SetIntensity(bCorte ? 3.f * PotenciaLuz : 70.f * PotenciaLuz * (0.85f + 0.15f * FMath::Sin(Tiempo * 50.f)));
	}
	// Todo lo vivo late despacio.
	const float Latido = 0.75f + 0.25f * FMath::Sin(Tiempo * 1.4f);
	for (int32 i = 0; i < MatsLatido.Num(); ++i)
	{
		if (MatsLatido[i])
		{
			static const float BrilloBase[] = { 1.5f, 1.2f, 1.2f, 4.f, 4.f, 0.2f, 1.2f, 3.f, 1.5f };
			const float Fuerza = i == 0 ? 1.5f * (FMath::Frac(Tiempo * 2.f) < 0.85f ? 1.f : 0.2f) : BrilloBase[FMath::Min(i, 8)] * Latido;
			MatsLatido[i]->SetScalarParameterValue(TEXT("EmissiveStrength"), Fuerza);
		}
	}
	for (int32 i = 0; i < LucesBio.Num(); ++i)
	{
		LucesBio[i]->SetIntensity((bPozo ? 13.f : 50.f) * PotenciaLuz * (0.88f + 0.12f * FMath::Sin(Tiempo * 1.4f + i)));
	}
	MoverElevador(DeltaSeconds);
	ActualizarSondeo(DeltaSeconds);
	if(GetNetMode()==NM_Client && FParse::Param(FCommandLine::Get(),TEXT("RedVeta"))) return;
	ActualizarPlataformas(DeltaSeconds);
	ActualizarEncuentros(DeltaSeconds);
}

void APlanetaMinas::ActualizarPlataformas(float Dt)
{
	TArray<FVector,TInlineAllocator<2>> Pisadas;
	for(int32 J=0; J<UGameplayStatics::GetNumPlayerControllers(this); ++J)
	{
	APawn* Jugador = UGameplayStatics::GetPlayerPawn(this,J);
	if(!Jugador) continue;
	const FVector Local = GetActorTransform().InverseTransformPosition(Jugador->GetActorLocation());
	Pisadas.Add(Local);
	// Una caída al vacío devuelve al extremo más cercano de la ruta.
	auto* Kit=Jugador ? Jugador->FindComponentByClass<UKitFilo>() : nullptr;
	if (bPozo && Local.X > -13000 && Local.X < 25000 && FMath::Abs(Local.Y)<11000 &&
		((Local.Z < LimiteCaidaPozo && (Local.Z > -12000 || Local.Z < -15600)) || (CoronaVeta && Jugador->GetMovementBaseObject()==CoronaVeta.Get())) && Kit && Kit->Zona && Kit->Zona()==UKitFilo::EZona::Veta)
	{
		auto* Personaje=Cast<ACharacter>(Jugador);
		if(!Personaje) continue;
		const auto* Capsula=Personaje->GetCapsuleComponent();
		const ECollisionChannel Canal=Capsula->GetCollisionObjectType();
		const FCollisionResponseParams Respuestas(Capsula->GetCollisionResponseToChannels());
		FCollisionQueryParams Consulta(SCENE_QUERY_STAT(RescatePozo),false,Jugador);
		const double Radio=Capsula->GetScaledCapsuleRadius();
		const double Altura=Capsula->GetScaledCapsuleHalfHeight();
		const auto Espacio=FCollisionShape::MakeCapsule(Radio+30.,FMath::Max(Radio+30.,Altura));
		auto Volver=[&](bool Entrada){
			const FVector Centro=Entrada ? FVector(3890,0,0) : FVector(13000,0,-3000);
			TOptional<FVector> Alternativa;
			for(const FVector& Offset : {FVector::ZeroVector,FVector(240,240,0),FVector(-240,240,0),
				FVector(240,-240,0),FVector(-240,-240,0),FVector(240,0,0),FVector(-240,0,0),FVector(440,0,0),FVector(-440,0,0)})
			{
				const FVector Candidato=Centro+Offset;
				if(Trampas.ContainsByPredicate([&](const FTrampaVeta& Mina){
					return Mina.Reloj>=0 && FMath::Abs(Candidato.Z-Mina.Pos.Z)<150 && FVector::Dist2D(Candidato,Mina.Pos)<225.;
				})) continue;
				const FVector Pie=GetActorTransform().TransformPosition(Candidato);
				FHitResult Piso;
				if(!GetWorld()->LineTraceSingleByChannel(Piso,Pie+FVector(0,0,65),Pie-FVector(0,0,45),Canal,Consulta,Respuestas)
					|| !Personaje->GetCharacterMovement()->IsWalkable(Piso) || FMath::Abs(Piso.ImpactPoint.Z-Pie.Z)>32) continue;
				const FVector Meta=Piso.ImpactPoint+FVector(0,0,Altura+6.);
				if(GetWorld()->OverlapBlockingTestByChannel(Meta,FQuat::Identity,Canal,Espacio,Consulta,Respuestas)) continue;
				// En los bordes, verificar apoyo alrededor del centro de la capsula.
				bool Apoyo=true;
				for(const FVector& Lado : {FVector::ForwardVector,FVector::RightVector,-FVector::ForwardVector,-FVector::RightVector})
				{
					FHitResult Borde;
					const FVector Muestra=Piso.ImpactPoint+Lado*Radio;
					if(!GetWorld()->LineTraceSingleByChannel(Borde,Muestra+FVector(0,0,32),Muestra-FVector(0,0,32),Canal,Consulta,Respuestas)
						|| !Personaje->GetCharacterMovement()->IsWalkable(Borde)){Apoyo=false;break;}
				}
				if(!Apoyo) continue;
				const FVector Foco=Meta+FVector(0,0,45);
				if(GetWorld()->LineTraceTestByChannel(Foco,Foco-Jugador->GetControlRotation().Vector()*310,ECC_Camera,Consulta))
				{
					if(!Alternativa.IsSet()) Alternativa=Meta;
					continue;
				}
				if(Jugador->TeleportTo(Meta,Jugador->GetActorRotation())) return true;
			}
			return Alternativa.IsSet() && Jugador->TeleportTo(Alternativa.GetValue(),Jugador->GetActorRotation());
		};
		// Buscar primero en el mismo andén. Conservar el rescate original como último recurso.
		const bool EntradaCercana=Local.X<8450;
		if(Volver(EntradaCercana) || Volver(!EntradaCercana) ||
			Jugador->TeleportTo(GetActorTransform().TransformPosition(EntradaCercana?FVector(3890,0,130):FVector(13000,0,-2870)),Jugador->GetActorRotation()))
		{
			if (auto* Movimiento = Jugador->GetMovementComponent()) Movimiento->StopMovementImmediately();
			Kit->CaerAlVacio();
		}
	}
	}
	for (FPlataforma& P : Plataformas)
	{
		if (!P.Pieza)
		{
			continue;
		}
		UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(P.Pieza->GetMaterial(0));
		if (P.TCaida >= 0.f)
		{
			// Cayendo, y luego vuelve a su lugar.
			P.TCaida += Dt;
			const float Caida = FMath::Min(P.TCaida, 0.6f);
			P.Pieza->SetRelativeLocation(P.Origen - FVector(0.f, 0.f, 900.f * Caida * Caida));
			P.Pieza->SetRelativeRotation(FRotator(25.f * Caida, 0.f, 18.f * Caida));
			if (P.TCaida > 4.f)
			{
				P.TCaida = -1.f;
				P.TPisada = -1.f;
				P.Pieza->SetRelativeLocation(P.Origen);
				P.Pieza->SetRelativeRotation(FRotator::ZeroRotator);
				if (Mid) { Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), 0.f); }
			}
			continue;
		}
		const bool bEncima = Pisadas.ContainsByPredicate([&P](const FVector& Local)
		{
			const FVector D = Local - P.Origen;
			return FMath::Abs(D.X) < P.Tam.X * 0.5f + 30.f && FMath::Abs(D.Y) < P.Tam.Y * 0.5f + 30.f && D.Z > 0.f && D.Z < 140.f;
		});
		if (bEncima && P.TPisada < 0.f)
		{
			P.TPisada = 0.f;
		}
		if (P.TPisada >= 0.f)
		{
			// Tiembla cada vez mas y brilla naranja antes de caer.
			P.TPisada += Dt;
			const float A = FMath::Clamp(P.TPisada / 0.9f, 0.f, 1.f);
			P.Pieza->SetRelativeLocation(P.Origen + FVector(FMath::Sin(Tiempo * 60.f) * 4.f * A, FMath::Cos(Tiempo * 53.f) * 4.f * A, -6.f * A));
			if (Mid) { Mid->SetScalarParameterValue(TEXT("EmissiveStrength"), 3.f * A * (0.6f + 0.4f * FMath::Sin(Tiempo * 30.f))); }
			if (P.TPisada > 0.9f)
			{
				P.TCaida = 0.f;
			}
		}
	}
}

ANaveExterior* APlanetaMinas::Nave() const
{
	return NaveAterrizada.Get();
}

FString APlanetaMinas::NombreLugar() const
{
	return TEXT("Mina Tragahombres");
}

FString APlanetaMinas::Subtitulo() const
{
	return IdiomaJE::Ingles()?TEXT("Hungry Hollow · Abandoned mining colony"):TEXT("Mina Tragahombres · Colonia minera abandonada");
}

int32 APlanetaMinas::CargaPendiente() const
{
	return Carretilla.IsValid() ? Carretilla->Cantidad() : 0;
}

void APlanetaMinas::MostrarNave(bool bSi)
{
	if (NaveAterrizada.IsValid())
	{
		NaveAterrizada->SetActorHiddenInGame(!bSi);
		NaveAterrizada->FijarColision(bSi);
		NaveAterrizada->SetActorTickEnabled(bSi);
	}
}

FTransform APlanetaMinas::LugarNave() const
{
	// La nave mira hacia atras (-X): la rampa baja hacia la colonia.
	return FTransform(FRotator(0.f, 180.f, 0.f), Plataforma + FVector(0.f, 0.f, 12.f)) * GetActorTransform();
}

FVector APlanetaMinas::PuntoLlegada() const
{
	return NaveAterrizada.IsValid() ? NaveAterrizada->PieRampa() + FVector(0.f, 0.f, 10.f)
		: GetActorTransform().TransformPosition(Plataforma + FVector(1900.f, 0.f, 110.f));
}

FRotator APlanetaMinas::GiroLlegada() const
{
	return FRotator(0.f, GetActorRotation().Yaw, 0.f);
}

FVector APlanetaMinas::PosicionRampa() const
{
	return GetActorTransform().TransformPosition(Plataforma + FVector(1550.f, 0.f, 0.f));
}

FTransform APlanetaMinas::VistaAterrizaje() const
{
	if (bMallas3D) return Vista(1);
	const FVector Ojo = Plataforma + FVector(2300.f, -600.f, 200.f);
	const FVector Mira = Plataforma + FVector(0.f, 0.f, 1500.f);
	return FTransform((Mira - Ojo).Rotation(), Ojo) * GetActorTransform();
}

FTransform APlanetaMinas::Vista(int32 i) const
{
	FVector Ojo, Mira;
	switch (i)
	{
	case 0: Ojo = FVector(-2650.f, 1600.f, 700.f); Mira = Plataforma + FVector(0.f, 0.f, 300.f); break;          // nave en la plataforma
	case 1: Ojo = FVector(-8270.f, 3800.f, 490.f); Mira = FVector(0.f, -2740.f, 1250.f); break;                        // colonia
	case 2: Ojo = FVector(-3900.f, 700.f, 350.f); Mira = FVector(400.f, -2200.f, 970.f); break;                   // taladro
	case 3: Ojo = FVector(3990,170,704); Mira = FVector(8700,-185,-2030); break;
	case 6: Ojo = FVector(7890,-4130,-762); Mira = FVector(9170,510,-1400); break;
	case 7: Ojo = FVector(13300,0,-2440); Mira = FVector(7940,-1430,-940); break;
	case 4: Ojo = FVector(3880,-110,-425); Mira = FVector(9670,320,23); break;                  // gruta
	default: Ojo = FVector(5300.f, 800.f, -350.f); Mira = FVector(7000.f, 0.f, -100.f); break;                    // plataformas y repisa
	}
	if (i==4 || i==5) { Ojo+=DesfaseGruta(); Mira+=DesfaseGruta(); }
	return FTransform((Mira - Ojo).Rotation(), Ojo) * GetActorTransform();
}

FString APlanetaMinas::NombreVista(int32 i) const
{
	static const TCHAR* Nombres[] = { TEXT("plataforma"), TEXT("colonia"), TEXT("taladro"), TEXT("pozo"), TEXT("gruta"), TEXT("repisa"), TEXT("pasarela"), TEXT("retorno") };
	return Nombres[FMath::Clamp(i, 0, NumVistas - 1)];
}

void APlanetaMinas::ComprobarPozo() const
{
	if (bPozo)
	{
		// Verificar las colisiones importadas, además de las caras del .blend.
		int32 Fallos = 0;
		for (int32 I=0; I<=480; ++I)
		{
			const float A = PI*I/480.f;
			const float H = -300.f*FMath::Clamp(I/40-1 + FMath::Max(0.f, (I%40-12)/28.f), 0.f, 10.f);
			const FVector Centro(8450-4500*FMath::Cos(A),-4500*FMath::Sin(A),H);
			const FVector Suelo = GetActorTransform().TransformPosition(Centro);
			FHitResult Hit;
			if (!GetWorld()->LineTraceSingleByChannel(Hit, Suelo+FVector(0,0,225), Suelo-FVector(0,0,100), ECC_Visibility)
				|| FMath::Abs(Hit.ImpactPoint.Z-Suelo.Z)>42 || Hit.ImpactNormal.Z<.70)
			{
				if (++Fallos<=5) UE_LOG(LogTemp,Warning,TEXT("POZO tramo %d z=%.1f impacto=%.1f"),I,Suelo.Z,Hit.ImpactPoint.Z);
			}
		}
		UE_LOG(LogTemp,Display,TEXT("POZO ruta muestras=481 fallos=%d"),Fallos);
		int32 Muestras=0,Errores=0;
		auto Revisar=[&](FVector P)
		{
			++Muestras;
			const FVector Suelo=GetActorTransform().TransformPosition(P);
			FHitResult Hit;
			if(!GetWorld()->LineTraceSingleByChannel(Hit,Suelo+FVector(0,0,195),Suelo-FVector(0,0,70),ECC_Visibility)
				|| FMath::Abs(Hit.ImpactPoint.Z-Suelo.Z)>40 || Hit.ImpactNormal.Z<.70)
			{
				if(++Errores<6) UE_LOG(LogTemp,Warning,TEXT("GALERIA fallo %s"),*P.ToString());
			}
		};
		for(int I : {5,8,10})
		{
			for(int X=-760;X<=1500;X+=20) Revisar(EnGaleria(I,X,0,0));
			for(int X=1500;X<=3750;X+=20)
				Revisar(EnGaleria(I,X,I==8 ? -748 : 748,FMath::Clamp((X-1710)*546./1610.,0.,546.)));
			for(int J=0;J<4;++J) Revisar(EnGaleria(I,1810+420*J,I==8 ? 748 : -748,110*(J+1)));
		}
		auto Rampa=[&](double A,double H,double B,double Z,double R)
		{
			const double M=FMath::Asin(231./R)*12/UE_DOUBLE_PI;
			for(int J=0;J<=160;++J)
			{
				const double T=J/160., D=FMath::Abs(A-B);
				Revisar(EnPozo(A+(B-A)*T,R,H+(Z-H)*FMath::Clamp((D*T-M)/(D-2*M),0.,1.)));
			}
		};
		Rampa(3.15,-600,7.5,1740,3390);
		Rampa(7.5,1740,3.5,3620,2760);
		Rampa(7.15,-1800,2.5,-3724,3390);
		Rampa(2.5,-3724,7.5,-5702,2760);
		Rampa(7.5,-5702,2.5,-7943,3390);
		// La prueba de trampas mueve al jugador antes de la foto Pozo6.
		// Comprobar el punto de llegada exacto independientemente del avatar.
		Revisar(FVector(5673,-2131,-7943));
		UE_LOG(LogTemp,Display,TEXT("GALERIAS muestras=%d fallos=%d"),Muestras,Errores);
		// El lecho sumergido también debe permitir regresar sin saltar.
		int32 ErroresGruta = 0;
		for (int32 Y : {-120,0,120})
		{
			double Anterior = 0;
			for (int32 X = 3800; X <= 9950; X += 25)
			{
				const FVector P = GetActorTransform().TransformPosition(DesfaseGruta()+FVector(X,Y,ZGruta));
				FHitResult Hit;
				if (!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,215),P-FVector(0,0,90),ECC_Visibility)
					|| FMath::Abs(Hit.ImpactPoint.Z-P.Z-Anterior)>42 || Hit.ImpactNormal.Z<.70)
				{
					if (++ErroresGruta<=4) UE_LOG(LogTemp,Warning,TEXT("GRUTA suelo x=%d y=%d"),X,Y);
				}
				Anterior = Hit.ImpactPoint.Z-P.Z;
			}
		}
		UE_LOG(LogTemp,Display,TEXT("GRUTA ruta muestras=741 fallos=%d"),ErroresGruta);
	}
}

// El camino importado recorre medio círculo. Cada tramo tiene un descanso de 30%.
namespace
{
	FVector DescansoVeta(int32 I)
	{
		const float A=PI*(I+.15f)/12;
		return FVector(8450-4500*FMath::Cos(A),-4500*FMath::Sin(A),-300*FMath::Clamp(I-1,0,10));
	}
}

namespace
{
const TCHAR* GradoVeta(int32 R)
{
	return R==2 ? TEXT("Épica") : R==1 ? TEXT("Rara") : TEXT("Común");
}
// SM_Bio_Tapa tiene el origen en el centro inferior. Mantener el borde
// de apoyo fijo al girar, tanto en la mina local como en el actor replicado.
void LevantarTapaVeta(UStaticMeshComponent* Tapa,FVector Cerrada,float Lado)
{
	const FVector Bisagra(0,40*Lado,0);
	const FRotator Giro(0,0,84*Lado);
	Tapa->SetRelativeLocationAndRotation(Cerrada+Bisagra-Giro.RotateVector(Bisagra),Giro);
}

UStaticMeshComponent* PiezaBotin(AActor* Mina, const TCHAR* Id, FVector Local, int32 Grado)
{
	auto* Parte=NewObject<UStaticMeshComponent>(Mina);
	Parte->SetupAttachment(Mina->GetRootComponent());
	Parte->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Minas/Botin/SM_Bio_%s.SM_Bio_%s"),Id,Id)));
	Parte->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Parte->SetCanEverAffectNavigation(false);
	Parte->SetRelativeLocation(Local);
	if(Grado>=0)
	{
		const TCHAR* Mat=Grado==2 ? TEXT("FrascoMorado") : Grado==1 ? TEXT("FrascoAmbar") : TEXT("FrascoVerde");
		Parte->SetMaterialByName(TEXT("Banda"),LoadObject<UMaterialInterface>(nullptr,
			*FString::Printf(TEXT("/Game/Nave/Materiales/MI_Nave_%s.MI_Nave_%s"),Mat,Mat)));
	}
	Parte->RegisterComponent();
	return Parte;
}
}


ABotinRedVeta::ABotinRedVeta()
{
	bReplicates=true;
	bAlwaysRelevant=true;
	auto* Caja=CreateDefaultSubobject<UBoxComponent>(TEXT("BaseBotin"));
	SetRootComponent(Caja);
	Caja->SetBoxExtent(FVector(71,46,44));
	Caja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Caja->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
	Caja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Caja->SetCanEverAffectNavigation(false);
}
void ABotinRedVeta::Crear(AActor* Mina,FVector Local,int32 Grado,bool Cofre,bool Invertir,int32 Premio)
{
	if(!Mina->HasAuthority()) return;
	FActorSpawnParameters Params;
	Params.Owner=Mina;
	const FVector Pos=Mina->GetActorTransform().TransformPosition(Local+FVector(0,0,Cofre?44:0));
	// La bisagra abre hacia +Y local. Orientarla lejos del acceso desde el spawn
	// conserva las dimensiones de la caja y también funciona al entrar tarde.
	FRotator Orientacion=Mina->GetActorRotation();
	if(Cofre && Invertir) Orientacion.Yaw+=180.f;
	if(auto* B=Mina->GetWorld()->SpawnActor<ABotinRedVeta>(Pos,Orientacion,Params))
	{
		B->Tipo=Grado+(Cofre?3:0);
		B->IdEquipo=Premio;
		B->Mostrar();
		if(!Cofre) B->SetLifeSpan(180);
	}
}
void ABotinRedVeta::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABotinRedVeta,Tipo);
}
void ABotinRedVeta::Mostrar()
{
	if(Tipo<0) return;
	const bool YaVisible=Creado;
	if(!Creado)
	{
		Creado=true;
		if(Tipo<3){ PiezaBotin(this,TEXT("Llave"),FVector::ZeroVector,Tipo); return; }
		CastChecked<UBoxComponent>(GetRootComponent())->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		PiezaBotin(this,TEXT("Cofre"),FVector(0,0,-44),Tipo%3);
		Tapa=PiezaBotin(this,TEXT("Tapa"),FVector(0,0,17),Tipo%3);
	}
	if(Tipo>=6 && Tapa.IsValid())
	{
		LevantarTapaVeta(Tapa.Get(),FVector(0,0,17),1.f);
		if(YaVisible) AudioJE::Mundo(this,TEXT("Objetos_Cofre"),GetActorLocation());
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")))
			UE_LOG(LogTemp,Display,TEXT("BISAGRA_RED ladoY=%.1f sonido=%d"),Tapa->GetComponentLocation().Y-GetActorLocation().Y,YaVisible);
#endif
	}
}
bool ABotinRedVeta::Alcance(ACharacter* P) const
{
	if(!P || Tipo<0 || Tipo>=6 || GetDistanceTo(P)>(Tipo<3?164:213)) return false;
	FCollisionQueryParams Q(NAME_None,false,P);
	Q.AddIgnoredActor(this);
	return !GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),GetActorLocation(),ECC_Visibility,Q);
}

void APlanetaMinas::PerderLlaves()
{
	for(auto& L:Llaves) L=0;
#if JE_PANEL_PRUEBAS
	for(auto& L:LlavesPrueba) L=0;
#endif
	GuardarLlaves();
	for(auto& L:Sueltas)
	{
		if(L.Modelo.IsValid()) L.Modelo->DestroyComponent();
	}
	Sueltas.Reset();
}

void APlanetaMinas::GuardarLlaves() const
{
	if(!GConfig || !PerfilLlaves()) return;
	for(int32 I=0;I<3;++I)
		GConfig->SetInt(TEXT("JeanErick.Arsenal"),*FString::Printf(TEXT("Llave%d"),I),Llaves[I],GGameUserSettingsIni);
	GConfig->Flush(false,GGameUserSettingsIni);
}

bool APlanetaMinas::PerfilLlaves() const
{
	const FString Cmd=FCommandLine::Get();
	return !FParse::Param(*Cmd,TEXT("RedVeta")) && !Cmd.Contains(TEXT("-Prueba")) && !Cmd.Contains(TEXT("-Fotos")) && !Cmd.Contains(TEXT("-Validar"));
}

void APlanetaMinas::SortearLlave(FVector Lugar,int32 Nivel)
{
	// Dos tiradas independientes. Capturar o retirar fauna al reiniciar no pasa por AlMorir.
	if(!HasAuthority() || (Nivel==0 && FMath::FRand()>=.34f)) return;
	const int32 R=FMath::RandRange(0,99);
	const auto& Pesos=BotinVeta::Llaves[FMath::Clamp(Nivel,0,2)];
	const int32 Grado=R<Pesos[2]?2:R<Pesos[2]+Pesos[1]?1:0;
	FHitResult Hit;
	const FVector Inicio=Lugar+FVector(0,0,60);
	if(GetWorld()->LineTraceSingleByChannel(Hit,Inicio,Lugar-FVector(0,0,1200),ECC_WorldStatic))
		Lugar=Hit.ImpactPoint;
	else if(auto* P=UGameplayStatics::GetPlayerPawn(this,0)) Lugar=P->GetActorLocation()-FVector(0,0,60);
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		ABotinRedVeta::Crear(this,GetActorTransform().InverseTransformPosition(Lugar)+FVector(0,0,76),Grado,false);
		return;
	}
	FLlaveVeta& L=Sueltas.AddDefaulted_GetRef();
	L.Pos=GetActorTransform().InverseTransformPosition(Lugar)+FVector(0,0,76);
	L.Grado=Grado;
	L.Modelo=PiezaBotin(this,TEXT("Llave"),L.Pos,Grado);
}

FVector APlanetaMinas::SitioMinaQA(int32 I)
{
	const FVector Puntos[]={FVector(3135.389,275.627,0),FVector(-2043.038,-29.282,-3.209),
		FVector(-1450,220,0),FVector(-760,220,0),FVector(-150,220,0)};
	return Puntos[I];
}

void APlanetaMinas::CrearTrampa(FVector P)
{
	FTrampaVeta& T=Trampas.AddDefaulted_GetRef();
	T.Pos=P;
	T.Modelo=PiezaBotin(this,TEXT("Mina"),P,-1);
}

void APlanetaMinas::DistribuirBotin(TOptional<int32> Semilla)
{
	// Retirar también los cofres y las llaves replicadas del viaje anterior.
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
		for(TActorIterator<ABotinRedVeta> It(GetWorld());It;++It)
			if(It->GetOwner()==this) It->Destroy();
	TArray<FVector> Anteriores;
	FRandomStream Azar(Semilla.IsSet()?Semilla.GetValue():FGuid::NewGuid().A);
	for(auto& C:Cofres)
	{
		if(!Semilla.IsSet()) Anteriores.Add(C.Pos);
		if(C.LuzPremio.IsValid()) C.LuzPremio->DestroyComponent();
		if(C.HaloPremio.IsValid()) C.HaloPremio->DestroyComponent();
		if(C.Premio.IsValid()) C.Premio->DestroyComponent();
		if(C.Caja.IsValid()) C.Caja->DestroyComponent();
		if(C.Tapa.IsValid()) C.Tapa->DestroyComponent();
		if(C.Tope.IsValid()) C.Tope->DestroyComponent();
	}
	for(auto& T:Trampas)
	{
		if(T.Modelo.IsValid()) T.Modelo->DestroyComponent();
	}
	for(auto& L:Sueltas)
	{
		if(L.Modelo.IsValid()) L.Modelo->DestroyComponent();
	}
	Cofres.Reset(); Trampas.Reset(); Sueltas.Reset();
	const FTransform Mundo=GetActorTransform();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(AccesoBotin),false);
	if(auto* P=UGameplayStatics::GetPlayerPawn(this,0)) Q.AddIgnoredActor(P);
	auto Piso=[&](FVector Local,FVector& Salida){
		const FVector W=Mundo.TransformPosition(Local);
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByChannel(H,W+FVector(0,0,110),W-FVector(0,0,176),ECC_Visibility,Q)
			|| H.bStartPenetrating || H.ImpactNormal.Z<.89f || !SoporteVeta(H)) return false;
		Salida=Mundo.InverseTransformPosition(H.ImpactPoint);
		return FMath::Abs(Salida.Z-Local.Z)<86;
	};
	// Separar la zona de recogida (195 cm) de la explosión (182 cm).
	// Omitir otros pisos y calcular una sola vez las posiciones de esta expedición.
	TArray<FVector,TInlineAllocator<16>> Muestras;
	for(const auto& R:RecursosVeta)
		if(R.IsValid() && !R->EstaCargada() && !R->bEnJaula)
			Muestras.Add(Mundo.InverseTransformPosition(R->GetActorLocation()));
	auto Separado=[&](FVector P){
		for(const FVector& M:Muestras)
			if(FMath::Abs(P.Z-M.Z)<=250. && FVector::DistSquared2D(P,M)<420.*420.) return false;
		for(auto& C:Cofres) if(FVector::Dist(P,C.Pos)<410) return false;
		for(auto& T:Trampas) if(FVector::Dist(P,T.Pos)<420) return false;
		return true;
	};
	struct FZonaBotin {float Min,Max,Z;};
	const FZonaBotin Zonas[]={{-2630,500,0},{850,3350,0},{13090,14550,-3000},{17250,20250,-3700},{21250,22450,-3700}};
	CompletarCofres(10,Anteriores);
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
#if !UE_BUILD_SHIPPING
		if(HasAuthority() && FParse::Param(FCommandLine::Get(),TEXT("CofreViaQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedCarroQA")) &&
			FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			const FVector Pos=FVector(-4205,1737,0)+FRotator(0,-19.44f,0).RotateVector(FVector(380,164,0));
			ABotinRedVeta::Crear(this,Pos,1,true);
			UE_LOG(LogTemp,Display,TEXT("COFRE_VIA_QA pos=%s"),*Pos.ToString());
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("RedBotinQA")) && FParse::Param(FCommandLine::Get(),TEXT("RedQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
		{
			ABotinRedVeta::Crear(this,FVector(-4345,5,76),0,false);
			const int32 GradoQA=FParse::Param(FCommandLine::Get(),TEXT("SinLlaveQA")) ?
				(FParse::Param(FCommandLine::Get(),TEXT("BotinEN"))?2:1) : 0;
			ABotinRedVeta::Crear(this,FVector(-4195,-35,0),GradoQA,true,true,GradoQA==0?0:INDEX_NONE);
			if(FParse::Param(FCommandLine::Get(),TEXT("DosCofresQA")))
				ABotinRedVeta::Crear(this,FVector(-4260,102,0),1,true);
		}
#endif
		if(GetNetMode()==NM_Client) return;
	}
	auto Colocar=[&](FVector Local){
		FVector P;
		if(!Piso(Local,P) || !Separado(P)) return false;
		// El vagón no puede esquivar una mina dentro del portón de cuarentena.
		if(Rieles.ContainsByPredicate([&](const FTramoVia& T){return FVector::DistSquared(P,FMath::ClosestPointOnSegment(P,T.A,T.B))<200*200;})) return false;
		if(P.Z>-150 && P.X>1400 && P.X<3100 && FMath::Abs(P.Y)<340) return false;
		for(int J=0;J<8;++J)
		{
			FVector B;
			if(!Piso(P+FRotator(0,J*45,0).Vector()*117,B) || FMath::Abs(B.Z-P.Z)>13) return false;
		}
		// La gruta tiene desniveles. Conservar la cota medida, incluso en las depresiones.
		for(const auto& C:Cofres)
			if(FVector::DistSquared(P,FMath::ClosestPointOnSegment(P,C.Acceso,C.Frente))<220*220) return false;
		if(GetWorld()->OverlapBlockingTestByChannel(Mundo.TransformPosition(P+FVector(0,0,110)),
			Mundo.GetRotation(),ECC_Pawn,FCollisionShape::MakeBox(FVector(106,106,86)),Q)) return false;
		CrearTrampa(P);
		return true;
	};
	TArray<int32> Salas={0,1,2,3,4};
	while(Salas.Num() && Trampas.Num()<3)
	{
		const int32 K=Azar.RandRange(0,Salas.Num()-1);
		const auto& Z=Zonas[Salas[K]];
		Salas.RemoveAtSwap(K);
		for(int32 J=0;J<30;++J)
				if(Colocar(FVector(Azar.FRandRange(Z.Min,Z.Max),Azar.FRandRange(-290.f,290.f),Z.Z))) break;
	}
	TArray<int32> Tramos;
	// Mantener libres los dos desvíos y las tres entradas del pozo.
	for(int32 I=1;I<12;++I)
		if(I!=3 && I!=7) Tramos.Add(I);
	while(Tramos.Num() && Trampas.Num()<5)
	{
		const int32 I=Tramos[Azar.RandRange(0,Tramos.Num()-1)];
		Tramos.Remove(I);
		const FVector Sitio=(I==5 || I==8 || I==10) ? EnGaleria(I,1580,350,0) : DescansoVeta(I);
		// Reintentar cerca del descanso sin relajar la distancia a la via.
		for(int J=0;J<12;++J)
		{
			const int Margen=J==0?65:155;
			if(Colocar(Sitio+FVector(Azar.RandRange(-Margen,Margen),Azar.RandRange(-Margen,Margen),0))) break;
		}
	}
	#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("MinasTiempoQA")) && FParse::Param(FCommandLine::Get(),TEXT("ValidarVeta"))
		&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && Trampas.Num()==5)
	{
		for(int I=0;I<5;++I)
		{
			Trampas[I].Pos=SitioMinaQA(I);
			Trampas[I].Modelo->SetRelativeLocation(Trampas[I].Pos);
		}
		// PRUEBA: pared entre la quinta mina y una cápsula dentro del radio.
		auto* Pared=NewObject<UBoxComponent>(this,TEXT("CoberturaMinaQA"));
		Pared->SetupAttachment(Raiz);
		Pared->SetRelativeLocation(SitioMinaQA(4)+FVector(75,0,100));
		Pared->InitBoxExtent(FVector(5,140,100));
		Pared->SetCollisionProfileName(TEXT("BlockAll"));
		Pared->SetHiddenInGame(true);
		Pared->RegisterComponent();
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRescate")) && FParse::Param(FCommandLine::Get(),TEXT("ValidarVeta"))
		&& FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && Trampas.Num())
	{
		auto& Peligro=Trampas[0];
		Peligro.Pos=FVector(13240,240,-3000);
		Peligro.Modelo->SetRelativeLocation(Peligro.Pos);
		UE_LOG(LogTemp,Display,TEXT("RESCATE_MINA lista=1"));
	}
#endif
	UE_LOG(LogTemp,Display,TEXT("BOTIN_VETA cofres=%d trampas=%d"),Cofres.Num(),Trampas.Num());
}

#include "Ascensor.inl"
#include "Sondeo.inl"
#include "Sima.inl"
#include "HistoriaVeta.inl"
#include "RepartoVeta.inl"
#include "Guia.inl"
void APlanetaMinas::SincronizarMaquinas(FIntVector D)
{
	if(!PisoElevador || !BrocaMovil) return;
	const int32 Desde=D.X/5, Hasta=D.X%5;
	if(D.X>0 && D.X<25 && Desde!=Hasta && (PisoOrigen!=Desde || PisoDestino!=Hasta || EnMarcha || D.Y<8000))
	{
		if(!EnMarcha || PisoOrigen!=Desde || PisoDestino!=Hasta) IniciarViaje(Desde,Hasta);
		AvanceElevador=double(D.Y)/8000.;
		MoverElevador(0);
	}
	if(D.Z>=0)
	{
		if(SegundosSondeo<0)
		{
			Pulsador.M->SetRelativeLocation(FVector(0,0,-12));
			if(D.Z<60000) IniciarMotor(D.Z*.001f);
			else FracturaOida=true;
		}
		if(D.Z>=60000 && !FracturaOida) RomperGeoda();
		SegundosSondeo=D.Z*.001f;
	}
}


void APlanetaMinas::ConstruirEncuentros()
{
	if(!bPozo) return;
	auto* Cubo=MallaMinas(TEXT("Cube"));
	auto* Acero=Lote(TEXT("Refugio"),Cubo,FLinearColor(.065f,.12f,.17f),0,.54f,.56f,true).M;
	auto* Laton=Lote(TEXT("Herrajes"),Cubo,FLinearColor(.89f,.32f,.055f),.12f,.56f,.4f,false).M;
	auto* Faro=Lote(TEXT("Guias"),Cubo,FLinearColor(.025f,.88f,.76f),2,0,.38f,false).M;
	PisoArena=Lote(TEXT("Iris"),Cubo,FLinearColor(.038f,.065f,.11f),0,.78f,.39f,false);
	BronceArena=Lote(TEXT("Anclas"),Cubo,FLinearColor(.68f,.29f,.08f),0,.71f,.38f,false);
	PulsoArena=Lote(TEXT("Resonancia"),Cubo,FLinearColor(.05f,1,.88f),3,0,.34f,false);
	// La pasarela del sector 16 forma parte del viaducto continuo de SM_M_Pozo.
	MontarAscensor();
	MontarSondeo();
	MontarSima();
	MontarHistoria();
	MontarGuia();
	EncuentrosListos=true;
	if(GConfig && PerfilLlaves())
		for(int32 I=0;I<3;++I)
		{
			GConfig->GetInt(TEXT("JeanErick.Arsenal"),*FString::Printf(TEXT("Llave%d"),I),Llaves[I],GGameUserSettingsIni);
			Llaves[I]=FMath::Clamp(Llaves[I],0,9999);
		}
	const FVector D=DesfaseGruta();
	// Refuerzos de la cámara final y una línea de luz hacia la salida.
	for(float S : {-1.f,1.f})
	{
		for(int32 I=0;I<3;++I)
		{
			const FVector PieNido=D+FVector(8660+705*I,S*1210,-700);
			CajaMinas(Acero,PieNido+FVector(0,0,108),FVector(690,52,302));
			CajaMinas(Laton,PieNido+FVector(0,0,272),FVector(690,67,26));
			CajaMinas(Faro,PieNido+FVector(0,-S*31,210),FVector(437,12,10));
		}
		Luz(D+FVector(9540,S*617,-270),S<0 ? FLinearColor(.68f,.085f,.49f) : FLinearColor(.12f,.65f,.81f),57,1070);
	}

}

// Los anclajes coinciden con el recorrido jugable. Probar apoyos y espacio
// de cápsula en la geometría real antes de ocupar cada lugar.
bool APlanetaMinas::LugarFauna(FVector& Pie,float Radio) const
{
	const FTransform T=GetActorTransform();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(FaunaVeta),false);
	for(const auto& C:Cofres) if(FVector::Dist(Pie,C.Pos)<330) return false;
	for(const auto& Mina:Trampas) if(FVector::Dist(Pie,Mina.Pos)<245) return false;
	for(const auto& M:Monstruos)
		if(M.IsValid() && M->EstaVivo() && FVector::Dist(M->GetActorLocation(),T.TransformPosition(Pie))<355) return false;
	FVector Centro=Pie;
	for(const FVector& Delta : {FVector::ZeroVector,FVector(Radio,0,0),FVector(-Radio,0,0),FVector(0,Radio,0),FVector(0,-Radio,0)})
	{
		const FVector W=T.TransformPosition(Pie+Delta);
		FHitResult H;
		if(!GetWorld()->LineTraceSingleByChannel(H,W+FVector(0,0,100),W-FVector(0,0,132),ECC_Visibility,Q)
			|| H.bStartPenetrating || H.ImpactNormal.Z<.86f || !SoporteVeta(H)) return false;
		const FVector Local=T.InverseTransformPosition(H.ImpactPoint);
		if(FMath::Abs(Local.Z-Pie.Z)>67) return false;
		if(Delta.IsNearlyZero()) Centro=Local;
		else if(FMath::Abs(Local.Z-Centro.Z)>28) return false;
	}
	Pie=Centro;
	const float Alto=Radio>80 ? 158.f : 105.f;
	return !GetWorld()->OverlapBlockingTestByChannel(T.TransformPosition(Pie+FVector(0,0,Alto+26)),
		FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radio,Alto),Q);
}

bool APlanetaMinas::CrearFauna(FVector Centro,int32 Nivel,bool Refuerzo)
{
	for(int32 I=0;I<9;++I)
	{
		const float Radio=I<3?48.f:230.f;
		FVector Pos=Centro+FVector(AzarFauna.FRandRange(-Radio,Radio),AzarFauna.FRandRange(-Radio,Radio),0);
		if(FVector::Dist(Pos,Plataforma)<2200 || Pos.X>23950 || Pos.X<-11900) continue;
		const FVector Punto=GetActorTransform().TransformPosition(Pos);
		bool Ocupado=Carretilla.IsValid() && FVector::Dist(Punto,Carretilla->GetActorLocation())<345;
		for(auto It=GetWorld()->GetPlayerControllerIterator();It && !Ocupado;++It)
			if(APawn* Jugador=It->IsValid()?It->Get()->GetPawn():nullptr)
				Ocupado=FVector::Dist(Jugador->GetActorLocation(),Punto)<(Refuerzo?1080:760);
		if(Ocupado) continue;
		if((bDormida && FVector::Dist(Pos,ArenaIria)<550) || !LugarFauna(Pos,56)) continue;
		const int32 ClaseId=AzarFauna.RandRange(0,2);
		UClass* Clase=ClaseId==0 ? AMonstruoPrueba::StaticClass() : ClaseId==1 ? AFundidorVeta::StaticClass() : APolillaVeta::StaticClass();
		const FVector W=GetActorTransform().TransformPosition(Pos+FVector(0,0,40));
		if(ClaseId==2 && GetWorld()->SweepTestByChannel(W+FVector(0,0,10),W+FVector(0,0,155),
			FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(38,46))) continue;
		FActorSpawnParameters Datos;
		Datos.Owner=this;
		Datos.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Clase,W,FRotator(0,AzarFauna.FRandRange(-180.f,180.f),0),Datos);
		if(!M) continue;
		M->EscalarNivel(Nivel);
		if(bPacifico) M->PausarHostilidad(true);
		Monstruos.Add(M);
		UE_LOG(LogTemp,Verbose,TEXT("FAUNA pos=%s clase=%d refuerzo=%d"),*Pos.ToString(),ClaseId,Refuerzo);
		return true;
	}
	return false;
}

// Iris de un antiguo perforador. El piso real sigue proporcionando el apoyo.
void APlanetaMinas::MontarArena()
{
	for(auto* L : {PisoArena.M,BronceArena.M,PulsoArena.M}) L->ClearInstances();
	if(PulsoArena.Mat) PulsoArena.Mat->SetVectorParameterValue(TEXT("EmissiveColor"),FLinearColor(.04f,.92f,1));
	for(int I=0;I<32;++I)
	{
		const FRotator R(0,I*11.25,0);
		// Ajustar cada sector a la roca sin crear escalones físicos.
		auto Apoyo=[&](double D){
			FHitResult Hit;
			const FVector W=GetActorTransform().TransformPosition(ArenaIria+R.Vector()*D);
			if(GetWorld()->LineTraceSingleByChannel(Hit,W+FVector(0,0,70),W-FVector(0,0,70),ECC_Visibility)
				&& Hit.ImpactNormal.Z>.75f) return Hit.ImpactPoint.Z-W.Z;
			return 0.;
		};
		const double Interior=Apoyo(76),Exterior=Apoyo(259);
		auto Placa=[&](UInstancedStaticMeshComponent* M,double Radio,double H,FVector Tam){
			double Z=Radio<120 ? Interior : Exterior;
			FRotator Giro=R;
			if(Radio==164)
			{
				Z=FMath::Lerp(Interior,Exterior,88./183.);
				Giro.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Exterior-Interior,183.));
			}
			CajaMinas(M,ArenaIria+R.Vector()*Radio+FVector(0,0,Z+H),Tam,Giro);
		};
		Placa(PisoArena.M,259,-6,FVector(54,49,22));
		Placa(BronceArena.M,282,6,FVector(7,51,3));
		Placa(PulsoArena.M,244,6,FVector(5,40,3));
		Placa(PisoArena.M,76,-4,FVector(68,15,21));
		Placa(PulsoArena.M,94,8,FVector(6,16,3));
		if(I%4==0)
		{
			Placa(BronceArena.M,164,2,FVector(129,12,5));
			Placa(PisoArena.M,262,10,FVector(70,29,14));
			Placa(PulsoArena.M,262,18,FVector(38,7,3));
			Placa(BronceArena.M,52,9,FVector(52,13,7));
		}
	}
	for(int I=0;I<8;++I)
	{
		const FRotator R(0,I*45,0);
		CajaMinas(PisoArena.M,ArenaIria+R.Vector()*24+FVector(0,0,14),FVector(23,20,40),R);
		CajaMinas(BronceArena.M,ArenaIria+R.Vector()*28+FVector(0,0,37),FVector(12,22,7),R);
	}
	CajaMinas(PulsoArena.M,ArenaIria+FVector(0,0,71),FVector(37,37,37),FRotator(35.264,0,45));
	for(int I=0;I<3;++I)
	{
		const FRotator R(0,120*I,0);
		const FVector D=R.Vector();
		Trazo(BronceArena.M,ArenaIria+D*25+FVector(0,0,35),ArenaIria+D*43+FVector(0,0,78),9,9);
		Trazo(PulsoArena.M,ArenaIria+D*43+FVector(0,0,78),ArenaIria+D*37+FVector(0,0,94),5,5);
	}
}

bool APlanetaMinas::ActivarArena(APawn* P,bool Usar)
{
	if(!bDormida || bPacifico) return false;
	const FVector Centro=GetActorTransform().TransformPosition(ArenaIria+FVector(0,0,62));
	FCollisionQueryParams Q(NAME_None,false,P);
	if(FVector::Dist(P->GetActorLocation(),Centro)>182 ||
		GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),Centro,ECC_Visibility,Q)) return false;
	if(!Usar) return true;
	// Elegir un borde libre al otro lado del núcleo, nunca detrás de una pared.
	const double Yaw=(ArenaIria-GetActorTransform().InverseTransformPosition(P->GetActorLocation())).Rotation().Yaw;
	for(int I=0;I<32;++I)
	{
		FVector Pie=ArenaIria+FRotator(0,Yaw+I*137.5,0).Vector()*(I<16?435:310);
		if(!LugarFauna(Pie,112)) continue;
		const FVector W=GetActorTransform().TransformPosition(Pie+FVector(0,0,30));
		if(GetWorld()->LineTraceTestByChannel(Centro,W+FVector(0,0,80),ECC_Visibility,Q)) continue;
		const FTransform T(FRotator(0,(Centro-W).Rotation().Yaw,0),W,FVector(1.85));
		auto* M=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(AMonstruoPrueba::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if(!M) return false;
		bDormida=false;
		Guardianes[1]=M;
		M->RangoVeta=ETipoEnemigoJE::Jefe;
		M->FinishSpawning(T);
		M->EscalarNivel(FMath::Max(1,NivelActual));
		Monstruos.Add(M);
		if(PulsoArena.Mat)
		{
			PulsoArena.Mat->SetVectorParameterValue(TEXT("EmissiveColor"),FLinearColor(1,.045f,.008f));
			PulsoArena.Mat->SetScalarParameterValue(TEXT("EmissiveStrength"),2);
		}
		AudioJE::Mundo(this,TEXT("Mina_Estallido"),Centro,.56f);
		return true;
	}
	return false;
}

void APlanetaMinas::ValidarIrisQA(APawn* P)
{
	for(const auto& Sitio:SectoresQA)
	{
		ArenaIria=Sitio;
		MontarArena();
		bDormida=true;
		P->TeleportTo(GetActorTransform().TransformPosition(Sitio+FVector(0,0,105)),FRotator::ZeroRotator);
		const bool Primero=ActivarArena(P,true);
		const bool Segundo=ActivarArena(P,true);
		UE_LOG(LogTemp,Display,TEXT("SECTOR_QA %s primero=%d duplicado=%d"),*Sitio.ToString(),Primero,Segundo);
		if(auto* M=Guardianes[1].Get())
		{
			Monstruos.Remove(M);
			M->Destroy();
			Guardianes[1].Reset();
		}
	}
}

void APlanetaMinas::ReiniciarEncuentros()
{
	AzarFauna.Initialize(FGuid::NewGuid().A);
	NivelActual=0;
	ProximaOla=19.f;
	MaxJugadores=1;
	TurnoOla=0;
	bDormida=false;
	AnclasFauna.Reset();
	for(const FVector& P:PuestosMonstruosMinas)
		AnclasFauna.Add(P+(P.X>=XGruta ? DesfaseGruta():FVector::ZeroVector));
	if(bPozo)
	{
		DistribuirBotin();
		for(int32 N=0;N<12;++N) AnclasFauna.Add(DescansoVeta(N));
		for(int32 I : {5,8,10}) AnclasFauna.Add(EnGaleria(I,3640,0,550));
		AnclasFauna.Add(FVector(13800,0,-3000));
		AnclasFauna.Add(FVector(14200,0,-3000));
		// Incluir también puntos intermedios de las rectas largas.
		for(const FTramoVia& Tramo:Rieles)
		{
			const int32 N=FMath::Max(1,FMath::CeilToInt(FVector::Dist(Tramo.A,Tramo.B)/445.));
			for(int32 I=0;I<N;++I) AnclasFauna.Add(FMath::Lerp(Tramo.A,Tramo.B,(I+.5)/N));
		}
		for(double Z:{1740.,3620.})
			for(int32 Y=-3650;Y<3800;Y+=405) AnclasFauna.Add(FVector(10600,Y,Z));
		// Cinco sectores profundos, a más de 190 m de la nave. Alternativas
		// dentro del mismo sector si la tirada cae sobre maquinaria o botín.
		const FVector Sitios[]={{13950,0,-3000},{17650,0,-3700},{18850,0,-3700},{19970,0,-3700},{22030,0,-3700}};
		TArray<FVector> Opciones;
		for(const auto& Sitio:Sitios)
		{
			for(int32 J=0;J<25;++J)
			{
				FVector Candidato=Sitio+FVector((J%5-2)*150,(J/5-2)*195,0);
				if(!LugarFauna(Candidato,105)) continue;
				bool Libre=true;
				for(int K=0;K<8 && Libre;++K)
				{
					FVector Borde=Candidato+FRotator(0,45*K,0).Vector()*264;
					Libre=LugarFauna(Borde,35);
				}
				if(!Libre) continue;
				Opciones.Add(Candidato);
				break;
			}
		}
		const FVector Elegido=Opciones.IsEmpty()?Sitios[4]:Opciones[AzarFauna.RandRange(0,Opciones.Num()-1)];
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaIris"))) SectoresQA=Opciones;
		UE_LOG(LogTemp,Display,TEXT("IRIA_VETA opciones=%d lugar=%s"),Opciones.Num(),*Elegido.ToString());
		ArenaIria=Elegido;
		bDormida=true;
		Guardianes[1].Reset();
		Derrotado[0]=Derrotado[1]=false;
		MontarArena();
		CrearCentinela();
		PoblarFauna(19);
		return;
	}
	for(int32 I=AnclasFauna.Num()-1;I>0;--I) AnclasFauna.Swap(I,AzarFauna.RandRange(0,I));
	for(const auto& Ancla:AnclasFauna)
	{
		if(Monstruos.Num()>=20) break;
		CrearFauna(Ancla,1,false);
	}
}

void APlanetaMinas::Reforzar(float Dt,APawn* P,FVector Pie,int32 Jugadores)
{
	auto* K=P->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto() || !K->Zona || K->Zona()!=UKitFilo::EZona::Veta || K->ControlBloqueado() || !Contiene(P->GetActorLocation())) return;
	const int32 Nivel=K->DatosPartida()?K->DatosPartida()->NivelEnemigos():1;
	if(NivelActual!=Nivel)
	{
		NivelActual=Nivel;
		for(auto M:Monstruos) if(M.IsValid()) M->EscalarNivel(Nivel);
	}
	if(bSinNuevos) return;
	ProximaOla-=Dt;
	if(ProximaOla>0 || AnclasFauna.IsEmpty()) return;
	ProximaOla=FMath::Max(DificultadJE::Actual().OleadaMinima,DificultadJE::Actual().Oleada-Nivel)+AzarFauna.FRandRange(0.f,4.f);
	Monstruos.RemoveAll([](const auto& M){return !M.IsValid();});
	int32 Cerca=0, Total=0, Nuevos=0;
	++TurnoOla;
	const int32 Objetivo=RepartoVeta::Escalar(FMath::Min(4,2+Nivel/4),Jugadores);
	const int32 Cupo=RepartoVeta::Escalar(40,Jugadores),CupoLocal=RepartoVeta::Escalar(8,Jugadores);
	auto LejosDeTodos=[&](AActor* M){
		for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
			if(APawn* Otro=It->IsValid()?It->Get()->GetPawn():nullptr)
				if(M->GetDistanceTo(Otro)<6500) return false;
		return true;
	};
	for(auto M:Monstruos) if(M.IsValid() && M->EstaVivo() && M->Tipo()==ETipoEnemigoJE::Normal)
	{
		++Total;
		if(M->GetDistanceTo(P)<2850) ++Cerca;
	}
	// Reciclar solo fauna distante sin recompensas, nunca un guardián.
	if(Total+Objetivo>Cupo && Cerca<CupoLocal)
	{
		for(auto& M:Monstruos)
		{
			if(Total+Objetivo<=Cupo) break;
			if(M.IsValid() && M->EstaVivo() && M->Tipo()==ETipoEnemigoJE::Normal && LejosDeTodos(M.Get()))
			{
				M->Destroy();
				--Total;
			}
		}
	}
	const int32 Arranque=AzarFauna.RandRange(0,AnclasFauna.Num()-1);
	for(int32 J=0;J<AnclasFauna.Num()+14 && Nuevos<Objetivo && Cerca+Nuevos<CupoLocal && Total+Nuevos<Cupo;++J)
	{
		const float Angulo=AzarFauna.FRandRange(-PI,PI);
		const FVector A=J<14 ? Pie+FVector(FMath::Cos(Angulo),FMath::Sin(Angulo),0)*AzarFauna.FRandRange(1390.f,1530.f)
			: AnclasFauna[(J+Arranque)%AnclasFauna.Num()];
		const double Dist=FVector::Dist2D(Pie,A);
		if(Dist<1360 || Dist>2060 || FMath::Abs(A.Z-Pie.Z)>390) continue;
		if(FVector::DotProduct(P->GetControlRotation().Vector(),GetActorTransform().TransformVector((A-Pie).GetSafeNormal2D()))>.62 && J<12) continue;
		if(CrearFauna(A,Nivel,true)) ++Nuevos;
	}
	UE_LOG(LogTemp,Display,TEXT("OLA_VETA nivel=%d vivos=%d cerca=%d nuevos=%d"),Nivel,Total,Cerca,Nuevos);
}

void APlanetaMinas::ActualizarEncuentros(float Dt)
{
	if(!EncuentrosListos) return;
	if(bPozo) ActualizarPatrulla(Dt);
	if(FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
	{
		if(bPozo && GetNetMode()!=NM_Client) ProcesarTrampas(Dt);
		return;
	}
	APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
	if(!P) return;
	const FVector Pie=GetActorTransform().InverseTransformPosition(P->GetActorLocation()-FVector(0,0,P->GetSimpleCollisionHalfHeight()));
	if(auto* Kit=P->FindComponentByClass<UKitFilo>();Kit && Kit->EstaMuerto()) return;
	if(bDormida && PulsoArena.Mat)
		PulsoArena.Mat->SetScalarParameterValue(TEXT("EmissiveStrength"),3.2f+1.8f*FMath::Sin(Tiempo*3.4f));
	if(!bPozo && !bPacifico && Pie.Z>CotaPaso) Reforzar(Dt,P,Pie);
	for(auto& C:Cofres) if(C.Abierto && !C.Recogido)
	{
		C.DesdeApertura+=Dt;
		const float T=FMath::Min(C.DesdeApertura/FCofreVeta::DuracionApertura,1.f);
		// La cámara mira por encima del hombro. Elevar la pieza sobre la tapa
		// sin acercarla a la cápsula del jugador ni desplazarla hacia el carril.
		const float Subida=1.f-FMath::Square(1.f-T);
		// El cálculo de espacio libre reserva 9 cm para la oscilación.
		const float Altura=FMath::Min(C.AlturaPremio+9.f,FMath::Lerp(86.f,C.AlturaPremio,Subida)+
			Subida*(12.f*FMath::Sin(T*UE_PI)+4.f*FMath::Sin(C.DesdeApertura*3.f)));
		const FVector Centro=C.Pos+FVector(0,0,Altura);
		if(auto* M=C.Premio.Get())
		{
			const FRotator R(0,(C.Frente-C.Pos).Rotation().Yaw+38.f*C.DesdeApertura,0);
			const FVector Origen=M->GetSkeletalMeshAsset()->GetBounds().Origin;
			M->SetRelativeLocationAndRotation(Centro-R.RotateVector(Origen*M->GetRelativeScale3D()),R);
			if(auto* L=C.LuzPremio.Get())
			{
				const FVector HaciaAcceso=(C.Frente-C.Pos).GetSafeNormal2D();
				L->SetRelativeLocation(Centro+HaciaAcceso*54.+FVector(0,0,27));
			}
			if(auto* Halo=C.HaloPremio.Get())
			{
				// Inclinar hacia el acceso para separar el arco superior del sombrero.
				// La orla de Blender alcanza 135 cm de radio y 8 cm de relieve.
				const double Radio=.46*Subida;
				const double Abajo=7.*Subida;
				const FQuat Plano=FRotator(-30,(C.Frente-C.Pos).Rotation().Yaw,0).Quaternion();
				const FQuat Giro(FVector::UpVector,FMath::DegreesToRadians(-52.*C.DesdeApertura));
				Halo->SetRelativeLocationAndRotation(Centro-FVector(0,0,Abajo),Plano*Giro);
				Halo->SetRelativeScale3D(FVector(Radio,Radio,Radio*2.2));
			}
		}
	}
	for(int32 I=Sueltas.Num()-1;I>=0;--I)
	{
		auto& L=Sueltas[I];
		const FVector W=GetActorTransform().TransformPosition(L.Pos);
		L.Modelo->SetRelativeLocationAndRotation(L.Pos+FVector(0,0,6*FMath::Sin(Tiempo*3)),FRotator(0,Tiempo*85,0));
		if(FVector::DistSquared(P->GetActorLocation(),W)>FMath::Square(164.)) continue;
		// La muestra física de la misma baja suele quedar justo debajo de la llave.
		// Comprobar la geometría del mundo sin tratar el botín como una pared.
		FCollisionObjectQueryParams Obstaculos;
		Obstaculos.AddObjectTypesToQuery(ECC_WorldStatic);
		Obstaculos.AddObjectTypesToQuery(ECC_WorldDynamic);
		if(GetWorld()->LineTraceTestByObjectType(P->GetActorLocation(),W,Obstaculos,FCollisionQueryParams(NAME_None,false,P))) continue;
		++Llaves[L.Grado];
		GuardarLlaves();
		AudioJE::Mundo(this,TEXT("Objetos_Llave"),W);
		L.Modelo->DestroyComponent();
		Sueltas.RemoveAtSwap(I);
	}
	for(int I=0;I<2;++I)
		if(!bPacifico && (I==0 || !bDormida) && !Derrotado[I] && (!Guardianes[I].IsValid() || !Guardianes[I]->EstaVivo()))
		{
			Derrotado[I]=true;
		}
	ProcesarTrampas(Dt);
}

// XYZ local y W = 0 intacta, positivo segundos de mecha, -1 consumida. El cliente solo anima.
void APlanetaMinas::ProcesarTrampas(float Dt,const TArray<FVector4>* Replica)
{
	if(Replica)
	{
		bool Nuevo=Replica->Num()!=Trampas.Num();
		for(int I=0;!Nuevo && I<Trampas.Num();++I)
			Nuevo=!Trampas[I].Pos.Equals(FVector((*Replica)[I]),.01);
		if(Nuevo)
		{
			for(auto& T:Trampas)
			{
				if(T.Modelo.IsValid()) T.Modelo->DestroyComponent();
					}
			Trampas.Reset();
			for(const FVector4& Estado:*Replica)
			{
				CrearTrampa(FVector(Estado));
				if(Estado.W<0)
				{
					Trampas.Last().Modelo->SetVisibility(false);
					Trampas.Last().Reloj=-1;
				}
			}
		}
	}
	for(int ITrampa=0;ITrampa<Trampas.Num();++ITrampa)
	{
		auto& T=Trampas[ITrampa];
		if(T.Reloj<0) continue;
		TArray<APawn*,TInlineAllocator<2>> Alcanzados;
		const double Estado=Replica?(*Replica)[ITrampa].W:0;
		bool Activada=Estado!=0;
		for(int32 J=0; !Replica && J<UGameplayStatics::GetNumPlayerControllers(this); ++J)
		{
			APawn* Candidato=UGameplayStatics::GetPlayerPawn(this,J);
			auto* Equipo=Candidato ? Candidato->FindComponentByClass<UKitFilo>() : nullptr;
			if(!Equipo || Equipo->EstaMuerto()) continue;
			const FVector Pos=GetActorTransform().InverseTransformPosition(Candidato->GetActorLocation()-FVector(0,0,Candidato->GetSimpleCollisionHalfHeight()));
			if(FMath::Abs(Pos.Z-T.Pos.Z)>=106) continue;
			const double Dist=FVector::Dist2D(Pos,T.Pos);
			Activada|=Dist<=106;
			if(Dist<=182) Alcanzados.Add(Candidato);
		}
		const FVector Centro=GetActorTransform().TransformPosition(T.Pos+FVector(0,0,24));
		if(T.Reloj==0)
		{
			if(!Activada) continue;
			AudioJE::Mundo(this,TEXT("Mina_Aviso"),Centro,.86f);
		}
		if(!Replica) T.Reloj+=Dt;
		else if(Estado<0) T.Reloj=.78f;
		else T.Reloj=FMath::Min(.77f,FMath::Max(float(Estado),T.Reloj+Dt));
		const float Frac=FMath::Min(T.Reloj/.78f,1.f);
		T.Modelo->SetRelativeLocation(T.Pos+FVector(0,0,8*Frac));
		if(Frac>=1)
		{
			T.Reloj=-1;
			T.Modelo->SetVisibility(false);
			for(APawn* Afectado : Alcanzados)
			{
				FCollisionQueryParams Q(NAME_None,false,Afectado);
				FHitResult Obstaculo;
				const bool Tapado=GetWorld()->LineTraceSingleByChannel(Obstaculo,Centro,Afectado->GetActorLocation(),ECC_Visibility,Q);
				if(!Tapado)
					if(auto* K=Afectado->FindComponentByClass<UKitFilo>()) K->RecibirGolpe(nullptr,24,true,Centro);
#if !UE_BUILD_SHIPPING
				if(FParse::Param(FCommandLine::Get(),TEXT("ValidarVeta")))
					UE_LOG(LogTemp,Display,TEXT("MINA_RAYO pos=%s cobertura=%s"),*T.Pos.ToString(),*GetNameSafe(Obstaculo.GetComponent()));
#endif
			}
			AudioJE::Mundo(this,TEXT("Mina_Estallido"),Centro,1.f);
			for(int I=0;I<6;++I)
				AEfectoTajo::Crear(GetWorld(),Centro,FRotator(0,60*I,I%2?66:8),I%2?125:182,FLinearColor(3,.52f,.044f),.32f,I%2!=0,8);
			AEfectoNiebla::Crear(GetWorld(),Centro,1.6f,.85f,18);
			// Chispas balísticas en una sola instancia de dibujo y luz sin sombras.
			auto* Chispas=NewObject<UInstancedStaticMeshComponent>(this);
			Chispas->SetupAttachment(Raiz);
			Chispas->SetRelativeLocation(T.Pos+FVector(0,0,20));
			Chispas->SetStaticMesh(MallaMinas(TEXT("Sphere")));
			Chispas->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Nave/Materiales/MI_Nave_Lampara.MI_Nave_Lampara")));
			Chispas->SetCanEverAffectNavigation(false);
			Chispas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Chispas->SetCastShadow(false);
			Chispas->RegisterComponent();
			auto* Fogon=Luz(T.Pos+FVector(0,0,86),FLinearColor(1,.21f,.024f),175,575,false);
			for(int I=0;I<26;++I) Chispas->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.06)));
			const double InicioFogon=GetWorld()->GetTimeSeconds();
			auto Temporizador=MakeShared<FTimerHandle>();
			GetWorldTimerManager().SetTimer(*Temporizador,FTimerDelegate::CreateWeakLambda(this,[this,Chispas,Fogon,InicioFogon,Temporizador](){
				const float Edad=GetWorld()->GetTimeSeconds()-InicioFogon;
				if(Edad>=.56f)
				{
					// Al borrar el reloj se destruye esta lambda con sus capturas: se usan antes y el reloj va al final.
					Chispas->DestroyComponent();
					Fogon->DestroyComponent();
					const auto Reloj=Temporizador;
					GetWorldTimerManager().ClearTimer(*Reloj);
					return;
				}
				const float Fuerza=FMath::Max(0.f,1-Edad/.33f);
				Fogon->SetIntensity(175*PotenciaLuz*Fuerza*Fuerza);
				for(int I=0;I<26;++I)
				{
					const FVector V=FRotator(14+(I*37)%64,I*137.5,0).Vector()*(345+I%7*60);
					const FVector Pos=Edad*V-FVector(0,0,610*Edad*Edad);
					const float K=FMath::Max(0.f,1-Edad/.56f);
					Chispas->UpdateInstanceTransform(I,FTransform((V-FVector(0,0,1220*Edad)).Rotation(),Pos,FVector(.32,.047,.047)*K),false,I==25,true);
				}
			}),.022f,true);
		}
	}
}

bool APlanetaMinas::UsarCofre(APawn* P,bool Usar,FString& Ayuda,FString& Premio,int32& Creditos)
{
	auto* Equipo=P->FindComponentByClass<UComponenteEquipoJE>();
	auto* K=P->FindComponentByClass<UKitFilo>();
	if(!Equipo || !K || K->EstaMuerto()) return false;
	if(ActivarArena(P,Usar)) return true;
	for(auto& C : Cofres)
	{
		const FVector Pos=GetActorTransform().TransformPosition(C.Pos);
		if(C.Recogido || FVector::Dist(P->GetActorLocation(),Pos)>(C.Abierto?257:213)) continue;
		if(GetWorld()->LineTraceTestByChannel(P->GetActorLocation(),Pos+FVector(0,0,114),ECC_Visibility,FCollisionQueryParams(NAME_None,false,P))) continue;
		auto* E=Equipo->PiezaVeta(C.Id);
		if(!E) continue;
		if(C.Abierto)
		{
			if(C.DesdeApertura<FCofreVeta::DuracionApertura)
			{
				Ayuda=TEXT("Abriendo cofre…");
				return true;
			}
			Ayuda=FString(TEXT("[E] Recoger "))+E->Nombre.ToString();
			if(C.Reliquia.IsValid()) Ayuda+=FString(TEXT(" + "))+C.Reliquia->Nombre.ToString();
			if(!Usar) return true;
			Ayuda.Reset();
			C.Recogido=true;
			if(C.LuzPremio.IsValid()) C.LuzPremio->DestroyComponent();
			if(C.HaloPremio.IsValid()) C.HaloPremio->DestroyComponent();
			if(C.Premio.IsValid()) C.Premio->DestroyComponent();
			if(Equipo->ObtenerVeta(C.Id)) Premio=FString(Equipo->Lleva(C.Id) ? TEXT("Equipado · ") : TEXT("Arsenal · "))+E->Nombre.ToString()+TEXT("\n")+E->Descripcion.ToString();
			else { Creditos+=45; Premio=TEXT("Pieza repetida · +45 cr"); }
			if(C.Reliquia.IsValid() && K->DatosPartida() && K->DatosPartida()->Ganar(C.Reliquia.Get()))
				Premio+=FString(TEXT("\n+ "))+C.Reliquia->Nombre.ToString();
			return true;
		}
		Ayuda=JE_FORMATO("%sLlave %s (%d) · %s", "%sKey %s (%d) · %s",*IdiomaJE::Tr(NumeroLlaves(C.Grado)>0 ? TEXT("[E] Abrir · ") : TEXT("Falta · ")),
			*IdiomaJE::Tr(GradoVeta(C.Grado)),NumeroLlaves(C.Grado),*IdiomaJE::Tr(E->Nombre.ToString()));
		if(!Usar || NumeroLlaves(C.Grado)<=0) return true;
		#if JE_PANEL_PRUEBAS
		if(LlavesPrueba[C.Grado]>0) --LlavesPrueba[C.Grado];
		else
#endif
		{ --Llaves[C.Grado]; }
		GuardarLlaves();
		C.Abierto=true;
		// Encargo de rescate: se cobra una sola vez por viaje, al abrir el tercer cofre. PROVISIONAL.
		int32 Rescatados=0;
		for(const auto& Otro:Cofres) Rescatados+=int32(Otro.Abierto);
		if(Rescatados==FMath::Min(3,Cofres.Num()))
		{
			Creditos+=PagoRescate;
			Premio=JE_FORMATO("Rescate de carga completo · +%d cr","Cargo recovery complete · +%d cr",PagoRescate);
			UE_LOG(LogTemp,Display,TEXT("RESCATE_PAGO %d"),PagoRescate);
		}
		const float S=C.Pos.Y>C.Acceso.Y ? 1.f : -1.f;
		LevantarTapaVeta(C.Tapa.Get(),C.Pos+FVector(0,0,61),S);
		AudioJE::Mundo(this,TEXT("Objetos_Cofre"),Pos);
		if(auto* Partida=K->DatosPartida()) C.Reliquia=Partida->ElegirAlAzar();
		if(auto* Modelo=E->Malla.LoadSynchronous())
		{
			auto* M=NewObject<USkeletalMeshComponent>(this);
			M->SetupAttachment(GetRootComponent());
			M->SetSkeletalMesh(Modelo);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCanEverAffectNavigation(false);
			// Reservar el radio de la pieza y la oscilación bajo techos bajos.
			const FVector Base=GetActorTransform().TransformPosition(C.Pos);
			FHitResult Techo;
			FCollisionQueryParams Filtro(SCENE_QUERY_STAT(TechoPremio),false,P);
			if(C.Tope.IsValid()) Filtro.AddIgnoredComponent(C.Tope.Get());
			// El arma gira sobre Z. Una línea por el centro no detecta una
			// viga que solo cubra la punta durante parte de la vuelta.
			const FVector Ext=Modelo->GetBounds().BoxExtent;
			const float Escala=43.f/FMath::Max(1.f,float(Ext.GetMax()));
			// La orla inclinada también necesita espacio en horizontal.
			const double Radio=FMath::Max(64.,Ext.Size2D()*Escala);
			const FVector Inicio=Base+FVector(0,0,95), Fin=Base+FVector(0,0,270);
			const bool Barrido=GetWorld()->SweepSingleByChannel(Techo,Inicio,Fin,FQuat::Identity,
				ECC_Visibility,FCollisionShape::MakeBox(FVector(Radio,Radio,1)),Filtro);
			// Si la caja ya toca una pared lateral, conservar la referencia central.
			// La parte superior del aro queda como máximo 33 cm por encima
			// del centro, incluso para objetos planos como los guantes.
			if(Barrido && (!Techo.bStartPenetrating ||
				GetWorld()->LineTraceSingleByChannel(Techo,Inicio,Fin,ECC_Visibility,Filtro)))
				C.AlturaPremio=FMath::Clamp(float(Techo.ImpactPoint.Z-Base.Z-FMath::Max(33.,Ext.Z*Escala))-9.f,110.f,218.f);
			M->SetRelativeScale3D(FVector(Escala));
			M->SetRelativeLocation(C.Pos+FVector(0,0,86)-Modelo->GetBounds().Origin*Escala);
			M->RegisterComponent();
			C.Premio=M;
			// Relleno local para leer el metal sin iluminar toda la galería.
			const FLinearColor Tono=C.Grado==2 ? FLinearColor(.68f,.18f,1.f) :
				C.Grado==1 ? FLinearColor(1.f,.5f,.08f) : FLinearColor(.1f,1.f,.52f);
			C.LuzPremio=Luz(C.Pos+FVector(0,0,105),FLinearColor::White*.78f+Tono*.22f,3.6f,135.f);
			C.LuzPremio->MaxDrawDistance=850.f;
			C.LuzPremio->MaxDistanceFadeRange=180.f;
			C.LuzPremio->MarkRenderStateDirty();
			if(auto* Orla=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Personajes/Eclipse/SM_Orla.SM_Orla")))
			{
				auto* Halo=NewObject<UStaticMeshComponent>(this);
				Halo->SetupAttachment(GetRootComponent());
				Halo->SetStaticMesh(Orla);
				Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Halo->SetCanEverAffectNavigation(false);
				Halo->SetCastShadow(false);
				Halo->SetRelativeLocation(C.Pos+FVector(0,0,86));
				Halo->SetRelativeScale3D(FVector(.01));
				if(auto* BaseAro=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Personajes/Siro/M_FlechaUmbral.M_FlechaUmbral")))
				{
					if(auto* Aro=Halo->CreateDynamicMaterialInstance(0,BaseAro))
					{
						Aro->SetVectorParameterValue(TEXT("Color"),Tono*48.f);
					}
				}
				Halo->RegisterComponent();
				C.HaloPremio=Halo;
			}
		}
		Ayuda=TEXT("Abriendo cofre…");
		return true;
	}
	return false;
}

void APlanetaMinas::RegistrarNahra(AActor* Jefa)
{
    if(Jefa && Matriarca.Get()==Jefa) bNahraVencida=true;
}

void APlanetaMinas::MisionesVeta(TArray<TPair<FString,bool>>& Filas) const
{
    if(Cofres.IsEmpty()) return;
    if(!BalizasHistoria.IsEmpty()) Filas.Emplace(DiarioHistoria(false),Historia==HistoriaVeta::Fin);
    const int32 Meta=FMath::Min(3,Cofres.Num());
    int32 N=0;
    for(const auto& C:Cofres) if(C.Abierto) ++N;
    if(!bPacifico)
    {
        Filas.Emplace(TEXT("Centinela del taladro"),Derrotado[0]);
        Filas.Emplace(TEXT("Iria · Profundidades"),Derrotado[1]);
    }
    Filas.Emplace(JE_FORMATO("Rescate · Cofres %d/%d · %d cr", "Recovery · Chests %d/%d · %d cr",FMath::Min(N,Meta),Meta,PagoRescate),N>=Meta);
    if(!bPacifico) Filas.Emplace(TEXT("Caza en la Sima · Nahra"),bNahraVencida);
}

FString APlanetaMinas::ObjetivoMina(bool Resumen) const
{
	if(auto* P=UGameplayStatics::GetPlayerPawn(this,0))
	{
		const FVector L=GetActorTransform().InverseTransformPosition(P->GetActorLocation());
		if(L.Z<CotaPaso && FMath::Abs(L.Y)<3000 && L.X>1800 && L.X<14300)
		{
			if(bPacifico) return TEXT("Sima · Explora las galerías (F6)");
			if(!bNidoPoblado || (Matriarca.IsValid() && Matriarca->EstaVivo()))
				return TEXT("Sima · Derrota a Nahra");
			return TEXT("Nahra derrotada · Busca el aro turquesa");
		}
	}
	if(Cofres.IsEmpty()) return {};
    if(Resumen)
    {
        if(bPacifico) return TEXT("Pacífico · F6");
        return Derrotado[0] && Derrotado[1] ? FString(TEXT("Último turno · Regresa a la nave")) : JE_FORMATO("Último turno · Guardianes %d/2", "Last shift · Guardians %d/2",int32(Derrotado[0])+int32(Derrotado[1]));
    }
	int32 N=0;
	for(const auto& C : Cofres) if(C.Abierto) ++N;
	if(bPacifico) return JE_FORMATO("Cofres %d/%d · Pacífico (F6)", "Chests %d/%d · Peaceful (F6)",N,Cofres.Num());
	return JE_FORMATO("Cofres %d/%d · %s", "Chests %d/%d · %s",N,Cofres.Num(),*IdiomaJE::Tr(!Derrotado[0] ? TEXT("Derrota al Centinela") :
		!Derrotado[1] ? TEXT("Busca a Iria en las profundidades") : TEXT("Iria derrotada · Vuelve a la nave")));
}

FVector APlanetaMinas::PuntoBotinQA(bool Trampa,float* Lado) const
{
	if(Lado && !Cofres.IsEmpty()) *Lado=Cofres[0].Pos.Y>Cofres[0].Acceso.Y ? 1.f:-1.f;
	if(Trampa && !Trampas.IsEmpty()) return Trampas[0].Pos;
	return Cofres.IsEmpty() ? FVector::ZeroVector : Cofres[0].Pos;
}

FVector APlanetaMinas::AcercarseQA(int32 Indice,float& Yaw) const
{
	namespace RV=RepartoVeta;
	for(const auto& C:Cofres)
	{
		const bool Coincide=Indice==0 || (Indice==1 ? C.Sector==RV::Alta1 || C.Sector==RV::Alta2 :
			C.Sector>=RV::Baja1 && C.Sector<=RV::Baja3);
		if(!Coincide) continue;
		Yaw=(C.Pos-C.Frente).Rotation().Yaw;
		return C.Frente;
	}
	return FVector::ZeroVector;
}

void APlanetaMinas::AbrirQA(APawn* P)
{
	if(Cofres.IsEmpty() || !P || PerfilLlaves()) return;
	int32 Pieza=INDEX_NONE;
	if(FParse::Value(FCommandLine::Get(),TEXT("PremioQA="),Pieza) && (Pieza==5 || (Pieza>=0 && Pieza<=3)))
		Cofres[0].Id=Pieza;
	for(auto& L:Llaves) L=2;
	FString Ayuda,Premio;
	int32 Saldo=0;
#if !UE_BUILD_SHIPPING
	UBoxComponent* TechoQA=nullptr;
	if(FParse::Param(FCommandLine::Get(),TEXT("TechoQA")) && FParse::Param(FCommandLine::Get(),TEXT("PruebaMinaViva")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		// Obstáculo de ensayo de visibilidad a 240 cm, sin contacto con el jugador.
		TechoQA=NewObject<UBoxComponent>(this);
		TechoQA->SetupAttachment(Raiz);
		const bool Lateral=FParse::Param(FCommandLine::Get(),TEXT("VigaQA"));
		TechoQA->SetRelativeLocation(Cofres[0].Pos+FVector(Lateral?85:0,0,245));
		TechoQA->SetBoxExtent(FVector(65,65,5));
		TechoQA->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		TechoQA->SetCollisionResponseToAllChannels(ECR_Ignore);
		TechoQA->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		TechoQA->SetCanEverAffectNavigation(false);
		TechoQA->RegisterComponent();
	}
#endif
	UsarCofre(P,true,Ayuda,Premio,Saldo);
#if !UE_BUILD_SHIPPING
	if(auto* M=Cofres[0].Premio.Get())
	{
		const FVector Ext=M->GetSkeletalMeshAsset()->GetBounds().BoxExtent*M->GetRelativeScale3D();
		UE_LOG(LogTemp,Display,TEXT("PREMIO_QA pieza=%d sector=%d extension=%s"),Cofres[0].Id,int32(Cofres[0].Sector),*Ext.ToString());
	}
	if(TechoQA) TechoQA->DestroyComponent();
#endif
	UE_LOG(LogTemp,Display,TEXT("BOTIN_ALTURA_QA abierto=%d altura=%.1f"),Cofres[0].Abierto,Cofres[0].AlturaPremio);
}

void APlanetaMinas::MedirMinaQA(APawn* P)
{
	// La mecha y la invulnerabilidad avanzan con los mismos fotogramas.
	const int32 I=Trampas.IndexOfByPredicate([](const FTrampaVeta& M){return M.Reloj==0;});
	auto* K=P?P->FindComponentByClass<UKitFilo>():nullptr;
	if(!K || I==INDEX_NONE) return;
	const float Antes=K->VidaActual();
	if(!P->TeleportTo(GetActorTransform().TransformPosition(Trampas[I].Pos+FVector(0,0,96)),FRotator::ZeroRotator)) return;
	auto Alerta=MakeShared<bool>(false);
	FTimerHandle A,B;
	GetWorldTimerManager().SetTimer(A,FTimerDelegate::CreateWeakLambda(this,[this,I,Alerta](){
		*Alerta=Trampas.IsValidIndex(I) && Trampas[I].Reloj>0;
	}),.33f,false);
	GetWorldTimerManager().SetTimer(B,FTimerDelegate::CreateWeakLambda(this,[this,I,K,Alerta,Antes](){
		if(!IsValid(K) || !Trampas.IsValidIndex(I) || !Trampas[I].Modelo.IsValid()) return;
		UE_LOG(LogTemp,Display,TEXT("VETA_QA trampa mecha=%d vida %.1f -> %.1f consumida=%d"),*Alerta,Antes,K->VidaActual(),Trampas[I].Reloj<0 && !Trampas[I].Modelo->IsVisible());
	}),.94f,false);
}

void APlanetaMinas::PruebaExpedicion(APawn* P)
{
	auto* E=P->FindComponentByClass<UComponenteEquipoJE>();
	if(!E || !Cofres.Num()) return;
	int32 FallosBotin=0;
	for(const auto& F:BotinVeta::Especies)
	{
		int32 N=0;
		for(int32 I=0;I<100;++I)
			if(const auto* D=BotinVeta::Elegir(F.Clave,I))
			{
				++N;
				if(D!=&BotinVeta::Carga[F.Indice]) ++FallosBotin;
			}
		if(N!=F.Porcentaje) ++FallosBotin;
	}
	if(BotinVeta::Elegir(TEXT("Cria"),0) || BotinVeta::Elegir(TEXT("Desconocido"),0)) ++FallosBotin;
	for(const auto& C:Cofres) if(!E->PiezaVeta(C.Id) || C.Grado!=BotinVeta::Grado[C.Id]) ++FallosBotin;
	UE_LOG(LogTemp,Display,TEXT("BOTIN_QA cofres=%d fallos=%d"),Cofres.Num(),FallosBotin);
    auto VerificarCarga=[this](bool Esperado){
        TArray<TPair<FString,bool>> Filas;
        MisionesVeta(Filas);
        const auto* Fila=Filas.FindByPredicate([](const auto& F){return F.Key.StartsWith(TEXT("Rescate · "));});
        UE_LOG(LogTemp,Display,TEXT("MISION_QA filas=%d carga=%d ok=%d"),Filas.Num(),Esperado,Fila && Fila->Value==Esperado);
    };
    VerificarCarga(false);
    ComprobarPozo();
    UE_LOG(LogTemp,Display,TEXT("VETA_QA entrada=%s enemigos=%d trampas=%d"),*E->Resumen(),Monstruos.Num(),Trampas.Num());
	int32 Saldo=0;
	for(int32 I=0;I<Trampas.Num();++I)
		UE_LOG(LogTemp,Display,TEXT("VETA_PISO %d %s"),I,*Trampas[I].Pos.ToString());
	for(auto& C : Cofres)
	{
		FString Ayuda,Premio;
		const FVector Pie=C.Frente;
		const bool Acceso=P->TeleportTo(GetActorTransform().TransformPosition(Pie+FVector(0,0,101)),FRotator(0,(C.Pos-Pie).Rotation().Yaw,0));
		FCollisionQueryParams PasoQA(NAME_None,false,P);
		for(auto M:Monstruos) if(M.IsValid()) PasoQA.AddIgnoredActor(M.Get());
		const bool Libre=!GetWorld()->SweepTestByChannel(GetActorTransform().TransformPosition(C.Acceso+FVector(0,0,105)),
			GetActorTransform().TransformPosition(Pie+FVector(0,0,105)),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(32,85),PasoQA);
		Llaves[C.Grado]=0;
		Llaves[(C.Grado+1)%3]=1;
		UsarCofre(P,true,Ayuda,Premio,Saldo);
		const bool Rechazo=!C.Abierto && Llaves[(C.Grado+1)%3]==1 && !Ayuda.IsEmpty();
		Llaves[C.Grado]=2;
		UsarCofre(P,true,Ayuda,Premio,Saldo);
		const bool EnSuelo=C.LuzPremio.IsValid() && C.HaloPremio.IsValid() && C.Premio.IsValid() && C.Reliquia.IsValid() && !C.Recogido;
		C.DesdeApertura=FCofreVeta::DuracionApertura-.01f;
		UsarCofre(P,true,Ayuda,Premio,Saldo);
		const bool Espera=!C.Recogido && Ayuda==TEXT("Abriendo cofre…");
		C.DesdeApertura=FCofreVeta::DuracionApertura;
		UsarCofre(P,false,Ayuda,Premio,Saldo);
		const bool Lista=!C.Recogido && Ayuda.StartsWith(TEXT("[E] Recoger "));
		UE_LOG(LogTemp,Display,TEXT("APERTURA_QA espera=%d lista=%d"),Espera,Lista);
		UsarCofre(P,true,Ayuda,Premio,Saldo);
		UE_LOG(LogTemp,Display,TEXT("PREMIO_QA suelo=%d recogido=%d limpio=%d"),EnSuelo,C.Recogido,!C.LuzPremio.IsValid() && !C.HaloPremio.IsValid() && !C.Premio.IsValid());
		UE_LOG(LogTemp,Display,TEXT("LLAVE_QA id=%d rechazo=%d consumo=%d"),C.Id,Rechazo,Llaves[C.Grado]==1);
		UE_LOG(LogTemp,Display,TEXT("VETA_QA cofre=%d pos=%s acceso=%d libre=%d abierto=%d"),C.Id,*C.Pos.ToString(),Acceso,Libre,C.Abierto);
	}
	if(auto* K=P->FindComponentByClass<UKitFilo>())
	{
		const float Salud=K->VidaActual();
		P->SetActorLocation(GetActorTransform().TransformPosition(FVector(6500,-3500,LimiteCaidaPozo-250.f)));
		ActualizarPlataformas(.01f);
		ActualizarPlataformas(.01f);
		UE_LOG(LogTemp,Display,TEXT("VACIO_QA perdidos=%.2f esperado=%.2f"),Salud-K->VidaActual(),K->VidaMaxima()*.25f);
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaBotin")) && bDormida)
	{
		P->SetActorLocation(GetActorTransform().TransformPosition(ArenaIria+FVector(0,0,105)));
		const bool Activa=ActivarArena(P,true);
		UE_LOG(LogTemp,Display,TEXT("ARSENAL_ARENA activa=%d"),int(Activa));
	}
	int32 BajasQA=0;
	const int32 CargasAntes=RecursosVeta.Num();
	int32 BotinInvalido=0;
	auto Mascara=[E](){
		int32 Bits=0;
		for(int32 Id=0;Id<UComponenteEquipoJE::TotalVeta;++Id) if(E->Posee(Id)) Bits|=1<<Id;
		return Bits;
	};
	const int32 EquipoAntes=Mascara();
	for(auto M : Monstruos)
	{
		if(!M.IsValid() || !M->EstaVivo()) continue;
		FInfoDanoJE Info; Info.Cantidad=99999; Info.Origen=P->GetActorLocation();
		const auto* Esperado=BotinVeta::Elegir(M->ClaveAjustes(),0);
		const int32 Antes=RecursosVeta.Num();
		M->RecibirDanoJE(Info);
		if(RecursosVeta.Num()!=Antes && (!Esperado || RecursosVeta.Num()!=Antes+1 ||
			!RecursosVeta.Last().IsValid() || RecursosVeta.Last()->Nombre!=Esperado->Nombre)) ++BotinInvalido;
		++BajasQA;
	}
	if(EquipoAntes!=Mascara()) ++BotinInvalido;
	UE_LOG(LogTemp,Display,TEXT("ESPECIE_QA muestras=%d fallos=%d"),RecursosVeta.Num()-CargasAntes,BotinInvalido);
	const int32 Generadas=Sueltas.Num();
	for(int32 I=Generadas-1;I>=0;--I)
	{
		if(!Sueltas.IsValidIndex(I)) continue;
		P->SetActorLocation(GetActorTransform().TransformPosition(Sueltas[I].Pos+FVector(0,0,25)));
		ActualizarEncuentros(.01f);
	}
	UE_LOG(LogTemp,Display,TEXT("BOTIN_BAJAS total=%d llaves=%d recogidas=%d"),BajasQA,Generadas,Generadas-Sueltas.Num());
	PerderLlaves();
	UE_LOG(LogTemp,Display,TEXT("MUERTE_QA llaves=%d"),Llaves[0]+Llaves[1]+Llaves[2]+Sueltas.Num());
	P->SetActorLocation(GetActorTransform().TransformPosition(FVector(-1430,0,110)));
	if(auto* Kit=P->FindComponentByClass<UKitFilo>(); Kit && Kit->DatosPartida())
	{
		Kit->DatosPartida()->AvanzarExpedicion(92);
		Reforzar(26,P,FVector(-1430,0,0));
	}
	for(int32 I=0;I<3;++I) E->AlternarEspada(true);
	E->AlternarArmadura(true);
	UE_LOG(LogTemp,Display,TEXT("VETA_QA sin placas=%s"),*E->Resumen());
	E->AlternarArmadura(true);
	VerificarCarga(true);
	UE_LOG(LogTemp,Display,TEXT("VETA_QA fin=%s cr=%d equipo=%s"),*ObjetivoMina(),Saldo,*E->Resumen());
}
