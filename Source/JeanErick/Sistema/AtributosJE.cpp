#include "AtributosJE.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UAtributosJE::UAtributosJE()
{
	InitVida(100.f);
	InitVidaMax(100.f);
	InitRegeneracion(0.f);
	InitDefensa(0.f);
	InitMultDano(1.f);
	InitProbCritico(0.f);
	InitMultCritico(2.f);
	InitVelocidadAtaque(1.f);
	InitVelocidadMov(1.f);
	InitMultSalto(1.f);
	InitReduccionEnfriamiento(0.f);
	InitDanoEntrante(0.f);
}

const TArray<FGameplayAttribute>& UAtributosJE::Modificables()
{
	static const TArray<FGameplayAttribute> Lista = {
		GetVidaMaxAttribute(),
		GetRegeneracionAttribute(),
		GetDefensaAttribute(),
		GetMultDanoAttribute(),
		GetProbCriticoAttribute(),
		GetMultCriticoAttribute(),
		GetVelocidadAtaqueAttribute(),
		GetVelocidadMovAttribute(),
		GetMultSaltoAttribute(),
		GetReduccionEnfriamientoAttribute(),
	};
	return Lista;
}

float UAtributosJE::ReducirPorDefensa(float Dano, float Defensa)
{
	// Igual que la armadura de Risk of Rain 2: nunca llega a cero y la defensa negativa aumenta el dano.
	return Defensa >= 0.f ? Dano * 100.f / (100.f + Defensa) : Dano * (2.f - 100.f / (100.f - Defensa));
}

void UAtributosJE::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, Vida, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, VidaMax, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, Regeneracion, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, Defensa, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, MultDano, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, ProbCritico, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, MultCritico, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, VelocidadAtaque, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, VelocidadMov, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, MultSalto, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAtributosJE, ReduccionEnfriamiento, COND_None, REPNOTIFY_Always);
}

void UAtributosJE::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetVidaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetVidaMax());
	}
	else if (Attribute == GetVidaMaxAttribute())
	{
		NewValue = FMath::Max(1.f, NewValue);
	}
	else if (Attribute == GetProbCriticoAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, 1.f);
	}
	else if (Attribute == GetReduccionEnfriamientoAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, TopeReduccionEnfriamiento);
	}
	// Topes de lo que rompe el control o las animaciones si sube sin limite (el dano no tiene tope: lo frena
	// el rendimiento decreciente de los objetos).
	else if (Attribute == GetVelocidadMovAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.1f, TopeVelocidadMov);
	}
	else if (Attribute == GetMultSaltoAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.1f, TopeMultSalto);
	}
	else if (Attribute == GetVelocidadAtaqueAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.1f, TopeVelocidadAtaque);
	}
	else if (Attribute == GetMultDanoAttribute() || Attribute == GetMultCriticoAttribute())
	{
		NewValue = FMath::Max(0.1f, NewValue);
	}
}

void UAtributosJE::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);
	if (Attribute == GetVidaMaxAttribute() && OldValue > 0.f)
	{
		// Al subir la vida maxima tambien sube la actual (lo ganado se nota al momento); al bajar, solo se recorta.
		const float Nueva = NewValue > OldValue ? GetVida() + (NewValue - OldValue) : FMath::Min(GetVida(), NewValue);
		SetVida(FMath::Clamp(Nueva, 0.f, NewValue));
	}
}

void UAtributosJE::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	if (Data.EvaluatedData.Attribute == GetDanoEntranteAttribute())
	{
		const float Dano = ReducirPorDefensa(GetDanoEntrante(), GetDefensa());
		SetDanoEntrante(0.f);
		if (Dano > 0.f)
		{
			SetVida(FMath::Clamp(GetVida() - Dano, 0.f, GetVidaMax()));
		}
	}
	else if (Data.EvaluatedData.Attribute == GetVidaAttribute())
	{
		SetVida(FMath::Clamp(GetVida(), 0.f, GetVidaMax()));
	}
}

void UAtributosJE::OnRep_Vida(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, Vida, Old); }
void UAtributosJE::OnRep_VidaMax(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, VidaMax, Old); }
void UAtributosJE::OnRep_Regeneracion(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, Regeneracion, Old); }
void UAtributosJE::OnRep_Defensa(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, Defensa, Old); }
void UAtributosJE::OnRep_MultDano(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, MultDano, Old); }
void UAtributosJE::OnRep_ProbCritico(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, ProbCritico, Old); }
void UAtributosJE::OnRep_MultCritico(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, MultCritico, Old); }
void UAtributosJE::OnRep_VelocidadAtaque(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, VelocidadAtaque, Old); }
void UAtributosJE::OnRep_VelocidadMov(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, VelocidadMov, Old); }
void UAtributosJE::OnRep_MultSalto(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, MultSalto, Old); }
void UAtributosJE::OnRep_ReduccionEnfriamiento(const FGameplayAttributeData& Old) { GAMEPLAYATTRIBUTE_REPNOTIFY(UAtributosJE, ReduccionEnfriamiento, Old); }
