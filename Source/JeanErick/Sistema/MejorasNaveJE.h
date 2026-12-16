// Mejoras de la nave como datos.
//
// Cada mejora es una fila del catalogo: nombre, precio, descripcion, que atributos cambia y que
// modulo se instala en la bahia de la nave. El catalogo trae las 5 de siempre (botas, resortes,
// linterna, escaner, jaula) con los mismos precios y efectos de antes. Para agregar o ajustar una
// mejora sin tocar codigo: crear un Data Asset de tipo DatosMejoraNaveJE en /Game/Datos.
// Si su Id coincide con una de las de siempre, la reemplaza; si no, se agrega al final.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DatosJE.h"
#include "MejorasNaveJE.generated.h"

/** Que modulo fisico se ve en la bahia de instalaciones al comprar la mejora. */
UENUM(BlueprintType)
enum class EFormaMejoraNaveJE : uint8
{
	Generica,
	Botas,
	Resortes,
	Linterna,
	Escaner,
	Jaula,
};

/** Una mejora tal como la usan la terminal y la bahia. */
USTRUCT(BlueprintType)
struct JEANERICK_API FMejoraNaveJE
{
	GENERATED_BODY()

	/** Lo que se escribe en la terminal: "comprar <Id>". En minusculas, sin espacios. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora")
	FText Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora", meta = (MultiLine = true))
	FText Descripcion;

	/** Categoria corta para la tarjeta (Movilidad, Equipo, Bodega...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora")
	FText Categoria;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora", meta = (ClampMin = "0"))
	int32 Precio = 100;

	/** Se suman a los atributos del personaje (GAS) al comprarla. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora")
	TArray<FModificadorJE> Modificadores;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Instalacion")
	EFormaMejoraNaveJE Forma = EFormaMejoraNaveJE::Generica;

	/** Color de la luz del modulo y del borde de su tarjeta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Instalacion")
	FLinearColor Color = FLinearColor(0.35f, 0.8f, 1.f);

	/** Orden en la terminal y en la bahia (menor primero). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora")
	int32 Orden = 100;
};

UCLASS(BlueprintType)
class JEANERICK_API UDatosMejoraNaveJE : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(TEXT("MejoraNave"), GetFName()); }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mejora", meta = (ShowOnlyInnerProperties))
	FMejoraNaveJE Mejora;
};

UCLASS()
class JEANERICK_API ULibreriaMejorasNaveJE : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Todas las mejoras, ya ordenadas: las de siempre mas las de /Game/Datos. */
	UFUNCTION(BlueprintCallable, Category = "JE|Nave")
	static TArray<FMejoraNaveJE> Catalogo();

	/** Busca por Id (sin importar mayusculas). Devuelve false si no existe. */
	UFUNCTION(BlueprintCallable, Category = "JE|Nave")
	static bool Buscar(const FString& Id, FMejoraNaveJE& Out);

	/** Las 5 de siempre, con los mismos valores que tenia la tabla de la terminal. */
	static TArray<FMejoraNaveJE> PorDefecto();
};
