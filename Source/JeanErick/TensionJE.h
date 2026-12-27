// Tensión de la mina: lo que se oye antes de ver a una criatura. Solo escucha; no cambia a ningún enemigo.
// Cada jugador lo calcula en su PC. Números PROVISIONALES.
#pragma once

#include "CoreMinimal.h"

class APawn;

struct FTensionJE
{
	/** Volumen de la cama de ambiente: 1 normal, baja cuando algo cerca todavía no te ha visto. */
	float Aire = 1.f;
	/** Segundos que quedan del silencio del primer encuentro. La música de combate espera a que acabe. */
	float Silencio = 0.f;
	/** Algo va por este jugador ahora mismo. */
	bool bPerseguido = false;

	/** Llamar cada Paso segundos mientras el jugador está en la mina. */
	void Escuchar(APawn* Oyente, float Paso);
	/** Al salir de la mina, morir o abrir el menú principal. */
	void Olvidar();

private:
	float ProximaLlamada = 14.f;
	float Calma = 0.f;
	bool bVisto = false;
};
