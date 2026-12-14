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

	// Formas basicas del motor (todas miden 100 cm y tienen el centro en el medio).
	enum EForma : uint8 { Cubo, Cilindro, Esfera, Cono };

	// Piezas de decoracion: nombre, forma, material (en /Game/Nave/Materiales) y si choca.
	struct FSpecDecor { const TCHAR* Nombre; EForma Forma; const TCHAR* Material; bool bColision; };

	enum ETipoDecor : int32
	{
		DMadera, DMetal, DMetalCil, DPapel, DFrascoVerde, DFrascoMorado, DFrascoAmbar,
		DHojas, DMaceta, DLampara, DEspacio, DProductoA, DProductoB, DTapete, DCriatura, DHolo, DNum
	};

	const FSpecDecor SpecsDecor[DNum] = {
		{ TEXT("DecorMadera"),       Cubo,     TEXT("MI_Nave_MaderaOscura"),  true  },
		{ TEXT("DecorMetal"),        Cubo,     TEXT("MI_Nave_Metal"),         true  },
		{ TEXT("DecorMetalCil"),     Cilindro, TEXT("MI_Nave_Metal"),         true  },
		{ TEXT("DecorPapel"),        Cubo,     TEXT("MI_Nave_Papel"),         false },
		{ TEXT("DecorFrascoVerde"),  Cilindro, TEXT("MI_Nave_FrascoVerde"),   false },
		{ TEXT("DecorFrascoMorado"), Cilindro, TEXT("MI_Nave_FrascoMorado"),  false },
		{ TEXT("DecorFrascoAmbar"),  Cilindro, TEXT("MI_Nave_FrascoAmbar"),   false },
		{ TEXT("DecorHojas"),        Esfera,   TEXT("MI_Nave_Hojas"),         false },
		{ TEXT("DecorMaceta"),       Cilindro, TEXT("MI_Nave_Maceta"),        true  },
		{ TEXT("DecorLampara"),      Cono,     TEXT("MI_Nave_Lampara"),       false },
		{ TEXT("DecorEspacio"),      Cubo,     TEXT("MI_Nave_Espacio"),       false },
		{ TEXT("DecorProductoA"),    Cubo,     TEXT("MI_Nave_ProductoA"),     false },
		{ TEXT("DecorProductoB"),    Cubo,     TEXT("MI_Nave_ProductoB"),     false },
		{ TEXT("DecorTapete"),       Cilindro, TEXT("MI_Nave_Tapete"),        false },
		{ TEXT("DecorCriatura"),     Esfera,   TEXT("MI_Nave_FrascoMorado"),  false },
		{ TEXT("DecorHolo"),         Esfera,   TEXT("MI_Nave_FrascoVerde"),   false },
	};

	// Lamparas: 2 filas de 3 bajo el techo. Devuelve el punto donde cuelga la pantalla.
	FVector PosLampara(int32 i, float Largo, float Ancho, float Alto)
	{
		const int32 Fila = i / 3;
		const int32 Col = i % 3;
		return FVector((Fila == 0 ? -0.25f : 0.25f) * Largo, (Col - 1) * Ancho * 0.3f, Alto - 150.f);
	}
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cil(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esf(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Con(TEXT("/Engine/BasicShapes/Cone.Cone"));
	UStaticMesh* Formas[] = { Cubo.Object, Cil.Object, Esf.Object, Con.Object };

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

	for (int32 i = 0; i < DNum; ++i)
	{
		const FSpecDecor& Spec = SpecsDecor[i];
		UInstancedStaticMeshComponent* Pieza = CrearPieza(Spec.Nombre);
		Pieza->SetStaticMesh(Formas[Spec.Forma]);
		const FString Ruta = FString::Printf(TEXT("/Game/Nave/Materiales/%s.%s"), Spec.Material, Spec.Material);
		ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(*Ruta);
		if (Mat.Succeeded())
		{
			Pieza->SetMaterial(0, Mat.Object);
		}
		if (!Spec.bColision)
		{
			Pieza->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		Decor.Add(Pieza);
	}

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
	Cartel->SetWorldSize(70.f);
	Cartel->SetTextRenderColor(FColor(255, 225, 160));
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

void ANaveTiendaBlockout::ColocarCartel(UTextRenderComponent* Cartel, const FString& Texto, const FVector& Posicion, float Giro, bool bVisible)
{
	Cartel->SetText(FText::FromString(Texto));
	Cartel->SetRelativeLocation(Posicion);
	Cartel->SetRelativeRotation(FRotator(0.f, Giro, 0.f));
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
	for (UInstancedStaticMeshComponent* Pieza : Decor)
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
		UPointLightComponent* Luz = Luces[i];
		Luz->SetRelativeLocation(PosLampara(i, Largo, Ancho, H) - FVector(0.f, 0.f, 15.f));
		Luz->SetVisibility(bLucesInteriores);
		Luz->SetIntensity(IntensidadLuces);
		Luz->SetLightColor(ColorLuces);
		Luz->SetAttenuationRadius(FMath::Max(Largo, Ancho) * 0.45f);
	}
	// ---------- Muebles y decoracion ----------
	if (bDecoracion)
	{
		ArmarDecoracion();
	}

	// ---------- Letreros (en las paredes, mirando hacia adentro) ----------
	const float Pared = G + 12.f;
	ColocarCartel(CartelVentas, TEXT("VENTAS"), FVector(L - Pared, 0.f, 450.f), 180.f, true);
	ColocarCartel(CartelExhibidores, TEXT("Exhibidores"), FVector(CentroExhX, 0.f, 220.f), 180.f, !bDecoracion);
	ColocarCartel(CartelTablero, TEXT("CONTRATOS"), FVector(0.f, -A + Pared, 425.f), 90.f, true);
	ColocarCartel(CartelMisiones, TEXT("MISIONES"), FVector(0.f, A - Pared, 425.f), -90.f, true);
	ColocarCartel(CartelComputadora, TEXT("MEJORAS"), FVector(L - Pared, PosCompu.Y, 290.f), 180.f, true);
	// "Bienvenidos" va por fuera, sobre la puerta.
	ColocarCartel(CartelEntrada, TEXT("BIENVENIDOS"), FVector(-L - 10.f, 0.f, 470.f), 180.f, true);
	ColocarCartel(CartelBodega, TEXT("BODEGA"), FVector(L - Pared, PosBodega.Y, 330.f), 180.f, bMostrarBodega);
}

void ANaveTiendaBlockout::Poner(int32 Tipo, const FVector& Centro, const FVector& Tamano)
{
	if (Decor.IsValidIndex(Tipo))
	{
		AgregarCaja(Decor[Tipo], Centro, Tamano);
	}
}

void ANaveTiendaBlockout::Estanteria(const FVector& Centro, float Longitud, bool bEjeX, int32 Semilla)
{
	// Ejes: "U" corre a lo largo del estante, "V" es la profundidad.
	const FVector U = bEjeX ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
	auto Medida = [bEjeX](float Largo, float Fondo, float Alto)
	{
		return bEjeX ? FVector(Largo, Fondo, Alto) : FVector(Fondo, Largo, Alto);
	};
	const float Fondo = 50.f;
	const float Niveles[] = { 40.f, 120.f, 200.f };

	// Patas de metal cada ~2 m y tablas de madera.
	const int32 Tramos = FMath::Max(1, FMath::RoundToInt(Longitud / 200.f));
	for (int32 i = 0; i <= Tramos; ++i)
	{
		const float T = -Longitud * 0.5f + Longitud * i / Tramos;
		Poner(DMetal, Centro + U * T, Medida(6.f, Fondo, 265.f));
	}
	for (float Z : Niveles)
	{
		Poner(DMadera, Centro + FVector(0.f, 0.f, Z), Medida(Longitud, Fondo, 5.f));
	}
	Poner(DMadera, Centro + FVector(0.f, 0.f, 260.f), Medida(Longitud, Fondo, 5.f));

	// Productos: cajas y frascos que brillan, con algunos huecos.
	for (int32 n = 0; n < 3; ++n)
	{
		const float Z = Niveles[n] + 5.f;
		int32 k = 0;
		for (float T = -Longitud * 0.5f + 30.f; T < Longitud * 0.5f - 25.f; T += 45.f, ++k)
		{
			const int32 h = (k * 7 + n * 3 + Semilla * 5) % 11;
			if (h == 0 || h == 6)
			{
				continue; // hueco
			}
			const FVector P = Centro + U * T + FVector(0.f, 0.f, Z);
			switch (h % 4)
			{
			case 0: Poner(DProductoA, P, Medida(30.f, 30.f, 35.f)); break;
			case 1:
				Poner(DFrascoVerde, P, FVector(24.f, 24.f, 30.f));
				Poner(DMetalCil, P + FVector(0.f, 0.f, 30.f), FVector(26.f, 26.f, 4.f));
				break;
			case 2: Poner(DProductoB, P, Medida(34.f, 26.f, 24.f)); break;
			default:
				Poner(h > 5 ? DFrascoMorado : DFrascoAmbar, P, FVector(24.f, 24.f, 30.f));
				Poner(DMetalCil, P + FVector(0.f, 0.f, 30.f), FVector(26.f, 26.f, 4.f));
				break;
			}
		}
	}
}

void ANaveTiendaBlockout::Jaula(const FVector& Centro)
{
	// Jaula de bioprospector con un bicho que brilla adentro.
	const float Lado = 130.f;
	const float Alto = 130.f;
	Poner(DMetal, Centro, FVector(Lado, Lado, 10.f));
	Poner(DMetal, Centro + FVector(0.f, 0.f, Alto), FVector(Lado, Lado, 8.f));
	const int32 Barras = 5;
	for (int32 i = 0; i < Barras; ++i)
	{
		const float T = -Lado * 0.5f + 5.f + (Lado - 10.f) * i / (Barras - 1);
		const float E = Lado * 0.5f - 5.f;
		Poner(DMetalCil, Centro + FVector(T, -E, 10.f), FVector(5.f, 5.f, Alto - 10.f));
		Poner(DMetalCil, Centro + FVector(T, E, 10.f), FVector(5.f, 5.f, Alto - 10.f));
		Poner(DMetalCil, Centro + FVector(-E, T, 10.f), FVector(5.f, 5.f, Alto - 10.f));
		Poner(DMetalCil, Centro + FVector(E, T, 10.f), FVector(5.f, 5.f, Alto - 10.f));
	}
	Poner(DCriatura, Centro + FVector(0.f, 0.f, 10.f), FVector(60.f, 55.f, 45.f));
}

void ANaveTiendaBlockout::Planta(const FVector& Centro, float Tamano)
{
	Poner(DMaceta, Centro, FVector(Tamano * 0.5f, Tamano * 0.5f, Tamano * 0.5f));
	Poner(DHojas, Centro + FVector(0.f, 0.f, Tamano * 0.35f), FVector(Tamano, Tamano, Tamano * 1.1f));
	Poner(DHojas, Centro + FVector(Tamano * 0.15f, -Tamano * 0.1f, Tamano * 0.9f), FVector(Tamano * 0.6f, Tamano * 0.6f, Tamano * 0.7f));
}

void ANaveTiendaBlockout::Ventana(const FVector& Centro, float AnchoV, float AltoV, bool bParedIzquierda)
{
	// Marco de metal pegado a la pared y el espacio con estrellas encima.
	const float S = bParedIzquierda ? 1.f : -1.f;
	Poner(DMetal, Centro + FVector(0.f, S * 4.f, -15.f), FVector(AnchoV + 30.f, 8.f, AltoV + 30.f));
	Poner(DEspacio, Centro + FVector(0.f, S * 5.f, 0.f), FVector(AnchoV, 10.f, AltoV));
}

void ANaveTiendaBlockout::ArmarDecoracion()
{
	const float L = Largo * 0.5f;
	const float A = Ancho * 0.5f;
	const float G = GrosorParedes;
	const float H = AltoParedes;
	const float Puerta = FMath::Min(AnchoEntrada, Ancho - 2.f * G - 100.f);

	// ---------- Techo: vigas de metal ----------
	if (bConTecho)
	{
		for (float X = -L + 300.f; X < L - 100.f; X += 400.f)
		{
			Poner(DMetal, FVector(X, 0.f, H - 40.f), FVector(30.f, Ancho - 2.f * G, 40.f));
		}
	}

	// ---------- Lamparas colgantes ----------
	if (bLucesInteriores)
	{
		for (int32 i = 0; i < Luces.Num(); ++i)
		{
			const FVector P = PosLampara(i, Largo, Ancho, H);
			Poner(DMetalCil, P + FVector(0.f, 0.f, 40.f), FVector(4.f, 4.f, H - P.Z - 40.f));
			Poner(DLampara, P, FVector(70.f, 70.f, 45.f));
		}
	}

	// ---------- Puerta: dintel y marco ----------
	AgregarCaja(Paredes, FVector(-L + G * 0.5f, 0.f, 380.f), FVector(G, Puerta, H - 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, -(Puerta * 0.5f + 10.f), 0.f), FVector(G + 16.f, 20.f, 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, (Puerta * 0.5f + 10.f), 0.f), FVector(G + 16.f, 20.f, 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, 0.f, 370.f), FVector(G + 16.f, Puerta + 40.f, 20.f));
	Planta(FVector(-L + 120.f, -(Puerta * 0.5f + 120.f), 0.f), 90.f);
	Planta(FVector(-L + 120.f, (Puerta * 0.5f + 120.f), 0.f), 90.f);

	// ---------- Mostrador de ventas ----------
	const FVector PosVentas(L - 250.f, 0.f, 0.f);
	Poner(DMadera, PosVentas + FVector(0.f, 0.f, 100.f), FVector(140.f, 520.f, 8.f));
	Poner(DFrascoVerde, PosVentas + FVector(-20.f, -180.f, 108.f), FVector(22.f, 22.f, 30.f));
	Poner(DFrascoAmbar, PosVentas + FVector(-20.f, -140.f, 108.f), FVector(18.f, 18.f, 24.f));
	Poner(DProductoB, PosVentas + FVector(-10.f, -60.f, 108.f), FVector(30.f, 40.f, 20.f));
	Estanteria(FVector(L - G - 25.f, 0.f, 0.f), 800.f, false, 1);
	Planta(FVector(L - 250.f, -380.f, 0.f), 80.f);
	Planta(FVector(L - 250.f, 380.f, 0.f), 80.f);
	Poner(DMadera, FVector(L - G - 4.f, 0.f, 395.f), FVector(8.f, 500.f, 110.f));

	// ---------- Computadora de mejoras ----------
	const FVector PosCompu(L - 150.f, -A + 250.f, 0.f);
	Poner(DMetal, PosCompu + FVector(-15.f, 0.f, 80.f), FVector(25.f, 70.f, 4.f));           // teclado
	Poner(DMetalCil, PosCompu + FVector(-110.f, 0.f, 0.f), FVector(10.f, 10.f, 45.f));       // silla
	Poner(DMadera, PosCompu + FVector(-110.f, 0.f, 45.f), FVector(55.f, 55.f, 8.f));
	Poner(DMadera, FVector(L - G - 4.f, PosCompu.Y, 250.f), FVector(8.f, 300.f, 80.f));

	// ---------- Tablero de contratos: marco y papeles ----------
	const float YT = -A + G + 10.f;
	Poner(DMadera, FVector(0.f, YT, 350.f), FVector(530.f, 26.f, 14.f));
	Poner(DMadera, FVector(0.f, YT, 86.f), FVector(530.f, 26.f, 14.f));
	Poner(DMadera, FVector(-258.f, YT, 86.f), FVector(14.f, 26.f, 278.f));
	Poner(DMadera, FVector(258.f, YT, 86.f), FVector(14.f, 26.f, 278.f));
	for (int32 i = 0; i < 12; ++i)
	{
		const float X = -190.f + (i % 4) * 125.f + ((i * 37) % 30 - 15.f);
		const float Z = 120.f + (i / 4) * 75.f + ((i * 53) % 20 - 10.f);
		Poner(i % 5 == 2 ? DProductoB : DPapel, FVector(X, YT + 11.f, Z), FVector(60.f, 3.f, 48.f));
	}
	Poner(DMadera, FVector(0.f, -A + G + 4.f, 380.f), FVector(500.f, 8.f, 90.f));

	// ---------- Mostrador de misiones: cubierta, holograma y ventanal ----------
	const FVector PosMisiones(0.f, A - 250.f, 0.f);
	Poner(DMadera, PosMisiones + FVector(0.f, 0.f, 100.f), FVector(320.f, 140.f, 8.f));
	Poner(DMetalCil, PosMisiones + FVector(0.f, 0.f, 108.f), FVector(50.f, 50.f, 6.f));
	Poner(DHolo, PosMisiones + FVector(0.f, 0.f, 120.f), FVector(45.f, 45.f, 45.f));
	Ventana(FVector(0.f, A - G, 130.f), 500.f, 220.f, false);
	Poner(DMadera, FVector(0.f, A - G - 4.f, 380.f), FVector(400.f, 8.f, 90.f));

	// ---------- Exhibidores: cubierta y un frasco grande en cada uno ----------
	const float CentroExhX = -100.f;
	int32 n = 0;
	for (int32 Fila = 0; Fila < FilasExhibidores; ++Fila)
	{
		for (int32 Col = 0; Col < ColumnasExhibidores; ++Col, ++n)
		{
			const float X = CentroExhX + (Fila - (FilasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
			const float Y = (Col - (ColumnasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
			const int32 Frasco = n % 3 == 0 ? DFrascoVerde : (n % 3 == 1 ? DFrascoMorado : DFrascoAmbar);
			Poner(DMadera, FVector(X, Y, 90.f), FVector(110.f, 110.f, 6.f));
			Poner(Frasco, FVector(X, Y, 96.f), FVector(45.f, 45.f, 55.f));
			Poner(DMetalCil, FVector(X, Y, 151.f), FVector(48.f, 48.f, 6.f));
		}
	}
	const float RugX = FMath::Max(600.f, FilasExhibidores * SeparacionExhibidores + 200.f);
	const float RugY = FMath::Max(600.f, ColumnasExhibidores * SeparacionExhibidores + 200.f);
	Poner(DTapete, FVector(CentroExhX, 0.f, 0.f), FVector(RugX, RugY, 2.f));

	// ---------- Estantes en las paredes laterales ----------
	const float YIzq = -A + G + 25.f;
	const float YDer = A - G - 25.f;
	auto Tramo = [&](float X0, float X1, float Y, int32 Semilla)
	{
		if (X1 - X0 > 250.f)
		{
			Estanteria(FVector((X0 + X1) * 0.5f, Y, 0.f), X1 - X0, true, Semilla);
		}
	};
	Tramo(-L + 350.f, -400.f, YIzq, 2);
	Tramo(400.f, L - 500.f, YIzq, 3);
	Tramo(-L + 350.f, -400.f, YDer, 4);
	Tramo(400.f, L - 1000.f, YDer, 5);

	// ---------- Ventanas al espacio (encima de los estantes) ----------
	for (float X : { -0.75f, -0.4f, 0.4f, 0.75f })
	{
		Ventana(FVector(X * L, -A + G, 320.f), 300.f, 160.f, true);
		Ventana(FVector(X * L, A - G, 320.f), 300.f, 160.f, false);
	}

	// ---------- Bodega: jaulas con especimenes y letrero ----------
	if (bMostrarBodega)
	{
		Jaula(FVector(L - 600.f, A - 180.f, 0.f));
		Jaula(FVector(L - 800.f, A - 180.f, 0.f));
		Poner(DMadera, FVector(L - G - 4.f, A - 250.f, 290.f), FVector(8.f, 300.f, 80.f));
	}
}