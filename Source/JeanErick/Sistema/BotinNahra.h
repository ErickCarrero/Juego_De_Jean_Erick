#pragma once
#include "CoreMinimal.h"

// Identificadores independientes del nombre visible. 0..6 ya pertenecen a Veta.
namespace BotinNahra
{
	struct FPremio
	{
		int32 Id;
		const TCHAR* Nombre;
		const TCHAR* Modelo;
		int32 Precio;
		FVector Tamano;
		const TCHAR* Efecto;
		bool Equipable() const { return Id>=7 && Id<=9; }
	};
	inline const FPremio Tabla[]={
		{7,TEXT("Colmillo de Nahra"),TEXT("Colmillo"),340,{.15,.15,.65},TEXT("Veneno por golpe · hasta 3 dosis")},
		{8,TEXT("Coraza de la Matriarca"),TEXT("Matriarca"),315,{.44,.41,.40},TEXT("+24 defensa · -60% de veneno")},
		{9,TEXT("Corazón de la Sima"),TEXT("Corazon"),365,{.28,.38,.24},TEXT("Invoca dos crías al golpear · 8 s")},
		{10,TEXT("Glándula venenosa"),TEXT("Glandula"),245,{.23,.23,.35},TEXT("Material de venta")},
		{11,TEXT("Huevo de Nahra"),TEXT("Huevo"),185,{.31,.31,.38},TEXT("Espécimen vivo")}
	};
	inline const FPremio* Buscar(const FString& Nombre)
	{
		for(const auto& P:Tabla) if(Nombre==P.Nombre) return &P;
		return nullptr;
	}
}
