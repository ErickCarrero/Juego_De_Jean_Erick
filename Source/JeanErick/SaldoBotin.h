// Botin y platos de Saldo Final. PRUEBA / PROVISIONAL: nombres y precios los deciden Fred y Jean.
#pragma once
#include "CoreMinimal.h"

namespace SaldoJE
{
	struct FBotin
	{
		const TCHAR* Nombre;
		const TCHAR* Malla;    // /Game/SaldoFinal/Mallas/SM_S_<Malla>
		int32 Precio;
		FVector Escala;        // tamaño real de la malla / 100, para que no se deforme
		bool bVivo;
	};
	enum : int32 { Espora, Lata, Perfume, Tostadora, Queso, Televisor, Etiquetadora, Sopa, Fondue, Combo };
	inline const FBotin Tabla[]=
	{
		{TEXT("Espora dulce"),TEXT("Espora"),40,FVector(.28,.28,.37),true},
		{TEXT("Lata de lujo"),TEXT("Lata"),50,FVector(.26,.26,.31),false},
		{TEXT("Perfume de ayer"),TEXT("Perfume"),60,FVector(.16,.27,.37),false},
		{TEXT("Tostadora que opina"),TEXT("Tostadora"),75,FVector(.41,.37,.34),false},
		{TEXT("Queso que camina"),TEXT("Queso"),90,FVector(.24,.38,.24),true},
		{TEXT("Televisor de exposición"),TEXT("Televisor"),220,FVector(.24,.88,.79),false},
		{TEXT("Etiquetadora del Gerente"),TEXT("Etiquetadora"),260,FVector(.36,.36,.14),false},
		{TEXT("Sopa de espora"),TEXT("Sopa"),130,FVector(.36,.37,.23),false},
		{TEXT("Fondue fugitiva"),TEXT("Fondue"),160,FVector(.35,.37,.42),false},
		{TEXT("Combo familiar"),TEXT("Combo"),170,FVector(.32,.44,.22),false},
	};
	inline const FBotin* Buscar(const FString& Nombre)
	{
		for(const FBotin& B:Tabla) if(Nombre==B.Nombre) return &B;
		return nullptr;
	}
	inline FString RutaMalla(const FString& Id) { return FString::Printf(TEXT("/Game/SaldoFinal/Mallas/SM_S_%s.SM_S_%s"),*Id,*Id); }
	inline FString RutaMaterial(const FString& Id) { return FString::Printf(TEXT("/Game/SaldoFinal/Materiales/MI_S_%s.MI_S_%s"),*Id,*Id); }
}
