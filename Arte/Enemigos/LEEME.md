# V1 · Fauna de Veta-9 · PROVISIONAL

Modelos y animaciones de Veta-9. Filo aparece en el estudio como referencia de escala. El cuerpo térmico del Fundidor reemplaza la propuesta mecánica. La emisión procede de la bolsa gular y de los ojos.

![Frente](Frente.png)
![Valores](Valores.png)

[Perfil](Perfil.png) · [Espalda](Espalda.png) · [Partículas y proyectiles](Efectos.png)

| Actor | Triángulos | LOD1 | Huesos | Rasgo que debe leerse desde la cámara |
| --- | ---: | ---: | ---: | --- |
| Acechador | 18 626 | 9 684 | 16 | Mandíbula en herradura entre seis patas arqueadas. Mirada ámbar |
| Fundidor | 20 876 | 10 854 | 8 | Costillas móviles, colmillos curvos, membrana coral y crestas de mineral |
| Polilla | 17 220 | 8 954 | 5 | Abdomen suspendido bajo dos abanicos de cuarzo. Ojos cian |

El violeta identifica el mineral común. Cada cuerpo es una malla con islas de geometría superpuestas y un esqueleto independiente. La asignación de pesos por segmento es inicial. Revisar la continuidad en mandíbula, patas, fuelles y alas en las poses extremas antes de integrar. Las dimensiones completas incluyen patas, alas y puntas. Comprobar el torso respecto a la cápsula existente y ajustar únicamente el arte. El estudio usa centímetros, eje vertical Z y vista de frente desde -Y.

Las seis mallas estáticas son escoria, aguja, aturdimiento, savia, chispas y polvo. Están ocultas en el render de grupo. Las partículas usan las trayectorias existentes. Los clips de muerte pliegan el Acechador, separan las extremidades del Fundidor y cierran las alas de la Polilla. El material compartido emplea cuatro mapas de 2048 × 2048. Color en sRGB, normal OpenGL con inversión de verde al importar en Unreal, ORM con oclusión blanca, rugosidad y metal en RGB y Luz para emisión. Asignar los atlas por separado al importar los FBX.

## Reproducir en Blender 5.3

Desde la raíz del repositorio, con Blender en PATH y Git LFS descargado, ejecutar en PowerShell. Los comandos generan otra copia. Reservar la opción --reemplazar para una salida desechable, pues sobrescribe el trabajo manual.

```powershell
blender -b --python-exit-code 1 -P Arte/Enemigos/Fauna.py -- "$PWD" "$PWD/Saved/FaunaEstudio"
blender -b Saved/FaunaEstudio/Fauna.blend --python-exit-code 1 -P Arte/Enemigos/validar.py -- --catalogo
blender -b Saved/FaunaEstudio/Fauna.blend --python-exit-code 1 -P Arte/Enemigos/Exportar.py -- "$PWD/Saved/FaunaFBX"
```

Fauna.py reutiliza el estudio de Arte/V0/sheet.py y el cuerpo y color de Arte/Ronin. Para cambios manuales, abrir Fauna.blend y ejecutar los dos últimos comandos sobre la copia editada. Exportar.py requiere un directorio nuevo y una sesión de Blender en segundo plano porque reinicia la escena para cada comprobación. No guarda el maestro modificado. Mallas.json documenta triángulos y dimensiones del original. FBX/Control.json registra triángulos, dimensiones y huesos de las dos resoluciones. Ninguno sustituye al catálogo de ejecución.

## Revisión de Jean y Fred

1. Comparar el tamaño de la boca con Filo y la lectura de las patas en perfil.
2. Verificar que el Fundidor se reconoce de espaldas por la ventilación.
3. Revisar si las alas y los ojos de la Polilla mantienen el tono deseado para la mina.
4. Confirmar que los tres se distinguen sin color en Valores.png.

## Movimiento e integración

[Acciones editables](Acciones/Acciones.blend) contiene los 21 clips, siete por esqueleto a 60 fps. Elegir el esqueleto en el editor de acciones y seleccionar el clip del mismo actor. Los nombres de huesos Caldera, Fuelle, Visor y Piston se conservan por compatibilidad interna y ahora corresponden al tronco, la bolsa gular, la cabeza y las patas. Para regenerar otras copias usar un directorio inexistente.

```powershell
blender -b Arte/Enemigos/Fauna.blend --python-exit-code 1 -P Arte/Enemigos/Animar.py -- "$PWD/Saved/AccionesFauna"
```

El importador usa los archivos de Arte/Enemigos. Revisar el resultado antes de reemplazar los FBX. Con el editor cerrado y previo aviso al equipo, ejecutar el comando desde la raíz. Sobrescribe mallas, material y texturas en Content/Fauna. Conserva secuencias ya importadas para proteger ajustes manuales. Para actualizar una secuencia existente, reimportar explícitamente su FBX desde Unreal.

```powershell
& "$HOME/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" "-ExecutePythonScript=$PWD/Arte/Enemigos/ImportarFauna.py" -dx11 -RenderOffscreen -unattended -nop4 -nosound
```

Verificar FAUNA_IMPORT_OK. Usar el editor completo para los LOD estáticos. El material necesita soporte para mallas esqueléticas e instanciadas. El catálogo Distrito::Fauna carga la apariencia. Las cápsulas, trayectorias y daño siguen en el sistema anterior. Los anclajes de la corona y los dardos del jefe usan los componentes ocultos anteriores. Revisar el equipo de élite, los apoyos en las pendientes y el cambio de LOD en movimiento.

## Control de integración

| Antes | Ahora |
| --- | --- |
| ![Fundidor mecánico](Juego/Anterior.png) | ![Fundidor biológico](Juego/Fundidor.png) |
| ![Polilla inicial](../V0/Antes/Archer/interfaz_A09_polilla.png) | ![Polilla de cuarzo](Juego/Polilla.png) |
| ![Acechador inicial](../V0/Antes/Distrito/D29_acechador.png) | ![Acechador](Juego/Acechador.png) |

Build Win64 Development, importación con FAUNA_IMPORT_OK y pruebas de Archer, combate base y Distrito. El combate base terminó con 644 de daño, 10 golpes y dos bajas. El paso fijo de estas capturas no mide rendimiento. La iluminación puntual del dojo desactiva sombras en SalaEntrenamiento.cpp. Revisar el contacto de patas en V7. La caída de la Polilla usa el desplazamiento ya existente. Todavía falta un desvanecimiento de cuarzo por material y fragmentación fina del Fundidor.

## Movimiento y contraluz

`FaunaAnimInstance` mezcla los clips y apoya las patas con `PasoPatas.h`. El salto, el retroceso y la caída se suman en
`MonstruoPrueba::ImpulsoFauna`. Los enganches de élite siguen a sus huesos. Tras ejecutar `ImportarFauna.py`, ejecutar
`ContraluzFauna.py` para recuperar el borde claro (`Borde` y `ColorBorde` en `M_Fauna`). Pruebas en
[Arácnidos](../Minas/Aracnidos/LEEME.md).
