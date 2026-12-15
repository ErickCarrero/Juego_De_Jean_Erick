// Lista de todo lo que puede recibir golpes en el mundo (enemigos, jefes, cajas...).
// Los ataques buscan aqui en vez de recorrer todos los actores del nivel.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SubsistemaCombateJE.generated.h"

UCLASS()
class JEANERICK_API USubsistemaCombateJE : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static USubsistemaCombateJE* De(const UObject* Contexto);

	void Registrar(AActor* Objetivo);
	void Quitar(AActor* Objetivo);

	/** Objetivos vivos dentro de un arco: Alcance en cm, Ancho como en FPasoAtaqueJE::AnchoArco. */
	TArray<AActor*> EnArco(const FVector& Desde, const FVector& Adelante, float Alcance, float Ancho, const AActor* Ignorar = nullptr) const;

private:
	TArray<TWeakObjectPtr<AActor>> Objetivos;
};
