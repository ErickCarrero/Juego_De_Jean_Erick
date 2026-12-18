#include "DanoJE.h"
#include "KitFilo.h"
#include "AtributosJE.h"
#include "ComponenteProgresionJE.h"
#include "EtiquetasJE.h"
#include "EquipoJE.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"

FInfoDanoJE ULibreriaCombateJE::CalcularDano(AActor* Atacante, float DanoBase, FGameplayTag Tipo, FVector Origen)
{
	FInfoDanoJE Info;
	Info.Causante = Atacante;
	Info.Tipo = Tipo;
	Info.Origen = Origen;
	Info.Cantidad = DanoBase;
	if(Atacante && Tipo==EtiquetasJE::Ataque_Habilidad.GetTag())
		if(auto* Equipo=Atacante->FindComponentByClass<UComponenteEquipoJE>();Equipo && Equipo->UsaPieza(4))
			Info.Cantidad*=1.20f;
	// Una sola vez para katana, habilidades y contraataques, antes de equipo y críticos.
	if (const auto* Kit = Atacante ? Atacante->FindComponentByClass<UKitFilo>() : nullptr; Kit && !Kit->EsArcher())
	{
		Info.Cantidad *= UKitFilo::PotenciaFilo;
	}
	if (const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Atacante))
	{
		if (ASC->GetSet<UAtributosJE>())
		{
			Info.Cantidad *= ASC->GetNumericAttribute(UAtributosJE::GetMultDanoAttribute());
			const float Prob = ASC->GetNumericAttribute(UAtributosJE::GetProbCriticoAttribute());
			if (Prob > 0.f && FMath::FRand() < Prob)
			{
				Info.bCritico = true;
				Info.Cantidad *= ASC->GetNumericAttribute(UAtributosJE::GetMultCriticoAttribute());
			}
		}
	}
	return Info;
}

bool ULibreriaCombateJE::PuedeRecibirDano(const AActor* Objetivo)
{
	const IObjetivoDanoJE* Obj = Cast<IObjetivoDanoJE>(Objetivo);
	return Obj && Obj->EstaVivoJE();
}

float ULibreriaCombateJE::AplicarDano(AActor* Objetivo, const FInfoDanoJE& Info)
{
	IObjetivoDanoJE* Obj = Cast<IObjetivoDanoJE>(Objetivo);
	if (!Obj || !Obj->EstaVivoJE())
	{
		return 0.f;
	}
	const float Hecho = Obj->RecibirDanoJE(Info);
	if (Hecho <= 0.f || !Info.Causante)
	{
		return Hecho;
	}
	if(Info.Tipo.IsValid() && Obj->EstaVivoJE())
		if(auto* Equipo=Info.Causante->FindComponentByClass<UComponenteEquipoJE>()) Equipo->ImpactoVeta(Objetivo);
	if (UComponenteProgresionJE* Prog = Info.Causante->FindComponentByClass<UComponenteProgresionJE>())
	{
		FInfoEventoJE Evento;
		Evento.Objetivo = Objetivo;
		Evento.Dano = Info;
		Evento.Dano.Cantidad = Hecho;
		Evento.Evento = EtiquetasJE::Evento_Golpe;
		Prog->NotificarEvento(Evento);
		if (Info.bCritico)
		{
			Evento.Evento = EtiquetasJE::Evento_Critico;
			Prog->NotificarEvento(Evento);
		}
		if (!Obj->EstaVivoJE())
		{
			Evento.Evento = EtiquetasJE::Evento_Matar;
			Prog->NotificarEvento(Evento);
		}
	}
	return Hecho;
}
