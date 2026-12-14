#include "NaveBase.h"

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

namespace
{
	// Medidas (locales, origen en el centro del piso, +X hacia la cabina).
	// El casco no es una caja: el corte es un octagono (esquinas biseladas abajo y
	// sobre todo arriba), con arcos dorados cada 3 m, un puente elevado al frente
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
	const FVector PosArmadura(-470.f, BA - 140.f, 0.f);
	const FVector PosArmas(-20.f, BA, 0.f);
	const FVector PosHolo(-150.f, 0.f, 0.f);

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
	VidrioCil = Pieza(TEXT("VidrioCil"), Cil.Object, TEXT("MI_Nave_VidrioNave"), false);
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
	for (float X = -BL + 300.f; X < BL - 150.f; X += 300.f)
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
	for (const FVector2D P : { FVector2D(-760.f, -1.f), FVector2D(60.f, -1.f), FVector2D(-760.f, 1.f), FVector2D(470.f, 1.f) })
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
	Carteles[2]->SetRelativeLocation(FVector(PosArmadura.X, BA - 40.f, BH - BisArriba + 40.f));
	Carteles[2]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[3]->SetRelativeLocation(FVector(PosArmas.X, BA - 40.f, 310.f));
	Carteles[3]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[4]->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 270.f));
	CartelCasillero->SetRelativeLocation(FVector(PosCasillero.X, -BA + 40.f, 310.f));
	CartelCasillero->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
}

void ANaveBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	// El planeta gira despacio y flota un poquito.
	Holograma->SetRelativeRotation(FRotator(0.f, Tiempo * 12.f, 15.f));
	Holograma->SetRelativeLocation(PosHolo + FVector(0.f, 0.f, 175.f + FMath::Sin(Tiempo * 1.5f) * 4.f));
	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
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
	CartelCasillero->SetText(FText::FromString(FString::Printf(TEXT("CASILLERO  %d/%d"), NumGuardadas(), NumCasillas)));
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
	};

	// Por ahora son de prueba: los planetas de verdad vendran con los dibujos.
	const FMundo Mundos[] = {
		{ TEXT("Puerto Madera"), FLinearColor(0.25f, 1.0f, 0.45f), FLinearColor(0.05f, 0.35f, 1.0f), 2.5f, 0.10f, 1.f, 0.f },
		{ TEXT("Kharos"),        FLinearColor(1.0f, 0.45f, 0.12f), FLinearColor(0.45f, 0.08f, 0.04f), 3.2f, -0.15f, 0.f, 0.f },
		{ TEXT("Glacia"),        FLinearColor(0.85f, 0.97f, 1.0f), FLinearColor(0.15f, 0.55f, 0.9f), 2.0f, 0.0f, 1.f, 0.f },
		{ TEXT("Veridia"),       FLinearColor(0.10f, 0.75f, 0.15f), FLinearColor(0.02f, 0.25f, 0.12f), 4.0f, -0.25f, 0.f, 0.f },
		{ TEXT("Nebulon"),       FLinearColor(0.85f, 0.35f, 1.0f), FLinearColor(0.20f, 0.10f, 0.60f), 2.0f, 0.0f, 0.f, 1.f },
	};
}

void ANaveBase::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Display, TEXT("NaveBase: llegada en %s"), *PuntoLlegada().ToString());
	MatHolograma = Holograma->CreateDynamicMaterialInstance(0);
	PintarHolograma();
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
		if (FString(Mundos[i].Nombre).StartsWith(Texto, ESearchCase::IgnoreCase))
		{
			return i;
		}
	}
	return INDEX_NONE;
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
	const FMundo& M = Mundos[FMath::Clamp(RumboElegido, 0, NumMundos() - 1)];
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
	const FString Texto = RumboElegido == Mundo
		? FString::Printf(TEXT("%s  (aqui estas)"), M.Nombre)
		: FString::Printf(TEXT("Rumbo: %s"), M.Nombre);
	Carteles[4]->SetText(FText::FromString(Texto));
	Carteles[4]->SetTextRenderColor(M.Tierra.ToFColor(true));
}
