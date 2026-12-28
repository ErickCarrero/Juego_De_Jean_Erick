#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// PROVISIONAL. Viste al jugador con el modelo de Vado para mirarlo en el motor (-VadoQA). Todavía no es un personaje elegible.
// Con -VadoPose se queda en su reposo, con el Aro apoyado en el suelo. Con -VadoCorre repite su carrera, con el Aro en la espalda.
namespace VistaVado
{
	// Coloca una pieza respecto a un hueso con la transformación que tenía en Blender sobre la pose de referencia.
	inline bool Pieza(USkeletalMeshComponent* Cuerpo, const TCHAR* Nombre, FName Hueso, const FTransform& EnCuerpo)
	{
		auto* Malla = LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Vado/%s.%s"),Nombre,Nombre));
		const FReferenceSkeleton& Esq = Cuerpo->GetSkeletalMeshAsset()->GetRefSkeleton();
		const int32 Indice = Esq.FindBoneIndex(Hueso);
		if (!Malla || Indice==INDEX_NONE) return false;
		FTransform Ref = FTransform::Identity;
		for (int32 I=Indice;I!=INDEX_NONE;I=Esq.GetParentIndex(I)) Ref = Ref*Esq.GetRefBonePose()[I];
		auto* M = NewObject<UStaticMeshComponent>(Cuerpo->GetOwner());
		M->SetStaticMesh(Malla);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(Cuerpo,Hueso);
		M->SetRelativeTransform(EnCuerpo.GetRelativeTransform(Ref));
		M->RegisterComponent();
		return true;
	}

	inline bool Vestir(USkeletalMeshComponent* Cuerpo)
	{
		auto* Modelo = LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Personajes/Vado/SKM_Vado.SKM_Vado"));
		if (!Modelo) return false;
		Cuerpo->ClearMorphTargets();
		Cuerpo->SetSkeletalMeshAsset(Modelo);
		Cuerpo->EmptyOverrideMaterials();
		// Ejes del visor y del enganche que escribe Arte/Vado/vado.py, con la Y cambiada de signo como en el importador.
		const FTransform Visor(FMatrix(FVector(.9982,.0598,.0018),FVector(0,.03,-.9996),FVector(-.0599,.9978,.0299),FVector(-1.54,23.19,175.17)));
		const bool bAguja = Pieza(Cuerpo,TEXT("SM_VadoAguja"),TEXT("head"),FTransform(FRotator(0.f,25.f,0.f))*Visor);
		auto* Reposo = FParse::Param(FCommandLine::Get(),TEXT("VadoPose")) ? LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Vado/Vado_Reposo.Vado_Reposo")) : nullptr;
		auto* Carrera = !Reposo && FParse::Param(FCommandLine::Get(),TEXT("VadoCorre")) ? LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Personajes/Vado/Vado_Carrera.Vado_Carrera")) : nullptr;
		if (auto* Clip = Reposo ? Reposo : Carrera) { Cuerpo->PlayAnimation(Clip,true); Cuerpo->AddRelativeLocation(FVector(0,0,-3.2f)); } // Sin el bloqueo de pies, la capsula y la malla lo dejan 3 cm en el aire.
		// ARO de Arte/Vado/postura.py, respecto a la raíz.
		const FTransform EnSuelo(FMatrix(FVector(0.99452,-0.10453,0),FVector(-0.0027363,-0.026034,-0.99966),FVector(0.10449,0.99418,-0.026177),FVector(-70,12,53.6)));
		const bool bAro = Reposo ? Pieza(Cuerpo,TEXT("SM_VadoAro"),TEXT("root"),EnSuelo) : Pieza(Cuerpo,TEXT("SM_VadoAro"),TEXT("spine_04"),FTransform(FMatrix(FVector(1,0,0),FVector(0,0,-1),FVector(0,1,0),FVector(0,-40,117))));
		UE_LOG(LogTemp,Display,TEXT("VADO_VISTA aguja=%d aro=%d reposo=%d carrera=%d ranuras=%d malla=%s capsula=%.1f"),bAguja,bAro,Reposo!=nullptr,Carrera!=nullptr,Cuerpo->GetNumMaterials(),*Cuerpo->GetRelativeLocation().ToString(),Cuerpo->GetOwner()->GetSimpleCollisionHalfHeight());
		return bAguja && bAro;
	}
}
