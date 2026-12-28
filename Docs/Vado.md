# Vado, tercer personaje (PROVISIONAL)

Pedido por Fred. Fred aprobó el aspecto el 27-dic-2026 y dio paso a programar las habilidades el 28-dic-2026. Falta que Jean lo vea. Los números, los nombres de habilidades y el nombre "Vado" se pueden cambiar.

## Concepto

- **Quién es:** un navegante hecho de niebla cobriza que vive dentro de un traje de carga. Su cara es una brújula: la aguja dentro del casco marca el rumbo y el ánimo.
- **Papel:** apoyo y control con portales. Filo entra a pelear, Archer dispara de lejos y Vado mueve al equipo y coloca a los enemigos.
- **Arma:** el Aro, un anillo de metal que se parte en dos y une dos puntos.
- **Referencia:** Fred pidió partir de la idea de un personaje de niebla que abre portales. Nombre, aspecto, arma y habilidades son propios: no copies nada de esa referencia. El violeta y el humo ya son de Archer; Vado usa cobre y turquesa.
- **Aspecto válido:** solo el de `Arte/Vado/Vado_lamina.jpg`. Traje crema con placas de óxido y el 07, media capa turquesa, casco azul gris, niebla en el casco y en el antebrazo izquierdo. No debe parecer un buzo de latón: Fred ya rechazó una prueba así.

## Habilidades de la lámina

| Tecla | Nombre | Qué hace |
|---|---|---|
| Clic izquierdo | Golpe lejano | Golpea su aro y el puño sale por otro junto al enemigo |
| F | Cierre | Junta los dos aros sobre un enemigo y lo aturde |
| F en el aire | Caída | Entra por un aro y cae sobre la zona |
| Clic derecho | Desvío | El proyectil enemigo entra por un aro y vuelve por el otro |
| Q | Niebla | Se deshace un instante y esquiva, sin atravesar enemigos |
| C | Paso doble | Dos puertas que puede usar todo el equipo |
| R | Encrucijada | Seis aros golpean la zona a la vez |
| Pasiva | Rumbo | Ve a sus compañeros, la carga y la salida a través de las paredes |

Los jefes no entran en portales. Nada de esto da poder permanente (regla 2 de `CLAUDE.md`).

## Qué hay hecho

| Parte | Dónde | Estado |
|---|---|---|
| Modelo, Aro, aguja, portal y texturas | `Arte/Vado`, `Content/Personajes/Vado`, `Tools/MaterialVado.py` | Importado y comparado con la lámina en Unreal (`Arte/Vado/Vado_unreal.jpg`) |
| Postura propia con el Aro | `Arte/Vado/postura.py` | Vista en Unreal |
| Carrera propia | `Arte/Vado/carrera.py` | Vista en Unreal con `-VadoCorre`. El juego todavía no la usa al correr |
| Vista de prueba | `VistaVadoJE.h`, `-VadoQA`, `-VadoPose`, `-VadoCorre` | Solo viste al jugador |
| Habilidades | Rama local `claude/vado-jugable` | En curso, sin subir |
| Esquiva propia y red de dos jugadores | | Pendiente |

Regenerar y probar: `Arte/Vado/LEEME.md`. Usa el esqueleto de Archer y funciones de `Arte/Ronin/ronin.py`: avisa en las notas antes de cambiarlos.
