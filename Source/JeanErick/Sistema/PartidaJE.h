// Partida (run): lo que el jugador gana en UNA partida y pierde al empezar otra. El poder del personaje sale de
// aqui (objetos de la partida, con rendimientos decrecientes en ComponenteProgresionJE y topes en AtributosJE);
// nada de esto es permanente. Las mejoras de nave de utilidad (linterna, escaner, jaula) no pasan por aqui.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PartidaJE.generated.h"

class UComponenteProgresionJE;
class UDatosObjetoJE;
struct FInfoEventoJE;

/** De donde salen los objetos de una partida. */
UCLASS()
class JEANERICK_API ULibreriaPartidaJE : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Las reliquias de /Game/Datos (tipo Reliquia) mas los objetos de PRUEBA. */
	static TArray<UDatosObjetoJE*> ObjetosDePartida();

	/** Objetos PROVISIONALES hechos en codigo para probar el sistema (no son el catalogo final):
	 *  botas (+velocidad), resortes (+salto), piedra de afilar (+dano) y reloj de arena (-enfriamiento). */
	static const TArray<UDatosObjetoJE*>& ObjetosDePrueba();

	/** Por nombre del objeto (PRUEBA_Botas...) o de su asset. */
	static UDatosObjetoJE* Buscar(const FString& Nombre);
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FAlGanarObjetoJE, UDatosObjetoJE* /*Objeto*/, int32 /*Copias*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FAlEmpezarPartidaJE, int32 /*Numero*/);

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UComponentePartidaJE : public UActorComponent
{
	GENERATED_BODY()

public:
	UComponentePartidaJE();

	/** Se asegura de que el actor tenga partida (y progresion) y la devuelve. */
	static UComponentePartidaJE* Asegurar(AActor* Actor);

	/** Partida nueva: se quita todo lo ganado en la anterior y el personaje vuelve a sus valores base. */
	UFUNCTION(BlueprintCallable, Category = "Partida")
	void EmpezarPartida();

	/** Da una copia de un objeto para esta partida. */
	UFUNCTION(BlueprintCallable, Category = "Partida")
	bool Ganar(UDatosObjetoJE* Objeto);

	/** Un objeto al azar de los que se pueden tener (por PesoAparicion). Null si no hay ninguno. */
	UDatosObjetoJE* ElegirAlAzar() const;

	int32 Numero() const { return NumeroPartida; }
	int32 Bajas() const { return BajasPartida; }
	int32 Copias(const UDatosObjetoJE* Objeto) const;
	/** Lo ganado en esta partida, en el orden en que se gano (sin el equipo, que esta en EquipoJE). */
	const TArray<TObjectPtr<UDatosObjetoJE>>& Objetos() const { return Ganados; }
	/** "Botas de impulso x2, Piedra de afilar x1" (vacio si no hay nada). */
	FString Resumen() const;

	/** Probabilidad de ganar un objeto al matar un enemigo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Partida", meta = (ClampMin = "0", ClampMax = "1"))
	float ProbObjetoAlMatar = 0.35f;

	FAlGanarObjetoJE AlGanarObjeto;
	FAlEmpezarPartidaJE AlEmpezarPartida;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AlEvento(const FInfoEventoJE& Evento);
	UComponenteProgresionJE* Progresion() const;

	/** Lo ganado en esta partida, en el orden en que se gano. */
	UPROPERTY()
	TArray<TObjectPtr<UDatosObjetoJE>> Ganados;
	TArray<int32> CopiasGanadas;

	int32 NumeroPartida = 0;
	int32 BajasPartida = 0;
	FDelegateHandle ManejadorEvento;
};
