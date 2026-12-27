// La nave del jugador vista desde afuera: la que despega, viaja y aterriza en los planetas.
// Hecha con formas simples (casco azul marino, franjas de cobre, luces turquesa como el interior).
// +X es la nariz (cabina); la rampa baja por detras (-X), igual que la escotilla del interior.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NaveExterior.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMesh;

UCLASS()
class JEANERICK_API ANaveExterior : public AActor
{
	GENERATED_BODY()

public:
	ANaveExterior();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 0 = motores apagados, 1 = empuje maximo (llamas largas y luz fuerte). */
	void FijarEmpuje(float Valor);
	/** 0 = rampa cerrada, 1 = rampa apoyada en el piso. */
	void FijarRampa(float Valor);
	/** 0 = patas guardadas (en vuelo), 1 = patas abajo (aterrizada). */
	void FijarPatas(float Valor);
	/** Con colision (aterrizada en un planeta) o sin ella (escena del salto). */
	void FijarColision(bool bSi);

	/** Pie de la rampa (en el mundo), donde baja o sube el jugador. */
	FVector PieRampa() const;
	/** El punto está sobre la rampa abierta, de la punta al portón. */
	bool EnRampa(const FVector& Punto) const;
	/** El punto está arriba de la rampa, contra el portón: desde ahí se entra andando. */
	bool EnPorton(const FVector& Punto) const;

	static constexpr float Largo = 2300.f;
	static constexpr float Ancho = 1000.f;
	/** Altura del piso de la nave sobre el suelo, con las patas abajo. */
	static constexpr float AlturaPiso = 170.f;

private:
	UInstancedStaticMeshComponent* Lote(const TCHAR* Nombre, UStaticMesh* Malla, USceneComponent* Padre, const FLinearColor& Color,
		float Brillo, float Metal, float Rugosidad, const TCHAR* Material = TEXT("MI_Nave_Grafito"));
	void Armar();
	/** Aspecto de la primera nave. false si faltan sus modelos. */
	bool ArmarReparto();
	/** Techo de la nave de reparto: solo colisión, a la altura de lo que se ve. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Techo;
public:
	/** Pone la piel del nivel actual. Se puede repetir: quita la anterior y conserva pivotes, colisiones y llamas. */
	void Vestir();
private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieles;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Letras;
	bool bLetrasEnIngles = false;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;
	UPROPERTY()
	TObjectPtr<USceneComponent> Cuerpo;
	UPROPERTY()
	TObjectPtr<USceneComponent> Bisagra;
	UPROPERTY()
	TObjectPtr<USceneComponent> Patas;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Lotes;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Casco;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CascoClaro;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cobre;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> CobreCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Grafito;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> GrafitoCil;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Vidrio;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Guia;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Toberas;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Llamas;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> RampaCasco;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> RampaGuia;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> PatasMetal;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatLlamas;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatToberas;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatGuia;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> LucesMotor;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> LuzRampa;

	TArray<FTransform> LlamasBase;
	float Empuje = 0.f;
	float Rampa = 0.f;
	float Tiempo = 0.f;
};
