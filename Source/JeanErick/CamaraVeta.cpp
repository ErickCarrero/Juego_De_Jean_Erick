#include "CamaraVeta.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

bool UCamaraVeta::ModifyCamera(float Dt,FMinimalViewInfo& Vista)
{
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("CamaraAntesQA"))) return false;
#endif
	auto* C=Cast<ACharacter>(GetViewTarget());
	if(!CameraOwner || !C || !C->IsLocallyControlled() || C->GetController()!=CameraOwner->GetOwningPlayerController())
	{
		Objetivo.Reset();
		return false;
	}
	const FVector Foco=C->GetActorLocation()+FVector(0,0,42);
	const FVector Eje=Vista.Location-Foco;
	const float Largo=Eje.Size();
	if(Largo<5.f || Largo>650.f){ Objetivo.Reset(); return false; }
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CamaraVeta),true,C);
	if(auto* Base=C->GetAttachParentActor()) Q.AddIgnoredActor(Base);
	FHitResult H;
	// Segunda consulta sobre triángulos visibles. El brazo original sigue resolviendo el choque simple.
	bool Tapa=C->GetWorld()->SweepSingleByChannel(H,Foco,Vista.Location,FQuat::Identity,ECC_Camera,
		FCollisionShape::MakeSphere(15.f),Q);
	// Si el hombro roza la pared al iniciar el barrido, comprobar la línea central.
	if(Tapa && H.bStartPenetrating)
		Tapa=C->GetWorld()->LineTraceSingleByChannel(H,Foco,Vista.Location,ECC_Camera,Q) && !H.bStartPenetrating;
	const float Limite=Tapa ? FMath::Max(0.f,H.Distance-2.f) : Largo;
	if(Objetivo.Get()!=C || CameraOwner->bGameCameraCutThisFrame) Separacion=Limite;
	else if(Limite<Separacion) Separacion=Limite;
	else Separacion=FMath::FInterpTo(Separacion,Limite,Dt,11.f);
	Objetivo=C;
	if(Largo-Separacion>.1f) Vista.Location=Foco+Eje*(Separacion/Largo);
	return false;
}
