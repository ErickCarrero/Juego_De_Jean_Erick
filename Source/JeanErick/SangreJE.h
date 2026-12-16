// Sangre estilizada: gotas que saltan con el golpe, caen y dejan manchas que se borran solas.
// Con formas basicas del motor: esferas para las gotas y discos planos para las manchas (instanciados). Se apaga en Opciones.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SangreJE.generated.h"

class UInstancedStaticMeshComponent;

UCLASS(NotPlaceable)
class JEANERICK_API ASangreJE : public AActor
{
	GENERATED_BODY()

public:
	ASangreJE();

	/** Salpica desde Donde. Dir: hacia donde va el golpe. Fuerza: 1 = golpe ligero, 2 = pesado, 3 o mas = muerte. */
	static ASangreJE* Crear(const AActor* Herido, const FVector& Donde, const FVector& Dir, float Fuerza, const FLinearColor& Color);

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FGota
	{
		FVector Pos = FVector::ZeroVector;
		FVector Vel = FVector::ZeroVector;
		FQuat Giro = FQuat::Identity;
		/** Radio en cm en el aire. */
		float Radio = 3.f;
		/** Segundos que dura en el aire; las gotas gordas del estallido duran muy poco. */
		float VidaAire = 2.5f;
		/** Momento en que toco el piso (menos de 0 = sigue en el aire). */
		float Cayo = -1.f;
		FVector2D Mancha = FVector2D(10.f, 10.f);
	};

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Malla;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Manchas;
	TWeakObjectPtr<const AActor> Dueno;
	TArray<FGota> Gotas;
	TArray<FTransform> Puestos;
	/** DiscosPorMancha por gota: uno grande y salpicones alrededor. */
	TArray<FTransform> PuestosManchas;
	float Edad = 0.f;
};
