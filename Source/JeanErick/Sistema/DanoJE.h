// Dano comun para todo el juego: cualquier cosa que pueda recibir golpes (enemigos, jefes, cajas, jugadores)
// implementa IObjetivoDanoJE, y cualquier ataque arma un FInfoDanoJE con ULibreriaCombateJE::CalcularDano.
// Asi un arma nueva o un enemigo nuevo no tienen que conocerse entre si.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DanoJE.generated.h"

class AActor;

/** Todo lo que lleva un golpe. */
USTRUCT(BlueprintType)
struct JEANERICK_API FInfoDanoJE
{
	GENERATED_BODY()

	/** Dano final (ya con multiplicadores y critico; la defensa del que lo recibe se aplica al recibirlo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	float Cantidad = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	bool bCritico = false;

	/** Desde donde viene el golpe (para empujar y para la reaccion). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	FVector Origen = FVector::ZeroVector;

	/** Quien pega. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	TObjectPtr<AActor> Causante = nullptr;

	/** Tipo de ataque (Ataque.Ligero, Ataque.Pesado, Ataque.Habilidad...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	FGameplayTag Tipo;

	/** Etiquetas extra del golpe (elemento, habilidad que lo causo...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	FGameplayTagContainer Etiquetas;

	/** Segundos de aturdimiento (0 = no aturde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	float Aturdir = 0.f;

	/** Fuerza de empuje extra en cm/s (0 = la que decida el objetivo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dano")
	float Empuje = 0.f;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UObjetivoDanoJE : public UInterface
{
	GENERATED_BODY()
};

/** Algo que puede recibir golpes. */
class JEANERICK_API IObjetivoDanoJE
{
	GENERATED_BODY()

public:
	/** Recibe un golpe. Devuelve el dano que de verdad hizo (0 si lo ignoro). */
	virtual float RecibirDanoJE(const FInfoDanoJE& Info) { return 0.f; }
	virtual bool EstaVivoJE() const { return true; }
	/** Cuerpo que pueden tocar las armas: un segmento vertical (A abajo, B arriba) con radio, en el mundo.
	 *  false = no tiene (el arma usa la posicion del actor con un radio comun). */
	virtual bool CuerpoGolpeJE(FVector& A, FVector& B, float& Radio) const { return false; }
};

UCLASS()
class JEANERICK_API ULibreriaCombateJE : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Arma un golpe: dano base por el multiplicador de dano del atacante, y tira el critico con sus atributos. */
	UFUNCTION(BlueprintCallable, Category = "Combate")
	static FInfoDanoJE CalcularDano(AActor* Atacante, float DanoBase, FGameplayTag Tipo, FVector Origen);

	/** Le pega al objetivo (si puede recibir golpes) y avisa a las reliquias/cartas del atacante
	 *  (Evento.Golpe, Evento.Critico, Evento.Matar). Devuelve el dano hecho. */
	UFUNCTION(BlueprintCallable, Category = "Combate")
	static float AplicarDano(AActor* Objetivo, const FInfoDanoJE& Info);

	UFUNCTION(BlueprintPure, Category = "Combate")
	static bool PuedeRecibirDano(const AActor* Objetivo);
};
