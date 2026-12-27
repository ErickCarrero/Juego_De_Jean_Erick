// Dificultad de la partida. PROVISIONAL.
// Los datos de cada enemigo (y el panel F7) son los de Normal. Otro modo es una fila mas con multiplicadores sobre ellos.
// Se elige en el menu antes de jugar. En patrulla manda la del anfitrion.
#pragma once

#include "CoreMinimal.h"

struct JEANERICK_API FDificultadJE
{
	const TCHAR* ES;
	const TCHAR* EN;
	/** Una frase para el menu. */
	const TCHAR* DetalleES;
	const TCHAR* DetalleEN;
	FLinearColor Color;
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
	constexpr int32 Normal=1;
	JEANERICK_API int32 Total();
	JEANERICK_API const FDificultadJE& Fila(int32 Indice);
	JEANERICK_API FString Nombre(int32 Indice);
	/** La que vale ahora: je.Dificultad si se forzo, la de la patrulla, o la elegida en el menu. */
	JEANERICK_API int32 Indice();
	JEANERICK_API const FDificultadJE& Actual();
	/** Lo elegido en el menu; se guarda con las opciones del jugador. */
	JEANERICK_API int32 Elegida();
	JEANERICK_API void Elegir(int32 Indice);
	/** Patrulla: la del anfitrion. -1 vuelve a la elegida. */
	JEANERICK_API void FijarSala(int32 Indice);
}
