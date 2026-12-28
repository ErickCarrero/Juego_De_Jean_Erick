#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"

// PROVISIONAL. Viste al jugador con el modelo de Vado para mirarlo en el motor (-VadoQA). Todavía no es un personaje elegible.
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
		const bool bAro = Pieza(Cuerpo,TEXT("SM_VadoAro"),TEXT("spine_04"),FTransform(FMatrix(FVector(1,0,0),FVector(0,0,-1),FVector(0,1,0),FVector(0,-40,117))));
		UE_LOG(LogTemp,Display,TEXT("VADO_VISTA aguja=%d aro=%d ranuras=%d"),bAguja,bAro,Cuerpo->GetNumMaterials());
		return bAguja && bAro;
	}
}
