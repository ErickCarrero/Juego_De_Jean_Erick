// Progresion de un personaje durante la partida: que reliquias, cartas, pasivas y habilidades tiene,
// cuantas copias de cada una, y que efectos de GAS estan aplicados por ellas. Es la UNICA logica de objetos:
// agregar un objeto nuevo es crear un Data Asset, no tocar este archivo.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "GameplayAbilitySpec.h"
#include "DatosJE.h"
#include "ComponenteProgresionJE.generated.h"

class UAbilitySystemComponent;
class UAtributosJE;

/** Gameplay Effect generico para los Modificadores de los Data Assets: infinito, suma a cada atributo
 *  lo que diga su SetByCaller (con el nombre del atributo). No hace falta crear uno por objeto. */
UCLASS()
class JEANERICK_API UGEModificadoresJE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGEModificadoresJE();
};

/** Lo que el jugador tiene de un objeto. */
USTRUCT()
struct FEstadoObjetoJE
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UDatosObjetoJE> Datos;

	int32 Copias = 0;
	/** Un efecto por copia (modificadores y Gameplay Effects). */
	TArray<FActiveGameplayEffectHandle> Efectos;
	TArray<FGameplayAbilitySpecHandle> Habilidades;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAlCambiarObjetoJE, UDatosObjetoJE*, Objeto, int32, Copias);
DECLARE_MULTICAST_DELEGATE_OneParam(FAlEventoProgresionJE, const FInfoEventoJE& /*Evento*/);

UCLASS(ClassGroup = (JeanErick), meta = (BlueprintSpawnableComponent))
class JEANERICK_API UComponenteProgresionJE : public UActorComponent
{
	GENERATED_BODY()

public:
	UComponenteProgresionJE();
	const TArray<FEstadoObjetoJE>& ObjetosHud() const { return Inventario; }
	float TiempoDesdeProc(const UDatosObjetoJE* Objeto,int32 Indice) const;
	bool TieneSinergia(const UDatosObjetoJE* Objeto) const { return SinergiasActivas.Contains(Objeto); }

	/** Se asegura de que el actor tenga sistema de habilidades (GAS), atributos y progresion, y devuelve la progresion. */
	static UComponenteProgresionJE* Asegurar(AActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Progresion")
	UAbilitySystemComponent* SistemaHabilidades() const;

	// ---------- Atributos ----------
	UFUNCTION(BlueprintPure, Category = "Progresion")
	float Valor(FGameplayAttribute Atributo) const;

	/** Valor sin lo que suman los objetos (el del personaje). */
	float Base(FGameplayAttribute Atributo) const;

	/** Cambia el valor base (no lo que suman los objetos). */
	UFUNCTION(BlueprintCallable, Category = "Progresion")
	void FijarBase(FGameplayAttribute Atributo, float Nuevo);

	/** Pone los valores iniciales de un personaje. */
	UFUNCTION(BlueprintCallable, Category = "Progresion")
	void AplicarPersonaje(const UDatosPersonajeJE* Personaje);

	// ---------- Objetos ----------
	UFUNCTION(BlueprintPure, Category = "Progresion")
	bool PuedeAdquirir(const UDatosObjetoJE* Objeto) const;

	/** Agrega una copia (si las restricciones lo permiten). */
	UFUNCTION(BlueprintCallable, Category = "Progresion")
	bool Adquirir(UDatosObjetoJE* Objeto);

	/** Quita una copia. */
	UFUNCTION(BlueprintCallable, Category = "Progresion")
	bool Quitar(UDatosObjetoJE* Objeto);

	UFUNCTION(BlueprintPure, Category = "Progresion")
	int32 Copias(const UDatosObjetoJE* Objeto) const;

	UFUNCTION(BlueprintPure, Category = "Progresion")
	TArray<UDatosObjetoJE*> Objetos() const;

	/** Etiquetas de todos los objetos que tiene (mas la del personaje). */
	UFUNCTION(BlueprintPure, Category = "Progresion")
	FGameplayTagContainer EtiquetasTotales() const;

	/** Algo paso (golpe, critico, matar...): dispara las activaciones de los objetos. */
	void NotificarEvento(const FInfoEventoJE& Evento);
	/** Cada evento que llega a NotificarEvento (para la partida: bajas, objetos al matar...). */
	FAlEventoProgresionJE AlEvento;

	/** Cuanto rinde la copia numero Copia (1, 2, 3...) de un objeto: 1 / (1 + Factor * (Copia - 1)). */
	static float RendimientoCopia(float Factor, int32 Copia);

	/** Para la UI (inventario, reliquias en el HUD). */
	UPROPERTY(BlueprintAssignable, Category = "Progresion")
	FAlCambiarObjetoJE AlCambiarObjeto;

	/** Personaje.Filo, Personaje.Rastreadora... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progresion")
	FGameplayTag EtiquetaPersonaje;

	// ---------- Elegir al azar (cartas, cofres) ----------
	/** Todos los Data Assets de un tipo (Reliquia, Carta, Pasiva, Habilidad) que estan en Content/Datos. */
	static TArray<UDatosObjetoJE*> CargarTodos(FName Tipo);

	/** Elige Cantidad objetos distintos al azar que este jugador pueda tener, segun rareza y peso.
	 *  PesosRareza: cuanto pesa cada rareza (si falta, se usan 60/25/10/4/1). */
	UFUNCTION(BlueprintCallable, Category = "Progresion")
	TArray<UDatosObjetoJE*> ElegirAlAzar(FName Tipo, int32 Cantidad, const TMap<ERarezaJE, float>& PesosRareza);

	/** Suma modificadores sueltos (sin Data Asset), por ejemplo una mejora comprada en la terminal. */
	FActiveGameplayEffectHandle AplicarModificadores(const TArray<FModificadorJE>& Modificadores);

private:
	void RecalcularSinergias();
	FEstadoObjetoJE* Buscar(const UDatosObjetoJE* Objeto);
	const FEstadoObjetoJE* Buscar(const UDatosObjetoJE* Objeto) const;

	UPROPERTY()
	TArray<FEstadoObjetoJE> Inventario;

	TArray<FActiveGameplayEffectHandle> EfectosSinergia;
	TSet<const UDatosObjetoJE*> SinergiasActivas;
	/** Ultima vez (segundos de juego) que se activo cada activacion, por objeto e indice. */
	TMap<TPair<const UDatosObjetoJE*, int32>, float> UltimaActivacion;
};
