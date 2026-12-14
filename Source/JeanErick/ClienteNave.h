// Cliente NPC de la tienda: entra a la nave, busca algo en los exhibidores,
// lo lleva al mostrador, espera a que le cobres y se va.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ClienteNave.generated.h"

class ANaveTiendaBlockout;
class AMuestraVendible;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInterface;

UCLASS(NotPlaceable)
class JEANERICK_API AClienteNave : public AActor
{
	GENERATED_BODY()

public:
	AClienteNave();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Iniciar(ANaveTiendaBlockout* InNave, const FString& Especie, const FString& InPrefiere, UMaterialInterface* Piel);

	bool EsperandoCobro() const { return Estado == EEstado::Esperando; }
	/** La tienda ya le cobro: se lleva la compra y se va. */
	void Cobrado();

	FString NombreEspecie;
	FString Prefiere;
	int32 Precio = 0;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cuerpo;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Cabeza;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoIzq;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> OjoDer;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Globo;

private:
	enum class EEstado : uint8 { Caminando, Mirando, Esperando };
	enum class EMeta : uint8 { Entrar, Exhibidor, Mostrador, Salir };

	void Decir(const FString& Texto, float Segundos = 2.5f);
	void Llegar();
	void Irse();

	TWeakObjectPtr<ANaveTiendaBlockout> Nave;
	TWeakObjectPtr<AMuestraVendible> Compra;
	TArray<FVector> Ruta;
	int32 Paso = 0;
	EEstado Estado = EEstado::Caminando;
	EMeta Meta = EMeta::Entrar;
	int32 Exhibidor = INDEX_NONE;
	float Espera = 0.f;
	float TiempoGlobo = 0.f;
	float Fase = 0.f;
	float Velocidad = 190.f;
};
