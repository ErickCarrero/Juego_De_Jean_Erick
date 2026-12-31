// Base comun de los planetas: lo que la nave y la tienda necesitan saber de cualquiera para viajar, aterrizar,
// bajar y volver. Lo propio de cada uno (fauna, botin, historia, maquinas) va en su clase: APlanetaMinas es Nadir.
// Para agregar otro: hereda de aqui, suma su fila en Mundos (NaveBase.cpp) y devuelvelo en ANaveTiendaBlockout::PlanetaEn.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlanetaJE.generated.h"

class ANaveExterior;

UCLASS(Abstract)
class JEANERICK_API APlanetaJE : public AActor
{
	GENERATED_BODY()

public:
	/** Donde queda el jugador al bajar de la nave (pie de la rampa). */
	virtual FVector PuntoLlegada() const { return GetActorLocation(); }
	virtual FRotator GiroLlegada() const { return FRotator(0.f, GetActorRotation().Yaw, 0.f); }
	/** Donde se presiona E para subir a la nave. */
	virtual FVector PosicionRampa() const { return PuntoLlegada(); }

	/** La nave aterrizada (solo se ve cuando estas en este planeta). */
	virtual ANaveExterior* Nave() const { return nullptr; }
	virtual void MostrarNave(bool bSi) {}
	/** Transformacion de la nave apoyada en la plataforma. */
	virtual FTransform LugarNave() const { return GetActorTransform(); }
	/** Camara del aterrizaje. */
	virtual FTransform VistaAterrizaje() const { return GetActorTransform(); }

	/** Nombre del lugar donde se baja, en español. Se traduce con IdiomaJE. */
	virtual FString NombreLugar() const { return FString(); }
	/** Linea bajo el nombre del planeta al llegar, ya en el idioma elegido. */
	virtual FString Subtitulo() const { return FString(); }

	/** Reparte otra vez fauna y botin para una visita nueva. */
	virtual void PrepararExpedicion() {}
	/** Carga que se quedaria en el planeta al despegar. La nave avisa antes de abandonarla. */
	virtual int32 CargaPendiente() const { return 0; }
	/** Donde espera el carro de la expedicion. */
	virtual FVector Apartadero() const { return PosicionRampa(); }
	/** Sigue siendo el mismo lugar: para la zona, la musica y donde se reaparece. */
	virtual double RadioLugar() const { return 26000.; }
	bool Contiene(const FVector& Mundo) const { return FVector::DistSquared(Mundo, GetActorLocation()) < FMath::Square(RadioLugar()); }

	/** Carro de la expedicion. */
	TWeakObjectPtr<class ACarretillaJE> Carretilla;
	/** Todo lo que se puede recoger y llevar de este planeta. */
	TArray<TWeakObjectPtr<class AMuestraVendible>> RecursosVeta;
};
