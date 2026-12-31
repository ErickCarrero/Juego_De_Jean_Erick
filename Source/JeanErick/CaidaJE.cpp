#include "CaidaJE.h"

#include "Components/SkeletalMeshComponent.h"
#include "CuerpoJE.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"

void FCaidaJE::Avanzar(ACharacter* C,UPhysicsAsset* Fisica,bool bMuerto,const FVector& Empuje,float Dt)
{
	if(!bMuerto)
	{
		Edad=0.f;
		bIntentada=false;
		if(Activa()) Terminar();
		return;
	}
	Edad+=Dt;
	// El primer instante es del clip: marca el golpe y dobla las rodillas.
	if(!bIntentada && Edad>.24f)
	{
		bIntentada=true;
		Empezar(C,Fisica,Empuje);
	}
	if(auto* A=Motores.Get()) A->SetStrengthMultiplyer(FMath::Lerp(1.f,.06f,FMath::SmoothStep(.3f,1.f,Edad)));
}

void FCaidaJE::Empezar(ACharacter* C,UPhysicsAsset* Fisica,const FVector& Empuje)
{
	auto* M=C ? C->GetMesh() : nullptr;
	if(!M || !Fisica || FCuerpoJE::Caida()<=0.f || !M->GetSkeletalMeshAsset()) return;
	const FName Raiz(TEXT("pelvis"));
	if(M->GetBoneIndex(Raiz)==INDEX_NONE) return;
	Malla=M;
	Padre=M->GetAttachParent();
	Relativa=M->GetRelativeTransform();
	FisicaPrevia=M->PhysicsAssetOverride;
	Perfil=M->GetCollisionProfileName();
	Respuestas=M->GetCollisionResponseToChannels();
	Tipo=M->GetCollisionObjectType();
	Choque=M->GetCollisionEnabled();

	M->SetPhysicsAsset(Fisica);
	// Solo tropieza con el escenario: no empuja a nadie, no tapa disparos y no toca su propia capsula.
	M->SetCollisionObjectType(ECC_PhysicsBody);
	M->SetCollisionResponseToAllChannels(ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
	M->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
	M->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);

	// PA_Mannequin mide lo que el maniqui. Cada articulacion pasa a estar donde la tiene este personaje: sin esto la columna de Brasa se
	// estiraba y las piernas de Giro se encogian al soltar el cuerpo.
	// Con el cuerpo ya creado el motor espera centimetros del mundo, por eso no se quita la escala de la malla.
	for(FConstraintInstance* J:M->Constraints)
	{
		if(!J || M->GetBoneIndex(J->ConstraintBone1)==INDEX_NONE || M->GetBoneIndex(J->ConstraintBone2)==INDEX_NONE) continue;
		const FTransform Hijo=M->GetSocketTransform(J->ConstraintBone1), Base=M->GetSocketTransform(J->ConstraintBone2);
		J->SetRefPosition(EConstraintFrame::Frame2,Base.InverseTransformPositionNoScale(Hijo.TransformPosition(J->GetRefFrame(EConstraintFrame::Frame1).GetLocation())));
	}

	auto* A=NewObject<UPhysicalAnimationComponent>(C);
	A->RegisterComponent();
	A->SetSkeletalMeshComponent(M);
	FPhysicalAnimationData D;
	D.bIsLocalSimulation=true;
	D.OrientationStrength=900.f;
	D.AngularVelocityStrength=90.f;
	A->ApplyPhysicalAnimationSettingsBelow(Raiz,D,false);
	Motores=A;

	M->SetAllBodiesBelowSimulatePhysics(Raiz,true,true);
	M->SetAllBodiesBelowPhysicsBlendWeight(Raiz,1.f,false,true);
	if(!Empuje.IsNearlyZero())
	{
		M->AddImpulseToAllBodiesBelow(Empuje*.5,Raiz,true,true);
		M->AddImpulseToAllBodiesBelow(Empuje*.7,TEXT("spine_03"),true,true);
	}
}

void FCaidaJE::Terminar()
{
	if(auto* A=Motores.Get()) A->DestroyComponent();
	Motores.Reset();
	if(auto* M=Malla.Get())
	{
		M->SetAllBodiesPhysicsBlendWeight(0.f);
		M->SetAllBodiesSimulatePhysics(false);
		// Al soltar la cadera el motor separa la malla de la capsula: vuelve a su sitio exacto.
		if(auto* P=Padre.Get(); P && M->GetAttachParent()!=P) M->AttachToComponent(P,FAttachmentTransformRules::KeepWorldTransform);
		M->SetRelativeTransform(Relativa,false,nullptr,ETeleportType::ResetPhysics);
		M->SetPhysicsAsset(FisicaPrevia.Get());
		if(Perfil!=UCollisionProfile::CustomCollisionProfileName) M->SetCollisionProfileName(Perfil);
		else
		{
			M->SetCollisionObjectType(Tipo);
			M->SetCollisionResponseToChannels(Respuestas);
		}
		if(M->GetCollisionEnabled()!=Choque) M->SetCollisionEnabled(Choque);
	}
	Malla.Reset();
	FisicaPrevia.Reset();
}
