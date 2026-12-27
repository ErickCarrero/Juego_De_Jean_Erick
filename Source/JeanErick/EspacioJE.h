#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EspacioJE.generated.h"

class USceneComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** El espacio que rodea la plataforma: cielo sin límite y objetos lejanos a su tamaño y distancia reales.
 *  Es solo imagen: no choca, no se replica y cada equipo lo dibuja por su cuenta. */
UCLASS(NotPlaceable, Transient)
class JEANERICK_API AEspacioJE : public AActor
{
	GENERATED_BODY()
public:
	AEspacioJE();
	static AEspacioJE* Crear(AActor* Plataforma);
	/** Altura y lado del carril de autos en cada X. Lo comparten los autos y las balizas. */
	static FVector Carril(double X, double Lado);
	/** Se dibuja solo con la cámara en la plataforma; desde los demás lugares queda oculto. */
	void Mostrar(bool bSi);
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
private:
	struct FCarguero { TWeakObjectPtr<UStaticMeshComponent> Pieza; FVector A, B; float Dura, Fase; };
	struct FRoca { TWeakObjectPtr<UStaticMeshComponent> Pieza; FVector Eje; float Rapidez; FQuat Base; };
	void Armar();
	UStaticMeshComponent* Poner(const TCHAR* Nombre, const FVector& Donde, const FRotator& Giro, float Escala, UMaterialInstanceDynamic* Material);
	UMaterialInstanceDynamic* Pintura(const TCHAR* Nombre);
	void TaparLoAjeno(bool bSi);
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Piezas;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Estacion;
	TArray<FCarguero> Cargueros;
	TArray<FRoca> Rocas;
	TArray<TWeakObjectPtr<AActor>> Ajenos;
	/** Atmósfera, nubes y niebla del mapa: aquí no hay aire. Vuelven al salir de la plataforma. */
	void QuitarAire(bool bQuitar);
	TArray<TWeakObjectPtr<USceneComponent>> Aire;
	FQuat EstacionBase = FQuat::Identity;
	float Reloj = 0.f, Revisar = 0.f;
	bool bVisible = true;
};
