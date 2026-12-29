#include "EtiquetasJE.h"

namespace EtiquetasJE
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_Golpe, "Evento.Golpe", "Un ataque conecta con un enemigo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_Critico, "Evento.Critico", "Un ataque conecta con critico.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_Matar, "Evento.Matar", "Un ataque mata a un enemigo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_RecibirDano, "Evento.RecibirDano", "El personaje recibe dano.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_Esquivar, "Evento.Esquivar", "El personaje esquiva.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_Parry, "Evento.Parry", "El personaje hace parry.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Evento_UsarHabilidad, "Evento.UsarHabilidad", "El personaje usa una habilidad.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ataque_Ligero, "Ataque.Ligero", "Ataque ligero (combo basico).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ataque_Pesado, "Ataque.Pesado", "Ataque pesado.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ataque_Aereo, "Ataque.Aereo", "Ataque en el aire.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ataque_Habilidad, "Ataque.Habilidad", "Dano de una habilidad.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ataque_Contraataque, "Ataque.Contraataque", "Contraataque tras un parry.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Filo, "Personaje.Filo", "Filo, espadachin con katana.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Archer, "Personaje.Archer", "Archer, explorador con arco y daga.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Vado, "Personaje.Vado", "Vado, navegante de niebla con el Aro (PROVISIONAL).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Brasa, "Personaje.Brasa", "Brasa, horno que camina con su puerta de escudo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Giro, "Personaje.Giro", "Giro, tormenta con dos dagas de energía (PROVISIONAL).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Personaje_Rastreadora, "Personaje.Rastreadora", "Rastreadora, cazadora que ve huellas.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_Aturdido, "Estado.Aturdido", "No puede actuar.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_Invulnerable, "Estado.Invulnerable", "No recibe dano.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Estado_Guardia, "Estado.Guardia", "Bloqueando.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Elemento_Fuego, "Elemento.Fuego", "Efectos de fuego.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Elemento_Hielo, "Elemento.Hielo", "Efectos de hielo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Elemento_Rayo, "Elemento.Rayo", "Efectos de rayo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Elemento_Veneno, "Elemento.Veneno", "Efectos de veneno.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rasgo_Filo, "Rasgo.Filo", "Objetos que mejoran el corte (prueba).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rasgo_Tiempo, "Rasgo.Tiempo", "Objetos de tiempo y enfriamiento (prueba).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Rasgo_Movilidad, "Rasgo.Movilidad", "Objetos de movimiento (prueba).");
}
