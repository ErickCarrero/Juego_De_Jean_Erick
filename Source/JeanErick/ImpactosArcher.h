#pragma once
#include "CoreMinimal.h"
#include "ImpactosArcher.generated.h"

// Solo confirmaciones del servidor al dueño. Sin referencias a enemigos ni
// eventos por cada pulso de daño.
USTRUCT()
struct FImpactosArcherJE
{
	GENERATED_BODY()
	UPROPERTY() uint8 Fuego=0;
	UPROPERTY() uint8 Sangrado=0;
	UPROPERTY() uint8 Saltos=0;
	UPROPERTY() bool Espalda=false;
	UPROPERTY() bool Aturdido=false;
};
