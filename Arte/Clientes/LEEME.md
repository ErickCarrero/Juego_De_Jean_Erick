# Clientes de Puerto Madera

Cuatro especies originales: **Lumbrea** (medusa farol), **Bruk** (bruto de piedra), **Vexi** (elegante de cuatro brazos) y **Glorp** (pez en traje de buzo). Seis acciones cada una: Reposo, Caminar, Llevar, Impaciente, Enojo y Feliz.

1. `blender -b -P Arte/Clientes/atlas.py`: atlas de color, luz, relieve y ORM.
2. `blender -b -P Arte/Clientes/construir.py`: mallas y esqueletos (`modelos.py`, con las herramientas de `taller.py`).
3. `blender -b -P Arte/Clientes/animar.py`: acciones en `Acciones/`.
4. `Tools/ImportarPuerto.py` desde el editor (`PUERTO=clientes` o `PUERTO=cocina` importa solo una parte). Termina en `PUERTO_OK`.

En el juego, `ClienteNave` elige la especie y el humor. Prueba: `-SinMenu -CocinaSoloQA -CocinaFotos -ClientesFotos` con un `-UserDir` nuevo; las fotos quedan en `Saved/Tira`.

Bruk y Vexi tienen andar propio (`marcha_bruk` y `marcha_vexi` en `animar.py`): Bruk cae sobre cada pie y balancea el cuerpo; Vexi pisa casi en línea con el torso alto. Lumbrea y Glorp comparten `marcha`. La zancada y los 24 cuadros no cambian, así que `ClienteNave.cpp` sigue igual.

La cola de pez de Glorp tiene tope de amplitud y frecuencia, y en `Feliz` las manos pasan por delante al subir, para que no giren de golpe. Para importar solo los clips que cambiaron, `Arte/Katana/ImportarAgarre.py`.
