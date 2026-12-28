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
| C | Paso doble | Primera C, un portal. Segunda C, donde esté Vado, el otro: quedan conectados para todo el equipo. Tercera C, los cierra |
| R | Encrucijada | Seis aros golpean la zona a la vez |
| Pasiva | Rumbo | Ve a sus compañeros, la carga y la salida a través de las paredes |

Los jefes no entran en portales. Nada de esto da poder permanente (regla 2 de `CLAUDE.md`).

![Las ocho habilidades en el juego](../Arte/Vado/Vado_habilidades.jpg)

## Números y reglas (PROVISIONALES)

Todos están en `Source/JeanErick/Vado.h`.

| Habilidad | Daño | Alcance | Recarga | Detalle |
|---|---|---|---|---|
| Golpe lejano | 40 + 40 + 75 | 9 m | Libre | El segundo aro nace entre los dos, fuera del cuerpo del rival y por donde no haya pared. El tercero aturde 1 s |
| Cierre | 60 | 10 m | 6 s, compartida con Caída | Aturde 1,6 s. Solo en tierra |
| Caída | 90 en 3 m | 14 m | 8 s | Aturde 0,8 s. Si no hay sitio o el techo es bajo, no viaja ni gasta la recarga |
| Desvío | El del disparo | Al frente | 8 s | 1,5 s abierto. No para golpes cuerpo a cuerpo |
| Niebla | | Unos 2 m | 1 s | 0,42 s invulnerable. La cápsula sigue chocando con paredes y enemigos |
| Paso doble | | Sin límite | Libre | Pedido de Fred (28-dic): no ataca, solo mueve, y no caduca. Se abren delante de Vado, a 3 m o más uno de otro. Ida y vuelta, solo jugadores. Se cierran con C, al morir, al cambiar de zona o de personaje |
| Encrucijada | 140 en 3,2 m | 14 m | 14 s | Golpea 0,56 s después de pulsar y aturde 1,2 s |
| Rumbo | | 140 m | Siempre | Compañeros, vagón, las tres cargas más cercanas y la salida. La aguja del casco señala la salida |

Ningún enemigo entra en un portal, tampoco los jefes. Las puertas y la Caída comprueban suelo firme, cápsula libre y línea despejada: si no caben, no se abren.

**Rumbo muestra señales sobre la pantalla (un aro con el nombre y los metros), no la silueta entera.** Es la única diferencia de función con la lámina 2.

**Patrulla online (PROVISIONAL).** Se elige en el menú, como anfitrión o invitado, y los dos jugadores pueden llevar a Vado.

- El anfitrión decide daño, aturdimiento, disparos devueltos, puertas, teletransporte y esperas. El invitado que juega a Vado adelanta gestos, aros y Niebla; nunca hace daño por su cuenta.
- Las puertas son estado replicado (`AExploradorVeta::PuertasVado`, `Abiertas` = 0, 1 o 2): quien entra tarde también las ve. Sirven a los dos jugadores, pero no a quien empuja o viaja en el vagón ni a los enemigos. Se cierran al morir, al cambiar de zona y al desconectarse Vado.
- El resto de efectos llega al compañero con `VerVado`, por canal no fiable: con pérdida de paquetes puede faltar algún adorno, no el golpe.
- `HoraServidor()` usa un pulso propio. La hora media de `GameState` llegaba hasta 2,8 s tarde a quien acababa de cargar el mapa.
- Al teletransportar a un invitado el anfitrión deja de corregir su posición hasta que avisa de que llegó, y la acepta 0,4 s. También la acepta durante Niebla. Así no hay rebotes con latencia (`Trasladar`, `Holgar`).
- Los dos juegos deben ser el mismo commit. Si cambias lo que se replica, sube `VersionPatrulla` en `JeanErick.cpp`: el juego rechaza al que tenga otro número y lo explica.

Prueba en dos procesos: `-VadoRedQA -UserDir=<perfil>` en ambos, con `?ClaseVeta=Vado` en uno o en los dos; busca `VADO_RED_FIN ok=1` en los dos registros. Añade `-VadoRedInvitado` si actúa el Vado invitado, `-VadoTardeQA` para la entrada tardía y `-PktLag=60 -PktLoss=2` para simular internet.

## Qué hay hecho

| Parte | Dónde | Estado |
|---|---|---|
| Modelo, Aro, aguja, portal y texturas | `Arte/Vado`, `Content/Personajes/Vado`, `Tools/MaterialVado.py` | Hecho |
| Reposo y carrera | `postura.py`, `carrera.py` | El juego los usa. `PoseVado.*` los mezcla dentro de `FAnimNode_BloqueoPies`, sin tocar `ABP_Filo` |
| Poses de combate, puños y jirones | `golpes.py` | Hecho |
| Emblemas y retrato | `insignias.py` | Hecho |
| Habilidades | `Vado.h`, `Vado.inl` | Hecho |
| Rumbo | `UKitFilo::RumboVado`, `RumboVado.inl` | Hecho y visto en la mina con un compañero en pantalla dividida |
| Ficha en menú y pausa | `SelectorJE.inl`, `ModeloSelectorJE.h` | Hecho en español e inglés |
| Red de dos jugadores | `RedVeta.*`, `Vado.inl` | Hecho, PROVISIONAL |

Prueba: `-PruebaInterfaz -PruebaVado -VadoQA -RenderOffscreen -nosound -unattended -UserDir=<perfil propio>`. Debe acabar en `VADO_QA_FIN ok=1`. Son 34 comprobaciones. Deja fotos `interfaz_V*` en `Saved/Vistas`. `-VadoQA` solo sirve para empezar con Vado.

Resultados del 28 de diciembre de 2026, con `main` hasta `a61bbeb`:

- Pasan `-PruebaVado` (27 de 27), `-PruebaFilo`, `-PruebaInterfaz -PruebaArcher` y `-PruebaPartida`, que se juega con Filo.
- Vado y Archer juntos en pantalla dividida en la mina, sin cierres. Ficha revisada en inglés y español.
- Sin probar: una partida completa con Vado, mando, versión empaquetada y sensación a mano.

Portales de dos pulsaciones, 28 de diciembre de 2026, sobre `main` `170befc`:

- Pasan `-PruebaVado` (34 de 34), `-PruebaFilo`, `-PruebaPartida` (con Filo) y las dos compilaciones, editor y `JeanErick Win64 Shipping`.
- Mina real: `-SinMenu -ValidarVeta -PruebaVadoMina -UserDir=<perfil>` abre un portal junto a la nave y otro en el fondo, hasta a 186 m, cruza en los dos sentidos y comprueba que se cierran al pasar a la nave. Debe acabar en `VADO_MINA_FIN ok=1`.
- Online en dos procesos: Vado anfitrión e invitado con `-PktLag=60 -PktLoss=2`, dos Vado y entrada tardía. Con cuatro juegos a la vez en el mismo PC la prueba con latencia falla por carga: corre esas parejas de una en una.
- Paso doble no tiene recarga, así que no envía `Evento.UsarHabilidad`: un objeto que reaccione a habilidades se activaría gratis.
- Sin probar: dos PC reales, mando, pantalla dividida y el juego empaquetado.

Quien cruza sale de frente por el otro portal: `Girar` rota su marcha y su vista. Si el suelo del otro lado ya no está (elevador, vagón), no cruza.

Otra diferencia con la lámina 2: los aros de Encrucijada se inclinan hacia la zona.

Dos cuidados al ampliar el código:

- Una malla guardada en `FEstadoVado` necesita `TStrongObjectPtr`: no es un `UPROPERTY` y el recolector de memoria la borra.
- En `PoseVado.cpp`, copia la pose antes de pasarla a local y calcula un hueso antes de escribir en él.

Regenerar: `Arte/Vado/LEEME.md`. Usa el esqueleto de Archer y funciones de `Arte/Ronin/ronin.py`: avisa en las notas antes de cambiarlos.
