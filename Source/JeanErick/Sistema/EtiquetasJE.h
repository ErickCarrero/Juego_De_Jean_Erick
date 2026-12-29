// Etiquetas (Gameplay Tags) del juego, declaradas en C++ para usarlas sin escribir texto a mano.
// En el editor aparecen igual que las demas (Project Settings > Gameplay Tags) y se pueden elegir en los Data Assets.
#pragma once

#include "NativeGameplayTags.h"

namespace EtiquetasJE
{
	// Eventos que disparan reliquias, cartas y pasivas (ComponenteProgresionJE::NotificarEvento).
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_Golpe);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_Critico);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_Matar);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_RecibirDano);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_Esquivar);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_Parry);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Evento_UsarHabilidad);

	// Tipos de ataque (cada uno puede tener su propio feedback y sus propias mejoras).
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ataque_Ligero);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ataque_Pesado);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ataque_Aereo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ataque_Habilidad);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ataque_Contraataque);

	// Personajes (para restricciones y mejoras exclusivas).
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Filo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Archer);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Vado);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Giro);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Brasa);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Personaje_Rastreadora);

	// Estados.
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_Aturdido);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_Invulnerable);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Estado_Guardia);

	// Elementos (para sinergias: "si tienes 2 objetos de fuego...").
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Elemento_Fuego);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Elemento_Hielo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Elemento_Rayo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Elemento_Veneno);

	// Rasgos de los objetos de PRUEBA (para probar sinergias; el catalogo final definira los suyos).
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rasgo_Filo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rasgo_Tiempo);
	JEANERICK_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rasgo_Movilidad);
}
