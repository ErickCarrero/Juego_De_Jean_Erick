// Arma todo el sistema de animacion de Filo dentro del proyecto (lo llama Tools/ConstruirAnimFilo.py):
//   /Game/Personajes/Filo/Animacion: ABP_Filo (Animation Blueprint), BS_Filo_Mover (Blend Space 2D de 8
//                                    direcciones x velocidad) y BS_Filo_Sprint (1D)
//   /Game/Personajes/Filo/Montajes:  AM_Filo_Combo, AM_Filo_Fuerte (con Motion Warping), AM_Filo_Esquivar,
//                                    AM_Filo_Golpe y AM_Filo_Muerte
//   /Game/Input/Filo:                acciones IA_Filo_* y el mapa IMC_Filo (teclado y mando)
// Se hace por codigo para que se pueda rehacer igual siempre que cambien las animaciones; el ABP queda como
// un Animation Blueprint normal que se puede abrir y retocar en el editor.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ConstructorAnimFilo.generated.h"

UCLASS()
class UConstructorAnimFilo : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Crea los assets (antes hay que borrar los viejos). Devuelve el informe; las lineas con ERROR son problemas. */
	UFUNCTION(BlueprintCallable, Category = "JeanErick")
	static FString ConstruirAnimacionFilo();
};
