// PRUEBA / PROVISIONAL: solo en la copia JeanErick_PruebaVFX, para ver los efectos gratis de Fab.
// Las rutas de los sistemas Niagara se leen de Config/DefaultGame.ini, seccion [EfectosFab],
// asi se pueden cambiar sin compilar. Si una ruta falta o no carga, ese efecto no sale.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/ObjectKey.h"
#include "EfectosFab.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;

namespace EfectosFab
{
	/** Sistema de la clave dada en [EfectosFab] (Estela, Sangre, Impacto, Chispas, Niebla, Energia...). */
	UNiagaraSystem* Sistema(const TCHAR* Clave);
	float Numero(const TCHAR* Clave, float PorDefecto);
	void Golpe(const UObject* Contexto, const FVector& Donde, const FRotator& Giro);
	void Sangre(const UObject* Contexto, const FVector& Donde, const FVector& Dir, float Fuerza, const FLinearColor& Color);
	/** Chispas, niebla y energia junto a las luces del actor (calidas: chispas; frias: energia). */
	void Ambientar(AActor* Lugar, bool bSciFi);
	void Asegurar(UWorld* World);
}

/** Pone la estela en la katana de cada jugador y la enciende mientras ataca. */
UCLASS()
class AGestorEfectosFab : public AActor
{
	GENERATED_BODY()
public:
	AGestorEfectosFab();
	virtual void Tick(float Dt) override;
private:
	TMap<FObjectKey, TMap<int32, TWeakObjectPtr<UNiagaraComponent>>> Estelas;
	TMap<FObjectKey, float> Resto;

	bool bNaveLista = false;
};
