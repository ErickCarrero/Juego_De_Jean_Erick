# Dúo de Veta-9 · PRUEBA / PROVISIONAL

En una partida local, conecta un mando y aterriza en Veta-9. Cierra los menús y pulsa **F8** en terreno despejado. Pulsa F8 de nuevo para retirar al invitado. El viaje de regreso también termina el dúo.

- Arriba juega el anfitrión con teclado y ratón. Lleva el vagón, hace las interacciones de misión y gestiona el botín y la economía.
- Abajo juega el acompañante con el primer mando. Recibe el otro personaje para dar cobertura. Su selección y progresión individual no se guardan.
- La vida y la distancia del compañero aparecen abajo a la izquierda. El indicador cambia de color con 30 % de vida o menos.
- Las llaves son comunes y la muerte de cualquiera puede hacer perder el lote. Las bajas de combate se muestran por personaje.
- Los dos activan minas y plataformas. Cruzad en fila. Si el vagón se queda debajo del portón, recuperad el manillar y empujadlo hasta despejar la abertura.
- En pantalla dividida se suspende el contorno que consulta la profundidad de la pantalla completa. Se restaura al salir. Falta adaptar ese material a dos cámaras.
- El modo en línea, el chat de voz y el guardado independiente quedan pendientes.

## Pasajero del vagón

Salta encima del vagón con las manos vacías. El anfitrión puede sentarse y bajarse con E, y tocar la bocina con H. El acompañante usa la cruceta arriba para subir o bajar y derecha para la bocina. La pausa mínima entre toques es de 1,8 segundos.

Solo hay un asiento, en el borde delantero del vagón de expedición. En dúo, el anfitrión empuja con E junto al mango y el acompañante viaja. Si el anfitrión se sienta, el carro queda estacionado. El asiento no quita capacidad de carga. Mientras viajas puedes mirar alrededor pero no atacar. Un golpe que causa daño te tira del vagón. Si se oye el freno al intentar bajar, avanzad hasta que haya suelo libre.

La animación editable está en `Arte/Siro/Pasajero.blend`. Para regenerarla, ejecuta Blender con `-b -P Arte/Siro/Tensar.py -- Arte/Filo/SKM_Filo.fbx carpeta_nueva --pasajero` y revisa el resultado antes de sustituir los archivos. En Unreal usa el importador de gestos con `-SoloPasajero`.

## Reproducir la sesión en desarrollo

Con el juego cerrado, prepara una carpeta nueva y aislada. Crea los archivos de turno en su subcarpeta `Saved` antes de lanzar el juego. Usa `-game -SinMenu -DuoQA -UserDir=<carpeta>/ -UseFixedTimeStep -FPS=60 -dx11` en UnrealEditor-Cmd. Solo para desarrollo.

Cada `Turno1.txt`, `Turno2.txt` y sucesivos contiene siete números separados por espacios. Primero la duración en segundos. Después X, Y locales en cm y acción de cada personaje. 1 empuja el carro (solo anfitrión), 2 ataca con el principal al objetivo visible más cercano, 3 camina y 4 intenta un salto y ataque aéreo de Archer en un turno de tres segundos. El modo 5 intenta montar y el 6 bajar. En estos modos Y indica el ángulo de cámara y X normalmente vale 0. Para probar la bocina usa X=1. Para simular un impacto usa X=2 durante un solo cuadro de 0,015 segundos. Los parámetros opcionales `-DuoPacifico` y `-DuoInvertido` permiten ensayar sin enemigos o intercambiar personajes. La cámara y el movimiento de prueba son automáticos. Al acabar cada turno el tiempo se ralentiza hasta recibir el siguiente. Termina siempre con `-1 0 0 0 0 0 0`. Las capturas quedan en `Saved/FotosViaje` y las trazas llevan el prefijo DUO.

Ejemplo con un archivo por línea

```
6 0 0 1 -1900 5 2
6 -2340 120 2 -2050 -360 2
6 -2570 -200 2 -2010 -580 2
-1 0 0 0 0 0 0
```

## Prueba de campo

En la primera incursión, al segundo 47 el conductor conservaba 84 PV y la escolta bajó a 30. Soltar el carro y retroceder juntos permitió ganar distancia. Dejarlo en la abertura nos entorpeció el regreso. En la segunda, el conductor cruzó solo y la escolta quedó fuera con 12 PV. Conviene probar primero la coordinación con mando físico y la lectura del portón antes de subir el daño. También queda probar una expedición completa con regreso, muerte y reconexión del mando.
