# Giro · Modelo

![Giro](Giro_vistas.jpg)

Velocista (PROVISIONAL: nombre, habilidades y cifras). Fred aprobó el aspecto el 28 de diciembre de 2026; compara siempre con [la lámina](Giro_lamina.jpg). **Todavía no está en Unreal ni es jugable.**

**Idea:** una tormenta que aprendió a correr. Dentro no hay nadie: bobinas de cobre y una armadura de templo sujetan el relámpago, por eso la cintura y los codos están abiertos. La cara es una sola línea de rayo. Los seis tambores de la espalda se encienden al correr y enseñan a todo el equipo cuánta fuerza tiene guardada. A máxima velocidad el azul pasa a dorado. Su arma son dos pararrayos cortos que se unen en una lanza doble.

| Tecla | Habilidad prevista | Qué hace |
|---|---|---|
| Clic izq. | Redoble (Drumroll) | Tres golpes, tres rayos; el tercero aturde |
| F | Punta de lanza (Spearhead) | Une las varas y atraviesa hasta cinco enemigos |
| F en el aire | Taladro (Drill) | Cae girando sobre un grupo |
| Clic der. | Imagen (Afterimage) | Deja una copia eléctrica que atrae enemigos y estalla |
| Q | Paso doble rápido (Double Step) | Dos esquivas seguidas |
| C | A fondo (Full Throttle) | Cuatro segundos a máxima velocidad, también por paredes |
| R | Vórtice (Vortex) | Corre alrededor de un enemigo, lo levanta, atrae a otros y los deja caer |
| Pasiva | Rebufo (Slipstream) | Quien corre detrás de Giro va más rápido, aunque lleve carga |

## Archivos

| Archivo | Qué es |
|---|---|
| `giro.py` | Construye todo. Usa partes de `Arte/Vado/vado.py`, `Arte/Ronin/ronin.py` y el esqueleto de `Arte/Archer/Tormenta` |
| `pintura.py` | Colores, UV y horneado (4096), a partir de `Arte/Vado/pintura.py` |
| `revisar.py` | Fotos con las animaciones del juego sin abrir Unreal |
| `carrera.py` | Animaciones propias a 60 fps, con el esqueleto común y las manos cerradas sobre las varas |
| `Giro_Reposo.fbx` | De pie, 4 s en bucle |
| `Giro_Trote.fbx`, `Giro_Carrera.fbx` | Correr a 600 y a 800 cm/s: a esa velocidad el pie apoyado no patina |
| `Giro_Fondo.fbx` | A fondo (tecla C), 1350 cm/s: muy inclinado, con los brazos y las varas hacia atrás. En dorado |
| `ImportarGiro.py`, `Tools/MaterialGiro.py` | Llevan todo a `/Game/Personajes/Giro` y crean sus materiales, con los parámetros `Carga` (0 a 6) y `Dorado` (0 a 1) |
| `fotos.py` | Fotos dentro de Unreal, sin compilar |
| `SKM_Giro.fbx` | Cuerpo con el esqueleto común de 126 huesos y las formas `Caida`, `Vuelo`, `Sesgo` y `Onda`. Ranuras `Giro`, `Linea`, `Niebla` y `Rayo` |
| `SM_GiroVara.fbx` | Una vara. Punta a +Z y origen en el puño. Se usa dos veces; `giro.py` escribe su sitio en cada mano (`VARA`, en metros) |
| `SM_GiroTambor.fbx` | Un tambor suelto para lanzarlo o rodear al enemigo. En el cuerpo ya están los seis |

En `Niebla` el rojo de vértice es la opacidad. En `Rayo` es 1 en el núcleo y 0 en el halo.
`T_Giro_Luz`: R encendido, G número de tambor (1 a 6, dividido entre 6), B dibujo del parche. Un tambor va encendido si `Carga` (0 a 6) llega a su número.

## Regenerar

    python Arte/Giro/giro.py      # con bpy 5.3; GIRO_LADO=1024 hace una prueba rápida
    python Arte/Giro/revisar.py salida.png --giro 60 Arte/Filo/Anims/Filo_Correr.fbx:0.2
    python Arte/Giro/carrera.py   # después de giro.py

Busca `GIRO_OK` y `GIRO_ANIM_OK`. Si cambian `vado.py`, `Arte/Vado/pintura.py` o `ronin.py`, vuelve a generarlo y revísalo.

## Pendiente

- Importarlo en Unreal y comparar con la lámina. Cuando el código lo cargue, añadir su carpeta a `DirectoriesToAlwaysCook`. Falta decidir tamaño de texturas y detalle a distancia: tiene unos 77 000 triángulos más la línea.
- Animaciones de ataque, salto, esquiva y golpe recibido. Mientras tanto sirven las de Filo, aunque los dedos no cierran del todo sobre las varas.
- La estela de rayos al correr: en la vista previa está dibujada aparte, en el juego será un efecto.
- Habilidades, selector, red (`Papel` 4) y sonido.
