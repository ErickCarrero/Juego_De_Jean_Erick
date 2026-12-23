// Viaje de la nave entre mundos: una escena corta, sin control del jugador.
//  1) Despegue: dentro de la nave todo tiembla y se apaga en negro.
//  2) Salto: la nave vista desde afuera, con estelas de luz cada vez mas rapidas.
//  3) Llegada: en Veta-9 la nave baja por el pozo, apoya las patas y abre la rampa;
//     de vuelta a Puerto Madera, se abre directo dentro de la nave.
// Al terminar deja al jugador en el punto de llegada y le devuelve el control.
// La escena del salto vive lejos de todo, en una caja negra con estrellas.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ViajeNave.generated.h"

class ACameraActor;
class ANaveExterior;
class APlanetaMinas;
class APlayerController;
class UInstancedStaticMeshComponent;
class SWidget;

struct FDatosViajeNave
{
	FString Destino;
	FString Subtitulo;
	/** Camara dentro de la nave para el despegue. */
	FTransform VistaInterior;
	/** Si no es nulo, la llegada es el aterrizaje en Veta-9. */
	TWeakObjectPtr<APlanetaMinas> Planeta;
	/** Si se sale desde Veta-9: la nave aterrizada se va con el jugador. */
	TWeakObjectPtr<APlanetaMinas> PlanetaOrigen;
	FVector Llegada = FVector::ZeroVector;
	FRotator GiroLlegada = FRotator::ZeroRotator;
	TFunction<void()> AlTerminar;
};

UCLASS()
class JEANERICK_API AViajeNave : public AActor
{
	GENERATED_BODY()

public:
	AViajeNave();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;

	void Iniciar(APlayerController* PC, const FDatosViajeNave& Datos);
	void OcultarLlegada() { if(!bEnCurso) MostrarTitulo(false); }
	bool EnCurso() const { return bEnCurso; }
	bool EnTunel() const { return bEnCurso && (Fase==2 || Fase==3); }
	/** Segundos desde que empezo el viaje (para las capturas). */
	float TiempoViaje() const { return T; }
	/** Duracion total segun el destino. */
	float Duracion() const;

private:
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> Tunel;
	void ArmarSalto();
	void Fundido(float Desde, float Hasta, float Segundos, const FLinearColor& Color);
	void Terminar();
	void MostrarTitulo(bool bSi);

	UPROPERTY()
	TObjectPtr<ACameraActor> Camara;
	UPROPERTY()
	TObjectPtr<ANaveExterior> NaveSalto;
	float EscalaTunel=13.f;
	float OrigenTunel=1000.f;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Ondas;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Caja;

	TWeakObjectPtr<APlayerController> Jugador;
	FDatosViajeNave Datos;
	bool bEnCurso = false;
	int32 Fase = -1;
	float T = 0.f;
	TSharedPtr<SWidget> Titulo;
	float AlfaTitulo = 0.f;
};
