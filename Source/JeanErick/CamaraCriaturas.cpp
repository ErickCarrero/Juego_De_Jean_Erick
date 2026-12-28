// Criaturas entre la cámara y el jugador: se ven con una trama, sin perder la silueta ni el aviso de ataque.
// Los materiales con trama están en /Game/Fauna/Visor (Tools/VisorFauna.py). Sin ellos la criatura queda como siempre.
#include "CamaraVeta.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Components/MeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Sistema/EnemigoJE.h"

namespace
{
	constexpr float VisibleTapando=.34f;
	const FName NombreVisible(TEXT("VisorVisible"));
}

UMaterialInterface* UCamaraVeta::TramaDe(const UMaterialInterface* Piel)
{
	const UMaterial* Base=Piel ? Piel->GetMaterial() : nullptr;
	if(!Base) return nullptr;
	const FString Nombre=Base->GetName();
	const int32 I=Nombre==TEXT("M_Bestia") ? 0 : Nombre==TEXT("M_Aracnida") ? 1 : INDEX_NONE;
	return Tramas.IsValidIndex(I) ? Tramas[I].Get() : nullptr;
}

void UCamaraVeta::DevolverCriatura(FCriaturaTapa& Tapa)
{
	// Si otra parte del juego cambió el material mientras tanto, manda ese cambio.
	for(auto& P:Tapa.Piezas)
		if(auto* M=P.Malla.Get(); M && P.Original.IsValid() && M->GetMaterial(0)==Tapa.Trama.Get()) M->SetMaterial(0,P.Original.Get());
	Tapa.Piezas.Reset();
}

void UCamaraVeta::DevolverCriaturas()
{
	for(auto& Par:Criaturas) DevolverCriatura(Par.Value);
	Criaturas.Reset();
}

void UCamaraVeta::VerTrasCriaturas(float Dt,const FMinimalViewInfo& Vista)
{
	auto* C=Cast<ACharacter>(GetViewTarget());
#if !UE_BUILD_SHIPPING
	static const bool Apagado=FParse::Param(FCommandLine::Get(),TEXT("CriaturasOpacas"));
	if(Apagado) return;
#endif
	if(!CameraOwner || !C || !C->IsLocallyControlled() || C->GetController()!=CameraOwner->GetOwningPlayerController())
	{
		DevolverCriaturas();
		return;
	}
	if(Tramas.IsEmpty())
		for(const TCHAR* Ruta:{TEXT("/Game/Fauna/Visor/M_Bestia_Visor.M_Bestia_Visor"),TEXT("/Game/Fauna/Visor/M_Aracnida_Visor.M_Aracnida_Visor")})
			Tramas.Add(LoadObject<UMaterialInterface>(nullptr,Ruta));

	// Del ojo al pecho. Se acorta para no contar a la criatura que el jugador tiene pegada por delante.
	const FVector Ojo=Vista.Location, Pecho=C->GetActorLocation()+FVector(0,0,35);
	const FVector Hacia=Pecho-Ojo;
	const double Largo=Hacia.Size();
	const FVector Fin=Largo>1. ? Ojo+Hacia*FMath::Max(0.,(Largo-30.)/Largo) : Ojo;
	for(TActorIterator<AEnemigoJE> It(C->GetWorld());It;++It)
	{
		AEnemigoJE* E=*It;
		auto* Tapa=Criaturas.Find(E);
		if(E->IsHidden() || (!Tapa && FVector::DistSquared(E->GetActorLocation(),Ojo)>FMath::Square(1400.))) continue;
		FVector A,B; float Radio=0;
		if(!E->CuerpoGolpeJE(A,B,Radio)) continue;
		FVector P,Q;
		FMath::SegmentDistToSegmentSafe(Ojo,Fin,A,B,P,Q);
		// Entra con el cuerpo encima y sale con holgura: en el borde no parpadea.
		const double Limite=Radio*1.1+(Tapa ? 38. : 12.);
		const bool Cubre=Largo<900. && FVector::DistSquared(P,Q)<Limite*Limite;
		if(!Tapa)
		{
			if(!Cubre) continue;
			FCriaturaTapa Nueva;
			TInlineComponentArray<UMeshComponent*> Mallas(E);
			for(auto* M:Mallas)
			{
				auto* Piel=M->GetMaterial(0);
				auto* Base=TramaDe(Piel);
				if(!Base) continue;
				if(!Nueva.Trama.IsValid())
				{
					auto* Mat=UMaterialInstanceDynamic::Create(Base,E);
					Mat->K2_CopyMaterialInstanceParameters(Piel);
					Mat->SetScalarParameterValue(NombreVisible,1.f);
					Nueva.Trama=Mat;
				}
				Nueva.Piezas.Add({M,Piel});
				// La malla sujeta el material: mientras esté puesto no se recoge.
				M->SetMaterial(0,Nueva.Trama.Get());
			}
			if(Nueva.Piezas.IsEmpty()) continue;
			Tapa=&Criaturas.Add(E,MoveTemp(Nueva));
		}
		Tapa->bCubre=Cubre;
	}
	for(auto It=Criaturas.CreateIterator();It;++It)
	{
		auto& T=It.Value();
		auto* Mat=T.Trama.Get();
		if(!It.Key().IsValid() || !Mat || T.Piezas.IsEmpty() || It.Key()->IsHidden())
		{
			DevolverCriatura(T);
			It.RemoveCurrent();
			continue;
		}
		T.Visible=FMath::FInterpConstantTo(T.Visible,T.bCubre ? VisibleTapando : 1.f,Dt,5.f);
		if(!T.bCubre && T.Visible>.995f)
		{
			DevolverCriatura(T);
			It.RemoveCurrent();
			continue;
		}
		Mat->SetScalarParameterValue(NombreVisible,T.Visible);
		// El brillo del aviso y el destello del golpe se siguen escribiendo en la piel original.
		if(auto* Piel=T.Piezas[0].Original.Get())
			for(const TCHAR* Nombre:{TEXT("Brillo"),TEXT("Golpe")})
			{
				float V=0;
				if(Piel->GetScalarParameterValue(FHashedMaterialParameterInfo(Nombre),V)) Mat->SetScalarParameterValue(Nombre,V);
			}
		T.bCubre=false;
	}
}

#if !UE_BUILD_SHIPPING
float UCamaraVeta::VisibleQA(const AEnemigoJE* E) const
{
	const auto* T=Criaturas.Find(const_cast<AEnemigoJE*>(E));
	return T ? T->Visible : 1.f;
}
#endif
