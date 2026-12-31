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
	static AMuestraVendible* Soltar(AActor* Animal,FName Especie);
	static AMuestraVendible* CrearVeta(class AEnemigoJE* Animal, FVector Pos, bool bCaptura);
	void Configurar(const FString& InNombre, int32 InValor, UStaticMesh* Forma, UMaterialInterface* Material, const FVector& Escala, bool bInVivo = false);

	/** Valor original, antes de crecer en la bodega. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Muestra")
	int32 ValorBase = 30;

	/** Las cosas vivas (huevos, hongos) crecen y valen mas si las guardas en una jaula. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muestra")
	bool bVivo = false;

	/** Segundos que lleva madurando en una jaula. */
	float TiempoEnJaula = 0.f;
	bool bEnJaula = false;
	bool bSoltadaAMano = false; // Lo que el jugador suelta no vuelve solo al morral.
	bool GuardadaPorArcher = false; // Solo la autoridad de patrulla asigna la carga del vagón.
	FVector EscalaBase = FVector(0.35f);

	/** Deja la muestra quieta dentro de una jaula (sin fisica). */
	/** Se puede meter en una jaula. */
	static bool Capturable(const class AEnemigoJE* E);
	void Encerrar(USceneComponent* Donde, const FVector& Posicion);

	/** La pega al jugador (sin fisica ni colision) o la suelta delante de el. */
	void Recoger(AActor* Portador, bool Sonar=true);
	virtual void NotifyActorBeginOverlap(AActor* Otro) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void DejarEnSuelo(FVector Punto);
	bool Soltar(const FVector& Donde);

	bool Pesada() const { return Nombre.StartsWith(TEXT("Jaula")) || Nombre.StartsWith(TEXT("Chatarra")) || EscalaBase.GetMax()>.45; }
	float AjusteManos() const;
	bool EstaCargada() const { return bCargada; }

private:
	float TiempoRecogida = 0.f;
	FVector OrigenRecogida = FVector::ZeroVector;
	bool bCargada = false;
};
