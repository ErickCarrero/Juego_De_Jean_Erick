#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EspejoJE.generated.h"

class UPlanarReflectionComponent;

/**
 * Reflejo planar de una superficie horizontal (piso de la tienda, agua de la gruta).
 * Dibuja la escena otra vez, así que solo trabaja con la cámara dentro de su zona, con un jugador en pantalla y
 * fuera del perfil Rendimiento. -SinEspejos lo apaga para comparar.
 */
UCLASS(NotBlueprintable)
class JEANERICK_API AEspejoJE : public AActor
{
	GENERATED_BODY()
public:
	AEspejoJE();

	/** Centro del plano en el espacio de Dueno. Medida en cm. Alto: hasta dónde llega la zona sobre el plano. */
	static AEspejoJE* Crear(AActor* Dueno,FVector Centro,FVector2D Medida,float Alto,float Alcance,float Ondas);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<UPlanarReflectionComponent> Reflejo;
	FVector2D Media=FVector2D::ZeroVector;
	float AltoZona=0.f;
	bool bActivo=false;
	void Activar(bool Si);
	void QuitarPlanos();
};
