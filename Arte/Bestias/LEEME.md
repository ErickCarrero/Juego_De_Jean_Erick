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
- Contacto: el clip `Ataque0` del Acechador y del Centinela empieza unas centésimas antes del daño (`Cierre` en `MostrarBestia`) para que la boca o las hojas se cierren al pegar. El cuerpo se adelanta o se aparta (`AvanceBestia`) para llegar al jugador sin atravesarlo. Si una embestida choca antes de tiempo, el clip salta al aterrizaje. Si cambias los tiempos en `animar.py`, revisa esos números.
- Medirlo: `-dx11 -SinMenu -ValidarVeta -PruebaPoses -Especie=0..3 -UseFixedTimeStep -FPS=60 -UserDir=<perfil>` escribe `SINCRO` con la posición de la boca, las hojas o el aguijón y su distancia al jugador.
- Iria (el jefe) sigue con el cuerpo anterior.
- Daño, alcance y tiempos de ataque no cambiaron. Los disparos salen de la boca, el aguijón o el pecho del modelo nuevo. La zona donde se golpea al Centinela es más alta.
