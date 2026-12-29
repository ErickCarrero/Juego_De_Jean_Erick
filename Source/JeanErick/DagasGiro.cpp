#include "DagasGiro.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Giro.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DagasGiro)

UDagasGiro::UDagasGiro()
{
	PrimaryComponentTick.bCanEverTick=true;
	PrimaryComponentTick.bStartWithTickEnabled=false;
}

void UDagasGiro::Montar(UStaticMeshComponent* Izquierda,UStaticMeshComponent* Derecha)
{
	UStaticMeshComponent* Mangos[2]={Izquierda,Derecha};
	auto* Energia=GiroJE::Daga(TEXT("SM_Dagger_Energy"));
	auto* Velo=GiroJE::Daga(TEXT("SM_Dagger_Aura"));
	auto* Cinta=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/Personajes/Giro/Daga/FX_Dagger_Trail.FX_Dagger_Trail"));
	auto* Dueno=GetOwner();
	for(int32 I=0;I<2;++I)
	{
		if(Hoja[I] || !Mangos[I] || !Energia || !Velo || !Dueno) continue;
		auto Cuelga=[&](UStaticMesh* Malla)
		{
			auto* P=NewObject<UStaticMeshComponent>(Dueno);
			P->SetStaticMesh(Malla);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCanEverAffectNavigation(false);
			P->SetCastShadow(false);
			P->SetupAttachment(Mangos[I]);
			P->RegisterComponent();
			for(int32 M=0;M<P->GetNumMaterials();++M) if(auto* D=P->CreateDynamicMaterialInstance(M)) Luces.Add(D);
			return P;
		};
		Hoja[I]=Cuelga(Energia);
		Aura[I]=Cuelga(Velo);
		if(!Cinta) continue;
		auto* N=NewObject<UNiagaraComponent>(Dueno);
		N->SetAutoActivate(false);
		N->SetAsset(Cinta);
		N->SetupAttachment(Hoja[I],TEXT("Socket_TrailBase"));
		N->RegisterComponent();
		const FTransform Base=Hoja[I]->GetSocketTransform(TEXT("Socket_TrailBase"),RTS_Component), Fin=Hoja[I]->GetSocketTransform(TEXT("Socket_TrailTip"),RTS_Component);
		N->SetVariableVec3(TEXT("User.TrailSpan"),Base.InverseTransformPosition(Fin.GetLocation()));
		Estela[I]=N;
	}
	Alfa=Resta=0;
	bActivo=bMantenido=false;
	bTraza=true;
	Trazar(false);
	Pintar();
	Ver(true);
}

void UDagasGiro::Ver(bool Si)
{
	for(int32 I=0;I<2;++I)
	{
		if(Hoja[I]) Hoja[I]->SetVisibility(Si);
		if(Aura[I]) Aura[I]->SetVisibility(Si);
		if(Estela[I]) { Estela[I]->SetVisibility(Si); if(!Si) Estela[I]->DeactivateImmediate(); }
	}
	if(!Si) bTraza=false;
}

void UDagasGiro::Trazar(bool Si)
{
	if(Si==bTraza) return;
	bTraza=Si;
	for(auto& N:Estela) if(N) { if(Si) N->Activate(false); else N->Deactivate(); }
}

void UDagasGiro::Animar(float Fase,float Brio)
{
	for(auto& M:Luces) if(M)
	{
		M->SetScalarParameterValue(TEXT("Fase"),Fase);
		M->SetScalarParameterValue(TEXT("Brio"),Brio);
	}
}

FVector UDagasGiro::Punta(int32 Mano) const
{
	return Hoja[Mano] ? Hoja[Mano]->GetSocketLocation(TEXT("Socket_TrailTip")) : GetOwner()->GetActorLocation();
}

void UDagasGiro::SetDaggerPowerUpState(bool bPowerUp)
{
	bActivo=bPowerUp;
	bMantenido=false;
	Resta=bPowerUp ? DuraPoder : 0.f;
	SetComponentTickEnabled(true);
}

void UDagasGiro::Mantener(bool Si)
{
	SetDaggerPowerUpState(Si);
	bMantenido=Si;
}

void UDagasGiro::TickComponent(float Dt,ELevelTick Tipo,FActorComponentTickFunction* Funcion)
{
	Super::TickComponent(Dt,Tipo,Funcion);
	if(bActivo && !bMantenido && (Resta-=Dt)<=0) bActivo=false;
	const float Meta=bActivo ? 1.f : 0.f;
	if(Alfa!=Meta)
	{
		Alfa=FMath::FInterpConstantTo(Alfa,Meta,Dt,1.f/FMath::Max(DuraCambio,.01f));
		Pintar();
	}
	if(!bActivo && Alfa<=0) SetComponentTickEnabled(false);
}

bool UDagasGiro::Leer(float& Brillo,FLinearColor& Color) const
{
	for(int32 I=0;I<Luces.Num();++I)
	{
		float B=-1; FLinearColor C(-1,-1,-1);
		if(!Luces[I] || !Luces[I]->GetScalarParameterValue(FName(TEXT("EmissiveIntensity")),B) || !Luces[I]->GetVectorParameterValue(FName(TEXT("EnergyColor")),C)) return false;
		if(I && (!FMath::IsNearlyEqual(B,Brillo,.01f) || !C.Equals(Color,.01f))) return false;
		Brillo=B; Color=C;
	}
	return Luces.Num()>0;
}

void UDagasGiro::Pintar()
{
	const FLinearColor Color=FMath::Lerp(ColorBase,ColorPoder,Alfa);
	const float Brillo=FMath::Lerp(BrilloBase,BrilloPoder,Alfa);
	for(auto& M:Luces) if(M)
	{
		M->SetVectorParameterValue(TEXT("EnergyColor"),Color);
		M->SetScalarParameterValue(TEXT("EmissiveIntensity"),Brillo);
	}
	for(auto& N:Estela) if(N) N->SetVariableLinearColor(TEXT("User.TrailColor"),Color);
}

void UDagasGiro::OnComponentDestroyed(bool bConJerarquia)
{
	for(auto& N:Estela) if(N) N->DestroyComponent();
	for(int32 I=0;I<2;++I) { if(Hoja[I]) Hoja[I]->DestroyComponent(); if(Aura[I]) Aura[I]->DestroyComponent(); }
	Super::OnComponentDestroyed(bConJerarquia);
}
