# Aracnidas: Huso, Viuda y Nahra

Modelos nuevos de las tres arañas de la Sima, con el mismo taller que [Bestias](../Bestias/taller.py). PROVISIONAL, como el resto del catálogo. Vida, daño, tiempos de ataque y colisiones no cambian.

| Araña | Idea | Aviso del ataque |
|---|---|---|
| Huso | cazadora de patas de aguja; su vientre es un huso envuelto en seda sobre un núcleo cian | alza las dos agujas delanteras y arquea el huso como un escorpión; las clava al frente |
| Viuda | acorazada de cobre oxidado con el veneno enjaulado entre costillas | se agacha de frente y el vientre sube y se hincha; al morder se vacía |
| Nahra | matriarca de basalto y brasas, con corona de astas (una partida) y la puesta colgando bajo el vientre | se alza con las guadañas; en Corona rota quedan clavadas en el suelo |

## Archivos

- `comun.py`: herramientas en coordenadas del juego (+X al frente) y materiales. `huso.py`, `viuda.py`, `nahra.py`: forma, colores y `PLANO` (medidas del cuerpo).
- `forja.py`: `blender -b -P forja.py -- huso prueba <salida>` hace una vista previa; sin `prueba` hornea y deja `FBX/`, `Texturas/` y `Huso.blend`. Termina en `FORJA_OK`.
- `ImportarAracnidas.py`: importa a `/Game/Fauna/Aracnidas`. Se corre con el editor (`-ExecutePythonScript`), no como commandlet, o salen sin LOD. Debe terminar en `ARACNIDAS_IMPORT_OK 28`, con `lod=3` en todas.

Si cambias `PLANO`, cambia también `AAracnidoVeta::LeerPlano`. El movimiento es procedural y está en `AracnidoVeta.cpp`: pies plantados, cuerpo que se inclina con la cuesta, vientre con peso propio, palpos y muerte distinta para cada una.

## Pruebas

`-SinMenu -ValidarVeta -PruebaAracnidos -Casta=0|1|2` (Huso, Viuda, Nahra) deja 200 fotos en `Saved/FotosViaje` y registros `ARACNIDO_QA`. Con `-AracnidoOriginal` salen los modelos anteriores, para comparar.
