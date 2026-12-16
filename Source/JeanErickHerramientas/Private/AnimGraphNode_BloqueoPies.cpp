#include "AnimGraphNode_BloqueoPies.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AnimGraphNode_BloqueoPies)

#define LOCTEXT_NAMESPACE "JeanErickHerramientas"

FText UAnimGraphNode_BloqueoPies::GetControllerDescription() const
{
	return LOCTEXT("BloqueoPies", "Bloqueo de pies");
}

FText UAnimGraphNode_BloqueoPies::GetTooltipText() const
{
	return LOCTEXT("BloqueoPiesAyuda", "Clava en el piso el pie que la animacion apoya, aunque la animacion lo mueva (mezclas, arranques, frenadas, giros). Mueve ik_foot_l/ik_foot_r: despues va un Leg IK.");
}

FText UAnimGraphNode_BloqueoPies::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return GetControllerDescription();
}

#undef LOCTEXT_NAMESPACE
