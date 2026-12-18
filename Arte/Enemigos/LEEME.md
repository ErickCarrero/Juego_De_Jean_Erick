# V1 · Fauna de Veta-9 · PROVISIONAL

Revisión de siluetas previa a animación. Filo se incluye en el estudio solo como referencia. No se ha sustituido ningún recurso del juego.

![Frente](Frente.png)
![Valores](Valores.png)

[Perfil](Perfil.png) · [Espalda](Espalda.png) · [Partículas y proyectiles](Efectos.png)

| Actor | Triángulos | LOD1 | Huesos | Rasgo que debe leerse desde la cámara |
| --- | ---: | ---: | ---: | --- |
| Acechador | 18 626 | 9 684 | 16 | Mandíbula en herradura entre seis patas arqueadas. Mirada ámbar |
| Fundidor | 17 582 | 9 142 | 8 | Caldera baja, rejilla incandescente y tuberías de retorno. Núcleo coral |
| Polilla | 17 220 | 8 954 | 5 | Abdomen suspendido bajo dos abanicos de cuarzo. Ojos cian |

El violeta identifica el mineral común. Cada cuerpo es una malla con islas de geometría superpuestas y un esqueleto independiente. La asignación de pesos por segmento es inicial. Revisar la continuidad en mandíbula, patas, fuelles y alas en las poses extremas antes de integrar. Las dimensiones completas incluyen patas, alas y puntas. Comprobar el torso respecto a la cápsula existente y ajustar únicamente el arte. El estudio usa centímetros, eje vertical Z y vista de frente desde -Y.

Las seis mallas estáticas son escoria, aguja, aturdimiento, savia, chispas y polvo. Están ocultas en el render de grupo. Falta animar los efectos y las muertes. El material compartido emplea cuatro mapas de 2048 × 2048. Color en sRGB, normal OpenGL con inversión de verde al importar en Unreal, ORM con oclusión blanca, rugosidad y metal en RGB y Luz para emisión. Asignar los atlas por separado al importar los FBX.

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

Pendientes la aprobación visual, animaciones, importación, capturas equivalentes a V0, prueba de combate y rendimiento.
