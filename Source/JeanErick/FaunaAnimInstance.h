#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FaunaAnimInstance.generated.h"

class UAnimSequence;

/** Animación de la fauna sin Blueprint: mezcla los clips entre sí y lleva cada pata a su apoyo. */
UCLASS(Transient, NotBlueprintable)
class JEANERICK_API UFaunaAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	struct FCapa
	{
		UAnimSequence* Clip=nullptr;
		float T=0.f, Ritmo=1.f, Entrada=.1f, Alfa=1.f;
		bool bBucle=false;
	};
	struct FPata
	{
		FName Muslo, Tibia;            // Tibia vacía: pata de un solo hueso que se estira un poco
		FVector Punta=FVector::ZeroVector; // punta en la pose de referencia, espacio de la malla
		FVector Meta=FVector::ZeroVector;  // destino en el espacio de la malla
		float Peso=0.f;
	};
	TArray<FCapa> Capas;
	TArray<FPata> Patas;
	/** Giros añadidos tras los clips, en el espacio de la malla: seguir a alguien con la mirada. */
	TArray<TPair<FName,FQuat>> Giros;
	/** Empujón del golpe en el espacio de la malla (cm). El tórax, el cuello y la cabeza o la cola lo siguen con retraso. */
	FVector Empujon=FVector::ZeroVector;
	/** Cuánto se nota la cadena anterior. Menos cuando el clip de herida ya hace su parte. */
	float PesoCadena=1.f;
	/** Desvío de cada eslabón, en grados. */
	FVector Cadena[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};

	void Tocar(UAnimSequence* Clip,bool bBucle,float Entrada);
	/** Coloca el clip actual en un punto concreto, para los avisos de ataque. */
	void Situar(float Fraccion);
	/** Pasa a otro momento del mismo clip con una mezcla corta. No retrocede. */
	void Adelantar(float Segundos,float Entrada);
	float Momento() const { return Capas.IsEmpty() ? 0.f : Capas.Last().T; }
	float FraccionClip() const { return Capas.IsEmpty() || !Capas.Last().Clip ? 0.f : Capas.Last().T/FMath::Max(.01f,float(Capas.Last().Clip->GetPlayLength())); }
	void Velocidad(float R) { if(!Capas.IsEmpty()) Capas.Last().Ritmo=R; }

	virtual void NativeUpdateAnimation(float Dt) override;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* P) override;
private:
	FVector Impulso[3]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Vivos;
};
