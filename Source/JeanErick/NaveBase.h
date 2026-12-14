// Nave del jugador: su pequena base, aparte de la tienda.
// Tiene el terminal de mejoras, un casillero para guardar cosas para uno mismo,
// un soporte de armadura, un estante de armas y la escotilla para volver a la tienda.
// La tienda (ANaveTiendaBlockout) la crea al empezar el juego y maneja la tecla E.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NaveBase.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;
class AMuestraVendible;

UCLASS()
class JEANERICK_API ANaveBase : public AActor
{
	GENERATED_BODY()

public:
	ANaveBase();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	// Puntos importantes (en el mundo).
	FVector PosicionTerminal() const;
	FVector PosicionEscotilla() const;
	FVector PosicionCasillero() const;
	FVector PuntoLlegada() const;
	FRotator GiroLlegada() const;

	// Casillero: guarda lo que traes para ti (no se vende, no crece).
	static constexpr int32 NumCasillas = 6;
	bool HayCasillaLibre() const;
	int32 NumGuardadas() const;
	bool Guardar(AMuestraVendible* Muestra);
	AMuestraVendible* SacarUltima();
	FString UltimaGuardada() const;

	static constexpr float Largo = 1400.f;
	static constexpr float Ancho = 900.f;
	static constexpr float Alto = 380.f;

private:
	UInstancedStaticMeshComponent* Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision);
	void Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam);
	void Armar();
	void ActualizarCartelCasillero();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Casco;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Piso;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Metal;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> MetalCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Consola;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Pantalla;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Espacio;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Luz;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LuzCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Armadura;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> ArmaduraEsf;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Madera;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Luces;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Carteles;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> CartelCasillero;

	TWeakObjectPtr<AMuestraVendible> Casillas[NumCasillas];
	TArray<int32> Orden;
	float Tiempo = 0.f;
};
