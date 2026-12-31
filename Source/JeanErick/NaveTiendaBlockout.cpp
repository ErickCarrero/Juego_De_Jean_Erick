#include "NaveTiendaBlockout.h"
#include "MandoJE.h"
#include "Sistema/DificultadJE.h"
#include "IdiomaJE.h"
#include "MenuCocina.h"
#include "CarretillaJE.h"
#include "Sistema/EquipoJE.h"
#include "Sistema/BotinNahra.h"
#include "Sistema/EtiquetasJE.h"
#include "Sistema/DanoJE.h"
#include "AudioJE.h"
#include "Forja.h"
#include "RestauranteJE.h"
#include "NaveExterior.h"
#include "Misc/FileHelper.h"
#include "EspejoJE.h"
#include "ArteOrbital.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ComponenteProgresionJE.h"
#include "AtributosJE.h"
#include "MejorasNaveJE.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWeakWidget.h"
#include "TerminalNave.h"
#include "Containers/Ticker.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "MuestraVendible.h"
#include "ClienteNave.h"
#include "CocinaViva.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "NaveBase.h"
#include "SalaEntrenamiento.h"
#include "PlanetaMinas.h"
#include "PlanetaSaldo.h"
#include "ClienteSaldo.h"
#include "SaldoBotin.h"
#include "AracnidoVeta.h"
#include "MovimientoFilo.h"
#include "ViajeNave.h"
#include "InterfazEstilo.h"
#include "InterfazJE.h"
#include "KitFilo.h"
#include "HudFilo.h"
#include "Sistema/PartidaJE.h"
#include "Sistema/DatosJE.h"
#include "MonstruoPrueba.h"
#include "Misc/ConfigCacheIni.h"
#include "MonstruoPrueba.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/TextRenderActor.h"
#include "Components/StaticMeshComponent.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Engine/StaticMeshActor.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/PackageName.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"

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
		DHojas, DMaceta, DLampara, DEspacio, DProductoA, DProductoB, DTapete, DCriatura, DHolo, DPantalla, DVidrio, DNum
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
		{ TEXT("DecorLampara"),      Cilindro,     TEXT("MI_Nave_Lampara"),       false },
		{ TEXT("DecorEspacio"),      Cubo,     TEXT("MI_Nave_Espacio"),       false },
		{ TEXT("DecorProductoA"),    Cubo,     TEXT("MI_Nave_ProductoA"),     false },
		{ TEXT("DecorProductoB"),    Cubo,     TEXT("MI_Nave_ProductoB"),     false },
		{ TEXT("DecorTapete"),       Cilindro, TEXT("MI_Nave_Tapete"),        false },
		{ TEXT("DecorCriatura"),     Esfera,   TEXT("MI_Nave_FrascoMorado"),  false },
		{ TEXT("DecorHolo"),         Esfera,   TEXT("MI_Nave_FrascoVerde"),   false },
		{ TEXT("DecorPantalla"),     Cubo,     TEXT("MI_Nave_Pantalla"),      false },
		{ TEXT("DecorVidrio"),       Cilindro, TEXT("MI_Nave_Vidrio"),        false },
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
	// Tick solo en el juego: revisa si el jugador esta junto a la computadora.
	PrimaryActorTick.bCanEverTick = true;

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

	// Cubo con aristas redondeadas (lo crea Tools/CrearMaterialesNave.py en /Game/Nave/Mallas).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Biselado(TEXT("/Game/Nave/Mallas/SM_CuboBiselado.SM_CuboBiselado"));
	MallaBiselada = Biselado.Object;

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
	Paredes->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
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
		if (i == DLampara)
		{
			Pieza->SetCastShadow(false); // el vidrio del farol no tapa su propia luz
		}
		Decor.Add(Pieza);
		if (i == DMadera || i == DMetal || i == DProductoA || i == DProductoB)
		{
			HacerBiselable(Pieza);
		}
	}

	// Muebles principales con bordes redondeados (el piso y las paredes quedan rectos).
	for (UInstancedStaticMeshComponent* Pieza : { MostradorVentas.Get(), Exhibidores.Get(), MostradorMisiones.Get(), Computadora.Get(), Bodega.Get() })
	{
		HacerBiselable(Pieza);
	}

	// Estilo dibujado: contorno en los bordes y un poco mas de color.
	Postproceso = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Postproceso"));
	Postproceso->SetupAttachment(Raiz);
	Postproceso->bUnbound = true;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Contorno(TEXT("/Game/Nave/Materiales/MI_Nave_Contorno.MI_Nave_Contorno"));
	if (Contorno.Succeeded())
	{
		Postproceso->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Contorno.Object));
	}
	Postproceso->Settings.bOverride_ColorSaturation = true;
	Postproceso->Settings.ColorSaturation = FVector4(1.15f, 1.15f, 1.15f, 1.f);
	Postproceso->Settings.bOverride_VignetteIntensity = true;
	Postproceso->Settings.VignetteIntensity = 0.35f;
	Postproceso->Settings.bOverride_BloomIntensity = true;
	Postproceso->Settings.BloomIntensity = 0.8f;
	// Imagen nitida: sin desenfoque de profundidad ni de movimiento.
	Postproceso->Priority = 10.f;
	Postproceso->Settings.bOverride_DepthOfFieldFocalDistance = true;
	Postproceso->Settings.DepthOfFieldFocalDistance = 0.f;
	Postproceso->Settings.bOverride_DepthOfFieldFstop = true;
	Postproceso->Settings.DepthOfFieldFstop = 32.f;
	Postproceso->Settings.bOverride_MotionBlurAmount = true;
	Postproceso->Settings.MotionBlurAmount = 0.f;

	CartelUsar = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CartelUsar"));
	CartelUsar->SetupAttachment(Raiz);
	CartelUsar->SetText(FText::FromString(TEXT("[E] Usar terminal")));
	CartelUsar->SetHorizontalAlignment(EHTA_Center);
	CartelUsar->SetVerticalAlignment(EVRTA_TextCenter);
	CartelUsar->SetWorldSize(28.f);
	CartelUsar->SetTextRenderColor(FColor(120, 255, 160));
	CartelUsar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CartelUsar->SetHiddenInGame(false);
	CartelUsar->SetVisibility(false);

	CartelGanancia = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CartelGanancia"));
	CartelGanancia->SetupAttachment(Raiz);
	CartelGanancia->SetHorizontalAlignment(EHTA_Center);
	CartelGanancia->SetVerticalAlignment(EVRTA_TextCenter);
	CartelGanancia->SetWorldSize(34.f);
	CartelGanancia->SetTextRenderColor(FColor(255, 215, 90));
	CartelGanancia->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CartelGanancia->SetHiddenInGame(true);
	CartelGanancia->SetVisibility(false);

	// Etiqueta de producto y precio sobre cada exhibidor.
	for (int32 i = 0; i < MaxExhibidores; ++i)
	{
		UTextRenderComponent* Etiqueta = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("EtiquetaExhibidor%d"), i));
		Etiqueta->SetupAttachment(Raiz);
		Etiqueta->SetHorizontalAlignment(EHTA_Center);
		Etiqueta->SetVerticalAlignment(EVRTA_TextCenter);
		Etiqueta->SetWorldSize(11.f);
		Etiqueta->SetTextRenderColor(FColor(255, 230, 170));
		Etiqueta->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		EtiquetasExhibidores.Add(Etiqueta);
	}

	// Letrero sobre cada jaula de la bodega (que tiene y cuanto vale).
	for (int32 i = 0; i < NumJaulas; ++i)
	{
		UTextRenderComponent* Etiqueta = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("EtiquetaJaula%d"), i));
		Etiqueta->SetupAttachment(Raiz);
		Etiqueta->SetHorizontalAlignment(EHTA_Center);
		Etiqueta->SetVerticalAlignment(EVRTA_TextCenter);
		Etiqueta->SetWorldSize(18.f);
		Etiqueta->SetTextRenderColor(bPanelesBodega ? FColor::White : FColor(200, 200, 200));
		Etiqueta->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Etiqueta->SetHiddenInGame(true);
		EtiquetasJaulas.Add(Etiqueta);
	}

	// Hojas de contrato clavadas en el tablero, cada una con su texto.
	for (int32 i = 0; i < NumHojas; ++i)
	{
		UStaticMeshComponent* Hoja = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("HojaContrato%d"), i));
		Hoja->SetupAttachment(Raiz);
		Hoja->SetStaticMesh(MallaCubo);
		Hoja->SetMaterial(0, Decor[DPapel]->GetMaterial(0));
		Hoja->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hojas.Add(Hoja);

		UTextRenderComponent* Texto = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("TextoHoja%d"), i));
		Texto->SetupAttachment(Raiz);
		Texto->SetHorizontalAlignment(EHTA_Center);
		Texto->SetVerticalAlignment(EVRTA_TextCenter);
		Texto->SetWorldSize(13.f);
		Texto->SetTextRenderColor(ColorTextoHoja);
		Texto->SetText(FText::FromString(TEXT("CONTRATO")));
		Texto->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TextosHojas.Add(Texto);
	}

	CartelVentas = CrearCartel(TEXT("CartelVentas"), TEXT("Mostrador de ventas"));
	CartelExhibidores = CrearCartel(TEXT("CartelExhibidores"), TEXT("Exhibidores"));
	CartelTablero = CrearCartel(TEXT("CartelTablero"), TEXT("Tablero de contratos"));
	CartelMisiones = CrearCartel(TEXT("CartelMisiones"), TEXT("Mostrador de misiones"));
	CartelComputadora = CrearCartel(TEXT("CartelComputadora"), TEXT("Computadora de mejoras"));
	CartelEntrada = CrearCartel(TEXT("CartelEntrada"), TEXT("Entrada de clientes"));
	CartelBodega = CrearCartel(TEXT("CartelBodega"), TEXT("Bodega / rampa (por definir)"));
	CartelEntrenamiento = CrearCartel(TEXT("CartelEntrenamiento"), TEXT("Entrenamiento"));

	// Puerta corrediza de la entrada: por cada lado, la hoja de madera, dos flejes y la jaladera.
	for (int32 i = 0; i < 8; ++i)
	{
		UStaticMeshComponent* P = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("PuertaTienda%d"), i));
		P->SetupAttachment(Raiz);
		P->SetStaticMesh(MallaCubo);
		const int32 Tipo = i % 4 == 0 ? DProductoA : DMetal;
		P->SetMaterial(0, Decor[Tipo]->GetMaterial(0));
		if (i % 4 != 0)
		{
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		else P->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
		PuertaTienda.Add(P);
	}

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

void ANaveTiendaBlockout::HacerBiselable(UInstancedStaticMeshComponent* Pieza)
{
	if (!MallaBiselada)
	{
		return;
	}
	UInstancedStaticMeshComponent* Recta = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*(Pieza->GetName() + TEXT("Recto")));
	Recta->SetupAttachment(Raiz);
	Recta->SetStaticMesh(MallaCubo);
	Recta->SetMaterial(0, Pieza->GetMaterial(0));
	Recta->SetCollisionEnabled(Pieza->GetCollisionEnabled());
	Recta->SetCollisionProfileName(Pieza->GetCollisionProfileName());
	Pieza->SetStaticMesh(MallaBiselada);
	Rectos.Add(Recta);
	MapaRectos.Add(Pieza, Recta);
}

void ANaveTiendaBlockout::AgregarCaja(UInstancedStaticMeshComponent* Pieza, const FVector& Centro, const FVector& Tamano)
{
	// Las piezas muy alargadas usan el cubo recto: el bisel se estiraria y se veria raro.
	const float Mayor = Tamano.GetMax();
	const float Menor = FMath::Max(Tamano.GetMin(), 1.f);
	if (Mayor / Menor > 6.f)
	{
		if (UInstancedStaticMeshComponent** Recta = MapaRectos.Find(Pieza))
		{
			Pieza = *Recta;
		}
	}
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
	Cartel->SetText(IdiomaJE::Texto(Texto));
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
	for (UInstancedStaticMeshComponent* Pieza : Rectos)
	{
		Pieza->ClearInstances();
	}
	Postproceso->bEnabled = bEstiloDibujado;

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
	if(bDecoracion && Largo==4800 && Ancho==2700)
	{
		AgregarCaja(Paredes,FVector(-990,-A+G*.5f,0),FVector(2820,G,H));
		AgregarCaja(Paredes,FVector(1575,-A+G*.5f,0),FVector(1650,G,H));
	}
	else AgregarCaja(Paredes, FVector(0.f, -A + G * 0.5f, 0.f), FVector(Largo, G, H));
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
	// (Ya no hay computadora aqui: el terminal de mejoras esta en la nave. Aqui va la puerta a la nave.)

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
	for (const TPair<UInstancedStaticMeshComponent*, UInstancedStaticMeshComponent*>& Par : MapaRectos)
	{
		Par.Value->SetMaterial(0, Par.Key->GetMaterial(0));
	}
	CartelUsar->SetRelativeLocation(PosCompu + FVector(0.f, 0.f, 200.f));
	ColocarHojas();
	ColocarEtiquetas();
	ColocarEtiquetasJaulas();

	// ---------- Luces interiores (2 filas de 3, colgando bajo el techo) ----------
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		UPointLightComponent* Luz = Luces[i];
		Luz->SetRelativeLocation(PosLampara(i, Largo, Ancho, H) - FVector(0.f, 0.f, 42.f)); // justo debajo del farol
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
	ColocarCartel(CartelComputadora, TEXT("A LA NAVE"), FVector(L - Pared, PosCompu.Y, 340.f), 180.f, true);
	// "Bienvenidos" va por fuera, sobre la puerta.
	ColocarCartel(CartelEntrada, TEXT("BIENVENIDOS"), FVector(-L - 10.f, 0.f, 470.f), 180.f, true);
	ColocarCartel(CartelBodega, TEXT("BODEGA"), FVector(L - Pared, PosBodega.Y, 330.f), 180.f, bMostrarBodega);
	// Puerta de la sala de entrenamiento: en la pared de la entrada, a la derecha (por dentro).
	ColocarCartel(CartelEntrenamiento, TEXT("ENTRENAMIENTO"), FVector(-L + Pared, A - 210.f, 345.f), 0.f, true);
	ColocarPuertaTienda();
	PintarCartelTienda();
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
		Poner(DMadera, Centro + U * T, Medida(7.f, Fondo + 4.f, 265.f));
	}
	for (float Z : Niveles)
	{
		Poner(DMadera, Centro + FVector(0.f, 0.f, Z), Medida(Longitud, Fondo, 5.f));
	}
	Poner(DMadera, Centro + FVector(0.f, 0.f, 260.f), Medida(Longitud + 14.f, Fondo + 10.f, 12.f)); // corona
	Poner(DMadera, Centro, Medida(Longitud, Fondo, 14.f));                                         // zocalo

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

void ANaveTiendaBlockout::Farol(const FVector& P, float S, float Cadena)
{
	// Farol de hierro con vidrio que brilla. P = centro del vidrio.
	Poner(DMetal, P + FVector(0.f, 0.f, -30.f * S), FVector(40.f * S, 40.f * S, 6.f * S));      // base
	Poner(DLampara, P + FVector(0.f, 0.f, -24.f * S), FVector(30.f * S, 30.f * S, 52.f * S));  // vidrio
	for (const FVector2D E : { FVector2D(1.f, 1.f), FVector2D(1.f, -1.f), FVector2D(-1.f, 1.f), FVector2D(-1.f, -1.f) })
	{
		Poner(DMetal, P + FVector(E.X * 17.f * S, E.Y * 17.f * S, -24.f * S), FVector(4.f * S, 4.f * S, 54.f * S));
	}
	Poner(DMetal, P + FVector(0.f, 0.f, 28.f * S), FVector(46.f * S, 46.f * S, 6.f * S));       // techito
	Poner(DMetal, P + FVector(0.f, 0.f, 34.f * S), FVector(26.f * S, 26.f * S, 7.f * S));
	Poner(DMetalCil, P + FVector(0.f, 0.f, 41.f * S), FVector(9.f * S, 9.f * S, 8.f * S));     // argolla
	if (Cadena > 50.f * S)
	{
		Poner(DMetalCil, P + FVector(0.f, 0.f, 49.f * S), FVector(3.f, 3.f, Cadena - 49.f * S));
	}
}

void ANaveTiendaBlockout::FarolDePared(const FVector& Pared, const FVector& HaciaAfuera)
{
	// Brazo de hierro que sale de la pared y un farol chico colgando.
	const FVector P = Pared + HaciaAfuera * 38.f;
	const FVector Brazo = Pared + HaciaAfuera * 20.f + FVector(0.f, 0.f, 40.f);
	Poner(DMetal, Brazo, FVector(FMath::Abs(HaciaAfuera.X) * 40.f + 4.f, FMath::Abs(HaciaAfuera.Y) * 40.f + 4.f, 4.f));
	Poner(DMetal, Pared + FVector(0.f, 0.f, 10.f), FVector(FMath::Abs(HaciaAfuera.X) * 4.f + 14.f, FMath::Abs(HaciaAfuera.Y) * 4.f + 14.f, 40.f));
	Farol(P, 0.6f, 0.f);
	Poner(DMetalCil, P + FVector(0.f, 0.f, 28.f), FVector(2.f, 2.f, 16.f));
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

	// ---------- Techo: vigas de madera ----------
	if (bConTecho)
	{
		for (float X = -L + 300.f; X < L - 100.f; X += 400.f)
		{
			Poner(DMadera, FVector(X, 0.f, H - 45.f), FVector(36.f, Ancho - 2.f * G, 45.f));
		}
		// Viga larga al centro, a lo largo de la tienda.
		Poner(DMadera, FVector(0.f, 0.f, H - 30.f), FVector(Largo - 2.f * G, 30.f, 30.f));
	}

	// ---------- Paredes: zocalo de madera, moldura y columnas en las esquinas ----------
	{
		const float Z = 115.f;
		const float Ad = G + 2.f;
		auto Friso = [&](const FVector& Centro, const FVector& Tam)
		{
			Poner(DMadera, Centro, Tam);
			// Moldura de arriba, un poco mas salida.
			const FVector Mold(Tam.X > Tam.Y ? Tam.X : Tam.X + 6.f, Tam.Y > Tam.X ? Tam.Y : Tam.Y + 6.f, 8.f);
			Poner(DMadera, Centro + FVector(0.f, 0.f, Z), Mold);
		};
		// Izquierda y derecha (a todo lo largo; la ventana de misiones empieza mas arriba).
		Friso(FVector(0.f, -A + Ad, 0.f), FVector(Largo - 2.f * G, 4.f, Z));
		Friso(FVector(0.f, A - Ad, 0.f), FVector(Largo - 2.f * G, 4.f, Z));
		// Fondo
		Friso(FVector(L - Ad, 0.f, 0.f), FVector(4.f, Ancho - 2.f * G, Z));
		// Frente, a los lados de la puerta
		const float TramoF = (Ancho - Puerta) * 0.5f - G;
		Friso(FVector(-L + Ad, -(Puerta * 0.5f + TramoF * 0.5f), 0.f), FVector(4.f, TramoF, Z));
		Friso(FVector(-L + Ad, (Puerta * 0.5f + TramoF * 0.5f), 0.f), FVector(4.f, TramoF, Z));
		// Columnas en las cuatro esquinas
		for (const FVector2D E : { FVector2D(L, A), FVector2D(L, -A), FVector2D(-L, A), FVector2D(-L, -A) })
		{
			Poner(DMadera, FVector(E.X - FMath::Sign(E.X) * (G + 18.f), E.Y - FMath::Sign(E.Y) * (G + 18.f), 0.f), FVector(36.f, 36.f, H));
		}
	}

	// ---------- Lamparas colgantes ----------
	if (bLucesInteriores)
	{
		for (int32 i = 0; i < Luces.Num(); ++i)
		{
			const FVector P = PosLampara(i, Largo, Ancho, H);
			Farol(P, 1.f, H - P.Z);
		}
	}

	// ---------- Puerta: dintel y marco ----------
	AgregarCaja(Paredes, FVector(-L + G * 0.5f, 0.f, 380.f), FVector(G, Puerta, H - 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, -(Puerta * 0.5f + 10.f), 0.f), FVector(G + 16.f, 20.f, 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, (Puerta * 0.5f + 10.f), 0.f), FVector(G + 16.f, 20.f, 380.f));
	Poner(DMetal, FVector(-L + G * 0.5f, 0.f, 370.f), FVector(G + 16.f, Puerta + 40.f, 20.f));
	for (const float Lado : { -1.f, 1.f })
	{
		const float Y = Lado * (Puerta * 0.5f + 75.f);
		FarolDePared(FVector(-L + G, Y, 250.f), FVector(1.f, 0.f, 0.f));
		FarolDePared(FVector(-L, Y, 250.f), FVector(-1.f, 0.f, 0.f));
	}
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

	// ---------- Puerta a la nave: de madera por fuera (por dentro la nave es de metal) ----------
	const FVector PosCompu(L - 150.f, -A + 250.f, 0.f);
	const float XP = L - G;
	Poner(DMadera, FVector(XP - 8.f, PosCompu.Y - 125.f, 0.f), FVector(16.f, 22.f, 310.f));   // marco
	Poner(DMadera, FVector(XP - 8.f, PosCompu.Y + 125.f, 0.f), FVector(16.f, 22.f, 310.f));
	Poner(DMadera, FVector(XP - 10.f, PosCompu.Y, 300.f), FVector(20.f, 290.f, 24.f));         // dintel
	for (int32 i = 0; i < 4; ++i)                                                               // tablas de la puerta
	{
		Poner(DProductoA, FVector(XP - 5.f, PosCompu.Y - 86.f + i * 57.5f, 0.f), FVector(6.f, 55.f, 298.f));
	}
	for (const float Z : { 60.f, 230.f })                                                        // flejes de hierro
	{
		Poner(DMetal, FVector(XP - 9.f, PosCompu.Y, Z), FVector(4.f, 232.f, 12.f));
	}
	Poner(DMetalCil, FVector(XP - 14.f, PosCompu.Y + 70.f, 130.f), FVector(8.f, 8.f, 30.f));   // jaladera
	Poner(DMadera, PosCompu + FVector(0.f, 0.f, 0.f), FVector(190.f, 230.f, 6.f));             // tarima
	Poner(DTapete, PosCompu + FVector(0.f, 0.f, 6.f), FVector(150.f, 150.f, 2.f));             // tapete
	FarolDePared(FVector(XP, PosCompu.Y - 175.f, 230.f), FVector(-1.f, 0.f, 0.f));
	Poner(DMadera, FVector(L - G - 4.f, PosCompu.Y, 250.f), FVector(8.f, 300.f, 80.f));

	// ---------- Puerta a la sala de entrenamiento: pared de la entrada, a la derecha ----------
	{
		const float YE = A - 210.f;
		const float XE = -L + G;
		Poner(DMadera, FVector(XE + 8.f, YE - 125.f, 0.f), FVector(16.f, 22.f, 310.f));   // marco
		Poner(DMadera, FVector(XE + 8.f, YE + 125.f, 0.f), FVector(16.f, 22.f, 310.f));
		Poner(DMadera, FVector(XE + 10.f, YE, 300.f), FVector(20.f, 290.f, 24.f));         // dintel
		for (int32 i = 0; i < 4; ++i)                                                       // tablas
		{
			Poner(DProductoA, FVector(XE + 5.f, YE - 86.f + i * 57.5f, 0.f), FVector(6.f, 55.f, 298.f));
		}
		for (const float Z : { 60.f, 230.f })                                                // flejes
		{
			Poner(DMetal, FVector(XE + 9.f, YE, Z), FVector(4.f, 232.f, 12.f));
		}
		// Dos espadas cruzadas sobre la puerta y un tapete rojo al frente.
		Poner(DMetal, FVector(XE + 6.f, YE, 395.f), FVector(4.f, 200.f, 8.f));
		Poner(DMetal, FVector(XE + 6.f, YE - 30.f, 365.f), FVector(4.f, 8.f, 70.f));
		Poner(DMetalCil, FVector(XE + 14.f, YE - 70.f, 130.f), FVector(8.f, 8.f, 30.f));  // jaladera
		Poner(DMadera, FVector(XE + 150.f, YE, 0.f), FVector(190.f, 230.f, 6.f));          // tarima
		Poner(DTapete, FVector(XE + 150.f, YE, 6.f), FVector(150.f, 150.f, 2.f));
		FarolDePared(FVector(XE, YE + 175.f, 230.f), FVector(1.f, 0.f, 0.f));
	}

	// ---------- Tablero de contratos: marco y papeles ----------
	const float YT = -A + G + 10.f;
	Poner(DMadera, FVector(0.f, YT, 350.f), FVector(530.f, 26.f, 14.f));
	Poner(DMadera, FVector(0.f, YT, 86.f), FVector(530.f, 26.f, 14.f));
	Poner(DMadera, FVector(-258.f, YT, 86.f), FVector(14.f, 26.f, 278.f));
	Poner(DMadera, FVector(258.f, YT, 86.f), FVector(14.f, 26.f, 278.f));
	// Papelitos sueltos en las orillas; los contratos son las hojas grandes del centro.
	Poner(DPapel, FVector(-225.f, YT + 11.f, 290.f), FVector(40.f, 3.f, 34.f));
	Poner(DProductoB, FVector(228.f, YT + 11.f, 140.f), FVector(36.f, 3.f, 30.f));
	Poner(DPapel, FVector(-230.f, YT + 11.f, 130.f), FVector(34.f, 3.f, 40.f));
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
			Poner(DMadera, FVector(X, Y, 90.f), FVector(110.f, 110.f, 6.f));
			// Vitrina: base y tapa de metal, vidrio y el producto adentro.
			Poner(DMetalCil, FVector(X, Y, 96.f), FVector(56.f, 56.f, 5.f));
			Poner(DVidrio, FVector(X, Y, 101.f), FVector(50.f, 50.f, 62.f));
			Poner(DMetalCil, FVector(X, Y, 163.f), FVector(56.f, 56.f, 6.f));
			// Etiqueta de madera al frente (lado de la entrada) para el precio.
			Poner(DMadera, FVector(X - 53.f, Y, 28.f), FVector(4.f, 84.f, 44.f));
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
		for(int32 i=0;i<NumJaulas;++i) Jaula(LocalJaula(i));
		Poner(DMadera, FVector(L - G - 4.f, A - 250.f, 290.f), FVector(8.f, 300.f, 80.f));
	}
}
// =====================================================================
// Terminal de la computadora de mejoras (prueba jugable)
// =====================================================================

namespace
{
	/** Especies de clientes: como se ven y que muestra buscan primero. */
	struct FEspecie
	{
		const TCHAR* Nombre;
		const TCHAR* Prefiere;
	};

	const FEspecie Especies[] = {
		{ TEXT("Glorp"), TEXT("Hongo brillante") },
		{ TEXT("Vexi"),  TEXT("Cristal raro") },
		{ TEXT("Bruk"),  TEXT("Huevo de bicho") },
	};
}

FVector ANaveTiendaBlockout::PosicionExhibidor(int32 i) const
{
	return GetActorTransform().TransformPosition(LocalExhibidor(i));
}

FVector ANaveTiendaBlockout::LocalExhibidor(int32 i) const
{
	const int32 Fila = i / FMath::Max(ColumnasExhibidores, 1);
	const int32 Col = i % FMath::Max(ColumnasExhibidores, 1);
	const float X = -100.f + (Fila - (FilasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
	const float Y = (Col - (ColumnasExhibidores - 1) * 0.5f) * SeparacionExhibidores;
	return FVector(X, Y, 0.f);
}

int32 ANaveTiendaBlockout::NumExhibidores() const
{
	return FMath::Min(FilasExhibidores * ColumnasExhibidores, EtiquetasExhibidores.Num());
}

int32 ANaveTiendaBlockout::PrecioDe(const AMuestraVendible* Muestra) const
{
	// Los clientes pagan un poco mas de lo que vale (precio de tienda).
	return Muestra ? FMath::RoundToInt(Muestra->Valor * MargenVenta) : 0;
}

void ANaveTiendaBlockout::ColocarEtiquetas()
{
	const int32 N = NumExhibidores();
	for (int32 i = 0; i < EtiquetasExhibidores.Num(); ++i)
	{
		UTextRenderComponent* Etiqueta = EtiquetasExhibidores[i];
		const bool bUsada = i < N;
		Etiqueta->SetVisibility(bUsada && bDecoracion);
		if (!bUsada)
		{
			continue;
		}
		// Pegada a la tablita de madera del frente del exhibidor, mirando a la entrada.
		Etiqueta->SetRelativeLocation(LocalExhibidor(i) + FVector(-60.f, 0.f, 50.f));
		Etiqueta->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
		Etiqueta->SetText(IdiomaJE::Texto(TEXT("Vacío")));
	}
}

void ANaveTiendaBlockout::ActualizarEtiquetas()
{
	for (int32 i = 0; i < NumExhibidores(); ++i)
	{
		const AMuestraVendible* Muestra = EnVenta[i].Get();
		FString Texto = IdiomaJE::Tr(TEXT("Vacío"));
		FColor Color(180, 170, 150);
		if (Muestra)
		{
			Texto = FString::Printf(TEXT("%s<br>%d cr"), *IdiomaJE::Tr(Muestra->Nombre), PrecioDe(Muestra));
			Color = FColor(255, 230, 170);
		}
		EtiquetasExhibidores[i]->SetText(FText::FromString(Texto));
		EtiquetasExhibidores[i]->SetTextRenderColor(Color);
	}
}

int32 ANaveTiendaBlockout::ExhibidorCercano(const APawn* Jugador) const
{
	int32 Mejor = INDEX_NONE;
	float MejorDist = 190.f;
	for (int32 i = 0; i < NumExhibidores(); ++i)
	{
		const float D = FVector::Dist2D(Jugador->GetActorLocation(), PosicionExhibidor(i));
		if (D < MejorDist)
		{
			MejorDist = D;
			Mejor = i;
		}
	}
	return Mejor;
}

void ANaveTiendaBlockout::PonerEnExhibidor(int32 i)
{
	AMuestraVendible* Muestra = Cargada.Get();
	if (!Muestra || EnVenta[i].IsValid())
	{
		return;
	}
	Muestra->Encerrar(GetRootComponent(), PosicionExhibidor(i) + GetActorUpVector() * 122.f);
	AudioJE::Mundo(this,TEXT("Objetos_Colocar"),PosicionExhibidor(i));
	EnVenta[i] = Muestra;
	Reservado[i] = false;
	Cargada = nullptr;
	ActualizarEtiquetas();
	MostrarAviso(JE_FORMATO("A la venta: %d cr", "On sale: %d cr", PrecioDe(Muestra)), PosicionExhibidor(i) + GetActorUpVector() * 230.f, FColor(150, 255, 170));
}

void ANaveTiendaBlockout::QuitarDeExhibidor(int32 i, APawn* Jugador)
{
	AMuestraVendible* Muestra = EnVenta[i].Get();
	if (!Muestra || Cargada.IsValid() || Reservado[i])
	{
		return;
	}
	EnVenta[i] = nullptr;
	Muestra->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Muestra->Recoger(Jugador);
	Cargada = Muestra;
	ActualizarEtiquetas();
}

// ---------- Lo que usan los clientes ----------

int32 ANaveTiendaBlockout::ReservarExhibidor(const FString& Prefiere)
{
	// Primero lo que su especie busca; si no hay, cualquier cosa a la venta.
	TArray<int32> Libres;
	for (int32 i = 0; i < NumExhibidores(); ++i)
	{
		if (EnVenta[i].IsValid() && !Reservado[i])
		{
			if (EnVenta[i]->Nombre == Prefiere)
			{
				Reservado[i] = true;
				return i;
			}
			Libres.Add(i);
		}
	}
	if (Libres.Num() == 0)
	{
		return INDEX_NONE;
	}
	const int32 i = Libres[FMath::RandRange(0, Libres.Num() - 1)];
	Reservado[i] = true;
	return i;
}

AMuestraVendible* ANaveTiendaBlockout::TomarDeExhibidor(int32 i)
{
	if (i < 0 || i >= NumExhibidores())
	{
		return nullptr;
	}
	AMuestraVendible* Muestra = EnVenta[i].Get();
	EnVenta[i] = nullptr;
	Reservado[i] = false;
	ActualizarEtiquetas();
	return Muestra;
}

void ANaveTiendaBlockout::LiberarExhibidor(int32 i)
{
	if (i >= 0 && i < MaxExhibidores)
	{
		Reservado[i] = false;
	}
}

FVector ANaveTiendaBlockout::PuntoLocal(const FVector& Local) const
{
	return GetActorTransform().TransformPosition(Local);
}

TArray<FVector> ANaveTiendaBlockout::RutaEntrada() const
{
	const float L = Largo * 0.5f;
	TArray<FVector> Ruta;
	if (Restaurante.IsValid()) for (const FVector& P : ARestauranteJE::CaminoCliente()) Ruta.Add(PuntoLocal(P));
	Ruta.Append({ PuntoLocal(FVector(-L + 300.f, 0.f, 0.f)), PuntoLocal(FVector(-700.f, 0.f, 0.f)) });
	return Ruta;
}

TArray<FVector> ANaveTiendaBlockout::RutaHastaVehiculo() const
{
	TArray<FVector> Ruta;
	if (!Restaurante.IsValid()) return { PuntoLocal(FVector(-2760, 65, 3)) };
	const TArray<FVector> Camino = ARestauranteJE::CaminoCliente();
	for (int32 i = Camino.Num() - 1; i >= 0; --i) Ruta.Add(PuntoLocal(Camino[i] + FVector(0, 0, 3)));
	return Ruta;
}

TArray<FVector> ANaveTiendaBlockout::RutaAExhibidor(int32 i) const
{
	// Por el pasillo al lado del exhibidor, para no atravesar los otros.
	const FVector E = LocalExhibidor(i);
	return { PuntoLocal(FVector(-700.f, E.Y + 115.f, 0.f)), PuntoLocal(FVector(E.X, E.Y + 115.f, 0.f)) };
}

TArray<FVector> ANaveTiendaBlockout::RutaAlMostrador(int32 i) const
{
	const FVector E = LocalExhibidor(i);
	const float XFila = Largo * 0.5f - 430.f;
	return { PuntoLocal(FVector(XFila - 300.f, E.Y + 115.f, 0.f)), PuntoLocal(FVector(XFila, 0.f, 0.f)) };
}

TArray<FVector> ANaveTiendaBlockout::RutaSalida(const FVector& Desde) const
{
	const float L = Largo * 0.5f;
	const FVector Local = GetActorTransform().InverseTransformPosition(Desde);
	// Sale por el pasillo entre columnas de exhibidores.
	const float YPasillo = SeparacionExhibidores * 0.5f;
	TArray<FVector> Ruta;
	if (Local.X > -650.f)
	{
		Ruta.Add(PuntoLocal(FVector(Local.X, YPasillo, 0.f)));
		Ruta.Add(PuntoLocal(FVector(-700.f, YPasillo, 0.f)));
	}
	Ruta.Add(PuntoLocal(FVector(-L + 300.f, 0.f, 0.f)));
	if (Restaurante.IsValid())
	{
		const TArray<FVector> Camino = ARestauranteJE::CaminoCliente();
		for (int32 i = Camino.Num() - 1; i >= 0; --i) Ruta.Add(PuntoLocal(Camino[i]));
	}
	else Ruta.Add(PuntoLocal(FVector(-L - 400.f, 0.f, 0.f)));
	return Ruta;
}

FVector ANaveTiendaBlockout::PuestoEnFila(const AClienteNave* Cliente) const
{
	int32 Puesto = 0;
	for (int32 k = 0; k < FilaCaja.Num(); ++k)
	{
		if (FilaCaja[k].Get() == Cliente)
		{
			Puesto = k;
			break;
		}
	}
	return PuntoLocal(FVector(Largo * 0.5f - 430.f - 110.f * Puesto, 0.f, 0.f));
}

void ANaveTiendaBlockout::EntrarFila(AClienteNave* Cliente)
{
	FilaCaja.AddUnique(Cliente);
}

void ANaveTiendaBlockout::SalirFila(AClienteNave* Cliente)
{
	FilaCaja.RemoveAll([Cliente](const TWeakObjectPtr<AClienteNave>& C) { return !C.IsValid() || C.Get() == Cliente; });
}

AClienteNave* ANaveTiendaBlockout::PrimeroEnFila() const
{
	for (const TWeakObjectPtr<AClienteNave>& C : FilaCaja)
	{
		if (C.IsValid() && C->EsperandoCobro())
		{
			return C.Get();
		}
	}
	return nullptr;
}

void ANaveTiendaBlockout::Cobrar()
{
	AClienteNave* Cliente = PrimeroEnFila();
	if (!Cliente)
	{
		return;
	}
	const int32 Pago = Cliente->Precio;
	AudioJE::Local(UGameplayStatics::GetPlayerPawn(this,0),TEXT("Mercado_Venta"));
	Creditos += Pago;
	Cliente->Cobrado();
	RegistrarVenta(Pago);
	MostrarGanancia(FString::Printf(TEXT("+%d cr"), Pago));
}

void ANaveTiendaBlockout::ActualizarClientes(float DeltaSeconds)
{
	if (!bClientes)
	{
		return;
	}
	FilaCaja.RemoveAll([](const TWeakObjectPtr<AClienteNave>& C) { return !C.IsValid(); });
	Clientes.RemoveAll([](const TWeakObjectPtr<AClienteNave>& C) { return !C.IsValid(); });

	// Con la tienda cerrada no entra nadie nuevo (los que ya estan adentro terminan y se van).
	if (!bTiendaAbierta)
	{
		return;
	}
	TiempoProximoCliente -= DeltaSeconds;
	auto* Visitas = Restaurante.IsValid() ? Restaurante->Visitas() : nullptr;
	// Quien ya vuela de regreso deja su lugar al siguiente.
	if (TiempoProximoCliente > 0.f || (Visitas ? Visitas->Compras() : Clientes.Num()) >= MaxClientes)
	{
		return;
	}
	TiempoProximoCliente = FMath::FRandRange(IntervaloClientes * 0.7f, IntervaloClientes * 1.3f);

	const int32 E = FMath::RandRange(0, UE_ARRAY_COUNT(Especies) - 1);
	auto TraeEncargo = [this]()
	{
		// Algunos clientes no vienen a comprar: vienen a dejarle un encargo al empleado.
		// Al abrir sin ofertas, el primer visitante trae un encargo. Respeta las tiendas sin encargos.
		const bool PrimerEncargo = Clientes.IsEmpty() && !Contratos.ContainsByPredicate([](const FContratoNave& C){ return !C.bCumplido; });
		return Empleado.IsValid() && HayEspacioEncargo() && ProbabilidadEncargo > 0.f && (PrimerEncargo || FMath::FRand() < ProbabilidadEncargo);
	};
	if (Visitas)
	{
		if (AClienteNave* Cliente = Visitas->NuevaCompra(Especies[E].Prefiere, TraeEncargo())) Clientes.Add(Cliente);
		else TiempoProximoCliente = 4.f; // estacionamiento lleno
		return;
	}
	const FVector Inicio = PuntoLocal(Restaurante.IsValid() ? ARestauranteJE::Aparcado : FVector(-Largo * 0.5f - 400.f, 0.f, 0.f));
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AClienteNave* Cliente = GetWorld()->SpawnActor<AClienteNave>(AClienteNave::StaticClass(), Inicio, GetActorRotation(), Params))
	{
		AudioJE::Mundo(this,TEXT("Mercado_Cliente"),PosicionPuertaTienda(),.43f);
		Cliente->Iniciar(this, Especies[E].Nombre, Especies[E].Prefiere, TraeEncargo());
		Clientes.Add(Cliente);
	}
}

// ---------- Empleado de misiones y encargos ----------

void ANaveTiendaBlockout::CrearEmpleado()
{
	if (!bClientes || Empleado.IsValid())
	{
		return;
	}
	// Se para detras del mostrador de misiones (pared derecha), mirando hacia la tienda.
	const FVector Pos = PuntoLocal(FVector(0.f, Ancho * 0.5f - 125.f, 0.f));
	const FRotator Giro = GetActorTransform().TransformRotation(FRotator(0.f, -90.f, 0.f).Quaternion()).Rotator();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AClienteNave* E = GetWorld()->SpawnActor<AClienteNave>(AClienteNave::StaticClass(), Pos, Giro, Params))
	{
		E->IniciarEmpleado(this);
		Empleado = E;
	}
}

TArray<FVector> ANaveTiendaBlockout::RutaAMisiones() const
{
	// Por el lado derecho, sin pasar por los exhibidores.
	const float YCliente = Ancho * 0.5f - 420.f;
	return { PuntoLocal(FVector(-700.f, YCliente - 200.f, 0.f)), PuntoLocal(FVector(0.f, YCliente, 0.f)) };
}

FVector ANaveTiendaBlockout::PosicionEmpleado() const
{
	return Empleado.IsValid() ? Empleado->GetActorLocation() : PuntoLocal(FVector(0.f, Ancho * 0.5f - 125.f, 0.f));
}

bool ANaveTiendaBlockout::HayEspacioEncargo() const
{
	for (int32 i = 0; i < Contratos.Num(); ++i)
	{
		if (Contratos[i].bCumplido && i != ContratoActivo && i != HojaVolando)
		{
			return true;
		}
	}
	return false;
}

FString ANaveTiendaBlockout::PedirEncargo(const FString& Prefiere, int32& OutCantidad)
{
	// Lo que pide: casi siempre lo que su especie busca.
	static const TCHAR* Tipos[] = { TEXT("Hongo brillante"), TEXT("Cristal raro"), TEXT("Huevo de bicho"), TEXT("Chatarra") };
	const FString Muestra = FMath::FRand() < 0.75f ? Prefiere : FString(Tipos[FMath::RandRange(0, 3)]);
	OutCantidad = FMath::RandRange(1, 3);
	return Muestra;
}

bool ANaveTiendaBlockout::RegistrarEncargo(const FString& Cliente, const FString& Muestra, int32 Cantidad)
{
	int32 Libre = INDEX_NONE;
	for (int32 i = 0; i < Contratos.Num(); ++i)
	{
		if (Contratos[i].bCumplido && i != ContratoActivo && i != HojaVolando)
		{
			Libre = i;
			break;
		}
	}
	if (Libre == INDEX_NONE)
	{
		return false;
	}
	// Bono segun lo que vale lo que pide.
	int32 ValorUnidad = 40;
	if (Muestra == TEXT("Hongo brillante")) { ValorUnidad = 35; }
	else if (Muestra == TEXT("Cristal raro")) { ValorUnidad = 70; }
	else if (Muestra == TEXT("Huevo de bicho")) { ValorUnidad = 95; }
	else if (Muestra == TEXT("Chatarra")) { ValorUnidad = 15; }

	FContratoNave C;
	C.Muestra = Muestra;
	C.Cantidad = Cantidad;
	C.Bono = FMath::RoundToInt(ValorUnidad * Cantidad * 0.9f / 10.f) * 10 + 20;
	C.Cliente = Cliente;
	C.bCumplido = false;
	Contratos[Libre] = C;
	GuardarEconomia();
	ColocarHojas();
	ActualizarTablero();
	MostrarAviso(TEXT("Nuevo encargo en el tablero"), PosicionTablero() + FVector(0.f, 0.f, 260.f), FColor(150, 255, 170));
	return true;
}

void ANaveTiendaBlockout::MostrarAviso(const FString& Texto, const FVector& Donde, const FColor& Color)
{
	MostrarGanancia(Texto);
	InicioGanancia = Donde;
	CartelGanancia->SetWorldLocation(Donde);
	CartelGanancia->SetTextRenderColor(Color);
}

// =====================================================================
// Bodega: jaulas donde guardas muestras; las vivas crecen y valen mas
// =====================================================================

FVector ANaveTiendaBlockout::LocalJaula(int32 i) const
{
	// Delante de los pilares y del límite de los mamparos, mirando al pasillo.
	return FVector(Largo*.5f-600.f-200.f*i,Ancho*.5f-340.f,0);
}

FVector ANaveTiendaBlockout::PosicionJaula(int32 i) const
{
	// Mismo lugar donde ArmarDecoracion dibuja las jaulas.
	return GetActorTransform().TransformPosition(LocalJaula(i));
}

int32 ANaveTiendaBlockout::JaulaCercana(const APawn* Jugador) const
{
	if (!bMostrarBodega)
	{
		return INDEX_NONE;
	}
	int32 Mejor = INDEX_NONE;
	float MejorDist = 170.f;
	for (int32 i = 0; i < NumJaulas; ++i)
	{
		const float D = FVector::Dist2D(Jugador->GetActorLocation(), PosicionJaula(i));
		if (D < MejorDist)
		{
			MejorDist = D;
			Mejor = i;
		}
	}
	return Mejor;
}

float ANaveTiendaBlockout::MaximoCrecimiento() const
{
	// La jaula reforzada (mejora de la terminal) deja que crezcan hasta el triple.
	return Compradas.Contains(TEXT("jaula")) ? 3.f : 2.f;
}

void ANaveTiendaBlockout::GuardarEnJaula(int32 i)
{
	AMuestraVendible* Muestra = Cargada.Get();
	if (!Muestra || EnJaula[i].IsValid())
	{
		return;
	}
	Muestra->Encerrar(GetRootComponent(), PosicionJaula(i) + GetActorUpVector() * 45.f);
	EnJaula[i] = Muestra;
	Cargada = nullptr;
	if(bPanelesBodega)
	{
		// El panel confirma el guardado sin superponer un aviso al rótulo.
		AudioJE::Mundo(this,TEXT("Objetos_Colocar"),PosicionJaula(i));
		return;
	}
	MostrarAviso(Muestra->bVivo ? TEXT("Guardado: va a crecer") : TEXT("Guardado"), PosicionJaula(i) + GetActorUpVector() * 230.f, FColor(150, 255, 170));
}

void ANaveTiendaBlockout::SacarDeJaula(int32 i, APawn* Jugador)
{
	AMuestraVendible* Muestra = EnJaula[i].Get();
	if (!Muestra || Cargada.IsValid())
	{
		return;
	}
	EnJaula[i] = nullptr;
	Muestra->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Muestra->Recoger(Jugador);
	Cargada = Muestra;
}

void ANaveTiendaBlockout::ActualizarJaulas(float DeltaSeconds)
{
	const float Maximo = MaximoCrecimiento();
	for (int32 i = 0; i < NumJaulas; ++i)
	{
		AMuestraVendible* Muestra = EnJaula[i].Get();
		UTextRenderComponent* Etiqueta = EtiquetasJaulas[i];
		Etiqueta->SetWorldSize(bPanelesBodega ? (Muestra ? 19.f : 26.f) : 18.f);
		if (!Muestra)
		{
			Etiqueta->SetText(IdiomaJE::Texto(TEXT("Jaula vacía")));
			Etiqueta->SetTextRenderColor(bPanelesBodega ? FColor::White : FColor(200, 200, 200));
			continue;
		}
		if (!Muestra->bVivo)
		{
			Etiqueta->SetText(FText::FromString(JE_FORMATO("%s<br>%d cr · No crece", "%s<br>%d cr · No growth", *IdiomaJE::Tr(Muestra->Nombre), Muestra->Valor)));
			Etiqueta->SetTextRenderColor(bPanelesBodega ? FColor::White : FColor(220, 220, 220));
			continue;
		}
		// Crece poco a poco: tarda un minuto en doblar su valor.
		Muestra->TiempoEnJaula += DeltaSeconds;
		const float Factor = FMath::Min(1.f + Muestra->TiempoEnJaula / 60.f, Maximo);
		Muestra->Valor = FMath::RoundToInt(Muestra->ValorBase * Factor);
		const float Avance = (Factor - 1.f) / (Maximo - 1.f);
		Muestra->SetActorScale3D(Muestra->EscalaBase * (1.f + 0.5f * Avance));
		const bool bListo = Factor >= Maximo;
		Etiqueta->SetText(FText::FromString(bListo
			? JE_FORMATO("%s<br>LISTO: %d cr", "%s<br>READY: %d cr", *IdiomaJE::Tr(Muestra->Nombre), Muestra->Valor)
			: JE_FORMATO("%s<br>Crece: %d / %d cr", "%s<br>Growing: %d / %d cr", *IdiomaJE::Tr(Muestra->Nombre), Muestra->Valor, FMath::RoundToInt(Muestra->ValorBase * Maximo))));
		Etiqueta->SetTextRenderColor(bListo ? FColor(255, 215, 90) : FColor(150, 255, 170));
	}
}

void ANaveTiendaBlockout::ColocarEtiquetasJaulas()
{
	for (int32 i = 0; i < EtiquetasJaulas.Num(); ++i)
	{
		EtiquetasJaulas[i]->SetWorldLocation(PosicionJaula(i) + GetActorUpVector() * 175.f);
		EtiquetasJaulas[i]->SetVisibility(bMostrarBodega && bDecoracion);
		EtiquetasJaulas[i]->SetText(IdiomaJE::Texto(TEXT("Jaula vacía")));
	}
}

FVector ANaveTiendaBlockout::PosicionTerminal() const
{
	// El terminal de mejoras ahora esta en la nave.
	return Base.IsValid() ? Base->PosicionTerminal() : FVector(1e9f);
}

FVector ANaveTiendaBlockout::PosicionPuertaNave() const
{
	if (Restaurante.IsValid()) return PuntoLocal(ARestauranteJE::PieDeRampa);
	return GetActorTransform().TransformPosition(FVector(Largo * 0.5f - 150.f, -Ancho * 0.5f + 250.f, 0.f));
}

bool ANaveTiendaBlockout::PuedeAbordarEnTienda(const APawn* Jugador) const
{
	if (!Base.IsValid()) return false;
	const ANaveExterior* N = Restaurante.IsValid() ? Restaurante->NaveDelMuelle() : nullptr;
	return CercaDe(Jugador, PosicionPuertaNave()) || (N && N->EnRampa(Jugador->GetActorLocation()));
}

bool ANaveTiendaBlockout::PuedeAbordarEnPlaneta(const APawn* Jugador) const
{
	const APlanetaJE* P = PlanetaActual();
	if (!P) return false;
	return CercaDe(Jugador, P->PosicionRampa(), 260.f) || (P->Nave() && P->Nave()->EnRampa(Jugador->GetActorLocation()));
}

bool ANaveTiendaBlockout::CercaDe(const APawn* Jugador, const FVector& Punto, float Dist) const
{
	return FVector::Dist(Jugador->GetActorLocation(), Punto) < Dist + 100.f && FVector::Dist2D(Jugador->GetActorLocation(), Punto) < Dist;
}

void ANaveTiendaBlockout::Viajar(APlayerController* PC, APawn* Jugador, bool bANave)
{
	if (!Base.IsValid())
	{
		return;
	}
	FVector Destino;
	FRotator Giro;
	if (bANave)
	{
		Destino = Base->PuntoLlegada();
		Giro = Base->GiroLlegada();
	}
	else
	{
		// Bajas por la rampa, mirando al restaurante (o por la puerta del fondo si no hay plataforma).
		const FTransform Llegada = LlegadaDesdeNave();
		Destino = Llegada.GetLocation();
		Giro = Llegada.Rotator();
	}
	if(!Jugador->TeleportTo(Destino, FRotator(0.f,Giro.Yaw,0.f))) return;
	if(Viaje.IsValid()) Viaje->OcultarLlegada();
	PC->SetControlRotation(Giro);
	AudioJE::Local(Jugador,TEXT("Cabina_Puerta"));
	MostrarAviso(bANave ? TEXT("Tu nave") : TEXT("La tienda"), Destino + FVector(0.f, 0.f, 150.f), FColor(150, 230, 255));
}

static TAutoConsoleVariable<int32> CVarCuotaInicial(TEXT("je.CuotaInicial"),300,TEXT("Créditos de venta para el primer ciclo"));
// El perfil conserva mercancía en zonas seguras. El botín de una expedición
// sigue en riesgo hasta llevarlo a la nave o descargarlo en el casillero.
FString ANaveTiendaBlockout::InventarioSeguro() const
{
	TArray<FString> Filas;
	auto Agregar=[&Filas](const AMuestraVendible* M, const FString& Lugar)
	{
		if (!IsValid(M) || M->Nombre.Contains(TEXT("|")) || M->Nombre.Contains(TEXT("~"))) return;
		Filas.Add(FString::Printf(TEXT("%s|%s|%d|%d|%d|%.2f|%s"), *Lugar, *M->Nombre, M->ValorBase, M->Valor,
			int32(M->bVivo), FMath::Min(120.f,M->TiempoEnJaula), *M->EscalaBase.ToString()));
	};
	for(int32 I=0; I<NumJaulas; ++I) Agregar(EnJaula[I].Get(),FString::Printf(TEXT("J%d"),I));
	for(int32 I=0; I<NumExhibidores(); ++I) Agregar(EnVenta[I].Get(),FString::Printf(TEXT("E%d"),I));
	if (Base.IsValid())
		for (int32 I=0; I<Base->NumGuardadas(); ++I) Agregar(Base->GuardadaEnOrden(I),TEXT("C"));
	// Una compra en tránsito todavía es nuestra hasta cobrar en caja.
	for (const auto& Cliente : Clientes)
		if (Cliente.IsValid()) Agregar(Cliente->CompraPendiente(),TEXT("P"));
	if (Cargada.IsValid() && (!Base.IsValid() || Base->MundoActual()==ANaveBase::MundoPuerto))
		Agregar(Cargada.Get(),TEXT("M"));
	for(TActorIterator<AMuestraVendible> It(GetWorld()); It; ++It)
	{
		if (It->EstaCargada() || It->bEnJaula || It->GetOwner()) continue;
		const FVector Pos=It->GetActorLocation();
		const FVector Local=GetActorTransform().InverseTransformPosition(Pos);
		if (((FMath::Abs(Local.X)<Largo*.5 && FMath::Abs(Local.Y)<Ancho*.5) || (EnSalaCocina(Local) && Local.Y<-1300)) && Local.Z>-10 && Local.Z<550)
			Agregar(*It,TEXT("S")+Local.ToString());
		else if (Base.IsValid() && FVector::DistSquared(Pos,Base->GetActorLocation())<FMath::Square(2400.))
			Agregar(*It,TEXT("N")+Base->GetActorTransform().InverseTransformPosition(Pos).ToString());
	}
	return FString::Join(Filas,TEXT("~"));
}

void ANaveTiendaBlockout::RestaurarInventario(APawn* Peon)
{
	FString Datos;
	if (!Base.IsValid() || !GConfig->GetString(SeccionEconomia,TEXT("MercanciaV1"),Datos,GGameUserSettingsIni)) return;
	TArray<FString> Filas;
	Datos.ParseIntoArray(Filas,TEXT("~"));
	int32 Recuperadas=0;
	for(const FString& Fila : Filas)
	{
		TArray<FString> Campos;
		Fila.ParseIntoArray(Campos,TEXT("|"),false);
		if (Campos.Num()!=7 || Campos[0].IsEmpty() || Campos[1].IsEmpty()) continue;
		const FString& Lugar=Campos[0];
		const TCHAR Tipo=Lugar[0];
		FVector Escala=FVector::ZeroVector, Punto=FVector::ZeroVector;
		int32 Precio=0, Actual=0, Indice=INDEX_NONE;
		float Tiempo=0;
		if (!LexTryParseString(Precio,*Campos[2]) || !LexTryParseString(Actual,*Campos[3])
			|| Precio<0 || Precio>100000 || Actual<0 || Actual>300000
			|| !LexTryParseString(Tiempo,*Campos[5]) || !FMath::IsFinite(Tiempo)
			|| !Escala.InitFromString(Campos[6]) || Escala.ContainsNaN() || Escala.GetMin()<=0 || Escala.GetMax()>4) continue;
		if (Tipo=='J' || Tipo=='E')
		{
			if(!LexTryParseString(Indice,*Lugar.Mid(1)) || Indice<0) continue;
			if (Tipo=='J' && (Indice>=NumJaulas || EnJaula[Indice].IsValid())) continue;
			if (Tipo=='E' && (Indice>=NumExhibidores() || EnVenta[Indice].IsValid())) continue;
		}
		else if (Tipo=='S' || Tipo=='N')
		{
			if(!Punto.InitFromString(Lugar.Mid(1)) || Punto.ContainsNaN() || Punto.Size()>5000) continue;
			Punto=(Tipo=='S' ? GetActorTransform() : Base->GetActorTransform()).TransformPosition(Punto);
		}
		else if (Tipo!='P' && Tipo!='M' && Tipo!='C') continue;

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* M=GetWorld()->SpawnActor<AMuestraVendible>(PuntoLocal(FVector(0,0,200)),FRotator::ZeroRotator,Params);
		if(!M) continue;
		M->Configurar(Campos[1],Precio,MallaCubo.Get(),nullptr,Escala,Campos[4]==TEXT("1"));
		M->TiempoEnJaula=FMath::Clamp(Tiempo,0.f,120.f);
		M->Valor=Actual;
		if (Tipo=='J')
		{
			EnJaula[Indice]=M;
			M->Encerrar(GetRootComponent(),PosicionJaula(Indice)+GetActorUpVector()*45.f);
		}
		else if (Tipo=='M' && Peon && !Cargada.IsValid())
		{
			M->Recoger(Peon,false);
			Cargada=M;
		}
		else if (Tipo=='S' || Tipo=='N') M->DejarEnSuelo(Punto);
		else if (Tipo!='C' || !Base->Guardar(M))
		{
			if(Indice==INDEX_NONE)
				for(int32 I=0; I<NumExhibidores(); ++I)
					if(!EnVenta[I].IsValid()) { Indice=I; break; }
			if(Indice!=INDEX_NONE)
			{
				EnVenta[Indice]=M;
				M->Encerrar(GetRootComponent(),PosicionExhibidor(Indice)+GetActorUpVector()*122.f);
			}
			else M->DejarEnSuelo(PuntoLocal(FVector(-Largo*.3,100*(Recuperadas++%6),80)));
		}
	}
	ActualizarEtiquetas();
	ActualizarJaulas(0.f);
}

void ANaveTiendaBlockout::AlCerrarMundo(UWorld* Mundo)
{
	if (Mundo==GetWorld() && bGuardarEconomia) GuardarEconomia();
}

int32 ANaveTiendaBlockout::MetaCiclo() const
{
	return FMath::Clamp(CVarCuotaInicial.GetValueOnGameThread(),1,1000000)+CocinaJE::MetaDeCiclo(0,Ciclo);
}

void ANaveTiendaBlockout::GuardarTablero() const
{
	// Una clave por hoja mantiene el orden incluso si quedan huecos entre ofertas.
	for (int32 I=0; I<NumHojas; ++I)
	{
		const FString Clave=FString::Printf(TEXT("EncargoV1_%d"),I);
		if (!Contratos.IsValidIndex(I) || Contratos[I].bCumplido)
		{
			GConfig->RemoveKey(SeccionEconomia,*Clave,GGameUserSettingsIni);
			continue;
		}
		const FContratoNave& C=Contratos[I];
		const FString Fila=FString::Printf(TEXT("%s|%s|%d|%d|%d|%d"),*C.Cliente,*C.Muestra,
			C.Cantidad,C.Entregadas,C.Bono,int32(I==ContratoActivo));
		GConfig->SetString(SeccionEconomia,*Clave,*Fila,GGameUserSettingsIni);
	}
}

void ANaveTiendaBlockout::LeerTablero()
{
	for (int32 I=0; I<Contratos.Num(); ++I)
	{
		const FString Clave=FString::Printf(TEXT("EncargoV1_%d"),I);
		FString Fila;
		if (!GConfig->GetString(SeccionEconomia,*Clave,Fila,GGameUserSettingsIni)) continue;
		TArray<FString> Campos;
		Fila.ParseIntoArray(Campos,TEXT("|"),false);
		if (Campos.Num()!=6 || Campos[0].IsEmpty() || Campos[0].Len()>64) continue;
		if (Campos[1]!=TEXT("Hongo brillante") && Campos[1]!=TEXT("Cristal raro")
			&& Campos[1]!=TEXT("Huevo de bicho") && Campos[1]!=TEXT("Chatarra")) continue;
		FContratoNave C;
		if (!LexTryParseString(C.Cantidad,*Campos[2]) || C.Cantidad<1 || C.Cantidad>3
			|| !LexTryParseString(C.Entregadas,*Campos[3]) || C.Entregadas<0 || C.Entregadas>=C.Cantidad
			|| !LexTryParseString(C.Bono,*Campos[4]) || C.Bono<0 || C.Bono>300) continue;
		if (Campos[5]==TEXT("1") && ContratoActivo==INDEX_NONE) ContratoActivo=I;
		else if (Campos[5]!=TEXT("0") || C.Entregadas!=0) continue;
		C.Cliente=Campos[0];
		C.Muestra=Campos[1];
		Contratos[I]=C;
	}
	ColocarHojas();
	ActualizarTablero();
}

void ANaveTiendaBlockout::GuardarEconomia() const
{
	if(!bGuardarEconomia || !GConfig) return;
	GuardarTablero();
	UltimoInventario=InventarioSeguro();
	GConfig->SetString(SeccionEconomia,TEXT("MercanciaV1"),*UltimoInventario,GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Pedido"),PlatoSolo,GGameUserSettingsIni);
	for(int I=0;I<3;++I) GConfig->SetInt(SeccionEconomia,*FString::Printf(TEXT("Morral%d"),I),Morral[I],GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("FasePedido"),FaseSolo,GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Servidos"),ServidosSolo,GGameUserSettingsIni);
	for(int I=0;I<3;++I) GConfig->SetInt(SeccionEconomia,*FString::Printf(TEXT("Fila%d"),I),FilaSolo[I],GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Creditos"),Creditos,GGameUserSettingsIni);
    if(Planeta.IsValid()) GConfig->SetInt(SeccionEconomia,TEXT("HistoriaN9"),Planeta->PasoHistoria(),GGameUserSettingsIni);
	GConfig->SetBool(SeccionEconomia,TEXT("FinalN9"),bFinalVisto,GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Ciclo"),Ciclo,GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Ventas"),VentasCiclo,GGameUserSettingsIni);
	GConfig->SetInt(SeccionEconomia,TEXT("Viajes"),ViajesCiclo,GGameUserSettingsIni);
	for(const TCHAR* Id : {TEXT("escaner"),TEXT("jaula"),TEXT("linterna"),TEXT("restaurante"),TEXT("nave")})
		GConfig->SetBool(SeccionEconomia,Id,Compradas.Contains(Id),GGameUserSettingsIni);
	GConfig->Flush(false,GGameUserSettingsIni);
}

void ANaveTiendaBlockout::LeerEconomia(APawn* Peon)
{
	const FString Cmd=FCommandLine::Get();
	bGuardarEconomia=GConfig && !Cmd.Contains(TEXT("-Prueba")) && !Cmd.Contains(TEXT("-Fotos")) && !IsRunningCommandlet();
	bEnsayoMercado=FParse::Param(*Cmd,TEXT("PruebaMercado"));
#if !UE_BUILD_SHIPPING
	if(FParse::Param(*Cmd,TEXT("CocinaSoloQA")) && Cmd.Contains(TEXT("-UserDir="))) SeccionEconomia=TEXT("JeanErick.EnsayoCocina");
	if(FParse::Param(*Cmd,TEXT("MejorasQA")) && Cmd.Contains(TEXT("-UserDir="))) SeccionEconomia=TEXT("JeanErick.EnsayoMejoras");
#endif
	if (bEnsayoMercado)
	{
		SeccionEconomia=TEXT("JeanErick.EnsayoMercado");
		bGuardarEconomia=GConfig!=nullptr;
	}
	if(!bGuardarEconomia) return;
	FWorldDelegates::OnWorldBeginTearDown.AddUObject(this,&ANaveTiendaBlockout::AlCerrarMundo);
	if(bEnsayoMercado && !FParse::Param(*Cmd,TEXT("RecargarMercado"))) return;
	GConfig->GetInt(SeccionEconomia,TEXT("Creditos"),Creditos,GGameUserSettingsIni);
	GConfig->GetBool(SeccionEconomia,TEXT("FinalN9"),bFinalVisto,GGameUserSettingsIni);
	GConfig->GetInt(SeccionEconomia,TEXT("Ciclo"),Ciclo,GGameUserSettingsIni);
	GConfig->GetInt(SeccionEconomia,TEXT("Ventas"),VentasCiclo,GGameUserSettingsIni);
	GConfig->GetInt(SeccionEconomia,TEXT("Viajes"),ViajesCiclo,GGameUserSettingsIni);
	Ciclo=FMath::Clamp(Ciclo,1,100000);
	ViajesCiclo=FMath::Clamp(ViajesCiclo,0,3);
	for(const TCHAR* Id : {TEXT("escaner"),TEXT("jaula"),TEXT("linterna"),TEXT("restaurante"),TEXT("nave")})
	{
		bool Instalada=false;
		if(GConfig->GetBool(SeccionEconomia,Id,Instalada,GGameUserSettingsIni) && Instalada)
		{
			Compradas.Add(Id);
			AplicarMejora(Id,Peon);
			if(Base.IsValid()) Base->Instalar(FName(Id),false);
		}
	}
	ARestauranteJE::AplicarMejoras(this,Compradas.Contains(TEXT("restaurante")),Compradas.Contains(TEXT("nave")));
	LeerTablero();
	RestaurarInventario(Peon);
	GConfig->GetInt(SeccionEconomia,TEXT("Pedido"),PlatoSolo,GGameUserSettingsIni);
	for(int I=0,Cupo=CupoMorral;I<3;++I)
	{
		GConfig->GetInt(SeccionEconomia,*FString::Printf(TEXT("Morral%d"),I),Morral[I],GGameUserSettingsIni);
		Morral[I]=FMath::Clamp(Morral[I],0,Cupo);
		Cupo-=Morral[I];
	}
	GConfig->GetInt(SeccionEconomia,TEXT("FasePedido"),FaseSolo,GGameUserSettingsIni);
	GConfig->GetInt(SeccionEconomia,TEXT("Servidos"),ServidosSolo,GGameUserSettingsIni);
	ServidosSolo=FMath::Clamp(ServidosSolo,0,10000000);
	if(PlatoSolo<0 || PlatoSolo>=UE_ARRAY_COUNT(CocinaJE::Menu) || PlatoSolo==2 || FaseSolo<0 || FaseSolo>6 ||
		(PlatoSolo<4 && FaseSolo!=0 && FaseSolo!=2 && FaseSolo!=3)) PlatoSolo=FaseSolo=0;
	for(int I=0;I<3;++I)
	{
		GConfig->GetInt(SeccionEconomia,*FString::Printf(TEXT("Fila%d"),I),FilaSolo[I],GGameUserSettingsIni);
		FilaSolo[I]=FMath::Clamp(FilaSolo[I],0,I?FMath::Min(FilaSolo[I-1],CocinaJE::EnCaja-6*I):1350);
	}
	if(FaseSolo && !FilaSolo.X) FilaSolo.X=CocinaJE::EnCaja;
	if(FaseSolo==2 || FaseSolo==5) FinSolo=GetWorld()->GetTimeSeconds()+(FaseSolo==2?3:PlatoSolo==6?4:2);
}

void ANaveTiendaBlockout::RegistrarVenta(int32 Pago)
{
	GanadoEnVentas+=Pago;
	VentasCiclo+=Pago;
	if(VentasCiclo>=MetaCiclo())
	{
		ResumenCiclo=JE_FORMATO("Cuota cumplida · %d cr vendidos", "Quota reached · %d cr sold",VentasCiclo);
		HastaResumen=GetWorld()->GetTimeSeconds()+7;
		++Ciclo;
		ViajesCiclo=VentasCiclo=0;
		FilaSolo=FIntVector(FaseSolo?FilaSolo.X:0,0,0);
		AudioJE::Local(UGameplayStatics::GetPlayerPawn(this,0),TEXT("Mercado_Cumplido"));
	}
	GuardarEconomia();
}

namespace
{
	FString RelojJE(float Segundos)
	{
		const int32 S=FMath::Max(0,FMath::FloorToInt(Segundos));
		return FString::Printf(TEXT("%d:%02d"),S/60,S%60);
	}
}

void ANaveTiendaBlockout::FallarCuota(APawn* Peon)
{
	const bool EN=IdiomaJE::Ingles();
	auto* K=Peon ? Peon->FindComponentByClass<UKitFilo>() : nullptr;
	auto* Partida=K ? K->DatosPartida() : nullptr;
	FCierreJE D;
	D.bFallo=true;
	D.Titulo=EN?TEXT("QUOTA NOT MET"):TEXT("CUOTA NO CUMPLIDA");
	D.Detalle=EN?TEXT("The company takes back its gear and the quota starts over. You keep your credits, your upgrades and your armory."):
		TEXT("La compañía retira su equipo y la cuota vuelve al inicio. Conservas los créditos, las mejoras y el arsenal.");
	D.Boton=EN?TEXT("Start a new run"):TEXT("Empezar otra partida");
	D.Filas.Emplace(EN?TEXT("Difficulty"):TEXT("Dificultad"),DificultadJE::Nombre(DificultadJE::Indice()));
	D.Filas.Emplace(EN?TEXT("Sold this cycle"):TEXT("Vendido en este ciclo"),FString::Printf(TEXT("%d / %d cr"),VentasCiclo,MetaCiclo()));
	D.Filas.Emplace(EN?TEXT("Cycle reached"):TEXT("Ciclo alcanzado"),FString::FromInt(Ciclo));
	if(Partida)
	{
		D.Filas.Emplace(EN?TEXT("Creatures defeated"):TEXT("Criaturas derrotadas"),FString::FromInt(Partida->Bajas()));
		D.Filas.Emplace(EN?TEXT("Time in the mine"):TEXT("Tiempo en la mina"),RelojJE(Partida->Tiempo()));
		Partida->EmpezarPartida();
	}
	ResumenCiclo=JE_FORMATO("Cuota fallida · %d/%d cr · Nueva partida","Quota missed · %d/%d cr · New run",VentasCiclo,MetaCiclo());
	HastaResumen=GetWorld()->GetTimeSeconds()+10;
	Ciclo=1;
	VentasCiclo=ViajesCiclo=0;
	GuardarEconomia();
	PedirCierre();
	// Un momento para que la terminal devuelva los controles antes de abrir el resumen.
	Despues(.3f,[this,D](){ if(auto* I=GetWorld()->GetSubsystem<UInterfazJE>()) I->PedirCierre(D); });
}

void ANaveTiendaBlockout::CelebrarVeta()
{
	if(bFinalVisto || !Planeta.IsValid() || !Planeta->HistoriaCompleta() || GetNetMode()!=NM_Standalone) return;
	const auto* Peon=UGameplayStatics::GetPlayerPawn(this,0);
	auto* K=Peon ? Peon->FindComponentByClass<UKitFilo>() : nullptr;
	// Con la terminal abierta o el jugador caído se espera un poco más.
	if(!K || K->EstaMuerto() || K->ControlBloqueado() || Viajando())
	{
		Despues(2.f,[this](){CelebrarVeta();});
		return;
	}
	bFinalVisto=true;
	const bool EN=IdiomaJE::Ingles();
	FCierreJE D;
	D.Titulo=EN?TEXT("NADIR COMPLETE"):TEXT("NADIR COMPLETADO");
	D.Detalle=EN?TEXT("The queen has fallen and Mara's last message reached Port Dubious. Her crew can finally rest. The shop stays open and the mine still holds loot, so you can keep playing."):
		TEXT("La reina ha caído y el último mensaje de Mara llegó a Puerto Dudoso. Su cuadrilla por fin descansa. La tienda sigue abierta y en la mina queda botín, así que puedes seguir jugando.");
	D.Boton=EN?TEXT("Keep playing"):TEXT("Seguir jugando");
	D.Filas.Emplace(EN?TEXT("Difficulty"):TEXT("Dificultad"),DificultadJE::Nombre(DificultadJE::Indice()));
	D.Filas.Emplace(EN?TEXT("Credits"):TEXT("Créditos"),FString::Printf(TEXT("%d cr"),Creditos));
	D.Filas.Emplace(EN?TEXT("Quota cycle"):TEXT("Ciclo de cuota"),FString::FromInt(Ciclo));
	D.Filas.Emplace(EN?TEXT("Dishes served"):TEXT("Platos servidos"),FString::FromInt(ServidosSolo));
	if(const auto* Partida=K->DatosPartida())
	{
		D.Filas.Emplace(EN?TEXT("Creatures defeated this run"):TEXT("Criaturas derrotadas en esta partida"),FString::FromInt(Partida->Bajas()));
		D.Filas.Emplace(EN?TEXT("Time in the mine this run"):TEXT("Tiempo en la mina en esta partida"),RelojJE(Partida->Tiempo()));
	}
	AudioJE::Local(Peon,TEXT("Mercado_Cumplido"));
	GuardarEconomia();
	if(auto* I=GetWorld()->GetSubsystem<UInterfazJE>()) I->PedirCierre(D);
}

bool ANaveTiendaBlockout::ActualizarCaptura(APawn* Peon,bool Pulsado,bool Inicio,float Dt)
{
	auto* K=Peon->FindComponentByClass<UKitFilo>();
	AEnemigoJE* Mejor=nullptr;
	double Distancia=230;
	const APlanetaJE* Aqui=PlanetaActual();
	if(K && !K->EstaMuerto() && !K->ControlBloqueado() && !Cargada.IsValid() && Aqui
		&& K->Zona && K->Zona()==UKitFilo::EZona::Veta)
	{
		for(TActorIterator<AEnemigoJE> It(GetWorld());It;++It)
		{
			if(It->GetOwner()!=Aqui || !AMuestraVendible::Capturable(*It) || It->Tipo()!=ETipoEnemigoJE::Normal || !It->EstaVivo() || (!bCapturando && !It->EstaAturdido() && It->VidaActual()>=.25f*It->VidaMaxima())) continue;
			const double D=FVector::Dist(It->GetActorLocation(),Peon->GetActorLocation());
			if(D>=Distancia || (bCapturando && ObjetivoCaptura.Get()!=*It)) continue;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(CapturaVeta),false,Peon);
			Q.AddIgnoredActor(*It);
			if(GetWorld()->LineTraceTestByChannel(Peon->GetActorLocation(),It->GetActorLocation()+FVector(0,0,40),ECC_Visibility,Q)) continue;
			Mejor=*It;
			Distancia=D;
		}
	}
	ObjetivoCaptura=Mejor;
	if(!Mejor || !Pulsado || (bCapturando && GolpesInicio!=K->GolpesRecibidos))
	{
		TiempoCaptura=0;
		bCapturando=false;
		return Mejor && Inicio;
	}
	// La apertura de 1,4 s habilita el inicio. Al recuperarse puede interrumpir con daño.
	if(Inicio && !bCapturando)
	{
		GolpesInicio=K->GolpesRecibidos;
		bCapturando=true;
		AudioJE::Local(Peon,TEXT("Objetos_Colocar"));
	}
	if(!bCapturando) return false;
	TiempoCaptura+=Dt;
	if(TiempoCaptura+KINDA_SMALL_NUMBER>=1.5f)
	{
		bCapturando=false;
		TiempoCaptura=0;
		if(auto* M=AMuestraVendible::CrearVeta(Mejor,Mejor->GetActorLocation(),true))
		{
			AEfectoNiebla::Crear(GetWorld(),Mejor->GetActorLocation(),.7f,.55f,8);
			Mejor->Destroy();
			ObjetivoCaptura.Reset();
			M->Recoger(Peon);
			Cargada=M;
			UE_LOG(LogTemp,Display,TEXT("VETA_CAPTURA %s %d"),*M->Nombre,M->Valor);
		}
	}
	return true;
}

bool ANaveTiendaBlockout::ManejarCarretilla(APawn* Peon,bool Usar,float Dt)
{
	AyudaCarretilla.Reset();
	const APlanetaJE* Aqui=PlanetaActual();
	auto* Carro=Aqui ? Aqui->Carretilla.Get() : Planeta.IsValid() ? Planeta->Carretilla.Get() : nullptr;
	if(!Carro || !Base.IsValid()) return false;
	Carro->Actualizar(Peon,Dt);
	if(Carro->Lleva(Peon))
	{
		AyudaCarretilla=TEXT("[E] Bajar del vagón    ·    [H] Bocina");
		if(Usar) Carro->Bajar();
		return true;
	}
	if(!Cargada.IsValid() && !Carro->Empujando() && Carro->Encima(Peon))
	{
		AyudaCarretilla=Carro->LibreParaViajar()?TEXT("[E] Sentarse"):TEXT("Asiento ocupado");
		if(Usar) Carro->Montar(Cast<ACharacter>(Peon));
		return true;
	}
	if(!Cargada.IsValid() && Base->MundoActual()==ANaveBase::MundoMinas &&
		Planeta->UsarPalanca(Peon,Usar,AyudaCarretilla)) return true;
	if(!Carro->Empujando() && !Carro->Cerca(Peon)) return false;
	auto* K=Peon->FindComponentByClass<UKitFilo>();
	if(!K || K->EstaMuerto()) { Carro->Soltar(); return false; }
	if(!Carro->Empujando() && !Cargada.IsValid() && Carro->EnMango(Peon))
	{
		AyudaCarretilla=TEXT("[E] Agarrar el mango");
		if(Usar && !Carro->Agarrar(Peon)) MostrarAviso(TEXT("Deja espacio junto al mango"),Peon->GetActorLocation(),FColor::Orange);
		return true;
	}
	if(Cargada.IsValid())
	{
		AyudaCarretilla=TEXT("[E] Colocar en el vagón");
		if(Usar)
		{
			if(Carro->Guardar(Cargada.Get())) Cargada.Reset();
			else MostrarAviso(TEXT("Vagón lleno"),Peon->GetActorLocation(),FColor::Orange);
		}
		return true;
	}
	if(Carro->Cantidad() && Carro->EnRampa() && (Carro->Empujando() || !PuedeAbordarEnPlaneta(Peon)))
	{
		AyudaCarretilla=TEXT("[E] Descargar en la nave");
		if(Usar)
		{
			const int32 N=Carro->Descargar(Base.Get());
			Carro->Soltar();
			MostrarAviso(JE_FORMATO("%d a bordo · %d en el vagón", "%d on board · %d in cart",N,Carro->Cantidad()),Peon->GetActorLocation(),FColor::Cyan);
		}
		return true;
	}
	if(Carro->Empujando())
	{
		AyudaCarretilla=Carro->AyudaMarcha();
		if(Usar) Carro->Soltar();
		if(bDuoLocal && Invitado.IsValid() && Invitado->GetPawn() && !Carro->Lleva(Invitado->GetPawn()) &&
			FVector::DistSquared(Carro->GetActorLocation(),Invitado->GetPawn()->GetActorLocation())<FMath::Square(165.) &&
			FVector::DotProduct(Invitado->GetPawn()->GetActorLocation()-Carro->GetActorLocation(),Carro->GetActorForwardVector())>0)
			AyudaCarretilla=TEXT("Pasajero sin boleto en la vía   ·   [S] Retroceder   ·   [E] Soltar");
		return true;
	}
	if(PuedeAbordarEnPlaneta(Peon))
	{
		AyudaCarretilla=TEXT("[E] Subir a la nave");
		return false;
	}
	if(MuestraMasCercana(Peon)) return false;
	AyudaCarretilla=Carro->Cantidad() ? TEXT("[E] Retirar muestra") : TEXT("Sube al vagón para sentarte · Ve al mango para empujar");
	if(Usar && Carro->Cantidad())
	{
		Cargada=Carro->Sacar();
		if(Cargada.IsValid()) Cargada->Recoger(Peon);
	}
	return Carro->Cantidad()>0 || Cargada.IsValid();
}

void ANaveTiendaBlockout::MostrarFila(const FIntVector& Edades,int Plato,int Ronda,int Servidos,float Dt)
{
	const bool Servido=UltimoServidos>=0 && Servidos>UltimoServidos;
	UltimoServidos=Servidos;
	// Mientras uno celebra en la caja, los demás esperan un puesto más atrás.
	const int Hueco=Festeja.IsValid() && Festeja->Festejando()?1:0;
	if(auto* V=Restaurante.IsValid()?Restaurante->Visitas():nullptr)
	{
		const bool Manda=GetNetMode()!=NM_Client;
		const int Atras=V->Festejando()?1:0;
		TArray<int32,TInlineAllocator<3>> Fila;
		for(int I=0;I<3 && Edades[I]>0;++I,Plato=CocinaJE::Siguiente(Plato,Ronda)) Fila.Add(Plato);
		if(Manda) V->Despedir(Fila,Servido);
		for(int I=0;I<Fila.Num();++I)
		{
			auto* C=V->EnCola(Fila[I],Manda);
			Comensales.FindOrAdd(Fila[I])=C;
			CocinaJE::Pidio[Fila[I]]=C?AVisitasJE::Nombre(V->QuienPidio(Fila[I])):nullptr;
			if(!C) continue;
			const float Tramo=FMath::Min(1.f,Edades[I]/float(CocinaJE::EnCaja));
			const float X=FMath::Min(1940.f-175*(I+(I||Edades[I]>=CocinaJE::EnCaja-12?Atras:0)),FMath::Lerp(-2680.f,1940.f,Tramo));
			FVector Meta(X,-225.f*FMath::Clamp((X+2120)/960.f,0.f,1.f),3);
			const FVector Aqui=GetActorTransform().InverseTransformPosition(C->GetActorLocation());
			// Quien viene de una fila guardada aparece en su puesto. Los demás cruzan la puerta por el centro.
			if(FVector::Dist2D(Aqui,Meta)>2000) C->SetActorLocation(PuntoLocal(Meta));
			else if(Aqui.X<-2480 && FMath::Abs(Aqui.Y)>110) Meta=FVector(-2690,0,3);
			C->SeguirPedido(PuntoLocal(Meta),I,Edades[I],IdiomaJE::Ingles()?CocinaJE::Menu[Fila[I]].EN:CocinaJE::Menu[Fila[I]].ES,Dt);
		}
		for(auto It=Comensales.CreateIterator();It;++It) if(!Fila.Contains(It.Key())) { CocinaJE::Pidio[It.Key()]=nullptr; It.RemoveCurrent(); }
		return;
	}
	// Cada receta aparece una vez por ronda. El local reconstruye la misma ruta incluso al entrar tarde.
	TArray<int32,TInlineAllocator<3>> Presentes;
	for(int I=0;I<3 && Edades[I]>0;++I,Plato=CocinaJE::Siguiente(Plato,Ronda))
	{
		Presentes.Add(Plato);
		const auto& R=CocinaJE::Menu[Plato];
		const int Nombre=Plato==2?0:Plato>2?Plato-1:Plato;
		const float Tramo=FMath::Min(1.f,Edades[I]/float(CocinaJE::EnCaja));
		const float X=FMath::Min(1940.f-175*(I+(I||Edades[I]>=CocinaJE::EnCaja-12?Hueco:0)),FMath::Lerp(-2680.f,1940.f,Tramo));
		const float Y=-225.f*FMath::Clamp((X+2120)/960.f,0.f,1.f);
		const FVector Meta=PuntoLocal(FVector(X,Y,3));
		auto& Ref=Comensales.FindOrAdd(Plato);
		if(!Ref.IsValid())
		{
			auto* C=GetWorld()->SpawnActor<AClienteNave>(Meta,GetActorRotation());
			if(!C) continue;
			Ref=C;
			C->Iniciar(this,CocinaJE::Clientes[Nombre],TEXT(""));
			C->Globo->SetWorldSize(17);
			C->Globo->SetCullDistance(1150);
		}
		Ref->SeguirPedido(Meta,I,Edades[I],IdiomaJE::Ingles()?R.EN:R.ES,Dt);
	}
	for(auto It=Comensales.CreateIterator();It;++It)
		if(!Presentes.Contains(It.Key()))
		{
			if(auto* C=It.Value().Get())
			{
				if(Servido && !Hueco && Cocina.IsValid())
				{
					C->Festejar(ACocinaViva::Comida(It.Key()),Cocina->LugarPlato());
					Festeja=C;
				}
				else C->SalirDeCocina();
			}
			It.RemoveCurrent();
		}
}

#include "CocinaIndividual.inl"
#include "Comedor.inl"

void ANaveTiendaBlockout::ServirPlato(AClienteNave* C,int32 Plato)
{
	if(C && Cocina.IsValid()) C->Festejar(ACocinaViva::Comida(FMath::Min(Plato,6)),Cocina->LugarPlato());
}

void ANaveTiendaBlockout::PonerEnMesa(AClienteNave* C,int32 Plato,const FVector& Donde)
{
	if(C) C->PonerEnMesa(ACocinaViva::Comida(FMath::Min(Plato,6)),Donde);
}

bool ANaveTiendaBlockout::HayQuienPida() const
{
	const auto* V=Restaurante.IsValid()?Restaurante->Visitas():nullptr;
	return !V || V->HayListo();
}

void ANaveTiendaBlockout::ActualizarRotulos()
{
	bRotulosEnIngles=IdiomaJE::Ingles();
	CartelVentas->SetText(IdiomaJE::Texto(TEXT("VENTAS")));
	CartelTablero->SetText(IdiomaJE::Texto(TEXT("CONTRATOS")));
	CartelMisiones->SetText(IdiomaJE::Texto(TEXT("MISIONES")));
	CartelComputadora->SetText(IdiomaJE::Texto(TEXT("A LA NAVE")));
	CartelEntrenamiento->SetText(IdiomaJE::Texto(TEXT("ENTRENAMIENTO")));
	CartelBodega->SetText(IdiomaJE::Texto(TEXT("BODEGA")));
	// Cambiar de idioma no debe reemplazar el estado de la tienda por la bienvenida.
	PintarCartelTienda();
	ActualizarPantallaNave();
	ActualizarEtiquetas();
	ActualizarJaulas(0.f);
	ActualizarTablero();
}

void ANaveTiendaBlockout::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if(bRotulosEnIngles!=IdiomaJE::Ingles()) ActualizarRotulos();
	// El contorno de la cabina delineaba cada particula del salto, incluso en el fundido.
	const bool EnTunel=Viaje.IsValid() && Viaje->EnTunel();
	if (Postproceso && EnTunel!=bSinContornoSalto)
	{
		bSinContornoSalto=EnTunel;
		for (auto& B : Postproceso->Settings.WeightedBlendables.Array)
			if (B.Object && B.Object->GetName()==TEXT("MI_Nave_Contorno"))
				B.Weight=EnTunel ? 0.f : 1.f;
	}
	if(PlanetaF9.IsValid()) Forja::Horizonte(this,PlanetaF9.Get(),false);
	if(TransporteF9.IsValid()) Forja::Trafico(TransporteF9.Get(),SondaF9.Get(),GetWorld()->GetTimeSeconds(),false);

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Jugador = PC ? PC->GetPawn() : nullptr;
	if (!Jugador)
	{
		return;
	}

	ActualizarDuo(DeltaSeconds,PC,Jugador);
	if(Restaurante.IsValid()) Restaurante->FijarAbierto(bTiendaAbierta && bClientes && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoPuerto);
	if(bMedirCuadros && !UInterfazJE::HayMenu(this) && DeltaSeconds>0.f)
	{
		MuestraCuadros.Add(DeltaSeconds*1000.f);
		if(MuestraCuadros.Num()==300)
		{
			MuestraCuadros.Sort();
			UE_LOG(LogTemp,Display,TEXT("TIENDA_MS n=300 p50=%.2f p95=%.2f max=%.2f"),MuestraCuadros[149],MuestraCuadros[284],MuestraCuadros.Last());
			MuestraCuadros.Reset();
		}
	}
	EsperaAmbiente-=DeltaSeconds;
	const bool bEnTienda=FVector::DistSquared(GetActorLocation(),Jugador->GetActorLocation()) < FMath::Square(Largo*.67f);
	if (MotasOrbitales && EsperaAmbiente<=0.f && bEnTienda && !UInterfazJE::HayMenu(this))
	{
		const float T=World->GetTimeSeconds();
		const bool bDetalle=FOpcionesJE::Get().PerfilLuz>0;
		EsperaAmbiente=bDetalle?1.f/30.f:.16f;
		if (MotasOrbitales->IsVisible()!=bDetalle) MotasOrbitales->SetVisibility(bDetalle);
		if (bDetalle)
		{
			for(int32 I=0;I<AmbienteBase.Num();++I)
			{
				const float F=T*.63f+I*2.41f;
				AmbienteActual[I].SetLocation(AmbienteBase[I].GetLocation()+FVector(32*FMath::Sin(F),19*FMath::Cos(F*.8f),44*FMath::Sin(.57f*F)));
				AmbienteActual[I].SetScale3D(AmbienteBase[I].GetScale3D()*(.61f+.38f*FMath::Sin(2*F)));
			}
			MotasOrbitales->BatchUpdateInstancesTransforms(0,AmbienteActual,false,true,true);
			for(int32 I=0;I<FollajeBase.Num();++I)
			{
				FTransform Hoja=FollajeBase[I];
				Hoja.AddToTranslation(FVector(3*FMath::Sin(T*1.6f+.7f*I),2*FMath::Cos(T+.6f*I),0));
				Decor[DHojas]->UpdateInstanceTransform(I,Hoja,false,I==FollajeBase.Num()-1,true);
			}
		}
	}
	bJugadorCerca = FVector::Dist2D(Jugador->GetActorLocation(), PosicionTerminal()) < DistanciaTerminal;

	// E llega por Enhanced Input (bPidioUsar) o, de respaldo, por el flanco de la tecla.
	MandoJE::Mirar(PC);
	const bool bEAbajo = MandoJE::Abajo(PC,EKeys::E,EKeys::Gamepad_DPad_Up);
	const bool bUsar = (bEAbajo && !bEAnterior) || bPidioUsar;
	bEAnterior = bEAbajo;
	bPidioUsar = false;
	const auto* KitSocial=Jugador->FindComponentByClass<UKitFilo>();
	const bool EnRueda=KitSocial && KitSocial->EligiendoGesto();
	const bool Libre = !EnRueda && !Terminal.IsValid() && !Viajando() && !UInterfazJE::HayMenu(this);
	#if !UE_BUILD_SHIPPING
	// Perfil desechable: conducir el mismo flujo de interacción que usan E e Y.
	if(FParse::Param(FCommandLine::Get(),TEXT("CocinaSoloQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && Base.IsValid() && Libre)
	{
		static double Proximo=1.5;
		static int Anterior=-1;
		static int Inicio=0;
		static bool Foto=false;
		const double Reloj=World->GetTimeSeconds();
		// Tira de fotos de la cocina: -CocinaFotos desde un lado, con -CamaraJugador desde quien juega.
		if(FParse::Param(FCommandLine::Get(),TEXT("CocinaFotos")) && (FaseSolo || FilaSolo.X>0))
		{
			static double Otra=0;
			static int Num=0;
			static TWeakObjectPtr<ACameraActor> Mirador;
			if(!FParse::Param(FCommandLine::Get(),TEXT("CamaraJugador")))
			{
				if(!Mirador.IsValid()) { Mirador=World->SpawnActor<ACameraActor>(); Mirador->GetCameraComponent()->SetConstraintAspectRatio(false); }
				PC->SetViewTarget(Mirador.Get());
				const FVector A=Jugador->GetActorLocation();
				const FVector L=GetActorTransform().InverseTransformPosition(A);
				if(FParse::Param(FCommandLine::Get(),TEXT("ClientesFotos")))
				{
					// Fila vista desde el mostrador, a la altura de la cara de los clientes.
					const FVector D=GetActorTransform().TransformPosition(FVector(1690,185,172)), M=GetActorTransform().TransformPosition(FVector(1800,-225,112));
					Mirador->SetActorLocationAndRotation(D,(M-D).Rotation());
				}
				else {
				const FVector Mira=GetActorTransform().TransformPosition(L.Y<-960?FVector(1175,L.Y+20,128):L+FVector(60,-60,45));
				const FVector Desde=GetActorTransform().TransformPosition(L.Y<-960?FVector(1085,L.Y+215,205):L+FVector(-210,-250,95));
				Mirador->SetActorLocationAndRotation(Desde,(Mira-Desde).Rotation());
				}
			}
			if(Reloj>Otra && Num<400)
			{
				Otra=Reloj+.28;
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Tira")/FString::Printf(TEXT("T%03d_p%d_f%d.png"),Num++,PlatoSolo,FaseSolo),false,false);
			}
		}
		if(Reloj>Proximo)
		{
			Proximo=Reloj+.55;
			if(Anterior<0)
			{
				if(!bTiendaAbierta) AbrirCerrarTienda();
				Inicio=Creditos;
				UE_LOG(LogTemp,Display,TEXT("SOLO_INICIO fase=%d servidos=%d saldo=%d stock=%d"),FaseSolo,ServidosSolo,Creditos,Base->NumGuardadas());
				if(!ServidosSolo && !FaseSolo && !Base->NumGuardadas())
				{
					for(int I=0;I<6;++I)
					{
						auto* M=World->SpawnActor<AMuestraVendible>();
						if(!M) continue;
						M->Configurar(I%3==0?TEXT("Hongo brillante"):I%3==1?TEXT("Huevo de bicho"):TEXT("Brasa de fundidor"),
							I%3==0?35:I%3==1?95:55,MallaCubo.Get(),nullptr,FVector(.32,.32,.4),true);
						Base->Guardar(M);
					}
				}
				Jugador->TeleportTo(PuntoLocal(FVector(585,-847,100)),FRotator(0,-90,0));
				PC->SetControlRotation(FRotator(-10,-90,0));
				Anterior=100;
			}
			else if(Anterior==100)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EntradaSolo.png"),true,false);
				FHitResult Hit;
				const bool Bloqueo=World->SweepSingleByChannel(Hit,PuntoLocal(FVector(585,-965,104)),PuntoLocal(FVector(585,-2420,104)),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(43,90));
				UE_LOG(LogTemp,Display,TEXT("SOLO_ACCESO bloqueo=%d actor=%s"),Bloqueo,*GetNameSafe(Hit.GetActor()));
				Anterior=101;
			}
			else if(ServidosSolo>=6 || (FaseSolo==4 && FParse::Param(FCommandLine::Get(),TEXT("PararFogon"))))
			{
				UE_LOG(LogTemp,Display,TEXT("SOLO_FIN fase=%d servidos=%d saldo=%d venta=%d stock=%d"),FaseSolo,ServidosSolo,Creditos,Creditos-Inicio,Base->NumGuardadas());
				GEngine->Exec(World,TEXT("quit"));
			}
			else if(Anterior!=FaseSolo)
			{
				const FVector ObjetivoQA=FaseSolo==3?PosicionVentas()+FVector(0,0,100):PuestoPuerto(PlatoSolo<4?2:FaseSolo?3:1);
				// Entre pasos de la misma estación nadie se teletransporta: así se ve el gesto completo.
				if(FVector::Dist2D(Jugador->GetActorLocation(),ObjetivoQA)>190) Jugador->TeleportTo(ObjetivoQA+FVector(-125,0,0),FRotator::ZeroRotator);
				PC->SetControlRotation(FRotator(-12,FaseSolo==3?-110:0,0));
				Anterior=FaseSolo;
			}
			else if(FaseSolo!=2 && FaseSolo!=5 && FilaSolo.X>=(FaseSolo==3?CocinaJE::EnCaja:15))
			{
				if(FaseSolo==4 && !Foto)
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EstufaSolo.png"),true,false);
					Foto=true;
				}
				if(FaseSolo==3 && FParse::Param(FCommandLine::Get(),TEXT("PropinasQA")))
				{
					constexpr int Demoras[]={0,450,750,1200,449,1199};
					FilaSolo.X=CocinaJE::EnCaja+Demoras[ServidosSolo%6];
				}
				if(FaseSolo==3 && ServidosSolo==0) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FilaSolo.png"),true,false);
				UE_LOG(LogTemp,Display,TEXT("SOLO_USAR plato=%d fase=%d ayuda=%s"),PlatoSolo,FaseSolo,*AyudaCarretilla);
				bPidioUsar=true;
			}
		}
		if(Reloj>100) GEngine->Exec(World,TEXT("quit"));
	}
#endif
#if !UE_BUILD_SHIPPING
	// Juega la cocina como una persona: camina con el control del personaje y pulsa la tecla E de verdad.
	if(FParse::Param(FCommandLine::Get(),TEXT("CocinaTeclasQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")) && Base.IsValid() && World->GetTimeSeconds()>2)
	{
		static double Suelta=0,Proxima=0,Parado=0;
		static int Fotos=0;
		static FString Ultima;
		const double T=World->GetTimeSeconds();
		auto Tecla=[&](EInputEvent Ev)
		{
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::E,Ev,Ev==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
		};
		if(Suelta>0 && T>Suelta) { Tecla(IE_Released); Suelta=0; }
		const FVector L=GetActorTransform().InverseTransformPosition(Jugador->GetActorLocation());
		const bool Caja=FaseSolo==3;
		const FVector Fin=GetActorTransform().InverseTransformPosition(Caja?PosicionVentas():PuestoPuerto(PlatoSolo<4?2:FaseSolo?3:1)+FVector(-125,0,0));
		const bool DentroCocina=L.Y<-960;
		FVector Meta=Fin;
		if(Caja==DentroCocina)
		{
			// Alinearse con la puerta antes de cruzarla.
			const bool Alineado=FMath::Abs(L.X-585)<45;
			Meta=FVector(585,Alineado?(DentroCocina?-820.:-1120.):(DentroCocina?-1120.:-820.),0);
		}
		else if(DentroCocina && L.Y>-1500 && L.X<760) Meta=FVector(585,-1560,0);
		const FVector Falta=(Meta-L)*FVector(1,1,0);
		const bool Llego=Caja!=DentroCocina && Falta.Size()<(Caja?110:45);
		if(!Llego)
		{
			Jugador->AddMovementInput(GetActorTransform().TransformVectorNoScale(Falta.GetSafeNormal()));
			Parado=Jugador->GetVelocity().Size2D()<20?Parado+DeltaSeconds:0;
		}
		else Parado=0;
		if(AyudaCarretilla!=Ultima)
		{
			Ultima=AyudaCarretilla;
			UE_LOG(LogTemp,Display,TEXT("TECLAS_AVISO t=%.1f abierta=%d plato=%d fase=%d local=%s aviso=%s"),T,bTiendaAbierta,PlatoSolo,FaseSolo,*L.ToCompactString(),*Ultima);
			if(!Ultima.IsEmpty() && Fotos<9) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Teclas%d.png"),Fotos++),true,false);
		}
		if(Llego && T>Proxima && Suelta==0 && AyudaCarretilla.Contains(TEXT("[E]"))) { Tecla(IE_Pressed); Suelta=T+.1; Proxima=T+.7; }
		const bool Listo=ServidosSolo>=5;
		if(Listo || Parado>6 || T>150)
		{
			UE_LOG(LogTemp,Display,TEXT("TECLAS_FIN ok=%d servidos=%d saldo=%d morral=%d,%d,%d local=%s"),Listo,ServidosSolo,Creditos,Morral.X,Morral.Y,Morral.Z,*L.ToCompactString());
			GEngine->Exec(World,TEXT("quit"));
		}
	}
#endif
	if(Libre && Planeta.IsValid() && PC->WasInputKeyJustPressed(EKeys::F6))
	{
		Planeta->FijarPacifico(!Planeta->Pacifico());
		ResumenCiclo=Planeta->Pacifico()?TEXT("Modo pacífico activado"):TEXT("Modo pacífico desactivado");
		HastaResumen=World->GetTimeSeconds()+3;
	}
	if(Planeta.IsValid() && !Planeta->AvisoArsenal.IsEmpty())
	{
		ResumenCiclo=MoveTemp(Planeta->AvisoArsenal);
		HastaResumen=World->GetTimeSeconds()+5;
	}
	bool Carro=ManejarCarretilla(Jugador,Libre && bUsar,DeltaSeconds);
	if(EnRueda) AyudaCarretilla.Reset();
#if !UE_BUILD_SHIPPING
	// -MedirPlataforma: tiempo medio por cuadro cada cinco segundos, con los autos estacionados que hay.
	static const bool bMide=FParse::Param(FCommandLine::Get(),TEXT("MedirPlataforma"));
	if(bMide)
	{
		static double Suma=0,Peor=0;
		static int32 N=0;
		const double Ms=FApp::GetDeltaTime()*1000;
		Suma+=Ms; Peor=FMath::Max(Peor,Ms); ++N;
		if(Suma>5000)
		{
			const auto* V=Restaurante.IsValid()?Restaurante->Visitas():nullptr;
			UE_LOG(LogTemp,Display,TEXT("PLATAFORMA_MS media=%.2f peor=%.1f visitas=%d"),Suma/N,Peor,V?V->Estado().Num():0);
			Suma=Peor=0; N=0;
		}
	}
#endif
	const bool bEnPlataforma=Restaurante.IsValid() && Restaurante->Visitas() && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoPuerto;
	if(bEnPlataforma && !UInterfazJE::HayMenu(this)) Restaurante->Visitas()->Actualizar(DeltaSeconds,true,bTiendaAbierta && bClientes);
	if(RotuloMotor.IsValid() && (bEnTienda || bEnPlataforma) && !UInterfazJE::HayMenu(this))
	{
		// Desde el estacionamiento se ve entrar a la gente, pero la paciencia solo corre con alguien en la tienda.
		const int32 Antes=FilaSolo.X;
		CocinaJE::Avanzar(FilaSolo,FraccionFila,DeltaSeconds,bTiendaAbierta && bClientes,HayQuienPida());
#if !UE_BUILD_SHIPPING
		// -VisitasQA -UserDir=<perfil de prueba>: abre, atiende sola la caja y sigue a cada visita hasta que despega.
		static const bool bQA=FParse::Param(FCommandLine::Get(),TEXT("VisitasQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
		if(bQA)
		{
			static float Atiende=0,Lento=0,Rapido=1,Limite=170;
			static int32 Lleno=0;
			static bool bListo=false;
			if(!bListo)
			{
				bListo=true;
				FParse::Value(FCommandLine::Get(),TEXT("Rapido="),Rapido);
				FParse::Value(FCommandLine::Get(),TEXT("Limite="),Limite);
				UGameplayStatics::SetGlobalTimeDilation(this,Rapido);
				if(!bTiendaAbierta) AbrirCerrarTienda();
			}
			auto* VQ=Restaurante->Visitas();
			Lleno=FMath::Max(Lleno,VQ->Estado().Num());
			Atiende=FilaSolo.X>=CocinaJE::EnCaja?Atiende+DeltaSeconds:0;
			static float Ventanilla=0;
			Ventanilla=Restaurante->EsperaPedido()?Ventanilla+DeltaSeconds:0;
			if(Ventanilla>4) { Ventanilla=0; Restaurante->Entregar(); }
			if(Atiende>3)
			{
				Atiende=0;
				++ServidosSolo;
				PlatoSolo=CocinaJE::Siguiente(PlatoSolo,Ciclo);
				CocinaJE::Despachar(FilaSolo);
			}
			for(const auto& C:Clientes) if(C.IsValid() && C->EsperandoCobro()) { Cobrar(); break; }
			static int32 EnAire=0;
			EnAire+=VQ->MedirPies();
			// -SeguirVisita=<id> (0: el autoservicio) -Lado=<grados> -Lejos=<cm>: cámara al hombro y una foto cada segundo y medio.
			static int32 Sigue=-1;
			static float Foto=0,Lado=-35,Lejos=330;
			static TWeakObjectPtr<ACameraActor> Ojo;
			if(FParse::Value(FCommandLine::Get(),TEXT("SeguirVisita="),Sigue))
			{
				FParse::Value(FCommandLine::Get(),TEXT("Lado="),Lado);
				FParse::Value(FCommandLine::Get(),TEXT("Lejos="),Lejos);
				int32 Fase=99;
				// -SeguirVisita=Rosa: la primera visita con ese nombre.
				static FString Nombre;
				if(Nombre.IsEmpty()) FParse::Value(FCommandLine::Get(),TEXT("SeguirVisita="),Nombre);
				if(!Nombre.IsNumeric()) { Sigue=-1; for(int32 I=1;I<60;++I) if(auto* X=VQ->Ver(I,Fase)) if(X->NombreEspecie==Nombre) { Sigue=I; break; } }
				if(!Ojo.IsValid()) { Ojo=World->SpawnActor<ACameraActor>(); Ojo->GetCameraComponent()->SetConstraintAspectRatio(false); PC->SetViewTarget(Ojo.Get()); }
				if(auto* C=Sigue>0?VQ->Ver(Sigue,Fase):Sigue==0?Restaurante->Primero():nullptr)
				{
					const bool Auto=C->GetAttachParentActor()!=nullptr;
					const FVector M=C->GetActorLocation()+FVector(0,0,95);
					const FVector D=M+FRotator(Auto?-14:-8,C->GetActorRotation().Yaw+180+Lado,0).Vector()*-Lejos*(Auto?1.6f:1.f)*-1.f;
					Ojo->SetActorLocationAndRotation(FMath::VInterpTo(Ojo->GetActorLocation(),D,DeltaSeconds,Auto?30:4),(M-Ojo->GetActorLocation()).Rotation());
					Foto+=DeltaSeconds;
					static float Cada=1.5f; FParse::Value(FCommandLine::Get(),TEXT("Cada="),Cada); if(Foto>Cada) { Foto=0; static int32 N=0; FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Tira")/FString::Printf(TEXT("V%03d_f%d.png"),N++,Fase),false,false); }
				}
			}
			if(VQ->Terminadas>=9 || World->GetTimeSeconds()>Limite)
			{
				UE_LOG(LogTemp,Display,TEXT("VISITAS_QA_FIN ok=%d aire=%d pies=%d terminadas=%d servidos=%d lleno=%d hora=%.1f"),VQ->Terminadas>=9 && !EnAire && VQ->PiesMedidos,EnAire,VQ->PiesMedidos,VQ->Terminadas,ServidosSolo,Lleno,World->GetTimeSeconds());
				GEngine->Exec(World,TEXT("quit"));
			}
		}
#endif
		if(!bEnTienda) FilaSolo.X=FMath::Min(FilaSolo.X,FMath::Max(Antes,CocinaJE::EnCaja));
		MostrarFila(FilaSolo,PlatoSolo,Ciclo,ServidosSolo,DeltaSeconds);
	}
	ActualizarMorral(Jugador);
	if(Libre && !Carro && RotuloMotor.IsValid())
		Carro=AtenderPedido(Jugador,bUsar,MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right));
	if(Libre && !Carro && Planeta.IsValid() && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoMinas)
		Carro=Planeta->UsarVagon(Jugador,bUsar,AyudaCarretilla,Cargada);
	if(Libre && !Carro && Saldo.IsValid() && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoSaldo)
	{
		const int32 Antes=Creditos;
		Carro=Saldo->Usar(Jugador,bUsar,AyudaCarretilla,Cargada,0,Creditos);
		if(Antes!=Creditos) GuardarEconomia();
	}
	if(Libre && !Carro && Cargada.IsValid() && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoPuerto
		&& FVector::Dist2D(Jugador->GetActorLocation(),PosicionVentas())<DistanciaVender)
	{
		if(const auto* F=BotinNahra::Buscar(Cargada->Nombre))
		{
			Carro=true;
			const auto* E=Jugador->FindComponentByClass<UComponenteEquipoJE>();
			const bool Conservar=F->Equipable() && E && !(E->ColeccionVeta & (1<<F->Id));
			const int32 Falta=MetaCiclo()-VentasCiclo-Cargada->Valor;
			AyudaCarretilla=JE_FORMATO("[E] Vender %s · %d cr", "[E] Sell %s · %d cr",*IdiomaJE::Tr(F->Nombre),Cargada->Valor);
			// La patrulla liquida su cuota por aportes individuales.
			if(GetNetMode()==NM_Standalone && !FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
				AyudaCarretilla+=Falta>0 ? JE_FORMATO(" · Faltarían %d cr"," · %d cr short",Falta)
					: (IdiomaJE::Ingles()?TEXT(" · Covers quota"):TEXT(" · Cubre la cuota"));
			if(Conservar)
			{
				const auto* Pieza=UComponenteEquipoJE::PiezaVeta(F->Id);
				const FString Efecto=IdiomaJE::Tr(Pieza?Pieza->Descripcion.ToString():FString(F->Efecto));
				AyudaCarretilla+=JE_FORMATO("\n[Y] Conservar · %s","\n[Y] Keep · %s",*Efecto);
			}
			else if(F->Equipable()) AyudaCarretilla+=IdiomaJE::Ingles()?TEXT("\nAlready in arsenal"):TEXT("\nYa en el arsenal");
			if(Conservar && MandoJE::Pulso(PC,EKeys::Y,EKeys::Gamepad_DPad_Right))
			{
				if(ConservarNahra(Jugador)) AyudaCarretilla.Reset();
			}
			else if(bUsar && HasAuthority()) { Vender(Jugador);AyudaCarretilla.Reset(); }
		}
	}
	// La salida debe consumir E antes de que Interactuar suelte el botín.
	if(Libre && !Carro && Cargada.IsValid() && Planeta.IsValid() && Base.IsValid() && Base->MundoActual()==ANaveBase::MundoMinas)
	{
		Carro=Planeta->SalidaSima(Jugador,bUsar,AyudaCarretilla) || Planeta->UsarElevador(Jugador,bUsar,AyudaCarretilla);
		// Una segunda pulsación durante el viaje no debe soltar la carga.
		if(!Carro)
		{
			const FString Estado=Planeta->EstadoElevador(Jugador);
			if(!Estado.IsEmpty()) { AyudaCarretilla=Estado; Carro=true; }
		}
	}
	if(Libre && !Carro && !Cargada.IsValid() && Planeta.IsValid() && Base.IsValid())
	{
		FString Premio;
		if(Base->MundoActual()==ANaveBase::MundoMinas &&
			(Planeta->UsarHistoria(Jugador,bUsar,AyudaCarretilla,Premio,Creditos) || Planeta->UsarTaladro(Jugador,bUsar,AyudaCarretilla) || Planeta->UsarElevador(Jugador,bUsar,AyudaCarretilla) || Planeta->UsarCofre(Jugador,bUsar,AyudaCarretilla,Premio,Creditos)))
		{
			Carro=true;
			if(!Premio.IsEmpty())
			{
				ResumenCiclo=Premio;
				HastaResumen=World->GetTimeSeconds()+(Premio.Contains(TEXT("\n"))?10:4);
				GuardarEconomia();
			}
		}
		else if(CercaDe(Jugador,Base->GetActorTransform().TransformPosition(FVector(-430,310,96)),184))
		{
			if(auto* EquipoVeta=Jugador->FindComponentByClass<UComponenteEquipoJE>())
			{
				AyudaCarretilla=EquipoVeta->AlternarArmadura(bUsar);
				Carro=!AyudaCarretilla.IsEmpty();
			}
		}
		else if(CercaDe(Jugador,Base->GetActorTransform().TransformPosition(FVector(-20,369,96)),145))
		{
			if(auto* EquipoVeta=Jugador->FindComponentByClass<UComponenteEquipoJE>())
			{
				AyudaCarretilla=EquipoVeta->AlternarEspada(bUsar);
				Carro=!AyudaCarretilla.IsEmpty();
			}
		}
	}
	const bool Captura = ActualizarCaptura(Jugador, !Carro && Libre && bEAbajo, !Carro && Libre && bUsar, DeltaSeconds);
	if (bUsar && Libre && !Captura && !Carro)
	{
		Interactuar(PC, Jugador);
	}
	else if (Libre && !Captura && !Carro && Base.IsValid() && KitSocial && !KitSocial->EstaMuerto() && !KitSocial->ControlBloqueado())
	{
		// Quien sube la rampa hasta el portón entra andando, sin buscar la tecla.
		const FVector Lugar = Jugador->GetActorLocation();
		const APlanetaJE* Aqui = PlanetaActual();
		const bool EnPlaneta = Aqui && Aqui->Nave() && Aqui->Nave()->EnPorton(Lugar);
		const bool EnMuelle = Restaurante.IsValid() && Restaurante->NaveDelMuelle() && Restaurante->NaveDelMuelle()->EnPorton(Lugar);
		if (EnPlaneta) SalirANavePlaneta(PC, Jugador, false);
		else if (EnMuelle) Viajar(PC, Jugador, true);
	}

	// G suelta lo que cargas.
	const bool bGAbajo = MandoJE::Abajo(PC,EKeys::G,EKeys::Gamepad_DPad_Down);
	if (bGAbajo && !bGAnterior && Cargada.IsValid() && !Terminal.IsValid() && !UInterfazJE::HayMenu(this))
	{
		const FVector Frente = Jugador->GetActorLocation() + Jugador->GetActorForwardVector() * 90.f + FVector(0.f, 0.f, 20.f);
		if (Cargada->Soltar(Frente)) Cargada = nullptr;
		else MostrarAviso(TEXT("Necesitas más espacio"), Frente, FColor(255,183,90));
	}
	bGAnterior = bGAbajo;

	AnimarHoja(DeltaSeconds);
	ActualizarPuertaTienda(DeltaSeconds);
	ActualizarClientes(DeltaSeconds);
	if (bGuardarEconomia && (HastaInventario-=DeltaSeconds)<=0.f)
	{
		HastaInventario=3.f;
		if (InventarioSeguro()!=UltimoInventario) GuardarEconomia();
	}
	if (bEnsayoMercado && PrimeroEnFila())
	{
		Cobrar();
		Cargada=GetWorld()->SpawnActor<AMuestraVendible>();
		if(!Cargada.IsValid()) return;
		Cargada->Configurar(TEXT("Chatarra"),45,MallaCubo.Get(),nullptr,FVector(.32));
		PonerEnExhibidor(1);
		Cargada=GetWorld()->SpawnActor<AMuestraVendible>();
		if(!Cargada.IsValid()) return;
		Cargada->Configurar(TEXT("Hongo brillante"),35,MallaCubo.Get(),nullptr,FVector(.32),true);
		Cargada->Recoger(Jugador);
		GuardarEconomia();
		UE_LOG(LogTemp,Display,TEXT("MERCADO_VENTA saldo=%d ventas=%d"),Creditos,VentasCiclo);
		GEngine->Exec(GetWorld(),TEXT("quit"));
		return;
	}
	ActualizarJaulas(DeltaSeconds);
	ActualizarCartel(PC, Jugador, DeltaSeconds);
	ActualizarPantallaNave();
}

FVector ANaveTiendaBlockout::PosicionVentas() const
{
	// Lado de clientes del mostrador de ventas (el mostrador esta en X = Largo/2 - 250).
	return GetActorTransform().TransformPosition(FVector(Largo * 0.5f - 250.f, 0.f, 0.f));
}

AMuestraVendible* ANaveTiendaBlockout::MuestraMasCercana(const APawn* Jugador) const
{
	AMuestraVendible* Mejor = nullptr;
	float MejorDist = DistanciaRecoger * 1.5f;
	for (TActorIterator<AMuestraVendible> It(GetWorld()); It; ++It)
	{
		if (It->EstaCargada() || It->bEnJaula)
		{
			continue;
		}
		const float D = FVector::Dist(Jugador->GetActorLocation(), It->GetActorLocation());
		if (D >= DistanciaRecoger) continue;
		const FVector Hacia = (It->GetActorLocation()-Jugador->GetActorLocation()).GetSafeNormal2D();
		const float Puntaje = D * (1.f-0.25f*FVector::DotProduct(Hacia,Jugador->GetActorForwardVector()));
		if (Puntaje < MejorDist)
		{
			FCollisionQueryParams Q(SCENE_QUERY_STAT(VerMuestra),false,Jugador);
			Q.AddIgnoredActor(*It);
			if (GetWorld()->LineTraceTestByChannel(Jugador->GetActorLocation()+FVector(0,0,35),It->GetActorLocation(),ECC_Visibility,Q)) continue;
			MejorDist = Puntaje;
			Mejor = *It;
		}
	}
	return Mejor;
}

void ANaveTiendaBlockout::Interactuar(APlayerController* PC, APawn* Jugador)
{
	const bool bCercaVentas = FVector::Dist2D(Jugador->GetActorLocation(), PosicionVentas()) < DistanciaVender;

	// Ir y volver entre la tienda y la nave.
	if (PuedeAbordarEnTienda(Jugador))
	{
		Viajar(PC, Jugador, true);
		return;
	}
	if (Base.IsValid() && CercaDe(Jugador, Base->PosicionEscotilla()))
	{
		// La escotilla da al mundo donde esta la nave: la tienda o un planeta.
		if (PlanetaActual())
		{
			SalirANavePlaneta(PC, Jugador, true);
		}
		else
		{
			Viajar(PC, Jugador, false);
		}
		return;
	}
	if (PuedeAbordarEnPlaneta(Jugador))
	{
		SalirANavePlaneta(PC, Jugador, false);
		return;
	}
	if (Base.IsValid() && CercaDe(Jugador, Base->PosicionConsolaCentral(), 200.f))
	{
		// La consola del centro abre la terminal en la pestana de rumbo.
		AbrirTerminal(PC, true);
		return;
	}
	// Sala de entrenamiento: entrar, salir y el gong que trae monstruos nuevos.
	if (Sala.IsValid() && CercaDe(Jugador, PosicionPuertaEntrenamiento()))
	{
		ViajarSala(PC, Jugador, true);
		return;
	}
	if (Sala.IsValid() && CercaDe(Jugador, Sala->PosicionSalida()))
	{
		ViajarSala(PC, Jugador, false);
		return;
	}
	if (Sala.IsValid() && CercaDe(Jugador, Sala->PosicionGong(), 220.f))
	{
		Sala->ReiniciarMonstruos();
		MostrarAviso(TEXT("¡GONG! Monstruos nuevos"), Sala->PosicionGong() + FVector(0.f, 0.f, 250.f), FColor(255, 215, 120));
		return;
	}
	// Abrir o cerrar la tienda (desde adentro o desde afuera de la puerta).
	if (CercaDePuertaTienda(Jugador))
	{
		AbrirCerrarTienda();
		return;
	}
	// Casillero de la nave: lo tuyo, no para vender.
	if (Base.IsValid() && CercaDe(Jugador, Base->PosicionCasillero(), 230.f))
	{
		if (Cargada.IsValid())
		{
			if (Base->Guardar(Cargada.Get()))
			{
				Cargada = nullptr;
			}
		}
		else if (AMuestraVendible* M = Base->SacarUltima())
		{
			M->Recoger(Jugador);
			Cargada = M;
		}
		else if (AMuestraVendible* Suelta = SacarDelMorral())
		{
			Suelta->Recoger(Jugador);
			Cargada = Suelta;
		}
		return;
	}

	if (bCercaVentas && PrimeroEnFila())
	{
		Cobrar();
	}
	else if (Cargada.IsValid() && bCercaVentas && EsDelContrato(Cargada.Get()))
	{
		Vender(Jugador);
	}
	else if (JaulaCercana(Jugador) != INDEX_NONE)
	{
		const int32 J = JaulaCercana(Jugador);
		if (Cargada.IsValid())
		{
			GuardarEnJaula(J);
		}
		else
		{
			SacarDeJaula(J, Jugador);
		}
	}
	else if (bJugadorCerca && !Cargada.IsValid())
	{
		AbrirTerminal(PC);
	}
	else if (!Cargada.IsValid() && CercaDelTablero(Jugador))
	{
		const int32 Hoja = HojaApuntada(PC, Jugador);
		if (Hoja != INDEX_NONE && ContratoActivo == INDEX_NONE && HojaVolando == INDEX_NONE)
		{
			AceptarContrato(Hoja, PC);
		}
	}
	else if (ExhibidorCercano(Jugador) != INDEX_NONE)
	{
		const int32 Ex = ExhibidorCercano(Jugador);
		if (Cargada.IsValid())
		{
			PonerEnExhibidor(Ex);
		}
		else
		{
			QuitarDeExhibidor(Ex, Jugador);
		}
	}
	else if (!Cargada.IsValid())
	{
		if (AMuestraVendible* Muestra = MuestraMasCercana(Jugador))
		{
			Muestra->Recoger(Jugador);
			Cargada = Muestra;
		}
	}
	else if(Cargada->Soltar(Jugador->GetActorLocation()+Jugador->GetActorForwardVector()*90.f+FVector(0,0,20)))
		Cargada.Reset();
	else MostrarAviso(TEXT("Necesitas más espacio"),Jugador->GetActorLocation(),FColor::Orange);
}

bool ANaveTiendaBlockout::EsDelContrato(const AMuestraVendible* Muestra) const
{
	return Muestra && Contratos.IsValidIndex(ContratoActivo) && Contratos[ContratoActivo].Muestra == Muestra->Nombre;
}

bool ANaveTiendaBlockout::ConservarNahra(APawn* Jugador)
{
	if(!HasAuthority() || !Jugador || !Cargada.IsValid() || Cargada->GetAttachParentActor()!=Jugador ||
		!Base.IsValid() || Base->MundoActual()!=ANaveBase::MundoPuerto) return false;
	const auto* F=BotinNahra::Buscar(Cargada->Nombre);
	auto* E=Jugador->FindComponentByClass<UComponenteEquipoJE>();
	if(!F || !F->Equipable() || !E || !E->ObtenerVeta(F->Id)) return false;
	auto* M=Cargada.Get();
	Cargada.Reset();
	M->Destroy();
	GuardarEconomia();
	ResumenCiclo=JE_FORMATO("Biológica · %s\n%s", "Biological · %s\n%s",*IdiomaJE::Tr(F->Nombre),*IdiomaJE::Tr(F->Efecto));
	HastaResumen=GetWorld()->GetTimeSeconds()+5;
	AudioJE::Local(Jugador,TEXT("Objetos_Tomar"));
	return true;
}

void ANaveTiendaBlockout::Vender(APawn* Jugador)
{
	AMuestraVendible* Muestra = Cargada.Get();
	if (!Muestra)
	{
		return;
	}
	int32 Pago = Muestra->Valor;
	FString Texto = FString::Printf(TEXT("+%d cr"), Pago);

	// Si la muestra es la que pide el contrato activo, cuenta para el contrato.
	if (Contratos.IsValidIndex(ContratoActivo))
	{
		FContratoNave& C = Contratos[ContratoActivo];
		if (C.Muestra == Muestra->Nombre)
		{
			++C.Entregadas;
			if (C.Entregadas >= C.Cantidad)
			{
				AudioJE::Local(Jugador,TEXT("Mercado_Cumplido"));
				C.bCumplido = true;
				Pago += C.Bono;
				Texto = JE_FORMATO("Contrato cumplido!  +%d cr", "Contract complete!  +%d cr", Pago);
				ContratoActivo = INDEX_NONE;
			}
			else
			{
				Texto = FString::Printf(TEXT("+%d cr   (%d/%d)"), Pago, C.Entregadas, C.Cantidad);
			}
		}
	}

	AudioJE::Local(UGameplayStatics::GetPlayerPawn(this,0),TEXT("Mercado_Venta"));
	Creditos += Pago;
	Cargada = nullptr;
	Muestra->Destroy();
	RegistrarVenta(Pago);

	MostrarGanancia(Texto);
	ActualizarTablero();
}

void ANaveTiendaBlockout::MostrarGanancia(const FString& Texto)
{
	CartelGanancia->SetTextRenderColor(FColor(255, 215, 90));
	CartelGanancia->SetText(IdiomaJE::Texto(Texto));
	InicioGanancia = PosicionVentas() + FVector(0.f, 0.f, 170.f);
	CartelGanancia->SetWorldLocation(InicioGanancia);
	CartelGanancia->SetVisibility(true);
	TiempoGanancia = 1.6f;
}

FVector ANaveTiendaBlockout::PosicionTablero() const
{
	// Frente al tablero, en la pared izquierda.
	return GetActorTransform().TransformPosition(FVector(0.f, -Ancho * 0.5f + GrosorParedes + 150.f, 0.f));
}

bool ANaveTiendaBlockout::CercaDelTablero(const APawn* Jugador) const
{
	return FVector::Dist2D(Jugador->GetActorLocation(), PosicionTablero()) < 320.f;
}

void ANaveTiendaBlockout::CrearContratos()
{
	Contratos.Reset();
	ContratoActivo = INDEX_NONE;
	// El tablero empieza vacio: los encargos los traen los clientes al empleado de misiones.
	for (int32 i = 0; i < NumHojas; ++i)
	{
		FContratoNave C;
		C.bCumplido = true;
		Contratos.Add(C);
	}

	ColocarHojas();
	ActualizarTablero();
}

void ANaveTiendaBlockout::ColocarHojas()
{
	// Hojas pegadas a la cara del tablero (pared izquierda), mirando hacia el centro (+Y).
	const float YT = -Ancho * 0.5f + GrosorParedes + 10.f;
	for (int32 i = 0; i < Hojas.Num(); ++i)
	{
		const float X = (i - (Hojas.Num() - 1) * 0.5f) * 160.f;
		// Papel y texto comparten el mismo giro: se ladean sobre la pared, sin que una orilla se hunda en ella ni tape las letras.
		const FQuat Frente = FRotator(0.f, 90.f, i % 2 ? 2.f : -1.5f).Quaternion();
		const FVector Donde(X, YT + 36.f, 225.f);
		Hojas[i]->SetRelativeLocation(Donde);
		Hojas[i]->SetRelativeRotation(Frente * FRotator(0.f, -90.f, 0.f).Quaternion());
		Hojas[i]->SetRelativeScale3D(FVector(1.30f, 0.02f, 1.60f));
		TextosHojas[i]->SetRelativeLocation(Donde + FVector(0.f, 2.f, 0.f));
		TextosHojas[i]->SetRelativeRotation(Frente);
		TextosHojas[i]->SetRelativeScale3D(FVector(1.f));
		Hojas[i]->SetVisibility(bDecoracion);
		TextosHojas[i]->SetVisibility(bDecoracion);
	}
}

int32 ANaveTiendaBlockout::HojaApuntada(APlayerController* PC, const APawn* Jugador) const
{
	if (!CercaDelTablero(Jugador) || !PC->PlayerCameraManager)
	{
		return INDEX_NONE;
	}
	// La hoja mas cerca de la linea de la camara (a donde miras).
	const FVector Ojo = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Dir = PC->PlayerCameraManager->GetCameraRotation().Vector();
	int32 Mejor = INDEX_NONE;
	float MejorDist = 1e9f;
	for (int32 i = 0; i < Contratos.Num() && i < Hojas.Num(); ++i)
	{
		if (!Hojas[i]->IsVisible() || i == HojaVolando)
		{
			continue;
		}
		const FVector P = Hojas[i]->GetComponentLocation();
		const float D = FMath::PointDistToLine(P, Dir, Ojo);
		if (D < MejorDist)
		{
			MejorDist = D;
			Mejor = i;
		}
	}
	return Mejor;
}

FString ANaveTiendaBlockout::DescribirContrato(int32 Indice) const
{
	const FContratoNave& C = Contratos[Indice];
	FString Estado;
	if (C.bCumplido)
	{
		return JE_FORMATO("#%d  (sin encargo)", "#%d  (no order)", Indice + 1);
	}
	else if (Indice == ContratoActivo)
	{
		Estado = JE_FORMATO("ACTIVO %d/%d", "ACTIVE %d/%d", C.Entregadas, C.Cantidad);
	}
	else
	{
		Estado = IdiomaJE::Tr(TEXT("libre"));
	}
	return JE_FORMATO("#%d  %d x %s   bono %d cr   (de %s)   [%s]", "#%d  %d x %s   bonus %d cr   (from %s)   [%s]", Indice + 1, C.Cantidad, *IdiomaJE::Tr(C.Muestra), C.Bono, *C.Cliente, *Estado);
}

bool ANaveTiendaBlockout::AceptarContrato(int32 Indice, APlayerController* QuienToma)
{
	if (ContratoActivo != INDEX_NONE)
	{
		return false;
	}
	if (Indice == INDEX_NONE)
	{
		Indice = Contratos.IndexOfByPredicate([](const FContratoNave& C) { return !C.bCumplido; });
	}
	if (!Contratos.IsValidIndex(Indice) || Contratos[Indice].bCumplido)
	{
		return false;
	}
	AudioJE::Local(UGameplayStatics::GetPlayerPawn(this,0),TEXT("Mercado_Contrato"));
	ContratoActivo = Indice;
	GuardarEconomia();

	// Si lo tomaste del tablero, la hoja se despega y vuela hacia tu camara.
	if (QuienToma && QuienToma->PlayerCameraManager && Hojas.IsValidIndex(Indice))
	{
		HojaVolando = Indice;
		TiempoVuelo = 0.f;
		InicioVuelo = Hojas[Indice]->GetComponentLocation();
		InicioVueloTexto = TextosHojas[Indice]->GetComponentLocation();
		CamaraVuelo = QuienToma;
	}
	else
	{
		ActualizarTablero();
	}
	return true;
}

void ANaveTiendaBlockout::ActualizarTablero()
{
	for (int32 i = 0; i < Hojas.Num(); ++i)
	{
		const bool bEnTablero = Contratos.IsValidIndex(i) && !Contratos[i].bCumplido && i != ContratoActivo;
		if (i == HojaVolando)
		{
			continue;
		}
		Hojas[i]->SetVisibility(bEnTablero);
		TextosHojas[i]->SetVisibility(bEnTablero);
		if (Contratos.IsValidIndex(i))
		{
			const FContratoNave& C = Contratos[i];
			TextosHojas[i]->SetText(FText::FromString(JE_FORMATO(
				"ENCARGO #%d<br>de %s<br><br>Traer %d<br>%s<br><br>Bono: %d cr",
				"ORDER #%d<br>from %s<br><br>Bring %d<br>%s<br><br>Bonus: %d cr",
				i + 1, *C.Cliente, C.Cantidad, *IdiomaJE::Tr(C.Muestra), C.Bono)));
		}
		else TextosHojas[i]->SetText(IdiomaJE::Texto(TEXT("CONTRATO")));
	}
}

void ANaveTiendaBlockout::AnimarHoja(float DeltaSeconds)
{
	if (!Hojas.IsValidIndex(HojaVolando))
	{
		return;
	}
	const float Duracion = 0.45f;
	TiempoVuelo += DeltaSeconds;
	const float A = FMath::Clamp(TiempoVuelo / Duracion, 0.f, 1.f);
	const float Suave = A * A * (3.f - 2.f * A);

	APlayerController* PC = CamaraVuelo.Get();
	FVector Destino = InicioVuelo;
	if (PC && PC->PlayerCameraManager)
	{
		Destino = PC->PlayerCameraManager->GetCameraLocation() + PC->PlayerCameraManager->GetCameraRotation().Vector() * 60.f - FVector(0.f, 0.f, 20.f);
	}
	// Primero se despega un poco de la pared y luego viaja hacia ti encogiendose.
	const FVector Despegue = GetActorTransform().TransformVector(FVector(0.f, 40.f, 15.f)) * FMath::Sin(A * PI);
	const FVector Pos = FMath::Lerp(InicioVuelo, Destino, Suave) + Despegue;
	const float Escala = FMath::Lerp(1.f, 0.25f, Suave);
	Hojas[HojaVolando]->SetWorldLocation(Pos);
	Hojas[HojaVolando]->SetRelativeScale3D(FVector(1.30f, 0.02f, 1.60f) * Escala);
	TextosHojas[HojaVolando]->SetWorldLocation(Pos + (InicioVueloTexto - InicioVuelo) * Escala);
	TextosHojas[HojaVolando]->SetRelativeScale3D(FVector(Escala));

	if (A >= 1.f)
	{
		const int32 Indice = HojaVolando;
		HojaVolando = INDEX_NONE;
		ColocarHojas();      // vuelve a su sitio (oculta) por si se reinicia
		ActualizarTablero();
		MostrarGanancia(JE_FORMATO("Contrato #%d aceptado", "Contract #%d accepted", Indice + 1));
		InicioGanancia = PosicionTablero() + FVector(0.f, 0.f, 250.f);
	}
}

FString ANaveTiendaBlockout::EconomiaHud() const
{
	FString SaldoHud=JE_FORMATO("Créditos %d   ·   Cuota %d/%d", "Credits %d   ·   Quota %d/%d",Creditos,VentasCiclo,MetaCiclo());
	return SaldoHud;
}

FString ANaveTiendaBlockout::TextoHud() const
{
	FString Texto = ViajesCiclo==3 ? TEXT("Vende antes de despegar") : ViajesCiclo==2 ? TEXT("Último viaje disponible") : ViajesCiclo==1 ? TEXT("2 viajes restantes") : TEXT("3 viajes disponibles");
	const APlanetaJE* Aqui=PlanetaActual();
	if(Aqui && Aqui->Carretilla.IsValid())
		Texto+=TEXT("\n")+Aqui->Carretilla->EstadoCarga();
	if(EnMorral()) Texto+=JE_FORMATO("\nMorral %d/%d","\nPouch %d/%d",EnMorral(),CupoMorral);
	if(GetWorld()->GetTimeSeconds()<HastaResumen) Texto+=FString(TEXT("\n"))+ResumenCiclo;
	if (FilaCaja.Num() > 0 && !Aqui)
	{
		Texto += JE_FORMATO("\nClientes esperando en caja: %d", "\nCustomers waiting at checkout: %d", FilaCaja.Num());
	}
	return Texto;
}

FString ANaveTiendaBlockout::TextoContrato() const
{
	if (!Contratos.IsValidIndex(ContratoActivo))
	{
		return FString();
	}
	const FContratoNave& C = Contratos[ContratoActivo];
	return JE_FORMATO("CONTRATO #%d\nTraer %d x %s   (%d/%d)\nBono: %d cr  -  entrega en el mostrador de ventas", "CONTRACT #%d\nBring %d x %s   (%d/%d)\nBonus: %d cr  -  deliver at checkout",
		ContratoActivo + 1, C.Cantidad, *IdiomaJE::Tr(C.Muestra), C.Entregadas, C.Cantidad, C.Bono);
}

FString ANaveTiendaBlockout::ObjetivoExpedicion(TArray<TPair<FString,bool>>& Filas) const
{
	if(Base.IsValid() && Base->MundoActual()==ANaveBase::MundoSaldo && Saldo.IsValid())
	{
		Saldo->Misiones(Filas);
		const auto* E=Saldo->Estado();
		const bool bLuz=E && (E->Linternas&(1<<APlanetaSaldo::QuienEs(UGameplayStatics::GetPlayerPawn(this,0))));
		return IdiomaJE::Ingles() ? (bLuz?TEXT("Flashlight: yes"):TEXT("Flashlight: none")) : (bLuz?TEXT("Linterna: sí"):TEXT("Linterna: no"));
	}
	if(!Base.IsValid() || Base->MundoActual()!=ANaveBase::MundoMinas || !Planeta.IsValid()) return {};
    Planeta->MisionesVeta(Filas);
	FIntVector Tengo=Morral;
	auto Contar=[&Tengo](const AMuestraVendible* M)
	{
		if(!IsValid(M)) return;
		if(M->Nombre==TEXT("Hongo brillante")) ++Tengo.X;
		else if(M->Nombre==TEXT("Huevo de bicho")) ++Tengo.Y;
		else if(M->Nombre==TEXT("Brasa de fundidor")) ++Tengo.Z;
	};
	Contar(Cargada.Get());
	for(int32 I=0;I<Base->NumGuardadas();++I) Contar(Base->GuardadaEnOrden(I));
	if(const AActor* Carro=Planeta->Carretilla.Get())
		for(TActorIterator<AMuestraVendible> It(GetWorld());It;++It)
			if(It->bEnJaula && It->GetAttachParentActor()==Carro) Contar(*It);
	FString Lista;
	const bool Listo=CocinaJE::Compras(PlatoSolo,Ciclo,FaseSolo!=0,Tengo,Lista);
	Filas.Emplace(Lista,Listo);
    return Planeta->ObjetivoMina(true);
}

FString ANaveTiendaBlockout::GuiaTablero() const
{
	if (Contratos.ContainsByPredicate([](const FContratoNave& C){ return !C.bCumplido; }))
		return TEXT("Acepta un contrato en el tablero de la tienda");
	return bTiendaAbierta ? TEXT("Espera un encargo en el puesto de misiones")
		: TEXT("Abre la puerta de la tienda para recibir encargos");
}

#include "GuiaInicio.inl"

bool ANaveTiendaBlockout::ObjetivoContrato(FString& Texto, int32& Entregadas, int32& Pedidas) const
{
	if (!Contratos.IsValidIndex(ContratoActivo))
	{
		return false;
	}
	const FContratoNave& C = Contratos[ContratoActivo];
	Texto = JE_FORMATO("Entrega %s en caja · bono +%d cr", "Deliver %s at checkout · bonus +%d cr", *IdiomaJE::Tr(C.Muestra), C.Bono);
	Entregadas = C.Entregadas;
	Pedidas = C.Cantidad;
	return true;
}

TSharedRef<SWidget> ANaveTiendaBlockout::CrearAviso()
{
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	auto SinTerminal = [Yo]() { return Yo.IsValid() && !Yo->Terminal.IsValid(); };
	return
	SNew(SBorder)
	.ColorAndOpacity_Lambda([Yo](){
		const float T=Yo.IsValid() && Yo->GetWorld() ? Yo->GetWorld()->GetTimeSeconds()-Yo->CambioAviso : 1.f;
		return FLinearColor(1.f,1.f,1.f,.35f+.65f*FMath::SmoothStep(0.f,.16f,T));
	})
	.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
	.BorderBackgroundColor(FLinearColor(0.006f, 0.018f, 0.036f, 0.93f))
	.Padding(FMargin(18.f, 10.f))
	.Visibility_Lambda([Yo, SinTerminal]()
	{
		return SinTerminal() && !Yo->TextoAviso.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	})
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 0.f, 10.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(EstiloUI::Ambar)
			.Padding(FMargin(9.f, 2.f))
			.Visibility_Lambda([Yo]()
			{
				return Yo.IsValid() && !Yo->TeclaAviso.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(FLinearColor(0.08f, 0.05f, 0.02f))
				.Text_Lambda([Yo]()
				{
					return Yo.IsValid() ? FText::FromString(Yo->TeclaAviso) : FText::GetEmpty();
				})
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity_Lambda([Yo]()
			{
				return Yo.IsValid() ? FSlateColor(FLinearColor(Yo->ColorAviso)) : FSlateColor(FLinearColor::White);
			})
			.Text_Lambda([Yo]()
			{
				return Yo.IsValid() ? IdiomaJE::Texto(Yo->TextoAviso) : FText::GetEmpty();
			})
		]
	];
}

void ANaveTiendaBlockout::MostrarHud()
{
	if(auto* Titular=GetWorld()->GetFirstPlayerController()) TitularContrato=Titular->GetLocalPlayer();
	if(TitularContrato.IsValid()) GEngine->GameViewport->AddViewportWidgetForPlayer(TitularContrato.Get(),HudContrato.ToSharedRef(),5);
	else GEngine->GameViewport->AddViewportWidgetContent(HudContrato.ToSharedRef(),5);
}

void ANaveTiendaBlockout::AvisarPatrulla(const FString& Texto)
{
	if(!HudContrato.IsValid())
	{
		if(!GEngine || !GEngine->GameViewport) return;
		TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
		HudContrato=SNew(SOverlay)
			.Visibility_Lambda([Yo]() { return !Yo.IsValid() || UInterfazJE::HayMenu(Yo.Get()) ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0,0,0,164))
			[
				CrearAviso()
			];
		MostrarHud();
	}
	PonerAviso(Texto,FColor(255,245,225));
}

void ANaveTiendaBlockout::CrearHud()
{
	if (!GEngine || !GEngine->GameViewport || HudContrato.IsValid())
	{
		return;
	}
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	auto SinTerminal = [Yo]() { return Yo.IsValid() && !Yo->Terminal.IsValid(); };
	HudContrato = SNew(SOverlay)
		.Visibility_Lambda([Yo]() { return !Yo.IsValid() || Yo->Viajando() || UInterfazJE::HayMenu(Yo.Get()) ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })

		// Aviso de interaccion abajo al centro: [E] Comprar...
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(TAttribute<FMargin>::CreateLambda([Yo](){
			return Yo.IsValid() && Yo->bDuoLocal ? FMargin(0,0,295,28) : FMargin(0,0,0,164);
		}))
		[
			CrearAviso()
		]

		// Creditos y clientes arriba a la izquierda, debajo de la barra de vida del HUD.
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(36.f, 215.f, 0.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.6f))
			.Padding(FMargin(14.f, 7.f))
			.Visibility_Lambda([Yo]()
			{
				return Yo.IsValid() && !Yo->TextoHud().IsEmpty() && !Yo->Terminal.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.ColorAndOpacity(EstiloUI::Ambar)
				.Text_Lambda([Yo]()
				{
					return Yo.IsValid() ? IdiomaJE::Texto(Yo->TextoHud()) : FText::GetEmpty();
				})
			]
		]

		// Contrato activo arriba a la derecha, debajo del cuadro de la partida.
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 76.f, 32.f, 0.f))
		[
			SNew(SBorder)
			.BorderImage(EstiloUI::Redondo())
			.BorderBackgroundColor(EstiloUI::Alfa(EstiloUI::Oscuro, 0.6f))
			.Padding(FMargin(14.f, 8.f))
			.Visibility_Lambda([Yo]()
			{
				// El contrato ahora va en los objetivos del panel de arriba a la derecha (HUD de Filo).
				return EVisibility::Collapsed;
			})
			[
				SNew(STextBlock)
				.Font(EstiloUI::Letra(13))
				.WrapTextAt(330.f)
				.ColorAndOpacity(EstiloUI::Claro)
				.Text_Lambda([Yo]()
				{
					return Yo.IsValid() ? IdiomaJE::Texto(Yo->TextoContrato()) : FText::GetEmpty();
				})
			]
		];
	MostrarHud();
}

void ANaveTiendaBlockout::PonerAviso(const FString& Texto, const FColor& Color)
{
	const FString Ultimo=TextoAviso;
	TeclaAviso.Reset();
	TextoAviso = Texto;
	ColorAviso = Color;
	if (Texto.Len() > 4 && Texto[0] == TEXT('[') && Texto[2] == TEXT(']'))
	{
		TeclaAviso = Texto.Mid(1, 1);
		TextoAviso = IdiomaJE::Tr(Texto).Mid(4).TrimStart();
	}
	if (MandoJE::EnUso(GetWorld()->GetFirstPlayerController()))
	{
		if (!TeclaAviso.IsEmpty()) TeclaAviso = MandoJE::Ayuda(TEXT("[")+TeclaAviso+TEXT("]")).Mid(1).LeftChop(1);
		TextoAviso = MandoJE::Ayuda(TextoAviso);
	}
	if (Ultimo!=TextoAviso) CambioAviso=GetWorld()->GetTimeSeconds();
}

void ANaveTiendaBlockout::ActualizarCartel(APlayerController* PC, APawn* Jugador, float DeltaSeconds)
{
	const FVector Camara = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Jugador->GetActorLocation();
	auto MirarCamara = [&Camara](UTextRenderComponent* Cartel)
	{
		FVector Dir = Camara - Cartel->GetComponentLocation();
		Dir.Z = 0.f;
		Cartel->SetWorldRotation(Dir.Rotation());
	};

	// Ganancia: sube y se apaga.
	if (TiempoGanancia > 0.f)
	{
		TiempoGanancia -= DeltaSeconds;
		const float Avance = 1.f - FMath::Max(TiempoGanancia, 0.f) / 1.6f;
		CartelGanancia->SetWorldLocation(InicioGanancia + FVector(0.f, 0.f, 95.f * (1.f - FMath::Square(1.f-Avance))));
		MirarCamara(CartelGanancia);
		if (TiempoGanancia <= 0.f)
		{
			CartelGanancia->SetVisibility(false);
		}
	}

	// Texto de ayuda segun lo que haria E ahora mismo.
	FString Texto;
	FVector Donde = FVector::ZeroVector;
	FColor Color(255, 245, 225);
	if (!Terminal.IsValid())
	{
		const bool bCercaVentas = FVector::Dist2D(Jugador->GetActorLocation(), PosicionVentas()) < DistanciaVender;
		if (PuedeAbordarEnTienda(Jugador))
		{
			Texto = TEXT("[E] Ir a tu nave");
			Color = FColor(150, 230, 255);
		}
		else if (Base.IsValid() && CercaDe(Jugador, Base->PosicionEscotilla()))
		{
			Texto = Base->MundoActual() == ANaveBase::MundoMinas ? TEXT("[E] Bajar a Nadir") : Base->MundoActual() == ANaveBase::MundoSaldo ? TEXT("[E] Bajar a Saldo Final") : TEXT("[E] Volver a la tienda");
			Color = FColor(150, 230, 255);
		}
		else if (PuedeAbordarEnPlaneta(Jugador))
		{
			Texto = TEXT("[E] Subir a la nave");
			Color = FColor(150, 230, 255);
		}
		else if (Sala.IsValid() && CercaDe(Jugador, PosicionPuertaEntrenamiento()))
		{
			Texto = TEXT("[E] Ir a la sala de entrenamiento");
			Color = FColor(255, 200, 150);
		}
		else if (Sala.IsValid() && CercaDe(Jugador, Sala->PosicionSalida()))
		{
			Texto = TEXT("[E] Volver a la tienda");
			Color = FColor(150, 230, 255);
		}
		else if (Sala.IsValid() && CercaDe(Jugador, Sala->PosicionGong(), 220.f))
		{
			Texto = TEXT("[E] Tocar el gong (monstruos nuevos)");
			Color = FColor(255, 215, 120);
		}
		else if (CercaDePuertaTienda(Jugador))
		{
			Texto = bTiendaAbierta ? TEXT("[E] Cerrar la tienda") : TEXT("[E] Abrir la tienda (entran clientes)");
			Color = bTiendaAbierta ? FColor(255, 150, 120) : FColor(150, 255, 170);
		}
		else if (Base.IsValid() && CercaDe(Jugador, Base->PosicionConsolaCentral(), 200.f))
		{
			Texto = JE_FORMATO("[E] Elegir rumbo (ahora: %s)", "[E] Set course (now: %s)", *IdiomaJE::Tr(Base->NombreMundo(Base->Rumbo())));
			Color = FColor(150, 230, 255);
		}
		else if (Base.IsValid() && CercaDe(Jugador, Base->PosicionCasillero(), 230.f))
		{
			if (Cargada.IsValid())
			{
				if (Base->HayCasillaLibre())
				{
					Texto = JE_FORMATO("[E] Guardar %s en tu casillero", "[E] Store %s in your locker", *IdiomaJE::Tr(Cargada->Nombre));
				}
				else
				{
					Texto = TEXT("El casillero esta lleno");
					Color = FColor(255, 120, 100);
				}
			}
			else if (Base->NumGuardadas() > 0)
			{
				Texto = JE_FORMATO("[E] Sacar %s del casillero", "[E] Take %s out of the locker", *IdiomaJE::Tr(Base->UltimaGuardada()));
			}
			else
			{
				Texto = EnMorral() ? TEXT("[E] Sacar un ingrediente del morral") : TEXT("Casillero vacio: guarda aqui lo que no quieras vender");
				Color = FColor(200, 200, 200);
			}
		}
		else 		if (bCercaVentas && PrimeroEnFila())
		{
			const AClienteNave* Cliente = PrimeroEnFila();
			Texto = JE_FORMATO("[E] Cobrar a %s  (+%d cr)", "[E] Check out %s  (+%d cr)", *Cliente->NombreEspecie, Cliente->Precio);
			Color = FColor(255, 215, 90);
		}
		else if (Cargada.IsValid())
		{
			if (bCercaVentas)
			{
				if (EsDelContrato(Cargada.Get()))
				{
					Texto = JE_FORMATO("[E] Entregar %s para el contrato", "[E] Deliver %s for the contract", *IdiomaJE::Tr(Cargada->Nombre));
					Color = FColor(255, 215, 90);
				}
				else
				{
					Texto = TEXT("Ponlo en un exhibidor para que un cliente lo compre");
					Color = FColor(200, 200, 200);
				}
			}
			else if (ExhibidorCercano(Jugador) != INDEX_NONE)
			{
				const int32 Ex = ExhibidorCercano(Jugador);
				if (EnVenta[Ex].IsValid())
				{
					Texto = TEXT("Ese exhibidor ya tiene algo");
					Color = FColor(255, 120, 100);
				}
				else
				{
					Texto = JE_FORMATO("[E] Poner a la venta %s  (%d cr)", "[E] Put %s up for sale  (%d cr)", *IdiomaJE::Tr(Cargada->Nombre), PrecioDe(Cargada.Get()));
				}
			}
			else if (JaulaCercana(Jugador) != INDEX_NONE)
			{
				const int32 J = JaulaCercana(Jugador);
				Donde = PosicionJaula(J) + GetActorUpVector() * 230.f;
				if (EnJaula[J].IsValid())
				{
					Texto = TEXT("Jaula ocupada");
					Color = FColor(255, 120, 100);
				}
				else
				{
					Texto = JE_FORMATO("[E] Guardar %s  (%s)", "[E] Store %s  (%s)", *IdiomaJE::Tr(Cargada->Nombre), *IdiomaJE::Tr(Cargada->bVivo ? TEXT("va a crecer") : TEXT("no crece")));
				}
			}
			else
			{
				Texto = JE_FORMATO("%s · %d cr · %s · [E] Interactuar · [G] Soltar", "%s · %d cr · %s · [E] Interact · [G] Drop", *IdiomaJE::Tr(Cargada->Nombre), Cargada->Valor, *IdiomaJE::Tr(Cargada->Pesada() ? TEXT("Dos manos") : TEXT("Una mano")));
				Donde = Jugador->GetActorLocation() + FVector(0.f, 0.f, 130.f);
				Color = FColor(220, 220, 220);
			}
		}
		else if (JaulaCercana(Jugador) != INDEX_NONE && EnJaula[JaulaCercana(Jugador)].IsValid())
		{
			const int32 J = JaulaCercana(Jugador);
			Texto = JE_FORMATO("[E] Sacar %s  (%d cr)", "[E] Take %s  (%d cr)", *IdiomaJE::Tr(EnJaula[J]->Nombre), EnJaula[J]->Valor);
			Donde = PosicionJaula(J) + GetActorUpVector() * 230.f;
		}
		else if (bJugadorCerca)
		{
			Texto = TEXT("[E] Usar terminal");
			Donde = PosicionTerminal() + FVector(0.f, 0.f, 200.f);
		}
		else if (CercaDelTablero(Jugador) && Contratos.Num() > 0)
		{
			Donde = PosicionTablero() + FVector(0.f, 0.f, 120.f);
			const int32 Hoja = HojaApuntada(PC, Jugador);
			if (HojaVolando != INDEX_NONE)
			{
				// La hoja va en camino: sin texto.
			}
			else if (Contratos.IsValidIndex(ContratoActivo))
			{
				const FContratoNave& C = Contratos[ContratoActivo];
				Texto = JE_FORMATO("Ya tienes un contrato: %s %d/%d", "Active contract: %s %d/%d", *IdiomaJE::Tr(C.Muestra), C.Entregadas, C.Cantidad);
				Color = FColor(255, 215, 90);
			}
			else if (Hoja != INDEX_NONE)
			{
				const FContratoNave& C = Contratos[Hoja];
				Texto = JE_FORMATO("[E] Tomar contrato #%d  (bono %d cr)", "[E] Take contract #%d  (bonus %d cr)", Hoja + 1, C.Bono);
				Donde = Hojas[Hoja]->GetComponentLocation() + GetActorTransform().TransformVector(FVector(0.f, 25.f, 110.f));
			}
			else
			{
				Texto = TEXT("No hay encargos: los clientes los dejan con el empleado");
				Color = FColor(220, 220, 220);
			}
		}
		else if (ExhibidorCercano(Jugador) != INDEX_NONE)
		{
			const int32 Ex = ExhibidorCercano(Jugador);
			if (!EnVenta[Ex].IsValid())
			{
				Texto = TEXT("Exhibidor vacio: trae algo para vender");
				Color = FColor(200, 200, 200);
			}
			else if (Reservado[Ex])
			{
				Texto = TEXT("Un cliente viene por esto");
				Color = FColor(255, 215, 90);
			}
			else
			{
				Texto = JE_FORMATO("[E] Quitar %s de la venta", "[E] Take %s off display", *IdiomaJE::Tr(EnVenta[Ex]->Nombre));
			}
		}
		else if (AMuestraVendible* Muestra = MuestraMasCercana(Jugador))
		{
			Texto = JE_FORMATO("[E] Recoger %s    ·    %d cr", "[E] Pick up %s    ·    %d cr", *IdiomaJE::Tr(Muestra->Nombre), Muestra->Valor);
			Donde = Muestra->GetActorLocation() + FVector(0.f, 0.f, 60.f);
		}
	}

	if(!AyudaCarretilla.IsEmpty()) Texto=AyudaCarretilla;
	else if(ObjetivoCaptura.IsValid())
		Texto=JE_FORMATO("[E] Mantén para capturar · %d %%", "[E] Hold to capture · %d %%", FMath::FloorToInt(TiempoCaptura*100.f/1.5f));
	if(Texto.IsEmpty() && Planeta.IsValid()) Texto=Planeta->EstadoElevador(Jugador);
	// El aviso va en pantalla (abajo al centro), como en un juego terminado.
	// "[E] Comprar..." se separa en la tecla y el texto.
	CartelUsar->SetVisibility(false);
	PonerAviso(Texto,Color);
	(void)Donde;

	// En Forja el texto se mantiene paralelo al panel para no atravesarlo al girar.
	if(!bPanelesBodega)
		for (UTextRenderComponent* Etiqueta : EtiquetasJaulas) MirarCamara(Etiqueta);
}

void ANaveTiendaBlockout::RepartirMuestras()
{
	if (!bMuestrasDePrueba || CantidadMuestras <= 0)
	{
		return;
	}
	UWorld* World = GetWorld();
	UStaticMesh* Esfera = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cono = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UStaticMesh* Cubo = MallaBiselada ? MallaBiselada.Get() : MallaCubo.Get();
	auto Mat = [](const TCHAR* Nombre)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Nave/Materiales/%s.%s"), Nombre, Nombre));
	};

	struct FTipoMuestra { const TCHAR* Nombre; int32 Valor; UStaticMesh* Forma; UMaterialInterface* Material; FVector Escala; bool bVivo; };
	const FTipoMuestra Tipos[] = {
		{ TEXT("Hongo brillante"), 35, Esfera, Mat(TEXT("MI_Nave_FrascoVerde")),  FVector(0.35f, 0.35f, 0.25f), true },
		{ TEXT("Cristal raro"),    70, Cono,   Mat(TEXT("MI_Nave_FrascoMorado")), FVector(0.30f, 0.30f, 0.55f), false },
		{ TEXT("Chatarra"),        15, Cubo,   Mat(TEXT("MI_Nave_Metal")),        FVector(0.40f, 0.30f, 0.25f), false },
		{ TEXT("Huevo de bicho"),  95, Esfera, Mat(TEXT("MI_Nave_FrascoAmbar")),  FVector(0.30f, 0.30f, 0.42f), true },
	};

	// Repartidas en el piso, en la mitad de la nave cerca de la entrada.
	FRandomStream Azar(1234);
	for (int32 i = 0; i < CantidadMuestras; ++i)
	{
		// En orden (no al azar) para que siempre haya de cada tipo y se puedan cumplir los contratos.
		const FTipoMuestra& Tipo = Tipos[i % UE_ARRAY_COUNT(Tipos)];
		const FVector Local(Azar.FRandRange(-Largo * 0.45f, -Largo * 0.15f), Azar.FRandRange(-Ancho * 0.35f, Ancho * 0.35f), 60.f);
		const FVector Pos = GetActorTransform().TransformPosition(Local);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (AMuestraVendible* Muestra = World->SpawnActor<AMuestraVendible>(AMuestraVendible::StaticClass(), Pos, FRotator(0.f, Azar.FRandRange(0.f, 360.f), 0.f), Params))
		{
			const int32 Valor = FMath::RoundToInt(Tipo.Valor * Azar.FRandRange(0.8f, 1.25f));
			Muestra->Configurar(Tipo.Nombre, Valor, Tipo.Forma, Tipo.Material, Tipo.Escala, Tipo.bVivo);
		}
	}
}

FVector ANaveTiendaBlockout::PuestoPuerto(int32 I) const
{
	return GetActorTransform().TransformPosition(FVector(1230,I==1?-1570:I==2?-2350:-1960,100));
}

void ANaveTiendaBlockout::RotularCocina(uint8 Fase,int Segundos,int Plato,ACharacter* Cocinero)
{
	if(Cocina.IsValid()) Cocina->Mostrar(Fase,Plato,Cocinero);
	const bool EN=IdiomaJE::Ingles();
	const bool Caliente=Plato>=4;
	const int Estado=Fase*10+Segundos+(EN?100:0)+Plato*200;
	if(!RotuloMotor.IsValid() || EstadoMotor==Estado) return;
	EstadoMotor=Estado;
	if(RotuloFogon.IsValid())
	{
		FString Letra=EN?TEXT("STOVE"):TEXT("ESTUFA");
		if(Caliente)
		{
			if(Fase==2 || Fase==5) Letra=FString::Printf(TEXT("%s  %d s"),EN?TEXT("HEAT"):TEXT("FUEGO"),Segundos);
			if(Fase==4) Letra=Plato==4?(EN?TEXT("STIR"):TEXT("REMOVER")):
				Plato==5?(EN?TEXT("FLIP"):TEXT("VOLTEAR")):(EN?TEXT("SEAR"):TEXT("SELLAR"));
			if(Fase==6) Letra=EN?TEXT("PLATE"):TEXT("EMPLATAR");
			if(Fase==3) Letra=EN?TEXT("READY"):TEXT("LISTO");
		}
		RotuloFogon->SetText(FText::FromString(Letra));
	}
	if(Caliente) Fase=0;
	FString Texto=EN?TEXT("02  BLEND"):TEXT("02  LICUAR");
	if(Fase==2) Texto=FString::Printf(TEXT("%s  %d s"),EN?TEXT("BLENDING"):TEXT("LICUANDO"),Segundos);
	if(Fase==3) Texto=EN?TEXT("READY!"):TEXT("¡LISTO!");
	RotuloMotor->SetText(FText::FromString(Texto));
	RotuloMotor->SetTextRenderColor(Fase==3 ? FColor(96,255,186) : Fase==2 ? FColor(255,146,231) : FColor(255,218,142));
}

void ANaveTiendaBlockout::DespejarCocina()
{
	// El nivel ThirdPerson conserva rampas de prueba justo detrás del mamparo.
	const FBox VolumenCocina=FBox(FVector(-1165,-2670,0),FVector(1320,-1350,510)).TransformBy(GetActorTransform());
	for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
	{
		auto* C=It->GetStaticMeshComponent();
		if(!C || !C->GetStaticMesh() || !VolumenCocina.Intersect(C->Bounds.GetBox()) ||
			!C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/LevelPrototyping/"))) continue;
		C->SetVisibility(false);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ANaveTiendaBlockout::MontarCocina()
{
	Orbital::FLote Acero(this,TEXT("Metal"),FLinearColor(.055f,.13f,.21f));
	Orbital::FLote Borde(this,TEXT("Oro"),FLinearColor(.96f,.31f,.05f),.12f);
	Orbital::FLote Placa(this,TEXT("Papel"),FLinearColor(.75f,.84f,.82f));
	Orbital::FLote LuzBar(this,TEXT("Papel"),FLinearColor(.025f,.82f,.74f),1.3f);
	Orbital::FLote Fruta(this,TEXT("Papel"),FLinearColor(.7f,.15f,.68f),.32f);
	// Encimera de piedra clara: el blanco puro se comía la forma de la comida.
	Orbital::FLote Piedra(this,TEXT("Papel"),FLinearColor(.17f,.20f,.21f));
	for(int I=1;I<=2;++I)
	{
		const FVector P=GetActorTransform().InverseTransformPosition(PuestoPuerto(I))-FVector(0,0,100);
		Forja::Limite(this,P+FVector(0,0,50),FVector(112,235,100));
		Acero.Pieza(P+FVector(0,0,48),FVector(102,222,94));
		Borde.Pieza(P+FVector(0,0,92),FVector(112,234,7));
		Piedra.Pieza(P+FVector(0,0,99),FVector(110,232,7));
		LuzBar.Pieza(P+FVector(-52,0,78),FVector(3,201,3));
		for(int S:{-1,1})
		{
			Acero.Pieza(P+FVector(44,S*102,154),FVector(8,8,150));
			Borde.Pieza(P+FVector(-52,S*101,40),FVector(6,13,70));
			for(int N=0;N<4;++N) Placa.Pieza(P+FVector(-52,S*48,26+10*N),FVector(3,66,3));
		}
		Acero.Pieza(P+FVector(44,0,228),FVector(12,222,47));
		LuzBar.Pieza(P+FVector(36,0,208),FVector(4,210,3));
		auto* Texto=NewObject<UTextRenderComponent>(this);
		Texto->SetupAttachment(GetRootComponent());
		Texto->SetRelativeLocationAndRotation(P+FVector(36,0,230),FRotator(0,180,0));
		Texto->SetHorizontalAlignment(EHTA_Center);
		Texto->SetVerticalAlignment(EVRTA_TextCenter);
		if(I==2) RotuloMotor=Texto;
		else Texto->SetText(FText::FromString(IdiomaJE::Ingles()?TEXT("01  PREP"):TEXT("01  PREPARAR")));
		Texto->SetWorldSize(22);
		Texto->SetTextRenderColor(FColor(255,218,142));
		Texto->RegisterComponent();
		if(I==1)
		{
			for(int S:{-1,1})
			{
				Acero.Pieza(P+FVector(0,S*78,110),FVector(76,45,16));
			}
		}
		else
		{
			Acero.Pieza(P+FVector(0,0,117),FVector(69,76,30));
			LuzBar.Pieza(P+FVector(-35,0,119),FVector(3,34,9));
		}
	}
	const FVector Fogon(1230,-1960,0);
	auto* FogonMalla=NewObject<UStaticMeshComponent>(this);
	FogonMalla->SetupAttachment(GetRootComponent());
	FogonMalla->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Cocina/SM_Fogon.SM_Fogon")));
	FogonMalla->SetRelativeLocation(Fogon);
	FogonMalla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	auto Acabado=[&](const TCHAR* Slot,Orbital::FLote& Lote)
	{
		const int N=FogonMalla->GetMaterialIndex(FName(Slot));
		if(N>=0) FogonMalla->SetMaterial(N,Lote.M->GetMaterial(0));
	};
	Acabado(TEXT("Azul"),Acero); Acabado(TEXT("Vidrio"),Acero);
	Acabado(TEXT("Cobre"),Borde); Acabado(TEXT("Acero"),Placa);
	Acabado(TEXT("Luz"),LuzBar); Acabado(TEXT("Fuego"),Borde);
	FogonMalla->RegisterComponent();
	Forja::Limite(this,Fogon+FVector(0,0,54),FVector(126,269,108));
	Forja::Luz(this,Fogon+FVector(-105,0,172),FLinearColor(1,.62f,.34f),5,163);
	for(int S:{-1,1})
	{
		// Encimera continua, cajoneras y marcos del acceso.
		Acero.Pieza(Fogon+FVector(0,S*207,48),FVector(104,157,94));
		Piedra.Pieza(Fogon+FVector(0,S*207,99),FVector(111,152,7));
		Forja::Limite(this,Fogon+FVector(0,S*207,50),FVector(105,155,100));
		for(int Z:{21,49,77}) Borde.Pieza(Fogon+FVector(-54,S*207,Z),FVector(6,82,5));
		Acero.Pieza(FVector(585+S*186,-1315,210),FVector(44,123,420));
		LuzBar.Pieza(FVector(585+S*165,-1315,187),FVector(6,115,374));
		Borde.Pieza(FVector(585+S*185,-1315,50),FVector(45,128,100));
		LuzBar.Pieza(FVector(585+S*130,-1390,3),FVector(5,455,1));
	}
	Acero.Pieza(FVector(585,-1320,454),FVector(400,120,155));
	LuzBar.Pieza(FVector(585,-1315,376),FVector(335,110,4));
	auto Cartel=[&](FVector P,float Yaw,const TCHAR* Nombre)
	{
		auto* T=NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(GetRootComponent());
		T->SetRelativeLocationAndRotation(P,FRotator(0,Yaw,0));
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetText(FText::FromString(Nombre));
		T->SetWorldSize(34);
		T->SetTextRenderColor(FColor(255,228,160));
		T->RegisterComponent();
		return T;
	};
	Cartel(FVector(585,-1209,420),90,IdiomaJE::Ingles()?TEXT("KITCHEN"):TEXT("COCINA"));
	Acero.Pieza(Fogon+FVector(36,0,230),FVector(6,250,48));
	RotuloFogon=Cartel(Fogon+FVector(30,0,230),180,TEXT("ESTUFA"));
	RotuloFogon->SetWorldSize(24);
	RotuloFogon->SetTextRenderColor(FColor(255,218,142));
	// Especias sobre las dos secciones de encimera, fuera de los fogones.
	for(int S:{-1,1})
	{
		Acero.Pieza(Fogon+FVector(47,S*201,159),FVector(37,115,7));
		LuzBar.Pieza(Fogon+FVector(28,S*201,158),FVector(3,113,3));
		for(int N=-2;N<=2;++N)
		{
			const FVector P=Fogon+FVector(46,S*201+N*21,176);
			auto& Tarro=N==0?Fruta:N<0?Placa:Borde;
			Tarro.Pieza(P,FVector(16,16,26));
			Acero.Pieza(P+FVector(0,0,15),FVector(18,18,5));
			Acero.Pieza(P-FVector(8,0,0),FVector(2,11,7));
		}
	}
	Acero.Terminar(); Borde.Terminar(); Placa.Terminar(); LuzBar.Terminar(); Fruta.Terminar(); Piedra.Terminar();
	// Utensilios, fuego, manos y platos: la parte viva de la cocina.
	FActorSpawnParameters Params;
	Params.Owner=this;
	Cocina=GetWorld()->SpawnActor<ACocinaViva>(ACocinaViva::StaticClass(),GetActorTransform(),Params);
	if(Cocina.IsValid() && Restaurante.IsValid()) Cocina->MontarDespiece();
	if(Cocina.IsValid()) Cocina->AttachToActor(this,FAttachmentTransformRules::KeepWorldTransform);
}

void ANaveTiendaBlockout::BeginPlay()
{
	Super::BeginPlay();
	const bool PatrullaRed=FParse::Param(FCommandLine::Get(),TEXT("RedVeta"));
	// FotosNave omite la configuración personal. El idioma de prueba solo vive en este proceso.
	const bool PruebaRotulos=FParse::Param(FCommandLine::Get(),TEXT("FotosDistrito")) ||
		FParse::Param(FCommandLine::Get(),TEXT("RedQA"));
	if(PruebaRotulos && FParse::Param(FCommandLine::Get(),TEXT("RotulosEN")) &&
		FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))) FOpcionesJE::Get().bIngles=true;
	ActualizarRotulos();
	if(PruebaRotulos)
	{
		UE_LOG(LogTemp,Display,TEXT("MERCADO_IDIOMA entrada=%s vitrina=%s jaula=%s"),
			*CartelEntrada->Text.ToString(),*EtiquetasExhibidores[0]->Text.ToString(),*EtiquetasJaulas[0]->Text.ToString());
		UE_LOG(LogTemp,Display,TEXT("ROTULOS_QA red=%d en=%d nave=%s dojo=%s"),PatrullaRed,bRotulosEnIngles,
			*CartelComputadora->Text.ToString(),*CartelEntrenamiento->Text.ToString());
	}
	if(PatrullaRed)
	{
		SetActorTickEnabled(false);
		// La tienda en red no ejecuta Tick. Cada equipo usa su propio idioma.
		FTimerHandle RelojRotulos;
		GetWorldTimerManager().SetTimer(RelojRotulos,FTimerDelegate::CreateWeakLambda(this,[this]()
		{
			if(bRotulosEnIngles!=IdiomaJE::Ingles()) ActualizarRotulos();
		}),.4f,true);
		const FVector LugarRed=GetActorTransform().TransformPosition(FVector(-6000.f,-(Ancho+30000.f),4000.f));
		Planeta=GetWorld()->SpawnActor<APlanetaMinas>(LugarRed,FRotator::ZeroRotator);
		if(Planeta.IsValid()) Planeta->MostrarNave(true);
		Saldo=GetWorld()->SpawnActor<APlanetaSaldo>(GetActorTransform().TransformPosition(FVector(-6000.f,70000.f,4000.f)),FRotator::ZeroRotator);
		if(Saldo.IsValid()) Saldo->MostrarNave(true);
		UE_LOG(LogTemp,Display,TEXT("RED_VETA mina=%d modo=%d"),Planeta.IsValid(),int(GetNetMode()));
	}
	// Acotar el ajuste al interior del mercado. El contorno global también se usa en Veta-9.
	if(bEstiloDibujado && GetNetMode()!=NM_DedicatedServer)
	{
		auto* SalaMercado=NewObject<UBoxComponent>(this,TEXT("VolumenLuzMercado"));
		SalaMercado->SetupAttachment(Raiz);
		SalaMercado->InitBoxExtent(FVector(Largo,Ancho,AltoParedes)*.5);
		SalaMercado->SetRelativeLocation(FVector(0,0,AltoParedes*.5));
		SalaMercado->SetCollisionResponseToAllChannels(ECR_Ignore);
		SalaMercado->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SalaMercado->SetGenerateOverlapEvents(false);
		SalaMercado->SetCanEverAffectNavigation(false);
		SalaMercado->SetHiddenInGame(true);
		SalaMercado->RegisterComponent();

		auto* AjusteMercado=NewObject<UPostProcessComponent>(this,TEXT("LuzMercado"));
		AjusteMercado->SetupAttachment(SalaMercado);
		AjusteMercado->bUnbound=false;
		AjusteMercado->Priority=16.f;
		AjusteMercado->BlendRadius=220.f;
		// Mantener legible la espalda del jugador al cruzar desde la cabina iluminada.
		AjusteMercado->BlendWeight=.62f;
		auto& LuzPuerto=AjusteMercado->Settings;
		LuzPuerto.bOverride_AutoExposureBias=true;
		LuzPuerto.AutoExposureBias=-.45f;
		LuzPuerto.bOverride_ColorGainHighlights=true;
		LuzPuerto.ColorGainHighlights=FVector4(1.f,.98f,.94f,.84f);
		LuzPuerto.bOverride_SceneColorTint=true;
		LuzPuerto.SceneColorTint=FLinearColor(.96f,.92f,.88f);
		AjusteMercado->RegisterComponent();
	}
	// El restaurante es un lugar aparte de la nave: plataforma, estacionamiento, autoservicio y muelle.
	if(bDecoracion && FMath::IsNearlyEqual(Largo,4800.f) && FMath::IsNearlyEqual(Ancho,2700.f)) Restaurante=ARestauranteJE::Crear(this);
	// Mercado de Puerto Madera. Acabados compartidos por la versión biselada y la recta.
	auto Pintura = [this](UInstancedStaticMeshComponent* M, FLinearColor Color)
	{
		Orbital::Tinte(M,Color);
		if (auto** Plano=MapaRectos.Find(M)) Orbital::Tinte(*Plano,Color);
	};
	Pintura(Suelo,FLinearColor(.275f,.143f,.085f));
	Pintura(Paredes,FLinearColor(.056f,.127f,.172f));
	Pintura(Decor[DMadera],FLinearColor(.125f,.052f,.038f));
	Pintura(Decor[DTapete],FLinearColor(.29f,.027f,.035f));
	Pintura(Decor[DHojas],FLinearColor(.035f,.34f,.205f));
	Pintura(Exhibidores,FLinearColor(.025f,.18f,.165f));
	Pintura(MostradorVentas,FLinearColor(.04f,.19f,.18f));
	Postproceso->Settings.ColorSaturation=FVector4(1.03f,1.05f,1.05f,1.f);
	Postproceso->Settings.VignetteIntensity=.26f;
	Postproceso->Settings.BloomIntensity=.49f;
	for (int32 I=0; I<Luces.Num(); ++I)
	{
		Luces[I]->SetLightColor(I%3==1 ? FLinearColor(1.f,.64f,.35f) : FLinearColor(.44f,.70f,1.f));
		Luces[I]->SetSourceRadius(33.f);
		Luces[I]->ContactShadowLength=.028f;
		Luces[I]->SetIntensity(IntensidadLuces*(I%3==1 ? 1.28f : .9f));
	}
	const float Fondo = Largo*.5f-GrosorParedes;
	const float RX = FMath::Max(300.f,FilasExhibidores*SeparacionExhibidores*.5f+100.f);
	const float RY = FMath::Max(300.f,ColumnasExhibidores*SeparacionExhibidores*.5f+100.f);
	Distrito::FKit KitInterior(this);
	if (bDecoracion && FMath::IsNearlyEqual(Largo,4800.f) && FMath::IsNearlyEqual(Ancho,2700.f)
		&& KitInterior.Preparar({TEXT("F9Firmamento"),TEXT("F9Viaducto"),TEXT("F9Deriva"),TEXT("F9Aurea"),TEXT("F9Acople"),TEXT("F9Mamparo"),TEXT("F9Bahia"),TEXT("F9Plancha"),TEXT("F9ArmaduraD"),TEXT("F9Techo"),TEXT("F9Carril"),TEXT("F9Expositor"),TEXT("F9Caja"),TEXT("F9Stock"),TEXT("F9Reserva"),TEXT("F9MarcoAcceso"),TEXT("F9HojaAcceso"),TEXT("F9Esclusa"),TEXT("F9Letrero"),TEXT("Tablon"),TEXT("Jardin")}))
	{
		auto Ocultar=[this](UInstancedStaticMeshComponent* Componente)
		{
			if(!Componente) return;
			Componente->SetHiddenInGame(true);
			if(auto** Plano=MapaRectos.Find(Componente)) (*Plano)->SetHiddenInGame(true);
		};
		for(auto* C : {Exhibidores.Get(),MostradorVentas.Get(),MostradorMisiones.Get(),Bodega.Get()}) Ocultar(C);
		for(int32 J=0;J<Decor.Num();++J)
			if(J!=DVidrio && J!=DHolo && J!=DPapel) Ocultar(Decor[J]);
		Ocultar(Paredes);
		// Las macetas y los muebles del prototipo ya no existen en esta distribución.
		for(auto* M : {Decor[DMadera].Get(),Decor[DMetal].Get(),Decor[DMetalCil].Get(),Decor[DMaceta].Get()})
		{
			if(!M) continue;
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if(auto** R=MapaRectos.Find(M)) (*R)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		for(int32 S : {-1,1})
		{
			for(int32 Y : {-1,1})
				if(S>0 && Y<0) Forja::Limite(this,FVector(1400,-1312,264),FVector(1300,24,528));
				else Forja::Limite(this,FVector(1224*S,1312*Y,264),FVector(1652,24,528));
			Forja::Limite(this,FVector(2310,S*610,54),FVector(17,690,108));
		}
		// La sonda de cámara debe topar con las hojas de la esclusa antes que con el casco.
		Forja::Limite(this,FVector(2345,-1100,190),FVector(68,425,380));
		Forja::Limite(this,FVector(-2345,1140,190),FVector(68,425,380));
		Forja::Limite(this,FVector(2317,0,209),FVector(102,566,418));
		auto PiezaF9=[&](const TCHAR* Id,double X,double Y,double Z=0.,float Giro=0.f,FVector Esc=FVector::OneVector)
		{
			KitInterior.Poner(Id,FVector(X,Y,Z),Giro,Esc);
		};
		if(!Restaurante.IsValid())
		{
		Forja::Orbita(KitInterior,this,false);
		TransporteF9=Forja::Movil(this,TEXT("F9Remolque"),FVector(3250,-1300,340));
		PlanetaF9=Forja::Movil(this,TEXT("F9Aurea"),FVector(4100,1200,620));
		SondaF9=Forja::Movil(this,TEXT("F9Sonda"),FVector::ZeroVector,.75f);
		}
		for(int32 I=0;I<10;++I)
		{
			const float X=-2160+480*I;
			for(int32 K=-2;K<=2;++K) PiezaF9(TEXT("F9Plancha"),X,528*K,1.12,0,FVector(480./499.,528./499.,1));
			PiezaF9(TEXT("F9Carril"),X,0,2.54,0,FVector(.96,1,1));
			if(bConTecho) PiezaF9(TEXT("F9Techo"),X,0,0,0,FVector(.96,1,1));
			for(int32 S : {-1,1}) if(S>0 || I!=6) PiezaF9(TEXT("F9Mamparo"),X,S*(I==4 || I==5 ? 1362 : 1324),0,S*90,FVector(1,.97,1));
		}
		{
			// El vano de 332 cm queda entre los arcos de 365 y 810.
			for(int S:{-1,1})
			{
				const float X=585+S*750;
				if(S>0 || !Restaurante.IsValid())
				{
					for(int J=0;J<3;++J)
						PiezaF9(TEXT("F9Mamparo"),X+S*22,-1540-460*J,0,S>0?0:180,FVector(1,.94,1));
					Forja::Limite(this,FVector(X,-2000,264),FVector(25,1380,528));
				}
				Forja::Limite(this,FVector(585+S*458,-1330,264),FVector(584,40,528));
				PiezaF9(TEXT("F9Mamparo"),585+S*458,-1360,0,90,FVector(1,1.18,1));
			}
			for(int I=-1;I<=1;++I)
			{
				const float X=585+I*500;
				// El tramo del centro es la ventanilla del autoservicio.
				const bool Ventanilla=!I && Restaurante.IsValid();
				if(!Ventanilla) PiezaF9(TEXT("F9Mamparo"),X,-2710,0,-90);
				for(int J=0;J<3;++J) PiezaF9(TEXT("F9Plancha"),X,-1545-450*J,1.12,0,FVector(1,.902,1));
				PiezaF9(TEXT("F9Techo"),X,-2000,0,0,FVector(1,.515,1));
				if(!Ventanilla)
				{
					PiezaF9(I?TEXT("F9Stock"):TEXT("F9Reserva"),X,-2640,0,-90,FVector(1,1.31,.92));
					Forja::Limite(this,FVector(X,-2590,238),FVector(423,115,476));
				}
				Forja::Luz(this,FVector(I==1?1290:X,-1970,353),I?FLinearColor(.55f,.78f,1):FLinearColor(1,.65f,.32f),128,730);
			}
			Forja::Limite(this,FVector(585,-2680,264),FVector(1500,36,528));
			Forja::Limite(this,FVector(585,-2000,-10),FVector(1500,1400,24));
			Forja::Limite(this,FVector(585,-2000,524),FVector(1500,1400,24));
			PiezaF9(TEXT("F9Letrero"),585,-1240,420,-90,FVector(1,.83,1));
			if(!Restaurante.IsValid())
			{
				PiezaF9(TEXT("F9Caja"),-65,-1990,0,180,FVector(1,1.55,1));
				Forja::Limite(this,FVector(-65,-1990,55),FVector(135,780,110));
			}
		}
		// Los dos lados de cada arco delimitan los huecos de estantes, jardines y bodega.
		constexpr float Ejes[]={365,810,1225,1435,1965};
		constexpr float EscalaPilar=.64f;
		constexpr float FondoArco=.911f;
		for(float S : {-1.f,1.f})
		{
			if(bConTecho) for(float X : Ejes)
			{
				PiezaF9(TEXT("F9ArmaduraD"),S*X,0,0,0,FVector(EscalaPilar,FondoArco,1));
				for(float Y : {-1.f,1.f})
				{
					const FVector Pie(S*X,Y*1266*FondoArco,0);
					Forja::Limite(this,Pie+FVector(0,0,48),FVector(104*EscalaPilar,122*FondoArco,96));
					Forja::Limite(this,Pie+FVector(0,0,222),FVector(98*EscalaPilar,104*FondoArco,252));
				}
			}
			for(int32 K=0;K+1<UE_ARRAY_COUNT(Ejes);++K)
			{
				const float X=S*(Ejes[K]+Ejes[K+1])*.5f;
				const float Hueco=Ejes[K+1]-Ejes[K]-110*EscalaPilar-20;
				for(float Y : {-1.f,1.f})
				{
					if(bMostrarBodega && Y>0 && S>0 && K==3) continue;
					if(Y<0 && S>0 && K==0) continue;
					if(K==2)
					{
						const float Tam=Hueco/228.f;
						PiezaF9(TEXT("Jardin"),X,Y*1195,3,0,FVector(Tam));
						Forja::Limite(this,FVector(X,Y*1195,3+40*Tam),FVector(90,90,80)*Tam);
						continue;
					}
					const float AnchoEstante=FMath::Min(Hueco,354.f);
					const bool Stock=Y>0 ? K==1 : K!=1;
					PiezaF9(Stock ? TEXT("F9Stock") : TEXT("F9Reserva"),X,Y*1281,0,Y*90,FVector(1,AnchoEstante/313.f,1));
					Forja::Limite(this,FVector(X,Y*1231,262),FVector(AnchoEstante,100,524));
				}
			}
		}
		for(float S : {-1.f,1.f})
		{
			PiezaF9(TEXT("F9Bahia"),2359,S*610,0,0,FVector(1,.697,1));
			PiezaF9(TEXT("F9Mamparo"),2418,S*1125,0,0,FVector(1,.92,1));
			PiezaF9(TEXT("F9Mamparo"),-2418,S*1070,0,180,FVector(1,1.1,1));
			for(float Y : {413.f,764.f}) PiezaF9(TEXT("F9Mamparo"),-2409,S*Y,0,180,FVector(1,.743,1));
			PiezaF9(TEXT("F9Stock"),2335,S*145,0,0,FVector(.70,.937,.79));
			Forja::Luz(this,FVector(1980,S*224,274),FLinearColor(1,.58f,.26f),87,550);
			Forja::Luz(this,FVector(-172,S*808,325),FLinearColor(.56f,.81f,1),74,598);
		}
		// La esclusa central se separa en marco y hojas. Las otras dos son portales.
		PiezaF9(TEXT("F9MarcoAcceso"),-2359,0,0,180);
		for(int I=0;I<2;++I)
		{
			auto* Hoja=Forja::Movil(this,TEXT("F9HojaAcceso"),FVector::ZeroVector);
			if(!Hoja) continue;
			Hoja->SetRelativeRotation(FRotator(0,180,0));
			Hoja->SetRelativeScale3D(FVector(1,I==0 ? 1 : -1,1));
			HojasAcceso[I]=Hoja;
			for(int J=0;J<4;++J) PuertaTienda[4*I+J]->SetHiddenInGame(true);
		}
		// Colisiones de la distribución nueva, con el mismo origen y tamaño de los muebles.
		Forja::Limite(this,FVector(2150,0,55),FVector(128,501,110));
		Forja::Limite(this,FVector(0,1100,55),FVector(308,128,110));
		Forja::Limite(this,FVector(0,-1301,128),FVector(310,60,256));
		for(int J=0;J<NumExhibidores();++J)
			Forja::Limite(this,LocalExhibidor(J)+FVector(0,0,49),FVector(104,104,98));
		// Se retira también el bloqueo de las cajas antiguas.
		Bodega->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if(auto** PlanoBodega=MapaRectos.Find(Bodega.Get())) (*PlanoBodega)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if(Restaurante.IsValid())
		{
			// La nave está afuera, en el muelle: aquí queda la pared.
			PiezaF9(TEXT("F9Mamparo"),2365,-1100,0,0,FVector(1,.92,1));
			CartelComputadora->SetVisibility(false);
			MontarComedor();
		}
		else PiezaF9(TEXT("F9Esclusa"),2359,-1100);
		PiezaF9(TEXT("F9Esclusa"),-2359,1140,0,180);
		PiezaF9(TEXT("F9Mamparo"),2365,0,0,0,FVector(1,1.13,1));
		PiezaF9(TEXT("F9Caja"),2150,0);
		PiezaF9(TEXT("F9Caja"),0,1100,0,90,FVector(1,.615,1));
		PiezaF9(TEXT("Tablon"),0,-1301);
		PiezaF9(TEXT("F9Letrero"),2070,0,417);
		PiezaF9(TEXT("F9Letrero"),0,1230,425,90);
		PiezaF9(TEXT("F9Letrero"),0,-1255,430,-90,FVector(1,1.19,1));
		CartelVentas->SetRelativeLocation(FVector(2041,0,417));
		CartelComputadora->SetRelativeLocation(FVector(2302,-1100,345));
		CartelComputadora->SetWorldSize(57.f);
		CartelEntrenamiento->SetRelativeLocation(FVector(-2302,1120,345));
		CartelEntrenamiento->SetWorldSize(34.f);
		CartelMisiones->SetRelativeLocation(FVector(0,1202,425));
		CartelTablero->SetRelativeLocation(FVector(0,-1227,430));
		for(int32 J=0;J<NumExhibidores();++J)
			KitInterior.Poner(TEXT("F9Expositor"),LocalExhibidor(J));
		if(bMostrarBodega)
		{
			bPanelesBodega=true;
			const FVector Centro=(LocalJaula(0)+LocalJaula(1))*.5;
			PiezaF9(TEXT("F9Letrero"),Centro.X,Centro.Y+35,308,90);
			CartelBodega->SetRelativeLocation(Centro+FVector(0,7,308));
			CartelBodega->SetRelativeRotation(FRotator(0,-90,0));
			CartelBodega->SetWorldSize(42);
			Forja::Luz(this,Centro+FVector(0,-145,260),FLinearColor(.56f,.91f,1.f),75,450);
			Orbital::FLote PlacaJaula(this,TEXT("Grafito"),FLinearColor(.018f,.035f,.06f));
			Orbital::FLote Acero(this,TEXT("Metal"),FLinearColor(.09f,.16f,.23f));
			Orbital::FLote Borde(this,TEXT("Oro"),FLinearColor(.91f,.39f,.08f),.22f);
			Orbital::FLote Indicador(this,TEXT("Papel"),FLinearColor(.04f,.88f,.73f),1.7f);
			for(int32 J=0;J<NumJaulas;++J)
			{
				const FVector P=LocalJaula(J);
				Forja::Limite(this,P+FVector(0,0,74),FVector(156,136,148));
				Acero.Pieza(P+FVector(0,0,10),FVector(156,136,16));
				Acero.Pieza(P+FVector(0,63,80),FVector(150,8,130));
				Acero.Pieza(P+FVector(0,0,141),FVector(156,136,14));
				for(int S : {-1,1})
				{
					Acero.Pieza(P+FVector(70*S,-58,77),FVector(11,12,128));
					Borde.Pieza(P+FVector(70*S,-65,77),FVector(6,3,108));
					for(int K=-1;K<=1;++K) Acero.Pieza(P+FVector(70*S,29*K,77),FVector(6,5,124));
				}
				Indicador.Pieza(P+FVector(0,-69,141),FVector(115,3,4));
				Borde.Pieza(P+FVector(0,-69,11),FVector(140,3,5));
				Indicador.Orbita(P+FVector(0,0,19),47,47,2,24);
				PlacaJaula.Pieza(P+FVector(0,-56,193),FVector(191,10,74));
				EtiquetasJaulas[J]->SetRelativeRotation(FRotator(0,-90,0));
				EtiquetasJaulas[J]->SetRelativeLocation(P+FVector(0,-65,193));
			}
			PlacaJaula.Terminar(); Acero.Terminar(); Borde.Terminar(); Indicador.Terminar();
		}
		// Desplazar el holograma del mostrador para que el empleado siga visible.
		if(Decor[DHolo]->GetInstanceCount()>0)
		{
			FTransform Esfera;
			Decor[DHolo]->GetInstanceTransform(0,Esfera);
			if(FMath::Abs(Esfera.GetLocation().Y-1100.f)<20.f)
			{
				Esfera.AddToTranslation(FVector(92,0,12));
				Esfera.SetScale3D(Esfera.GetScale3D()*.76f);
				Decor[DHolo]->UpdateInstanceTransform(0,Esfera,false,true,true);
			}
		}
		for(float LadoMuro : {-1.f,1.f})
		{
			auto* Aplique=NewObject<UPointLightComponent>(this);
			Aplique->SetupAttachment(GetRootComponent());
			Aplique->SetRelativeLocation(FVector(0,LadoMuro*990,332));
			Aplique->SetIntensityUnits(ELightUnits::Candelas);
			Aplique->SetIntensity(33.f);
			Aplique->SetLightColor(FLinearColor(1.f,.71f,.46f));
			Aplique->SetAttenuationRadius(608.f);
			Aplique->SetSourceRadius(45.f);
			Aplique->SetCastShadows(false);
			Aplique->RegisterComponent();
		}
		KitInterior.Montar();
		// Piso pulido. El plano va a ras de la cara superior de las planchas.
		if(auto* Plancha=Distrito::Buscar(TEXT("F9Plancha")))
			AEspejoJE::Crear(this,FVector(0,0,1.12+Plancha->GetBoundingBox().Max.Z),FVector2D(4800,2700),528.f,5200.f,60.f);
	}
	else
	{
		Orbital::FLote Laton(this,TEXT("Oro"),FLinearColor(.86f,.41f,.115f),.11f);
		Orbital::FLote Jade(this,TEXT("Papel"),FLinearColor(.035f,.72f,.52f),.95f);
		Orbital::FLote Seda(this,TEXT("Tapete"),FLinearColor(.245f,.017f,.024f));
		Orbital::FLote Indigo(this,TEXT("Tapete"),FLinearColor(.025f,.078f,.125f));
		Laton.Orbita(FVector(-100,0,2.3),RX-14,RY-14,5);
		Laton.Orbita(FVector(-100,0,2.3),RX-27,RY-27,2);
		for(int32 K=0;K<32;++K)
		{
			const float A=K*PI/16.f;
			Laton.Pieza(FVector(-100+(RX-46)*FMath::Cos(A),(RY-46)*FMath::Sin(A),2.4),FVector(K%4 ? 8:18,8,.4),FRotator(0,45+K*11.25f,0));
		}
		for(int32 I=0;I<NumExhibidores();++I)
		{
			const float X=-100.f+(I/FMath::Max(1,ColumnasExhibidores)-(FilasExhibidores-1)*.5f)*SeparacionExhibidores;
			const float Y=(I%FMath::Max(1,ColumnasExhibidores)-(ColumnasExhibidores-1)*.5f)*SeparacionExhibidores;
			Laton.Pieza(FVector(X,Y,85),FVector(109,109,4));
			Jade.Orbita(FVector(X,Y,101.4),26,26,2.5f,20);
			Laton.Orbita(FVector(X,Y,169.3),24,24,4,20);
			for(float Lado : {-1.f,1.f}) Laton.Pieza(FVector(X,Y+25*Lado,132),FVector(3,3,63));
		}
		// Noren sobre el mostrador y cintas por encima de la línea de visión.
		for (int32 I=-4;I<=4;++I)
		{
			const float Y=I*76.f;
			const float H=74.f+8.f*FMath::Abs(I);
			const float Z=379.f-H*.5f;
			(I%2 ? Indigo : Seda).Pieza(FVector(Fondo-310,Y,Z),FVector(5,73,H));
			Laton.Pieza(FVector(Fondo-314,Y,384-H),FVector(2,71,3));
			Laton.Pieza(FVector(Fondo-314,Y,Z+2),FVector(2,22,22),FRotator(0,0,45));
		}
		Laton.Pieza(FVector(Fondo-310,0,380),FVector(12,730,9));
		for(float Signo : {-1.f,1.f})
		{
			for(int32 I=0;I<12;++I)
			{
				const float X=(I-5.5f)*Largo/13.f;
				const float Y=Signo*Ancho*.34f;
				const float Z=AltoParedes-85.f-42.f*FMath::Abs(FMath::Sin(I*PI/4));
				Laton.Pieza(FVector(X,Y,(Z+AltoParedes)*.5f),FVector(3,3,AltoParedes-Z));
				(I%3 ? Indigo : Seda).Pieza(FVector(X,Y,Z-42),FVector(69,4,84));
				Laton.Pieza(FVector(X,Y,Z-76),FVector(70,6,4));
				Laton.Pieza(FVector(X,Y,Z-39),FVector(25,6,25),FRotator(45,0,0));
			}
			const float Y=Signo*Ancho*.216f;
			for(float X=RX+40; X<Fondo-400; X+=150)
			{
				Laton.Pieza(FVector(X,Y,.45),FVector(124,4,.6));
				Jade.Pieza(FVector(X+74,Y,.45),FVector(9,9,.65),FRotator(0,45,0));
			}
		}
			// La misma crujía de las vigas existentes marca el ritmo de los faroles y las ménsulas.
		Orbital::FLote Laca(this,TEXT("MaderaOscura"),FLinearColor(.235f,.032f,.017f),.09f);
		Orbital::FLote PapelRojo(this,TEXT("Papel"),FLinearColor(1.f,.067f,.014f),1.85f);
		Orbital::FLote PapelOcre(this,TEXT("Papel"),FLinearColor(1.f,.49f,.12f),2.25f);
		UStaticMesh* CilFarol=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		if(CilFarol) { PapelRojo.M->SetStaticMesh(CilFarol); PapelOcre.M->SetStaticMesh(CilFarol); }
		auto FarolColgante=[&](FVector P,float Altura,bool Claro)
		{
			Laton.Trazo(P+FVector(0,0,55),P+FVector(0,0,Altura),3,3);
			for(int32 J=-4;J<=4;++J)
			{
				const float Diam=76.f-1.65f*J*J;
				(Claro ? PapelOcre : PapelRojo).Pieza(P+FVector(0,0,J*11),FVector(Diam,Diam,10.1f));
			}
			for(float S : {-1.f,1.f})
			{
				Indigo.Pieza(P+FVector(0,0,S*51),FVector(46,46,9),FRotator(0,45,0));
				Laton.Pieza(P+FVector(0,0,S*56),FVector(38,38,4),FRotator(0,45,0));
			}
			Seda.Pieza(P-FVector(0,0,78),FVector(9,9,40));
			Laton.Pieza(P-FVector(0,0,67),FVector(12,12,10));
		};
		if(bConTecho)
		{
			const float Borde=Ancho*.5f-GrosorParedes;
			for(float S : {-1.f,1.f})
			{
				const float H=AltoParedes;
				Laca.Pieza(FVector(0,S*(Borde-58),H-57),FVector(Fondo*2,94,81));
				Laton.Pieza(FVector(0,S*(Borde-107),H-87),FVector(Fondo*2,6,8));
				Indigo.Pieza(FVector(0,S*402,H-29),FVector(Fondo*2,53,48));
				Laton.Pieza(FVector(0,S*402,H-56),FVector(Fondo*2,38,6));
				int32 N=0;
				for(float X=-Largo*.5f+300;X<Largo*.5f-100;X+=400,++N)
				{
					if(FMath::Abs(X)>370.f) for(int32 K=0;K<3;++K)
					{
						Laca.Pieza(FVector(X,S*(Borde-78-42*K),H-165+41*K),FVector(76+24*K,145+84*K,39));
						Laton.Pieza(FVector(X,S*(Borde-152-84*K),H-165+41*K),FVector(58+24*K,6,26));
					}
					if(FMath::Abs(X)>370.f) Laca.Trazo(FVector(X,S*(Borde-38),H-234),FVector(X,S*(Borde-366),H-46),34,29);
					Laton.Pieza(FVector(X,S*402,H-42),FVector(59,69,43));
					FarolColgante(FVector(X,S*(N%2 ? 713 : 402),H-(N%2 ? 196 : 156)),N%2 ? 164 : 116,N%3==1);
				}
			}
		}
		// Enmarcar el letrero de ventas dejando la cara y la zona de interacción despejadas.
		for(float S : {-1.f,1.f})
		{
			for(int32 K=0;K<2;++K)
			{
				const float X=Fondo-315+K*260,Y=S*378;
				Laca.Pieza(FVector(X,Y,194),FVector(43,43,388));
				for(float Z : {22.f,72.f,316.f,365.f}) Laton.Pieza(FVector(X,Y,Z),FVector(52,52,12));
				Laca.Trazo(FVector(X,Y,274),FVector(X,S*495,386),22,19);
			}
			FarolColgante(FVector(Fondo-388,S*446,288),136,false);
			for(int32 I=0;I<9;++I)
			{
				const float Y=S*(468+I*16);
				Laton.Pieza(FVector(Fondo-17,Y,252),FVector(8,5,466));
			}
			// Orla de la pasarela, a ras del entarimado y por debajo del tapete ovalado.
			Laton.Pieza(FVector(0,S*176,2.55),FVector(2*Fondo-24,5,.29));
			Indigo.Pieza(FVector(0,S*196,2.47),FVector(2*Fondo-24,33,.25));
			for(float X=-Fondo+65;X<Fondo;X+=92)
			{
				for(float Giro : {-45.f,45.f})
				{
					Laton.Pieza(FVector(X,S*146,2.85),FVector(29,2,.25),FRotator(0,Giro,0));
					Indigo.Pieza(FVector(X+46,S*146,2.83),FVector(38,4,.25),FRotator(0,Giro,0));
				}
				Laton.Pieza(FVector(X,S*196,2.82),FVector(16,16,.22),FRotator(0,45,0));
				Laton.Pieza(FVector(X+46,S*196,2.81),FVector(53,3,.22));
			}
		}
		for(int32 I=-17;I<=17;++I)
		{
			const float Y=I*31.f, Elev=53*FMath::Pow(FMath::Abs(I)/17.f,4.f);
			Indigo.Trazo(FVector(Fondo-423,Y,402+Elev),FVector(Fondo-86,Y,495),32,26);
			Laton.Trazo(FVector(Fondo-427,Y,416+Elev),FVector(Fondo-86,Y,509),3,4);
			Laca.Pieza(FVector(Fondo-428,Y,396+Elev),FVector(18,32,27));
			Laton.Pieza(FVector(Fondo-438,Y,388+Elev),FVector(5,32,5));
		}
		Seda.Pieza(FVector(0,0,2.43),FVector(2*Fondo-24,348,.24));
		Laca.Terminar(); PapelRojo.Terminar(); PapelOcre.Terminar();

		Indigo.Pieza(FVector(Fondo-449,0,451),FVector(21,362,94));
		for(float S : {-1.f,1.f})
		{
			Laton.Pieza(FVector(Fondo-462,0,451+S*45),FVector(5,366,5));
			Laton.Pieza(FVector(Fondo-462,S*178,451),FVector(5,5,94));
			Laton.Pieza(FVector(Fondo-463,S*143,451),FVector(6,26,26),FRotator(0,0,45));
			const float Y=S*(Ancho*.5f-250);
			for(int32 J=0;J<3;++J)
			{
				Indigo.Pieza(FVector(Fondo-34-J*14,Y,396-J*12),FVector(64,329+J*33,11));
				Laton.Pieza(FVector(Fondo-68-J*14,Y,397-J*12),FVector(5,329+J*33,5));
			}
		}
		CartelVentas->SetRelativeLocation(FVector(Fondo-471,0,451));
		Laton.Terminar(); Jade.Terminar(); Seda.Terminar(); Indigo.Terminar();
	}
	// Polen bajo los faroles. Un lote sin sombras, sin colisión y sin consumo de azar de la partida.
	Orbital::FLote Motas(this,TEXT("Papel"),FLinearColor(1.f,.56f,.14f),2.6f);
	FRandomStream Semillas(384);
	for(int32 I=0;I<108;++I)
	{
		const FVector Centro=PosLampara(I%6,Largo,Ancho,AltoParedes);
		const FVector P=Centro+FVector(Semillas.FRandRange(-315,315),Semillas.FRandRange(-305,305),Semillas.FRandRange(-335,-40));
		Motas.Pieza(P,FVector(Semillas.FRandRange(.6f,2.3f)),FRotator(0,35,45));
	}
	Motas.Terminar();
	MotasOrbitales=Motas.M;
	MotasOrbitales->SetCullDistances(900,1700);
	AmbienteBase=MoveTemp(Motas.Piezas);
	AmbienteActual=AmbienteBase;
	for(int32 I=0; I<Decor[DHojas]->GetInstanceCount(); ++I)
	{
		FTransform BaseHoja;
		Decor[DHojas]->GetInstanceTransform(I,BaseHoja);
		FollajeBase.Add(BaseHoja);
	}
	// Faroles del mostrador y luz rasante sobre la entrada. Atenuación local en candelas.
	for(float Lado : {-1.f,1.f})
	{
		auto* L=NewObject<UPointLightComponent>(this);
		L->SetupAttachment(GetRootComponent());
		L->SetRelativeLocation(FVector(Fondo-402,Lado*446,290));
		L->SetCastShadows(false);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(38);
		L->SetAttenuationRadius(535);
		L->SetSourceRadius(40);
		L->SetUseTemperature(true);
		L->SetTemperature(3300.f);
		L->RegisterComponent();
	}

	// La mercancía de demostración solo existe en sesiones sin guardado.
	if (FParse::Param(FCommandLine::Get(),TEXT("PruebaMuestras")) || FParse::Param(FCommandLine::Get(),TEXT("FotosDistrito")))
		RepartirMuestras();
	if(!PatrullaRed){CrearContratos();CrearHud();}
	CrearEmpleado();

	// La nave del jugador es un lugar aparte: se crea lejos de la tienda y se llega por la puerta del fondo.
	if (!Base.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Donde = GetActorTransform().TransformPosition(FVector(Largo + 8000.f, 0.f, 4000.f));
		Base = GetWorld()->SpawnActor<ANaveBase>(ANaveBase::StaticClass(), Donde, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	}

	if(bDecoracion && Largo==4800 && Ancho==2700)
	{
		DespejarCocina();
		MontarCocina();
	}
	// Primera versión: todo gastado. El aspecto cuidado de siempre es el nivel 1.
	if(ARestauranteJE::NivelLocal()==0 && Restaurante.IsValid()) ARestauranteJE::Envejecer(this,.25f,.45f);
	if(ARestauranteJE::NivelNave()==0 && Restaurante.IsValid()) ARestauranteJE::Envejecer(Base.Get(),.32f,.6f);
	if(PatrullaRed)
	{
		if(Decor.IsValidIndex(DCriatura)) Decor[DCriatura]->SetVisibility(false);
		// En red la tienda no ejecuta Tick: la puerta queda abierta porque la nave está afuera.
		if(Restaurante.IsValid()) AperturaPuerta=1.f;
		ColocarPuertaTienda();
		PintarCartelTienda();
		AActor* Afuera=Restaurante.Get();
		AActor* Reparto=Afuera ? Restaurante->NaveDelMuelle() : nullptr;
		for(AActor* ZonaRed : {static_cast<AActor*>(this),static_cast<AActor*>(Base.Get()),Afuera,Reparto})
		{
			if(!ZonaRed) continue;
			ZonaRed->SetNetAddressable();
			TInlineComponentArray<UPrimitiveComponent*> Partes(ZonaRed);
			for(auto* Parte:Partes) if(Parte->IsCollisionEnabled()) Parte->SetNetAddressable();
		}
		return;
	}
	// Personaje Filo: el kit va en el jugador. Afuera de la entrada hay una zona de prueba con monstruos.
	if (APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		// Si el inicio del mapa está sobre un expositor, buscar un tramo libre del pasillo.
		const FVector LocalInicio=GetActorTransform().InverseTransformPosition(Jugador->GetActorLocation());
		if (FMath::Abs(LocalInicio.X+100)<RX && FMath::Abs(LocalInicio.Y)<RY && FMath::Abs(LocalInicio.Z)<AltoParedes
			&& !FParse::Param(FCommandLine::Get(),TEXT("PruebaFilo")) && !FParse::Param(FCommandLine::Get(),TEXT("PruebaVistas")))
		{
			for(int32 I=0;I<5;++I)
			{
				const FVector Inicio=PuntoLocal(FVector(-RX-520-I*120,0,Jugador->GetSimpleCollisionHalfHeight()+3));
				if (-RX-520-I*120 < -Fondo+100) break;
				if (Jugador->TeleportTo(Inicio,Jugador->GetActorRotation(),false,false)) break;
			}
		}
		if (!Jugador->FindComponentByClass<UKitFilo>())
		{
			UKitFilo* Kit = NewObject<UKitFilo>(Jugador, TEXT("KitFilo"));
			TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
			Kit->Bloqueado = [Yo]() { return Yo.IsValid() && (Yo->Terminal.IsValid() || Yo->Viajando()); };
			using EZona = UKitFilo::EZona;
			Kit->Zona = [Yo, Peon = TWeakObjectPtr<APawn>(Jugador)]()
			{
				if (!Yo.IsValid() || !Peon.IsValid()) return EZona::Tienda;
				const FVector Pos = Peon->GetActorLocation();
				if (Yo->Sala.IsValid() && FVector::Dist(Pos, Yo->Sala->GetActorLocation()) < 2500) return EZona::Sala;
				if (Yo->Base.IsValid() && FVector::Dist(Pos, Yo->Base->GetActorLocation()) < 3200) return EZona::Nave;
				if (Yo->Planeta.IsValid() && FVector::Dist(Pos, Yo->Planeta->GetActorLocation()) < 26000) return EZona::Veta;
				if (Yo->Saldo.IsValid() && Yo->Saldo->Contiene(Pos)) return EZona::Veta;
				return EZona::Tienda;
			};
			Kit->PuntoReaparicion = [Yo](EZona Lugar)
			{
				if (!Yo.IsValid()) return FTransform::Identity;
				if (Lugar == EZona::Sala && Yo->Sala.IsValid())
				{
					Yo->Sala->ReiniciarMonstruos();
					return FTransform(Yo->Sala->GiroLlegada(), Yo->Sala->PuntoLlegada());
				}
				if (const APlanetaJE* Aqui = Yo->PlanetaActual(); Lugar == EZona::Veta && Aqui)
					return FTransform(Aqui->GiroLlegada(), Aqui->PuntoLlegada());
				if (Lugar == EZona::Veta && Yo->Planeta.IsValid())
					return FTransform(Yo->Planeta->GiroLlegada(), Yo->Planeta->PuntoLlegada());
				if (Lugar == EZona::Nave && Yo->Base.IsValid())
					return FTransform(Yo->Base->GiroLlegada(), Yo->Base->PuntoLlegada());
				return FTransform(Yo->GetActorRotation(), Yo->PuntoLocal(FVector(-Yo->Largo*.5f+675.f, 0, 110)));
			};
			Kit->RegisterComponent();
		}
		LeerEconomia(Jugador);
		RotularCocina(FaseSolo,0,PlatoSolo);
	}
	// Sala de entrenamiento: un lugar aparte (como la nave) con monstruos de prueba.
	if (!Sala.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Donde = GetActorTransform().TransformPosition(FVector(0.f, Ancho + 9000.f, 4000.f));
		Sala = GetWorld()->SpawnActor<ASalaEntrenamiento>(ASalaEntrenamiento::StaticClass(), Donde, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	}
	// Veta-9 (planeta de las minas) y la escena del viaje: lugares aparte, lejos de todo.
	if (!Planeta.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Donde = GetActorTransform().TransformPosition(FVector(-6000.f, -(Ancho + 30000.f), 4000.f));
		Planeta = GetWorld()->SpawnActor<APlanetaMinas>(APlanetaMinas::StaticClass(), Donde, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	}
	if (!Saldo.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Saldo = GetWorld()->SpawnActor<APlanetaSaldo>(APlanetaSaldo::StaticClass(), GetActorTransform().TransformPosition(FVector(-6000.f, 70000.f, 4000.f)), FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	}
    if(Planeta.IsValid() && bGuardarEconomia && GConfig)
    {
        int32 Paso=0;
        GConfig->GetInt(SeccionEconomia,TEXT("HistoriaN9"),Paso,GGameUserSettingsIni);
        Planeta->FijarHistoria(Paso);
    }
	if (!Viaje.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Donde = GetActorTransform().TransformPosition(FVector(30000.f, 30000.f, 30000.f));
		Viaje = GetWorld()->SpawnActor<AViajeNave>(AViajeNave::StaticClass(), Donde, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params);
	}
	// La tienda empieza cerrada: abre la puerta para que entren clientes.
	bTiendaAbierta = bEmpiezaAbierta;
	AperturaPuerta = bTiendaAbierta ? 1.f : 0.f;
	ColocarPuertaTienda();
	PintarCartelTienda();

	// En el juego las jaulas empiezan vacias: el bicho de adorno es solo para el editor.
	if (Decor.IsValidIndex(DCriatura))
	{
		Decor[DCriatura]->SetVisibility(false);
	}

	// Tecla E = "Usar". Se crea aqui con Enhanced Input para no depender de assets.
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	AccionUsar = NewObject<UInputAction>(this, TEXT("AccionUsar"));
	AccionUsar->ValueType = EInputActionValueType::Boolean;
	ContextoUsar = NewObject<UInputMappingContext>(this, TEXT("ContextoUsar"));
	ContextoUsar->MapKey(AccionUsar, EKeys::E);
	if (ULocalPlayer* LP = PC->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->AddMappingContext(ContextoUsar, 10);
		}
	}
	EnableInput(PC);
	if (UEnhancedInputComponent* Teclas = Cast<UEnhancedInputComponent>(InputComponent))
	{
		Teclas->BindAction(AccionUsar, ETriggerEvent::Started, this, &ANaveTiendaBlockout::AlPresionarUsar);
	}

	// Capturas automaticas de la nave (UnrealEditor.exe JeanErick.uproject -game -FotosNave): bahia, compra con
	// animacion de instalacion, panel de mejoras y consola. Quedan en Saved/FotosNave y el juego se cierra solo.
	FString DirectorioVeta;
#include "PruebaNido.inl"
#include "PruebaPelea.inl"
	if(FParse::Param(FCommandLine::Get(),TEXT("ValidarVeta")) && FParse::Value(FCommandLine::Get(),TEXT("UserDir="),DirectorioVeta) && Planeta.IsValid() && Base.IsValid())
	{
		auto* PCV=GetWorld()->GetFirstPlayerController();
		APawn* P=PCV->GetPawn();
		Base->FijarMundoActual(ANaveBase::MundoMinas);
		Planeta->MostrarNave(true);
		auto Ir=[this,PCV,P](FVector Local,float Yaw){
			P->TeleportTo(Planeta->GetActorTransform().TransformPosition(Local+FVector(0,0,106)),FRotator(0,Yaw,0));
			PCV->SetControlRotation(FRotator(-13,Yaw,0));
		};
        if(FParse::Param(FCommandLine::Get(),TEXT("PruebaHistoria")))
        {
            if(FParse::Param(FCommandLine::Get(),TEXT("HistoriaEN"))) FOpcionesJE::Get().bIngles=true;
            Despues(1.f,[this,P](){Planeta->ProbarHistoria(P);});
        }
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("MorralQA")))
		{
			// Recoger sin parar, soltar a mano sin que vuelva solo, cupo y pérdida al morir.
			Planeta->FijarPacifico(true);
			auto* K=P->FindComponentByClass<UKitFilo>();
			auto Poner=[this,P](const TCHAR* Nombre,int32 Precio)
			{
				if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>(P->GetActorLocation()+P->GetActorForwardVector()*95.f,FRotator::ZeroRotator))
					M->Configurar(Nombre,Precio,MallaCubo.Get(),nullptr,FVector(.32,.32,.38),true);
			};
			Despues(1.f,[Ir](){Ir(FVector(-1950,280,0),0);});
			Despues(2.f,[this](){UE_LOG(LogTemp,Display,TEXT("MORRAL_QA suelo ok=%d"),Morral.X==1); FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Morral.png"),true,false);});
			Despues(2.3f,[Poner](){for(int I=0;I<7;++I) Poner(I%2?TEXT("Huevo de bicho"):TEXT("Brasa de fundidor"),55);});
			Despues(4.f,[this](){UE_LOG(LogTemp,Display,TEXT("MORRAL_QA cupo ok=%d total=%d"),EnMorral()==CupoMorral,EnMorral());});
			Despues(4.2f,[K](){if(K) K->Morir();});
			Despues(5.2f,[this,K](){
				UE_LOG(LogTemp,Display,TEXT("MORRAL_QA muerte ok=%d muerto=%d"),EnMorral()==0,K && K->EstaMuerto());
				GEngine->Exec(GetWorld(),TEXT("quit"));
			});
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PicadaAnillosQA")))
		{
			Planeta->FijarPacifico(false);
			auto Blancos=MakeShared<TArray<TWeakObjectPtr<AMonstruoPrueba>>>();
			auto Vidas=MakeShared<TArray<float>>();
			auto* K=P->FindComponentByClass<UKitFilo>();
			const FTransform M=Planeta->GetActorTransform();
			// Sector 6 de los dos anillos. Misma vertical, 18,8 m de separación.
			Despues(.7f,[this,P,K,Ir,PCV,Blancos,Vidas,M](){
				if(!K || !Cast<ACharacter>(P)) return;
				K->ElegirArcher(false);
				K->Invulnerable=6.f;
				Ir(FVector(8450,-4860,3620+390),0);
				auto* Movimiento=CastChecked<ACharacter>(P)->GetCharacterMovement();
				Movimiento->StopMovementImmediately();
				Movimiento->SetMovementMode(MOVE_Falling);
				PCV->SetControlRotation(FRotator(-24,0,0));
				for(double Z : {3620.,1740.})
				{
					const FVector Lugar=M.TransformPosition(FVector(8680,-4860,Z));
					auto* Rival=GetWorld()->SpawnActor<AMonstruoPrueba>(Lugar,FRotator(0,180,0));
					if(!Rival) continue;
					Rival->PausarHostilidad(false);
					Rival->SetActorTickEnabled(false);
					Rival->SetActorLocation(Lugar);
					Blancos->Add(Rival);
					Vidas->Add(Rival->VidaActual());
				}
			});
			Despues(.8f,[K](){ if(K) K->bPruebaMantenerF=true; });
			Despues(.92f,[K](){ if(K) K->bPruebaMantenerF=false; });
			Despues(1.08f,[this](){ FotoViaje(TEXT("PicadaAnillos")); });
			Despues(1.42f,[this](){ FotoViaje(TEXT("PicadaGolpe")); });
			Despues(2.7f,[this,P,M,K,Blancos,Vidas](){
				const FVector Lugar=M.InverseTransformPosition(P->GetActorLocation());
				bool Ok=K && K->CdPicada>0 && Blancos->Num()==2 && FMath::Abs(Lugar.Z-3720)<40
					&& CastChecked<ACharacter>(P)->GetCharacterMovement()->IsMovingOnGround();
				for(int32 I=0;I<Blancos->Num();++I)
				{
					auto* Rival=(*Blancos)[I].Get();
					if(!Rival || Rival->IsHidden() || !Rival->EstaVivo()){ Ok=false; continue; }
					const float Dano=(*Vidas)[I]-Rival->VidaActual();
					Ok &= I==0 ? Dano>0 : Dano==0;
					UE_LOG(LogTemp,Display,TEXT("PICADA_ANILLO nivel=%d dano=%.1f"),I,Dano);
				}
				UE_LOG(LogTemp,Display,TEXT("PICADA_ANILLO_FIN lugar=%s ok=%d"),*Lugar.ToString(),int(Ok));
				FotoViaje(TEXT("PicadaPiso"));
			});
			Despues(3.5f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("HuevoViaQA")))
		{
			Planeta->FijarPacifico(true);
			Despues(.7f,[Ir,PCV](){
				Ir(FVector(650,100,5),0);
				PCV->SetControlRotation(FRotator(-24,0,0));
			});
			Despues(1.65f,[this](){FotoViaje(TEXT("HuevoVia"));});
			Despues(2.f,[this,Ir](){
				for(auto M:Planeta->RecursosVeta)
				{
					if(!M.IsValid() || M->Nombre!=TEXT("Huevo de bicho")) continue;
					const FVector Pos=Planeta->GetActorTransform().InverseTransformPosition(M->GetActorLocation());
					if(FMath::Abs(Pos.X-1000)>350) continue;
					UE_LOG(LogTemp,Display,TEXT("HUEVO_VIA pos=%s"),*Pos.ToString());
					Ir(FVector(Pos.X-130,Pos.Y,5),0);
					break;
				}
			});
			Despues(2.8f,[this](){bPidioUsar=true;});
			Despues(3.4f,[this](){
				UE_LOG(LogTemp,Display,TEXT("HUEVO_VIA tomado=%d"),int(Cargada.IsValid() && Cargada->Nombre==TEXT("Huevo de bicho")));
				FotoViaje(TEXT("HuevoMano"));
			});
			Despues(4.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("MinasTiempoQA")))
		{
			Planeta->FijarPacifico(true);
			auto* KitQA=P->FindComponentByClass<UKitFilo>();
			if(KitQA)
			{
				for(int I=0;I<5;++I)
				{
					const float Inicio=1.f+I*2;
					const FVector Punto=APlanetaMinas::SitioMinaQA(I);
					auto Antes=MakeShared<float>(0.f);
					Despues(Inicio,[Ir,KitQA,Punto,Antes,I](){
						Ir(Punto,0);
						if(I==1) KitQA->RecibirGolpe(nullptr,13,true);
						*Antes=KitQA->VidaActual();
					});
					Despues(Inicio+.48f,[this,KitQA,I,Antes](){
						if(I==0) FotoViaje(TEXT("MinaActiva"));
						if(I==2)
						{
							KitQA->RecibirGolpe(nullptr,13,true);
							*Antes=KitQA->VidaActual();
						}
					});
					if(I>=3) Despues(Inicio+.35f,[Ir,Punto,I](){Ir(Punto+FVector(I==3?245:150,0,0),180);});
					Despues(Inicio+.92f,[this,KitQA,I,Antes](){
						const float Perdida=*Antes-KitQA->VidaActual();
						UE_LOG(LogTemp,Display,TEXT("MINA_TIEMPO caso=%d antes=%.1f dano=%.1f ok=%d"),I,*Antes,Perdida,int(FMath::IsNearlyEqual(Perdida,I<2?24.f:0.f,.01f)));
						if(I==0) FotoViaje(TEXT("MinaImpacto"));
					});
				}
			}
			Despues(10.7f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaAracnidos")))
		{
			// Ensayo de animación con cámara lateral: -SinMenu -ValidarVeta -PruebaAracnidos -Casta=0|1|2.
			// Persecución, ataques elegidos por la propia araña, aturdimiento, segunda fase y muerte.
			int32 Casta=2;
			FParse::Value(FCommandLine::Get(),TEXT("Casta="),Casta);
			Planeta->FijarPacifico(false);
			struct FEnsayo { TWeakObjectPtr<AAracnidoVeta> A; TWeakObjectPtr<ACameraActor> C; int32 N=0; int32 Estado=-1; };
			auto Dato=MakeShared<FEnsayo>();
			Despues(.5f,[Ir](){Ir(FVector(9250,0,-14900),0);});
			Despues(1.6f,[this,P,PCV,Dato,Casta](){
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It) It->Destroy();
				if(auto* K=P->FindComponentByClass<UKitFilo>()) K->AguantarQA(999);
				const FTransform T(FRotator(0,180,0),Planeta->GetActorTransform().TransformPosition(FVector(10750,0,-14870)));
				auto* A=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),T,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if(!A) return;
				A->Casta=AAracnidoVeta::ECasta(FMath::Clamp(Casta,0,2));
				A->FinishSpawning(T);
				Dato->A=A;
				Dato->C=GetWorld()->SpawnActor<ACameraActor>();
				PCV->SetViewTargetWithBlend(Dato->C.Get(),0.f);
			});
			auto Camara=[Dato,Casta](float Lado){
				if(!Dato->A.IsValid() || !Dato->C.IsValid()) return;
				const float D=Casta==2?760.f:290.f;
				const FVector Punto=Dato->A->GetActorLocation()+FVector(0,0,Casta==2?125:38);
				const FVector Desde=Punto+FVector(-.62f*D*Lado,-D*.8f,Casta==2?230:75);
				Dato->C->SetActorLocationAndRotation(Desde,(Punto-Desde).Rotation());
			};
			for(int32 I=0;I<=60*23;++I) Despues(1.65f+I/60.f,[Camara](){Camara(1);});
			for(int32 I=0;I<200;++I) Despues(1.9f+I*.1f,[this,Dato](){
				if(Dato->A.IsValid()) UE_LOG(LogTemp,Display,TEXT("ARACNIDO_QA foto=%03d %s"),Dato->N,*Dato->A->ResumenQA());
				FotoViaje(FString::Printf(TEXT("A%03d"),Dato->N++));
			});
			auto Lugar=[this,P,Dato](float T,float Lejos){ Despues(T,[this,P,Dato,Lejos](){
				if(!Dato->A.IsValid()) return;
				// De vuelta al centro de la cámara de la Matriarca para que nada tape la toma.
				const FVector Medio=Planeta->GetActorTransform().TransformPosition(FVector(10900,0,0));
				Dato->A->SetActorLocationAndRotation(FVector(Medio.X,Medio.Y,Dato->A->GetActorLocation().Z),FRotator(0,180,0));
				P->TeleportTo(Dato->A->GetActorLocation()+FVector(-Lejos,0,106),FRotator::ZeroRotator);
			}); };
			Lugar(5.f,Casta==2?430.f:420.f); Lugar(8.6f,Casta==2?860.f:420.f); Lugar(11.8f,Casta==2?300.f:420.f);
			Lugar(14.4f,700.f); Lugar(18.5f,600.f);
			Despues(14.5f,[Dato](){if(Dato->A.IsValid()) Dato->A->Aturdir(1.6f);});
			Despues(16.4f,[P,Dato](){ if(!Dato->A.IsValid()) return; FInfoDanoJE G; G.Origen=P->GetActorLocation(); G.Cantidad=Dato->A->VidaMaxima()*.55f; Dato->A->RecibirDanoJE(G); });
			Despues(18.6f,[P,Dato](){ if(!Dato->A.IsValid()) return; FInfoDanoJE G; G.Origen=P->GetActorLocation(); G.Cantidad=99999; Dato->A->RecibirDanoJE(G); });
			Despues(22.3f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaPoses")))
		{
			// Ensayo con cámara lateral de Acechador, Fundidor, Polilla, Centinela, Iria y su cría: -Especie=0|1|2|3|4|5.
			int32 Especie=0;
			FParse::Value(FCommandLine::Get(),TEXT("Especie="),Especie);
			Planeta->FijarPacifico(false);
			struct FEnsayo { TWeakObjectPtr<AMonstruoPrueba> A; TWeakObjectPtr<ACameraActor> C; int32 N=0; };
			auto Dato=MakeShared<FEnsayo>();
			Despues(.5f,[Ir](){Ir(FVector(10100,0,-14900),0);});
			Despues(1.6f,[this,P,PCV,Dato,Especie](){
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It) It->Destroy();
				if(auto* K=P->FindComponentByClass<UKitFilo>()) K->AguantarQA(999);
				const FTransform T(FRotator(0,180,0),Planeta->GetActorTransform().TransformPosition(FVector(10900,0,-14870)),FVector(Especie==4 ? 1.85f : 1.f));
				UClass* Clases[]={AMonstruoPrueba::StaticClass(),AFundidorVeta::StaticClass(),APolillaVeta::StaticClass(),AMonstruoPrueba::StaticClass(),AMonstruoPrueba::StaticClass(),ACriaIria::StaticClass()};
				auto* A=GetWorld()->SpawnActorDeferred<AMonstruoPrueba>(Clases[FMath::Clamp(Especie,0,5)],T,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if(!A) return;
				if(Especie==3) A->RangoVeta=ETipoEnemigoJE::MiniJefe;
				if(Especie==4) A->RangoVeta=ETipoEnemigoJE::Jefe;
				A->bUnaVida=true;
				A->FinishSpawning(T);
				Dato->A=A;
				Dato->C=GetWorld()->SpawnActor<ACameraActor>();
				PCV->SetViewTargetWithBlend(Dato->C.Get(),0.f);
			});
			for(int32 I=0;I<=60*(Especie==4?36:21);++I) Despues(1.65f+I/60.f,[Dato,Especie](){
				if(!Dato->A.IsValid() || !Dato->C.IsValid()) return;
				const float D=Especie==4?880.f:Especie==3?470.f:330.f;
				const FVector Punto=Dato->A->GetActorLocation()+FVector(0,0,Especie==4?215:Especie==5?60:Especie==2?20:62);
				const FVector Desde=Punto+FVector(-.62f*D,-D*.8f,85);
				Dato->C->SetActorLocationAndRotation(Desde,(Punto-Desde).Rotation());
			});
			for(int32 I=0;I<(Especie==4?340:190);++I) Despues(1.9f+I*.1f,[this,Dato](){
				if(!Dato->A.IsValid()) return;
				UE_LOG(LogTemp,Display,TEXT("POSES_QA foto=%03d %s alto=%.0f crias=%d"),Dato->N,*Dato->A->ResumenQA(),Dato->A->Elevacion(),Dato->A->CriasVivas());
				FotoViaje(FString::Printf(TEXT("A%03d"),Dato->N++));
			});
			auto Lugar=[this,P,Dato,Especie](float T,float Lejos){ Despues(T,[this,P,Dato,Lejos,Especie](){
				if(!Dato->A.IsValid()) return;
				const FVector Medio=Planeta->GetActorTransform().TransformPosition(FVector(10900,0,0));
				Dato->A->SetActorLocationAndRotation(FVector(Medio.X,Medio.Y,Dato->A->GetActorLocation().Z),FRotator(0,180,0));
				P->TeleportTo(Planeta->GetActorTransform().TransformPosition(FVector(10900-Lejos,0,-14794)),FRotator::ZeroRotator);
			}); };
			if(Especie==4)
			{
				// En tierra, despegue al 60 % de vida, vuelo a varias distancias, caída al aturdirla y muerte.
				auto Pega=[P,Dato](float Parte){ if(!Dato->A.IsValid()) return; FInfoDanoJE G; G.Origen=P->GetActorLocation(); G.Causante=P; G.Cantidad=Parte>1 ? 99999.f : Dato->A->VidaMaxima()*Parte*(1.f+Dato->A->DatosVivos()->Defensa/100.f); Dato->A->RecibirDanoJE(G); };
				Lugar(4.f,260.f); Lugar(9.f,800.f);
				Despues(12.f,[Pega](){Pega(.38f);});
				Lugar(15.f,300.f); Lugar(19.f,800.f); Lugar(23.f,560.f); Lugar(26.f,260.f);
				Despues(29.f,[Dato](){if(Dato->A.IsValid()) Dato->A->Aturdir(5.f);});
				Despues(33.5f,[Pega](){Pega(2.f);});
				Despues(36.8f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
				return;
			}
			Lugar(5.f,480.f); Lugar(8.f,700.f); Lugar(11.f,200.f);
			Lugar(14.f,700.f); Lugar(17.4f,600.f);
			Despues(14.1f,[Dato](){if(Dato->A.IsValid()) Dato->A->Aturdir(1.6f);});
			Despues(16.4f,[P,Dato](){ if(!Dato->A.IsValid()) return; FInfoDanoJE G; G.Origen=P->GetActorLocation(); G.Causante=P; G.Cantidad=Dato->A->VidaMaxima()*.2f; Dato->A->RecibirDanoJE(G); });
			Despues(17.6f,[P,Dato](){ if(!Dato->A.IsValid()) return; FInfoDanoJE G; G.Origen=P->GetActorLocation(); G.Cantidad=99999; Dato->A->RecibirDanoJE(G); });
			Despues(20.8f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaVenenoDoble")))
		{
			Planeta->FijarPacifico(false);
			Despues(.5f,[Ir](){Ir(FVector(3620,1390,-14900),0);});
			Despues(1.5f,[this,P](){
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				auto* Otro=GetWorld()->SpawnActor<APawn>(P->GetClass(),P->GetActorLocation()+FVector(65,-155,0),P->GetActorRotation(),Params);
				auto* Uno=P->FindComponentByClass<UKitFilo>();
				if(!Otro || !Uno) return;
				auto* Dos=NewObject<UKitFilo>(Otro,TEXT("KitFilo"));
				Dos->Zona=[](){return UKitFilo::EZona::Veta;};
				Dos->RegisterComponent();
				Dos->ElegirArcher(!Uno->EsArcher());
				const FTransform Lugar(FRotator(0,180,0),P->GetActorLocation()+FVector(620,0,-94));
				auto* J=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),Lugar,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if(!J) return;
				J->Casta=AAracnidoVeta::ECasta::Matriarca;
				J->FinishSpawning(Lugar);
				J->Aturdir(12.f);
				const bool Coraza=FParse::Param(FCommandLine::Get(),TEXT("CorazaQA"));
				const bool Pausa=FParse::Param(FCommandLine::Get(),TEXT("PausaVenenoQA"));
				if(Coraza)
					if(auto* E=P->FindComponentByClass<UComponenteEquipoJE>())
						E->Equipar(E->PiezaVeta(UComponenteEquipoJE::CorazaNahra));
				J->AlImpactarJugador(P);
				if(Coraza || Pausa)
					Despues(.6f,[J,Otro](){if(IsValid(J)&&IsValid(Otro)) J->AlImpactarJugador(Otro);});
				else J->AlImpactarJugador(Otro);
				if(Pausa)
				{
					Despues(1.55f,[J](){if(IsValid(J)) J->PausarHostilidad(true);});
					Despues(2.1f,[J](){if(IsValid(J)) J->PausarHostilidad(false);});
				}
				const float A=Uno->VidaActual(), B=Dos->VidaActual();
				for(int N=1;N<=5;++N) Despues(1.2f*N+.2f,[this,Uno,Dos,A,B,N,Coraza,Pausa](){
					if(!IsValid(Uno)||!IsValid(Dos)) return;
					const float X=A-Uno->VidaActual(), Y=B-Dos->VidaActual();
					const float Ex=(Coraza?1.2f/1.24f:3.f)*FMath::Min(Pausa?1:3,N);
					const float Ey=Pausa?0.f:3.f*FMath::Min(3,N-int(Coraza));
					const bool Bien=FMath::IsNearlyEqual(X,Ex,.001f)&&FMath::IsNearlyEqual(Y,Ey,.001f);
					UE_LOG(LogTemp,Display,TEXT("DOSIS_QA paso=%d J1=%.2f J2=%.2f ok=%d"),N,X,Y,int(Bien));
					if(N==2) FotoViaje(TEXT("VenenoDoble"));
				});
			});
			Despues(8.2f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaLuzVeta")))
		{
			Planeta->FijarPacifico(true);
			auto Vista=[this,Ir](float T,FVector Pie,float Yaw,FString Nombre){
				Despues(T,[Ir,Pie,Yaw](){Ir(Pie,Yaw);});
				Despues(T+1.5f,[this,Nombre](){FotoViaje(Nombre);});
			};
			Vista(.5f,{-3150,310,0},0,TEXT("Colonia"));
			Vista(2.3f,{3380,0,0},0,TEXT("Umbral"));
			Vista(4.1f,{10600,-2800,1740},90,TEXT("Puente"));
			Vista(5.9f,{13800,0,-3000},0,TEXT("Riel"));
			Vista(7.7f,{17750,0,-3700},0,TEXT("Gruta"));
			Vista(9.5f,{5150,0,-14900},0,TEXT("Sima"));
			Despues(11.2f,[this,P](){
				const bool Ok=AplicarMejora(TEXT("linterna"),P);
				UE_LOG(LogTemp,Display,TEXT("LUZ_VETA linterna=%d"),Ok);
			});
			Vista(11.4f,{5150,0,-14900},0,TEXT("SimaLuz"));
			Vista(13.2f,{17750,0,-3700},0,TEXT("GrutaLuz"));
			Vista(15.f,{13800,0,-3000},0,TEXT("RielLuz"));
			Vista(16.8f,{10600,-2800,1740},90,TEXT("PuenteLuz"));
			Despues(18.7f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#endif
		#include "PruebaRemache.inl"
		#include "PruebaAgujas.inl"
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaTren")))
		{
			Planeta->FijarPacifico(true);
			auto Vista=[this,Ir](float T,FVector Lugar,float Yaw,FString Nombre){
				Despues(T,[Ir,Lugar,Yaw](){Ir(Lugar,Yaw);});
				Despues(T+.85f,[this,Nombre](){FotoViaje(Nombre);});
			};
			Vista(.5f,FVector(-5830,2130,8),166,TEXT("Tunel"));
			Vista(2.f,FVector(-8000,2190,5),173,TEXT("Boca"));
			Vista(3.5f,FVector(-9790,2150,5),173,TEXT("Interior"));
			Vista(5.f,FVector(-11800,2140,5),4,TEXT("Salida"));
			Vista(6.5f,FVector(4700,-153,5),7,TEXT("Viaducto"));
			Vista(8.f,FVector(8350,-140,4),9,TEXT("Centro"));
			Vista(9.5f,FVector(4050,-410,4),-68,TEXT("Bajada"));
			float Momento=11.f;
			for(FVector Pos : {FVector(5300,10,2),FVector(-6230,2386,3),FVector(7110,-5850,-1200),FVector(14100,409,-3000)})
			{
			Despues(Momento,[Ir,Pos](){Ir(Pos,90);});
			Despues(Momento+.48f,[this,P](){
				auto* Obj=GetWorld()->SpawnActor<AMuestraVendible>();
				if(!Obj) return;
				FString Aviso;
				TWeakObjectPtr<AMuestraVendible> Mano=Obj;
				const bool Guarda=Planeta->UsarVagon(P,true,Aviso,Mano) && !Mano.IsValid() && Obj->bEnJaula;
				const bool Saca=Planeta->UsarVagon(P,true,Aviso,Mano) && Mano.Get()==Obj && Obj->EstaCargada();
				UE_LOG(LogTemp,Display,TEXT("VAGON guardar=%d retirar=%d"),int(Guarda),int(Saca));
				Obj->Destroy();
			});
			Momento+=.85f;
			}
			Vista(14.65f,FVector(-4450,1660,6),-13,TEXT("Apartadero"));
			Vista(16.f,FVector(1380,0,4),0,TEXT("Porton"));
			if(auto* V=Planeta->Carretilla.Get())
			{
				Despues(17.f,[this,V,Ir](){
					V->Aparcar(Planeta->GetActorTransform().TransformPosition(FVector(1850,0,0)),Planeta->GiroLlegada());
					Ir(FVector(1710,0,5),0);
				});
				Despues(17.65f,[V,P](){V->Agarrar(P);});
				for(int I=0;I<310;++I)
					Despues(17.7f+I/60.f,[P](){P->AddMovementInput(FVector::ForwardVector,1.f);});
				Despues(20.f,[this](){FotoViaje(TEXT("Cruce"));});
				Despues(22.9f,[this,V](){
					UE_LOG(LogTemp,Display,TEXT("CRUCE_VAGON empuja=%d local=%s"),int(V->Empujando()),*Planeta->GetActorTransform().InverseTransformPosition(V->GetActorLocation()).ToString());
					FotoViaje(TEXT("DespuesPorton"));
				});
			}
			Despues(23.4f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		#include "RecorridoVeta.inl"
#include "PruebaOperaciones.inl"
#include "PruebaTension.inl"
#include "PruebaVadoMina.inl"
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosFaro")))
		{
			Planeta->FijarPacifico(true);
			if(FParse::Param(FCommandLine::Get(),TEXT("FaroArcher")))
			{
				Despues(1.f,[this](){
					auto* Jugador=UGameplayStatics::GetPlayerPawn(this,0);
					auto* Kit=Jugador?Jugador->FindComponentByClass<UKitFilo>():nullptr;
					if(!Kit || !Kit->ElegirArcher(true))
					{
						UE_LOG(LogTemp,Error,TEXT("FARO no se pudo seleccionar Archer"));
					}
				});
			}
			int32 N=0;
			auto Vista=[&](double X,double Y,double Z,float Yaw,float Pitch){
				const float T=5.65f+1.65f*N;
				Despues(T,[Ir,PCV,X,Y,Z,Yaw,Pitch](){
					Ir(FVector(X,Y,Z),Yaw);
					PCV->SetControlRotation(FRotator(Pitch,Yaw,0));
				});
				if(!FParse::Param(FCommandLine::Get(),TEXT("MedirFaro")))
					Despues(T+1.32f,[this,N](){FotoViaje(FString::Printf(TEXT("Faro%d"),N));});
				++N;
			};
			Vista(6150,1350,3620,-58,-1);
			Vista(6430,-1250,3620,0,3);
			Vista(7210,-1250,3620,0,0);
			Vista(7500,-1230,3620,-39,3);
			Vista(8330,-940,3620,-90,4);
			Vista(8498,-1420,3620,-78,0);
			Vista(7780,-1300,3620,105,-6);
			Vista(9050,-1200,3620,71,-9);
			Vista(8330,-617,3620,90,-37);
			Vista(9400,-1250,3620,181,3);
			Vista(9190,-1260,3620,-88,5);
			Vista(10350,-1250,3620,176,3);
			Despues(5.8f+1.65f*N,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosNacar")))
		{
			Planeta->FijarPacifico(true);
			if(FParse::Param(FCommandLine::Get(),TEXT("NacarArcher")))
			{
				Despues(1.f,[this](){
					auto* Jugador=UGameplayStatics::GetPlayerPawn(this,0);
					auto* Kit=Jugador?Jugador->FindComponentByClass<UKitFilo>():nullptr;
					if(!Kit || !Kit->ElegirArcher(true))
					{
						UE_LOG(LogTemp,Error,TEXT("NACAR no se pudo seleccionar Archer"));
					}
				});
			}
			int32 N=0;
			auto Vista=[&](double X,double Y,double Z,float Yaw,float Pitch){
				const float T=5.65f+1.65f*N;
				Despues(T,[Ir,PCV,X,Y,Z,Yaw,Pitch](){
					Ir(FVector(X,Y,Z),Yaw);
					PCV->SetControlRotation(FRotator(Pitch,Yaw,0));
				});
				if(!FParse::Param(FCommandLine::Get(),TEXT("MedirNacar")))
					Despues(T+1.32f,[this,N](){FotoViaje(FString::Printf(TEXT("Nacar%d"),N));});
				++N;
			};
			Vista(17150,-430,-3700,7,7);
			Vista(17870,-170,-3700,25,10);
			Vista(18830,55,-3680,30,4);
			Vista(19910,-340,-3650,30,7);
			Vista(20710,0,-3670,53,11);
			Vista(21930,-285,-3670,4,3);
			Vista(22250,300,-3690,187,12);
			Vista(19990,-320,-3640,-135,17);
			Vista(17340,410,-3690,58,8);
			Vista(21200,360,-3670,114,11);
			Despues(5.8f+1.65f*N,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosLegado")))
		{
			Planeta->FijarPacifico(true);
			int32 N=0;
			auto Vista=[&](double X,double Y,double Z,float Yaw,float Pitch){
				const float T=5.65f+1.65f*N;
				Despues(T,[Ir,PCV,X,Y,Z,Yaw,Pitch](){
					Ir(FVector(X,Y,Z),Yaw);
					PCV->SetControlRotation(FRotator(Pitch,Yaw,0));
				});
				if(!FParse::Param(FCommandLine::Get(),TEXT("MedirLegado")))
					Despues(T+1.32f,[this,N](){FotoViaje(FString::Printf(TEXT("Legado%d"),N));});
				++N;
			};
			Vista(-4390,120,12,0,4);
			Vista(-3190,660,4,61,8);
			Vista(-1630,-440,8,0,15);
			Vista(760,170,9,0,17);
			Vista(2750,0,5,0,-6);
			Vista(4260,-240,8,-12,-17);
			Vista(5020,-2985,-377,-20,5);
			Vista(10600,2260,1745,192,-17);
			Vista(10600,1010,3624,-108,-17);
			Vista(7330,-4370,-1200,-103,3);
			Vista(6870,-6240,-1191,-103,-7);
			Vista(12830,0,-2992,180,-4);
			Vista(12830,0,-2992,0,0);
			Vista(18340,-570,-2960,5,4);
			Despues(5.8f+1.65f*N,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosEstratos")))
		{
			Planeta->FijarPacifico(true);
			int32 N=0;
			auto VistaSima=[&](double X,double Y,float Yaw,float Pitch){
				const float T=5.65f+2.f*N;
				Despues(T,[Ir,PCV,X,Y,Yaw,Pitch](){
					Ir(FVector(3600+X,Y,-14900),Yaw);
					PCV->SetControlRotation(FRotator(Pitch,Yaw,0));
				});
				Despues(T+1.55f,[this,N](){FotoViaje(FString::Printf(TEXT("Estrato%d"),N));});
				++N;
			};
			VistaSima(0,0,0,-8);
			VistaSima(620,690,19,-13);
			VistaSima(1670,1370,0,-6);
			VistaSima(3430,-1400,23,-13);
			VistaSima(4800,1360,-18,4);
			VistaSima(5960,0,0,-6);
			VistaSima(7850,0,180,6);
			VistaSima(2170,-1380,180,-10);
			Despues(22.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaGuardia")))
		{
			const bool Corre=FParse::Param(FCommandLine::Get(),TEXT("SprintGuardia"));
			Despues(.5f,[Ir](){Ir(FVector(4220,690,-14900),19);});
			Despues(1.5f,[this](){FotoViaje(TEXT("EntradaGuardia"));});
			Despues(2.f,[Ir](){Ir(FVector(7030,-1400,-14900),23);});
			Despues(3.f,[this](){FotoViaje(TEXT("SalidaGuardia"));});
			Despues(3.2f,[Ir](){Ir(FVector(3620,1390,-14900),0);});
			Despues(4.f,[this](){
				const FTransform Sitio(FRotator(0,180,0),Planeta->GetActorTransform().TransformPosition(FVector(5540,1390,-14868)));
				auto* A=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),Sitio,Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if(A) A->FinishSpawning(Sitio);
			});
			Despues(4.15f,[P,Corre](){
				if(auto* M=P->FindComponentByClass<UMovimientoFilo>()) M->bPruebaSprint=Corre;
			});
			for(int I=0;I<32;++I) Despues(4.16f+I/60.f,[P](){P->AddMovementInput(FVector::ForwardVector,1);});
			Despues(4.72f,[P](){
				if(auto* M=P->FindComponentByClass<UMovimientoFilo>()) M->bPruebaSprint=false;
			});
			Despues(5.55f,[this,P,Corre](){
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It)
					UE_LOG(LogTemp,Display,TEXT("GUARDIA carrera=%d ve=%d distancia=%.0f"),Corre,It->ApuntaA(P),It->GetDistanceTo(P));
			});
			Despues(6.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#endif
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaSima")))
		{
			Despues(.5f,[this,Ir,P](){Planeta->FijarPacifico(true);Ir(FVector(8330,-1550,3620),-90);});
			Despues(1.f,[this,P](){FString Msg;Planeta->UsarTaladro(P,true,Msg);});
			auto Toma=[this,Ir,PCV](float T,FVector Punto,float Yaw,float Pitch,FString Id){
				Despues(T,[Ir,PCV,Punto,Yaw,Pitch](){Ir(Punto,Yaw);PCV->SetControlRotation(FRotator(Pitch,Yaw,0));});
				Despues(T+1.f,[this,Id](){FotoViaje(Id);});
			};
			Toma(3,{1310,0,0},0,0,TEXT("Barrera"));
			Toma(6,{7680,-1270,3620},-117,-20,TEXT("Oficial"));
			Toma(9,{8680,-1180,3620},-44,-23,TEXT("Capitan"));
			Despues(12,[Ir](){Ir(FVector(1810,0,0),0);});
			auto Andar=[P](){ P->AddMovementInput(FVector::ForwardVector,1); };
			for(int I=0;I<200;++I) Despues(12.05f+I/60.f,Andar);
			auto Ver=[P,this](){UE_LOG(LogTemp,Display,TEXT("SIMA posicion %s"),*Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation()).ToString());};
			Despues(15.6f,Ver);
			Toma(17,{8450,-4175,-1500},90,-24,TEXT("PozoAntes"));
			Toma(54,{8330,-1550,3620},-90,8,TEXT("Nucleo"));
			Despues(61.7f,[this](){FotoViaje(TEXT("Fractura"));});
			Despues(64.f,[this](){FotoViaje(TEXT("Abertura"));});
			Despues(65.f,[Ir](){Ir(FVector(6890,-1340,-2400),0);});
			Despues(68.f,Ver);
			Despues(68.2f,[this](){FotoViaje(TEXT("SimaEntrada"));});
			Despues(68.3f,[Ir](){Ir(FVector(2985,0,-14900),180);});
			Despues(68.5f,[this](){bPidioUsar=true;});
			Despues(68.7f,Ver);
			Despues(69.f,[this,Ir](){Planeta->FijarPacifico(false);Ir(FVector(6800,-1270,-14900),0);});
			Toma(70,{4630,1300,-14900},0,-11,TEXT("Aranas"));
			Toma(73,{6300,-1360,-14900},0,-9,TEXT("Veneno"));
			Toma(76,{9540,0,-14900},0,0,TEXT("Reina"));
			Despues(79.f,[this](){FotoViaje(TEXT("ReinaCerca"));});
			// Ver los ojos y las articulaciones sin que Filo tape el centro.
			Despues(79.1f,[PCV](){PCV->SetControlRotation(FRotator(-22,24,0));});
			Despues(79.9f,[this](){FotoViaje(TEXT("NahraPerfil"));});
			Despues(80.f,Ver);
			Despues(80.1f,[this,P](){
				for(TActorIterator<AAracnidoVeta> It(GetWorld());It;++It)
				{
					if(It->Tipo()!=ETipoEnemigoJE::Jefe) continue;
					FInfoDanoJE Golpe;
					Golpe.Origen=P->GetActorLocation();
					auto* E=P->FindComponentByClass<UComponenteEquipoJE>();
					if(E && FParse::Param(FCommandLine::Get(),TEXT("SegundaNahra")))
					{
						E->ObtenerVeta(UComponenteEquipoJE::Colmillo);
						Golpe.Causante=P;
						Golpe.Cantidad=10.f;
						const float A=It->RecibirDanoJE(Golpe);
						It->RecibirDanoJE(Golpe);
						const float B=It->RecibirDanoJE(Golpe);
						UE_LOG(LogTemp,Display,TEXT("ARSENAL_VENENO primero=%.1f tercero=%.1f"),A,B);
						Golpe.Causante=nullptr;
					}
					Golpe.Cantidad=It->VidaMaxima()*.6f;
					It->RecibirDanoJE(Golpe);
					UE_LOG(LogTemp,Display,TEXT("SIMA herida %.1f"),It->VidaActual());
					It->RecibirDanoJE(Golpe);
					UE_LOG(LogTemp,Display,TEXT("SIMA derrotada=%d %s"),!It->EstaVivo(),*Planeta->ObjetivoMina());
				}
			});
			// Mismo evento de interacción que usa E. Conservar la identidad del premio.
			auto Premio=MakeShared<TWeakObjectPtr<AMuestraVendible>>();
			const bool bAroInicial=FParse::Param(FCommandLine::Get(),TEXT("AroEntrada"));
			Despues(81.f,[this,PCV,P,Premio](){
				Planeta->FijarPacifico(true);
				for(auto& Ref:Planeta->RecursosVeta)
				{
					if(!Ref.IsValid()) continue;
					const auto* Dato=BotinNahra::Buscar(Ref->Nombre);
					if(!Dato || Dato->Equipable()) continue;
					*Premio=Ref.Get();
					const FVector Centro=Ref->GetActorLocation();
					for(int32 Lado=0;Lado<8;++Lado)
					{
						const FRotator Giro(0,Lado*45,0);
						if(!P->TeleportTo(Centro-Giro.Vector()*105+FVector(0,0,74),Giro)) continue;
						PCV->SetControlRotation(Giro);
						if(MuestraMasCercana(P)==Ref.Get()) break;
					}
					break;
				}
			});
			Despues(81.25f,[this](){bPidioUsar=true;});
			Despues(81.9f,[this,Ir,bAroInicial,Premio](){
				UE_LOG(LogTemp,Display,TEXT("SIMA_TOMAR ok=%d"),Cargada.IsValid() && Cargada.Get()==Premio->Get());
				Ir(FVector(bAroInicial?2985:12800,0,-14900),180);
			});
			Despues(82.6f,[this](){FotoViaje(TEXT("AroConPremio"));});
			Despues(83.f,[this](){bPidioUsar=true;});
			Despues(84.f,[this,P,Premio](){
				const bool Regreso=FVector::Dist(P->GetActorLocation(),Planeta->GetActorTransform().TransformPosition(FVector(3950,0,95)))<150;
				const bool Misma=Premio->IsValid() && Premio->Get()==Cargada.Get() && Cargada->GetAttachParentActor()==P;
				UE_LOG(LogTemp,Display,TEXT("SIMA_CARGA regreso=%d misma=%d"),Regreso,Misma);
				FotoViaje(TEXT("RegresoConPremio"));
				if(!Regreso || !Misma) return;
				const int32 Valor=Cargada->Valor,Antes=Base->NumGuardadas();
				Despues(.5f,[this,P](){P->TeleportTo(Planeta->PosicionRampa()+FVector(0,0,105),FRotator::ZeroRotator);});
				Despues(1.f,[this](){bPidioUsar=true;});
				Despues(1.8f,[this,P,Premio,Valor,Antes](){
					if(FVector::Dist(P->GetActorLocation(),Base->PuntoLlegada())>150 || Cargada.Get()!=Premio->Get()) return;
					P->TeleportTo(Base->PosicionCasillero()+FVector(0,0,99),FRotator(0,-90,0));
					Despues(.4f,[this](){bPidioUsar=true;});
					Despues(.9f,[this,P,Premio,Valor,Antes](){
						if(Cargada.IsValid() || Base->NumGuardadas()!=Antes+1) return;
						FotoViaje(TEXT("PremioCasillero"));
						Despues(.3f,[this](){bPidioUsar=true;});
						Despues(1.f,[this,P,Premio,Valor,Antes](){
							const bool Ok=Cargada.IsValid() && Cargada.Get()==Premio->Get() && Cargada->GetAttachParentActor()==P &&
								Cargada->Valor==Valor && Base->NumGuardadas()==Antes;
							UE_LOG(LogTemp,Display,TEXT("SIMA_CASILLERO ok=%d valor=%d"),Ok,Valor);
							FotoViaje(TEXT("PremioRetirado"));
						});
					});
				});
			});
			Despues(84.f,Ver);
			Despues(89.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("SerieBotin")) && !FParse::Param(FCommandLine::Get(),TEXT("RedVeta")) && !DirectorioVeta.IsEmpty())
		{
			Planeta->FijarPacifico(true);
			Despues(.5f,[this](){Planeta->RevisarRepartos();});
			for(int I:{1,2})
			{
				Despues(2.f*I,[this,Ir,I,PCV](){
					float Yaw=0;
					const FVector Pie=Planeta->AcercarseQA(I,Yaw);
					Ir(Pie,Yaw);
					PCV->SetControlRotation(FRotator(-31,Yaw-34,0));
				});
				Despues(2.f*I+1.f,[this,I](){FotoViaje(I==1?TEXT("Alta"):TEXT("Baja"));});
			}
			if(FParse::Param(FCommandLine::Get(),TEXT("FotoCristalQA")))
			{
				Despues(5.2f,[Ir,PCV](){
					Ir(FVector(22060,30,-3700),-8);
					PCV->SetControlRotation(FRotator(-27,-8,0));
				});
				Despues(5.85f,[this](){FotoViaje(TEXT("Cristal"));});
			}
			Despues(6.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("SondeoTardio")) && !DirectorioVeta.IsEmpty())
		{
			Planeta->FijarPacifico(true);
			Despues(.5f,[Ir,PCV](){Ir(FVector(8950,-4175,-1500),96);PCV->SetControlRotation(FRotator(-24,96,0));});
			Despues(1.5f,[this](){FotoViaje(TEXT("Antes"));});
			Despues(2.f,[this](){Planeta->ProbarSondeoTardio(true);});
			Despues(3.f,[this](){Planeta->ProbarSondeoTardio(false);FotoViaje(TEXT("Ingreso"));});
			Despues(4.f,[this](){Planeta->PrepararExpedicion();});
			Despues(5.f,[this](){Planeta->ProbarSondeoTardio(false);FotoViaje(TEXT("Restaurado"));});
			Despues(6.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#endif
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaSondeo")) && !DirectorioVeta.IsEmpty())
		{
			Despues(.5f,[this,Ir,PCV](){Planeta->FijarPacifico(true);Ir(FVector(8330,-1550,3620),-90);PCV->SetControlRotation(FRotator(8,-90,0));});
			auto Pulsar=[this,P](){
				FString Ayuda;
				const bool Ok=Planeta->UsarTaladro(P,true,Ayuda);
				UE_LOG(LogTemp,Display,TEXT("BOTON_QA ok=%d %s"),Ok,*Ayuda);
			};
			Despues(2.f,[this](){FotoViaje(TEXT("Consola"));});
			Despues(3.f,Pulsar);
			Despues(10.f,Pulsar);
			Despues(15.f,[this](){FotoViaje(TEXT("Monitor"));});
			Despues(17.f,[Ir](){Ir(FVector(3950,0,0),12);});
			Despues(19.f,[this](){FotoViaje(TEXT("Umbral"));});
			Despues(21.f,[Ir](){Ir(FVector(8450,-4500,-1500),72);});
			Despues(24.f,[this](){FotoViaje(TEXT("Tajo"));});
			Despues(26.f,[Ir](){Ir(FVector(17850,0,-3700),0);});
			Despues(29.f,[this](){FotoViaje(TEXT("Fondo"));});
			Despues(31.f,[Ir,PCV](){Ir(FVector(8330,-1550,3620),-90);PCV->SetControlRotation(FRotator(8,-90,0));});
			Despues(34.f,[Ir,PCV](){Ir(FVector(8450,-4175,-1500),90);PCV->SetControlRotation(FRotator(-31,90,0));});
			Despues(37.f,[this](){FotoViaje(TEXT("Corona"));});
			Despues(39.f,[Ir,PCV](){Ir(FVector(4270,0,0),0);PCV->SetControlRotation(FRotator(-32,0,0));});
			Despues(42.f,[this](){FotoViaje(TEXT("Mirador"));});
			Despues(44.f,[Ir,PCV](){Ir(FVector(8330,-1550,3620),-90);PCV->SetControlRotation(FRotator(8,-90,0));});
			Despues(54.f,[this](){FotoViaje(TEXT("FinalCiclo"));});
			// Mantener la vista del monitor hasta que termine la descarga.
			Despues(62.2f,[this](){FotoViaje(TEXT("Descargas"));});
			Despues(63.26f,[this](){FotoViaje(TEXT("Fractura"));});
			Despues(63.83f,[this](){FotoViaje(TEXT("Esquirlas"));});
			Despues(66.f,Pulsar);
			Despues(67.f,[this](){FotoViaje(TEXT("Roto"));});
			Despues(68.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaIris")) && !DirectorioVeta.IsEmpty())
		{
			Despues(1.f,[this,P](){Planeta->ValidarIrisQA(P);});
			Despues(2.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaMinaViva")) && !DirectorioVeta.IsEmpty())
		{
			if(FParse::Param(FCommandLine::Get(),TEXT("GaleriaArcherQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
				Despues(2.f,[P](){if(auto* K=P->FindComponentByClass<UKitFilo>()) K->ElegirArcher(true);});
			if(FParse::Param(FCommandLine::Get(),TEXT("BotinEN"))) FOpcionesJE::Get().bIngles=true;
#if !UE_BUILD_SHIPPING
			if(FParse::Param(FCommandLine::Get(),TEXT("CamaraMinaQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
			{
				Planeta->FijarPacifico(true);
				// Galería de bombeo: el brazo simple se detiene detrás del revestimiento.
				Despues(2.4f,[Ir](){Ir(FVector(6320.577,-7226.234,-1200),105);});
				auto FotoCamara=[this,P,PCV](const TCHAR* Nombre){
					FVector Ojo; FRotator Rot;
					PCV->GetPlayerViewPoint(Ojo,Rot);
					const FVector Foco=P->GetActorLocation()+FVector(0,0,42);
					FHitResult H;
					GetWorld()->LineTraceSingleByChannel(H,Foco,Ojo,ECC_Camera,FCollisionQueryParams(NAME_None,true,P));
					UE_LOG(LogTemp,Display,TEXT("CAMARA_QA toma=%s distancia=%.1f bloqueo=%s material=%s"),Nombre,FVector::Dist(Ojo,Foco),*GetNameSafe(H.GetComponent()),*GetNameSafe(H.GetComponent()?H.GetComponent()->GetMaterial(0):nullptr));
					FotoViaje(Nombre);
				};
				Despues(4.f,[FotoCamara](){FotoCamara(TEXT("Vista"));});
				for(int I=0;I<24;++I)
				{
					Despues(4.3f+I*.35f,[PCV,I](){PCV->SetControlRotation(FRotator(-13,I*15,0));});
					Despues(4.6f+I*.35f,[FotoCamara,I](){FotoCamara(*FString::Printf(TEXT("Giro%02d"),I));});
				}
				Despues(13.f,[Ir](){Ir(FVector(-4020,335,0),33);});
				Despues(14.6f,[FotoCamara](){FotoCamara(TEXT("Libre"));});
				Despues(15.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
				return;
			}
#endif
			int32 Revisadas=0,Errores=0;
			for(const auto* R:ULibreriaPartidaJE::ObjetosDePrueba())
			{
				const FString Nombre=R->Nombre.ToString();
				const FString Texto=TEXT("[E] Recoger Hombreras de basalto + ")+Nombre+TEXT("\n+ ")+Nombre;
				const FString Traducido=IdiomaJE::Tr(Texto);
				const bool Ok=IdiomaJE::Ingles() ? Traducido.StartsWith(TEXT("[E] Pick up Basalt pauldrons + ")) &&
					!Traducido.Contains(Nombre) && Traducido.EndsWith(TEXT("\n+ ")+IdiomaJE::Tr(Nombre)) &&
					IdiomaJE::Tr(R->Descripcion.ToString())!=R->Descripcion.ToString() : Traducido==Texto;
				++Revisadas;
				if(!Ok) ++Errores;
			}
			UE_LOG(LogTemp,Display,TEXT("RELIQUIA_QA ingles=%d revisadas=%d errores=%d"),IdiomaJE::Ingles(),Revisadas,Errores);
			Despues(.4f,[Ir](){Ir(FVector(-4020,335,0),33);});
			Despues(1.4f,[this](){FotoViaje(TEXT("Malacate"));});
			Despues(1.6f,[Ir](){Ir(FVector(-3290,512,0),107);});
			Despues(2.55f,[this](){FotoViaje(TEXT("Turno"));});
			Despues(2.8f,[this,Ir](){
				if((FParse::Param(FCommandLine::Get(),TEXT("GaleriaArcherQA")) || FParse::Param(FCommandLine::Get(),TEXT("GaleriaFiloQA"))))
				{
					float Yaw=0;
					const FVector Pie=Planeta->AcercarseQA(0,Yaw);
					Ir(Pie,Yaw);
					return;
				}
				float S;
				const FVector Pos=Planeta->PuntoBotinQA(false,&S);
				Ir(Pos-FVector(0,145*S,0),90*S);
			});
			Despues(3.6f,[this,P](){Planeta->AbrirQA(P);});
			if(FParse::Param(FCommandLine::Get(),TEXT("CofreSocialQA")))
			{
				auto TeclaSocial=[PCV](FKey Tecla,bool Presionada){
					PCV->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
						Tecla,Presionada?IE_Pressed:IE_Released,Presionada?1.f:0.f,false,FPlatformTime::Cycles64()));
				};
				Despues(3.9f,[TeclaSocial](){TeclaSocial(EKeys::B,true);});
				Despues(4.16f,[TeclaSocial](){TeclaSocial(EKeys::E,true);});
				Despues(4.23f,[this,P,TeclaSocial](){
					UE_LOG(LogTemp,Display,TEXT("COFRE_SOCIAL rueda=%d"),P->FindComponentByClass<UKitFilo>()->EligiendoGesto());
					FotoViaje(TEXT("Gesto"));
					TeclaSocial(EKeys::E,false);
				});
				Despues(4.32f,[TeclaSocial](){TeclaSocial(EKeys::B,false);});
				Despues(4.55f,[TeclaSocial](){TeclaSocial(EKeys::E,true);});
				Despues(4.64f,[this,TeclaSocial](){TeclaSocial(EKeys::E,false);FotoViaje(TEXT("Tomado"));});
			}
			Despues(3.86f,[this](){FotoViaje(TEXT("Apertura"));});
			Despues(4.5f,[this](){FotoViaje(TEXT("Premio"));});
			Despues(4.7f,[this,P](){
				if(auto* K=P->FindComponentByClass<UKitFilo>())
				{
					const int32 Antes=Planeta->NumeroLlaves(0)+Planeta->NumeroLlaves(1)+Planeta->NumeroLlaves(2);
					K->RecibirGolpe(nullptr,99999,true);
					UE_LOG(LogTemp,Display,TEXT("VIVA_MUERTE antes=%d muerto=%d despues=%d"),Antes,K->EstaMuerto(),
						Planeta->NumeroLlaves(0)+Planeta->NumeroLlaves(1)+Planeta->NumeroLlaves(2));
				}
			});
			auto Caminar=[PCV](bool Activo){
				PCV->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
					EKeys::W,Activo?IE_Pressed:IE_Released,Activo?1.f:0.f,false,FPlatformTime::Cycles64()));
			};
			Despues(9.f,[Ir,Caminar](){Ir(FVector(-4020,0,0),0); Caminar(true);});
			Despues(10.5f,[Ir](){Ir(FVector(8450,-4500,-1500),0);});
			Despues(11.6f,[Ir](){Ir(FVector(18200,0,-3700),0);});
			Despues(12.f,[this,Ir,Caminar](){
				Caminar(false);
				Ir(Planeta->ArenaQA()+FVector(-112,-99,0),22);
			});
			Despues(12.75f,[this](){FotoViaje(TEXT("Iris"));});
			Despues(12.9f,[this,Caminar,P,Ir](){
				auto Contar=[this](){
					int N=0;
					for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
						if(It->GetOwner()==Planeta.Get() && It->Tipo()==ETipoEnemigoJE::Jefe) ++N;
					return N;
				};
				FString A,B;
				int32 Dinero=0;
				const int Antes=Contar();
				Planeta->UsarCofre(P,true,A,B,Dinero);
				Planeta->UsarCofre(P,true,A,B,Dinero);
				UE_LOG(LogTemp,Display,TEXT("IRIS_QA antes=%d doble=%d"),Antes,Contar());
				Caminar(false);
				for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
				{
					if(It->GetOwner()!=Planeta.Get() || It->Tipo()!=ETipoEnemigoJE::Jefe) continue;
					auto* K=P->FindComponentByClass<UKitFilo>();
					if(K && K->DatosPartida()) K->DatosPartida()->AvanzarExpedicion(91);
					const FVector Inicio=It->GetActorLocation();
					const FVector Local=Planeta->GetActorTransform().InverseTransformPosition(Inicio);
					Ir(FVector(Local.X,Local.Y>0?-510:510,Local.Z),Local.Y>0?90:-90);
					UE_LOG(LogTemp,Display,TEXT("VIVA_IRIA inicio=%s vida=%.0f"),*Inicio.ToString(),It->VidaMaxima());
					break;
				}
			});
			Despues(16.7f,[this](){
				FotoViaje(TEXT("IriaMovil"));
				for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
					if(It->GetOwner()==Planeta.Get() && It->Tipo()==ETipoEnemigoJE::Jefe)
						UE_LOG(LogTemp,Display,TEXT("VIVA_IRIA final=%s vida=%.0f"),*It->GetActorLocation().ToString(),It->VidaMaxima());
			});
			Despues(17.4f,[this](){UE_LOG(LogTemp,Display,TEXT("VIVA_FIN"));GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#if !UE_BUILD_SHIPPING
		if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRescate")))
		{
			Planeta->FijarPacifico(true);
			const auto Marco=Planeta->GetActorTransform();
			auto* K=P->FindComponentByClass<UKitFilo>();
			auto* J=Cast<ACharacter>(P);
			if(!K || !J){ GEngine->Exec(GetWorld(),TEXT("quit")); return; }
			const float Salud=K->VidaActual();
			for(int I=0;I<2;++I)
			{
				const FVector BaseRescate=I==0 ? FVector(3890,0,0) : FVector(13000,0,-3000);
				Despues(1.f+2.f*I,[this,P,PCV,I,Marco,BaseRescate](){
					// Bloquear la primera opcion sin tocar la geometria compartida del mapa.
					auto* Caja=NewObject<UStaticMeshComponent>(this);
					Caja->SetStaticMesh(MallaCubo.Get());
					Caja->SetCollisionProfileName(TEXT("BlockAllDynamic"));
					Caja->SetWorldScale3D(FVector(2.4,2.4,3.5));
					Caja->SetWorldLocation(Marco.TransformPosition(BaseRescate+FVector(0,0,175)));
					Caja->RegisterComponent();
					PCV->SetControlRotation(FRotator(-18,I?0:180,0));
					P->SetActorLocation(Marco.TransformPosition(FVector(I?10900:6500,-3500,-8900)),false,nullptr,ETeleportType::TeleportPhysics);
				});
				Despues(2.35f+2.f*I,[this,J,K,I,Marco,Salud,BaseRescate](){
					const FVector Local=Marco.InverseTransformPosition(J->GetActorLocation());
					const bool Piso=J->GetCharacterMovement()->IsMovingOnGround() && FVector::Dist(Local,BaseRescate)<620;
					const float Perdida=Salud-K->VidaActual();
					const bool Ok=Piso && FMath::Abs(Local.X-BaseRescate.X)>=200 && FMath::IsNearlyEqual(Perdida,(I+1)*.25f*K->VidaMaxima(),.1f);
					UE_LOG(LogTemp,Display,TEXT("RESCATE_QA lado=%d ok=%d piso=%d perdida=%.1f pos=%s"),I,Ok,Piso,Perdida,*Local.ToString());
					FotoViaje(I?TEXT("RescateFondo"):TEXT("RescateEntrada"));
				});
			}
			Despues(5.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
#endif
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosGaleriasVivas")))
		{
			Planeta->FijarPacifico(true);
			int J=0;
			for(int I : {5,8,10}) for(int Paso : {0,1,2})
			{
				const float Yaw=180+15*I+FMath::RadiansToDegrees(.035f);
				const FVector Sitio=FVector(8450,0,-300*(I-1))+FRotator(0,Yaw,0).Vector()*(5270+(Paso==0 ? 375 : Paso==1 ? 1390 : I==10 ? 1690 : 2090));
				const float Hora=2.f+J++*2.f;
				Despues(Hora,[Ir,Sitio,Yaw,Paso,PCV](){
					Ir(Sitio,Yaw);
					PCV->SetControlRotation(FRotator(Paso==0?0:14,Yaw,0));
				});
				Despues(Hora+1.6f,[this,I,Paso](){FotoViaje(FString::Printf(TEXT("GV%d_%d"),I,Paso));});
			}
			Despues(21.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		if(FParse::Param(FCommandLine::Get(),TEXT("ProbarGalerias")))
		{
			auto Foto=[this,Ir,PCV,P](float T,FVector Pie,float Giro,FString Nombre){
				Despues(T,[Ir,Pie,Giro,PCV](){ Ir(Pie,Giro); PCV->SetControlRotation(FRotator(-3,Giro,0)); });
				Despues(T+1.f,[this,Nombre,P,Pie](){
					FotoViaje(Nombre);
					const FVector Pos=Planeta->GetActorTransform().InverseTransformPosition(P->GetActorLocation());
					UE_LOG(LogTemp,Display,TEXT("POZO prueba %s altura=%.1f"),*Nombre,Pos.Z-Pie.Z);
				});
			};
			Foto(.4f,FVector(5396,-3304,-600),47,TEXT("Pozo1"));
			Foto(1.7f,FVector(6923,-6550,-1200),-103,TEXT("Pozo2"));
			Foto(3.f,FVector(9685,-4330,-1800),107,TEXT("Pozo3"));
			Foto(4.3f,FVector(12042,-5750,-2100),-58,TEXT("Pozo4"));
			Foto(5.6f,FVector(14261,-3076,-2700),-28,TEXT("Pozo5"));
			Foto(6.9f,FVector(5673,-2131,-7943),-52,TEXT("Pozo6"));
			Despues(8.1f,[this,P](){ Planeta->MedirMinaQA(P); });
			Despues(9.3f,[this,P](){ Planeta->PruebaExpedicion(P); });
			Despues(10.1f,[this](){ GEngine->Exec(GetWorld(),TEXT("quit")); });
			return;
		}
		Despues(.4f,[this,Ir](){
			float S=1.f;
			const FVector C=Planeta->PuntoBotinQA(false,&S);
			Ir(C-FVector(110,S*170,0),S*74);
		});
		Despues(1.5f,[this](){FotoViaje(TEXT("VetaQA1"));});
		Despues(1.7f,[this,Ir](){Ir(Planeta->PuntoBotinQA(true)-FVector(245,152,0),13);});
		Despues(2.6f,[this](){FotoViaje(TEXT("VetaQA2"));});
		auto VerCofre=[this,Ir](int32 I,FVector Normal){
			if(!FParse::Param(FCommandLine::Get(),TEXT("PruebaReparto"))){ Ir(Normal,0);return; }
			float Yaw=0;
			const FVector Pie=Planeta->AcercarseQA(I,Yaw);
			Ir(Pie,Yaw);
		};
		Despues(2.8f,[VerCofre](){VerCofre(1,FVector(8450,-4500,-1500));});
		Despues(3.6f,[this](){FotoViaje(TEXT("VetaQA3"));});
		Despues(3.8f,[VerCofre](){VerCofre(2,FVector(21350,0,-3700));});
		Despues(4.7f,[this](){FotoViaje(TEXT("VetaQA4"));});
		Despues(4.9f,[this,P](){Planeta->MedirMinaQA(P);});
		Despues(6.1f,[this,P,Ir](){Planeta->PruebaExpedicion(P); Ir(FVector(-3600,0,0),0);});
		Despues(7.2f,[this,P](){FotoViaje(TEXT("VetaQA5")); Planeta->PrepararExpedicion();
			if(auto* E=P->FindComponentByClass<UComponenteEquipoJE>()) UE_LOG(LogTemp,Display,TEXT("VETA_QA viaje2 %s"),*E->Resumen());});
		Despues(7.5f,[PCV,P](){P->SetActorRotation(FRotator(0,180,0)); PCV->SetControlRotation(FRotator(-6,0,0));});
		Despues(8.6f,[this](){FotoViaje(TEXT("VetaQA6"));});
		Despues(9.f,[this](){ GEngine->Exec(GetWorld(),TEXT("quit")); });
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaCarro")) && Planeta.IsValid() && Planeta->Carretilla.IsValid())
	{
		auto* P=UGameplayStatics::GetPlayerPawn(this,0);
		auto* PCPrueba=GetWorld()->GetFirstPlayerController();
		auto* Carro=Planeta->Carretilla.Get();
		auto Bloquea=[this,P](FVector A,FVector B){
			return GetWorld()->SweepTestByChannel(PuntoLocal(A),PuntoLocal(B),FQuat::Identity,ECC_Pawn,
				FCollisionShape::MakeCapsule(31,80),FCollisionQueryParams(NAME_None,false,P));
		};
		auto Puerta=[Bloquea](){return Bloquea(FVector(-2180,0,104),FVector(-2510,0,104));};
		auto EntradaPrueba=[PCPrueba](FKey K,bool Abajo){
			PCPrueba->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),K,
				Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
		};
		Despues(.3f,[this,P,PCPrueba](){
			P->TeleportTo(PuntoLocal(FVector(-1780,0,110)),FRotator(0,180,0));
			PCPrueba->SetControlRotation(FRotator(-8,180,0));
		});
		Despues(1.f,[this,Puerta,Bloquea](){
			UE_LOG(LogTemp,Display,TEXT("CARRO puertaCerrada=%d ventas=%d misiones=%d"),Puerta(),
				Bloquea(FVector(1880,0,103),FVector(2150,0,103)),Bloquea(FVector(0,870,103),FVector(0,1100,103)));
			FotoViaje(TEXT("Carro01"));
		});
		Despues(1.2f,[this](){AbrirCerrarTienda();});
		Despues(2.6f,[this,Puerta](){
			UE_LOG(LogTemp,Display,TEXT("CARRO pasoAbierto=%d"),!Puerta());
			FotoViaje(TEXT("Carro02"));
		});
		Despues(3.f,[this,P,PCPrueba,Carro](){
			Base->FijarMundoActual(ANaveBase::MundoMinas);
			Planeta->MostrarNave(true);
			P->TeleportTo(Carro->GetActorLocation()+FVector(-144,0,68),FRotator::ZeroRotator);
			PCPrueba->SetControlRotation(FRotator(-17,0,0));
			for(int I=0;I<6;++I)
			{
				auto* M=GetWorld()->SpawnActor<AMuestraVendible>(P->GetActorLocation()+FVector(0,0,150),FRotator::ZeroRotator);
				M->Configurar(I%2 ? TEXT("Cristal raro"):TEXT("Hongo brillante"),55,nullptr,nullptr,FVector(.33));
				M->Recoger(P);
				Cargada=M;
				ManejarCarretilla(P,true,0);
			}
		});
		Despues(3.6f,[this,Carro,P](){
			const bool Agarre=Carro->Agarrar(P);
			UE_LOG(LogTemp,Display,TEXT("CARRO agarre=%d carga=%d"),Agarre,Carro->Cantidad());
			FotoViaje(TEXT("Carro03"));
		});
		Despues(3.8f,[EntradaPrueba](){for(FKey K : {EKeys::W,EKeys::LeftShift,EKeys::SpaceBar,EKeys::R,EKeys::LeftMouseButton}) EntradaPrueba(K,true);});
		Despues(5.2f,[this,Carro,P,EntradaPrueba](){
			auto* K=P->FindComponentByClass<UKitFilo>();
			UE_LOG(LogTemp,Display,TEXT("CARRO empuja=%d velocidad=%.1f altura=%.1f armado=%.1f"),Carro->Empujando(),P->GetVelocity().Size(),P->GetActorLocation().Z-Carro->GetActorLocation().Z,float(K->EnArmas()));
			for(FKey Tecla : {EKeys::W,EKeys::LeftShift,EKeys::SpaceBar,EKeys::R,EKeys::LeftMouseButton}) EntradaPrueba(Tecla,false);
			Carro->Soltar();
			FotoViaje(TEXT("Carro04"));
		});
		Despues(5.6f,[this,Carro](){
			FActorSpawnParameters Params;
			Params.Owner=Planeta.Get();
			auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Carro->GetActorLocation()+FVector(149,0,-40),FRotator(0,180,0),Params);
			TWeakObjectPtr<AMonstruoPrueba> Atacante(M);
			Despues(3.2f,[this,Atacante,Carro](){
				UE_LOG(LogTemp,Display,TEXT("CARRO robo=%d estado=%s"),Carro->Cantidad(),*Carro->EstadoCarga());
				FotoViaje(TEXT("Carro05"));
				if(Atacante.IsValid())
				{
					FInfoDanoJE Info; Info.Cantidad=12;
					Atacante->RecibirDanoJE(Info);
				}
			});
		});
		Despues(9.4f,[this,Carro](){
			const int32 N=Carro->Cantidad();
			Carro->Aparcar(Planeta->PosicionRampa()+FVector(245,205,0),FRotator::ZeroRotator);
			const int32 Inicial=Base->NumGuardadas();
			const int32 EnNave=Carro->Descargar(Base.Get());
			const int32 Repetida=Carro->Descargar(Base.Get());
			TSet<AMuestraVendible*> Unicas;
			for(int32 I=0;I<Base->NumGuardadas();++I)
				if(auto* Item=Base->GuardadaEnOrden(I)) Unicas.Add(Item);
			const bool Completa=N==6 && EnNave==N && !Repetida && !Carro->Cantidad() && Unicas.Num()==Inicial+N;
			UE_LOG(LogTemp,Display,TEXT("CARGA_QA ok=%d repetida=%d unicas=%d"),Completa,Repetida,Unicas.Num());
			UE_LOG(LogTemp,Display,TEXT("CARRO_FIN recuperadas=%d descargadas=%d libre=%d"),N,EnNave,Base->HayCasillaLibre());
			if(Completa)
			{
				auto* Pieza=Base->SacarUltima();
				const bool Una=Pieza && Carro->Guardar(Pieza) && !Carro->Guardar(Pieza);
				const bool Retorno=Carro->Descargar(Base.Get())==1;
				auto* Otra=Base->SacarUltima();
				const bool Rechaza=Otra && !Base->Guardar(Base->GuardadaEnOrden(0)) && Base->Guardar(Otra);
				UE_LOG(LogTemp,Display,TEXT("CARGA_REINTENTO ok=%d"),Una && Retorno && Rechaza && Base->NumGuardadas()==Inicial+N && !Carro->Cantidad());
			}
		});
		Despues(10.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaMostradorNahra")))
	{
		if(FParse::Param(FCommandLine::Get(),TEXT("MostradorEN"))) FOpcionesJE::Get().bIngles=true;
		auto Tomar=[this](int32 Indice=0){
			auto* P=UGameplayStatics::GetPlayerPawn(this,0);
			if(!P || Cargada.IsValid())return;
			const float Radio=FParse::Param(FCommandLine::Get(),TEXT("BordeVenta"))?DistanciaVender-4.f:199.f;
			P->TeleportTo(PosicionVentas()-GetActorForwardVector()*Radio+FVector(0,0,97),GetActorRotation(),false,true);
			const auto& F=BotinNahra::Tabla[Indice];
			auto* M=GetWorld()->SpawnActor<AMuestraVendible>(P->GetActorLocation(),FRotator::ZeroRotator);
			M->Configurar(F.Nombre,F.Precio,MallaCubo.Get(),nullptr,F.Tamano);
			M->Recoger(P,false);
			Cargada=M;
		};
		auto TeclaBotin=[this](FKey Tecla,bool Abajo){
			auto* PC=UGameplayStatics::GetPlayerController(this,0);
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),Tecla,
				Abajo?IE_Pressed:IE_Released,Abajo?1.f:0.f,false,FPlatformTime::Cycles64()));
		};
		Despues(1.f,[this,Tomar,TeclaBotin](){
			const int Antes=Creditos,Turno=Ciclo;
			Tomar();
			Despues(.65f,[this](){
				const bool Bien=AyudaCarretilla.Contains(TEXT("[Y]")) && AyudaCarretilla.Contains(TEXT("340 cr")) &&
					AyudaCarretilla.Contains(IdiomaJE::Ingles()?TEXT("Covers quota"):TEXT("Cubre la cuota"));
				UE_LOG(LogTemp,Display,TEXT("MOSTRADOR_DECISION ok=%d"),Bien);
				FotoViaje(TEXT("Decidir"));
			});
			Despues(.9f,[TeclaBotin](){TeclaBotin(EKeys::Y,true);});
			Despues(1.f,[TeclaBotin](){TeclaBotin(EKeys::Y,false);});
			Despues(1.3f,[this,Tomar,Antes](){
				const auto* E=UGameplayStatics::GetPlayerPawn(this,0)->FindComponentByClass<UComponenteEquipoJE>();
				UE_LOG(LogTemp,Display,TEXT("MOSTRADOR_Y ok=%d"),E && E->Lleva(7) && !Cargada.IsValid() && Creditos==Antes);
				Tomar();
			});
			Despues(1.8f,[TeclaBotin](){TeclaBotin(EKeys::Y,true);});
			Despues(1.9f,[TeclaBotin](){TeclaBotin(EKeys::Y,false);});
			Despues(2.1f,[this](){UE_LOG(LogTemp,Display,TEXT("MOSTRADOR_DUP ok=%d"),Cargada.IsValid());FotoViaje(TEXT("Duplicado"));});
			Despues(2.4f,[TeclaBotin](){TeclaBotin(EKeys::E,true);});
			Despues(2.6f,[TeclaBotin](){TeclaBotin(EKeys::E,false);});
			Despues(3.f,[this,Antes,Turno](){
				UE_LOG(LogTemp,Display,TEXT("MOSTRADOR_E ok=%d pago=%d ciclo=%d"),!Cargada.IsValid() && Creditos==Antes+340 && Ciclo==Turno+1,Creditos-Antes,Ciclo);
				FotoViaje(TEXT("Pago"));
			});
			Despues(3.18f,[Tomar](){Tomar(4);});
			Despues(3.62f,[this](){
				const int32 Diferencia=MetaCiclo()-VentasCiclo-BotinNahra::Tabla[4].Precio;
				const bool Bien=Cargada.IsValid() && Diferencia>0 && AyudaCarretilla.Contains(FString::Printf(TEXT("%d cr"),Diferencia)) && !AyudaCarretilla.Contains(TEXT("[Y]"));
				UE_LOG(LogTemp,Display,TEXT("MOSTRADOR_CUOTA ok=%d %s"),Bien,*AyudaCarretilla);
				FotoViaje(TEXT("SaldoNahra"));
			});
		});
		Despues(4.8f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaBotinNahra")))
	{
		Despues(1.f,[this](){
			auto* P=UGameplayStatics::GetPlayerPawn(this,0);
			auto* E=P?P->FindComponentByClass<UComponenteEquipoJE>():nullptr;
			if(!E || !Planeta.IsValid() || !Base.IsValid()){UE_LOG(LogTemp,Error,TEXT("NAHRA sin mundo"));return;}
			const bool Arco=FParse::Param(FCommandLine::Get(),TEXT("BotinArcher"));
			auto* K=P->FindComponentByClass<UKitFilo>();
			if(!K || !K->ElegirArcher(Arco)){UE_LOG(LogTemp,Error,TEXT("NAHRA personaje"));return;}
			const FVector Sitio=P->GetActorLocation()+FVector(410,0,20);
			auto* J=GetWorld()->SpawnActorDeferred<AAracnidoVeta>(AAracnidoVeta::StaticClass(),FTransform(Sitio),Planeta.Get(),nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			J->Casta=AAracnidoVeta::ECasta::Matriarca;
			J->FinishSpawning(FTransform(Sitio));
			const int Antes=Planeta->RecursosVeta.Num();
			FInfoDanoJE D;D.Causante=P;D.Cantidad=100000;D.Origen=P->GetActorLocation();
			J->RecibirDanoJE(D);J->RecibirDanoJE(D);
			const int Num=Planeta->RecursosVeta.Num()-Antes;
			if(Num!=1){UE_LOG(LogTemp,Error,TEXT("NAHRA botin=%d"),Num);return;}
			auto* Material=Planeta->RecursosVeta[Antes].Get();
			const auto* M=Material ? BotinNahra::Buscar(Material->Nombre) : nullptr;
			if(!M || M->Equipable() || M->Precio!=Material->Valor){UE_LOG(LogTemp,Error,TEXT("NAHRA muestra incorrecta"));return;}
			// Probar por separado la compatibilidad con piezas físicas de partidas anteriores.
			const auto& Legado=BotinNahra::Tabla[1];
			auto* Pieza=GetWorld()->SpawnActor<AMuestraVendible>(Sitio,FRotator::ZeroRotator);
			if(!Pieza){UE_LOG(LogTemp,Error,TEXT("NAHRA sin pieza de prueba"));return;}
			Pieza->Configurar(Legado.Nombre,Legado.Precio,MallaCubo.Get(),nullptr,Legado.Tamano,false);
			const int Inicial=Creditos;
			const int Ventas=GanadoEnVentas;
			const int Valor=Material->Valor;
			auto* F=BotinNahra::Buscar(Pieza->Nombre);
			const bool Carga=Base->Guardar(Pieza);
			auto* Retirada=Base->SacarUltima();
			if(!F || Retirada!=Pieza){UE_LOG(LogTemp,Error,TEXT("NAHRA casillero"));return;}
			Pieza->Recoger(P,false);Cargada=Pieza;
			const bool Conserva=ConservarNahra(P) && !Cargada.IsValid() && Creditos==Inicial && E->Lleva(F->Id);
			const bool Repetida=!E->ObtenerVeta(F->Id);
			Material->Recoger(P,false);Cargada=Material;
			Vender(P);
			const bool Venta=Creditos==Inicial+Valor && GanadoEnVentas==Ventas+Valor && !Cargada.IsValid();
			for(int Id:{7,8,9}) E->ObtenerVeta(Id);
			bool Equipado=E->Lleva(7) && E->Lleva(8) && E->Lleva(9);
			const bool Bien=Carga && Conserva && Venta && Repetida && Equipado;
			UE_LOG(LogTemp,Display,TEXT("NAHRA_INVENTARIO ok=%d carga=%d conserva=%d venta=%d duplicado=%d equipo=%d"),Bien,Carga,Conserva,Venta,Repetida,Equipado);
			auto* Enemigo=GetWorld()->SpawnActor<AMonstruoPrueba>(Sitio,FRotator::ZeroRotator);
			if(!Enemigo) return;
			FInfoDanoJE Golpe;
			Golpe.Causante=P;Golpe.Origen=P->GetActorLocation();Golpe.Cantidad=1;
			Golpe.Tipo=EtiquetasJE::Ataque_Ligero.GetTag();
			for(int I=0;I<2;++I) ULibreriaCombateJE::AplicarDano(Enemigo,Golpe);
			const float Inicio=Enemigo->VidaActual();
			TWeakObjectPtr<AMonstruoPrueba> Ref=Enemigo;
			Despues(3.35f,[Ref,Inicio](){
				const float D=Ref.IsValid()?Inicio-Ref->VidaActual():0.f;
				UE_LOG(LogTemp,Display,TEXT("NAHRA_PODERES ok=%d dano=%.2f"),FMath::IsNearlyEqual(D,72.f,.2f),D);
			});
		});
		Despues(2.f,[this](){FotoViaje(TEXT("NahraArsenal"));});
		Despues(2.5f,[this](){
			auto* PC=UGameplayStatics::GetPlayerController(this,0);
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::Tab,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
		});
		Despues(3.f,[this](){FotoViaje(TEXT("NahraTab"));});
		Despues(3.2f,[this](){
			auto* PC=UGameplayStatics::GetPlayerController(this,0);
			PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),EKeys::Tab,IE_Released,0.f,false,FPlatformTime::Cycles64()));
		});
		Despues(5.f,[this](){UE_LOG(LogTemp,Display,TEXT("NAHRA_FIN"));GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaMercado")) && Base.IsValid())
	{
		// Perfil aislado. El cliente debe recorrer la ruta real y llegar a la fila.
		if(FParse::Param(FCommandLine::Get(),TEXT("PrimerEncargo")))
		{
			bGuardarEconomia=false;
			MaxClientes=1;
			ProbabilidadEncargo=.00001f;
			Despues(.6f,[this](){
				const bool Cerrada=GuiaTablero().StartsWith(TEXT("Abre"));
				if (!bTiendaAbierta) AbrirCerrarTienda();
				TiempoProximoCliente=0;
				const bool Esperando=GuiaTablero().StartsWith(TEXT("Espera"));
				Despues(Restaurante.IsValid()?72.f:36.f,[this,Cerrada,Esperando](){
					const bool Oferta=GuiaTablero().StartsWith(TEXT("Acepta"));
					const bool Bien=Cerrada && Esperando && Oferta && AceptarContrato(INDEX_NONE);
					UE_LOG(LogTemp,Display,TEXT("PRIMER_ENCARGO ok=%d cerrado=%d espera=%d oferta=%d"),int(Bien),int(Cerrada),int(Esperando),int(Oferta));
				});
			});
			Despues(Restaurante.IsValid()?74.f:38.f,[this](){FotoViaje(TEXT("ContratoQA"));});
			Despues(Restaurante.IsValid()?75.f:39.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		}
		else if(FParse::Param(FCommandLine::Get(),TEXT("FinContrato")))
		{
			Despues(1.f,[this](){
				const bool Bien=ContratoActivo==INDEX_NONE && Contratos[0].bCumplido
					&& !Contratos[1].bCumplido && Contratos[1].Cliente==TEXT("Vexi")
					&& !Cargada.IsValid() && Creditos==738 && VentasCiclo==238;
				UE_LOG(LogTemp,Display,TEXT("CONTRATO_FIN ok=%d saldo=%d ventas=%d"),int(Bien),Creditos,VentasCiclo);
				GEngine->Exec(GetWorld(),TEXT("quit"));
			});
		}
		else if(FParse::Param(FCommandLine::Get(),TEXT("VerJaulas")))
		{
			bGuardarEconomia=false;
			Despues(.6f,[this](){
				const FVector Centro=PuntoLocal(FVector(-1250,0,120)), Ojo=Centro+FVector(180,-32,44);
				auto* Vista=GetWorld()->SpawnActor<ACameraActor>(Ojo,(Centro-Ojo).Rotation());
				if(!Vista) return;
				Vista->GetCameraComponent()->SetFieldOfView(60);
				GetWorld()->GetFirstPlayerController()->SetViewTarget(Vista);
				int32 I=-1;
				for(const TCHAR* Tipo : {TEXT("Polilla"),TEXT("Acechador"),TEXT("Fundidor")})
				{
					auto* M=GetWorld()->SpawnActor<AMuestraVendible>(Centro,FRotator::ZeroRotator);
					if(!M) continue;
					M->Configurar(FString(TEXT("Jaula · "))+Tipo,210,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),nullptr,FVector(.42,.36,.48),true);
					M->Encerrar(GetRootComponent(),Centro+FVector(0,62*I++,0));
				}
			});
			Despues(2.f,[this](){FotoViaje(TEXT("JaulasQA"));});
			Despues(3.f,[this](){UE_LOG(LogTemp,Display,TEXT("JAULAS_FIN")); GEngine->Exec(GetWorld(),TEXT("quit"));});
		}
		else if(FParse::Param(FCommandLine::Get(),TEXT("RecargarMercado")))
		{
			Despues(1.f,[this](){
				const auto* Caja=Base->GuardadaEnOrden(0);
				const bool Bien=Creditos==500+VentasCiclo && VentasCiclo==FMath::RoundToInt(70*MargenVenta)+35
					&& ContratoActivo==0 && Contratos[0].Entregadas==1 && Contratos[0].Cantidad==2
					&& Contratos[0].Bono==80 && Contratos[1].Muestra==TEXT("Cristal raro")
					&& Ciclo==1 && ViajesCiclo==1 && !EnVenta[0].IsValid() && EnVenta[1].IsValid()
					&& EnVenta[1]->Nombre==TEXT("Chatarra") && Caja && Caja->Nombre==TEXT("Huevo de bicho")
					&& Base->NumGuardadas()==1 && EnJaula[0].IsValid() && EnJaula[0]->TiempoEnJaula>=25
					&& EnJaula[0]->Valor>EnJaula[0]->ValorBase && Cargada.IsValid() && Cargada->Valor==35;
				UE_LOG(LogTemp,Display,TEXT("MERCADO_RECARGA ok=%d saldo=%d ventas=%d casillas=%d segundos=%.1f"),int(Bien),Creditos,VentasCiclo,Base->NumGuardadas(),EnJaula[0].IsValid()?EnJaula[0]->TiempoEnJaula:0.f);
				if (Bien && EsDelContrato(Cargada.Get())) Vender(UGameplayStatics::GetPlayerPawn(this,0));
				GEngine->Exec(GetWorld(),TEXT("quit"));
			});
		}
		else
		{
			Despues(.5f,[this](){
				auto Crear=[this](const TCHAR* Nombre,int32 Precio,bool Vivo=false)
				{
					FActorSpawnParameters Params;
					Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					auto* M=GetWorld()->SpawnActor<AMuestraVendible>(PuntoLocal(FVector(0,0,100)),FRotator::ZeroRotator,Params);
					M->Configurar(Nombre,Precio,MallaCubo.Get(),nullptr,FVector(.36),Vivo);
					return M;
				};
				Creditos=500;
				ViajesCiclo=1;
				RegistrarEncargo(TEXT("Glorp"),TEXT("Hongo brillante"),2);
				RegistrarEncargo(TEXT("Vexi"),TEXT("Cristal raro"),1);
				AceptarContrato(0);
				Cargada=Crear(TEXT("Hongo brillante"),35,true);
				Vender(UGameplayStatics::GetPlayerPawn(this,0));
				Cargada=Crear(TEXT("Cristal raro"),70);
				PonerEnExhibidor(0);
				Cargada=Crear(TEXT("Jaula · Polilla"),210,true);
				Cargada->TiempoEnJaula=25;
				GuardarEnJaula(0);
				Base->Guardar(Crear(TEXT("Huevo de bicho"),95,true));
				MaxClientes=1;
				ProbabilidadEncargo=0;
				TiempoProximoCliente=0;
				if(!bTiendaAbierta) AbrirCerrarTienda();
			});
			// El estacionamiento queda más lejos que la puerta de antes.
			Despues(Restaurante.IsValid()?92.f:46.f,[this](){
				UE_LOG(LogTemp,Error,TEXT("MERCADO_TIMEOUT"));
				GEngine->Exec(GetWorld(),TEXT("quit"));
			});
		}
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaImpactos")))
	{
		Despues(1.f,[this](){
			const FVector Centro=PuntoLocal(FVector(-1250,0,0));
			if(auto* JugadorQA=UGameplayStatics::GetPlayerPawn(this,0))
				JugadorQA->SetActorLocation(Centro+FVector(970,0,100));
			const FVector Ojo=Centro+FVector(610,-10,212);
			auto* Vista=GetWorld()->SpawnActor<ACameraActor>(Ojo,(Centro+FVector(0,0,119)-Ojo).Rotation());
			if(!Vista) return;
			Vista->GetCameraComponent()->SetFieldOfView(70);
			GetWorld()->GetFirstPlayerController()->SetViewTarget(Vista);
			TArray<TWeakObjectPtr<AMonstruoPrueba>> Grupo;
			for(UClass* Clase : {AFundidorVeta::StaticClass(),AMonstruoPrueba::StaticClass(),APolillaVeta::StaticClass()})
			{
				auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Clase,Centro+FVector(0,245*(Grupo.Num()-1),40),FRotator::ZeroRotator);
				if(!M) return;
				M->Aturdir(2.f);
				Grupo.Add(M);
			}
			auto Aplicar=[Grupo](float Dano){
				int32 N=0;
				for(auto M : Grupo) if(M.IsValid())
				{
					FInfoDanoJE Info;
					Info.Cantidad=Dano;
					Info.Origen=M->GetActorLocation()+FVector(150,180,50);
					Info.Empuje=200;
					if(M->RecibirDanoJE(Info)>0) ++N;
				}
				return N;
			};
			Despues(.4f,[this](){FotoViaje(TEXT("AturdidosQA"));});
			Despues(.75f,[Aplicar](){Aplicar(22);});
			Despues(.82f,[this](){FotoViaje(TEXT("ReaccionQA"));});
			Despues(1.5f,[Aplicar](){Aplicar(5000);});
			Despues(1.63f,[this](){FotoViaje(TEXT("RupturaQA"));});
			Despues(1.96f,[this](){FotoViaje(TEXT("CaidaQA"));});
			Despues(2.17f,[this](){FotoViaje(TEXT("SueloQA"));});
			Despues(2.3f,[Aplicar,Grupo](){
				int32 Muertos=0;
				for(auto M : Grupo) if(M.IsValid() && !M->EstaVivo()) ++Muertos;
				UE_LOG(LogTemp,Display,TEXT("IMPACTOS_FIN muertos=%d repetidos=%d"),Muertos,Aplicar(50));
			});
		});
		Despues(5.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaManos")))
	{
		auto* P=UGameplayStatics::GetPlayerPawn(this,0);
		auto* K=P ? P->FindComponentByClass<UKitFilo>() : nullptr;
		auto* PCManos=GetWorld()->GetFirstPlayerController();
		if(!K || !PCManos) return;
		auto Tecla=[PCManos](FKey TeclaQA,bool Abajo){
			PCManos->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport,FInputDeviceId::CreateFromInternalId(0),
				TeclaQA,Abajo ? IE_Pressed : IE_Released,Abajo ? 1.f:0.f,false,FPlatformTime::Cycles64()));
		};
		auto Dar=[this,P](bool Pesada){
			if(Cargada.IsValid()) Cargada->Destroy();
			Cargada=GetWorld()->SpawnActor<AMuestraVendible>(P->GetActorLocation()+P->GetActorForwardVector()*84-FVector(0,0,52),FRotator::ZeroRotator);
			if(!Cargada.IsValid()) return;
			Cargada->Configurar(Pesada ? TEXT("Jaula · Polilla"):TEXT("Cristal raro"),70,MallaCubo.Get(),nullptr,Pesada ? FVector(.42,.36,.48):FVector(.28),Pesada);
			Cargada->Recoger(P);
		};
		Despues(.5f,[this,PCManos,P,K](){
			K->ElegirArcher(true);
			const FVector Ojo=P->GetActorLocation()+P->GetActorRotation().RotateVector(FVector(235,-180,57));
			auto* Vista=GetWorld()->SpawnActor<ACameraActor>(Ojo,(P->GetActorLocation()+FVector(0,0,16)-Ojo).Rotation());
			if(Vista){Vista->GetCameraComponent()->SetFieldOfView(53); PCManos->SetViewTarget(Vista);}
		});
		Despues(.9f,[Dar](){Dar(false);});
		Despues(1.45f,[this](){FotoViaje(TEXT("ManoArcher"));});
		Despues(1.6f,[Tecla](){Tecla(EKeys::LeftMouseButton,true);});
		Despues(2.1f,[K,Tecla](){
			UE_LOG(LogTemp,Display,TEXT("MANOS arco=%f carga=%d archer=%d"),K->TensionArco(),K->ManosOcupadas(),K->EsArcher());
			Tecla(EKeys::LeftMouseButton,false);
		});
		Despues(2.3f,[Tecla](){Tecla(EKeys::F,true);});
		Despues(2.5f,[Tecla](){Tecla(EKeys::F,false);});
		Despues(3.1f,[Dar](){Dar(true);});
		Despues(3.8f,[this,Tecla](){FotoViaje(TEXT("DosManos"));Tecla(EKeys::F,true);});
		Despues(4.1f,[Tecla,K](){Tecla(EKeys::F,false); UE_LOG(LogTemp,Display,TEXT("MANOS pesada=%d"),K->ManosOcupadas());});
		Despues(4.5f,[this,P,K](){
			if(Cargada.IsValid()) Cargada->Soltar(P->GetActorLocation()+P->GetActorForwardVector()*120);
			UE_LOG(LogTemp,Display,TEXT("MANOS libre=%d"),K->ManosOcupadas());
			K->ElegirArcher(false);
		});
		Despues(5.f,[Dar](){Dar(true);});
		Despues(5.7f,[this,Tecla](){FotoViaje(TEXT("DosFilo"));Tecla(EKeys::LeftMouseButton,true);});
		Despues(6.f,[Tecla](){Tecla(EKeys::LeftMouseButton,false);});
		Despues(6.5f,[Dar](){Dar(false);});
		Despues(7.1f,[Tecla](){Tecla(EKeys::LeftMouseButton,true);});
		Despues(7.4f,[Tecla](){Tecla(EKeys::LeftMouseButton,false);});
		Despues(8.f,[this,K](){UE_LOG(LogTemp,Display,TEXT("MANOS_FIN filo=%d carga=%d"),!K->EsArcher(),K->ManosOcupadas());GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaRutas")))
	{
		Despues(1.f,[this](){
			if(!Planeta.IsValid()) return;
			const FVector Origen=GetActorLocation()+FVector(0,0,32500);
			TArray<TWeakObjectPtr<AMonstruoPrueba>> Grupo;
			TArray<FVector> Metas;
			for(int32 I=0;I<6;++I)
			{
				const FVector BasePista=Origen+FVector(0,1900*I,0);
				auto Bloque=[this,BasePista](FVector Pos,FVector Tam,float Inclinacion=0.f){
					auto* C=NewObject<UStaticMeshComponent>(this);
					C->SetStaticMesh(MallaCubo.Get());
					C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
					C->SetWorldLocationAndRotation(BasePista+Pos,FRotator(Inclinacion,0,0));
					C->SetWorldScale3D(Tam/100.);
					C->RegisterComponent();
					return C;
				};
				if(I==2 || I==3)
				{
					// Zanja de 240 cm con un puente lateral.
					for(int S:{-1,1}) Bloque(FVector(S*510,0,-50),FVector(780,1600,100));
					Bloque(FVector(0,360,-50),FVector(240,300,100));
				}
				else if(I==4)
				{
					Bloque(FVector(-600,0,-50),FVector(600,1600,100));
					Bloque(FVector(600,0,100),FVector(600,1600,100));
					Bloque(FVector(0,0,65),FVector(630,1600,20),14.036f);
				}
				else Bloque(FVector(0,0,-50),FVector(1800,1600,100));
				if(I==0)
				{
					// Salir hacia atrás de una U antes de poder avanzar.
					Bloque(FVector(-140,0,160),FVector(40,430,320));
					for(int S:{-1,1}) Bloque(FVector(-330,S*195,160),FVector(420,40,320));
				}
				if(I==1)
					for(int S:{-1,1}) Bloque(FVector(0,S*150,160),FVector(90,220,320));
				if(I==5)
				{
					auto* Puerta=Bloque(FVector(0,0,160),FVector(50,380,320));
					Puerta->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Despues(1.f,[Puerta](){Puerta->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);});
				}
				FActorSpawnParameters Params;
				Params.Owner=Planeta.Get();
				Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				UClass* Clase=I==3 ? APolillaVeta::StaticClass() : I==1 ? AFundidorVeta::StaticClass() : AMonstruoPrueba::StaticClass();
				auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Clase,BasePista+FVector(520,0,I==4 ? 190:40),FRotator::ZeroRotator,Params);
				if(!M) return;
				Metas.Add(M->GetActorLocation());
				M->SetActorLocation(BasePista+FVector(I==0 ? -355 : -520,0,I==3 ? 149:0));
				Grupo.Add(M);
			}
			Despues(13.f,[Grupo,Metas](){
				int32 Pasan=0;
				for(int32 I=0;I<Grupo.Num();++I)
				{
					if(!Grupo[I].IsValid()) continue;
					const FVector Dif=Grupo[I]->GetActorLocation()-Metas[I];
					const bool Bien=Dif.Size2D()<300. && FMath::Abs(Dif.Z)<45.;
					Pasan+=int32(Bien);
					UE_LOG(LogTemp,Display,TEXT("RUTA_VETA pista=%d ok=%d delta=%s"),I,int32(Bien),*Dif.ToString());
				}
				UE_LOG(LogTemp,Display,TEXT("RUTAS_FIN aprobadas=%d/6"),Pasan);
			});
		});
		Despues(15.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaFauna")))
	{
		// La pista se sitúa fuera del mapa para no depender de la generación de la mina.
		Despues(1.f,[this](){
			auto* P=UGameplayStatics::GetPlayerPawn(this,0);
			if(!P || !Planeta.IsValid()) return;
			const FVector Centro=GetActorLocation()+FVector(0,0,32000);
			auto Bloque=[this,Centro](FVector Pos,FVector Tam){
				auto* C=NewObject<UStaticMeshComponent>(this);
				C->SetMobility(EComponentMobility::Movable);
				C->SetStaticMesh(MallaCubo.Get());
				C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				C->SetWorldLocation(Centro+Pos);
				C->SetWorldScale3D(Tam/100.);
				C->RegisterComponent();
				return C;
			};
			Bloque(FVector(0,0,-50),FVector(4400,3200,100));
			auto* Muro=Bloque(FVector(740,0,300),FVector(40,2900,600));
			P->SetActorLocation(Centro+FVector(1260,0,99));
			FActorSpawnParameters Params;
			Params.Owner=Planeta.Get();
			Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			TArray<AMonstruoPrueba*> Grupo;
			TArray<FVector> Inicio;
			for(UClass* Clase : {AMonstruoPrueba::StaticClass(),AFundidorVeta::StaticClass(),APolillaVeta::StaticClass()})
			{
				auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Clase,Centro+FVector(0,520*(Grupo.Num()-1),40),FRotator::ZeroRotator,Params);
				if(!M) return;
				Grupo.Add(M);
				Inicio.Add(M->GetActorLocation());
			}
			Despues(2.6f,[this,Grupo,Inicio,P,Muro](){
				int32 Patrullas=0;
				for(int32 I=0;I<3;++I)
					if(!Grupo[I]->ApuntaA(P) && FVector::Dist2D(Grupo[I]->GetActorLocation(),Inicio[I])>35.) ++Patrullas;
				Muro->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Despues(1.1f,[this,Grupo,Inicio,P,Muro,Patrullas](){
					int32 Vistos=0;
					TArray<FVector> Antes;
					for(auto* M:Grupo){ Vistos+=int32(M->ApuntaA(P)); Antes.Add(M->GetActorLocation()); }
					Muro->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					Despues(.85f,[this,Grupo,Inicio,P,Antes,Patrullas,Vistos](){
						int32 Buscan=0;
						for(int32 I=0;I<3;++I)
						{
							const FVector DeltaRastro=Grupo[I]->GetActorLocation()-Antes[I];
							const bool Busca=!Grupo[I]->ApuntaA(P) && DeltaRastro.X>40.;
							UE_LOG(LogTemp,Display,TEXT("FAUNA_RASTRO %s ok=%d ve=%d avance=%.1f"),*Grupo[I]->GetName(),Busca,Grupo[I]->ApuntaA(P),DeltaRastro.X);
							if(Busca) ++Buscan;
						}
						// Rastreo + memoria del mas insistente y el camino de vuelta.
						Despues(19.f,[Grupo,Inicio,P,Patrullas,Vistos,Buscan](){
							int32 Regresos=0;
							for(int32 I=0;I<3;++I)
								if(!Grupo[I]->ApuntaA(P) && FVector::Dist2D(Grupo[I]->GetActorLocation(),Inicio[I])<315.) ++Regresos;
							UE_LOG(LogTemp,Display,TEXT("FAUNA_FIN ok=%d patrulla=%d deteccion=%d rastro=%d regreso=%d"),
								int32(Patrullas==3 && Vistos==3 && Buscan==3 && Regresos==3),Patrullas,Vistos,Buscan,Regresos);
						});
					});
				});
			});
		});
		Despues(26.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaBio")))
	{
		Despues(1.f,[this]()
		{
			auto* P=UGameplayStatics::GetPlayerPawn(this,0);
			auto* K=P ? P->FindComponentByClass<UKitFilo>() : nullptr;
			if(!K || !Planeta.IsValid()) return;
			int32 Total=0, Capturas=0, Cortes=0;
			TArray<AMonstruoPrueba*> Fauna;
			for(TActorIterator<AMonstruoPrueba> It(GetWorld());It;++It)
				if(It->GetOwner()==Planeta.Get()) Fauna.Add(*It);
			TSet<UClass*> Vistos;
			for(auto* M : Fauna)
			{
				++Total;
				// Los guardianes no se capturan.
				if(M->Tipo()!=ETipoEnemigoJE::Normal || Vistos.Contains(M->GetClass())) continue;
				Vistos.Add(M->GetClass());
				P->SetActorLocation(M->GetActorLocation()+FVector(110,0,60));
				M->Aturdir(6);
				ActualizarCaptura(P,true,true,.8f);
				++K->GolpesRecibidos;
				ActualizarCaptura(P,true,false,.8f);
				if(!Cargada.IsValid() && TiempoCaptura==0) ++Cortes;
				for(int I=0;I<90;++I) ActualizarCaptura(P,true,I==0,1.f/60);
				if(Cargada.IsValid())
				{
					++Capturas;
					Cargada->Destroy();
					Cargada.Reset();
				}
			}
			RegistrarVenta(MetaCiclo());
			const bool Exito=Ciclo==2 && VentasCiclo==0;
			ViajesCiclo=3;
			FString Msg;
			const int32 CreditosAntes=Creditos;
			// La primera orden avisa sin tocar nada; la segunda cierra la partida.
			const bool Avisa=!Despegar(ANaveBase::MundoMinas,Msg) && ViajesCiclo==3 && Ciclo==2;
			const bool Fallo=Avisa && !Despegar(ANaveBase::MundoMinas,Msg) && Creditos==CreditosAntes && ViajesCiclo==0 && Ciclo==1;
			UE_LOG(LogTemp,Display,TEXT("BIO_FIN fauna=%d capturas=%d cortes=%d cuota=%d reinicio=%d"),Total,Capturas,Cortes,Exito,Fallo);
		});
		// Antes de que el resumen detenga el mundo y con él este reloj.
		Despues(1.2f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
#if !UE_BUILD_SHIPPING
	PrepararPartidaQA();
	PrepararRegresoQA();
	PrepararSaldoQA();
#endif
	if(FParse::Param(FCommandLine::Get(),TEXT("PruebaCierre")))
	{
		// El resumen detiene el mundo, así que la prueba lleva su propio reloj.
		if(FParse::Param(FCommandLine::Get(),TEXT("CierreEN"))) FOpcionesJE::Get().bIngles=true;
		auto En=[this](float S,TFunction<void()> Que)
		{
			TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo,Que](float){ if(Yo.IsValid()) Que(); return false; }),S);
		};
		En(2.f,[this]()
		{
			auto* P=UGameplayStatics::GetPlayerPawn(this,0);
			if(!P) return;
			const TCHAR* Tipos[]={TEXT("Acechador"),TEXT("Fundidor"),TEXT("Polilla")};
			for(int32 I=0;I<3;++I)
				if(auto* M=GetWorld()->SpawnActor<AMuestraVendible>(P->GetActorLocation()+P->GetActorForwardVector()*60+P->GetActorRightVector()*(105+I*62),P->GetActorRotation()+FRotator(0,150,0)))
				{
					M->Configurar(FString(TEXT("Jaula · "))+Tipos[I],210,MallaCubo.Get(),nullptr,FVector(.42,.36,.48),true);
					int32 Vivas=0;
					TArray<USkeletalMeshComponent*> Pieles;
					M->GetComponents(Pieles);
					for(auto* Piel:Pieles) Vivas+=Piel->GetSkeletalMeshAsset()!=nullptr;
					UE_LOG(LogTemp,Display,TEXT("CIERRE_JAULA %s viva=%d"),Tipos[I],Vivas);
				}
		});
		En(5.f,[this](){FotoNave(TEXT("CierreJaulas"));});
		En(7.f,[this]()
		{
			Creditos=640; ViajesCiclo=3; VentasCiclo=120; Ciclo=2;
			FString Msg;
			const bool Avisa=!Despegar(ANaveBase::MundoMinas,Msg) && ViajesCiclo==3 && Ciclo==2 && VentasCiclo==120;
			UE_LOG(LogTemp,Display,TEXT("CIERRE_AVISO ok=%d %s"),Avisa,*Msg);
			const bool Falla=!Despegar(ANaveBase::MundoMinas,Msg) && ViajesCiclo==0 && Ciclo==1 && VentasCiclo==0 && Creditos==640;
			UE_LOG(LogTemp,Display,TEXT("CIERRE_FALLO ok=%d %s"),Falla,*Msg);
		});
		En(10.f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("CIERRE_PANTALLA fallo=%d"),UInterfazJE::HayMenu(this) && GetWorld()->IsPaused());
			FotoNave(TEXT("CierreCuota"));
		});
		En(11.f,[this](){ GetWorld()->GetSubsystem<UInterfazJE>()->PedirReanudar(); });
		En(13.f,[this]()
		{
			if(!Planeta.IsValid()) return;
			CelebrarVeta();
			const bool Antes=bFinalVisto;
			Planeta->FijarHistoria(1000);
			CelebrarVeta();
			UE_LOG(LogTemp,Display,TEXT("CIERRE_FINAL ok=%d"),!Antes && bFinalVisto);
		});
		En(16.f,[this]()
		{
			UE_LOG(LogTemp,Display,TEXT("CIERRE_PANTALLA final=%d"),UInterfazJE::HayMenu(this) && GetWorld()->IsPaused());
			FotoNave(TEXT("CierreVeta"));
		});
		En(17.f,[this](){ GetWorld()->GetSubsystem<UInterfazJE>()->PedirReanudar(); });
		En(18.5f,[this]()
		{
			CelebrarVeta();
			UE_LOG(LogTemp,Display,TEXT("CIERRE_FIN libre=%d"),!UInterfazJE::HayMenu(this) && !GetWorld()->IsPaused());
		});
		En(20.f,[this]()
		{
			// Lectura del HUD con el texto más grande.
			FOpcionesJE::Get().TamanoTexto=1.3f;
			GetWorld()->GetSubsystem<UInterfazJE>()->AplicarOpciones();
		});
		En(21.f,[this](){FotoNave(TEXT("CierreTextoGrande"));});
		En(22.f,[this](){ GetWorld()->GetSubsystem<UInterfazJE>()->PedirPausa(); });
		En(23.5f,[this](){FotoNave(TEXT("CierrePausaGrande"));});
		En(25.f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
	}
	bMedirCuadros=FParse::Param(FCommandLine::Get(),TEXT("PruebaContacto"));
	if (bMedirCuadros)
	{
		Despues(.6f,[this]()
		{
			APawn* P=UGameplayStatics::GetPlayerPawn(this,0);
			if (!P) return;
			auto* M=GetWorld()->SpawnActor<AMuestraVendible>(PuntoLocal(FVector(-1300,380,120)),FRotator::ZeroRotator);
			if (!M) return;
			TWeakObjectPtr<AMuestraVendible> Objeto(M);
			M->Recoger(P);
			Despues(.4f,[this,Objeto,P]()
			{
				if (!Objeto.IsValid()) return;
				const FVector Pos=P->GetActorLocation();
				const bool Libre=Objeto->Soltar(Pos+P->GetActorForwardVector()*90+FVector(0,0,20));
				UE_LOG(LogTemp,Display,TEXT("CONTACTO suelta=%d pisoPersonaje=%.2f"),Libre,Pos.Z-P->GetSimpleCollisionHalfHeight()-GetActorLocation().Z);
			});
			Despues(2.8f,[this,Objeto]()
			{
				if (!Objeto.IsValid()) return;
				const float Z=Objeto->GetActorLocation().Z-GetActorLocation().Z;
				FHitResult Piso;
				FCollisionQueryParams Params(SCENE_QUERY_STAT(PruebaContactoJE),false,Objeto.Get());
				const FVector Centro=Objeto->GetActorLocation();
				const bool HayPiso=GetWorld()->LineTraceSingleByChannel(Piso,Centro,Centro-FVector(0,0,75),ECC_PhysicsBody,Params);
				const float Error=HayPiso ? FMath::Abs(float(Centro.Z-Piso.ImpactPoint.Z)-17.5f) : -1.f;
				UE_LOG(LogTemp,Display,TEXT("CONTACTO estable=%d error_cm=%.3f"),HayPiso && Error<.75f && Objeto->GetVelocity().Size()<2,Error);
				UE_LOG(LogTemp,Display,TEXT("CONTACTO centro=%.2f radio=17.5 velocidad=%.2f"),Z,Objeto->GetVelocity().Size());
				Objeto->Destroy();
			});
		});
	}
#if !UE_BUILD_SHIPPING
	if (Base.IsValid()) PrepararMejorasQA(GetWorld()->GetFirstPlayerController());
#endif
	if (FParse::Param(FCommandLine::Get(), TEXT("FotosNave")))
	{
		PrepararFotosNave();
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("FotosViaje")))
	{
		PrepararFotosViaje();
	}
}

void ANaveTiendaBlockout::Despues(float Segundos, TFunction<void()> Que)
{
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateLambda([Que]() { Que(); }), Segundos, false);
}

void ANaveTiendaBlockout::FotoNave(const FString& Nombre)
{
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("FotosNave") / (Nombre + TEXT(".png")), true, false);
	UE_LOG(LogTemp, Display, TEXT("FOTO_NAVE %s"), *Nombre);
}

#include "PruebaPartida.inl"
#include "PruebaRegreso.inl"
#include "PruebaSaldo.inl"
#include "FotosPunto.inl"

void ANaveTiendaBlockout::PrepararFotosNave()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !Base.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("FOTOS_NAVE: falta jugador o nave"));
		return;
	}
#if !UE_BUILD_SHIPPING
	if(PrepararFotosPunto(PC) || PrepararRestauranteQA(PC)) return;
	// Prueba aislada con el peón y su propia cámara, antes de crear la cámara de producto.
	if(FParse::Param(FCommandLine::Get(),TEXT("FotosBrujula")))
	{
		TWeakObjectPtr<APlayerController> Piloto(PC);
		if(FParse::Param(FCommandLine::Get(),TEXT("BrujulaArcher")))
		{
			Despues(1.f,[Piloto](){
				APawn* Peon=Piloto.IsValid()?Piloto->GetPawn():nullptr;
				auto* Kit=Peon?Peon->FindComponentByClass<UKitFilo>():nullptr;
				if(!Kit || !Kit->ElegirArcher(true))
				{
					UE_LOG(LogTemp,Error,TEXT("BRUJULA no se pudo seleccionar Archer"));
				}
			});
		}
		int32 N=0;
		auto Vista=[&](double X,double Y,double Z,float Giro,float Angulo){
			const float Hora=5.65f+1.65f*N;
			Despues(Hora,[this,Piloto,X,Y,Z,Giro,Angulo,N](){
				APawn* Peon=Piloto.IsValid()?Piloto->GetPawn():nullptr;
				if(!Peon || !Base.IsValid()) return;
				const FTransform Marco=Base->GetActorTransform();
				const FRotator Rumbo=Marco.TransformRotation(FRotator(0,Giro,0).Quaternion()).Rotator();
				const bool Acceso=Peon->TeleportTo(Marco.TransformPosition(FVector(X,Y,Z)),Rumbo);
				Piloto->SetControlRotation(Rumbo+FRotator(Angulo,0,0));
				UE_LOG(LogTemp,Display,TEXT("BRUJULA_QA vista=%d acceso=%d local=%s"),N,Acceso,*Marco.InverseTransformPosition(Peon->GetActorLocation()).ToString());
			});
			if(!FParse::Param(FCommandLine::Get(),TEXT("MedirBrujula")))
				Despues(Hora+1.32f,[this,N](){FotoNave(FString::Printf(TEXT("Brujula%d"),N));});
			++N;
		};
		Vista(-580,0,100,0,0);
		Vista(-465,-40,100,61,0);
		Vista(-553,123,100,83,-7);
		Vista(-345,-82,100,-59,-4);
		Vista(54,36,100,88,-3);
		Vista(-524,1,100,157,1);
		Vista(-430,-149,100,9,-2);
		Vista(87,-185,100,0,7);
		Vista(407,-62,180,-82,-4);
		Vista(383,94,180,8,0);
		Vista(489,225,180,-11,2);
		Vista(610,-161,180,1,7);
		Vista(397,-202,180,166,1);
		Vista(-478,-157,100,22,27);
		Despues(5.8f+1.65f*N,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
#endif
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	if (Cam)
	{
		Cam->GetCameraComponent()->SetFieldOfView(80.f);
		Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	TWeakObjectPtr<ACameraActor> CamW(Cam);
	TWeakObjectPtr<APlayerController> PCW(PC);
	auto Mirar = [CamW, PCW](const FTransform& T)
	{
		if (CamW.IsValid() && PCW.IsValid())
		{
			CamW->SetActorTransform(T);
			PCW->SetViewTargetWithBlend(CamW.Get(), 0.f);
		}
	};
	// Recorrido exclusivo de la prueba fotográfica, sin cambiar el inicio de una partida.
	if(FParse::Param(FCommandLine::Get(),TEXT("FotosDistrito")))
	{
		auto Toma=[this,Mirar](float Hora,AActor* Lugar,FVector Ojo,FVector Centro,FString Nombre)
		{
			if(!Lugar) return;
			const FTransform Marco=Lugar->GetActorTransform();
			const FTransform Pose=FTransform((Centro-Ojo).Rotation(),Ojo)*Marco;
			Despues(Hora+3.f,[Mirar,Pose](){ Mirar(Pose); });
			Despues(Hora+3.83f,[this,Nombre](){ FotoNave(Nombre); });
		};
		if(FParse::Param(FCommandLine::Get(),TEXT("FotosCarga")))
		{
			Toma(0.f,Base.Get(),FVector(-400,109,174),FVector(-400,-377,157),TEXT("Carga1"));
			Toma(1.4f,Base.Get(),FVector(-786,22,183),FVector(-363,-371,145),TEXT("Carga2"));
			Toma(2.8f,this,FVector(1700,392,178),FVector(1700,1010,180),TEXT("Carga3"));
			Toma(4.2f,this,FVector(985,369,183),FVector(1710,1000,183),TEXT("Carga4"));
			Toma(5.6f,Base.Get(),FVector(155,41,180),FVector(-112,404,163),TEXT("Carga5"));
			Toma(7.f,this,FVector(-150,-420,196),FVector(1080,-1190,216),TEXT("Carga6"));
			Toma(8.4f,this,FVector(-1120,518,183),FVector(-1050,1200,208),TEXT("Carga7"));
			Toma(10.2f,this,FVector(1700,485,175),FVector(1700,1010,168),TEXT("Carga8"));
			Despues(12.6f,[this,PCW](){
				if(!PCW.IsValid() || !PCW->GetPawn()) return;
				APawn* Peon=PCW->GetPawn();
				// Comprobar el primer contacto de una cápsula en ambos lados del pasillo.
				auto Medir=[this,Peon](AActor* Zona,FVector Desde,FVector Hasta,float Frente){
					FHitResult Hit;
					const auto Marco=Zona->GetActorTransform();
					const bool Choca=GetWorld()->SweepSingleByChannel(Hit,Marco.TransformPosition(Desde),Marco.TransformPosition(Hasta),
						FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(32,85),FCollisionQueryParams(NAME_None,false,Peon));
					const float Y=Choca ? FMath::Abs(Marco.InverseTransformPosition(Hit.ImpactPoint).Y) : -1;
					UE_LOG(LogTemp,Display,TEXT("PRUEBA_PILAR x=%.0f y=%.0f frente=%.1f esperado=%.1f ok=%d"),Desde.X,Hasta.Y,Y,Frente,FMath::Abs(Y-Frente)<5);
				};
				for(float S : {-1.f,1.f})
				{
					Medir(Base.Get(),FVector(-647,200*S,103),FVector(-647,411*S,103),342);
					Medir(Base.Get(),FVector(225,200*S,103),FVector(225,411*S,103),342);
					Medir(this,FVector(810,840*S,103),FVector(810,1250*S,103),1098);
					Medir(this,FVector(-1017,840*S,103),FVector(-1017,1250*S,103),1181);
				}
				Medir(this,FVector(1600,700,103),FVector(1600,1040,103),942);
				auto* M=GetWorld()->SpawnActor<AMuestraVendible>(Peon->GetActorLocation()+FVector(0,0,180),FRotator::ZeroRotator);
				if(!M) return;
				M->Configurar(TEXT("Hongo brillante"),55,nullptr,nullptr,FVector(.33),true);
				M->Recoger(Peon);
				Cargada=M;
				auto Probar=[&](FVector Destino,FRotator Giro,int32 Indice){
					const bool Acceso=Peon->TeleportTo(Destino,Giro);
					Interactuar(PCW.Get(),Peon);
					const bool Guardado=!Cargada.IsValid() && (Indice<0 ? Base->NumGuardadas()>0 : EnJaula[Indice].Get()==M);
					Interactuar(PCW.Get(),Peon);
					UE_LOG(LogTemp,Display,TEXT("PRUEBA_CARGA puesto=%d acceso=%d guarda=%d retira=%d"),Indice,Acceso,Guardado,Cargada.Get()==M);
				};
				Probar(Base->PosicionCasillero()+FVector(0,0,99),FRotator(0,-90,0),-1);
				for(int32 J=0;J<NumJaulas;++J) Probar(PuntoLocal(LocalJaula(J)+FVector(0,-135,99)),FRotator(0,90,0),J);
				GuardarEnJaula(0);
				Peon->TeleportTo(PuntoLocal(FVector(1000,540,99)),FRotator::ZeroRotator);
			});
			Despues(14.5f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
			return;
		}
		Toma(.9f,this,FVector(-1020,-173,201),FVector(1580,0,210),TEXT("D01_mercado"));
		Toma(2.5f,this,FVector(1110,311,192),FVector(2145,0,238),TEXT("D02_ventas"));
		Toma(4.f,this,FVector(-815,-130,167),FVector(-320,-461,108),TEXT("D03_vitrina"));
		Toma(5.5f,this,FVector(486,-697,170),FVector(1020,-1280,190),TEXT("D04_botica"));
		Toma(7.f,Sala.Get(),FVector(-1050,0,206),FVector(1150,0,237),TEXT("D05_sala"));
		Toma(8.5f,Base.Get(),FVector(-779,102,246),FVector(480,0,181),TEXT("D06_nave"));
		Toma(10.f,Base.Get(),FVector(362,207,253),FVector(655,0,220),TEXT("D07_terminal"));
		Toma(11.5f,this,FVector(1650,-605,198),FVector(2311,-1077,196),TEXT("D08_puerta"));
		Toma(13.f,this,FVector(28,655,193),FVector(0,1240,193),TEXT("D09_misiones"));
		Toma(14.5f,this,FVector(74,-620,184),FVector(0,-1310,230),TEXT("D10_contratos"));
		Toma(16.f,Base.Get(),FVector(389,297,227),FVector(660,73,229),TEXT("D11_puente"));
		Toma(17.5f,this,FVector(1766,572,225),FVector(3188,610,365),TEXT("D12_darsena"));
		Toma(19.f,this,FVector(1766,572,225),FVector(3188,610,365),TEXT("D13_darsena"));
		Toma(20.5f,this,FVector(-775,1064,194),FVector(-2315,919,197),TEXT("D14_entrenamiento"));
		Toma(22.f,this,FVector(-829,1002,193),FVector(-2315,919,197),TEXT("D15_entrenamiento"));
		Toma(23.5f,Base.Get(),FVector(511,-253,234),FVector(991,149,304),TEXT("D16_ventanal"));
		Toma(25.f,this,FVector(-206,-619,176),FVector(-206,1086,68),TEXT("D17_pasillo"));
		// Inspección a ras del cristal, también en las direcciones que antes revelaban las esquinas.
		Toma(26.5f,this,FVector(2210,305,178),FVector(2710,1210,206),TEXT("D18_rasante"));
		Toma(28.f,this,FVector(2190,-382,204),FVector(2790,-1190,270),TEXT("D19_babor"));
		Toma(29.5f,this,FVector(2240,592,179),FVector(2900,738,1110),TEXT("D20_cenit"));
		Toma(31.f,Base.Get(),FVector(728,-270,251),FVector(1075,236,370),TEXT("D21_cabina"));
		Toma(32.5f,this,FVector(2090,439,222),FVector(3750,1061,435),TEXT("D22_orbita"));
		Toma(34.f,this,FVector(2090,753,222),FVector(3750,1375,435),TEXT("D23_orbita"));
		Toma(35.5f,this,FVector(1935,-503,184),FVector(2780,-806,199),TEXT("D24_acople"));
		Toma(37.f,this,FVector(2220,-708,193),FVector(2750,-1012,218),TEXT("D25_acople"));
		Toma(38.5f,Base.Get(),FVector(521,266,236),FVector(946,203,280),TEXT("D26_cabina"));
		Toma(40.f,this,FVector(195,-882,198),FVector(-1368,-1262,246),TEXT("D27_columnas"));
		Toma(41.5f,this,FVector(123,-929,192),FVector(-1440,-1309,240),TEXT("D28_columnas"));
		Toma(43.f,Sala.Get(),FVector(-259,-268,96),FVector(150,-50,83),TEXT("D29_acechador"));
		Despues(48.f,[this](){ UE_LOG(LogTemp,Display,TEXT("DISTRITO_FOTOS_FIN")); GEngine->Exec(GetWorld(),TEXT("quit")); });
		return;
	}
	auto VolverAlJugador = [PCW]()
	{
		if (PCW.IsValid() && PCW->GetPawn())
		{
			PCW->SetViewTargetWithBlend(PCW->GetPawn(), 0.f);
		}
	};
	auto VistaHolo = [this]()
	{
		const FVector Centro = Base->PosicionConsolaCentral() + FVector(0.f, 0.f, 160.f);
		const FVector Ojo = Base->GetActorTransform().TransformPosition(FVector(-520.f, -190.f, 250.f));
		return FTransform((Centro - Ojo).Rotation(), Ojo);
	};

	Despues(0.8f, [this, PCW]()
	{
		if (APawn* J = PCW.IsValid() ? PCW->GetPawn() : nullptr)
		{
			// Un lugar libre del puente (junto a la terminal esta la silla y no deja teletransportar).
			const FRotator Giro = Base->GetActorRotation();
			J->TeleportTo(Base->GetActorTransform().TransformPosition(FVector(480.f, 210.f, 190.f)), Giro, false, true);
			PCW->SetControlRotation(Giro + FRotator(-12.f, 0.f, 0.f));
		}
	});
	Despues(2.5f, [this, Mirar]() { Mirar(Base->VistaBahia()); });
	Despues(3.2f, [this]() { FotoNave(TEXT("01_bahia_hologramas")); });
	Despues(3.6f, [this, Mirar, VistaHolo]() { Mirar(VistaHolo()); });
	Despues(4.3f, [this]() { FotoNave(TEXT("02_holograma_planeta")); });
	Despues(4.7f, [this, Mirar]() { Mirar(Base->VistaTerminal()); });
	Despues(5.4f, [this]() { FotoNave(TEXT("03_puente_terminal")); });

	// Panel de mejoras abierto y compra de la primera (linterna). Con 300 creditos despues no alcanza la jaula.
	Despues(5.7f, [this]() { Creditos = 300; });
	Despues(5.8f, [this, PCW, VolverAlJugador]() { VolverAlJugador(); if (PCW.IsValid()) { AbrirTerminal(PCW.Get()); } });
	Despues(6.8f, [this]() { FotoNave(TEXT("04_panel_mejoras")); });
	Despues(7.0f, [this]() { if (Terminal.IsValid()) { Terminal->Seleccionar(0); Terminal->ComprarElegida(); } });
	Despues(7.25f, [this]() { FotoNave(TEXT("05_panel_compra")); });
	Despues(7.6f, [this]() { CerrarTerminal(); });

	// Instalacion del escaner vista desde la bahia.
	Despues(8.2f, [this, Mirar]() { Mirar(Base->VistaBahia()); });
	Despues(9.0f, [this]() { FString M; ComprarMejora(TEXT("escaner"), M); UE_LOG(LogTemp, Display, TEXT("FOTOS_NAVE compra: %s"), *M); });
	Despues(9.25f, [this]() { FotoNave(TEXT("06_instalando_haz")); });
	Despues(9.65f, [this]() { FotoNave(TEXT("07_instalando_modulo")); });
	Despues(10.04f, [this]() { FotoNave(TEXT("08_instalando_destello")); });
	Despues(11.2f, [this]() { FotoNave(TEXT("09_escaner_instalado")); });
	Despues(13.5f, [this]() { FotoNave(TEXT("10_bahia_dos_instaladas")); });

	// Sin creditos para la jaula: aviso en rojo; luego la consola de siempre.
	Despues(14.0f, [this, PCW, VolverAlJugador]() { VolverAlJugador(); if (PCW.IsValid()) { AbrirTerminal(PCW.Get()); } });
	Despues(14.6f, [this]() { if (Terminal.IsValid()) { Terminal->Seleccionar(2); } });
	Despues(15.0f, [this]() { FotoNave(TEXT("11_panel_sin_creditos")); });
	Despues(15.2f, [this]() { if (Terminal.IsValid()) { Terminal->ComprarElegida(); } });
	Despues(15.35f, [this]() { FotoNave(TEXT("12_panel_no_alcanza")); });
	Despues(15.8f, [this]() { if (Terminal.IsValid()) { Terminal->MostrarConsola(true); Terminal->AgregarLinea(TEXT("> tienda"), STerminalNave::Gris); ProcesarComando(TEXT("tienda")); } });
	Despues(16.5f, [this]() { FotoNave(TEXT("13_consola")); });
	Despues(16.9f, [this]() { CerrarTerminal(); });

	// Pestana de rumbo (como si se usara la consola del centro): planeta en vivo, ver otro mundo y fijar rumbo.
	Despues(17.3f, [this, PCW]() { if (PCW.IsValid()) { AbrirTerminal(PCW.Get(), true); } });
	Despues(18.3f, [this]() { FotoNave(TEXT("14_rumbo")); });
	Despues(18.5f, [this]() { if (Terminal.IsValid()) { Terminal->SeleccionarMundo(1); } });
	Despues(19.3f, [this]() { FotoNave(TEXT("15_rumbo_viendo_otro")); });
	Despues(19.5f, [this]() { if (Terminal.IsValid()) { Terminal->FijarRumboElegido(); } });
	Despues(19.7f, [this]() { FotoNave(TEXT("16_rumbo_fijado")); });
	Despues(20.1f, [this]() { if (Terminal.IsValid()) { Terminal->SeleccionarMundo(5); } });
	Despues(20.9f, [this]() { FotoNave(TEXT("17_rumbo_gas")); });
	Despues(21.1f, [this]() { CerrarTerminal(); });
	Despues(21.3f, [Mirar, VistaHolo]() { Mirar(VistaHolo()); });
	Despues(22.0f, [this]() { FotoNave(TEXT("18_holograma_nuevo_rumbo")); });
	Despues(22.6f, [this]()
	{
		UE_LOG(LogTemp, Display, TEXT("FOTOS_NAVE_FIN creditos=%d instaladas=%d rumbo=%s"), Creditos, Base.IsValid() ? Base->NumInstaladas() : -1,
			Base.IsValid() ? *Base->NombreMundo(Base->Rumbo()) : TEXT("-"));
		GEngine->Exec(GetWorld(), TEXT("quit"));
	});
}

void ANaveTiendaBlockout::AlPresionarUsar()
{
	// Se atiende en el Tick, junto con el respaldo de la tecla, para no hacerlo dos veces.
	bPidioUsar = true;
}

void ANaveTiendaBlockout::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
	CerrarTerminal();
	if (HudContrato.IsValid() && GEngine && GEngine->GameViewport)
	{
		if(TitularContrato.IsValid()) GEngine->GameViewport->RemoveViewportWidgetForPlayer(TitularContrato.Get(),HudContrato.ToSharedRef());
		else GEngine->GameViewport->RemoveViewportWidgetContent(HudContrato.ToSharedRef());
	}
	HudContrato.Reset();
	CerrarDuo();
	Super::EndPlay(EndPlayReason);
}

void ANaveTiendaBlockout::RefrescarMundos()
{
	if (!Terminal.IsValid() || !Base.IsValid())
	{
		return;
	}
	TArray<FTarjetaMundoNave> Lista;
	for (int32 i = 0; i < Base->NumMundos(); ++i)
	{
		FTarjetaMundoNave M;
		M.Nombre = Base->NombreMundo(i);
		M.Descripcion = Base->DescripcionMundo(i);
        if(i==ANaveBase::MundoMinas && Planeta.IsValid() && !FParse::Param(FCommandLine::Get(),TEXT("RedVeta")))
            M.Descripcion=Planeta->DiarioHistoria(true);
		M.Tierra = Base->ColorTierra(i);
		M.Mar = Base->ColorMar(i);
		M.bAqui = i == Base->MundoActual();
		M.bRumbo = i == Base->Rumbo();
		M.bJugable = Base->MundoJugable(i);
		Lista.Add(M);
	}
	Terminal->FijarMundos(Lista, Base->Rumbo());
}

void ANaveTiendaBlockout::AbrirTerminal(APlayerController* PC, bool bRumbo)
{
	if (!GEngine || !GEngine->GameViewport || Terminal.IsValid())
	{
		return;
	}

	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	SAssignNew(Terminal, STerminalNave);
	Terminal->AlEscribirComando = [Yo](const FString& Comando)
	{
		if (Yo.IsValid())
		{
			Yo->ProcesarComando(Comando);
		}
	};
	Terminal->AlCerrar = [Yo]()
	{
		if (Yo.IsValid())
		{
			Yo->PedirCierre();
		}
	};
	Terminal->AlComprar = [Yo](FName Id, FString& Msg)
	{
		return Yo.IsValid() && Yo->ComprarMejora(Id.ToString(), Msg);
	};
	Terminal->AlSonar = [Yo](const TCHAR* Nombre)
	{
		if (Yo.IsValid())
		{
			Yo->SonarInterfaz(Nombre);
		}
	};
	Terminal->AlVerMundo = [Yo](int32 i)
	{
		if (Yo.IsValid() && Yo->Base.IsValid())
		{
			Yo->Base->VistaPrevia(i);
		}
	};
	Terminal->AlFijarRumbo = [Yo](int32 i, FString& Msg)
	{
		if (!Yo.IsValid() || !Yo->Base.IsValid())
		{
			return false;
		}
		ANaveBase* B = Yo->Base.Get();
		if(!B->MundoJugable(i) || i==B->MundoActual())
		{
			Msg=i==B->MundoActual() ? TEXT("Ya estás aquí.") : TEXT("Próximamente");
			return false;
		}
		if(Yo->TerminalRed)
		{
			// La patrulla viaja con una sola orden: primero el rumbo que se acaba de elegir.
			B->FijarRumbo(i);
			return Yo->TerminalRed->Viajar(Msg);
		}
		if (i == B->Rumbo())
		{
			// Enter otra vez sobre el rumbo fijado: despegar.
			return Yo->Despegar(i, Msg);
		}
		B->FijarRumbo(i);
		B->VistaPrevia(INDEX_NONE);
		Msg = i == B->MundoActual() ? JE_FORMATO("Rumbo fijado: %s (ya estás aquí).", "Course set: %s (you are already here).", *IdiomaJE::Tr(B->NombreMundo(i)))
			: B->MundoJugable(i) ? JE_FORMATO("Rumbo fijado: %s. Enter otra vez para despegar.", "Course set: %s. Press Enter again to take off.", *IdiomaJE::Tr(B->NombreMundo(i)))
			: JE_FORMATO("Rumbo fijado: %s. Todavía no hay dónde aterrizar ahí.", "Course set: %s. There is nowhere to land there yet.", *IdiomaJE::Tr(B->NombreMundo(i)));
		Yo->RefrescarMundos();
		return true;
	};
	Terminal->AlCambiarVista = [Yo](EVistaTerminalNave V)
	{
		if (Yo.IsValid() && Yo->Base.IsValid())
		{
			Yo->Base->CapturarHolo(V == EVistaTerminalNave::Rumbo);
			if (V != EVistaTerminalNave::Rumbo)
			{
				Yo->Base->VistaPrevia(INDEX_NONE);
			}
		}
	};

	TerminalEnPantalla = SNew(SWeakWidget).PossiblyNullContent(Terminal);
	GEngine->GameViewport->AddViewportWidgetContent(TerminalEnPantalla.ToSharedRef(), 50);
	bTerminalIniciada = true;

	JugadorTerminal = PC;
	PC->SetShowMouseCursor(true);
	FInputModeUIOnly Modo;
	Modo.SetWidgetToFocus(Terminal);
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Modo);

	Escribir(TEXT("Conectando con la tienda orbital... listo."), 2);
	Escribir(TEXT("Bienvenido, bioprospector."));
	Escribir(JE_FORMATO("Créditos disponibles: %d", "Credits available: %d", SaldoTerminal()), 1);
	Escribir(TEXT("Escribe 'ayuda' para ver los comandos. Tab vuelve al panel de mejoras."), 2);
	RefrescarPanelMejoras();
	RefrescarMundos();
	if (Base.IsValid())
	{
		// Crea la imagen del planeta (la camara solo filma con la pestana de rumbo abierta).
		Base->CapturarHolo(true);
		Terminal->FijarImagenPlaneta(Base->TexturaHolo());
		Base->CapturarHolo(bRumbo);
	}
	if (bRumbo)
	{
		Terminal->MostrarVista(EVistaTerminalNave::Rumbo);
	}
	SonarInterfaz(TEXT("S_Nave_Abrir"));
	Terminal->Enfocar();
}

void ANaveTiendaBlockout::PedirCierre()
{
	// Se cierra en el siguiente cuadro, no dentro del evento de teclado de la propia pantalla.
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo](float)
	{
		if (Yo.IsValid())
		{
			Yo->CerrarTerminal();
		}
		return false;
	}));
}

void ANaveTiendaBlockout::CerrarTerminal()
{
	if (TerminalEnPantalla.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(TerminalEnPantalla.ToSharedRef());
	}
	TerminalEnPantalla.Reset();
	Terminal.Reset();
	TerminalRed.Reset();
	bTerminalIniciada = false;
	if (Base.IsValid())
	{
		Base->CapturarHolo(false);
		Base->VistaPrevia(INDEX_NONE);
	}

	if (APlayerController* PC = JugadorTerminal.Get())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	JugadorTerminal.Reset();
}

void ANaveTiendaBlockout::Escribir(const FString& Texto, int32 Tipo)
{
	if (!Terminal.IsValid())
	{
		return;
	}
	const FLinearColor Colores[] = { STerminalNave::Verde, STerminalNave::Ambar, STerminalNave::Gris, STerminalNave::Rojo };
	Terminal->AgregarLinea(Texto, Colores[FMath::Clamp(Tipo, 0, 3)]);
}

namespace
{
	// La consola entiende las órdenes en los dos idiomas, sin importar cuál esté elegido.
	const TCHAR* const OrdenesJE[][2] = {
		{ TEXT("help"), TEXT("ayuda") }, { TEXT("shop"), TEXT("tienda") }, { TEXT("buy"), TEXT("comprar") }, { TEXT("credits"), TEXT("creditos") },
		{ TEXT("upgrades"), TEXT("mejoras") }, { TEXT("contracts"), TEXT("contratos") }, { TEXT("accept"), TEXT("aceptar") }, { TEXT("scan"), TEXT("escanear") },
		{ TEXT("worlds"), TEXT("mundos") }, { TEXT("course"), TEXT("rumbo") }, { TEXT("travel"), TEXT("viajar") }, { TEXT("launch"), TEXT("despegar") },
		{ TEXT("clear"), TEXT("limpiar") }, { TEXT("exit"), TEXT("salir") } };
	const TCHAR* const MejorasJE[][2] = {
		{ TEXT("light"), TEXT("linterna") }, { TEXT("scanner"), TEXT("escaner") }, { TEXT("cage"), TEXT("jaula") },
		{ TEXT("restaurant"), TEXT("restaurante") }, { TEXT("ship"), TEXT("nave") } };

	FString OrdenBase(const FString& Escrita)
	{
		for (const auto& O : OrdenesJE) if (Escrita == O[0]) return O[1];
		return Escrita;
	}
	FString MejoraBase(const FString& Escrita)
	{
		for (const auto& O : MejorasJE) if (Escrita == O[0]) return O[1];
		return Escrita;
	}
	/** Nombre corto de la mejora tal como se escribe en la consola. */
	FString IdMejora(const FString& Id)
	{
		if (IdiomaJE::Ingles()) for (const auto& O : MejorasJE) if (Id == O[1]) return O[0];
		return Id;
	}
}

int32 ANaveTiendaBlockout::SaldoTerminal() const
{
	return TerminalRed ? TerminalRed->Saldo() : Creditos;
}

bool ANaveTiendaBlockout::MejoraComprada(FName Id) const
{
	return TerminalRed ? TerminalRed->Tiene(Id) : Compradas.Contains(Id.ToString());
}

TArray<FMejoraNaveJE> ANaveTiendaBlockout::MejorasTerminal() const
{
	TArray<FMejoraNaveJE> Lista=ULibreriaMejorasNaveJE::Catalogo();
	// Las demás solo existen en la partida de un jugador.
	if(TerminalRed) Lista.RemoveAll([](const FMejoraNaveJE& M){ return M.Id!=TEXT("restaurante") && M.Id!=TEXT("nave"); });
	return Lista;
}

void ANaveTiendaBlockout::ProcesarComando(const FString& Comando)
{
	TArray<FString> Partes;
	Comando.ToLower().ParseIntoArrayWS(Partes);
	if (Partes.Num() == 0)
	{
		return;
	}
	const FString Orden = OrdenBase(Partes[0]);
	const FString Arg = Partes.Num() > 1 ? Partes[1] : FString();

	if (TerminalRed && (Orden == TEXT("contratos") || Orden == TEXT("aceptar") || Orden == TEXT("escanear")))
	{
		Escribir(TEXT("Eso todavía no funciona en patrulla."), 3);
	}
	else if (Orden == TEXT("ayuda"))
	{
		Escribir(TEXT("Comandos:"), 1);
		Escribir(TEXT("  tienda            lista de mejoras y precios"));
		Escribir(TEXT("  comprar <nombre>  compra una mejora (ej: comprar linterna)"));
		Escribir(TEXT("  creditos          cuantos creditos tienes"));
		Escribir(TEXT("  mejoras           lo que ya compraste"));
		if (!TerminalRed)
		{
			Escribir(TEXT("  contratos         trabajos disponibles"));
			Escribir(TEXT("  aceptar <numero>  acepta un contrato (ej: aceptar 1)"));
			Escribir(TEXT("  escanear          busca especimenes (necesita escaner)"));
		}
		Escribir(TEXT("  mundos            a donde puede viajar la nave"));
		Escribir(TEXT("  rumbo <nombre>    fija el rumbo (ej: rumbo nadir o rumbo 2)"));
		Escribir(TEXT("  despegar          viaja al rumbo fijado"));
		Escribir(TEXT("  limpiar           borra la pantalla"));
		Escribir(TEXT("  salir             cierra la terminal (o Esc)"));
	}
	else if (Orden == TEXT("despegar") && Base.IsValid())
	{
		FString Msg;
		const bool bSi = TerminalRed ? TerminalRed->Viajar(Msg) : Despegar(Base->Rumbo(), Msg);
		Escribir(Msg, bSi ? 1 : 3);
	}
	else if ((Orden == TEXT("mundos") || Orden == TEXT("rumbo") || Orden == TEXT("viajar")) && Base.IsValid())
	{
		if (Orden != TEXT("mundos") && !Arg.IsEmpty())
		{
			const int32 M = Base->BuscarMundo(Arg);
			if (M == INDEX_NONE)
			{
				Escribir(JE_FORMATO("No conozco el mundo '%s'. Escribe 'mundos'.", "Unknown world '%s'. Type 'worlds'.", *Arg), 3);
				return;
			}
			if (TerminalRed && (M == Base->MundoActual() || !Base->MundoJugable(M)))
			{
				Escribir(M == Base->MundoActual() ? TEXT("Ya estás aquí.") : TEXT("Próximamente"), 3);
				return;
			}
			Base->FijarRumbo(M);
			RefrescarMundos();
			Escribir(JE_FORMATO("Rumbo fijado: %s. Mira el holograma del centro.", "Course set: %s. See the central hologram.", *IdiomaJE::Tr(Base->NombreMundo(M))), 1);
			Escribir(Base->MundoJugable(M) ? TEXT("Escribe 'despegar' para viajar.") : TEXT("(Todavía no hay dónde aterrizar ahí.)"), 2);
			return;
		}
		Escribir(TEXT("MUNDOS"), 1);
		for (int32 i = 0; i < Base->NumMundos(); ++i)
		{
			FString Marca = i == Base->MundoActual() ? TEXT("  <- aquí estás") : FString();
			if (i == Base->Rumbo() && i != Base->MundoActual())
			{
				Marca = TEXT("  <- rumbo");
			}
			Escribir(FString::Printf(TEXT("  %d. %s%s"), i + 1, *IdiomaJE::Tr(Base->NombreMundo(i)), *IdiomaJE::Tr(Marca)), i == Base->Rumbo() ? 1 : 0);
		}
		Escribir(TEXT("Fija el rumbo con 'rumbo <nombre>' o en la pestaña RUMBO (Tab)."), 2);
	}
	else if (Orden == TEXT("tienda"))
	{
		Escribir(TEXT("MEJORAS DISPONIBLES"), 1);
		for (const FMejoraNaveJE& M : MejorasTerminal())
		{
			const FString Id = M.Id.ToString();
			const bool bYa = MejoraComprada(M.Id);
			Escribir(FString::Printf(TEXT("  %-9s %4d cr   %s%s"), *IdMejora(Id), M.Precio, *IdiomaJE::Tr(M.Nombre.ToString()), bYa ? *IdiomaJE::Tr(TEXT("  [COMPRADA]")) : TEXT("")), bYa ? 2 : 0);
			Escribir(FString::Printf(TEXT("            %s"), *IdiomaJE::Tr(M.Descripcion.ToString())), 2);
		}
		Escribir(TEXT("(Tab abre el panel de mejoras con tarjetas.)"), 2);
	}
	else if (Orden == TEXT("comprar"))
	{
		FString Msg;
		const bool bOk = ComprarMejora(MejoraBase(Arg), Msg);
		Escribir(Msg, bOk ? 1 : 3);
	}
	else if (Orden == TEXT("creditos"))
	{
		Escribir(JE_FORMATO("Tienes %d créditos.", "You have %d credits.", SaldoTerminal()), 1);
		if (!TerminalRed) Escribir(JE_FORMATO("Ganado vendiendo en el mostrador: %d créditos.", "Earned at the sales counter: %d credits.", GanadoEnVentas));
	}
	else if (Orden == TEXT("mejoras"))
	{
		bool bAlguna = false;
		for (const FMejoraNaveJE& M : MejorasTerminal())
		{
			if (MejoraComprada(M.Id))
			{
				bAlguna = true;
				Escribir(FString::Printf(TEXT("  * %s"), *IdiomaJE::Tr(M.Nombre.ToString())));
			}
		}
		if (!bAlguna) Escribir(TEXT("Todavía no has comprado nada."), 2);
	}
	else if (Orden == TEXT("contratos"))
	{
		Escribir(TEXT("CONTRATOS"), 1);
		for (int32 i = 0; i < Contratos.Num(); ++i)
		{
			Escribir(TEXT("  ") + DescribirContrato(i), i == ContratoActivo ? 1 : 0);
		}
		Escribir(TEXT("Los encargos los dejan los clientes con el empleado de misiones."), 2);
		Escribir(TEXT("Acepta con 'aceptar <numero>' o con E en el tablero. Entrega las muestras en el mostrador de ventas."), 2);
	}
	else if (Orden == TEXT("aceptar"))
	{
		const int32 Numero = FCString::Atoi(*Arg);
		if (ContratoActivo != INDEX_NONE)
		{
			Escribir(TEXT("Ya tienes un contrato activo. Termínalo primero."), 3);
		}
		else if (AceptarContrato(Numero - 1))
		{
			Escribir(IdiomaJE::Tr(TEXT("Contrato aceptado: ")) + DescribirContrato(ContratoActivo), 1);
		}
		else
		{
			Escribir(TEXT("Ese contrato no existe o ya está cumplido. Escribe 'contratos'."), 3);
		}
	}
	else if (Orden == TEXT("escanear"))
	{
		if (!Compradas.Contains(TEXT("escaner")))
		{
			Escribir(TEXT("Necesitas el escáner biológico (comprar escaner)."), 3);
		}
		else
		{
			Escribir(TEXT("Escaneando..."), 2);
			int32 Encontrados = 0;
			for (int32 i = 0; i < NumJaulas; ++i)
			{
				if (AMuestraVendible* M = EnJaula[i].Get())
				{
					++Encontrados;
					Escribir(JE_FORMATO("  Jaula %d: %s, vale %d cr%s", "  Cage %d: %s, worth %d cr%s", i + 1, *IdiomaJE::Tr(M->Nombre), M->Valor, M->bVivo ? *IdiomaJE::Tr(TEXT(" (creciendo)")) : TEXT("")));
				}
			}
			int32 Sueltas = 0;
			for (TActorIterator<AMuestraVendible> It(GetWorld()); It; ++It)
			{
				Sueltas += (!It->bEnJaula && !It->EstaCargada()) ? 1 : 0;
			}
			Escribir(JE_FORMATO("%d en la bodega, %d sueltas por ahí.", "%d in storage, %d lying around.", Encontrados, Sueltas), 1);
		}
	}
	else if (Orden == TEXT("limpiar"))
	{
		Terminal->Limpiar();
	}
	else if (Orden == TEXT("salir"))
	{
		PedirCierre();
	}
	else
	{
		Escribir(JE_FORMATO("Comando desconocido: '%s'. Escribe 'ayuda'.", "Unknown command: '%s'. Type 'help'.", *Partes[0]), 3);
	}
}

namespace
{
	/** Lo que hace la mejora, en palabras, para la tarjeta. */
	FString EfectoDe(const FMejoraNaveJE& M)
	{
		TArray<FString> Lineas;
		for (const FModificadorJE& Mod : M.Modificadores)
		{
			const FString A = Mod.Atributo.GetName();
			const float V = Mod.Valor;
			const TCHAR* Signo = V >= 0.f ? TEXT("+") : TEXT("");
			if (A == TEXT("VelocidadMov")) { Lineas.Add(JE_FORMATO("Velocidad al caminar %s%d%%", "Walk speed %s%d%%", Signo, FMath::RoundToInt(V * 100.f))); }
			else if (A == TEXT("MultSalto")) { Lineas.Add(JE_FORMATO("Altura de salto %s%d%%", "Jump height %s%d%%", Signo, FMath::RoundToInt(V * 100.f))); }
			else if (A == TEXT("MultDano")) { Lineas.Add(JE_FORMATO("Daño %s%d%%", "Damage %s%d%%", Signo, FMath::RoundToInt(V * 100.f))); }
			else if (A == TEXT("ProbCritico")) { Lineas.Add(JE_FORMATO("Probabilidad de crítico %s%d%%", "Critical chance %s%d%%", Signo, FMath::RoundToInt(V * 100.f))); }
			else if (A == TEXT("VelocidadAtaque")) { Lineas.Add(JE_FORMATO("Velocidad de ataque %s%d%%", "Attack speed %s%d%%", Signo, FMath::RoundToInt(V * 100.f))); }
			else if (A == TEXT("ReduccionEnfriamiento")) { Lineas.Add(JE_FORMATO("Enfriamientos %s%d%% más cortos", "Cooldowns %s%d%% shorter", Signo, FMath::RoundToInt(V * 100.f))); }
			else { Lineas.Add(FString::Printf(TEXT("%s %s%g"), *A, Signo, V)); }
		}
		switch (M.Forma)
		{
		case EFormaMejoraNaveJE::Linterna: Lineas.Add(TEXT("Luz de casco que va contigo")); break;
		case EFormaMejoraNaveJE::Escaner: Lineas.Add(TEXT("Activa el comando 'escanear' en la consola")); break;
		case EFormaMejoraNaveJE::Jaula: Lineas.Add(TEXT("Crecimiento en la bodega: hasta x3 (antes x2)")); break;
		default: break;
		}
		if (M.Id == TEXT("restaurante")) Lineas.Add(TEXT("Solo aspecto: el local queda como nuevo"));
		if (M.Id == TEXT("nave")) Lineas.Add(TEXT("Solo aspecto: nave nueva por dentro y por fuera"));
		return Lineas.Num() > 0 ? FString::Join(Lineas, TEXT("\n")) : FString(TEXT("-"));
	}
}

bool ANaveTiendaBlockout::ComprarMejora(const FString& Id, FString& Mensaje)
{
	FMejoraNaveJE M;
	if (!ULibreriaMejorasNaveJE::Buscar(Id, M))
	{
		Mensaje = TEXT("No existe esa mejora. Escribe 'tienda' para ver la lista.");
		return false;
	}
	const FString Clave = M.Id.ToString();
	const FString Nombre = IdiomaJE::Tr(M.Nombre.ToString());
	if (MejoraComprada(M.Id))
	{
		Mensaje = JE_FORMATO("Ya tienes %s.", "You already own: %s.", *Nombre);
		return false;
	}
	const int32 Disponible = SaldoTerminal();
	if (Disponible < M.Precio)
	{
		Mensaje = JE_FORMATO("No alcanza: cuesta %d y tienes %d créditos.", "Not enough: it costs %d and you have %d credits.", M.Precio, Disponible);
		return false;
	}
	if (TerminalRed)
	{
		// Cobra el anfitrión. El panel se pone al día cuando llegan sus cuentas.
		if (!TerminalRed->Comprar(M.Id))
		{
			Mensaje = TEXT("Esa mejora no se vende en patrulla.");
			return false;
		}
		Mensaje = JE_FORMATO("Compraste %s. Te quedan %d créditos.", "Bought: %s. You have %d credits left.", *Nombre, Disponible - M.Precio);
		return true;
	}
	Creditos -= M.Precio;
	Compradas.Add(Clave);
	GuardarEconomia();
	AplicarMejora(Clave);
	ARestauranteJE::AplicarMejoras(this,Compradas.Contains(TEXT("restaurante")),Compradas.Contains(TEXT("nave")));
	if (Base.IsValid())
	{
		Base->Instalar(M.Id, true);
	}
	Mensaje = JE_FORMATO("Compraste %s. Te quedan %d créditos.", "Bought: %s. You have %d credits left.", *Nombre, Creditos);
	RefrescarPanelMejoras();
	ActualizarPantallaNave();
	return true;
}

void ANaveTiendaBlockout::RefrescarPanelMejoras()
{
	if (!Terminal.IsValid())
	{
		return;
	}
	TArray<FTarjetaMejoraNave> Tarjetas;
	int32 Ranura = 0;
	for (const FMejoraNaveJE& M : MejorasTerminal())
	{
		FTarjetaMejoraNave T;
		T.Id = M.Id;
		T.Nombre = M.Nombre.ToString();
		T.Descripcion = M.Descripcion.ToString();
		T.Categoria = M.Categoria.ToString();
		T.Efecto = EfectoDe(M);
		T.Precio = M.Precio;
		T.Color = M.Color;
		T.Ranura = Base.IsValid() && Base->IndiceModulo(M.Id) != INDEX_NONE ? Base->IndiceModulo(M.Id) : Ranura;
		T.bInstalada = MejoraComprada(M.Id);
		Tarjetas.Add(T);
		++Ranura;
	}
	Terminal->FijarMejoras(Tarjetas, SaldoTerminal());
}

void ANaveTiendaBlockout::SonarInterfaz(const TCHAR* Nombre)
{
	const FString Id(Nombre);
	if (Id.EndsWith(TEXT("NoAlcanza"))) AudioJE::Local(UGameplayStatics::GetPlayerPawn(this,0),TEXT("Mercado_Fondos"));
	else AudioJE::Interfaz(this,Id.EndsWith(TEXT("Mover")) ? TEXT("Mover") : TEXT("Confirmar"));

}

void ANaveTiendaBlockout::ActualizarPantallaNave()
{
	if (!Base.IsValid())
	{
		return;
	}
	const FString Texto = JE_FORMATO("BIO-TERMINAL\n%d cr   |   bahía %d/%d\n[E] mejoras", "BIO-TERMINAL\n%d cr   |   bay %d/%d\n[E] upgrades", Creditos, Base->NumInstaladas(), Base->NumModulos());
	if (Texto != TextoPantallaNave)
	{
		TextoPantallaNave = Texto;
		Base->FijarTextoPantalla(Texto);
	}
}

bool ANaveTiendaBlockout::AplicarMejora(const FString& Id, APawn* Quien)
{
	APlayerController* PC = JugadorTerminal.Get();
	ACharacter* Personaje = Cast<ACharacter>(Quien ? Quien : (PC ? PC->GetPawn().Get() : nullptr));
	if (!Personaje)
	{
		return false;
	}
	UCharacterMovementComponent* Mov = Personaje->GetCharacterMovement();

	// Con atributos (Filo) la mejora suma sus modificadores del catalogo; asi no la pisa el movimiento de
	// Filo, que fija la velocidad en cada cuadro. Sin atributos, como antes.
	UComponenteProgresionJE* Prog = Personaje->FindComponentByClass<UComponenteProgresionJE>();
	FMejoraNaveJE Datos;
	const bool bEnCatalogo = ULibreriaMejorasNaveJE::Buscar(Id, Datos);
	if (Prog && bEnCatalogo && Datos.Modificadores.Num() > 0)
	{
		Prog->AplicarModificadores(Datos.Modificadores);
	}
	else if (Id == TEXT("botas") && Mov)
	{
		Mov->MaxWalkSpeed *= 1.3f;
	}
	else if (Id == TEXT("resortes") && Mov)
	{
		Mov->JumpZVelocity *= 1.5f;
	}
	if (Id == TEXT("linterna") || (bEnCatalogo && Datos.Forma == EFormaMejoraNaveJE::Linterna))
	{
		USpotLightComponent* Luz = NewObject<USpotLightComponent>(Personaje, MakeUniqueObjectName(Personaje, USpotLightComponent::StaticClass(), TEXT("LinternaCasco")));
		Luz->SetupAttachment(Personaje->GetRootComponent());
		Luz->SetRelativeLocation(FVector(40.f, 0.f, 60.f));
		Luz->SetIntensityUnits(ELightUnits::Candelas);
		// El centro del haz alcanza el camino y el borde deja ver dónde pisar.
		Luz->SetRelativeRotation(FRotator(-7.f,0.f,0.f));
		Luz->SetIntensity(2550.f);
		Luz->SetAttenuationRadius(3000.f);
		Luz->SetOuterConeAngle(32.f);
		Luz->SetInnerConeAngle(16.f);
		Luz->SetLightColor(FLinearColor(1.f, 0.87f, 0.69f));
		Luz->RegisterComponent();
	}
	return true;
}

// =====================================================================
// Puerta de la tienda y sala de entrenamiento
// =====================================================================

FVector ANaveTiendaBlockout::PosicionPuertaTienda() const
{
	return PuntoLocal(FVector(-Largo * 0.5f + GrosorParedes * 0.5f, 0.f, 0.f));
}

bool ANaveTiendaBlockout::CercaDePuertaTienda(const APawn* Jugador) const
{
	const FVector P = PosicionPuertaTienda();
	return FVector::Dist2D(Jugador->GetActorLocation(), P) < 260.f && FMath::Abs(Jugador->GetActorLocation().Z - P.Z) < 300.f;
}

void ANaveTiendaBlockout::AbrirCerrarTienda()
{
	bTiendaAbierta = !bTiendaAbierta;
	AudioJE::Mundo(this,bTiendaAbierta ? TEXT("Mercado_Abrir") : TEXT("Mercado_Cerrar"),PosicionPuertaTienda());
	if (bTiendaAbierta)
	{
		// El primer cliente llega pronto.
		TiempoProximoCliente = FMath::Min(TiempoProximoCliente, 3.f);
	}
	PintarCartelTienda();
	MostrarAviso(IdiomaJE::Tr(bTiendaAbierta ? TEXT("Tienda abierta") : TEXT("Tienda cerrada")), PosicionPuertaTienda() + FVector(0.f, 0.f, 300.f),
		bTiendaAbierta ? FColor(150, 255, 170) : FColor(255, 150, 120));
}

void ANaveTiendaBlockout::PintarCartelTienda()
{
	if (CartelEntrada)
	{
		CartelEntrada->SetText(IdiomaJE::Texto(bTiendaAbierta ? TEXT("ABIERTO") : TEXT("CERRADO")));
		CartelEntrada->SetTextRenderColor(bTiendaAbierta ? FColor(120, 255, 150) : FColor(255, 110, 90));
	}
}

void ANaveTiendaBlockout::ActualizarPuertaTienda(float DeltaSeconds)
{
	// Con la plataforma, la puerta también es el camino a la nave: se abre sola al acercarse.
	const APawn* Cerca=Restaurante.IsValid() ? UGameplayStatics::GetPlayerPawn(this,0) : nullptr;
	const bool AlPaso=Cerca && FVector::Dist2D(Cerca->GetActorLocation(),PosicionPuertaTienda())<430.f && FMath::Abs(Cerca->GetActorLocation().Z-GetActorLocation().Z)<400.f;
	const float Meta = (bTiendaAbierta || PasoClientes>0.f || AlPaso) ? 1.f : 0.f;
	PasoClientes=FMath::Max(0.f,PasoClientes-DeltaSeconds);
	if (FMath::IsNearlyEqual(AperturaPuerta, Meta, 0.001f))
	{
		return;
	}
	// Se desliza con suavidad (arranca rapido y frena al final).
	AperturaPuerta = FMath::FInterpTo(AperturaPuerta, Meta, DeltaSeconds, 5.f);
	if (FMath::IsNearlyEqual(AperturaPuerta, Meta, 0.002f))
	{
		AperturaPuerta = Meta;
	}
	ColocarPuertaTienda();
}

void ANaveTiendaBlockout::ColocarPuertaTienda()
{
	if (PuertaTienda.Num() < 8)
	{
		return;
	}
	const float L = Largo * 0.5f;
	const float G = GrosorParedes;
	const float Puerta = FMath::Min(AnchoEntrada, Ancho - 2.f * G - 100.f);
	const float Hoja = Puerta * 0.5f;
	const float Alto = 368.f;
	const float X = HojasAcceso[0].IsValid() ? -2359.f : -L + G * 0.5f;
	// Cada hoja se mete dentro de su tramo de pared al abrir.
	const float Corre = (Hoja + 8.f) * AperturaPuerta;
	for (int32 Lado = 0; Lado < 2; ++Lado)
	{
		const float S = Lado == 0 ? -1.f : 1.f;
		const float Y = S * (Hoja * 0.5f + Corre);
		if(HojasAcceso[Lado].IsValid()) HojasAcceso[Lado]->SetRelativeLocation(FVector(-2359,Y,0));
		auto Pon = [&](int32 i, const FVector& Centro, const FVector& Tam)
		{
			PuertaTienda[Lado * 4 + i]->SetRelativeLocation(Centro);
			PuertaTienda[Lado * 4 + i]->SetRelativeScale3D(Tam / 100.f);
		};
		Pon(0, FVector(X, Y, Alto * 0.5f), FVector(8.f, Hoja - 2.f, Alto));
		Pon(1, FVector(X, Y, 70.f), FVector(14.f, Hoja - 10.f, 12.f));
		Pon(2, FVector(X, Y, Alto - 70.f), FVector(14.f, Hoja - 10.f, 12.f));
		Pon(3, FVector(X, Y - S * (Hoja * 0.5f - 22.f), 150.f), FVector(18.f, 6.f, 50.f)); // jaladera junto a la orilla del centro
	}
}

FVector ANaveTiendaBlockout::PosicionPuertaEntrenamiento() const
{
	return PuntoLocal(FVector(-Largo * 0.5f + 150.f, Ancho * 0.5f - 210.f, 0.f));
}

void ANaveTiendaBlockout::ViajarSala(APlayerController* PC, APawn* Jugador, bool bEntrar)
{
	if (!Sala.IsValid())
	{
		return;
	}
	FVector Destino;
	FRotator Giro;
	if (bEntrar)
	{
		Sala->ReiniciarMonstruos();
		Destino = Sala->PuntoLlegada();
		Giro = Sala->GiroLlegada();
	}
	else
	{
		// Sales por la puerta de entrenamiento de la tienda, mirando hacia adentro.
		Destino = PuntoLocal(FVector(-Largo * 0.5f + 595.f, Ancho * 0.5f - 475.f, 100.f));
		Giro = FRotator(-6.f, GetActorRotation().Yaw - 26.f, 0.f);
	}
	Jugador->TeleportTo(Destino, FRotator(0.f,Giro.Yaw,0.f));
	PC->SetControlRotation(Giro);
	AudioJE::Local(Jugador,TEXT("Cabina_Puerta"));
	MostrarAviso(bEntrar ? TEXT("Sala de entrenamiento") : TEXT("La tienda"), Destino + FVector(0.f, 0.f, 150.f), FColor(255, 200, 150));
}

// =====================================================================
// Viaje entre mundos: despegar desde la terminal, bajar y subir en Nadir
// =====================================================================

APlanetaJE* ANaveTiendaBlockout::PlanetaEn(int32 Mundo) const
{
	if (Mundo == ANaveBase::MundoSaldo) return Saldo.Get();
	return Mundo == ANaveBase::MundoMinas ? Planeta.Get() : nullptr;
}

APlanetaJE* ANaveTiendaBlockout::PlanetaActual() const
{
	return Base.IsValid() ? PlanetaEn(Base->MundoActual()) : nullptr;
}

FString ANaveTiendaBlockout::NombreRumbo() const
{
	return Base.IsValid() ? Base->NombreMundo(Base->Rumbo()) : FString(TEXT("Nadir"));
}

bool ANaveTiendaBlockout::Viajando() const
{
	return Viaje.IsValid() && Viaje->EnCurso();
}

bool ANaveTiendaBlockout::Despegar(int32 Destino, FString& Msg)
{
	if (!Base.IsValid() || !Viaje.IsValid())
	{
		Msg = TEXT("La nave no responde.");
		return false;
	}
	if (Viajando())
	{
		Msg = TEXT("Ya estamos viajando.");
		return false;
	}
	if (Destino == Base->MundoActual())
	{
		Msg = JE_FORMATO("Ya estás en %s. Elige otro rumbo.", "You are already at %s. Choose another course.", *IdiomaJE::Tr(Base->NombreMundo(Destino)));
		return false;
	}
	if (!Base->MundoJugable(Destino))
	{
		Msg = JE_FORMATO("Todavía no hay dónde aterrizar en %s.", "There is nowhere to land on %s yet.", *IdiomaJE::Tr(Base->NombreMundo(Destino)));
		return false;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		Msg = TEXT("No hay piloto.");
		return false;
	}
	if(const APlanetaJE* Aqui=PlanetaActual(); Aqui && Aqui->CargaPendiente()>0)
	{
		const double Ahora=FPlatformTime::Seconds();
		if(Ahora>ConfirmarAbandonoHasta)
		{
			ConfirmarAbandonoHasta=Ahora+6;
			Msg=TEXT("Queda carga en el vagón. Repite en 6 s para abandonarla.");
			return false;
		}
	}
	ConfirmarAbandonoHasta=-1;
	// Cada bajada a un planeta gasta una de las tres salidas del ciclo.
	if(Destino!=ANaveBase::MundoPuerto && ViajesCiclo>=3)
	{
		// La primera orden solo avisa: nadie pierde la partida por una tecla de más.
		const double Ahora=FPlatformTime::Seconds();
		if(Ahora>ConfirmarFalloHasta)
		{
			ConfirmarFalloHasta=Ahora+6;
			Msg=JE_FORMATO("Faltan %d cr para la cuota. Vende antes de salir, o repite en 6 s para terminar la partida.",
				"You are %d cr short of the quota. Sell before leaving, or repeat within 6 s to end the run.",MetaCiclo()-VentasCiclo);
			return false;
		}
		ConfirmarFalloHasta=-1;
		FallarCuota(PC->GetPawn());
		Msg=ResumenCiclo;
		return false;
	}
	if (Terminal.IsValid())
	{
		PedirCierre();
	}
	const int32 Origen = Base->MundoActual();
	FDatosViajeNave D;
	D.Destino = IdiomaJE::Tr(Base->NombreMundo(Destino));
	D.VistaInterior = Base->VistaTerminal();
	D.PlanetaOrigen = PlanetaEn(Origen);
	if (APlanetaJE* Nuevo = PlanetaEn(Destino))
	{
		D.Subtitulo = Nuevo->Subtitulo();
		D.Planeta = Nuevo;
		D.Llegada = Nuevo->PuntoLlegada();
		D.GiroLlegada = Nuevo->GiroLlegada();
	}
	else
	{
		D.Subtitulo = IdiomaJE::Ingles()?TEXT("Exit through the hatch to reach your shop"):TEXT("Cruza la escotilla para volver a tu tienda");
		D.Llegada = Base->PuntoLlegada();
		D.GiroLlegada = Base->GiroLlegada();
	}
	TWeakObjectPtr<ANaveTiendaBlockout> Yo(this);
	D.AlTerminar = [Yo, Destino]()
	{
		if (Yo.IsValid() && Yo->Base.IsValid())
		{
			Yo->Base->FijarMundoActual(Destino);
			if(Destino!=ANaveBase::MundoPuerto)
			{
				// Los planetas se arman ya repartidos: solo se renuevan desde la segunda visita.
				if(APlanetaJE* Nuevo=Yo->PlanetaEn(Destino); Nuevo && Yo->Renovar.Contains(Destino)) Nuevo->PrepararExpedicion();
				Yo->Renovar.Add(Destino);
				++Yo->ViajesCiclo;
				Yo->GuardarEconomia();
			}
			else Yo->Despues(2.f,[Yo](){ if(Yo.IsValid()) Yo->CelebrarVeta(); });
			Yo->RefrescarMundos();
		}
	};
	// Lo que cargas viaja contigo; el jugador va adentro de la nave durante el vuelo.
	if (APawn* Jugador = PC->GetPawn())
	{
		Jugador->TeleportTo(Base->PuntoLlegada(), Base->GiroLlegada());
	}
	Viaje->Iniciar(PC, D);
	Msg = JE_FORMATO("Despegando hacia %s...", "Taking off for %s...", *D.Destino);
	return true;
}

void ANaveTiendaBlockout::SalirANavePlaneta(APlayerController* PC, APawn* Jugador, bool bBajar)
{
	const APlanetaJE* Aqui = PlanetaActual();
	if (!Aqui || !PC || !Jugador)
	{
		return;
	}
	const FVector Destino = bBajar ? Aqui->PuntoLlegada() : Base->PuntoLlegada();
	const FRotator Giro = bBajar ? Aqui->GiroLlegada() : Base->GiroLlegada();
	Jugador->TeleportTo(Destino, Giro);
	PC->SetControlRotation(Giro);
	AudioJE::Local(Jugador,TEXT("Cabina_Puerta"));
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.4f, FLinearColor::Black, false, false);
	}
	MostrarAviso(bBajar ? Aqui->NombreLugar() : FString(TEXT("Tu nave")), Destino + FVector(0.f, 0.f, 150.f), FColor(150, 230, 255));
}

void ANaveTiendaBlockout::FotoViaje(const FString& Nombre)
{
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("MedirAlisio")) && FParse::Param(FCommandLine::Get(),TEXT("FotosAlisio"))) return;
#endif
	FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("FotosViaje") / (Nombre + TEXT(".png")), true, false);
	UE_LOG(LogTemp, Display, TEXT("FOTO_VIAJE %s"), *Nombre);
}

void ANaveTiendaBlockout::PrepararFotosViaje()
{
	// UnrealEditor.exe JeanErick.uproject -game -FotosViaje: despega a Veta-9, recorre el planeta con una camara,
	// vuelve a subir, regresa a Puerto Madera y sale a la tienda. Fotos en Saved/FotosViaje; el juego se cierra solo.
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !Base.IsValid() || !Planeta.IsValid() || !Viaje.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("FOTOS_VIAJE: falta jugador, nave, planeta o viaje"));
		return;
	}
	TWeakObjectPtr<APlayerController> PCW(PC);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Params);
	if (Cam)
	{
		Cam->GetCameraComponent()->SetFieldOfView(80.f);
		Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	TWeakObjectPtr<ACameraActor> CamW(Cam);

	Despues(1.0f, [this, PCW]()
	{
		if (PCW.IsValid() && PCW->GetPawn()) { Viajar(PCW.Get(), PCW->GetPawn(), true); }
		Base->FijarRumbo(ANaveBase::MundoMinas);
	});
	Despues(1.6f, [this]() { FString M; const bool bSi = Despegar(ANaveBase::MundoMinas, M); UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE despegar=%d %s"), bSi, *M); });
	const float T0 = 1.6f;
	const TPair<float, const TCHAR*> Tomas[] = {
		{ 0.9f, TEXT("01_despegue_interior") }, { 3.0f, TEXT("02_salto") }, { 5.0f, TEXT("03_salto_rapido") },
		{ 4.1f, TEXT("02b_aceleracion") }, { 5.40f, TEXT("03b_envoltura") }, { 5.65f, TEXT("03c_destello") },
		{ 6.8f, TEXT("04_llegada_pozo") }, { 8.6f, TEXT("05_bajando") }, { 10.5f, TEXT("06_rampa") } };
	for (const auto& Toma : Tomas)
	{
		const FString Nombre = Toma.Value;
		Despues(T0 + Toma.Key, [this, Nombre]() { FotoViaje(Nombre); });
	}
	Despues(T0 + 12.4f, [this, PCW]()
	{
		if(FParse::Param(FCommandLine::Get(),TEXT("ViajePacifico"))) Planeta->FijarPacifico(true);
		FotoViaje(TEXT("07_jugador_en_veta9"));
		Planeta->ComprobarPozo();
		UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE llegada mundo=%d jugador=%s rampa=%s"), Base->MundoActual(),
			PCW.IsValid() && PCW->GetPawn() ? *PCW->GetPawn()->GetActorLocation().ToString() : TEXT("-"), *Planeta->PosicionRampa().ToString());
	});
#if !UE_BUILD_SHIPPING
	// Recorrido opcional tras la cinemática. Conserva la cámara del personaje hasta el embarque.
	if(FParse::Param(FCommandLine::Get(),TEXT("GrupoGrutaQA")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
	{
		Despues(14.4f,[this,PCW](){
			APawn* J=PCW.IsValid()?PCW->GetPawn():nullptr;
			if(!J || !Planeta.IsValid()) return;
			const auto Marco=Planeta->GetActorTransform();
			const FVector BaseQA=Planeta->DesfaseGruta()+FVector(5250,0,-700);
			const auto Giro=Marco.Rotator();
			J->TeleportTo(Marco.TransformPosition(BaseQA+FVector(0,0,110)),Giro);
			PCW->SetControlRotation(Giro+FRotator(-8,0,0));
			TArray<TWeakObjectPtr<AMonstruoPrueba>> Grupo;
			for(FVector Sitio : {FVector(690,-310,35),FVector(760,250,35),FVector(1010,335,35),FVector(1190,420,35)})
			{
				auto* M=GetWorld()->SpawnActor<AMonstruoPrueba>(Marco.TransformPosition(BaseQA+Sitio),Giro+FRotator(0,180,0));
				if(M){ M->SetActorTickEnabled(false); Grupo.Add(M); }
			}
			Despues(1.25f,[Grupo,J](){
				int32 N=0;
				for(auto M:Grupo) if(M.IsValid()){
					FInfoDanoJE D;
					D.Origen=J->GetActorLocation();
					D.Cantidad=25+N*15;
					D.bCritico=N==2;
					if(M->RecibirDanoJE(D)>0) ++N;
				}
				UE_LOG(LogTemp,Display,TEXT("GRUTA_GOLPES=%d"),N);
			});
		});
		Despues(15.88f,[this](){FotoViaje(TEXT("ImpactosGruta"));});
		Despues(16.6f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("FotosAlisio")))
	{
		if(FParse::Param(FCommandLine::Get(),TEXT("AlisioArcher")))
		{
			Despues(.65f,[PCW](){
				APawn* J=PCW.IsValid()?PCW->GetPawn():nullptr;
				auto* Kit=J?J->FindComponentByClass<UKitFilo>():nullptr;
				if(!Kit || !Kit->ElegirArcher(true))
				{
					UE_LOG(LogTemp,Error,TEXT("ALISIO no se pudo seleccionar Archer"));
				}
			});
		}
		int32 Indice=0;
		auto Ver=[&](double X,double Y,double Z,float Yaw,float Pitch)
		{
			const float Tiempo=T0+13.3f+1.45f*Indice;
			Despues(Tiempo,[this,PCW,X,Y,Z,Yaw,Pitch,Indice](){
				APawn* J=PCW.IsValid()?PCW->GetPawn():nullptr;
				if(!J || !Planeta.IsValid()) return;
				const auto Marco=Planeta->LugarNave();
				const FRotator Giro=Marco.TransformRotation(FRotator(0,Yaw,0).Quaternion()).Rotator();
				const bool Acceso=J->TeleportTo(Marco.TransformPosition(FVector(X,Y,Z)),Giro);
				PCW->SetControlRotation(Giro+FRotator(Pitch,0,0));
				UE_LOG(LogTemp,Display,TEXT("ALISIO_QA vista=%d acceso=%d local=%s"),Indice,Acceso,*Marco.InverseTransformPosition(J->GetActorLocation()).ToString());
			});
			Despues(Tiempo+1.17f,[this,Indice](){FotoViaje(FString::Printf(TEXT("Alisio%d"),Indice));});
			++Indice;
		};
		Ver(-1860,0,114,0,12);
		Ver(-1720,-420,112,25,9);
		Ver(-1423,0,177,5,14);
		Ver(-1240,716,125,-21,11);
		Ver(-640,1190,110,-55,16);
		Ver(340,1260,112,-88,8);
		Ver(1360,763,110,-142,10);
		Ver(1530,0,111,177,15);
		Ver(780,-1047,111,123,8);
		Ver(-160,-1610,111,88,9);
		Ver(-1430,-1075,112,39,11);
		Ver(-1990,270,110,-9,-1);
		const float Fin=T0+13.3f+1.45f*Indice;
		Despues(Fin,[this,PCW](){
			if(!PCW.IsValid() || !PCW->GetPawn() || !Planeta.IsValid()) return;
			PCW->GetPawn()->TeleportTo(Planeta->PosicionRampa()+FVector(0,0,100),Planeta->GiroLlegada());
			Interactuar(PCW.Get(),PCW->GetPawn());
		});
		Despues(Fin+.8f,[this,PCW](){
			APawn* J=PCW.IsValid()?PCW->GetPawn():nullptr;
			if (!J || !Base.IsValid()) return;
			const FVector Local=Base->GetActorTransform().InverseTransformPosition(J->GetActorLocation());
			const bool Dentro=FMath::Abs(Local.X)<900 && FMath::Abs(Local.Y)<450 && Local.Z>0 && Local.Z<420;
			UE_LOG(LogTemp,Display,TEXT("ALISIO_RETORNO dentro=%d local=%s"),Dentro,*Local.ToString());
			FotoViaje(TEXT("AlisioEmbarque"));
		});
		Despues(Fin+1.1f,[this](){GEngine->Exec(GetWorld(),TEXT("quit"));});
		return;
	}
#endif
	float T = T0 + 13.2f;
	for (int32 i = 0; i < APlanetaMinas::NumVistas; ++i)
	{
		Despues(T, [this, CamW, PCW, i]()
		{
			if (CamW.IsValid() && PCW.IsValid())
			{
				if (i==3 && PCW->GetPawn() && !Planeta->DesfaseGruta().IsZero())
				{
					PCW->GetPawn()->TeleportTo(Planeta->GetActorTransform().TransformPosition(FVector(4490,-196,114)), Planeta->GiroLlegada());
				}
				if (i==4 && PCW->GetPawn() && !Planeta->DesfaseGruta().IsZero())
				{
					const FVector P = Planeta->DesfaseGruta() + FVector(4770,-626,-586);
					PCW->GetPawn()->TeleportTo(Planeta->GetActorTransform().TransformPosition(P),Planeta->GiroLlegada());
				}
				CamW->SetActorTransform(Planeta->Vista(i));
				PCW->SetViewTargetWithBlend(CamW.Get(), 0.f);
			}
		});
		Despues(T + 0.9f, [this, i]() { FotoViaje(FString::Printf(TEXT("%02d_veta9_%s"), 8 + i, *Planeta->NombreVista(i))); });
		if (i == 4)
		{
			// Segunda muestra desde la misma cámara para comparar la corriente.
			Despues(T + 1.9f, [this]() { FotoViaje(TEXT("12b_veta9_corriente")); });
			T += 1.f;
		}
		T += 1.3f;
	}
	// Simular una caída en cada mitad del pozo y comprobar la recuperación.
	if (!Planeta->DesfaseGruta().IsZero())
	{
		for (int32 Lado : {-1, 1})
		{
			Despues(T, [this, PCW, Lado]()
			{
				if (!PCW.IsValid() || !PCW->GetPawn()) return;
				const FVector Inicio(8450 + 1700*Lado, 0, -8750);
				PCW->GetPawn()->TeleportTo(Planeta->GetActorTransform().TransformPosition(Inicio),Planeta->GiroLlegada());
			});
			Despues(T+.55f, [this, PCW, Lado]()
			{
				if (!PCW.IsValid() || !PCW->GetPawn()) return;
				const FVector Pos = Planeta->GetActorTransform().InverseTransformPosition(PCW->GetPawn()->GetActorLocation());
				const FVector Meta = Lado<0 ? FVector(3890,0,96) : FVector(13000,0,-2904);
				UE_LOG(LogTemp, Display, TEXT("POZO rescate lado=%d correcto=%d %s"), Lado, FVector::Dist(Pos,Meta)<90, *Pos.ToString());
			});
			T+=.8f;
		}
	}
	// Prueba de una plataforma inestable: el jugador se para encima y debe caer.
	Despues(T, [this, PCW]()
	{
		if (!PCW.IsValid() || !PCW->GetPawn()) return;
		PCW->SetViewTargetWithBlend(PCW->GetPawn(), 0.f);
		const FVector Encima = Planeta->GetActorTransform().TransformPosition(Planeta->DesfaseGruta() + FVector(10150.f, -50.f, -700.f + 170.f + 120.f));
		PCW->GetPawn()->TeleportTo(Encima, Planeta->GiroLlegada());
	});
	Despues(T + 0.6f, [this]() { FotoViaje(TEXT("14_plataforma_tiembla")); });
	Despues(T + 2.2f, [this, PCW]()
	{
		const float Z = PCW.IsValid() && PCW->GetPawn() ? PCW->GetPawn()->GetActorLocation().Z - Planeta->GetActorLocation().Z : 0.f;
		UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE plataforma z_jugador=%.0f (cayo si < -400)"), Z - Planeta->DesfaseGruta().Z);
		FotoViaje(TEXT("15_plataforma_cayo"));
	});
	T += 2.6f;
	// Volver: subir por la rampa, rumbo a Puerto Madera y despegar.
	Despues(T, [this, PCW]()
	{
		if (!PCW.IsValid() || !PCW->GetPawn()) return;
		PCW->GetPawn()->TeleportTo(Planeta->PosicionRampa() + FVector(0.f, 0.f, 100.f), Planeta->GiroLlegada());
		Interactuar(PCW.Get(), PCW->GetPawn());
		Base->FijarRumbo(ANaveBase::MundoPuerto);
	});
	Despues(T + 0.8f, [this]() { FotoViaje(TEXT("16_de_vuelta_en_la_nave")); });
	Despues(T + 1.0f, [this]() { FString M; const bool bSi = Despegar(ANaveBase::MundoPuerto, M); UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE volver=%d %s"), bSi, *M); });
	Despues(T + 4.0f, [this]() { FotoViaje(TEXT("17_salto_de_vuelta")); });
	Despues(T + 8.0f, [this, PCW]()
	{
		FotoViaje(TEXT("18_llegada_puerto"));
		UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE vuelta mundo=%d"), Base->MundoActual());
	});
	// Capturar primero la cabina y después cruzar la escotilla.
	Despues(T + 8.35f, [this, PCW]()
	{
		if (PCW.IsValid() && PCW->GetPawn())
		{
			PCW->GetPawn()->TeleportTo(Base->PosicionEscotilla() + FVector(0.f, 0.f, 100.f), Base->GiroLlegada());
			Interactuar(PCW.Get(), PCW->GetPawn());
		}
	});
	Despues(T + 9.0f, [this, PCW]()
	{
		FotoViaje(TEXT("19_tienda"));
		UE_LOG(LogTemp, Display, TEXT("FOTOS_VIAJE_FIN mundo=%d jugador=%s"), Base->MundoActual(),
			PCW.IsValid() && PCW->GetPawn() ? *PCW->GetPawn()->GetActorLocation().ToString() : TEXT("-"));
	});
	Despues(T + 9.6f, [this]() { GEngine->Exec(GetWorld(), TEXT("quit")); });
}
