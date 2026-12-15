// Animacion de Filo hecha en C++ (sin Animation Blueprint): quieto, caminar y correr mezclados por velocidad,
// salto, doble salto con voltereta, caida y aterrizaje; los ataques (montajes en "DefaultSlot") van encima y,
// si Filo se esta moviendo, solo mueven el torso y los brazos mientras las piernas siguen corriendo.
// Ademas se inclina hacia donde acelera (al arrancar, al frenar y en las curvas).
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "FiloAnimInstance.generated.h"

class UAnimSequence;

/** Proxy: aqui vive todo el estado; se actualiza y evalua en el hilo de animacion. */
struct FFiloAnimProxy : public FAnimInstanceProxy
{
	FFiloAnimProxy() = default;
	explicit FFiloAnimProxy(UAnimInstance* Instancia) : FAnimInstanceProxy(Instancia) {}

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual void Update(float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	enum class EModoAire : uint8 { Caida, Salto, Voltereta };

	void Muestra(const UAnimSequence* Seq, float Tiempo, bool bCiclo, FPoseContext& Salida) const;
	static void Mezclar(FPoseContext& A, FPoseContext& B, float PesoB);
	void PrepararHuesos(const FBoneContainer& Huesos);

	// Animaciones (las guarda la instancia para que no se borren).
	const UAnimSequence* Idle = nullptr;
	const UAnimSequence* Caminar = nullptr;
	const UAnimSequence* Correr = nullptr;
	const UAnimSequence* Saltar = nullptr;
	const UAnimSequence* DobleSalto = nullptr;
	const UAnimSequence* Caer = nullptr;
	const UAnimSequence* Aterrizar = nullptr;
	float DurCaminar = 0.933f;
	float DurCorrer = 0.533f;

	// Lo que se lee del personaje (hilo del juego).
	FVector VelMundo = FVector::ZeroVector;
	FVector VelMundoAntes = FVector::ZeroVector;
	float Velocidad = 0.f;
	float VelZ = 0.f;
	bool bEnAire = false;
	bool bConInput = false;
	int32 Saltos = 0;

	// Estado.
	FGraphTraversalCounter ContadorSlot;
	float PesoSlot = 0.f, PesoFuente = 1.f, PesoTotal = 0.f;
	float TIdle = 0.f;
	float Fase = 0.f;               // 0..1 del ciclo de caminar/correr (0 = pie derecho apoyando adelante)
	float PesoMov = 0.f, PesoCorrer = 0.f;
	float PesoAire = 0.f, PesoCaida = 0.f;
	EModoAire Modo = EModoAire::Caida;
	float TAire = 0.f, TSalto = 0.f, TVolt = 0.f, TCaer = 0.f;
	bool bAireAntes = false;
	int32 SaltosAntes = 0;
	float VelZAire = 0.f;
	float TAterriza = 10.f, FuerzaAterriza = 0.f;
	float PesoCapa = 0.f;           // 1 = las piernas siguen la locomocion durante un ataque
	FVector2D Inclina = FVector2D::ZeroVector;   // grados hacia donde se inclina (en el espacio de la malla)

	// Huesos.
	int32 SerieHuesos = INDEX_NONE;
	FCompactPoseBoneIndex HRoot = FCompactPoseBoneIndex(INDEX_NONE);
	FCompactPoseBoneIndex HPelvis = FCompactPoseBoneIndex(INDEX_NONE);
	FCompactPoseBoneIndex HColumna = FCompactPoseBoneIndex(INDEX_NONE);
	TArray<uint8> EsSuperior;       // por hueso compacto: 1 si cuelga de spine_01 (torso, brazos, cabeza)
};

UCLASS(Transient, NotBlueprintable)
class JEANERICK_API UFiloAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> Animaciones;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
