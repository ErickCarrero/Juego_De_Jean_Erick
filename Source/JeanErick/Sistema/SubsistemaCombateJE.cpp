#include "SubsistemaCombateJE.h"
#include "DanoJE.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

USubsistemaCombateJE* USubsistemaCombateJE::De(const UObject* Contexto)
{
	const UWorld* World = Contexto ? Contexto->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USubsistemaCombateJE>() : nullptr;
}

void USubsistemaCombateJE::Registrar(AActor* Objetivo)
{
	if (Objetivo)
	{
		Objetivos.AddUnique(Objetivo);
	}
}

void USubsistemaCombateJE::Quitar(AActor* Objetivo)
{
	Objetivos.RemoveAll([Objetivo](const TWeakObjectPtr<AActor>& A) { return !A.IsValid() || A.Get() == Objetivo; });
}

TArray<AActor*> USubsistemaCombateJE::EnArco(const FVector& Desde, const FVector& Adelante, float Alcance, float Ancho, const AActor* Ignorar) const
{
	TArray<AActor*> Lista;
	const FVector Fwd = FVector(Adelante.X, Adelante.Y, 0.f).GetSafeNormal();
	for (const TWeakObjectPtr<AActor>& Peso : Objetivos)
	{
		AActor* A = Peso.Get();
		if (!A || A == Ignorar || !ULibreriaCombateJE::PuedeRecibirDano(A))
		{
			continue;
		}
		FVector D = A->GetActorLocation() - Desde;
		D.Z = 0.f;
		// +60: el radio del cuerpo del objetivo (se pega al borde, no al centro).
		if (D.Size() >= Alcance + 60.f)
		{
			continue;
		}
		if (Ancho > -1.f && FVector::DotProduct(D.GetSafeNormal(), Fwd) <= Ancho && D.Size() > 60.f)
		{
			continue;
		}
		Lista.Add(A);
	}
	return Lista;
}
