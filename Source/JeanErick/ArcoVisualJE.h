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
		// La cuerda queda detrás de la mano: se abre hacia fuera para no cruzar el antebrazo.
		return FRotationMatrix::MakeFromZX(Eje,Tangente*.82-Radial*.57).ToQuat();
	}

	inline FVector DagaEnCintura(const USkeletalMeshComponent& M,FRotator R)
	{
		return M.GetSocketLocation(TEXT("pelvis"))+R.RotateVector(FVector(-8,18,0));
	}

	// Iguales a CUERDA y ALTO en Arte/Archer/Arco/arco.py. Las palas quedan delante de esta recta.
	constexpr double Cuerda=15.5, Alto=78.;
	inline FVector Nudo(FVector Centro,FRotator Giro) { return Centro-Giro.Vector()*Cuerda; }
	inline FVector Punta(FVector Centro,FRotator Giro,bool Superior)
	{
		return Centro+Giro.RotateVector(FVector(-Cuerda,0,Superior ? Alto : -Alto));
	}
}
