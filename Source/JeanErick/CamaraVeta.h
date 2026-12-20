#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "CamaraVeta.generated.h"

UCLASS()
class UCamaraVeta : public UCameraModifier
{
	GENERATED_BODY()
public:
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& Vista) override;
	virtual void BeginDestroy() override;
private:
	void Restaurar();
	UPROPERTY(Transient)
	TMap<TObjectPtr<UMaterialInterface>,TObjectPtr<UMaterialInstanceDynamic>> Variantes;
	TMap<TWeakObjectPtr<UStaticMeshComponent>,TWeakObjectPtr<UMaterialInterface>> Activas;
};
