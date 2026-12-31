# Giro · Modelo

![Giro](Giro_vistas.jpg)

Velocista (PROVISIONAL: nombre, habilidades y cifras). Este es el aspecto del 29 de diciembre de 2026: Fred dio una imagen, aprobó el concepto en 3D y pidió ponerlo en el juego sin tambores. Compara siempre con [la lámina](Giro_lamina.jpg). El anterior (armadura de templo, nube por melena y seis tambores) queda en el historial, en `87e8779`.

**Idea:** una entidad de la tormenta hecha para correr. Cuerpo orgánico añil con tendones y venas de luz, armadura dorada gastada en hojas con pico, cuernos en forma de rayo, cresta hacia atrás, la cara es una sola línea de rayo, un cristal en el pecho y dos garras en cada pie. El relámpago le asoma en codos, caderas y rodillas. Lleva dos dagas de energía que se unen en una lanza doble. A máxima velocidad el azul pasa a dorado. La carga por correr se nota en más rayos por el cuerpo.

Habilidades, teclas y cifras: [Docs/Giro.md](../../Docs/Giro.md).

## Archivos

| Archivo | Qué es |
|---|---|
| `giro.py` | Construye todo. `hoja` hace las placas afiladas, `coraza` las que abrazan un miembro y `fusion` la carne; usa partes de `Arte/Vado/vado.py`, `Arte/Ronin/ronin.py` y el esqueleto de `Arte/Archer/Tormenta` |
| `pintura.py` | Colores, UV y horneado (4096), a partir de `Arte/Vado/pintura.py` |
| `revisar.py` | Fotos con las animaciones del juego sin abrir Unreal |
| `carrera.py` | Animaciones propias a 60 fps, con el esqueleto común y las manos cerradas sobre las dagas |
| `Giro_Reposo.fbx` | De pie, 4 s en bucle |
| `Giro_Trote.fbx`, `Giro_Carrera.fbx` | Correr a 600 y a 800 cm/s: a esa velocidad el pie apoyado no patina |
| `Giro_Fondo.fbx` | A fondo (tecla C), 1350 cm/s: muy inclinado, con los brazos y las dagas hacia atrás. En dorado |
| `ataques.py` | Golpes y habilidades: `Giro_Golpe`, `Giro_GolpeIzq`, `Giro_Redoble`, `Giro_Lanza`, `Giro_Quiebro`, `Giro_Taladro`, `Giro_Impacto`. `Giro_Herida` y `Giro_Arranca` aún no se usan |
| `piezas.py` | Relámpagos (`SM_GiroChispa0` a `2`, 1 m sobre +X), `SM_GiroAnillo` (radio 50 cm), iconos `T_Hab_G_*` y el retrato `Content/Slate/Patrulla_Giro.png` |
| `ImportarGiro.py`, `Tools/MaterialGiro.py` | Llevan todo a `/Game/Personajes/Giro` y crean sus materiales, con los parámetros `Carga` (0 a 6), `Dorado` (0 a 1), `Fase` y `Brio` (movimiento). `-SoloDaga` trae solo la daga. Los de la daga son de `Tools/MaterialDaga.py`; el importador los crea y, ejecutado solo, el script arma además la estela |
| `fotos.py` | Fotos dentro de Unreal, sin compilar |
| `SKM_Giro.fbx` | Cuerpo con el esqueleto común de 126 huesos. Ranuras `Giro`, `Linea` y `Rayo`; ya no usa `Niebla` y las formas de tela van vacías |
| `Daga/SM_Dagger.fbx` | Daga de energía según las medidas de Fred: 50 cm (15 de empuñadura y 35 de hoja), punta a +Z y origen en el centro del agarre. Mallas `SM_Dagger_Hilt`, `SM_Dagger_Energy` (hoja y núcleo; UV con V de base a punta; rojo de vértice 1 en el lomo) y `SM_Dagger_Aura`, más `Socket_TrailBase` y `Socket_TrailTip`. `giro.py` escribe su sitio en cada mano (`VARA`, en metros) |
| `SM_GiroTambor.fbx` | Un tambor. Ya no se usa en el juego (pedido de Fred); se conserva la pieza |

En `Rayo` el rojo de vértice es 1 en el núcleo y 0 en el halo, el verde es el recorrido de 0 a 1 a lo largo del rayo y el azul una semilla por rayo: con eso el material los hace ondular y fluir.
`T_Giro_Luz`: R encendido, G número de tambor (el suelto es el 1, 1/6), B dibujo del parche. Solo el tambor sin uso lleva número.

## Carrera y placas

`Giro_carrera.mp4` compara la carrera de antes y la de ahora dentro del juego. Las medidas y la prueba están en [Giro](../../Docs/Giro.md). La malla trae seis formas para que las hombreras y los cuernos se muevan con inercia: `ImportarGiro.py` falla si faltan.

## Tamaño

En el juego la malla se ve al 87 % (`GiroJE::Talla`); los archivos de esta carpeta siguen a tamaño completo y no hay que escalarlos. `Giro_talla.jpg` lo compara con los demás y con el de antes.

## Piernas

La malla lleva las piernas un 28 % más largas que el esqueleto común (`LARGO` en `giro.py`; Fred las veía cortas). El esqueleto y los clips no cambian: Unreal escala la traslación de pelvis, muslo, pantorrilla y pie (`AnimationScaled`), y los clips avanzan 1,28 veces más. `carrera.py` y `ataques.py` se hicieron con las proporciones de antes: para rehacer un clip pon antes `LARGO = 1`.

## Regenerar

    python Arte/Giro/giro.py      # con bpy 5.3; GIRO_LADO=1024 hace una prueba rápida
    python Arte/Giro/revisar.py salida.png --giro 60 Arte/Filo/Anims/Filo_Correr.fbx:0.2
    python Arte/Giro/carrera.py   # después de giro.py
    python Arte/Giro/ataques.py
    python Arte/Giro/piezas.py

Busca `GIRO_OK`, `GIRO_ANIM_OK`, `GIRO_ATAQUES_OK` y `GIRO_PIEZAS_OK`. Si cambian `vado.py`, `Arte/Vado/pintura.py` o `ronin.py`, vuelve a generarlo y revísalo.

## Pendiente

- Tamaño de texturas y detalle a distancia: tiene unos 113 000 triángulos más la línea.
- Salto y golpe recibido propios: usa los de Filo.
