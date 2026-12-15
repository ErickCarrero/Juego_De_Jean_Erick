// Monstruo de prueba: persigue al jugador, avisa antes de atacar (se infla y brilla)
// y pega. Sirve para probar el kit de Filo: aturdir, parry, Instinto y el Circulo de filos.
// Cuando muere, vuelve a aparecer en su lugar despues de unos segundos.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanoJE.h"
#include "MonstruoPrueba.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class JEANERICK_API AMonstruoPrueba : public AActor, public IObjetivoDanoJE
{
	GENERATED_BODY()

public:
	AMonstruoPrueba();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Le pegan. Desde = donde vino el golpe (para empujarlo). */
	void RecibirDano(float Cantidad, const FVector& Desde);
	void Aturdir(float Segundos);

	// IObjetivoDanoJE: el dano comun del juego (armas, habilidades, reliquias) llega por aqui.
	virtual float RecibirDanoJE(const FInfoDanoJE& Info) override;
	virtual bool EstaVivoJE() const override { return EstaVivo(); }

	bool EstaVivo() const { return Estado != EEstado::Muerto; }
	bool EstaAturdido() const { return Estado == EEstado::Aturdido; }
	bool EstaPreparando() const { return Estado == EEstado::Preparando; }

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float VidaMax = 300.f;

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float Dano = 18.f;

	/** Segundos que se infla antes de pegar (el aviso visible). */
	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float TiempoPreparar = 0.75f;

private:
	enum class EEstado : uint8 { Quieto, Persiguiendo, Preparando, Recuperando, Aturdido, Muerto };

	void Golpear();
	void Reaparecer();
	void ActualizarBarra();
	void PegarAlSuelo();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cuerpo;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cabeza;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CuernoIzq;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CuernoDer;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoIzq;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoDer;
	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Estrellas;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Barra;

	EEstado Estado = EEstado::Quieto;
	float Vida = 300.f;
	float Reloj = 0.f;
	float Tiempo = 0.f;
	float Golpeado = 0.f;
	FVector Casa;
	FVector Empuje = FVector::ZeroVector;
};
