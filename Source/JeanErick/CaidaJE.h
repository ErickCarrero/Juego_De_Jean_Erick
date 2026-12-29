#pragma once

#include "CoreMinimal.h"

class ACharacter;
class USkeletalMeshComponent;
class UPhysicalAnimationComponent;
class UPhysicsAsset;

/**
 * Caida fisica del jugador al morir. El clip de muerte solo trae el arranque de la caida: tras el todo el cuerpo pasa a fisica, con
 * motores que imitan la pose del clip y van perdiendo fuerza. Es solo aspecto: la capsula, la vida y el tiempo de reaparicion no cambian.
 * Se regula con je.Cuerpo.Caida (0 la apaga). Usa PA_Mannequin, porque los cinco personajes comparten ese esqueleto.
 */
struct FCaidaJE
{
	/** Llamar cada cuadro. Empieza al morir y devuelve la malla a su estado al revivir. */
	void Avanzar(ACharacter* C,UPhysicsAsset* Fisica,bool bMuerto,const FVector& Empuje,float Dt);
	bool Activa() const { return Malla.IsValid(); }

private:
	void Empezar(ACharacter* C,UPhysicsAsset* Fisica,const FVector& Empuje);
	void Terminar();

	TWeakObjectPtr<USkeletalMeshComponent> Malla;
	TWeakObjectPtr<UPhysicalAnimationComponent> Motores;
	TWeakObjectPtr<UPhysicsAsset> FisicaPrevia;
	TWeakObjectPtr<USceneComponent> Padre;
	FTransform Relativa;
	FName Perfil;
	FCollisionResponseContainer Respuestas;
	TEnumAsByte<ECollisionChannel> Tipo=ECC_Pawn;
	TEnumAsByte<ECollisionEnabled::Type> Choque=ECollisionEnabled::NoCollision;
	float Edad=0.f;
	bool bIntentada=false;
};
