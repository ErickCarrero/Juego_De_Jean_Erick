# Brújula · Interior de la nave

[Comparar dentro del juego](Comparar.html) · [Plano de trabajo](Plano.svg) · [Vista de Blender](Interior.png) · [Escafandra](Escafandra.png) · [Visor](Casco.png) · [Armero](Armero.png) · [Escotilla](Umbral.png)

Abre el HTML localmente con las cuatro carpetas de fotos al lado. Cambia de puesto con las flechas y arrastra la separación central. Las 14 posiciones se repiten con Filo y Archer en las dos versiones. Se usa la cámara del personaje. El tiempo del holograma, la postura y el tráfico a través de las ventanas pueden variar.

## Qué se ve

Al entrar, la pista de luz del piso conduce al proyector. Los aros de cobre repiten la forma de la escotilla, la base del holograma y la vitrina. Las juntas oscuras separan las placas de cerámica y las líneas de servicio del techo convergen hacia la Bio-Terminal. El grafito se concentra en los laterales para contrastar con el traje, los casilleros y la luz fría del puente.

- `Traje.py` modela la escafandra de exposición de 18 776 triángulos. Tiene visor, cierre respiratorio, guantes con dedos modelados, suelas, mochila y placas sobre tejido flexible. Es un maniquí estático.
- `Armeria.py` contiene los anclajes de la vitrina, las tres armas de muestra y los seis huecos del casillero.
- `Casco.py` y `Gobierno.py` contienen la estructura del puente, la popa, el techo, la cubierta, los instrumentos y el pedestal del proyector.
- `Pintura.py` genera tres juegos de cuatro atlas de 2048 × 2048 en Blender. Calafate cubre equipo y armazón, Bitácora la instrumentación y Cerámica la cubierta. Color y Luz usan sRGB. Normal y ORM se leen como datos, con inversión de verde para la normal en Unreal. Los gráficos auxiliares son decorativos.
- `Mallas.json` recoge las 13 mallas de 108 010 triángulos en conjunto. `Detalle.json` registra los 11 LOD1 de 52 868 triángulos. Las señales y el plano del suelo mantienen 94 adicionales en la distancia. El presupuesto es por conjunto de la nave, con piezas agrupadas para reducir llamadas de dibujo. El costado, el traje y el pedestal concentran la mayor parte de la geometría.

## Integración

`Source/JeanErick/NaveBase.cpp` activa el lote completo mediante `Distrito::FKit` cuando las trece piezas están disponibles. Conserva la nave anterior como respaldo. Todas las mallas nuevas son visuales y carecen de colisión. El rótulo de armadura se apoya sobre la tapa nueva. Las bandas y los aros antiguos del piso se crean únicamente con la versión de respaldo para evitar superficies superpuestas. Se conservan el cristal, la pantalla funcional, el holograma, sus destinos, los módulos, las interacciones y el suelo físico. El material de los adornos cercanos recorta la geometría que taparía la cámara a menos de 91 cm. La cubierta se mantiene opaca.

Para regenerar desde esta carpeta con Blender 5.3 y el ejecutable en PATH, revisa primero las ediciones manuales. La opción `--regenerar` guarda el editable anterior en `Saved/RespaldoBrujula` y sobrescribe las exportaciones. Sin ella, el generador se detiene si encuentra el editable.

```powershell
blender -b --python-exit-code 1 -P Brujula.py -- --regenerar
blender -b Brujula.blend --python-exit-code 1 -P Validar.py
blender -b Brujula.blend --python-exit-code 1 -P Detalle.py
blender -b Brujula.blend --python-exit-code 1 -P Luz.py
```

`Validar.py` comprueba superficies, UV, tangentes, atlas empaquetados, volumen del traje y cruces con las zonas de acceso, los seis módulos y los seis compartimentos de carga. Tras revisar los renders y coordinar cambios de assets con el equipo, desde la raíz del proyecto usa el editor con renderizado. La operación reemplaza solo los archivos de Brújula en `/Game/Distrito`.

```powershell
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" "-ExecutePythonScript=$PWD/Arte/Brujula/Importar.py" -dx11 -RenderOffscreen -unattended -nop4
```

`$ue` apunta a la carpeta Engine de UE 5.9. Confirma `BRUJULA_IMPORT_OK` y 11 entradas `BRUJULA_LOD1`. Compila JeanErickEditor Win64 Development. Para cada prueba usa una carpeta de usuario de prueba separada, un log diferente y las opciones `-game -dx11 -RenderOffscreen -windowed -SinMenu -FotosNave -UseFixedTimeStep -FPS=60 -unattended -NoSplash -nop4`.

| Parámetros adicionales | Comprobación |
| --- | --- |
| `-FotosBrujula` | 14 poses con Filo, 960 × 540. Añade `-BrujulaArcher` para Archer y `-BrujulaOriginal` para el antes de cada uno. |
| `-FotosDistrito` | 29 tomas de contexto del distrito. |
| `-FotosDistrito -FotosCarga` | Guardar y retirar una muestra en nave y tienda, comprobar columnas. |
| Ninguno | 18 fotos de terminal, bahías, compras y destino. |
| `-FotosBrujula -MedirBrujula -csvCaptureFrames=1680 -NoVSync -ResX=1920 -ResY=1080` | Mismas posiciones sin capturas PNG. Usar `-ExecCmds="t.MaxFPS 0"` y repetir con `-BrujulaOriginal`. |

Pasa los logs de importación y juego a `python Pruebas.py` y los CSV de Unreal a `python Medir.py`. La prueba de cámara está en `NaveTiendaBlockout.cpp` y se excluye de Shipping.

## Resultado del 19 de diciembre de 2026

Unreal 5.9, Development, DX11, renderizado fuera de pantalla con el juego y la cámara de Filo. Cuatro pasadas con salida solicitada de 1920 × 1080, sin sincronización vertical. El paso fijo controla el reloj de simulación. Se mide el tiempo real de cuadro del CSV del motor. Se descartan los primeros 360 cuadros de cada pasada y se miden los siguientes 1320. El 1 % bajo usa los 14 cuadros más lentos de cada pasada.

| Orden | Interior | FPS medios | 1 % bajo | Mediana en ms | Peor cuadro en ms |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Anterior | 141,4 | 95,9 | 6,99 | 12,74 |
| 2 | Brújula | 125,6 | 92,8 | 7,93 | 14,16 |
| 3 | Brújula | 125,6 | 92,4 | 7,91 | 12,95 |
| 4 | Anterior | 142,1 | 100,9 | 6,97 | 13,08 |

La mediana por cuadro aumentó unos 0,94 ms. Estas cifras corresponden al interior de la nave en solitario. Quedan por medir el combate de Veta-9 y una partida de dos jugadores con esta versión.

Se verificaron las 56 capturas emparejadas por posición, el guardado y la retirada de muestras en los tres puestos, nueve comprobaciones de pilares, las 29 vistas del distrito y el recorrido de 18 tomas en la consola. Tras las compras había dos módulos instalados, 70 créditos y destino Veta-9. Durante la revisión se elevó el letrero de la vitrina y se retiraron las bandas antiguas que se solapaban con el piso del puente.

## Para probar jugando

1. Entrar por la escotilla, pasar junto al holograma y rodear el traje con la cámara muy baja. Mirar el cambio de visibilidad cerca de las piezas nuevas.
2. Depositar una muestra de gran tamaño en un casillero y recuperarla. Comprobar la legibilidad del contador.
3. Subir la rampa por ambos lados, comprar una mejora y fijar un destino. Mirar los módulos desde el pasamanos.
4. Revisar la transición entre la nave y la tienda con dos jugadores y una conexión real.
