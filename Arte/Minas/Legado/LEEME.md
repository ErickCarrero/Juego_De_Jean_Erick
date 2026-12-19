# Veta-9 · Legado industrial

[Plano de masas](Diseno.svg) · [Render de la entrada](Portico.png) · [Sala de bombeo](Bombeo.png) · [Comparación en el juego](Comparar.html)

## Del exterior al fondo

La insignia de la concesión permite reconocer la entrada desde la nave. Las huellas de orugas enlazan la explanada con la excavadora. En las casetas de los trabajadores se alternan toldos, respiraderos y bajantes. La arenisca y las flores secas del exterior dejan paso a los estratos de roca fría y a las láminas de acero oxidado del pozo.

La cámara de extracción tiene grupos de bombeo, cableados combados, ventilación y un cabezal de izado con volantes concéntricos. Las bocas de las galerías 5, 8 y 10 se reconocen por una, dos o tres ópticas sobre el marco. El cuarzo invade las salas del fondo. El motor superior, la cabina y el bisel del pulsador son fijos. El movimiento del taladro, la pantalla y la interacción siguen a cargo del sistema de sondeo.

## Archivos y regeneración

Trabajar desde la raíz con Blender 5.3 y centímetros. Guardar una copia de las ediciones manuales antes de usar `--regenerar`. Sin esa opción el generador protege el editable. Al regenerar, también crea un respaldo del archivo anterior en `Saved/RespaldoLegado` antes de pintar o exportar. El generador lee `../Minas.blend`, `../Mallas.json` y la pintura original de la explanada. Cada cara del escenario se asigna al conjunto correspondiente. Los cortes submilimétricos del socavón se limpian en el modelo visible.

```text
blender -b --python-exit-code 1 -P Arte/Minas/Legado/Legado.py -- --regenerar
blender -b Arte/Minas/Legado/Legado.blend --python-exit-code 1 -P Arte/Minas/Legado/Validar.py
blender -b Arte/Minas/Legado/Legado.blend --python-exit-code 1 -P Arte/Minas/Legado/Luz.py
UnrealEditor-Cmd.exe <ruta absoluta a JeanErick.uproject> -run=pythonscript -script=<ruta absoluta a Importar.py> -unattended -AllowCommandletRendering -dx11 -RenderOffscreen -nop4 -NoSplash
```

El importador usa `/Game/Minas/Legado` y emite `LEGADO_IMPORT_OK`. La variable opcional `VETA_PIEZA` permite actualizar una familia por su etiqueta en Mallas.json. Distrito y Torre reutilizan los materiales de Colonia y Pozo. Los otros cinco conjuntos llevan color, normales, oclusión/rugosidad/metal y emisión. El script pinta las texturas dentro de Blender y el importador invierte el canal verde del mapa normal.

| Malla | Triángulos | Acabado |
| --- | ---: | --- |
| Distrito | 102 880 | Colonia original |
| Cantera | 119 011 | Arenisca, 1024 |
| Patio | 1 452 | Polvo y huellas, 2048 |
| Torre | 80 598 | Pozo original |
| Estria | 140 882 | Basalto, 1024 |
| Cubierta | 3 182 | Acero, 1024 |
| Maquinaria en diez sectores | 326 526 | Herrajes, vegetación y ópticas, 2048 |

En total se dibujan hasta 774 531 triángulos en estas dieciséis mallas frente a 216 616 en las tres originales. Diferencia de 557 915 triángulos y 20 mapas nuevos. Las tres mallas anteriores se ocultan al cargar el lote completo y conservan la colisión. El equipamiento adicional carece de colisión. Se agrupa por posición para facilitar el descarte por cámara. Los conductos del norte, sur y fondo reciben la sombra de la estructura sin proyectar sombras dinámicas adicionales. La cámara, los recorridos y el combate conservan sus parámetros.

## Verificación

- Abrir Comparar.html en local. Cada pareja sale de la misma posición del jugador en `-game -dx11 -SinMenu -ValidarVeta -FotosLegado -UseFixedTimeStep -FPS=60 -UserDir=<carpeta de prueba>`. Usar una carpeta distinta por pase y añadir `-VetaOriginal` para la base. La última toma es una referencia de la gruta contigua.
- Para medir, añadir `-MedirLegado -csvCaptureFrames=1720 -NoVSync -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ExecCmds="t.MaxFPS 0"`. Medir.py calcula los FPS a partir de FrameTime real, omite el arranque y usa los cuadros 361 a 1690. El 1 % bajo es el inverso de la duración media de los 14 cuadros más lentos. Incluye los saltos de cámara. Es una prueba de escenario en modo pacífico y no mide el peor combate.

- Para repetir el aterrizaje, ambos rescates, la plataforma inestable y la vuelta a la tienda sin que el combate altere la medición, usar `-FotosViaje -ViajePacifico` por separado. También hay pasadas con `-ValidarVeta -PruebaRamales`, `-ValidarVeta -PruebaAgujas -RegresoVagon` y `-ValidarVeta -PruebaOperaciones`. No reutilizar la carpeta de perfil de una partida real.

## Revisión en pareja

1. Comprobar desde la rampa que se reconoce la insignia del acceso y el hueco del portón.
2. Llevar el vagón por los tres ramales y cruzar la entrada de cada sala.
3. Mirar el cabezal del motor desde el puente y comprobar la cámara de la consola.
4. Recorrer el sector de ventilación al fondo del pozo con el perfil Rendimiento.
5. Comparar el coste en una expedición con dos jugadores y enemigos.

## Resultados del 19 de diciembre de 2026

UnrealEditor Development en DX11, GeForce RTX 4060, 1920 × 1080, modo pacífico y la misma ruta de cámara. Cada muestra abarca 1330 cuadros, sin escritura de capturas durante el recorrido.

| Pase | FPS medios | 1 % bajo | Mediana | Cuadro más lento |
| --- | ---: | ---: | ---: | ---: |
| Escenario anterior | 152,3 | 116,0 | 6,53 ms | 12,76 ms |
| Legado | 121,6 | 45,6 | 8,01 ms | 161,18 ms |
| Legado, repetición | 121,2 | 86,8 | 8,20 ms | 15,92 ms |

La media bajó aproximadamente un 20 %. El primer pase de Legado registró una espera en el hilo de juego durante FlushAsyncLoading en el cuadro 1634 al entrar en la gruta. Coincidió con la carga de AMB_Gruta y no se reprodujo al repetir. Comprobar la primera visita con caché fría y medir un combate real antes de dar por cerrado el rendimiento.

En las pruebas de ruta se comprobaron 481 puntos del pozo, 1498 de galerías y 741 de gruta sin fallos. Pasaron ambos rescates, caída de plataforma, viaje de ida y vuelta, 64 muestras de guiado de vagoneta, regreso a la rampa con carga, ascensor y diez tramos de acceso y regreso de Operaciones. Las pruebas son locales y automatizadas.
