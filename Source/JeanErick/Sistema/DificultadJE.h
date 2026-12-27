// Dificultad de la partida. PROVISIONAL.
// Los datos de cada enemigo (y el panel F7) son los de Normal. Otro modo es una fila mas con multiplicadores sobre ellos.
// Falta el menu para elegirlo y, en patrulla, mandar la eleccion del anfitrion a los invitados.
#pragma once

#include "CoreMinimal.h"

struct JEANERICK_API FDificultadJE
{
	const TCHAR* ES;
	const TCHAR* EN;
	/** Multiplicadores sobre los datos del enemigo. */
	float Vida, Dano;
	/** Aviso antes de pegar y descanso entre ataques: menos es mas dificil. */
	float Aviso, Pausa;
	/** Segundos que un grupo espera entre el ataque de uno y el de otro al mismo jugador. */
	float Respiro;
	/** Rapidez de los proyectiles y cuanto se adelantan al jugador que se mueve. */
	float Proyectil, Punteria;
	/** Cuanto sube cada nivel (90 s) la vida y el dano. */
	float VidaPorNivel, DanoPorNivel;
	/** Segundos entre oleadas de la mina: el primero al empezar y el minimo al que baja. */
	float Oleada, OleadaMinima;
};

namespace DificultadJE
{
	/** Fila en uso. je.Dificultad la elige; hoy el juego siempre usa Normal. */
	JEANERICK_API const FDificultadJE& Actual();
}
