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
private:
	float Separacion=0.f;
	TWeakObjectPtr<AActor> Objetivo;
};
