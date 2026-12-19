# Faro · Centro de operaciones de Veta-9

[Abrir la comparativa en el navegador](Comparar.html) · [Plano de trabajo](Plano.svg) · [Vista exterior](Antena.png) · [Acceso](Esclusa.png) · [Puesto](Puesto.png) · [Copiloto](Vigia.png)

El puente del ascensor lleva a dos esclusas con turbinas. En el techo se distinguen el reflector y las antenas desde el desembarco. Dentro, las placas centrales apuntan hacia el frente de perforación. Los dos bancos de observación dejan libre la vista inclinada al pozo. El copiloto lleva casco de obra, manómetro y una pinza levantada.

Las pantallas auxiliares llevan gráficas estáticas de relieve, niveles, barrido y vibración pintadas en Blender. La cámara central y el indicador de progreso siguen controlados por el taladro en Unreal. Las butacas y el copiloto son decorados fijos.

## Alcance técnico

- Se añaden doce mallas de escenario en `Content/Minas/Faro`. Las once de estructura y equipo se agrupan por sector y tienen dos niveles de detalle. En total suman 145 078 triángulos de cerca y 71 135 de lejos, incluidos los 114 de la señalética que conserva su geometría. Las piezas no se importan como objetos individuales por cada tornillo.
- Dos materiales con ocho mapas originales de 2048 × 2048. Astillero combina pavonado, esmalte, cobre, goma, metal desgastado y pilotos. Lectura distribuye la instrumentación, los emblemas y las placas en dieciséis celdas. Color y Luz en sRGB, ORM y Normal en datos lineales. Se invierte el verde de la normal al importar.
- `PlanetaMinas.cpp` coloca el conjunto a 8330, −1250, 3620 cm en coordenadas locales de la mina. Solo se instala con Legado y si están disponibles las doce mallas. Las estructuras originales mantienen el suelo, las colisiones, el ascensor y la navegación. El cristal y la señal de la cámara se ven en las capturas de Unreal.
- `NaveTiendaBlockout.cpp` añade el recorrido de fotos a las pruebas de desarrollo. Se puede aislar la sala previa con `-FaroOriginal`.

## Recrear el arte

1. Abrir el editable `Faro.blend` en Blender 5.3 para retocar el arte. El archivo incorpora los mapas. El guion de construcción es `Faro.py` y llama a `Pintura.py`. Sin `--regenerar` el generador rechaza sobrescribir el editable. Con esa opción se respalda el blend en `Saved/RespaldoFaro` antes de reconstruir. Guardar también aparte los FBX y los mapas externos modificados a mano.
2. Desde esta carpeta, para regenerar desde cero, ejecutar `blender -b --python-exit-code 1 -P Faro.py -- --regenerar`. Validar con `blender -b Faro.blend --python-exit-code 1 -P Validar.py`. Se revisan UV, tangentes, escalas, normales y los huecos de paso, pulsador, turbinas, contador y pantalla.
3. Abrir el mismo archivo de entrada con `-P Detalle.py` para obtener los FBX secundarios y `Detalle.json`. Ejecutar por separado `-P Luz.py` para revisar los cuatro renders de Cycles. Carga la estructura de `../Legado/Legado.blend` solo para las vistas. No guardar la escena del render encima del original.
4. Compilar `JeanErickEditor Win64 Development` y usar `UnrealEditor-Cmd.exe <proyecto> -ExecutePythonScript=<ruta absoluta a Importar.py> -dx11 -RenderOffscreen -unattended -nop4` con un directorio de usuario de pruebas. La importación de LOD requiere el subsistema del editor. Revisar once líneas `FARO_LOD1` y la línea `FARO_IMPORT_OK`. Si se modifican modelos de Legado o de Operaciones, volver a comprobar las alineaciones desde ambos puentes.

## Comprobaciones

Añadir a la ejecución de Unreal `-game -dx11 -RenderOffscreen -windowed -ResX=960 -ResY=540 -SinMenu -ValidarVeta -UseFixedTimeStep -FPS=60 -unattended`. Usar para cada pasada un `-UserDir` independiente, un `-abslog` distinto y uno de los siguientes modos.

| Modo | Verificación |
|---|---|
| `-FotosFaro` | Doce cámaras de jugador con Filo. Repetir con `-FaroArcher` y alternar `-FaroOriginal` en ambos casos. |
| `-PruebaOperaciones` | Subida a 3620, diez tramos por el puente, la sala y el ventanal y bajada hasta 0. |
| `-PruebaSondeo` | Activación, avance de la imagen de la cámara y apertura de la sima. Entre inicio y fractura transcurrieron 60,000 segundos de juego. |

`python Pruebas.py <archivo.log> ...` comprueba los registros de esta compilación. El visor incluye 48 capturas del recorrido y seis del ciclo del taladro con Filo. Las imágenes pueden variar en animación y posición de la cámara por la simulación. Las flechas izquierda y derecha recorren vistas. El control deslizante separa antes y después.

## Rendimiento

Cuatro pasadas locales en orden sin, con, con y sin Faro sobre la misma compilación Development de Windows, DX11, cámara del jugador en modo pacífico y renderizado fuera de pantalla. Sustituir la resolución por 1920 × 1080 y añadir `-FotosFaro -MedirFaro -csvCaptureFrames=1480 -NoVSync -ExecCmds="t.MaxFPS 0"`. `python Medir.py <archivo.csv> ...` usa FrameTime, descarta los 360 primeros fotogramas y promedia los 1120 siguientes. El 1 % bajo usa la media de los doce tiempos más lentos.

| Pasada | Media, fps | 1 % bajo, fps | Mediana, ms | Máximo, ms |
|---|---:|---:|---:|---:|
| Base 1 | 122,9 | 77,9 | 7,82 | 14,34 |
| Faro 1 | 116,2 | 73,1 | 8,24 | 15,48 |
| Faro 2 | 116,3 | 73,9 | 8,25 | 15,19 |
| Base 2 | 122,7 | 77,4 | 7,86 | 15,90 |

La mediana sube unos 0,4 ms por fotograma. Estas cifras solo describen la sala en esta máquina. Quedan por medir el combate intenso y la sesión de dos jugadores.

## Para revisar juntos

- Al salir del ascensor, distinguir el reflector sobre el cristal y ver los dos ventiladores exteriores.
- Mirar al pozo entre las consolas y regresar por la otra puerta sin engancharse.
- Activar el taladro con E, mirar la perforación desde la consola y comprobar la apertura de la sima.
