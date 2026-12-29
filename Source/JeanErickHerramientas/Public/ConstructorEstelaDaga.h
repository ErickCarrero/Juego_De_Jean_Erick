// Arma FX_Dagger_Trail, la estela de las dagas de Giro (lo llama Tools/MaterialDaga.py). Se rehace entera cada vez.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ConstructorEstelaDaga.generated.h"

UCLASS()
class UConstructorEstelaDaga : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Crea el sistema, lo compila y lo guarda. Devuelve el informe; las lineas con ERROR son problemas. */
	UFUNCTION(BlueprintCallable, Category = "JeanErick")
	static FString ConstruirEstelaDaga();
};
