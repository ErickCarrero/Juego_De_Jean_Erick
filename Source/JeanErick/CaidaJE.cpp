#include "CaidaJE.h"

#include "Components/SkeletalMeshComponent.h"
#include "CuerpoJE.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"

void FCaidaJE::Avanzar(ACharacter* C,UPhysicsAsset* Fisica,bool bMuerto,bool bPiernasPropias,const FVector& Empuje,float Dt)
{
	if(!bMuerto)
	{
		bVista=false;
		if(Activa()) Terminar();
		return;
	}
	if(!bVista)
	{
		bVista=true;
		Empezar(C,Fisica,bPiernasPropias,Empuje);
	}
	auto* M=Malla.Get();
	if(!M) return;
	Edad+=Dt;
	// Entra poco a poco: los primeros cuadros son de la animacion, que ya marca el golpe.
	M->SetAllBodiesBelowPhysicsBlendWeight(Raiz,FMath::SmoothStep(.02f,.22f,Edad)*FCuerpoJE::Caida(),false,false);
	if(auto* A=Motores.Get()) A->SetStrengthMultiplyer(FMath::Lerp(1.f,.1f,FMath::SmoothStep(.25f,1.1f,Edad)));
}

void FCaidaJE::Empezar(ACharacter* C,UPhysicsAsset* Fisica,bool bPiernasPropias,const FVector& Empuje)
{
	auto* M=C ? C->GetMesh() : nullptr;
	if(!M || !Fisica || FCuerpoJE::Caida()<=0.f || !M->GetSkeletalMeshAsset()) return;
	// Las piernas de Giro son mas largas que las del cuerpo fisico: las suyas siguen la animacion.
	Raiz=bPiernasPropias ? FName(TEXT("spine_01")) : FName(TEXT("pelvis"));
	if(M->GetBoneIndex(Raiz)==INDEX_NONE) return;
	Malla=M;
	Edad=0.f;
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

	auto* A=NewObject<UPhysicalAnimationComponent>(C);
	A->RegisterComponent();
	A->SetSkeletalMeshComponent(M);
	FPhysicalAnimationData D;
	D.bIsLocalSimulation=true;
	D.OrientationStrength=900.f;
	D.AngularVelocityStrength=90.f;
	A->ApplyPhysicalAnimationSettingsBelow(Raiz,D,false);
	Motores=A;

	M->SetAllBodiesBelowSimulatePhysics(Raiz,true,false);
	M->SetAllBodiesBelowPhysicsBlendWeight(Raiz,0.f,false,false);
	if(!Empuje.IsNearlyZero()) M->AddImpulseToAllBodiesBelow(Empuje,TEXT("spine_03"),true,true);
}

void FCaidaJE::Terminar()
{
	if(auto* A=Motores.Get()) A->DestroyComponent();
	Motores.Reset();
	if(auto* M=Malla.Get())
	{
		M->SetAllBodiesPhysicsBlendWeight(0.f);
		M->SetAllBodiesSimulatePhysics(false);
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
