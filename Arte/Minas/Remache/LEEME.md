# Remache · Ferrocarril de Veta-9

[Comparador del juego](Comparar.html) · [Plano de taller](Plano.svg) · [Vagoneta de expedición](MangoJuego.png) · [Familia industrial](Depositos.png)

En el comparador local, elige entre Filo y Archer y usa las flechas para recorrer las 17 posiciones. Arrastra la separación para comparar ambas versiones. Son 68 capturas de Unreal tomadas en partida a 960 × 540. Se necesitan los archivos de Git LFS.

## Decisiones de taller

La vagoneta pequeña tiene seis alojamientos, un borde tapizado para el pasajero y una bocina de pera al lado del manillar. Los discos de rodadura quedan a 70 cm del centro. El pivote animado sigue a 57 cm, con la diferencia de 13 cm modelada en la propia rueda. El radio nominal sigue en 21 cm.

Los cuatro almacenes operativos tienen esmalte azul y dos flechas de luz turquesa enfrentadas. Las otras diez tolvas llevan mena violeta, escombro oscuro o un cierre cruzado. Cuatro cajas que en la explanada parecían suspendidas sobre las ruedas ahora tienen cuna de acero, cojinetes, ejes, ballestas y costillas. Las marcas N9 (Nadir, antes V9) son pintura en la chapa.

- `CarretillaJE.cpp` elige el carro, sus ruedas y sus sombras. Se mantienen la suspensión, los controles, el asiento, las velocidades y los puntos de carga.
- `PlanetaMinas.cpp` usa ocho grupos de instancias a partir de `PosicionesRemache.inl`. La tolva original invisible conserva su colisión. Los nuevos modelos se montan sin colisión.
- `NaveTiendaBlockout.cpp` incluye `PruebaRemache.inl` solo en el recorrido de validación. Las tomas se programan con el jugador y su cámara. Las dos últimas muestran el asiento y las muestras.
- `Posiciones.py` reproduce los centros de `Ferrocarril.py` y `Colonia.py`. Con `--verificar` comprueba el archivo de posiciones del proyecto. Si se cambia el ferrocarril, comparar el resultado antes de actualizarlo.

## Blender 5.3

Desde este directorio, en sesiones separadas. Si ya existe el editable, el generador se detiene salvo que se indique `--regenerar`. Esa opción respalda la escena en `Saved/RespaldoRemache` y reemplaza la escena y mapas generados. Guarda aparte cualquier retoque de exportaciones.

```powershell
blender -b --python-exit-code 1 -P Remache.py -- --regenerar
blender -b Remache.blend --python-exit-code 1 -P Validar.py
blender -b Remache.blend --python-exit-code 1 -P Detalle.py
blender -b --python-exit-code 1 -P RevisarFBX.py
blender -b Remache.blend --python-exit-code 1 -P Luz.py
blender -b Remache.blend --python-exit-code 1 -P Luz.py -- --juego Mango Rescate
python Posiciones.py --verificar
```

`Remache.py` monta las piezas de Expedicion, Tolvas, Escombro y Colonia. `Pintura.py` pinta en Blender un atlas de dieciséis superficies, con Color, Normal OpenGL, ORM y Luz de 2048 × 2048. El importador invierte el canal verde de la normal. Los 11 originales suman 34 530 triángulos. Los 11 modelos del catálogo de juego suman 21 882 en LOD0 y 10 053 en LOD1 antes de instanciar. El vagón móvil completo, incluidas sus cuatro ruedas, usa 5972 y 2742 respectivamente. El retorno de los 22 FBX dio una diferencia máxima entre cotas de 2,65 cm en la carga mineral.

## Unreal 5.9

Revisa los renders antes de importar. `Importar.py` escribe solo los paquetes de Remache en `/Game/Distrito`. Para reimportar, coordina con el equipo y ejecuta desde la raíz con `$ue` apuntando a Engine.

```powershell
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" "-ExecutePythonScript=$PWD/Arte/Minas/Remache/Importar.py" -dx11 -RenderOffscreen -unattended -nop4
& "$ue/Build/BatchFiles/Build.bat" JeanErickEditor Win64 Development "-Project=$PWD/JeanErick.uproject" -WaitMutex -NoHotReloadFromIDE
python Arte/Minas/Ferrocarril/ComprobarAgujas.py
```

Confirma `REMACHE_IMPORT_OK` y once líneas `REMACHE_LOD1`. En cada pasada del juego usa `-game -SinMenu -UseFixedTimeStep -FPS=60 -unattended -nop4` y rutas de prueba independientes en `-UserDir` y `-abslog`. Para captura añade `-dx11 -RenderOffscreen -windowed -ResX=960 -ResY=540 -ExecCmds="t.MaxFPS 0,DisableAllScreenMessages"`. Pasa los registros completos a `python Pruebas.py`.

| Ensayo | Resultado del 19 de diciembre |
| --- | --- |
| `-ValidarVeta -FotosRemache` | 15 posiciones iguales antes y después, asiento y seis muestras. Repetido con `-RemacheArcher`. La referencia añade `-RemacheOriginal`. |
| `-ValidarVeta -PruebaTren` | Guardado y retirada en los cuatro depósitos. El vagón atraviesa el portón y llega a la misma posición que antes. |
| `-ValidarVeta -PruebaMango` | Subida, asiento, bajada, manillar, salida y liberación. 630 cm/s en vía y 210 fuera. |
| `-PruebaCarro` | Seis muestras, intento de robo y recuperación con descarga de las seis en la nave. |
| `-ValidarVeta -PruebaAgujas -RegresoVagon -nullrhi -NoSound` | Prueba sin render. Descenso hasta Z = −2946 cm y vuelta al apartadero en vía con una muestra. El verificador del trazado recorrió 32 768 combinaciones de ida y vuelta. |
| `-RedVeta -RedQA -Pacifico -RedCarroQA` | Dos procesos en el mismo equipo. Filo empujó, Archer viajó sentado y bajó. [Vista del invitado](Cooperativo.png). Falta una partida entre equipos por Internet. |

Para medir, añade `-MedirRemache -NoVSync -csvCaptureFrames=1560` a la prueba de fotos con Filo, cambia la resolución a 1920 × 1080 y mantén `t.MaxFPS 0`. Ejecuta con y sin `-RemacheOriginal`. Pasa los CSV a `Medir.py`. El script descarta los 120 primeros cuadros y calcula el 1 % bajo sobre los 15 más lentos de los 1440 restantes.

| DX11 en modo pacífico | Media (fps) | 1 % bajo (fps) | Mediana (ms) |
| --- | ---: | ---: | ---: |
| Antes | 134,5 | 88,4 | 7,68 |
| Remache | 132,7 | 81,0 | 7,73 |

Una pasada por versión con los cambios de posición de la prueba. Hay variación entre escenas. Estas cifras no describen una pelea ni una partida en línea.

## Qué revisar en partida

1. En el apartadero de la nave, acercarse al manillar y pulsar E. Comparar la posición de los aros y los rieles en las curvas.
2. Con dos jugadores, subir al borde, sentarse con E y usar H mientras el compañero empuja. Revisar la capa de Archer cerca de la carga.
3. En el viaducto, guardar y retirar una muestra en la tolva de flechas turquesa. El resto forma parte del escenario.
