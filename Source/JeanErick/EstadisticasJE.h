#pragma once
#include "KitFilo.h"
#include "AtributosJE.h"
#include "ComponenteProgresionJE.h"

namespace EstadisticasJE
{
	// La tabla y el inventario comparten escala, redondeo y referencia porcentual.
	template<class F>
	void Enumerar(const UKitFilo& Kit, F Mostrar)
	{
		const auto* P = Kit.DatosProgresion();
		if (!P) return;
		auto Dato = [&](const TCHAR* Etiqueta, FGameplayAttribute A, float Escala, float Referencia)
		{
			const float EscalaBase = A == UAtributosJE::GetMultCriticoAttribute()
				? Kit.AtaquePrimario() * P->Base(UAtributosJE::GetMultDanoAttribute()) : Escala;
			const float B = P->Base(A) * EscalaBase;
			const float V = P->Valor(A) * Escala;
			const int32 Base = FMath::RoundToInt(B);
			const int32 Total = FMath::RoundToInt(V);
			float Porcentaje = Referencia > 0 ? V * 100.f / Referencia : V;
			if (A == UAtributosJE::GetDefensaAttribute())
				Porcentaje = 100.f - UAtributosJE::ReducirPorDefensa(100.f,V);
			if (A == UAtributosJE::GetRegeneracionAttribute())
				Porcentaje = V * 100.f / FMath::Max(1.f,Kit.VidaMaxima());
			Mostrar(Etiqueta, Base, Total-Base, FString::Printf(TEXT("%d (%d%%)"),Total,FMath::RoundToInt(Porcentaje)));
		};
		Dato(TEXT("Vida máxima"),UAtributosJE::GetVidaMaxAttribute(),1,P->Base(UAtributosJE::GetVidaMaxAttribute()));
		Dato(TEXT("Recuperación /s"),UAtributosJE::GetRegeneracionAttribute(),1,0);
		Dato(TEXT("Defensa"),UAtributosJE::GetDefensaAttribute(),1,0);
		Dato(Kit.EsArcher()?TEXT("Flecha sin carga"):Kit.EsVado() || Kit.EsGiro() || Kit.EsBrasa()?TEXT("Primer golpe"):TEXT("Corte inicial"),UAtributosJE::GetMultDanoAttribute(),Kit.AtaquePrimario(),Kit.AtaquePrimario());
		Dato(TEXT("Prob. crítico /100"),UAtributosJE::GetProbCriticoAttribute(),100,100);
		const float Golpe = Kit.AtaquePrimario() * P->Valor(UAtributosJE::GetMultDanoAttribute());
		Dato(TEXT("Golpe crítico"),UAtributosJE::GetMultCriticoAttribute(),Golpe,Golpe);
		Dato(TEXT("Ritmo de ataque"),UAtributosJE::GetVelocidadAtaqueAttribute(),100,100);
		Dato(TEXT("Trote cm/s"),UAtributosJE::GetVelocidadMovAttribute(),600,600);
		Dato(TEXT("Salto cm/s"),UAtributosJE::GetMultSaltoAttribute(),780,780);
		Dato(TEXT("Menos recarga"),UAtributosJE::GetReduccionEnfriamientoAttribute(),100,100);
	}
}
