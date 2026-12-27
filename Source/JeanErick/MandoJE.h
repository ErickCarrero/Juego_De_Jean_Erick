// Jugar con mando: qué aparato se usó por última vez, y las teclas fijas del juego llevadas a la cruceta.
// Arriba = E (usar), abajo = G (soltar), derecha = Y o H (segunda opción, bocina), izquierda = O (solo en patrulla).
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;

namespace MandoJE
{
	/** Una vez por cuadro con el jugador local: anota si lo último que tocó fue el mando o el teclado. */
	JEANERICK_API void Mirar(const APlayerController* PC);
	JEANERICK_API bool EnUso(const APlayerController* PC);
	/** La tecla o su botón. El botón no cuenta si el jugador se lo asignó a una habilidad. */
	JEANERICK_API bool Pulso(const APlayerController* PC, const FKey& Tecla, const FKey& Boton);
	JEANERICK_API bool Abajo(const APlayerController* PC, const FKey& Tecla, const FKey& Boton);
	/** Traduce la ayuda y cambia "[E]" y compañía por el botón que les toca. */
	JEANERICK_API FString Ayuda(const FString& Texto);
	/** Los menús reciben las teclas por Slate, no por el jugador: la anotan aquí. */
	JEANERICK_API void AnotarMenu(const FKey& Tecla);
	/** Traduce un pie de menú y cambia Enter, Esc, Tab y flechas por los botones del mando si es lo último usado. */
	JEANERICK_API FString AyudaMenu(const FString& Texto);
}
