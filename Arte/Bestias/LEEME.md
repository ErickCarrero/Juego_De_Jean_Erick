# Bestias (PROVISIONAL)

Los cuatro enemigos de la mina rehechos desde cero: Acechador, Fundidor, Polilla y Centinela (mini jefe).
Diseño, nombres y colores son una propuesta: los deciden Fred y Jean.

| Archivo | Qué hace |
|---|---|
| `taller.py` | Herramientas de escultura (volúmenes suaves), materiales y estudio de luz |
| `acechador.py`, `fundidor.py`, `polilla.py`, `centinela.py` | Forma, huesos y colores de cada uno |
| `prueba.py` | Imagen de prueba, sin pasar por Unreal |
| `acabado.py` | Escultura → malla de juego, texturas, esqueleto, FBX y `.blend` |
| `animar.py` | Animaciones → `Acciones/AN_*.fbx`; también hojas de poses |
| `ImportarBestias.py` | Importa todo a `/Game/Fauna/Bestias` (corre en el editor de Unreal) |

## Rehacer uno

```
blender -b -P acabado.py -- acechador
blender -b Acechador.blend -P animar.py
UnrealEditor-Cmd.exe <ruta>\JeanErick.uproject -run=pythonscript -script=<ruta completa>/ImportarBestias.py -AllowCommandletRendering
```

`acabado.py` reescribe el `.blend`: los retoques hechos a mano en Blender se pierden.

## En el juego

- `AMonstruoPrueba::VestirBestia` pone el cuerpo nuevo. Si faltan los assets, sale el modelo anterior.
- `-FaunaOriginal` muestra los modelos anteriores, para comparar.
- Brillo de la piel: `Gama` y `Claro` en cada `MI_*`. `ImportarBestias.py` los vuelve a poner; cámbialos ahí.
- Iria (el jefe) sigue con el cuerpo anterior.
- Daño, alcance y tiempos de ataque no cambiaron. La zona donde se golpea al Centinela es más alta.
