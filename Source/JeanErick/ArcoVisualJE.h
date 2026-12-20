#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"

// Mismo espacio de personaje para la partida y el visor de selección.
namespace ArcoVisualJE
{
	inline FVector Empunadura(const USkeletalMeshComponent& M)
	{
		return FMath::Lerp(M.GetSocketLocation(TEXT("middle_01_l")),M.GetSocketLocation(TEXT("thumb_03_l")),.49);
	}

	inline FQuat Reposo(FVector Mano,FVector Pecho,FVector Izquierda)
	{
		const FVector Radial=(Mano-Pecho).GetSafeNormal2D(UE_SMALL_NUMBER,Izquierda);
		const FVector Tangente=FVector::CrossProduct(FVector::UpVector,Radial);
		const FVector Eje=(FVector::UpVector+Tangente*.66).GetSafeNormal();
		return FRotationMatrix::MakeFromZX(Eje,Tangente).ToQuat();
	}

	inline FVector DagaEnCintura(const USkeletalMeshComponent& M,FRotator R)
	{
		return M.GetSocketLocation(TEXT("pelvis"))+R.RotateVector(FVector(-8,18,0));
	}

	inline FVector Nudo(FVector Centro,FRotator Giro) { return Centro-Giro.Vector()*9.; }
	inline FVector Punta(FVector Centro,FRotator Giro,bool Superior)
	{
		return Centro+Giro.RotateVector(FVector(-9,0,Superior ? 78 : -78));
	}
}
