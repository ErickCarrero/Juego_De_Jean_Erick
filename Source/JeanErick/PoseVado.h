#pragma once

#include "Animation/AnimSequence.h"
#include "BoneContainer.h"
#include <atomic>
#include "UObject/StrongObjectPtr.h"

struct FComponentSpacePoseContext;
class UAnimInstance;
class UKitFilo;

// Capa de locomocion de Vado: su espera y su carrera sustituyen a las de Filo dentro de FAnimNode_BloqueoPies, antes del
// bloqueo y del Foot IK. Asi no hace falta otro Animation Blueprint. Los montajes conservan el torso (o el cuerpo entero).
struct FPoseVado
{
	void Preparar(const UAnimInstance* Anim,const UKitFilo* Kit);
	void Avanzar(float Dt);
	void Mezclar(FComponentSpacePoseContext& Pose);
	bool Activa() const { return bVado; }
	/** Veces que se mezclo la pose. Con Filo o Archer no debe subir. */
	static JEANERICK_API std::atomic<int32> Mezclas;

private:
	TStrongObjectPtr<UAnimSequence> Quieto, Carrera;
	bool bVado=false;
	float MetaQuieto=0, MetaCarrera=0, Ritmo=1, Torso=1, Piernas=1;
	float PesoQuieto=0, PesoCarrera=0;
	double TiempoQuieto=0, TiempoCarrera=0;
	FVector Pelvis=FVector::ZeroVector;
	/** 0 raiz y objetivos del IK (no se tocan), 1 piernas, 2 torso. */
	TArray<uint8> Zona;
	uint16 Serie=MAX_uint16;
};
