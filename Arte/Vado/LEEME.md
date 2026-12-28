# Vado · Modelo

![Vado](Vado_vistas.jpg)

Tercer personaje (PROVISIONAL: nombre, habilidades y cifras). Fred y Jean aprobaron el aspecto el 27 de diciembre de 2026. Ya está importado en `/Game/Personajes/Vado` ([comparación con la lámina](Vado_unreal.jpg)). Se elige en Personajes. Habilidades y prueba: [Vado](../../Docs/Vado.md).

Usa el mismo esqueleto de 126 huesos que Archer y las formas `Caida`, `Vuelo`, `Sesgo` y `Onda` que mueve `UKitFilo::MoverManto`, así que admite las animaciones actuales.

| Archivo | Qué es |
|---|---|
| `vado.py` | Construye el cuerpo, la capa, la niebla y el Aro. Usa partes de `Arte/Ronin/ronin.py` y el esqueleto de `Arte/Archer/Tormenta` |
| `pintura.py` | Colores, UV y horneado de `T_Vado_Color`, `T_Vado_Mascara` y `T_Vado_Luz` (4096), con los canales de Filo |
| `revisar.py` | Fotos con las animaciones del juego sin abrir Unreal |
| `postura.py` | `Vado_Reposo`: su postura propia, con la mano sobre el Aro. Se corre después de `vado.py` |
| `montaje.py` | `Vado_unreal.jpg`: la lámina junto a las fotos del motor |
| `carrera.py` | `Vado_Carrera`: carrera rápida erguida, con el Aro en la espalda y los brazos libres. Se corre después de `vado.py` |
| `golpes.py` | Las poses de combate (`Vado_Quieto`, `Golpe`, `GolpeIzq`, `Cierre`, `Escudo`, `Abre`, `Encrucijada`, `Caida`, `Impacto`, `Niebla`), los dos puños y los jirones. Se corre después de `vado.py` |
| `insignias.py` | Los emblemas `T_Hab_V_*` y el retrato `Content/Slate/Patrulla_Vado.png` |
| `ImportarVado.py` | Importa todo en `/Game/Personajes/Vado`. `-SoloMaterial` deja las mallas como están y `-SoloGolpes` trae solo lo de `golpes.py` e `insignias.py` |
| `Tools/MaterialVado.py` | `MI_VadoAnime`, `M_VadoLinea`, `M_VadoNiebla` (translúcido) y `M_VadoPortal` |

## Piezas

- `SKM_Vado`: ranuras `Vado`, `Linea` y `Niebla`. En `Niebla` el rojo de vértice es la opacidad de cada jirón, no la oclusión.
- `SM_VadoAro`: el Aro cerrado, de un metro. En la espalda va unido a `spine_04`.
- `SM_VadoAroMitad`: uno de los dos aros abiertos. Su eje es Z.
- `SM_VadoPortal`: el fondo del portal, con el mismo centro y eje que la mitad. Se escala con ella para el Paso doble.
- `SM_VadoPuno` y `SM_VadoPunoIzq`: antebrazo y puño que salen por un aro. Origen en el codo y puño hacia +X.
- `SM_VadoBruma`: jirones cobrizos para el borde de un aro.
- `SM_VadoAguja`: la aguja de la cara, suelta para poder girarla. Gira sobre su Z y apunta a +Y. Va en `head`, en la posición del visor que `vado.py` escribe en el registro (`VISOR`, en metros).

El sombreado sigue la lámina aprobada: luz solo donde la forma mira a la lámpara, sombra honda casi negra y tinta gruesa. Compara siempre con `Vado_lamina.jpg`.

## Regenerar

Desde la raíz del repositorio, con Blender o con `pip install bpy`. Tarda algo más de un minuto; `VADO_LADO=1024` hace una prueba rápida con texturas pequeñas.

```powershell
blender -b --factory-startup --python-exit-code 1 -P Arte/Vado/vado.py
python Arte/Vado/revisar.py salida.png --giro 25 Arte/Filo/Anims/Filo_Correr.fbx:0.2
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript -AllowCommandletRendering -dx11 "-script=$PWD/Arte/Vado/ImportarVado.py"
```

Busca `VADO_OK` en los dos casos. Las fotos de `revisar.py` imitan los materiales del juego; el acabado final se comprueba en Unreal.

Si cambia `ronin.py`, vuelve a generar a Vado y revísalo: comparte sus funciones.
Para verlo en el motor: `-PruebaVistas -PruebaModelo -VadoQA`, o la prueba de `Docs/Vado.md`.

## Pendiente

- En `Vado_Impacto` el puño queda a la altura de la rodilla: los brazos no llegan al suelo en esa postura.
- El humo del casco sigue a la cabeza y a las formas de la capa. No tiene física.
