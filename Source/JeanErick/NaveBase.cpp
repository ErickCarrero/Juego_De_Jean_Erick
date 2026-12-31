#include "NaveBase.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "AudioJE.h"
#include "Forja.h"
#include "IdiomaJE.h"
#include "ArteOrbital.h"

#include "MuestraVendible.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/StaticMeshComponent.h"
#include "Sound/SoundBase.h"
#include "EfectosFab.h"

namespace
{
	// Medidas (locales, origen en el centro del piso, +X hacia la cabina).
	// El casco no es una caja: el corte es un octagono (esquinas biseladas abajo y
	// sobre todo arriba), con arcos dorados entre los muebles, un puente elevado al frente
	// con rampa, y un ventanal inclinado en la cabina.
	constexpr float BL = ANaveBase::Largo * 0.5f;
	constexpr float BA = ANaveBase::Ancho * 0.5f;
	constexpr float BH = ANaveBase::Alto;
	constexpr float BisAbajo = 60.f;
	constexpr float BisArriba = 160.f;
	constexpr float AltoPuente = 80.f;
	constexpr float XPuente = BL - 560.f;   // donde empieza el puente
	constexpr float XRampa = XPuente - 200.f;

	const FVector PosConsola(BL - 260.f, 0.f, AltoPuente);
	const FVector PosEscotilla(-BL + 140.f, 0.f, 0.f);
	const FVector PosCasillero(-400.f, -BA, 0.f);
	// Dos pórticos completos entre los ojos de buey, los muebles y la rampa.
	// El tramo central se refuerza solo en el techo.
	constexpr float Porticos[] = {-647.f,225.f};
	constexpr float EscalaPortico=.78f;
	const FVector PosArmadura(-430.f, BA - 140.f, 0.f);
	const FVector PosArmas(-20.f, BA, 0.f);
	const FVector PosHolo(-150.f, 0.f, 0.f);

	// Bahia de instalaciones: ranuras en la pared izquierda del puente, mirando hacia adentro (+Y).
	constexpr float XBahia0 = XPuente + 48.f;
	constexpr float PasoBahia = 82.f;

	// Papel de cada pieza de un modulo instalado (que material lleva).
	enum ERolParte : uint8 { RCuerpo, ROro, RGrafito, RAcento, ROculta };
	struct FParte
	{
		int32 Malla;      // 0 cubo, 1 cilindro, 2 esfera
		FVector Centro;   // relativo a la base del modulo (encima del pedestal)
		FVector Tam;      // cm
		FRotator Giro;
		ERolParte Rol;
	};
	TArray<FParte> PartesDe(EFormaMejoraNaveJE Forma)
	{
		const FRotator Z = FRotator::ZeroRotator;
		switch (Forma)
		{
		case EFormaMejoraNaveJE::Botas:
			return {
				{ 0, FVector(-14.f, -2.f, 30.f), FVector(18.f, 20.f, 40.f), Z, RCuerpo },
				{ 0, FVector(14.f, -2.f, 30.f), FVector(18.f, 20.f, 40.f), Z, RCuerpo },
				{ 0, FVector(0.f, 6.f, 6.f), FVector(54.f, 36.f, 12.f), Z, RGrafito },
				{ 0, FVector(0.f, -14.f, 16.f), FVector(46.f, 4.f, 10.f), Z, RAcento },
				{ 0, FVector(0.f, 1.f, 46.f), FVector(52.f, 24.f, 5.f), Z, ROro } };
		case EFormaMejoraNaveJE::Resortes:
			return {
				{ 1, FVector(0.f, 0.f, 6.f), FVector(48.f, 48.f, 12.f), Z, RGrafito },
				{ 1, FVector(0.f, 0.f, 40.f), FVector(20.f, 20.f, 56.f), Z, ROro },
				{ 1, FVector(0.f, 0.f, 72.f), FVector(44.f, 44.f, 8.f), Z, RCuerpo },
				{ 1, FVector(0.f, 0.f, 30.f), FVector(32.f, 32.f, 3.f), Z, RAcento },
				{ 1, FVector(0.f, 0.f, 52.f), FVector(32.f, 32.f, 3.f), Z, RAcento } };
		case EFormaMejoraNaveJE::Linterna:
			return {
				{ 2, FVector(0.f, 0.f, 42.f), FVector(44.f, 44.f, 46.f), Z, RCuerpo },
				{ 0, FVector(0.f, 19.f, 44.f), FVector(30.f, 8.f, 11.f), Z, RAcento },
				{ 0, FVector(17.f, 4.f, 66.f), FVector(13.f, 22.f, 12.f), Z, RGrafito },
				{ 1, FVector(17.f, 16.f, 66.f), FVector(10.f, 10.f, 4.f), FRotator(0.f, 0.f, 90.f), RAcento },
				{ 1, FVector(0.f, 0.f, 9.f), FVector(16.f, 16.f, 18.f), Z, ROro } };
		case EFormaMejoraNaveJE::Escaner:
			return {
				{ 1, FVector(0.f, 0.f, 36.f), FVector(9.f, 9.f, 56.f), Z, RGrafito },
				{ 2, FVector(0.f, 4.f, 68.f), FVector(50.f, 12.f, 50.f), Z, RCuerpo },
				{ 0, FVector(0.f, 0.f, 8.f), FVector(40.f, 34.f, 16.f), Z, RGrafito },
				{ 2, FVector(0.f, 14.f, 68.f), FVector(9.f, 9.f, 9.f), Z, RAcento },
				{ 1, FVector(0.f, 0.f, 17.f), FVector(30.f, 30.f, 3.f), Z, ROro } };
		case EFormaMejoraNaveJE::Jaula:
			return {
				{ 0, FVector(0.f, 0.f, 4.f), FVector(58.f, 48.f, 8.f), Z, RGrafito },
				{ 0, FVector(0.f, 0.f, 76.f), FVector(58.f, 48.f, 6.f), Z, ROro },
				{ 0, FVector(0.f, 0.f, 40.f), FVector(52.f, 42.f, 64.f), Z, RAcento },
				{ 2, FVector(0.f, 0.f, 28.f), FVector(22.f, 22.f, 20.f), Z, RCuerpo },
				{ 0, FVector(0.f, 0.f, 82.f), FVector(20.f, 20.f, 6.f), Z, RCuerpo } };
		default:
			return {
				{ 0, FVector(0.f, 0.f, 30.f), FVector(46.f, 38.f, 60.f), Z, RCuerpo },
				{ 0, FVector(0.f, 0.f, 44.f), FVector(50.f, 42.f, 5.f), Z, ROro },
				{ 0, FVector(0.f, 0.f, 64.f), FVector(32.f, 26.f, 8.f), Z, RGrafito },
				{ 0, FVector(0.f, 20.f, 26.f), FVector(28.f, 2.f, 26.f), Z, RAcento },
				{ 0, FVector::ZeroVector, FVector(1.f), Z, ROculta } };
		}
	}

	float Suave(float T)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	FVector Casilla(int32 i)
	{
		const int32 Fila = i / 3;
		const int32 Col = i % 3;
		return PosCasillero + FVector((Col - 1) * 125.f, 62.f, 74.f + Fila * 100.f);
	}

	// Vertices del corte (Y, Z) en orden.
	TArray<FVector2D> Corte(float Encoger = 0.f)
	{
		const float W = BA - Encoger;
		const float Hh = BH - Encoger;
		const float Z0 = Encoger;
		return {
			FVector2D(-(W - BisAbajo), Z0), FVector2D(W - BisAbajo, Z0), FVector2D(W, Z0 + BisAbajo), FVector2D(W, Hh - BisArriba),
			FVector2D(W - BisArriba, Hh), FVector2D(-(W - BisArriba), Hh), FVector2D(-W, Hh - BisArriba), FVector2D(-W, Z0 + BisAbajo) };
	}
}

ANaveBase::ANaveBase()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cil(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Casco = Pieza(TEXT("Casco"), Cubo.Object, TEXT("MI_Nave_Casco"), true);
	Piso = Pieza(TEXT("Piso"), Cubo.Object, TEXT("MI_Nave_PisoNave"), true);
	Metal = Pieza(TEXT("Metal"), Cubo.Object, TEXT("MI_Nave_Grafito"), true);
	MetalCil = Pieza(TEXT("MetalCil"), Cil.Object, TEXT("MI_Nave_Grafito"), true);
	Consola = Pieza(TEXT("Consola"), Cubo.Object, TEXT("MI_Nave_Computadora"), true);
	Pantalla = Pieza(TEXT("Pantalla"), Cubo.Object, TEXT("MI_Nave_Pantalla"), false);
	Espacio = Pieza(TEXT("Espacio"), Cubo.Object, TEXT("MI_Nave_Espacio"), false);
	Luz = Pieza(TEXT("Luz"), Cubo.Object, TEXT("MI_Nave_LuzNave"), false);
	LuzCil = Pieza(TEXT("LuzCil"), Cil.Object, TEXT("MI_Nave_LuzNave"), false);
	LuzSuave = Pieza(TEXT("LuzSuave"), Cubo.Object, TEXT("MI_Nave_LuzSuave"), false);
	Armadura = Pieza(TEXT("Armadura"), Cubo.Object, TEXT("MI_Nave_Armadura"), false);
	ArmaduraEsf = Pieza(TEXT("ArmaduraEsf"), Esf.Object, TEXT("MI_Nave_Armadura"), false);
	Madera = Pieza(TEXT("Cajas"), Cubo.Object, TEXT("MI_Nave_Bodega"), true);
	Oro = Pieza(TEXT("Oro"), Cubo.Object, TEXT("MI_Nave_Oro"), false);
	OroCil = Pieza(TEXT("OroCil"), Cil.Object, TEXT("MI_Nave_Oro"), false);
	Vidrio = Pieza(TEXT("Vidrio"), Cubo.Object, TEXT("MI_Nave_VidrioNave"), false);
	VidrioCil = Pieza(TEXT("VidrioCil"), Cil.Object, TEXT("MI_Nave_VidrioNave"), true);
	for (UInstancedStaticMeshComponent* P : { Luz.Get(), LuzCil.Get(), LuzSuave.Get(), Pantalla.Get(), Espacio.Get(), Vidrio.Get(), VidrioCil.Get() })
	{
		P->SetCastShadow(false);
	}

	// Planeta holografico de la consola del centro.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Holo(TEXT("/Game/Nave/Materiales/MI_Nave_Holo.MI_Nave_Holo"));
	Holograma = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Holograma"));
	Holograma->SetupAttachment(Raiz);
	Holograma->SetStaticMesh(Esf.Object);
	Holograma->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f));
	Holograma->SetRelativeScale3D(FVector(1.1f));
	Holograma->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Holograma->SetCastShadow(false);
	if (Holo.Succeeded())
	{
		Holograma->SetMaterial(0, Holo.Object);
	}
	LuzHolograma = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzHolograma"));
	LuzHolograma->SetupAttachment(Raiz);
	LuzHolograma->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f));
	LuzHolograma->SetIntensityUnits(ELightUnits::Candelas);
	LuzHolograma->SetIntensity(8.f);
	LuzHolograma->SetAttenuationRadius(550.f);
	LuzHolograma->SetCastShadows(false);

	// Luces del techo: frias y suaves (el brillo fuerte lo ponen las tiras y los exhibidores).
	for (int32 i = 0; i < 4; ++i)
	{
		UPointLightComponent* P = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("LuzTecho%d"), i + 1));
		P->SetupAttachment(Raiz);
		P->SetIntensityUnits(ELightUnits::Candelas);
		P->SetIntensity(8.f);
		P->SetLightColor(FLinearColor(0.75f, 0.88f, 1.0f));
		P->SetAttenuationRadius(800.f);
		P->SetSourceRadius(40.f);
		Luces.Add(P);
	}

	// Focos del exhibidor de armadura: dos desde el piso y uno de contraluz.
	for (int32 i = 0; i < 3; ++i)
	{
		USpotLightComponent* F = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("FocoArmadura%d"), i + 1));
		F->SetupAttachment(Raiz);
		F->SetIntensityUnits(ELightUnits::Candelas);
		F->SetIntensity(i < 2 ? 30.f : 60.f);
		F->SetLightColor(i < 2 ? FLinearColor(0.85f, 0.93f, 1.0f) : FLinearColor(0.3f, 0.8f, 1.0f));
		F->SetAttenuationRadius(600.f);
		F->SetInnerConeAngle(10.f);
		F->SetOuterConeAngle(24.f);
		Focos.Add(F);
	}

	auto Cartel = [this](const TCHAR* Nombre, float Tam)
	{
		UTextRenderComponent* T = CreateDefaultSubobject<UTextRenderComponent>(Nombre);
		T->SetupAttachment(Raiz);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(Tam);
		T->SetTextRenderColor(FColor(150, 230, 255));
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Carteles.Add(T);
		return T;
	};
	Cartel(TEXT("CartelTerminal"), 26.f)->SetText(FText::FromString(TEXT("MEJORAS DE LA NAVE")));
	Cartel(TEXT("CartelEscotilla"), 30.f)->SetText(FText::FromString(TEXT("A LA TIENDA")));
	Cartel(TEXT("CartelArmadura"), 26.f)->SetText(FText::FromString(TEXT("ARMADURA")));
	Cartel(TEXT("CartelArmas"), 26.f)->SetText(FText::FromString(TEXT("ARMAS")));
	Cartel(TEXT("CartelMundo"), 24.f)->SetText(FText::FromString(TEXT("")));
	CartelCasillero = Cartel(TEXT("CartelCasillero"), 26.f);
	CartelCasillero->SetText(FText::FromString(TEXT("CASILLERO")));
	// Carteles[6]: titulo de la bahia.
	Cartel(TEXT("CartelBahia"), 20.f)->SetText(FText::FromString(TEXT("BAHIA DE INSTALACIONES")));

	MallaCubo = Cubo.Object;
	MallaCil = Cil.Object;
	MallaEsf = Esf.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Brillo(TEXT("/Game/Personajes/Filo/Efectos/M_Filo_Brillo.M_Filo_Brillo"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MArm(TEXT("/Game/Nave/Materiales/MI_Nave_Armadura.MI_Nave_Armadura"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MOro(TEXT("/Game/Nave/Materiales/MI_Nave_Oro.MI_Nave_Oro"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MGraf(TEXT("/Game/Nave/Materiales/MI_Nave_Grafito.MI_Nave_Grafito"));
	MatBrillo = Brillo.Object;
	MatArmadura = MArm.Object;
	MatOro = MOro.Object;
	MatGrafito = MGraf.Object;
	CrearBahia();

	// Ambiente: dos anillos que giran alrededor del planeta y el haz del proyector.
	auto CrearHolo = [this](const TCHAR* Nombre, UStaticMesh* Malla)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Malla);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		if (MatBrillo)
		{
			C->SetMaterial(0, MatBrillo);
		}
		return C;
	};
	AnilloHolo = CrearHolo(TEXT("AnilloHolo"), Cil.Object);
	AnilloHolo2 = CrearHolo(TEXT("AnilloHolo2"), Cil.Object);
	HazHolo = CrearHolo(TEXT("HazHolo"), Cil.Object);

	// Camara que filma solo el planeta para la pantalla de rumbo (se enciende al abrir esa pestana).
	CamaraHolo = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CamaraHolo"));
	CamaraHolo->SetupAttachment(Raiz);
	CamaraHolo->bCaptureEveryFrame = false;
	CamaraHolo->bCaptureOnMovement = false;
	CamaraHolo->FOVAngle = 38.f;
	CamaraHolo->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	CamaraHolo->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;

	// Pantalla grande de la terminal: texto vivo (creditos, instaladas).
	CartelPantalla = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CartelPantalla"));
	CartelPantalla->SetupAttachment(Raiz);
	CartelPantalla->SetHorizontalAlignment(EHTA_Center);
	CartelPantalla->SetVerticalAlignment(EVRTA_TextCenter);
	CartelPantalla->SetWorldSize(13.f);
	CartelPantalla->SetTextRenderColor(FColor(120, 255, 170));
	CartelPantalla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CartelPantalla->SetText(FText::FromString(TEXT("BIO-TERMINAL\n[E] abrir")));

}

void ANaveBase::CrearBahia()
{
	for (int32 i = 0; i < MaxModulos; ++i)
	{
		USceneComponent* S = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Modulo%d"), i));
		S->SetupAttachment(Raiz);
		S->SetMobility(EComponentMobility::Movable);
		Soportes.Add(S);
		for (int32 k = 0; k < PartesPorModulo; ++k)
		{
			UStaticMeshComponent* P = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Modulo%d_Parte%d"), i, k));
			P->SetupAttachment(S);
			P->SetMobility(EComponentMobility::Movable);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCastShadow(false);
			PartesModulo.Add(P);
		}
		UStaticMeshComponent* H = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Modulo%d_Haz"), i));
		H->SetupAttachment(Raiz);
		H->SetMobility(EComponentMobility::Movable);
		H->SetStaticMesh(MallaCil);
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		H->SetCastShadow(false);
		H->SetVisibility(false);
		HacesModulo.Add(H);

		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Modulo%d_Luz"), i));
		L->SetupAttachment(Raiz);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(3.f);
		L->SetAttenuationRadius(240.f);
		L->SetCastShadows(false);
		LucesModulo.Add(L);

		for (int32 j = 0; j < 2; ++j)
		{
			UTextRenderComponent* T = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Modulo%d_%s"), i, j == 0 ? TEXT("Nombre") : TEXT("Estado")));
			T->SetupAttachment(Raiz);
			T->SetHorizontalAlignment(EHTA_Center);
			T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetWorldSize(j == 0 ? 10.f : 9.f);
			T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			(j == 0 ? NombresModulo : EstadosModulo).Add(T);
		}
	}
}

UInstancedStaticMeshComponent* ANaveBase::Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision)
{
	UInstancedStaticMeshComponent* P = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nombre);
	P->SetupAttachment(Raiz);
	P->SetStaticMesh(Malla);
	const FString Ruta = FString::Printf(TEXT("/Game/Nave/Materiales/%s.%s"), Material, Material);
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(*Ruta);
	if (Mat.Succeeded())
	{
		P->SetMaterial(0, Mat.Object);
	}
	if (!bColision)
	{
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return P;
}

void ANaveBase::Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam)
{
	// Las formas basicas miden 100 cm con el centro en el medio; Base es el centro de abajo.
	P->AddInstance(FTransform(FRotator::ZeroRotator, Base + FVector(0.f, 0.f, Tam.Z * 0.5f), Tam / 100.f));
}

void ANaveBase::CajaR(UInstancedStaticMeshComponent* P, const FVector& Centro, const FVector& Tam, const FRotator& Giro)
{
	P->AddInstance(FTransform(Giro, Centro, Tam / 100.f));
}

void ANaveBase::Placa(UInstancedStaticMeshComponent* P, const FVector2D& De, const FVector2D& A2, float X, float LargoX, float Grosor, float Afuera)
{
	const FVector2D D = A2 - De;
	const float Len = D.Size();
	if (Len < 1.f)
	{
		return;
	}
	const FVector2D Dir = D / Len;
	const FVector2D Medio = (De + A2) * 0.5f;
	FVector2D N(-Dir.Y, Dir.X);
	if (FVector2D::DotProduct(N, Medio - FVector2D(0.f, BH * 0.5f)) < 0.f)
	{
		N = -N; // normal hacia afuera del casco
	}
	const FVector2D C = Medio + N * (Afuera + Grosor * 0.5f);
	const FRotator Giro = FRotationMatrix::MakeFromXY(FVector(1.f, 0.f, 0.f), FVector(0.f, Dir.X, Dir.Y)).Rotator();
	CajaR(P, FVector(X, C.X, C.Y), FVector(LargoX, Len, Grosor), Giro);
}

void ANaveBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Armar();
}

void ANaveBase::Armar()
{
	for (UInstancedStaticMeshComponent* P : { Casco.Get(), Piso.Get(), Metal.Get(), MetalCil.Get(), Consola.Get(), Pantalla.Get(),
		Espacio.Get(), Luz.Get(), LuzCil.Get(), LuzSuave.Get(), Armadura.Get(), ArmaduraEsf.Get(), Madera.Get(), Oro.Get(), OroCil.Get(),
		Vidrio.Get(), VidrioCil.Get() })
	{
		P->ClearInstances();
	}

	// ---------- Casco octagonal ----------
	const TArray<FVector2D> V = Corte();
	Caja(Piso, FVector(0.f, 0.f, -20.f), FVector(Largo, Ancho, 20.f));
	for (int32 i = 1; i < V.Num(); ++i)
	{
		Placa(Casco, V[i], V[(i + 1) % V.Num()], 0.f, Largo, 20.f, 0.f);
	}
	// Tapa de atras (la escotilla) y pared baja de la cabina.
	Caja(Casco, FVector(-BL - 10.f, 0.f, -20.f), FVector(20.f, Ancho + 40.f, BH + 40.f));
	Caja(Casco, FVector(BL - 10.f, 0.f, -20.f), FVector(20.f, Ancho + 40.f, 220.f));
	// Ventanal inclinado de la cabina, con dos parteluces dorados.
	{
		const FVector Abajo(BL - 20.f, 0.f, 200.f);
		const FVector Arriba(BL - 200.f, 0.f, BH);
		const FVector Dir = (Arriba - Abajo).GetSafeNormal();
		const FRotator Giro = FRotationMatrix::MakeFromZY(Dir, FVector(0.f, 1.f, 0.f)).Rotator();
		const float Len = FVector::Dist(Abajo, Arriba);
		const FVector Centro = (Abajo + Arriba) * 0.5f;
		CajaR(Espacio, Centro + FVector(6.f, 0.f, 0.f), FVector(10.f, Ancho + 40.f, Len + 20.f), Giro);
		for (float Y : { -170.f, 170.f })
		{
			CajaR(Oro, Centro + FVector(-2.f, Y, 0.f), FVector(10.f, 12.f, Len), Giro);
		}
		CajaR(Oro, Abajo + FVector(-8.f, 0.f, 4.f), FVector(12.f, Ancho, 8.f), FRotator::ZeroRotator);
	}

	// Arcos dorados del casco (como costillas), con luz en cada union de arriba.
	for (float X : Porticos)
	{
		const TArray<FVector2D> R = Corte();
		for (int32 i = 1; i < R.Num(); ++i)
		{
			Placa(Oro, R[i], R[(i + 1) % R.Num()], X, 26.f, 12.f, -14.f);
			Placa(Metal, R[i], R[(i + 1) % R.Num()], X, 50.f, 10.f, -6.f);
		}
	}

	// Tiras de luz: orilla del piso, union pared-techo y una linea en el techo.
	for (float S : { -1.f, 1.f })
	{
		Caja(Luz, FVector(0.f, S * (BA - BisAbajo - 8.f), 0.f), FVector(Largo - 60.f, 5.f, 2.f));
		Caja(Luz, FVector(0.f, S * (BA - 8.f), BH - BisArriba - 6.f), FVector(Largo - 60.f, 5.f, 5.f));
	}
	Caja(Luz, FVector(-120.f, 0.f, BH - 3.f), FVector(Largo - 500.f, 8.f, 3.f));
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		Luces[i]->SetRelativeLocation(FVector(-700.f + i * 430.f, 0.f, BH - 50.f));
	}

	// Ojos de buey en las paredes rectas.
	for (const FVector2D P : { FVector2D(-785.f, -1.f), FVector2D(60.f, -1.f), FVector2D(-785.f, 1.f), FVector2D(470.f, 1.f) })
	{
		const float Y = P.Y * BA;
		Caja(Metal, FVector(P.X, Y - P.Y * 4.f, 110.f), FVector(150.f, 10.f, 140.f));
		Caja(Espacio, FVector(P.X, Y - P.Y * 10.f, 125.f), FVector(120.f, 4.f, 110.f));
		Caja(Oro, FVector(P.X, Y - P.Y * 11.f, 118.f), FVector(160.f, 4.f, 6.f));
		Caja(Oro, FVector(P.X, Y - P.Y * 11.f, 240.f), FVector(160.f, 4.f, 6.f));
	}

	// ---------- Puente elevado con rampa y baranda ----------
	Caja(Piso, FVector((XPuente + BL) * 0.5f, 0.f, 0.f), FVector(BL - XPuente, Ancho, AltoPuente));
	Caja(Oro, FVector(XPuente + 2.f, 0.f, AltoPuente - 6.f), FVector(6.f, Ancho - 2.f * BisAbajo, 6.f));
	Caja(Luz, FVector(XPuente - 1.f, 0.f, AltoPuente - 16.f), FVector(2.f, Ancho - 2.f * BisAbajo, 4.f));
	{
		const FVector De(XRampa, 0.f, 0.f);
		const FVector A2(XPuente, 0.f, AltoPuente);
		const FVector Dir = (A2 - De).GetSafeNormal();
		const FRotator Giro = FRotationMatrix::MakeFromXY(Dir, FVector(0.f, 1.f, 0.f)).Rotator();
		CajaR(Piso, (De + A2) * 0.5f - FVector(0.f, 0.f, 6.f), FVector(FVector::Dist(De, A2) + 10.f, 320.f, 12.f), Giro);
		for (float Y : { -165.f, 165.f })
		{
			CajaR(Luz, (De + A2) * 0.5f + FVector(0.f, Y, 1.f), FVector(FVector::Dist(De, A2), 4.f, 2.f), Giro);
		}
	}
	for (float S : { -1.f, 1.f })
	{
		const float Y0 = 175.f;
		const float Y1 = BA - BisAbajo - 10.f;
		Caja(Vidrio, FVector(XPuente + 8.f, S * (Y0 + Y1) * 0.5f, AltoPuente), FVector(4.f, Y1 - Y0, 95.f));
		Caja(Oro, FVector(XPuente + 8.f, S * (Y0 + Y1) * 0.5f, AltoPuente + 95.f), FVector(8.f, Y1 - Y0, 6.f));
		Caja(Oro, FVector(XPuente + 8.f, S * Y0, AltoPuente), FVector(8.f, 8.f, 100.f));
	}

	// ---------- Terminal de mejoras (en el puente, frente al ventanal) ----------
	Caja(Consola, PosConsola, FVector(90.f, 300.f, 95.f));
	Caja(Consola, PosConsola + FVector(30.f, 0.f, 95.f), FVector(20.f, 260.f, 120.f));
	Caja(Pantalla, PosConsola + FVector(19.f, 0.f, 103.f), FVector(2.f, 240.f, 104.f));
	Caja(Oro, PosConsola + FVector(-46.f, 0.f, 92.f), FVector(4.f, 302.f, 4.f));
	Caja(Luz, PosConsola + FVector(-46.f, 0.f, 70.f), FVector(2.f, 290.f, 3.f));
	Caja(MetalCil, PosConsola + FVector(-130.f, 0.f, 0.f), FVector(16.f, 16.f, 48.f));
	Caja(Consola, PosConsola + FVector(-130.f, 0.f, 48.f), FVector(64.f, 64.f, 10.f));
	Caja(Consola, PosConsola + FVector(-162.f, 0.f, 58.f), FVector(10.f, 64.f, 70.f));

	// ---------- Escotilla para volver a la tienda ----------
	Caja(Metal, FVector(-BL + 6.f, 0.f, 0.f), FVector(14.f, 270.f, 320.f));
	Caja(Consola, FVector(-BL + 14.f, 0.f, 10.f), FVector(6.f, 220.f, 290.f));
	Caja(Luz, FVector(-BL + 18.f, 0.f, 140.f), FVector(2.f, 6.f, 130.f));
	for (float Y : { -140.f, 140.f })
	{
		Caja(Oro, FVector(-BL + 16.f, Y, 0.f), FVector(10.f, 10.f, 320.f));
	}
	Caja(Oro, FVector(-BL + 16.f, 0.f, 316.f), FVector(10.f, 290.f, 10.f));
	Caja(MetalCil, PosEscotilla, FVector(170.f, 170.f, 3.f));
	Caja(LuzCil, PosEscotilla + FVector(0.f, 0.f, 0.5f), FVector(180.f, 180.f, 2.f));

	// ---------- Consola del centro: planeta holografico ----------
	Caja(MetalCil, PosHolo, FVector(200.f, 200.f, 14.f));
	Caja(OroCil, PosHolo + FVector(0.f, 0.f, 14.f), FVector(206.f, 206.f, 3.f));
	Caja(MetalCil, PosHolo + FVector(0.f, 0.f, 17.f), FVector(110.f, 110.f, 70.f));
	Caja(OroCil, PosHolo + FVector(0.f, 0.f, 87.f), FVector(150.f, 150.f, 5.f));
	Caja(MetalCil, PosHolo + FVector(0.f, 0.f, 92.f), FVector(140.f, 140.f, 8.f));
	Caja(LuzCil, PosHolo + FVector(0.f, 0.f, 100.f), FVector(110.f, 110.f, 2.f));
	Caja(LuzCil, PosHolo + FVector(0.f, 0.f, 101.f), FVector(4.f, 4.f, 60.f));

	// ---------- Exhibidor de armadura (como una vitrina de traje con luces atras) ----------
	{
		const FVector P = PosArmadura;
		const float YPared = BA - 12.f;
		// Panel del fondo y rayos de luz que salen desde abajo, en abanico.
		Caja(Metal, FVector(P.X, YPared - 10.f, 0.f), FVector(330.f, 20.f, BH - BisArriba + 10.f));
		Caja(Oro, FVector(P.X, YPared - 21.f, 0.f), FVector(334.f, 4.f, 8.f));
		for (int32 k = -3; k <= 3; ++k)
		{
			const float Ang = FMath::DegreesToRadians(k * 9.f);
			const FVector Dir(FMath::Sin(Ang), 0.f, FMath::Cos(Ang));
			const FVector Base(P.X, YPared - 22.f, 30.f);
			const float Len = k == 0 ? 250.f : 225.f - FMath::Abs(k) * 12.f;
			const FRotator Giro = FRotationMatrix::MakeFromZY(Dir, FVector(0.f, 1.f, 0.f)).Rotator();
			CajaR(LuzSuave, Base + Dir * (Len * 0.5f + 20.f), FVector(k == 0 ? 12.f : 7.f, 2.f, Len), Giro);
		}
		// Plataforma, capsula de vidrio y tapa con luz hacia abajo.
		Caja(MetalCil, P, FVector(180.f, 180.f, 22.f));
		Caja(OroCil, P + FVector(0.f, 0.f, 22.f), FVector(186.f, 186.f, 3.f));
		Caja(LuzCil, P + FVector(0.f, 0.f, 25.f), FVector(150.f, 150.f, 2.f));
		Caja(VidrioCil, P + FVector(0.f, 0.f, 25.f), FVector(160.f, 160.f, 250.f));
		Caja(LuzCil, P + FVector(0.f, 0.f, 273.f), FVector(140.f, 140.f, 2.f));
		Caja(MetalCil, P + FVector(0.f, 0.f, 275.f), FVector(180.f, 180.f, 14.f));
		Caja(OroCil, P + FVector(0.f, 0.f, 289.f), FVector(150.f, 150.f, 3.f));
		// La armadura (de prueba hasta tener el diseno): piernas, brazos, pecho, hombreras, casco y visor.
		for (float S : { -1.f, 1.f })
		{
			Caja(Armadura, P + FVector(S * 15.f, 0.f, 27.f), FVector(20.f, 22.f, 85.f));
			Caja(Armadura, P + FVector(S * 44.f, 0.f, 105.f), FVector(16.f, 18.f, 75.f));
			Caja(ArmaduraEsf, P + FVector(S * 40.f, 0.f, 160.f), FVector(34.f, 34.f, 28.f));
			Caja(Oro, P + FVector(S * 15.f, -12.f, 70.f), FVector(16.f, 2.f, 6.f));
		}
		Caja(Armadura, P + FVector(0.f, 0.f, 110.f), FVector(62.f, 36.f, 65.f));
		Caja(Oro, P + FVector(0.f, 0.f, 104.f), FVector(66.f, 40.f, 8.f));
		Caja(Luz, P + FVector(0.f, -19.f, 140.f), FVector(14.f, 2.f, 14.f));
		Caja(ArmaduraEsf, P + FVector(0.f, 0.f, 180.f), FVector(38.f, 38.f, 44.f));
		Caja(Luz, P + FVector(0.f, -19.f, 200.f), FVector(26.f, 2.f, 6.f));
		// Focos: dos desde el piso hacia la armadura y uno de contraluz desde arriba.
		const FVector Blanco = P + FVector(0.f, 0.f, 140.f);
		const FVector Pos[] = { P + FVector(-120.f, -150.f, 10.f), P + FVector(120.f, -150.f, 10.f), P + FVector(0.f, 90.f, BH - 30.f) };
		for (int32 i = 0; i < Focos.Num(); ++i)
		{
			Focos[i]->SetRelativeLocation(Pos[i]);
			Focos[i]->SetRelativeRotation((Blanco - Pos[i]).Rotation());
		}
	}

	// ---------- Casillero: celdas con luz atras y puertas de vidrio ----------
	{
		const FVector P = PosCasillero;
		Caja(Metal, P + FVector(0.f, 25.f, 0.f), FVector(390.f, 20.f, 290.f));
		Caja(Metal, P + FVector(0.f, 62.f, 0.f), FVector(390.f, 74.f, 40.f));
		for (float Z : { 140.f, 240.f })
		{
			Caja(Metal, P + FVector(0.f, 62.f, Z), FVector(390.f, 74.f, 6.f));
		}
		for (float X : { -190.f, -62.5f, 62.5f, 190.f })
		{
			Caja(Metal, P + FVector(X, 62.f, 0.f), FVector(10.f, 74.f, 246.f));
		}
		for (int32 i = 0; i < NumCasillas; ++i)
		{
			const int32 Fila = i / 3;
			const int32 Col = i % 3;
			const FVector C = P + FVector((Col - 1) * 125.f, 0.f, 46.f + Fila * 100.f);
			Caja(LuzSuave, C + FVector(0.f, 36.f, 0.f), FVector(112.f, 2.f, 90.f));
			Caja(Oro, C + FVector(0.f, 99.f, 92.f), FVector(118.f, 3.f, 3.f));
		}
		Caja(Oro, P + FVector(0.f, 62.f, 246.f), FVector(396.f, 78.f, 5.f));
		Caja(Luz, P + FVector(0.f, 100.f, 251.f), FVector(380.f, 3.f, 4.f));
		Caja(Luz, P + FVector(0.f, 100.f, 0.f), FVector(380.f, 3.f, 3.f));
	}

	// ---------- Exhibidor de armas: panel con luz atras y vidrio ----------
	{
		const FVector P = PosArmas;
		Caja(Metal, P + FVector(0.f, -22.f, 0.f), FVector(320.f, 24.f, 290.f));
		Caja(Metal, P + FVector(0.f, -55.f, 0.f), FVector(320.f, 60.f, 60.f));
		Caja(LuzSuave, P + FVector(0.f, -36.f, 75.f), FVector(290.f, 2.f, 190.f));
		for (int32 i = 0; i < 3; ++i)
		{
			const float Z = 105.f + i * 55.f;
			Caja(Armadura, P + FVector(-10.f + i * 15.f, -48.f, Z), FVector(220.f - i * 45.f, 10.f, 14.f));
			Caja(Oro, P + FVector(-120.f, -45.f, Z - 10.f), FVector(10.f, 16.f, 8.f));
			Caja(Oro, P + FVector(110.f, -45.f, Z - 10.f), FVector(10.f, 16.f, 8.f));
			Caja(Luz, P + FVector(90.f - i * 25.f, -54.f, Z + 4.f), FVector(20.f, 2.f, 4.f));
		}
		Caja(Oro, P + FVector(0.f, -84.f, 270.f), FVector(326.f, 6.f, 6.f));
		Caja(Oro, P + FVector(0.f, -84.f, 56.f), FVector(326.f, 6.f, 6.f));
	}

	// ---------- Carteles ----------
	Carteles[0]->SetRelativeLocation(PosConsola + FVector(30.f, 0.f, 250.f));
	Carteles[0]->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Carteles[1]->SetRelativeLocation(FVector(-BL + 24.f, 0.f, 345.f));
	Carteles[1]->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
	Carteles[2]->SetRelativeLocation(FVector(PosArmadura.X, BA - 140.f, 310.f));
	Carteles[2]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[3]->SetRelativeLocation(FVector(PosArmas.X, BA - 100.f, 310.f));
	Carteles[3]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[4]->SetHiddenInGame(true);
	Carteles[4]->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 270.f));
	CartelCasillero->SetRelativeLocation(PosCasillero + FVector(0,110,282));
	CartelCasillero->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	Carteles[6]->SetRelativeLocation(FVector(XBahia0 + PasoBahia * (MaxModulos - 1) * 0.5f, -BA + 90.f, AltoPuente + 204.f));
	Carteles[6]->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));

	// ---------- Pantalla de la terminal ----------
	CartelPantalla->SetRelativeLocation(PosConsola + FVector(17.f, 0.f, 155.f));
	CartelPantalla->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	// ---------- Proyector del holograma: haz suave y anillos ----------
	HazHolo->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 101.f + 37.f));
	HazHolo->SetRelativeScale3D(FVector(0.07f, 0.07f, 0.74f));
	HazHolo->SetVisibility(false);
	AnilloHolo->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f));
	AnilloHolo->SetRelativeScale3D(FVector(1.2f, 1.2f, 0.004f));
	AnilloHolo2->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 103.f));
	AnilloHolo2->SetRelativeScale3D(FVector(1.f, 1.f, 0.004f));

	// Un poco desde arriba: el plano de escaneo se ve como elipse y no como una raya.
	CamaraHolo->SetRelativeLocation(PosHolo + FVector(-170.f, 0.f, 175.f + 46.f));
	CamaraHolo->SetRelativeRotation((FVector(170.f, 0.f, -46.f)).Rotation());

	ArmarBahia();
}

FVector ANaveBase::LocalModulo(int32 i) const
{
	return FVector(XBahia0 + i * PasoBahia, -BA + 62.f, AltoPuente + 34.f);
}

void ANaveBase::ArmarBahia()
{
	// Ranuras fijas (piezas instanciadas): panel con luz atras, marco dorado, pedestal y emisor arriba.
	for (int32 i = 0; i < MaxModulos; ++i)
	{
		const float X = XBahia0 + i * PasoBahia;
		const float Yw = -BA;
		// Fondo oscuro con dos filos de luz a los lados: el holograma resalta encima.
		Caja(Metal, FVector(X, Yw + 14.f, AltoPuente), FVector(78.f, 12.f, 168.f));
		Caja(Consola, FVector(X, Yw + 21.f, AltoPuente + 40.f), FVector(64.f, 2.f, 112.f));
		for (float S : { -1.f, 1.f })
		{
			Caja(Luz, FVector(X + S * 30.f, Yw + 23.f, AltoPuente + 44.f), FVector(2.f, 2.f, 104.f));
		}
		Caja(Consola, FVector(X, Yw + 62.f, AltoPuente), FVector(68.f, 58.f, 30.f));
		Caja(Oro, FVector(X, Yw + 62.f, AltoPuente + 30.f), FVector(72.f, 62.f, 3.f));
		Caja(LuzCil, FVector(X, Yw + 62.f, AltoPuente + 33.f), FVector(50.f, 50.f, 1.f));
		Caja(Luz, FVector(X, Yw + 92.f, AltoPuente + 14.f), FVector(48.f, 1.f, 2.f));
		for (float S : { -1.f, 1.f })
		{
			Caja(Oro, FVector(X + S * 39.f, Yw + 18.f, AltoPuente), FVector(4.f, 10.f, 168.f));
		}
		Caja(Metal, FVector(X, Yw + 29.f, AltoPuente + 156.f), FVector(14.f, 22.f, 8.f));
		Caja(Metal, FVector(X, Yw + 62.f, AltoPuente + 152.f), FVector(44.f, 44.f, 12.f));
		Caja(OroCil, FVector(X, Yw + 62.f, AltoPuente + 150.f), FVector(34.f, 34.f, 2.f));
		Caja(LuzCil, FVector(X, Yw + 62.f, AltoPuente + 149.f), FVector(24.f, 24.f, 1.f));
	}
	Caja(Oro, FVector(XBahia0 + PasoBahia * (MaxModulos - 1) * 0.5f, -BA + 18.f, AltoPuente + 166.f), FVector(PasoBahia * MaxModulos, 10.f, 5.f));

	// Modulos segun el catalogo (las de siempre + Data Assets). Se conserva lo ya instalado.
	TSet<FName> Ya;
	for (const FModuloBahia& M : Modulos)
	{
		if (M.bInstalado)
		{
			Ya.Add(M.Datos.Id);
		}
	}
	Modulos.Reset();
	for (const FMejoraNaveJE& D : ULibreriaMejorasNaveJE::Catalogo())
	{
		if (Modulos.Num() >= MaxModulos)
		{
			break;
		}
		FModuloBahia M;
		M.Datos = D;
		M.bInstalado = Ya.Contains(D.Id);
		Modulos.Add(M);
	}
	if (MatBrillo && MatFantasma.Num() != MaxModulos)
	{
		MatFantasma.Reset();
		MatAcento.Reset();
		for (int32 i = 0; i < MaxModulos; ++i)
		{
			MatFantasma.Add(UMaterialInstanceDynamic::Create(MatBrillo, this));
			MatAcento.Add(UMaterialInstanceDynamic::Create(MatBrillo, this));
		}
	}
	for (int32 i = 0; i < MaxModulos; ++i)
	{
		FormaModulo(i);
		PintarModulo(i);
	}
}

void ANaveBase::FormaModulo(int32 i)
{
	if (!Soportes.IsValidIndex(i))
	{
		return;
	}
	const FVector Local = LocalModulo(i);
	Soportes[i]->SetRelativeLocation(Local);
	Soportes[i]->SetRelativeRotation(FRotator::ZeroRotator);
	Soportes[i]->SetRelativeScale3D(FVector(1.f));
	LucesModulo[i]->SetRelativeLocation(Local + FVector(0.f, 34.f, 70.f));
	HacesModulo[i]->SetRelativeLocation(Local + FVector(0.f, 0.f, 62.f));
	NombresModulo[i]->SetRelativeLocation(FVector(Local.X, -BA + 94.f, AltoPuente + 177.f));
	NombresModulo[i]->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	EstadosModulo[i]->SetRelativeLocation(FVector(Local.X, -BA + 105.f, AltoPuente + 17.f));
	EstadosModulo[i]->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));

	const bool bHay = Modulos.IsValidIndex(i);
	const TArray<FParte> Partes = PartesDe(bHay ? Modulos[i].Datos.Forma : EFormaMejoraNaveJE::Generica);
	UStaticMesh* Mallas[] = { MallaCubo, MallaCil, MallaEsf };
	for (int32 k = 0; k < PartesPorModulo; ++k)
	{
		UStaticMeshComponent* P = PartesModulo[i * PartesPorModulo + k];
		const bool bUsa = bHay && Partes.IsValidIndex(k) && Partes[k].Rol != ROculta;
		P->SetVisibility(bUsa);
		if (!bUsa)
		{
			continue;
		}
		const FParte& F = Partes[k];
		P->SetStaticMesh(Mallas[FMath::Clamp(F.Malla, 0, 2)]);
		P->SetRelativeLocation(F.Centro);
		P->SetRelativeRotation(F.Giro);
		P->SetRelativeScale3D(F.Tam / 100.f);
	}
}

void ANaveBase::PintarModulo(int32 i)
{
	if (!Soportes.IsValidIndex(i))
	{
		return;
	}
	const bool bHay = Modulos.IsValidIndex(i);
	const FLinearColor Color = bHay ? Modulos[i].Datos.Color : FLinearColor(0.3f, 0.4f, 0.5f);
	// Mientras se instala sigue siendo holograma hasta el destello (1 s).
	const bool bReal = bHay && Modulos[i].bInstalado && (Modulos[i].TInstalar < 0.f || Modulos[i].TInstalar >= 1.f);
	if (MatFantasma.IsValidIndex(i))
	{
		MatFantasma[i]->SetVectorParameterValue(TEXT("Color"), Color);
		MatFantasma[i]->SetScalarParameterValue(TEXT("Fuerza"), 0.35f);
		MatAcento[i]->SetVectorParameterValue(TEXT("Color"), Color);
		MatAcento[i]->SetScalarParameterValue(TEXT("Fuerza"), 2.2f);
		HacesModulo[i]->SetMaterial(0, MatFantasma[i]);
	}
	const TArray<FParte> Partes = PartesDe(bHay ? Modulos[i].Datos.Forma : EFormaMejoraNaveJE::Generica);
	for (int32 k = 0; k < PartesPorModulo && Partes.IsValidIndex(k); ++k)
	{
		UMaterialInterface* M = MatFantasma.IsValidIndex(i) ? MatFantasma[i].Get() : nullptr;
		if (bReal)
		{
			switch (Partes[k].Rol)
			{
			case RCuerpo: M = MatArmadura; break;
			case ROro: M = MatOro; break;
			case RGrafito: M = MatGrafito; break;
			default: M = MatAcento.IsValidIndex(i) ? MatAcento[i].Get() : nullptr; break;
			}
		}
		if (M)
		{
			PartesModulo[i * PartesPorModulo + k]->SetMaterial(0, M);
		}
		PartesModulo[i * PartesPorModulo + k]->SetCastShadow(bReal);
	}

	LucesModulo[i]->SetLightColor(Color);
	LucesModulo[i]->SetIntensity(bReal ? 6.f : (bHay ? 1.5f : 0.f));
	if (!bHay)
	{
		NombresModulo[i]->SetText(IdiomaJE::Texto(TEXT("LIBRE")));
		NombresModulo[i]->SetTextRenderColor(FColor(90, 110, 130));
		EstadosModulo[i]->SetText(FText::GetEmpty());
		return;
	}
	const FMejoraNaveJE& D = Modulos[i].Datos;
	NombresModulo[i]->SetText(IdiomaJE::Texto(D.Id.ToString().ToUpper()));
	NombresModulo[i]->SetTextRenderColor(bReal ? FColor(255, 225, 160) : Color.ToFColor(true));
	EstadosModulo[i]->SetText(IdiomaJE::Texto(bReal ? TEXT("INSTALADO") : (Modulos[i].TInstalar >= 0.f ? TEXT("INSTALANDO") : FString::Printf(TEXT("%d cr"), D.Precio))));
	EstadosModulo[i]->SetTextRenderColor(bReal ? FColor(140, 255, 170) : FColor(200, 220, 235));
}

int32 ANaveBase::IndiceModulo(FName Id) const
{
	return Modulos.IndexOfByPredicate([Id](const FModuloBahia& M) { return M.Datos.Id == Id; });
}

void ANaveBase::Instalar(FName Id, bool bAnimar)
{
	const int32 i = IndiceModulo(Id);
	if (i == INDEX_NONE || Modulos[i].bInstalado)
	{
		return;
	}
	Modulos[i].bInstalado = true;
	Modulos[i].TInstalar = bAnimar ? 0.f : -1.f;
	if (bAnimar)
	{
		AudioJE::Mundo(this,TEXT("Cabina_Instalar"),PosicionModulo(i));
		if (UNiagaraSystem* N = EfectosFab::Sistema(TEXT("EnergiaBahia")))
		{
			UNiagaraComponent* Pulso = UNiagaraFunctionLibrary::SpawnSystemAttached(N, Raiz, NAME_None,
				LocalModulo(i) + FVector(0,0,38), FRotator::ZeroRotator, FVector(EfectosFab::Numero(TEXT("EnergiaBahiaEscala"),.24f)),
				EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, false);
			if (Pulso)
			{
				FTimerHandle Apagado;
				GetWorldTimerManager().SetTimer(Apagado,FTimerDelegate::CreateWeakLambda(Pulso,[Pulso](){ Pulso->DestroyComponent(); }),1.55f,false);
			}
		}
	}
	PintarModulo(i);
}

bool ANaveBase::EstaInstalada(FName Id) const
{
	const int32 i = IndiceModulo(Id);
	return i != INDEX_NONE && Modulos[i].bInstalado;
}

int32 ANaveBase::NumInstaladas() const
{
	int32 N = 0;
	for (const FModuloBahia& M : Modulos)
	{
		N += M.bInstalado ? 1 : 0;
	}
	return N;
}

FVector ANaveBase::PosicionModulo(int32 i) const
{
	return GetActorTransform().TransformPosition(LocalModulo(FMath::Clamp(i, 0, MaxModulos - 1)) + FVector(0.f, 0.f, 40.f));
}

FTransform ANaveBase::VistaBahia() const
{
	const FVector Centro = LocalModulo(0) + FVector(PasoBahia * (MaxModulos - 1) * 0.5f, 0.f, 50.f);
	const FVector Ojo = Centro + FVector(-50.f, 330.f, 150.f);
	const FRotator Giro = (Centro - Ojo).Rotation();
	return FTransform(Giro, Ojo) * GetActorTransform();
}

FTransform ANaveBase::VistaTerminal() const
{
	const FVector Mira = PosConsola + FVector(0.f, -120.f, 120.f);
	const FVector Ojo = PosConsola + FVector(-430.f, 140.f, 230.f);
	return FTransform((Mira - Ojo).Rotation(), Ojo) * GetActorTransform();
}

void ANaveBase::FijarTextoPantalla(const FString& Texto)
{
	CartelPantalla->SetText(FText::FromString(Texto));
}


void ANaveBase::AnimarBahia(float Dt)
{
	for (int32 i = 0; i < MaxModulos; ++i)
	{
		if (!Modulos.IsValidIndex(i))
		{
			continue;
		}
		FModuloBahia& M = Modulos[i];
		const FVector Local = LocalModulo(i);
		const float Fase = Tiempo * 2.1f + i * 1.3f;
		if (M.TInstalar >= 0.f)
		{
			// Instalacion: el haz baja (0-0.35 s), el modulo se arma bajando (0.35-1.0 s),
			// destello y queda instalado (1.0 s); el haz se cierra (1.0-1.5 s).
			M.TInstalar += Dt;
			const float T = M.TInstalar;
			const float Haz = T < 1.f ? Suave(T / 0.35f) : 1.f - Suave((T - 1.f) / 0.5f);
			HacesModulo[i]->SetVisibility(Haz > 0.01f);
			HacesModulo[i]->SetRelativeScale3D(FVector(0.44f * FMath::Max(Haz, 0.05f), 0.44f * FMath::Max(Haz, 0.05f), 1.15f * Suave(T / 0.35f)));
			HacesModulo[i]->SetRelativeLocation(Local + FVector(0.f, 0.f, 115.f - 57.5f * Suave(T / 0.35f)));
			const float Baja = Suave((T - 0.35f) / 0.65f);
			Soportes[i]->SetRelativeLocation(Local + FVector(0.f, 0.f, 45.f * (1.f - Baja)));
			Soportes[i]->SetRelativeScale3D(FVector(FMath::Lerp(0.7f, 1.f, Baja)));
			Soportes[i]->SetRelativeRotation(FRotator(0.f, 180.f * (1.f - Baja), 0.f));
			if (MatFantasma.IsValidIndex(i))
			{
				MatFantasma[i]->SetScalarParameterValue(TEXT("Fuerza"), 0.6f + 2.4f * Suave(T / 1.f));
			}
			const float Destello = T >= 1.f ? FMath::Exp(-(T - 1.f) * 5.f) : Suave(T);
			LucesModulo[i]->SetIntensity(6.f + 45.f * Destello);
			if (T >= 1.f)
			{
				// Destello al quedar instalado: las luces del modulo brillan fuerte y el modulo "salta" un poco.
				if (MatAcento.IsValidIndex(i))
				{
					MatAcento[i]->SetScalarParameterValue(TEXT("Fuerza"), 2.2f + 10.f * Destello);
				}
				Soportes[i]->SetRelativeScale3D(FVector(1.f + 0.14f * FMath::Exp(-(T - 1.f) * 7.f)));
			}
			if (T >= 1.f && T - Dt < 1.f)
			{
				PintarModulo(i);   // desde aqui, materiales reales
			}
			if (T >= 1.6f)
			{
				M.TInstalar = -1.f;
				HacesModulo[i]->SetVisibility(false);
				Soportes[i]->SetRelativeLocation(Local);
				Soportes[i]->SetRelativeScale3D(FVector(1.f));
				Soportes[i]->SetRelativeRotation(FRotator::ZeroRotator);
				PintarModulo(i);
			}
			continue;
		}
		if (!M.bInstalado)
		{
			// Holograma de lo que se puede instalar: gira lento, flota y parpadea un poco.
			Soportes[i]->SetRelativeLocation(Local + FVector(0.f, 0.f, 8.f + 3.f * FMath::Sin(Fase)));
			Soportes[i]->SetRelativeRotation(FRotator(0.f, Tiempo * 25.f + i * 40.f, 0.f));
			if (MatFantasma.IsValidIndex(i))
			{
				const float Parpadeo = FMath::Frac(Tiempo * 0.37f + i * 0.21f) < 0.03f ? 0.45f : 1.f;
				MatFantasma[i]->SetScalarParameterValue(TEXT("Fuerza"), (0.42f + 0.07f * FMath::Sin(Fase * 2.3f)) * Parpadeo);
			}
		}
		else
		{
			// Instalado: luz que respira y piezas que se mueven segun el modulo.
			LucesModulo[i]->SetIntensity(6.f + 1.5f * FMath::Sin(Fase));
			if (MatAcento.IsValidIndex(i))
			{
				MatAcento[i]->SetScalarParameterValue(TEXT("Fuerza"), 2.f + 0.5f * FMath::Sin(Fase * 1.7f));
			}
			if (M.Datos.Forma == EFormaMejoraNaveJE::Escaner)
			{
				// La antena barre de lado a lado.
				Soportes[i]->SetRelativeRotation(FRotator(0.f, 35.f * FMath::Sin(Tiempo * 0.9f + i), 0.f));
			}
			else if (M.Datos.Forma == EFormaMejoraNaveJE::Resortes)
			{
				Soportes[i]->SetRelativeScale3D(FVector(1.f, 1.f, 1.f + 0.04f * FMath::Sin(Tiempo * 3.f)));
			}
		}
	}
}

void ANaveBase::AnimarAmbiente(float Dt)
{
	if (!MatAnillo && MatBrillo)
	{
		MatAnillo = UMaterialInstanceDynamic::Create(MatBrillo, this);
		MatHaz = UMaterialInstanceDynamic::Create(MatBrillo, this);
		MatOnda = UMaterialInstanceDynamic::Create(MatBrillo, this);
		AnilloHolo->SetMaterial(0, MatAnillo);
		AnilloHolo2->SetMaterial(0, MatOnda);
		HazHolo->SetMaterial(0, MatHaz);
	}
	const FLinearColor Color = LuzHolograma->GetLightColor();
	// Plano de escaneo que sube y baja por el planeta (su ancho sigue la forma de la esfera)
	// y una onda que sale del proyector cada 2.2 s.
	const float Dz = 50.f * FMath::Sin(Tiempo * 0.8f);
	const float Radio = 55.f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(Dz / 56.f))) + 2.f;
	AnilloHolo->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f + Dz + FMath::Sin(Tiempo * 1.5f) * 4.f));
	AnilloHolo->SetRelativeScale3D(FVector(Radio / 50.f, Radio / 50.f, 0.004f));
	const float Onda = FMath::Frac(Tiempo / 2.2f);
	AnilloHolo2->SetRelativeScale3D(FVector(FMath::Lerp(0.5f, 1.9f, Onda), FMath::Lerp(0.5f, 1.9f, Onda), 0.004f));
	if (MatAnillo)
	{
		MatAnillo->SetVectorParameterValue(TEXT("Color"), Color);
		MatAnillo->SetScalarParameterValue(TEXT("Fuerza"), 0.45f + 0.1f * FMath::Sin(Tiempo * 7.f));
		MatHaz->SetVectorParameterValue(TEXT("Color"), Color);
		MatHaz->SetScalarParameterValue(TEXT("Fuerza"), 0.8f + 0.25f * FMath::Sin(Tiempo * 5.3f));
	}
	if (MatOnda)
	{
		MatOnda->SetVectorParameterValue(TEXT("Color"), Color);
		MatOnda->SetScalarParameterValue(TEXT("Fuerza"), 0.7f * FMath::Square(1.f - Onda));
	}
	const float Pulso = 1.f + 0.04f * FMath::Sin(Tiempo * 1.5f);
	LuzHolograma->SetIntensity(8.f * Pulso);
	// El texto de la pantalla parpadea suave, como un monitor.
	const float Brillo = 0.85f + 0.15f * FMath::Sin(Tiempo * 6.f) * (FMath::Frac(Tiempo * 0.23f) < 0.05f ? 3.f : 0.3f);
	CartelPantalla->SetTextRenderColor((FLinearColor(0.45f, 1.f, 0.65f) * FMath::Clamp(Brillo, 0.4f, 1.f)).ToFColor(true));
}

void ANaveBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	if (bRotulosEnIngles != IdiomaJE::Ingles()) ActualizarRotulos();
	Forja::Horizonte(this,PlanetaF9.Get(),true);
	Forja::Trafico(TransporteF9.Get(),SondaF9.Get(),Tiempo,true);
	if(PilotoF9.IsValid())
	{
		const float Fase=Tiempo*1.85f;
		PilotoF9->SetRelativeLocationAndRotation(FVector(559,209,247+9*FMath::Sin(Fase)),FRotator(4*FMath::Sin(Fase),24+23*FMath::Sin(.51f*Fase),0));
	}
	// Conservar el reloj de instalación, incluso con la cámara en la tienda.
	APlayerCameraManager* VistaLocal=UGameplayStatics::GetPlayerCameraManager(this,0);
	if(VistaLocal && FVector::DistSquared(VistaLocal->GetCameraLocation(),GetActorLocation())>FMath::Square(BL+1350.f))
	{
		if(Modulos.ContainsByPredicate([](const FModuloBahia& M){return M.TInstalar>=0.f;})) AnimarBahia(DeltaSeconds);
		return;
	}
	// El planeta gira despacio y flota un poquito.
	Holograma->SetRelativeRotation(FRotator(0.f, Tiempo * 12.f, 15.f));
	Holograma->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f + FMath::Sin(Tiempo * 1.5f) * 4.f));
	AnimarBahia(DeltaSeconds);
	AnimarAmbiente(DeltaSeconds);
	if (APlayerCameraManager* Cam = VistaLocal)
	{
		FVector Dir = Cam->GetCameraLocation() - Carteles[4]->GetComponentLocation();
		Dir.Z = 0.f;
		Carteles[4]->SetWorldRotation(Dir.Rotation());
	}
}

FVector ANaveBase::PosicionTerminal() const
{
	return GetActorTransform().TransformPosition(PosConsola + FVector(-80.f, 0.f, 0.f));
}

FVector ANaveBase::PosicionEscotilla() const
{
	return GetActorTransform().TransformPosition(PosEscotilla);
}

FVector ANaveBase::PosicionCasillero() const
{
	return GetActorTransform().TransformPosition(PosCasillero + FVector(0.f, 190.f, 0.f));
}

FVector ANaveBase::PuntoLlegada() const
{
	return GetActorTransform().TransformPosition(PosEscotilla + FVector(180.f, 0.f, 100.f));
}

FRotator ANaveBase::GiroLlegada() const
{
	return GetActorRotation();
}

bool ANaveBase::HayCasillaLibre() const
{
	return NumGuardadas() < NumCasillas;
}

AMuestraVendible* ANaveBase::GuardadaEnOrden(int32 I) const
{
	return Orden.IsValidIndex(I) ? Casillas[Orden[I]].Get() : nullptr;
}

int32 ANaveBase::NumGuardadas() const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AMuestraVendible>& C : Casillas)
	{
		N += C.IsValid() ? 1 : 0;
	}
	return N;
}

bool ANaveBase::Guardar(AMuestraVendible* Muestra)
{
	if(!IsValid(Muestra)) return false;
	for(const auto& Slot : Casillas) if(Slot.Get()==Muestra) return false;
	for (int32 i = 0; i < NumCasillas; ++i)
	{
		if (!Casillas[i].IsValid())
		{
			Muestra->Encerrar(Raiz, GetActorTransform().TransformPosition(Casilla(i)));
			Casillas[i] = Muestra;
			Orden.Remove(i);
			Orden.Add(i);
			ActualizarCartelCasillero();
			return true;
		}
	}
	return false;
}

bool ANaveBase::RetirarIngrediente(AMuestraVendible* M)
{
	if(!IsValid(M)) return false;
	for(int32 I=0;I<NumCasillas;++I)
		if(Casillas[I].Get()==M)
		{
			Casillas[I].Reset();
			Orden.Remove(I);
			ActualizarCartelCasillero();
			return true;
		}
	return false;
}

AMuestraVendible* ANaveBase::SacarUltima()
{
	while (Orden.Num() > 0)
	{
		const int32 i = Orden.Pop();
		if (AMuestraVendible* M = Casillas[i].Get())
		{
			Casillas[i] = nullptr;
			ActualizarCartelCasillero();
			return M;
		}
	}
	return nullptr;
}

FString ANaveBase::UltimaGuardada() const
{
	for (int32 k = Orden.Num() - 1; k >= 0; --k)
	{
		if (const AMuestraVendible* M = Casillas[Orden[k]].Get())
		{
			return M->Nombre;
		}
	}
	return FString();
}

void ANaveBase::ActualizarCartelCasillero()
{
	CartelCasillero->SetText(FText::FromString(JE_FORMATO("CASILLERO  %d/%d", "LOCKER  %d/%d", NumGuardadas(), NumCasillas)));
}

// ---------- Mundos y consola del centro ----------

namespace
{
	struct FMundo
	{
		const TCHAR* Nombre;
		FLinearColor Tierra;
		FLinearColor Mar;
		float Escala;
		float Umbral;
		float Polos;
		float Gas;
		const TCHAR* Descripcion;
	};

	// Puerto Dudoso (la tienda) y Nadir (el planeta de la Mina Tragahombres) ya se pueden visitar; los demas son de prueba
	// y vendran con los dibujos.
	const FMundo Mundos[] = {
		{ TEXT("Puerto Dudoso"), FLinearColor(0.25f, 1.0f, 0.45f), FLinearColor(0.05f, 0.35f, 1.0f), 2.5f, 0.10f, 1.f, 0.f,
			TEXT("Continentes verdes, mares azules y polos helados. Aquí está tu tienda.") },
		{ TEXT("Nadir"),         FLinearColor(0.55f, 0.30f, 0.12f), FLinearColor(0.02f, 0.75f, 0.70f), 3.6f, -0.05f, 0.f, 0.f,
			TEXT("Mina Tragahombres · La colonia dejó de responder. Derrota al Centinela del taladro y a Iria en las profundidades.") },
		{ TEXT("Ganga"),         FLinearColor(0.34f, 0.12f, 0.42f), FLinearColor(0.95f, 0.30f, 0.12f), 4.4f, 0.05f, 0.f, 0.f,
			TEXT("Saldo Final · Un centro comercial abandonado que nunca apagó sus ofertas. De noche. Lleva linterna y desconfía de los maniquíes.") },
		{ TEXT("Kharos"),        FLinearColor(1.0f, 0.45f, 0.12f), FLinearColor(0.45f, 0.08f, 0.04f), 3.2f, -0.15f, 0.f, 0.f,
			TEXT("Tierra naranja y mares oscuros, sin hielo.") },
		{ TEXT("Glacia"),        FLinearColor(0.85f, 0.97f, 1.0f), FLinearColor(0.15f, 0.55f, 0.9f), 2.0f, 0.0f, 1.f, 0.f,
			TEXT("Casi todo hielo, con mares claros.") },
		{ TEXT("Veridia"),       FLinearColor(0.10f, 0.75f, 0.15f), FLinearColor(0.02f, 0.25f, 0.12f), 4.0f, -0.25f, 0.f, 0.f,
			TEXT("Mucha tierra verde y mares profundos.") },
		{ TEXT("Nebulon"),       FLinearColor(0.85f, 0.35f, 1.0f), FLinearColor(0.20f, 0.10f, 0.60f), 2.0f, 0.0f, 0.f, 1.f,
			TEXT("Gigante de gas con bandas violetas.") },
	};
}

void ANaveBase::BeginPlay()
{
	Super::BeginPlay();
	Orbital::Tinte(Casco,FLinearColor(.035f,.068f,.113f));
	Orbital::Tinte(Piso,FLinearColor(.07f,.116f,.154f));
	Orbital::Tinte(Oro,FLinearColor(.76f,.35f,.11f));
	Orbital::Tinte(Luz,FLinearColor(.025f,.72f,.56f),2.2f);
	for(int32 I=0;I<Luces.Num();++I)
		Luces[I]->SetLightColor(I%2 ? FLinearColor(.39f,.85f,1.f) : FLinearColor(1.f,.63f,.36f));
	EfectosFab::Ambientar(this, true);
	Orbital::FLote Guia(this,TEXT("LuzNave"),FLinearColor(.065f,.84f,.62f),1.55f);
	Orbital::FLote Cobre(this,TEXT("Oro"),FLinearColor(.9f,.39f,.095f),.3f);
	bool bCubiertaBrujula=false;
	Distrito::FKit Puente(this);
	if(Puente.Preparar({TEXT("F9Firmamento"),TEXT("F9Viaducto"),TEXT("F9Deriva"),TEXT("F9Aurea"),TEXT("F9Timon"),TEXT("F9Marco"),TEXT("F9Anclaje"),TEXT("Dique")}))
	{
		Consola->SetHiddenInGame(true);
		if(Espacio->GetInstanceCount()>0) Espacio->RemoveInstance(0);
		Forja::Orbita(Puente,this,true);
		TransporteF9=Forja::Movil(this,TEXT("F9Remolque"),FVector(1390,-450,310),.56f);
		PlanetaF9=Forja::Movil(this,TEXT("F9Aurea"),FVector(4100,1200,620));
		SondaF9=Forja::Movil(this,TEXT("F9Sonda"),FVector::ZeroVector,.42f);
		PilotoF9=Forja::Movil(this,TEXT("F9Copiloto"),FVector(559,209,244));
		Forja::Luz(this,FVector(493,197,305),FLinearColor(.58f,.84f,1),26,276);
		Puente.Poner(TEXT("F9Timon"),PosConsola);
		Puente.Poner(TEXT("F9Anclaje"),PosHolo);
		for(int32 I=0;I<MaxModulos;++I) Puente.Poner(TEXT("Dique"),LocalModulo(I));
		for(float X : Porticos)
		{
			Puente.Poner(TEXT("F9Marco"),FVector(X,0,0),0,FVector(EscalaPortico,1,1));
			for(float S : {-1.f,1.f})
			{
				// Cuerpo y pistón tienen profundidades distintas.
				Forja::Limite(this,FVector(X,S*397,190),FVector(84*EscalaPortico,62,231));
				Forja::Limite(this,FVector(X,S*355,189),FVector(28,26,206));
			}
		}
		Puente.Montar();
		// Brújula sustituye la utilería del expositor sin mover el cristal, el suelo o los puntos de uso.
		Distrito::FKit Brujula(this);
		if(!FParse::Param(FCommandLine::Get(),TEXT("BrujulaOriginal")) &&
			Brujula.Preparar({TEXT("BJTraje"),TEXT("BJVitrina"),TEXT("BJArmero"),TEXT("BJSenales"),
				TEXT("BJBodega"),TEXT("BJPopa"),TEXT("BJCostado"),TEXT("BJTecho"),TEXT("BJPlancha"),
				TEXT("BJCubierta"),TEXT("BJCompas"),TEXT("BJMando"),TEXT("BJProa")}))
		{
			for(const auto& PiezaVisual : Brujula.Modelos)
				Brujula.Poner(*PiezaVisual.Key,FVector::ZeroVector);
			Brujula.Montar();
			bCubiertaBrujula=true;
			Carteles[2]->SetRelativeLocation(PosArmadura+FVector(0,-59,322));
			Armadura->SetHiddenInGame(true);
			ArmaduraEsf->SetHiddenInGame(true);
			Armadura->SetCastShadow(false);
			ArmaduraEsf->SetCastShadow(false);
			// Solo instancias sin colisión del maniquí, los soportes de muestra y la varilla del orbe.
			for(auto* Decoracion : {Oro.Get(),Luz.Get(),LuzCil.Get()})
			{
				for(int32 I=Decoracion->GetInstanceCount()-1;I>=0;--I)
				{
					FTransform T;
					if(!Decoracion->GetInstanceTransform(I,T)) continue;
					const FVector P=T.GetLocation();
					const bool bTraje=FBox::BuildAABB(PosArmadura+FVector(0,-10,137),FVector(27,14,71)).IsInside(P);
					const bool bArmas=FBox::BuildAABB(PosArmas+FVector(0,-50,161),FVector(126,9,69)).IsInside(P);
					if(bTraje || bArmas || P.Equals(PosHolo+FVector(0,0,131),.1))
						Decoracion->RemoveInstance(I);
				}
			}
			Forja::Luz(this,FVector(-616,33,253),FLinearColor(.93f,.79f,.62f),43,454);
			Forja::Luz(this,FVector(-328,184,247),FLinearColor(.64f,.88f,1.f),21,298);
			Forja::Luz(this,FVector(-348,-199,220),FLinearColor(.51f,.82f,1.f),19,285);
			Forja::Luz(this,FVector(139,92,283),FLinearColor(.75f,.85f,1.f),36,432);
			UE_LOG(LogTemp,Display,TEXT("BRUJULA_INSTALADA piezas=%d"),Brujula.Modelos.Num());
		}
		// Luz de lectura en los dos grupos de tres módulos.
		for(int32 Inicio : {1,4})
		{
			auto* Lectura=NewObject<UPointLightComponent>(this);
			Lectura->SetupAttachment(GetRootComponent());
			Lectura->SetRelativeLocation(LocalModulo(Inicio)+FVector(0,170,62));
			Lectura->SetIntensityUnits(ELightUnits::Candelas);
			Lectura->SetIntensity(9.f);
			Lectura->SetSourceRadius(34.f);
			Lectura->SetAttenuationRadius(290.f);
			Lectura->SetCastShadows(false);
			Lectura->RegisterComponent();
		}
	}
	// La plancha de Blender ya incluye las marcas y el anillo del proyector.
	if(!bCubiertaBrujula)
	{
		Guia.Orbita(PosHolo+FVector(0,0,.62),155,155,3);
		Cobre.Orbita(PosHolo+FVector(0,0,.72),164,164,2);
		for(int32 I=0;I<48;++I)
		{
			const float A=I*PI/24;
			Cobre.Pieza(PosHolo+FVector(184*FMath::Cos(A),184*FMath::Sin(A),.61),FVector(I%4?10:28,3,.4),FRotator(0,I*7.5f,0));
		}
		for(float Signo : {-1.f,1.f})
			for(float X=-BL+140; X<BL-340; X+=110)
				Guia.Pieza(FVector(X,Signo*240,.55),FVector(68,5,.48),FRotator(0,Signo*22,0));
	}
	Orbital::FLote Panel(this,TEXT("Metal"),FLinearColor(.105f,.202f,.29f),.26f);
	Orbital::FLote Ambar(this,TEXT("Papel"),FLinearColor(1.f,.38f,.059f),2.4f);
	Orbital::Tinte(Pantalla,FLinearColor(.016f,.125f,.129f),.48f);
	Orbital::Tinte(Espacio,FLinearColor(.044f,.029f,.14f),.55f);
	// Travesaño suspendido, sin patas sobre las vitrinas de ambos lados.
	const float EjeTecho=(Porticos[0]+Porticos[1])*.5f;
	Panel.Pieza(FVector(EjeTecho,0,398),FVector(56,546,32));
	for(float S : {-1.f,1.f})
	{
		Cobre.Pieza(FVector(EjeTecho,S*251,390),FVector(61,66,34));
		Guia.Pieza(FVector(EjeTecho,S*251,371),FVector(43,55,5));
		Panel.Trazo(FVector(EjeTecho,S*265,389),FVector(EjeTecho,S*335,342),36,26);
	}
	// Carcasa del terminal y carriles en el puente.
	for(float S : {-1.f,1.f})
	{
		const FVector B=PosConsola+FVector(0,S*132,0);
		Panel.Pieza(B+FVector(13,0,153),FVector(18,19,125));
		Cobre.Pieza(B+FVector(3,-S*9,154),FVector(4,3,112));
		Guia.Pieza(B+FVector(2,0,167),FVector(3,4,73));
		for(int32 I=0;I<4;++I) Ambar.Pieza(B+FVector(2,0,104+6*I),FVector(3,10,3));
		Panel.Trazo(B+FVector(15,0,192),B+FVector(-40,0,96),15,11);
		Cobre.Trazo(B+FVector(9,0,188),B+FVector(-44,0,96),8,3);
		Panel.Pieza(B+FVector(-45,0,42),FVector(9,27,82));
		if(!bCubiertaBrujula)
		{
			for(int32 I=0;I<6;++I)
			{
				const float X=XPuente+42+86*I;
				Panel.Pieza(FVector(X,S*201,AltoPuente+.55),FVector(81,62,.65));
				Cobre.Pieza(FVector(X,S*171,AltoPuente+1),FVector(81,3,.4));
				for(int32 J=-1;J<=1;++J) Guia.Pieza(FVector(X+J*16,S*201,AltoPuente+1),FVector(5,34,.42),FRotator(0,S*30,0));
			}
		}
		Panel.Pieza(PosConsola+FVector(-46,S*68,35),FVector(4,101,51));
		for(int32 I=0;I<8;++I)
			Cobre.Pieza(PosConsola+FVector(-49,S*(30+11*I),35),FVector(3,4,39),FRotator(0,0,S*19));
	}
	for(float Z : {100.f,210.f}) Cobre.Pieza(PosConsola+FVector(12,0,Z),FVector(9,249,5));
	for(int32 I=0;I<MaxModulos;++I)
	{
		const FVector B=LocalModulo(I);
		Cobre.Orbita(B+FVector(0,0,.7),28,28,2.6f,24);
		Panel.Pieza(B+FVector(0,0,131),FVector(66,53,8));
		Ambar.Pieza(B+FVector(0,27,131),FVector(49,2,2));
		for(float S : {-1.f,1.f})
		{
			Panel.Pieza(B+FVector(S*36,-18,53),FVector(7,39,157));
			Cobre.Pieza(B+FVector(S*36,3,52),FVector(4,4,151));
			Panel.Trazo(B+FVector(S*34,0,87),B+FVector(S*20,0,119),10,6);
			for(int32 K=0;K<5;++K)
				Ambar.Pieza(B+FVector(S*36,6,6+6*K),FVector(6,2,2));
		}
	}
	// Cabecera al frente del mueble, fuera del bisel del casco.
	ActualizarCartelCasillero();
	const FVector RotuloCarga=CartelCasillero->GetRelativeLocation()-FVector(0,7,0);
	Panel.Pieza(RotuloCarga,FVector(340,10,47));
	CartelCasillero->SetTextRenderColor(FColor(9,19,29));
	for(float S : {-1.f,1.f})
	{
		Cobre.Pieza(RotuloCarga+FVector(0,0,S*23),FVector(342,11,3));
		Guia.Pieza(RotuloCarga+FVector(S*155,6,0),FVector(5,2,25));
	}
	// El rótulo debe quedar por delante de la costilla inclinada del puente.
	const FVector Cabecera=Carteles[6]->GetRelativeLocation()-FVector(0,8,0);
	Panel.Pieza(Cabecera,FVector(312,10,34));
	for(float S : {-1.f,1.f})
	{
		Cobre.Pieza(Cabecera+FVector(0,4,S*17),FVector(314,4,2));
		Guia.Pieza(Cabecera+FVector(S*144,6,0),FVector(6,2,20));
		Panel.Pieza(Cabecera+FVector(S*135,-28,-8),FVector(8,54,13));
	}
	Panel.Terminar(); Ambar.Terminar();

	Guia.Terminar(); Cobre.Terminar();
	UE_LOG(LogTemp, Display, TEXT("NaveBase: llegada en %s"), *PuntoLlegada().ToString());
	MatHolograma = Holograma->CreateDynamicMaterialInstance(0);
	PintarHolograma();
	if (Modulos.Num() == 0)
	{
		ArmarBahia();
	}
}

bool ANaveBase::EnMandosDeViaje(FVector P) const
{
	const FVector Local=GetActorTransform().InverseTransformPosition(P);
	return FVector::Dist(Local,PosHolo+FVector(0,0,95))<=345 ||
		FVector::Dist(Local,PosConsola+FVector(0,0,95))<=330;
}

FVector ANaveBase::PosicionConsolaCentral() const
{
	return GetActorTransform().TransformPosition(PosHolo);
}

int32 ANaveBase::NumMundos() const
{
	return UE_ARRAY_COUNT(Mundos);
}

FString ANaveBase::NombreMundo(int32 i) const
{
	return (i >= 0 && i < NumMundos()) ? FString(Mundos[i].Nombre) : FString();
}

int32 ANaveBase::BuscarMundo(const FString& Texto) const
{
	if (Texto.IsNumeric())
	{
		const int32 N = FCString::Atoi(*Texto) - 1;
		return (N >= 0 && N < NumMundos()) ? N : INDEX_NONE;
	}
	for (int32 i = 0; i < NumMundos(); ++i)
	{
		if (FString(Mundos[i].Nombre).StartsWith(Texto, ESearchCase::IgnoreCase) || IdiomaJE::Tr(Mundos[i].Nombre).StartsWith(Texto, ESearchCase::IgnoreCase))
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool ANaveBase::MundoJugable(int32 i) const
{
	return i == MundoPuerto || i == MundoMinas || i == MundoSaldo;
}

void ANaveBase::FijarMundoActual(int32 i)
{
	if (i < 0 || i >= NumMundos())
	{
		return;
	}
	Mundo = i;
	ActualizarRotulos();
	PintarHolograma();
}

/** Carteles del interior. Se llama al empezar, al cambiar de mundo y al cambiar de idioma. */
void ANaveBase::ActualizarRotulos()
{
	bRotulosEnIngles = IdiomaJE::Ingles();
	// En patrulla la tienda no escribe el saldo aquí y queda este rótulo.
	const FString Inicial[] = {TEXT("BIO-TERMINAL\n[E] abrir"), TEXT("BIO-TERMINAL\n[E] open")};
	const FString Escrito = CartelPantalla->Text.ToString();
	if (Escrito == Inicial[0] || Escrito == Inicial[1]) CartelPantalla->SetText(FText::FromString(Inicial[bRotulosEnIngles ? 1 : 0]));
	Carteles[0]->SetText(IdiomaJE::Texto(TEXT("MEJORAS DE LA NAVE")));
	Carteles[1]->SetText(IdiomaJE::Texto(Mundo == MundoMinas ? TEXT("SALIR A NADIR") : Mundo == MundoSaldo ? TEXT("SALIR A SALDO FINAL") : TEXT("A LA TIENDA")));
	Carteles[2]->SetText(IdiomaJE::Texto(TEXT("ARMADURA")));
	Carteles[3]->SetText(IdiomaJE::Texto(TEXT("ARMAS")));
	Carteles[6]->SetText(IdiomaJE::Texto(TEXT("BAHIA DE INSTALACIONES")));
	for (int32 i = 0; i < NombresModulo.Num(); ++i) PintarModulo(i);
	ActualizarCartelCasillero();
	PintarHolograma();
}

void ANaveBase::FijarRumbo(int32 i)
{
	if (i < 0 || i >= NumMundos())
	{
		return;
	}
	RumboElegido = i;
	PintarHolograma();
}

void ANaveBase::PintarHolograma()
{
	const int32 Mostrar = Previa != INDEX_NONE ? Previa : RumboElegido;
	const FMundo& M = Mundos[FMath::Clamp(Mostrar, 0, NumMundos() - 1)];
	if (MatHolograma)
	{
		MatHolograma->SetVectorParameterValue(TEXT("ColorTierra"), M.Tierra);
		MatHolograma->SetVectorParameterValue(TEXT("ColorMar"), M.Mar);
		MatHolograma->SetScalarParameterValue(TEXT("Escala"), M.Escala);
		MatHolograma->SetScalarParameterValue(TEXT("Umbral"), M.Umbral);
		MatHolograma->SetScalarParameterValue(TEXT("Polos"), M.Polos);
		MatHolograma->SetScalarParameterValue(TEXT("Gas"), M.Gas);
	}
	LuzHolograma->SetLightColor(M.Tierra * 0.5f + M.Mar * 0.5f);
	const FString Texto = Mostrar != RumboElegido
		? JE_FORMATO("Viendo: %s", "Viewing: %s", *IdiomaJE::Tr(M.Nombre))
		: (RumboElegido == Mundo ? JE_FORMATO("%s  (aquí estás)", "%s  (you are here)", *IdiomaJE::Tr(M.Nombre)) : JE_FORMATO("Rumbo: %s", "Course: %s", *IdiomaJE::Tr(M.Nombre)));
	Carteles[4]->SetText(FText::FromString(Texto));
	Carteles[4]->SetTextRenderColor(M.Tierra.ToFColor(true));
}

FLinearColor ANaveBase::ColorTierra(int32 i) const
{
	return (i >= 0 && i < NumMundos()) ? Mundos[i].Tierra : FLinearColor::White;
}

FLinearColor ANaveBase::ColorMar(int32 i) const
{
	return (i >= 0 && i < NumMundos()) ? Mundos[i].Mar : FLinearColor::Black;
}

FString ANaveBase::DescripcionMundo(int32 i) const
{
	return (i >= 0 && i < NumMundos()) ? FString(Mundos[i].Descripcion) : FString();
}

void ANaveBase::VistaPrevia(int32 i)
{
	const int32 Nueva = (i >= 0 && i < NumMundos()) ? i : INDEX_NONE;
	if (Nueva != Previa)
	{
		Previa = Nueva;
		PintarHolograma();
	}
}

void ANaveBase::CapturarHolo(bool bSi)
{
	if (bSi && !ImagenHolo)
	{
		ImagenHolo = NewObject<UTextureRenderTarget2D>(this, TEXT("ImagenHolo"));
		ImagenHolo->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA16f;
		ImagenHolo->ClearColor = FLinearColor::Black;
		ImagenHolo->InitAutoFormat(512, 512);
		ImagenHolo->UpdateResourceImmediate(true);
		CamaraHolo->TextureTarget = ImagenHolo;
		// Solo el planeta sobre negro: sin cielo, niebla ni nubes.
		TArray<FEngineShowFlagsSetting> Banderas;
		for (const TCHAR* Bandera : { TEXT("Atmosphere"), TEXT("Fog"), TEXT("VolumetricFog"), TEXT("Cloud"), TEXT("SkyLighting") })
		{
			FEngineShowFlagsSetting Ajuste;
			Ajuste.ShowFlagName = Bandera;
			Ajuste.Enabled = false;
			Banderas.Add(Ajuste);
		}
		CamaraHolo->SetShowFlagSettings(Banderas);
		CamaraHolo->ClearShowOnlyComponents();
		CamaraHolo->ShowOnlyComponent(Holograma.Get());
	}
	CamaraHolo->bCaptureEveryFrame = bSi;
}
