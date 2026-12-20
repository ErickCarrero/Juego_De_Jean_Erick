#include "CamaraVeta.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

void UCamaraVeta::Restaurar()
{
	for(auto& Par:Activas)
		if(auto* M=Par.Key.Get())
			if(Par.Value.IsValid() && M->GetMaterial(0)==Variantes.FindRef(Par.Value.Get()))
				M->SetMaterial(0,Par.Value.Get());
	Activas.Reset();
}

void UCamaraVeta::BeginDestroy()
{
	Restaurar();
	Super::BeginDestroy();
}

bool UCamaraVeta::ModifyCamera(float Dt,FMinimalViewInfo& Vista)
{
#if !UE_BUILD_SHIPPING
	if(FParse::Param(FCommandLine::Get(),TEXT("CamaraAntesQA"))) return false;
#endif
	auto* C=Cast<ACharacter>(GetViewTarget());
	auto* Brazo=C ? C->FindComponentByClass<USpringArmComponent>() : nullptr;
	if(!CameraOwner || !Brazo || !C->IsLocallyControlled() || C->GetController()!=CameraOwner->GetOwningPlayerController())
	{
		Restaurar();
		return false;
	}
	const FVector Foco=C->GetActorLocation()+FVector(0,0,42);
	const FVector Ojo=Brazo->IsCollisionFixApplied()?Brazo->GetUnfixedCameraPosition():Vista.Location;
	const FVector Eje=Ojo-Foco;
	if(Eje.SizeSquared()<100 || Eje.SizeSquared()>650.*650.) { Restaurar(); return false; }
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CamaraVeta),true,C);
	if(auto* Base=C->GetAttachParentActor()) Q.AddIgnoredActor(Base);
	TArray<UStaticMeshComponent*,TInlineAllocator<12>> Tapando;
	for(int32 I=0;I<12;++I)
	{
		FHitResult H;
		if(!C->GetWorld()->SweepSingleByChannel(H,Foco,Ojo,FQuat::Identity,ECC_Camera,
			FCollisionShape::MakeSphere(15.f),Q)) break;
		if(!H.GetComponent()) break;
		Q.AddIgnoredComponent(H.GetComponent());
		auto* M=Cast<UStaticMeshComponent>(H.GetComponent());
		if(!M || !M->IsVisible() || M->bHiddenInGame || !H.GetActor() || H.GetActor()->IsHidden()) continue;
		auto* Original=Activas.Contains(M)?Activas.FindRef(M).Get():M->GetMaterial(0);
		if(!Original) continue;
		if(!Variantes.Contains(Original))
		{
			const FString Nombre=Original->GetName()+TEXT("_Visor");
			const FString Ruta=TEXT("/Game/Minas/Visor/")+Nombre+TEXT(".")+Nombre;
			UMaterialInterface* Plantilla=nullptr;
			if(Original->GetPathName().StartsWith(TEXT("/Game/Minas/")) && FPackageName::DoesPackageExist(TEXT("/Game/Minas/Visor/")+Nombre))
				Plantilla=LoadObject<UMaterialInterface>(nullptr,*Ruta);
			Variantes.Add(Original,Plantilla?UMaterialInstanceDynamic::Create(Plantilla,this):nullptr);
		}
		auto* Mat=Variantes.FindRef(Original).Get();
		if(!Mat) continue;
		Mat->SetVectorParameterValue(TEXT("VisorLocalEye"),FLinearColor(Ojo.X,Ojo.Y,Ojo.Z));
		Mat->SetVectorParameterValue(TEXT("VisorTarget"),FLinearColor(Foco.X,Foco.Y,Foco.Z));
		if(!Activas.Contains(M))
		{
			Activas.Add(M,Original);
			M->SetMaterial(0,Mat);
		}
		Tapando.Add(M);
	}
	for(auto It=Activas.CreateIterator();It;++It)
	{
		auto* M=It.Key().Get();
		if(Tapando.Contains(M)) continue;
		if(M && It.Value().IsValid() && M->GetMaterial(0)==Variantes.FindRef(It.Value().Get()))
			M->SetMaterial(0,It.Value().Get());
		It.RemoveCurrent();
	}
	if(!Tapando.IsEmpty()) Vista.Location=Ojo;
	return false;
}
