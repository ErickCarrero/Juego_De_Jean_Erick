// Sala de entrenamiento: un dojo cerrado, aparte de la tienda, para probar peleas y personajes.
// Se entra por la puerta de entrenamiento de la tienda (como la puerta a la nave) y se sale por
// la puerta del fondo. Adentro hay monstruos de prueba que reaparecen al morir.
// La tienda (ANaveTiendaBlockout) la crea al empezar el juego y maneja la tecla E.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SalaEntrenamiento.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class AMonstruoPrueba;

UCLASS()
class JEANERICK_API ASalaEntrenamiento : public AActor
{
	GENERATED_BODY()

public:
	ASalaEntrenamiento();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Puerta para volver a la tienda (en el mundo). */
	FVector PosicionSalida() const;
	/** Gong para traer monstruos nuevos (los revive a todos). */
	FVector PosicionGong() const;
	FVector PuntoLlegada() const;
	FRotator GiroLlegada() const;
	/** Revive a todos los monstruos en su lugar. */
	void ReiniciarMonstruos();

	static constexpr float Largo = 2800.f;
	static constexpr float Ancho = 2400.f;
	static constexpr float Alto = 700.f;

private:
	UInstancedStaticMeshComponent* Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision);
	/** Caja apoyada: Base es el centro de abajo. */
	void Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam);
	void Armar();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Piso;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Paredes;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Madera;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MaderaClara;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Tatami;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Metal;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MetalCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Papel;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Lampara;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Rojo;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Oro;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> OroCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Hojas;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Luces;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Carteles;
	bool bRotulosEnIngles = false;

	TArray<TWeakObjectPtr<AMonstruoPrueba>> Monstruos;
};
