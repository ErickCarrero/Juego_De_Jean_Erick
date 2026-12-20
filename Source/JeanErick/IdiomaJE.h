#pragma once

#include "CoreMinimal.h"

// El idioma es local. No traducir identificadores, nombres de jugadores ni rutas.
namespace IdiomaJE
{
	bool Ingles();
	FString Tr(const FString& Original);
	inline FText Texto(const FString& Original) { return FText::FromString(Tr(Original)); }
}

// UE valida ambos formatos literales y sus argumentos en compilación.
#define JE_FORMATO(ES, EN, ...) (IdiomaJE::Ingles() ? FString::Printf(TEXT(EN), __VA_ARGS__) : FString::Printf(TEXT(ES), __VA_ARGS__))
