#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "ReferenceSkeleton.h"

// Vado, el navegante de niebla (PROVISIONAL). Cifras y piezas compartidas entre el combate, el HUD y la ficha.
namespace VadoJE
{
	constexpr float Golpe[3]={40.f,40.f,75.f};
	constexpr float AlcanceGolpe=900.f;
	constexpr float DanoCierre=60.f;
	constexpr float AlcanceCierre=1000.f;
	constexpr float AturdeCierre=1.6f;
	constexpr float RecargaCierre=6.f;
	constexpr float DanoCaida=90.f;
	constexpr float RadioCaida=300.f;
	constexpr float AlcanceCaida=1400.f;
	constexpr float RecargaCaida=8.f;
	constexpr float Desvio=1.5f;
	constexpr float RecargaDesvio=8.f;
	/** Paso doble no caduca ni tiene alcance. Solo una pausa corta entre pulsaciones y sitio para que los dos marcos no se pisen. */
	constexpr float PausaPuerta=.5f;
	constexpr float SeparaPuerta=300.f;
	/** En la practica, para siempre: se cierran con C, al morir, al viajar o al cambiar de personaje. */
	constexpr float VidaPuerta=1.e6f;
	/** Tamano de la puerta: el aro mide un metro a escala 1. */
	constexpr float TamPuerta=2.6f;	// 1,4 veces Vado, como en la lamina
	constexpr float DanoCruce=140.f;
	constexpr float RadioCruce=320.f;
	constexpr float AlcanceCruce=1400.f;
	constexpr float RecargaCruce=14.f;
	/** Duracion de Niebla: invulnerable y sin cuerpo, pero la capsula sigue chocando. */
	constexpr float Niebla=.3f;
	constexpr float RecargaNiebla=1.f;
	/** Alcance de la pasiva Rumbo. */
	constexpr float Rumbo=14000.f;

	inline UStaticMesh* Malla(const TCHAR* Nombre)
	{
		return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Personajes/Vado/%s.%s"),Nombre,Nombre));
	}

	/** Pasa un sitio medido en Blender sobre la pose de referencia al espacio de un hueso. */
	inline FTransform EnHueso(const USkeletalMesh* Cuerpo,FName Hueso,const FTransform& EnCuerpo)
	{
		FTransform Ref=FTransform::Identity;
		if(!Cuerpo) return Ref;
		const FReferenceSkeleton& Esq=Cuerpo->GetRefSkeleton();
		for(int32 I=Esq.FindBoneIndex(Hueso);I!=INDEX_NONE;I=Esq.GetParentIndex(I)) Ref=Ref*Esq.GetRefBonePose()[I];
		return EnCuerpo.GetRelativeTransform(Ref);
	}

	// Ejes que escriben Arte/Vado/vado.py y postura.py, con la Y cambiada de signo como en el importador.
	/** Centro del visor. La aguja gira sobre su Z. */
	inline FTransform Visor() { return FTransform(FMatrix(FVector(.9982,.0598,.0018),FVector(0,.03,-.9996),FVector(-.0599,.9978,.0299),FVector(-1.54,23.19,175.17))); }
	/** El Aro colgado en la espalda (spine_04). */
	inline FTransform EnEspalda() { return FTransform(FMatrix(FVector(1,0,0),FVector(0,0,-1),FVector(0,1,0),FVector(0,-40,117))); }
	/** El Aro apoyado en el suelo, bajo la mano (root). Solo con Vado_Reposo. */
	inline FTransform EnSuelo() { return FTransform(FMatrix(FVector(.99452,-.10453,0),FVector(-.0027363,-.026034,-.99966),FVector(.10449,.99418,-.026177),FVector(-70,12,53.6))); }
}
