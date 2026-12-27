#pragma once
#include "CoreMinimal.h"
#include "BotinNahra.h"

namespace BotinVeta
{
	struct FMuestra
	{
		const TCHAR* Nombre;
		const TCHAR* Ingles;
		int32 Precio;
		bool Viva;
		const TCHAR* Material;
	};
	inline const FMuestra Carga[]={
		{TEXT("Huevo de bicho"),TEXT("Bug egg"),95,true,TEXT("FrascoAmbar")},
		{TEXT("Brasa de fundidor"),TEXT("Smelter ember"),55,true,TEXT("Metal")},
		{TEXT("Cristal raro"),TEXT("Rare crystal"),70,false,TEXT("FrascoMorado")},
		{TEXT("Chatarra"),TEXT("Scrap"),45,false,TEXT("Metal")},
		{TEXT("Hongo brillante"),TEXT("Glowing mushroom"),35,true,TEXT("FrascoVerde")}
	};
	struct FEspecie { FName Clave; int32 Indice; int32 Porcentaje; };
	inline const FEspecie Especies[]={
		{TEXT("Acechador"),0,35},{TEXT("Fundidor"),1,35},{TEXT("Polilla"),2,35},
		{TEXT("Centinela"),3,100},{TEXT("Iria"),2,100},
		{TEXT("Huso"),0,25},{TEXT("Viuda"),0,35}
	};
	inline const FMuestra* Elegir(FName Clave,int32 Tirada)
	{
		for(const auto& E:Especies)
			if(E.Clave==Clave && Tirada<E.Porcentaje) return &Carga[E.Indice];
		return nullptr;
	}
	// Filas por rango, columnas común/rara/épica. Porcentajes tras conseguir llave.
	inline constexpr int32 Llaves[][3]={{53,33,14},{13,52,35},{6,27,67}};
	inline constexpr int32 Grado[]={0,1,0,1,2,2,2,2,2,2};
	inline constexpr int32 Epicos[]={4,5,6,7,8,9};
}
