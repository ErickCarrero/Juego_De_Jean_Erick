#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Camera/CameraModifier.h"
#include "CamaraVeta.generated.h"

class AEnemigoJE;
class UMeshComponent;

/** Deja ver al jugador cuando algo se mete entre él y la cámara: el escenario se corta y las criaturas se traman. */
UCLASS()
class UCamaraVeta : public UCameraModifier
{
	GENERATED_BODY()
public:
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& Vista) override;
	virtual void BeginDestroy() override;
#if !UE_BUILD_SHIPPING
	/** 1 = opaca. */
	float VisibleQA(const AEnemigoJE* E) const;
#endif
private:
	struct FPiezaTapa
	{
		TWeakObjectPtr<UMeshComponent> Malla;
		/** La criatura conserva el suyo en una propiedad y lo sigue animando. */
		TStrongObjectPtr<UMaterialInterface> Original;
		FPiezaTapa(UMeshComponent* M,UMaterialInterface* O) : Malla(M), Original(O) {}
	};
	struct FCriaturaTapa
	{
		TArray<FPiezaTapa> Piezas;
		TWeakObjectPtr<UMaterialInstanceDynamic> Trama;
		float Visible=1.f;
		bool bCubre=false;
	};

	bool CortarEscenario(float DeltaTime, FMinimalViewInfo& Vista);
	void Restaurar();
	void VerTrasCriaturas(float DeltaTime, const FMinimalViewInfo& Vista);
	void DevolverCriatura(FCriaturaTapa& Tapa);
	void DevolverCriaturas();
	UMaterialInterface* TramaDe(const UMaterialInterface* Piel);

	UPROPERTY(Transient)
	TMap<TObjectPtr<UMaterialInterface>,TObjectPtr<UMaterialInstanceDynamic>> Variantes;
	TMap<TWeakObjectPtr<UStaticMeshComponent>,TWeakObjectPtr<UMaterialInterface>> Activas;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> Tramas;
	TMap<TWeakObjectPtr<AEnemigoJE>,FCriaturaTapa> Criaturas;
};
