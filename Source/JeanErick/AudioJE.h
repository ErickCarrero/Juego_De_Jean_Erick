#pragma once
#include "CoreMinimal.h"

class USoundBase;
class UAudioComponent;
class USoundAttenuation;
class USoundClass;
namespace AudioJE
{
	UAudioComponent* Tensar(AActor* Actor);
	void Precargar();
	void Mezclar(const UObject* Contexto);
	USoundAttenuation* Espacio();
	USoundClass* Clase(const TCHAR* Canal);
	void Mundo(const UObject* Contexto, const FString& Evento, const FVector& Punto, float Ganancia = .65f);
	/** La voz de algo a decenas de metros: apagada, con su dirección real. */
	void Lejano(const UObject* Contexto, const FString& Evento, const FVector& Punto, float Ganancia = .5f);
	void Local(const AActor* Actor, const FString& Evento, float Ganancia = .65f);
	void Interfaz(const UObject* Contexto, const FString& Evento);
	void Original(const UObject* Contexto, USoundBase* Sonido, const FVector& Punto, float Ganancia);
}
