// Monstruo de prueba: persigue al jugador, avisa antes de atacar (se infla, le brillan los ojos y en el piso se
// marca la zona del golpe) y pega. Sirve para probar el kit de Filo: aturdir, parry, Instinto, stagger y el
// Circulo de filos. Cuando muere, vuelve a aparecer en su lugar despues de unos segundos.
// La logica es la de todos los enemigos (AEnemigoJE); aqui solo esta su cuerpo y sus valores.

#pragma once

#include "CoreMinimal.h"
#include "EnemigoJE.h"
#include "MonstruoPrueba.generated.h"

class UStaticMeshComponent;

UCLASS()
class JEANERICK_API AMonstruoPrueba : public AEnemigoJE
{
	GENERATED_BODY()

public:
	AMonstruoPrueba();
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float VidaMax = 300.f;

	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float Dano = 18.f;

	/** Segundos que se infla antes de pegar (el aviso visible). */
	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float TiempoPreparar = 0.75f;

	/** Dano que aguanta antes de tambalearse (0 = nunca). */
	UPROPERTY(EditAnywhere, Category = "Monstruo")
	float Aguante = 110.f;

protected:
	virtual void LlenarDatosPorDefecto(UDatosEnemigoJE* Dd) const override;
	virtual void ActualizarCuerpo(float Dt) override;

private:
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
};
