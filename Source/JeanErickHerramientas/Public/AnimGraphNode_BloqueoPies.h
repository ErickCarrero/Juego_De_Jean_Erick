// Nodo del Animation Blueprint para FAnimNode_BloqueoPies (bloqueo de pies). Solo existe en el editor.

#pragma once

#include "AnimGraphNode_SkeletalControlBase.h"
#include "AnimNode_BloqueoPies.h"
#include "AnimGraphNode_BloqueoPies.generated.h"

UCLASS()
class JEANERICKHERRAMIENTAS_API UAnimGraphNode_BloqueoPies : public UAnimGraphNode_SkeletalControlBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = Settings)
	FAnimNode_BloqueoPies Node;

	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FText GetTooltipText() const override;

protected:
	virtual FText GetControllerDescription() const override;
	virtual const FAnimNode_SkeletalControlBase* GetNode() const override { return &Node; }
};
