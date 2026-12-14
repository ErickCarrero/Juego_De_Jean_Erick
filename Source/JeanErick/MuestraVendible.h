// Objeto que el jugador puede recoger con E y vender en el mostrador de la nave.
// Por ahora son muestras de prueba que la nave reparte por el piso al darle Play.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MuestraVendible.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

UCLASS(Blueprintable, meta = (DisplayName = "Muestra Vendible"))
class JEANERICK_API AMuestraVendible : public AActor
{
	GENERATED_BODY()

public:
	AMuestraVendible();

	/** Nombre que se ve al apuntarle y al venderla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muestra")
	FString Nombre = TEXT("Muestra");

	/** Creditos que paga el mostrador por ella. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muestra", meta = (ClampMin = "0"))
	int32 Valor = 30;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Muestra")
	TObjectPtr<UStaticMeshComponent> Malla;

	/** Cambia forma, material y tamano (se usa al generarla en codigo). */
	void Configurar(const FString& InNombre, int32 InValor, UStaticMesh* Forma, UMaterialInterface* Material, const FVector& Escala);

	/** La pega al jugador (sin fisica ni colision) o la suelta delante de el. */
	void Recoger(AActor* Portador);
	void Soltar(const FVector& Donde);

	bool EstaCargada() const { return bCargada; }

private:
	bool bCargada = false;
};
