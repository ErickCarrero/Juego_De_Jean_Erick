// Bloqueo de pies (foot locking) para el Animation Blueprint de Filo.
//
// Cuando la animacion apoya un pie (la bola del pie llega al piso y casi no se mueve en el mundo), el pie queda
// clavado en ese punto del mundo aunque la animacion lo siga moviendo: en las mezclas entre estados, al arrancar,
// al frenar, al girar en el sitio o al moverse de costado desde quieto. Cuando la animacion lo levanta (o se aleja
// demasiado), se suelta suave y vuelve a la animacion. Mueve los huesos ik_foot_l/ik_foot_r; despues tiene que ir un
// Leg IK que lleve las piernas hasta ellos. Clava solo en horizontal: la altura la siguen poniendo la animacion y el
// ajuste al terreno.

#pragma once

#include "CoreMinimal.h"
#include "BoneContainer.h"
#include "BoneControllers/AnimNode_SkeletalControlBase.h"
#include "CuerpoJE.h"
#include "PoseVado.h"
#include "AnimNode_BloqueoPies.generated.h"

USTRUCT(BlueprintInternalUseOnly)
struct JEANERICK_API FAnimNode_BloqueoPies : public FAnimNode_SkeletalControlBase
{
	GENERATED_BODY()

	/** Pie, bola del pie y hueso objetivo del IK, izquierdo. */
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference PieIzq;
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference BolaIzq;
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference ObjetivoIzq;
	/** Pie, bola del pie y hueso objetivo del IK, derecho. */
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference PieDer;
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference BolaDer;
	UPROPERTY(EditAnywhere, Category = "Pies")
	FBoneReference ObjetivoDer;

	/** El pie se apoya si la bola esta por debajo de esta altura (cm, en el espacio de la malla)... */
	UPROPERTY(EditAnywhere, Category = "Apoyo")
	float AltoApoyo = 2.f;
	/** ...y en el mundo se mueve a menos de esta velocidad (cm/s). Un pie que pasa rozando el piso va mucho mas rapido. */
	UPROPERTY(EditAnywhere, Category = "Apoyo")
	float VelocidadApoyo = 260.f;
	/** Se suelta si la animacion lo lleva a mas de esta distancia (cm) del punto clavado. */
	UPROPERTY(EditAnywhere, Category = "Apoyo")
	float DistanciaSoltar = 50.f;
	/** Segundos que tarda en volver a la animacion al soltarse. */
	UPROPERTY(EditAnywhere, Category = "Apoyo")
	float TiempoSoltar = 0.12f;
	/** Apagado en el aire y las volteretas. */
	UPROPERTY(EditAnywhere, Category = "Apoyo", meta = (PinShownByDefault))
	bool bActivo = true;
	UPROPERTY(EditAnywhere, Category = "Apoyo", meta = (PinShownByDefault))
	bool bRecolocar = false;
	UPROPERTY(EditAnywhere, Category = "Manos", meta = (PinShownByDefault))
	float CarreraLibre = 0.f;

	virtual bool HasPreUpdate() const override { return true; }
	virtual void PreUpdate(const UAnimInstance* Instancia) override;
	virtual void UpdateInternal(const FAnimationUpdateContext& Context) override;
	virtual void EvaluateSkeletalControl_AnyThread(FComponentSpacePoseContext& Output, TArray<FBoneTransform>& OutBoneTransforms) override;
	virtual void EvaluateComponentPose_AnyThread(FComponentSpacePoseContext& Output) override;
	virtual bool IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones) override;

private:
	virtual void InitializeBoneReferences(const FBoneContainer& RequiredBones) override;

	struct FPie
	{
		bool bClavado = false;
		bool bHayAnterior = false;
		FVector Clavo = FVector::ZeroVector;        // donde quedo clavada la bola (mundo)
		FVector Anterior = FVector::ZeroVector;     // donde la puso la animacion el cuadro anterior (mundo)
		float Soltando = 0.f;                       // 1 -> 0 mientras vuelve a la animacion
		bool bDespegueRapido = false;
		float Alzado = 0.f;                         // cm que se levanta el pie en vuelo al detenerse o caminar
		FVector Normal = FVector::UpVector;         // inclinacion del terreno (espacio de la malla)
		FVector Medido = FVector::ZeroVector;       // donde se midio ese terreno (espacio de la malla)
		FVector Plano = FVector::UpVector;          // inclinacion bajo el cuerpo (espacio de la malla)
		float Suelo = 0.f;                          // altura del terreno bajo el pie (espacio de la malla)
		FVector DesfaseAlSoltar = FVector::ZeroVector;
	};
	FPie Pies[2];
	FPoseVado Vado;
	FCuerpoJE Cuerpo;
	int32 PieEnPaso = INDEX_NONE;
	float TiempoPaso = 0.f;
	float DuracionPaso = .205f;
	float AlturaPaso = 7.f;
	FBoneReference Codo, Mano, Nudillo, Dedo, CodoDer, ManoDer, DedoDer;
	FBoneReference Hombro, HombroDer;
	bool bFilo = false;
	bool bEspada = false;     // la izquierda sostiene el mango: conserva la muñeca del clip
	bool bPasoBajo = false;   // al detenerse y al caminar, el pie en vuelo necesita altura
	FBoneReference Torso, Pulgar, Ancla;
	// Brazo del arco: porte, muñeca y dedos (ArcoVisualJE::Sujetar).
	TMap<FName,FBoneReference> BrazoArco;
	bool bArcoListo = false;
	// Amplitud, fase de la zancada filtrada y arrastre del peso en la muñeca.
	float PasoArco=0.f, VaivenArco=0.f, InerciaArco=0.f, RespiracionArco=0.f;
	float MetaArco[3] = {0,0,0}, PesoArco[3] = {0,0,0};
	FVector Blanco = FVector::ZeroVector;
	FQuat GiroArco = FQuat::Identity;
	bool bApunta = false;
	bool bCarga=false;
	int32 Manos=0;
	float Ajuste=0;
	float PesoDer=0;
	float PesoCarga=0;
	// Cocina: punto y dirección de los dedos de cada mano.
	FVector PuntoFaena[2]={FVector::ZeroVector,FVector::ZeroVector}, DedosFaena[2]={FVector::ForwardVector,FVector::ForwardVector};
	float PesoFaena[2]={0,0};
	bool bFaenaLocal[2]={false,false};
	float Dt = 0.f;
};
