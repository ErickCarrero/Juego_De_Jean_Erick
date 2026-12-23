// Chispas y destello del impacto. Solo aspecto: cada equipo los crea por su cuenta y no cambian el daño.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GolpeJE.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

/** Marcas del impacto que viajan a los invitados. */
namespace MarcaGolpe
{
	constexpr uint8 Critico = 1, Mata = 2, Pesado = 4, Coraza = 8, Directo = 16;
}

UCLASS(NotPlaceable)
class JEANERICK_API AChispasJE : public AActor
{
	GENERATED_BODY()

public:
	AChispasJE();

	/** Dir: hacia donde salen. Fuerza: 1 = golpe ligero, 2 = pesado o remate. */
	static AChispasJE* Crear(UWorld* World, const FVector& Donde, const FVector& Dir, const FLinearColor& Color, int32 Cuantas, float Fuerza);

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FChispa
	{
		FVector Pos, Vel;
		float Vida = .3f, Grosor = 1.f;
	};
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Malla;
	TArray<FChispa> Chispas;
	TArray<FTransform> Puestos;
	float Edad = 0.f, Halo = 0.f;
};
