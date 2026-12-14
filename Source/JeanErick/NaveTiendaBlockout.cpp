#include "NaveTiendaBlockout.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Colores de cada zona (se usan si bUsarColores esta encendido).
	const FLinearColor ColorSuelo(0.20f, 0.20f, 0.22f);
	const FLinearColor ColorParedes(0.55f, 0.55f, 0.58f);
	const FLinearColor ColorVentas(1.00f, 0.45f, 0.10f);       // naranja
	const FLinearColor ColorExhibidores(0.20f, 0.45f, 1.00f);  // azul
	const FLinearColor ColorTablero(0.20f, 0.80f, 0.30f);      // verde
	const FLinearColor ColorMisiones(1.00f, 0.85f, 0.10f);     // amarillo
	const FLinearColor ColorComputadora(0.60f, 0.30f, 1.00f);  // morado
	const FLinearColor ColorEntrada(0.10f, 0.90f, 0.90f);      // celeste
	const FLinearColor ColorBodega(0.90f, 0.20f, 0.20f);       // rojo
	const FLinearColor ColorGris(0.45f, 0.45f, 0.45f);
}

ANaveTiendaBlockout::ANaveTiendaBlockout()
{
	PrimaryActorTick.bCanEverTick = false;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	// Cubo de 100x100x100 cm con el centro en el medio, y su material que acepta un color.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	MallaCubo = Cubo.Object;
	MaterialBase = Material.Object;

	// Materiales sci-fi por zona (los crea Tools/CrearMaterialesNave.py en /Game/Nave/Materiales).
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatSuelo(TEXT("/Game/Nave/Materiales/MI_Nave_Suelo.MI_Nave_Suelo"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatParedes(TEXT("/Game/Nave/Materiales/MI_Nave_Paredes.MI_Nave_Paredes"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatVentas(TEXT("/Game/Nave/Materiales/MI_Nave_MostradorVentas.MI_Nave_MostradorVentas"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatExhibidores(TEXT("/Game/Nave/Materiales/MI_Nave_Exhibidores.MI_Nave_Exhibidores"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatTablero(TEXT("/Game/Nave/Materiales/MI_Nave_Tablero.MI_Nave_Tablero"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatMisiones(TEXT("/Game/Nave/Materiales/MI_Nave_MostradorMisiones.MI_Nave_MostradorMisiones"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatCompu(TEXT("/Game/Nave/Materiales/MI_Nave_Computadora.MI_Nave_Computadora"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatEntrada(TEXT("/Game/Nave/Materiales/MI_Nave_Entrada.MI_Nave_Entrada"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatBodega(TEXT("/Game/Nave/Materiales/MI_Nave_Bodega.MI_Nave_Bodega"));
	MaterialSuelo = MatSuelo.Object;
	MaterialParedes = MatParedes.Object;
	MaterialMostradorVentas = MatVentas.Object;
	MaterialExhibidores = MatExhibidores.Object;
	MaterialTablero = MatTablero.Object;
	MaterialMostradorMisiones = MatMisiones.Object;
	MaterialComputadora = MatCompu.Object;
	MaterialEntrada = MatEntrada.Object;
	MaterialBodega = MatBodega.Object;

	Suelo = CrearPieza(TEXT("Suelo"));
	Paredes = CrearPieza(TEXT("Paredes"));
	MostradorVentas = CrearPieza(TEXT("MostradorVentas"));
	Exhibidores = CrearPieza(TEXT("Exhibidores"));
	Tablero = CrearPieza(TEXT("Tablero"));
	MostradorMisiones = CrearPieza(TEXT("MostradorMisiones"));
	Computadora = CrearPieza(TEXT("Computadora"));
	Entrada = CrearPieza(TEXT("Entrada"));
	Bodega = CrearPieza(TEXT("Bodega"));

	// La alfombra de la entrada no debe estorbar al caminar.
	Entrada->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CartelVentas = CrearCartel(TEXT("CartelVentas"), TEXT("Mostrador de ventas"));
	CartelExhibidores = CrearCartel(TEXT("CartelExhibidores"), TEXT("Exhibidores"));
	CartelTablero = CrearCartel(TEXT("CartelTablero"), TEXT("Tablero de contratos"));
	CartelMisiones = CrearCartel(TEXT("CartelMisiones"), TEXT("Mostrador de misiones"));
	CartelComputadora = CrearCartel(TEXT("CartelComputadora"), TEXT("Computadora de mejoras"));
	CartelEntrada = CrearCartel(TEXT("CartelEntrada"), TEXT("Entrada de clientes"));
	CartelBodega = CrearCartel(TEXT("CartelBodega"), TEXT("Bodega / rampa (por definir)"));

	for (int32 i = 0; i < 6; ++i)
	{
		UPointLightComponent* Luz = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i + 1));
		Luz->SetupAttachment(Raiz);
		Luz->SetIntensityUnits(ELightUnits::Candelas);
		Luz->SetSourceRadius(20.f);
		Luces.Add(Luz);
	}
}

UInstancedStaticMeshComponent* ANaveTiendaBlockout::CrearPieza(const FName& Nombre)
{
	UInstancedStaticMeshComponent* Pieza = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nombre);
	Pieza->SetupAttachment(Raiz);
	Pieza->SetStaticMesh(MallaCubo);
	Pieza->SetCollisionProfileName(TEXT("BlockAll"));
	return Pieza;
}

UTextRenderComponent* ANaveTiendaBlockout::CrearCartel(const FName& Nombre, const FString& Texto)
{
	UTextRenderComponent* Cartel = CreateDefaultSubobject<UTextRenderComponent>(Nombre);
	Cartel->SetupAttachment(Raiz);
	Cartel->SetText(FText::FromString(Texto));
	Cartel->SetHorizontalAlignment(EHTA_Center);
	Cartel->SetVerticalAlignment(EVRTA_TextCenter);
	Cartel->SetWorldSize(40.f);
	Cartel->SetTextRenderColor(FColor::White);
	// El texto mira hacia +X por defecto; lo giramos para que se lea desde la entrada.
	Cartel->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Cartel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Cartel;
}

void ANaveTiendaBlockout::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ArmarNave();
}

void ANaveTiendaBlockout::AgregarCaja(UInstancedStaticMeshComponent* Pieza, const FVector& Centro, const FVector& Tamano)
{
	// El cubo base mide 100 cm y su centro esta en el medio: escalamos y subimos la mitad del alto.
	const FVector Escala = Tamano / 100.f;
	const FVector Posicion(Centro.X, Centro.Y, Centro.Z + Tamano.Z * 0.5f);
	Pieza->AddInstance(FTransform(FRotator::ZeroRotator, Posicion, Escala));
}

void ANaveTiendaBlockout::PintarPieza(UInstancedStaticMeshComponent* Pieza, UMaterialInterface* MaterialZona, const FLinearColor& Color)
{
	if (bUsarMateriales && MaterialZona)
	{
		Pieza->SetMaterial(0, MaterialZona);
		return;
	}
	if (!MaterialBase)
	{
		return;
	}
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(MaterialBase, this);
	Mat->SetVectorParameterValue(TEXT("Color"), bUsarColores ? Color : ColorGris);
	Pieza->SetMaterial(0, Mat);
}

void ANaveTiendaBlockout::ColocarCartel(UTextRenderComponent* Cartel, const FVector& Posicion, bool bVisible)
{
	Cartel->SetRelativeLocation(Posicion);
	Cartel->SetVisibility(bMostrarCarteles && bVisible);
}

void ANaveTiendaBlockout::ArmarNave()
{
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Piezas = {
		Suelo, Paredes, MostradorVentas, Exhibidores, Tablero,
		MostradorMisiones, Computadora, Entrada, Bodega };

	for (UInstancedStaticMeshComponent* Pieza : Piezas)
	{
		Pieza->ClearInstances();
	}

	const float L = Largo * 0.5f;   // de centro a pared de arriba (+X) o de abajo (-X)
	const float A = Ancho * 0.5f;   // de centro a pared izquierda (-Y) o derecha (+Y)
	const float G = GrosorParedes;
	const float H = AltoParedes;

	// ---------- Suelo y techo ----------
	// El piso sobresale 2 cm para tapar el piso del nivel si la nave esta apoyada encima.
	AgregarCaja(Suelo, FVector(0.f, 0.f, -18.f), FVector(Largo, Ancho, 20.f));
	if (bConTecho)
	{
		AgregarCaja(Paredes, FVector(0.f, 0.f, H), FVector(Largo, Ancho, 20.f));
	}

	// ---------- Paredes ----------
	// Arriba (fondo, detras del mostrador de ventas)
	AgregarCaja(Paredes, FVector(L - G * 0.5f, 0.f, 0.f), FVector(G, Ancho, H));
	// Izquierda y derecha
	AgregarCaja(Paredes, FVector(0.f, -A + G * 0.5f, 0.f), FVector(Largo, G, H));
	AgregarCaja(Paredes, FVector(0.f, A - G * 0.5f, 0.f), FVector(Largo, G, H));
	// Abajo: dos tramos con el hueco de la entrada al centro
	const float Puerta = FMath::Min(AnchoEntrada, Ancho - 2.f * G - 100.f);
	const float Tramo = (Ancho - Puerta) * 0.5f;
	AgregarCaja(Paredes, FVector(-L + G * 0.5f, -(Puerta * 0.5f + Tramo * 0.5f), 0.f), FVector(G, Tramo, H));
	AgregarCaja(Paredes, FVector(-L + G * 0.5f, (Puerta * 0.5f + Tramo * 0.5f), 0.f), FVector(G, Tramo, H));

	// ---------- Mostrador de ventas (arriba, al centro) ----------
	const FVector PosVentas(L - 250.f, 0.f, 0.f);
	AgregarCaja(MostradorVentas, PosVentas, FVector(120.f, 500.f, 100.f));
	// Caja registradora encima
	AgregarCaja(MostradorVentas, PosVentas + FVector(0.f, 150.f, 100.f), FVector(50.f, 60.f, 30.f));

	// ---------- Computadora de mejoras (arriba a la izquierda) ----------
	const FVector PosCompu(L - 150.f, -A + 250.f, 0.f);
	AgregarCaja(Computadora, PosCompu, FVector(80.f, 160.f, 80.f));                           // escritorio
	AgregarCaja(Computadora, PosCompu + FVector(20.f, 0.f, 80.f), FVector(10.f, 120.f, 70.f)); // pantalla

	// ---------- Tablero de contratos (pared izquierda) ----------
	const FVector PosTablero(0.f, -A + G + 10.f, 100.f);
	AgregarCaja(Tablero, PosTablero, FVector(500.f, 20.f, 250.f));

	// ---------- Mostrador de misiones (derecha) ----------
	const FVector PosMisiones(0.f, A - 250.f, 0.f);
	AgregarCaja(MostradorMisiones, PosMisiones, FVector(300.f, 120.f, 100.f));

	// ---------- Exhibidores (en el medio) ----------
	const float CentroExhX = -100.f;
	for (int32 Fila = 0; Fila < FilasExhibidores; ++Fila)
	{
		for (int32 Col = 0; Col < ColumnasExhibidores; ++Col)
		{
			const float X = CentroExhX + (Fila - (FilasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
			const float Y = (Col - (ColumnasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
			AgregarCaja(Exhibidores, FVector(X, Y, 0.f), FVector(100.f, 100.f, 90.f));
		}
	}

	// ---------- Entrada de clientes (abajo, al centro) ----------
	const FVector PosEntrada(-L, 0.f, 0.f);
	AgregarCaja(Entrada, PosEntrada, FVector(300.f, Puerta, 2.f));

	// ---------- Bodega / rampa (arriba a la derecha, propuesta) ----------
	const FVector PosBodega(L - 250.f, A - 250.f, 0.f);
	if (bMostrarBodega)
	{
		AgregarCaja(Bodega, PosBodega, FVector(80.f, 80.f, 80.f));
		AgregarCaja(Bodega, PosBodega + FVector(-110.f, 0.f, 0.f), FVector(80.f, 80.f, 80.f));
		AgregarCaja(Bodega, PosBodega + FVector(0.f, -110.f, 0.f), FVector(80.f, 80.f, 80.f));
		AgregarCaja(Bodega, PosBodega + FVector(-55.f, -55.f, 80.f), FVector(80.f, 80.f, 80.f));
	}

	// ---------- Materiales (o colores planos) ----------
	PintarPieza(Suelo, MaterialSuelo, ColorSuelo);
	PintarPieza(Paredes, MaterialParedes, ColorParedes);
	PintarPieza(MostradorVentas, MaterialMostradorVentas, ColorVentas);
	PintarPieza(Exhibidores, MaterialExhibidores, ColorExhibidores);
	PintarPieza(Tablero, MaterialTablero, ColorTablero);
	PintarPieza(MostradorMisiones, MaterialMostradorMisiones, ColorMisiones);
	PintarPieza(Computadora, MaterialComputadora, ColorComputadora);
	PintarPieza(Entrada, MaterialEntrada, ColorEntrada);
	PintarPieza(Bodega, MaterialBodega, ColorBodega);

	// ---------- Luces interiores (2 filas de 3, colgando bajo el techo) ----------
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		const int32 Fila = i / 3;
		const int32 Col = i % 3;
		const float X = (Fila == 0 ? -0.25f : 0.25f) * Largo;
		const float Y = (Col - 1) * Ancho * 0.3f;
		UPointLightComponent* Luz = Luces[i];
		Luz->SetRelativeLocation(FVector(X, Y, H - 60.f));
		Luz->SetVisibility(bLucesInteriores);
		Luz->SetIntensity(IntensidadLuces);
		Luz->SetLightColor(ColorLuces);
		Luz->SetAttenuationRadius(FMath::Max(Largo, Ancho) * 0.45f);
	}
	// ---------- Carteles ----------
	ColocarCartel(CartelVentas, PosVentas + FVector(0.f, 0.f, 220.f), true);
	ColocarCartel(CartelExhibidores, FVector(CentroExhX, 0.f, 220.f), true);
	ColocarCartel(CartelTablero, PosTablero + FVector(0.f, 60.f, 290.f), true);
	ColocarCartel(CartelMisiones, PosMisiones + FVector(0.f, 0.f, 220.f), true);
	ColocarCartel(CartelComputadora, PosCompu + FVector(0.f, 0.f, 230.f), true);
	ColocarCartel(CartelEntrada, PosEntrada + FVector(0.f, 0.f, 260.f), true);
	ColocarCartel(CartelBodega, PosBodega + FVector(-55.f, -55.f, 230.f), bMostrarBodega);
}
