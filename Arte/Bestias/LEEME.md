# Bestias (PROVISIONAL)

Los enemigos de la mina rehechos desde cero: Acechador, Fundidor, Polilla, Centinela (mini jefe), Iria (jefa) y su cría.
Diseño, nombres y colores son una propuesta: los deciden Fred y Jean.

| Archivo | Qué hace |
|---|---|
| `taller.py` | Herramientas de escultura (volúmenes suaves), materiales y estudio de luz |
| `acechador.py`, `fundidor.py`, `polilla.py`, `centinela.py`, `iria.py`, `cria.py` | Forma, huesos y colores de cada uno |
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

Con `-Bestias=Iria,Cria` el importador trae solo esas y no toca los assets de las demás.

`acabado.py` reescribe el `.blend`: los retoques hechos a mano en Blender se pierden.

## En el juego

- `AMonstruoPrueba::VestirBestia` pone el cuerpo nuevo. Si faltan los assets, sale el modelo anterior.
- `-FaunaOriginal` muestra los modelos anteriores, para comparar.
- Brillo de la piel: `Gama` y `Claro` en cada `MI_*`. `ImportarBestias.py` los vuelve a poner; cámbialos ahí.
- Contacto: el clip `Ataque0` del Acechador y del Centinela empieza unas centésimas antes del daño (`Cierre` en `MostrarBestia`) para que la boca o las hojas se cierren al pegar. El cuerpo se adelanta o se aparta (`AvanceBestia`) para llegar al jugador sin atravesarlo. Si una embestida choca antes de tiempo, el clip salta al aterrizaje. Si cambias los tiempos en `animar.py`, revisa esos números.
- Medirlo: `-dx11 -SinMenu -ValidarVeta -PruebaPoses -Especie=0..3 -UseFixedTimeStep -FPS=60 -UserDir=<perfil>` escribe `SINCRO` con la posición de la boca, las hojas o el aguijón y su distancia al jugador.
- Daño, alcance y tiempos de ataque no cambiaron. Los disparos salen de la boca, el aguijón o el pecho del modelo nuevo. La zona donde se golpea al Centinela es más alta.

## Iria y su cría

- Iria: reina insecto con corona de hueso, dos guadañas y alas de vitral que lleva plegadas. La cría comparte materiales, alas y máscara.
- Al 66 % de vida despega y pelea en el aire el resto del combate. Baja a tijera y embestida, sube para la salva y se clava en el suelo con el pulso: ahí y al aturdirla es cuando mejor se la alcanza.
- El actor de Iria marca el nivel sobre el que vuela (el suelo que pisa el jugador) y `AMonstruoPrueba::Volar` levanta desde ahí la malla y la cápsula de golpes. El anfitrión decide el movimiento; el invitado lo suaviza.
- "Llamada de la colmena" (ataque 4, siempre el último) trae crías. Mueren con ella y no dan botín.
- Vuelo libre: `MoverEnVuelo` alterna pasadas cercanas y lejanas con inercia, persigue un 30 % más rápido si el jugador se aleja, sube y baja con el suelo que él pisa y cruza huecos. La carga es una pasada larga que lo atraviesa. El pulso la deja clavada en el suelo: es el momento de pegarle. Tras un aturdimiento no la vuelven a derribar en 3,2 s.
- Panel F7: Iria tiene altura de vuelo, crías por llamada y máximo de crías. "Cría de Iria" tiene su propia fila. Con altura 0 no vuela. "Velocidad de vuelo" (680) es lo rápida que persigue; con 0 se queda flotando.
- Clips: en tierra `Carga0-4`/`Ataque0-4`; en el aire, los mismos con `V` delante, más `Despegue`.

Pruebas (con `-UserDir` temporal y `-AjustesEnemigos=<ini temporal>`):

- `-SinMenu -ValidarVeta -PruebaPoses -Especie=4` (Iria, combate entero) y `-Especie=5` (cría).
- `-SinMenu -PruebaPelea -PeleaParte=3 [-PeleaArcher] [-PeleaBlink] [-PeleaNido] [-PeleaFotos]`: pelea medida contra Iria en la caverna abierta (o en su nido). `VUELO_QA` da rapidez, distancia y altura.
- `-RedVeta -RedQA -RedIriaQA` en dos procesos: comparar `IRIA_RED` del anfitrión y del invitado.
