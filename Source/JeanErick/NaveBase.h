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
	virtual void BeginPlay() override;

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

	// Consola del centro: holograma del mundo actual y elegir a donde viajar.
	FVector PosicionConsolaCentral() const;
	int32 NumMundos() const;
	FString NombreMundo(int32 i) const;
	int32 MundoActual() const { return Mundo; }
	int32 Rumbo() const { return RumboElegido; }
	/** Elige a donde viajar: el holograma cambia a ese mundo. */
	void FijarRumbo(int32 i);
	int32 BuscarMundo(const FString& Texto) const;

	static constexpr float Largo = 1800.f;
	static constexpr float Ancho = 900.f;
	static constexpr float Alto = 420.f;

private:
	UInstancedStaticMeshComponent* Pieza(const TCHAR* Nombre, UStaticMesh* Malla, const TCHAR* Material, bool bColision);
	void Caja(UInstancedStaticMeshComponent* P, const FVector& Base, const FVector& Tam);
	/** Pieza girada, con Centro en su centro. */
	void CajaR(UInstancedStaticMeshComponent* P, const FVector& Centro, const FVector& Tam, const FRotator& Giro);
	/** Placa del casco entre dos puntos del corte (Y,Z), estirada a lo largo de X. */
	void Placa(UInstancedStaticMeshComponent* P, const FVector2D& De, const FVector2D& A, float X, float LargoX, float Grosor, float Afuera);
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
	TObjectPtr<UInstancedStaticMeshComponent> Oro;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> OroCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Vidrio;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> VidrioCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LuzSuave;
	UPROPERTY()
	TArray<TObjectPtr<class USpotLightComponent>> Focos;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Holograma;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> LuzHolograma;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> MatHolograma;
	void PintarHolograma();
	int32 Mundo = 0;
	int32 RumboElegido = 0;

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
