# Giro · Modelo

![Giro](Giro_vistas.jpg)

Velocista (PROVISIONAL: nombre, habilidades y cifras). Fred aprobó el aspecto el 28 de diciembre de 2026; compara siempre con [la lámina](Giro_lamina.jpg), salvo los tambores: desde el 29 de diciembre flotan sueltos, sin arco en la espalda, por pedido de Fred. Ya está en Unreal ([fotos](Giro_unreal.jpg)).

**Idea:** una tormenta que aprendió a correr. Dentro no hay nadie: bobinas de cobre y una armadura de templo sujetan el relámpago, por eso la cintura y los codos están abiertos. La cara es una sola línea de rayo. Los seis tambores flotan sueltos a su alrededor, se encienden al correr y enseñan a todo el equipo cuánta fuerza tiene guardada. A máxima velocidad el azul pasa a dorado. Su arma son dos pararrayos cortos que se unen en una lanza doble.

Habilidades, teclas y cifras: [Docs/Giro.md](../../Docs/Giro.md).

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
| `ataques.py` | Golpes y habilidades: `Giro_Golpe`, `Giro_GolpeIzq`, `Giro_Redoble`, `Giro_Lanza`, `Giro_Quiebro`, `Giro_Taladro`, `Giro_Impacto`. `Giro_Herida` y `Giro_Arranca` aún no se usan |
| `piezas.py` | Relámpagos (`SM_GiroChispa0` a `2`, 1 m sobre +X), `SM_GiroAnillo` (radio 50 cm), iconos `T_Hab_G_*` y el retrato `Content/Slate/Patrulla_Giro.png` |
| `ImportarGiro.py`, `Tools/MaterialGiro.py` | Llevan todo a `/Game/Personajes/Giro` y crean sus materiales, con los parámetros `Carga` (0 a 6) y `Dorado` (0 a 1) |
| `fotos.py` | Fotos dentro de Unreal, sin compilar |
| `SKM_Giro.fbx` | Cuerpo con el esqueleto común de 126 huesos y las formas `Caida`, `Vuelo`, `Sesgo` y `Onda`. Ranuras `Giro`, `Linea`, `Niebla` y `Rayo` |
| `SM_GiroVara.fbx` | Una vara. Punta a +Z y origen en el puño. Se usa dos veces; `giro.py` escribe su sitio en cada mano (`VARA`, en metros) |
| `SM_GiroTambor.fbx` | Un tambor. En el juego seis copias flotan alrededor (`GiroJE::Flota`); el cuerpo ya no lleva ninguno |

En `Niebla` el rojo de vértice es la opacidad. En `Rayo` es 1 en el núcleo y 0 en el halo.
`T_Giro_Luz`: R encendido, G número de tambor (el suelto es el 1, 1/6), B dibujo del parche. Un tambor va encendido si `Carga` llega a su número: el juego pone 6 o 0 en cada copia.

## Regenerar

    python Arte/Giro/giro.py      # con bpy 5.3; GIRO_LADO=1024 hace una prueba rápida
    python Arte/Giro/revisar.py salida.png --giro 60 Arte/Filo/Anims/Filo_Correr.fbx:0.2
    python Arte/Giro/carrera.py   # después de giro.py
    python Arte/Giro/ataques.py
    python Arte/Giro/piezas.py

Busca `GIRO_OK`, `GIRO_ANIM_OK`, `GIRO_ATAQUES_OK` y `GIRO_PIEZAS_OK`. Si cambian `vado.py`, `Arte/Vado/pintura.py` o `ronin.py`, vuelve a generarlo y revísalo.

## Pendiente

- Tamaño de texturas y detalle a distancia: tiene unos 77 000 triángulos más la línea.
- Salto y golpe recibido propios: usa los de Filo.
