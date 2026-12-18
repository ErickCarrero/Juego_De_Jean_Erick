# V0 · Evidencia y reproducción

[Guía de arte](../Guia-arte.md) · [Comparativa de M2](../Humo/LEEME.md)

## Alcance

Se generaron 83 imágenes de referencia de 1920 × 1080 antes de cambiar M2. Se conservaron los originales sin edición. Cargar con Git LFS. Las localizaciones siguen iguales en esta fase. La única comparación de un cambio visual corresponde al lanzamiento y la silueta de Archer.

| Carpeta | Imágenes | Argumentos añadidos a -game | Marcador final |
|---|---:|---|---|
| [Distrito](Antes/Distrito) | 29 | `-SinMenu -FotosNave -FotosDistrito` | DISTRITO_FOTOS_FIN |
| [Viaje](Antes/Viaje) | 22 | `-SinMenu -FotosViaje` | FOTOS_VIAJE_FIN |
| [Interfaz](Antes/Interfaz) | 17 | `-PruebaInterfaz` | INTERFAZ_FIN |
| [Archer](Antes/Archer) | 15 | `-PruebaInterfaz -PruebaArcher` | PRUEBA_ARCHER_FIN |

La primera ejecución de Distrito coincidió con otra partida que ocupaba el puerto local del complemento MCP. Las fotos salieron y la repetición independiente finalizó sin ese error. El primer comando del menú recibió sus caracteres por separado. Se cerró ese proceso de prueba y se repitió con el parámetro correcto.

## Cómo repetir

Usar un perfil aislado por prueba y una sola instancia a la vez. Ejecutar desde la raíz del repositorio. El ejemplo usa la prueba de Archer. Sustituir sus opciones por cada fila de la tabla. El modo de fotos fija el paso de simulación y no sirve para medir rendimiento.

```powershell
$engine = "$HOME/Epic Games/UE_5.9/Engine"
& "$engine/Build/BatchFiles/Build.bat" JeanErickEditor Win64 Development "-Project=$PWD/JeanErick.uproject" -WaitMutex -NoHotReloadFromIDE
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" -game -PruebaInterfaz -PruebaArcher -UseFixedTimeStep -FPS=60 "-UserDir=$PWD/Saved/RevisionV0/" -dx11 -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -unattended -NoSplash -nop4
```

El editor compiló en Win64 Development. Se repitieron los cuatro recorridos, `-SinMenu -PruebaFilo` y `-SinMenu -PruebaCombate -Build=base`. Los recorridos de pozo y gruta dieron 0 fallos en 481 y 741 muestras respectivamente. Combate terminó con 10 golpes y 2 bajas. Se verificó en las dos últimas corridas de Archer el marcador PRUEBA_FRASCO mano=1 y cuatro PRUEBA_HUMO con ok=1. La prueba comprueba el contacto con la mano con una tolerancia de 20 cm, dos estados activos y dos posteriores, incluido un intento durante la recarga. No sustituye la inspección visual.

El primer material translúcido desaparecía en la captura. La versión final usa máscara tramada y prepara el material en la selección del personaje en el editor. En una prueba intermedia en tiempo real con fotografías, la escritura de PNG retrasó la observación de los 1,92 s hasta después del fin del efecto. Repetir por separado las fotos a paso fijo y el perfil libre sin fotos.

## Rendimiento de referencia

Prueba de Archer en entrenamiento, DX11, 1920 × 1080, RenderOffscreen. Para repetir, sustituir `-UseFixedTimeStep -FPS=60` por `-PerfilSinFotos -csvCaptureFrames=2550 -csvNoProcessingThread`. Ejecutar `python Arte/V0/Medir.py ruta_al_csv salida.csv`. No compartir el perfil bruto, que puede contener rutas locales.

[Serie de tiempos](Muestra.csv) · Cuadros 1551–2550 del CSV, 5,947 segundos de juego. Media de **168,2 FPS** y **85,7 FPS** para el 1 % más lento, calculado como 1000 dividido por la media de los diez tiempos más altos en milisegundos. El mayor tiempo fue 18,63 ms. La muestra excluye carga, no mide una partida completa ni acredita el objetivo de rendimiento de V7.

## Auditoría y muestrario

El inventario de paquetes se congeló antes de incorporar el frasco. Los índices de código se regeneraron con las líneas de la entrega. Regenerar el registro en otra carpeta para conservar el original. Se inspeccionan las dependencias de los materiales dentro de /Game, incluidas las de instancias. Un vínculo a un material de motor no cuenta como textura propia. Un atlas compartido sí cuenta como textura de proyecto.

```powershell
New-Item -ItemType Directory -Path Saved/RegistroV0
Copy-Item Arte/V0/Registro.py Saved/RegistroV0
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" -run=pythonscript "-script=$PWD/Saved/RegistroV0/Registro.py" -nullrhi -unattended
python Arte/V0/Auditar.py
blender -b --python-exit-code 1 -P Arte/V0/sheet.py -- "$PWD/Saved/MuestrarioNuevo"
```

Auditar.py utiliza la instantánea local Registro.json junto al script y reescribe los CSV de auditoría. El muestrario crea superficies de estudio y cuatro atlas pintados en Blender. El directorio de salida debe estar vacío. Ninguna esfera ni placa del estudio se importa como pieza del mundo.
