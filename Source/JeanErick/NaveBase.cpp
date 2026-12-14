#include "NaveBase.h"

#include "MuestraVendible.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

namespace
{
	// Medidas utiles (locales, origen en el centro del piso, +X hacia la cabina).
	constexpr float BL = ANaveBase::Largo * 0.5f;
	constexpr float BA = ANaveBase::Ancho * 0.5f;
	constexpr float BH = ANaveBase::Alto;
	constexpr float BG = 30.f; // grosor del casco

	const FVector PosConsola(BL - 170.f, 0.f, 0.f);
	const FVector PosEscotilla(-BL + 120.f, 0.f, 0.f);
	const FVector PosCasillero(-150.f, -BA + BG, 0.f);
	const FVector PosArmadura(-300.f, BA - 100.f, 0.f);
	const FVector PosArmas(200.f, BA - BG, 0.f);

	FVector Casilla(int32 i)
	{
		const int32 Fila = i / 3;
		const int32 Col = i % 3;
		return PosCasillero + FVector((Col - 1) * 115.f, 45.f, 50.f + Fila * 95.f);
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
	Armadura = Pieza(TEXT("Armadura"), Cubo.Object, TEXT("MI_Nave_Armadura"), false);
	ArmaduraEsf = Pieza(TEXT("ArmaduraEsf"), Esf.Object, TEXT("MI_Nave_Armadura"), false);
	Madera = Pieza(TEXT("Cajas"), Cubo.Object, TEXT("MI_Nave_Bodega"), true);
	Oro = Pieza(TEXT("Oro"), Cubo.Object, TEXT("MI_Nave_Oro"), false);
	OroCil = Pieza(TEXT("OroCil"), Cil.Object, TEXT("MI_Nave_Oro"), false);

	// Planeta holografico de la consola del centro.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Holo(TEXT("/Game/Nave/Materiales/MI_Nave_Holo.MI_Nave_Holo"));
	Holograma = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Holograma"));
	Holograma->SetupAttachment(Raiz);
	Holograma->SetStaticMesh(Esf.Object);
	Holograma->SetRelativeLocation(FVector(0.f, 0.f, 175.f));
	Holograma->SetRelativeScale3D(FVector(1.1f));
	Holograma->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Holograma->SetCastShadow(false);
	if (Holo.Succeeded())
	{
		Holograma->SetMaterial(0, Holo.Object);
	}
	LuzHolograma = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzHolograma"));
	LuzHolograma->SetupAttachment(Raiz);
	LuzHolograma->SetRelativeLocation(FVector(0.f, 0.f, 175.f));
	LuzHolograma->SetIntensityUnits(ELightUnits::Candelas);
	LuzHolograma->SetIntensity(12.f);
	LuzHolograma->SetAttenuationRadius(500.f);
	LuzHolograma->SetCastShadows(false);
	Luz->SetCastShadow(false);
	LuzCil->SetCastShadow(false);
	Pantalla->SetCastShadow(false);
	Espacio->SetCastShadow(false);

	// Luces del techo: blancas y un poco frias, de nave.
	for (int32 i = 0; i < 3; ++i)
	{
		UPointLightComponent* P = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("LuzTecho%d"), i + 1));
		P->SetupAttachment(Raiz);
		P->SetIntensityUnits(ELightUnits::Candelas);
		P->SetIntensity(30.f);
		P->SetLightColor(FLinearColor(0.80f, 0.90f, 1.0f));
		P->SetAttenuationRadius(950.f);
		P->SetSourceRadius(30.f);
		Luces.Add(P);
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
	Cartel(TEXT("CartelTerminal"), 30.f)->SetText(FText::FromString(TEXT("MEJORAS DE LA NAVE")));
	Cartel(TEXT("CartelEscotilla"), 30.f)->SetText(FText::FromString(TEXT("BA LA TIENDA")));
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

void ANaveBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Armar();
}

void ANaveBase::Armar()
{
	for (UInstancedStaticMeshComponent* P : { Casco.Get(), Piso.Get(), Metal.Get(), MetalCil.Get(), Consola.Get(), Pantalla.Get(),
		Espacio.Get(), Luz.Get(), LuzCil.Get(), Armadura.Get(), ArmaduraEsf.Get(), Madera.Get(), Oro.Get(), OroCil.Get() })
	{
		P->ClearInstances();
	}

	// ---------- Casco: piso, techo y paredes ----------
	Caja(Piso, FVector(0.f, 0.f, -20.f), FVector(Largo, Ancho, 20.f));
	Caja(Casco, FVector(0.f, 0.f, BH), FVector(Largo, Ancho, 20.f));
	Caja(Casco, FVector(0.f, -BA + BG * 0.5f, 0.f), FVector(Largo, BG, BH));
	Caja(Casco, FVector(0.f, BA - BG * 0.5f, 0.f), FVector(Largo, BG, BH));
	Caja(Casco, FVector(-BL + BG * 0.5f, 0.f, 0.f), FVector(BG, Ancho, BH));
	// Cabina: pared baja, ventanal grande y pared de arriba.
	Caja(Casco, FVector(BL - BG * 0.5f, 0.f, 0.f), FVector(BG, Ancho, 110.f));
	Caja(Casco, FVector(BL - BG * 0.5f, 0.f, 330.f), FVector(BG, Ancho, BH - 330.f));
	Caja(Espacio, FVector(BL - BG * 0.5f, 0.f, 110.f), FVector(10.f, Ancho - 2.f * BG, 220.f));
	for (float Y : { -200.f, 0.f, 200.f })
	{
		Caja(Metal, FVector(BL - BG - 4.f, Y, 110.f), FVector(10.f, 14.f, 220.f)); // parteluces
	}

	// Costillas del casco en paredes y techo.
	for (float X = -BL + 250.f; X < BL - 100.f; X += 250.f)
	{
		Caja(Metal, FVector(X, -BA + BG + 6.f, 0.f), FVector(22.f, 12.f, BH));
		Caja(Metal, FVector(X, BA - BG - 6.f, 0.f), FVector(22.f, 12.f, BH));
		Caja(Metal, FVector(X, 0.f, BH - 14.f), FVector(22.f, Ancho - 2.f * BG, 14.f));
	}

	// Ojos de buey a los lados.
	for (float X : { -BL + 375.f, 125.f })
	{
		for (float S : { -1.f, 1.f })
		{
			const float Y = S * (BA - BG * 0.5f);
			Caja(Metal, FVector(X, Y - S * 6.f, 150.f), FVector(150.f, 14.f, 130.f));
			Caja(Espacio, FVector(X, Y - S * 12.f, 165.f), FVector(120.f, 6.f, 100.f));
		}
	}

	// Tiras de luz en el piso y paneles de luz en el techo.
	Caja(Luz, FVector(0.f, -BA + BG + 30.f, 0.f), FVector(Largo - 2.f * BG - 40.f, 6.f, 2.f));
	Caja(Luz, FVector(0.f, BA - BG - 30.f, 0.f), FVector(Largo - 2.f * BG - 40.f, 6.f, 2.f));
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		const float X = (i - 1) * 420.f;
		Caja(Metal, FVector(X, 0.f, BH - 10.f), FVector(230.f, 90.f, 8.f));
		Caja(Luz, FVector(X, 0.f, BH - 14.f), FVector(200.f, 60.f, 4.f));
		Luces[i]->SetRelativeLocation(FVector(X, 0.f, BH - 60.f));
	}

	// ---------- Terminal de mejoras (cabina) ----------
	Caja(Consola, PosConsola, FVector(90.f, 280.f, 95.f));
	Caja(Consola, PosConsola + FVector(30.f, 0.f, 95.f), FVector(20.f, 240.f, 120.f));
	Caja(Pantalla, PosConsola + FVector(19.f, 0.f, 103.f), FVector(2.f, 220.f, 104.f));
	Caja(Luz, PosConsola + FVector(-46.f, 0.f, 80.f), FVector(2.f, 270.f, 4.f));
	Caja(MetalCil, PosConsola + FVector(-120.f, 0.f, 0.f), FVector(14.f, 14.f, 48.f));   // silla
	Caja(Consola, PosConsola + FVector(-120.f, 0.f, 48.f), FVector(60.f, 60.f, 10.f));
	Caja(Consola, PosConsola + FVector(-150.f, 0.f, 58.f), FVector(10.f, 60.f, 60.f));

	// ---------- Escotilla para volver a la tienda ----------
	Caja(Metal, FVector(-BL + BG + 4.f, 0.f, 0.f), FVector(12.f, 240.f, 300.f));        // marco
	Caja(Consola, FVector(-BL + BG + 10.f, 0.f, 10.f), FVector(6.f, 200.f, 270.f));      // puerta
	Caja(Luz, FVector(-BL + BG + 14.f, 0.f, 140.f), FVector(2.f, 6.f, 120.f));           // raya de luz
	Caja(MetalCil, PosEscotilla, FVector(170.f, 170.f, 3.f));
	Caja(LuzCil, PosEscotilla + FVector(0.f, 0.f, 0.5f), FVector(180.f, 180.f, 2.f));

	// ---------- Casillero (cosas tuyas, no para vender) ----------
	Caja(Consola, PosCasillero + FVector(0.f, 8.f, 0.f), FVector(370.f, 10.f, 250.f));      // fondo
	for (float Z : { 0.f, 30.f, 125.f, 220.f })
	{
		Caja(Metal, PosCasillero + FVector(0.f, 45.f, Z), FVector(370.f, 75.f, Z == 0.f ? 30.f : 6.f));
	}
	for (float X : { -185.f, -57.f, 57.f, 185.f })
	{
		Caja(Metal, PosCasillero + FVector(X, 45.f, 0.f), FVector(8.f, 75.f, 250.f));
	}
	Caja(Madera, PosCasillero + FVector(260.f, 50.f, 0.f), FVector(70.f, 70.f, 60.f));
	Caja(Madera, PosCasillero + FVector(260.f, 50.f, 60.f), FVector(55.f, 55.f, 45.f));

	// ---------- Soporte de armadura ----------
	Caja(MetalCil, PosArmadura, FVector(80.f, 80.f, 8.f));
	Caja(MetalCil, PosArmadura, FVector(8.f, 8.f, 110.f));
	Caja(Armadura, PosArmadura + FVector(0.f, 0.f, 100.f), FVector(40.f, 62.f, 70.f));              // pecho
	Caja(ArmaduraEsf, PosArmadura + FVector(0.f, -40.f, 150.f), FVector(32.f, 32.f, 28.f));         // hombreras
	Caja(ArmaduraEsf, PosArmadura + FVector(0.f, 40.f, 150.f), FVector(32.f, 32.f, 28.f));
	Caja(ArmaduraEsf, PosArmadura + FVector(0.f, 0.f, 175.f), FVector(40.f, 38.f, 44.f));           // casco
	Caja(Luz, PosArmadura + FVector(-19.f, 0.f, 195.f), FVector(4.f, 26.f, 7.f));                    // visor
	Caja(Metal, PosArmadura + FVector(0.f, 0.f, 90.f), FVector(44.f, 66.f, 12.f));                   // cinturon

	// ---------- Estante de armas ----------
	Caja(Metal, PosArmas + FVector(0.f, -8.f, 80.f), FVector(300.f, 10.f, 170.f));
	for (int32 i = 0; i < 3; ++i)
	{
		const float Z = 110.f + i * 50.f;
		Caja(Metal, PosArmas + FVector(-120.f, -20.f, Z - 8.f), FVector(10.f, 20.f, 8.f));
		Caja(Metal, PosArmas + FVector(120.f, -20.f, Z - 8.f), FVector(10.f, 20.f, 8.f));
		Caja(Armadura, PosArmas + FVector(-10.f + i * 15.f, -24.f, Z), FVector(200.f - i * 40.f, 10.f, 14.f));
		Caja(Luz, PosArmas + FVector(80.f - i * 20.f, -30.f, Z + 4.f), FVector(20.f, 2.f, 4.f));
	}

	// ---------- Consola del centro: planeta holografico ----------
	Caja(MetalCil, FVector::ZeroVector, FVector(200.f, 200.f, 14.f));                 // base
	Caja(OroCil, FVector(0.f, 0.f, 14.f), FVector(206.f, 206.f, 3.f));                 // filo dorado
	Caja(MetalCil, FVector(0.f, 0.f, 17.f), FVector(110.f, 110.f, 70.f));              // columna
	Caja(OroCil, FVector(0.f, 0.f, 87.f), FVector(150.f, 150.f, 5.f));
	Caja(MetalCil, FVector(0.f, 0.f, 92.f), FVector(140.f, 140.f, 8.f));               // proyector
	Caja(LuzCil, FVector(0.f, 0.f, 100.f), FVector(110.f, 110.f, 2.f));                // anillo de luz
	Caja(LuzCil, FVector(0.f, 0.f, 101.f), FVector(4.f, 4.f, 60.f));                   // rayo al planeta

	// ---------- Detalles dorados (lujo moderno) ----------
	Caja(Oro, FVector(0.f, -BA + BG + 2.f, 0.f), FVector(Largo - 2.f * BG, 4.f, 10.f));   // zoclo dorado
	Caja(Oro, FVector(0.f, BA - BG - 2.f, 0.f), FVector(Largo - 2.f * BG, 4.f, 10.f));
	Caja(Oro, PosConsola + FVector(-46.f, 0.f, 92.f), FVector(4.f, 282.f, 4.f));            // filo de la consola
	Caja(Oro, PosCasillero + FVector(0.f, 45.f, 250.f), FVector(376.f, 78.f, 4.f));         // tapa del casillero
	Caja(Oro, FVector(-BL + BG + 4.f, 0.f, 300.f), FVector(14.f, 244.f, 6.f));              // escotilla

	const float D = BG + 14.f;
	Carteles[0]->SetRelativeLocation(FVector(BL - D, 0.f, 350.f));
	Carteles[0]->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Carteles[1]->SetRelativeLocation(FVector(-BL + D, 0.f, 330.f));
	Carteles[1]->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
	Carteles[2]->SetRelativeLocation(FVector(PosArmadura.X, BA - D, 260.f));
	Carteles[2]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[3]->SetRelativeLocation(FVector(PosArmas.X, BA - D, 280.f));
	Carteles[3]->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Carteles[4]->SetRelativeLocation(FVector(0.f, 0.f, 260.f));
	CartelCasillero->SetRelativeLocation(FVector(PosCasillero.X, -BA + D, 285.f));
	CartelCasillero->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
}

void ANaveBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Tiempo += DeltaSeconds;
	// El planeta gira despacio y flota un poquito.
	Holograma->SetRelativeRotation(FRotator(0.f, Tiempo * 12.f, 15.f));
	Holograma->SetRelativeLocation(FVector(0.f, 0.f, 175.f + FMath::Sin(Tiempo * 1.5f) * 4.f));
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
	return GetActorTransform().TransformPosition(PosCasillero + FVector(0.f, 110.f, 0.f));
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
	MatHolograma = Holograma->CreateDynamicMaterialInstance(0);
	PintarHolograma();
}

FVector ANaveBase::PosicionConsolaCentral() const
{
	return GetActorTransform().TransformPosition(FVector::ZeroVector);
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
