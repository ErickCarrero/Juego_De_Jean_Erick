# Veta-9 · Colonia y lanzadera

La [referencia de llegada](../Conceptos/Veta-9/01-Colonia.png) define los tonos de arenisca, el metal pintado y la nave marfil. El mapa se genera en el actor PlanetaMinas. Las medidas de Blender están en centímetros y el eje Y se refleja al exportar.

## Regeneración

Desde la raíz, con Blender 5.3, ejecutar en orden los siguientes comandos. El primero reescribe los FBX, el atlas, las texturas y Minas.blend. Editar las fuentes Python antes de regenerar para conservar los cambios.

1. `blender -b --factory-startup --python-exit-code 1 -P Arte/Minas/Minas.py` ejecuta también Colonia.py, LuzColonia.py y Lanzadera.py. La escena agrupada contiene piezas en sus orígenes de exportación.
2. `blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/ComprobarRuta.py` comprueba la altura a lo largo de tres líneas entre rampa y gruta.
3. `blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/RenderLanzadera.py` crea la escena aislada Lanzadera.blend y la imagen Lanzadera.png con Cycles.
4. Con el proyecto cerrado, ejecutar UnrealEditor-Cmd.exe con la ruta del proyecto, `-run=pythonscript`, `-script=` seguido de la ruta absoluta de ImportarMinas.py y `-AllowCommandletRendering -unattended`. Verificar MINAS_IMPORT_OK. Esto actualiza los recursos de /Game/Minas.
5. Ejecutar el proyecto con `-game -FotosViaje` para renovar las capturas de Saved/FotosViaje. La prueba se cierra sola. Revisar 08, 09 y 10 y el mensaje FOTOS_VIAJE_FIN.

## Luz y movimiento

T_Explanada contiene polvo, marcas de vías y sombras fijas calculadas contra la geometría estática. Regenerarla si cambian edificios o rocas. Las luces locales de PlanetaMinas iluminan también a los actores móviles. Los rayos son planos aditivos sin colisión. El efecto varía según el ángulo de cámara.

En NaveExterior, SM_M_Lanzadera sigue a Cuerpo y SM_M_Tren sigue a Patas. La rampa y los propulsores siguen controlados por Unreal. Las colisiones del casco y del tren usan las formas simplificadas originales. Mantener libres la bisagra en X = −1050 y la zona de desembarco.

## Pozo industrial

El [segundo concepto](../Conceptos/Veta-9/02-Pozo.png) guía la vista desde el mirador. Minas.py ejecuta Pozo.py después de la colonia. SM_M_Pozo incluye los túneles, la pasarela, las galerías secundarias y el conjunto suspendido. SM_M_Vapor utiliza planos aditivos sin colisión. T_Pozo aporta el color y T_Faros la emisión de las balizas.

La ruta principal sale del portal de la colonia en X = 2200, gira a la izquierda y recorre medio círculo de radio 4500 cm en torno a X = 8450. Los dos descansos de los extremos son planos. Las diez rampas intermedias bajan 300 cm cada una. La entrada de la antigua bajada está en X = 14700 y Z = −3000. PlanetaMinas aplica un desplazamiento de (12500, 0, −3000) a la gruta, su fauna, sus luces y las plataformas inestables. Mantener sincronizado ese desplazamiento con ComprobarRuta.py.

En el registro de la prueba de viaje buscar `POZO ruta`, `POZO rescate` y `FOTOS_VIAJE_FIN`. Revisar las capturas 11_veta9_pozo, 14_veta9_pasarela y 15_veta9_retorno. La broca y la jaula son estáticas. Los desvíos hacia el taladro en los descansos 3 y 7 conectan dos puentes altos y tres galerías bajas. La caída se recupera por debajo de Z = −8650. En las galerías primera y tercera se puede saltar por las plataformas de mantenimiento.

Galerias.py genera los ramales y las salas de bombas, mineral y turbinas en los descansos 5, 8 y 10. Cada sala permite subir por una rampa o por los bloques de carga. Para actualizar solo las mallas del pozo y la colonia con sus materiales existentes, usar `$env:VETA_POZO='1'` antes de generar e importar y `Remove-Item Env:VETA_POZO` al terminar. No combinar con VETA_GRUTA. El archivo de trabajo Minas.blend se regenera completo.

Ejecutar ComprobarRuta.py en Blender tras regenerar. La prueba de Unreal con `-SinMenu -ValidarVeta -ProbarGalerias -UserDir=<directorio_de_prueba>` usa un perfil desechable, toma seis capturas y valida los pisos. Buscar `GALERIAS muestras=1498 fallos=0`. Probar manualmente los saltos, la recogida de muestras y el regreso a la nave.

## Gruta bioluminiscente

[La tercera imagen conceptual](../Conceptos/Veta-9/03-Gruta.png) guía la composición desde la entrada. Editar las costillas, los hongos, el cauce y el cráneo en Gruta.py, que se ejecuta desde Minas.py. Las luces puntuales y las posiciones de las plataformas se ajustan en PlanetaMinas.cpp.

Para exportar e importar solo la gruta y su conexión con la cueva, ejecutar `$env:VETA_GRUTA='1'` en PowerShell antes de los pasos de regeneración. Minas.blend se vuelve a generar completo. Al terminar, ejecutar `Remove-Item Env:VETA_GRUTA` para volver al flujo completo.

Con `-FotosViaje`, revisar la entrada en 12_veta9_gruta y el fondo en 13_veta9_repisa. Buscar `GRUTA ruta muestras=741 fallos=0` en el registro. La prueba comprueba el suelo del corredor central. Probar a mano la subida por las plataformas inestables y la vuelta al pozo.

Comparar 12_veta9_gruta con 12b_veta9_corriente, tomada un segundo después con la misma cámara. En Unreal, M_Agua combina dos muestras de T_Agua con velocidades distintas. La coordenada U crece aguas arriba y la distancia entre coordenadas determina la velocidad aparente en cada tramo. Mantener la textura en modo de repetición en ambos ejes. La vista de Blender muestra la textura estática.

## La Sima

[Galerías y arena de Nahra](Estratos/LEEME.md) · [Proyectores y acecho](Guardia/LEEME.md)

## [Legado industrial](Legado/LEEME.md)

Revestimiento de la colonia, la entrada, las cubiertas, la estación de bombeo y el pozo. Regenerar después de modificar las mallas base de Minas. Consultar [antes y después](Legado/Comparar.html).

## [Nácar · Gruta del leviatán](Nacar/LEEME.md)

La base de Minas conserva las colisiones. Nácar viste el cauce, los fósiles, los hongos y las geodas de la gruta. Para regenerar, leer primero el orden de exportación de los LOD de Blender. [Abrir las diez comparaciones](Nacar/Comparar.html).

## [Faro · Centro de operaciones](Faro/LEEME.md)

Desde la llegada del ascensor hasta la consola de perforación. El kit de Blender se apoya en Legado y no altera el suelo ni el recorrido. [Comparar los dos personajes y el ciclo del taladro](Faro/Comparar.html).
