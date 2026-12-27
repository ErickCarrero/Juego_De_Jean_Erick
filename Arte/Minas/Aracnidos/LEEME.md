# Arácnidos de la Sima

Nahra, Huso y Viuda por piezas: tórax, abdomen, dos colmillos y patas de tres tramos. Nahra conserva el aspecto de
`SM_M_Nahra`. Huso y Viuda se remodelaron con sus mismas funciones y su atlas.

## Regenerar

1. `blender -b -P Arte/Minas/Aracnidos/Aracnidos.py`. Escribe 18 FBX, `Aracnidos.blend` y la vista. Comprobar `ARACNIDOS_OK`.
2. `Arte/Minas/Aracnidos/ImportarAracnidos.py` como commandlet de Python con `-AllowCommandletRendering -dx11`.
   Con `-nullrhi` el material no compila. Crea `/Game/Minas/Aracnidos`.

## Movimiento

`AracnidoVeta.cpp` planta cada pie en el suelo y resuelve la pata con FABRIK. `PosturaDeseada` define el gesto de cada
ataque, el aturdimiento, el rugido de la segunda fase y la muerte. En red el servidor replica `Elegido` y `TelegrafoTotal`
y cada jugador calcula la postura en su pantalla. Los daños, alcances y tiempos no cambian.

## Pruebas

Usar `-UseFixedTimeStep -FPS=60` y un `-UserDir` propio. Las fotos quedan en `Saved/FotosViaje`.

- `-SinMenu -ValidarVeta -PruebaAracnidos -Casta=0|1|2` para Huso, Viuda y Nahra. Registra `ARACNIDO_QA`.
- `-SinMenu -ValidarVeta -PruebaPoses -Especie=0|1|2|3` para Acechador, Fundidor, Polilla y Centinela. Registra `POSES_QA`.
- Patrulla con `-RedQA -RedVenenoQA` y `-RedQA -RescateQA -Pacifico`. La segunda debe registrar `RESCATE_RED` una vez.

> Desde el 27 de diciembre los modelos activos son los de [Arte/Aracnidas](../../Aracnidas/LEEME.md). Estos quedan para comparar con `-AracnidoOriginal`.
