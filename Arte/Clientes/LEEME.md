# Clientes de Puerto Madera

Cuatro especies originales: **Lumbrea** (medusa farol), **Bruk** (bruto de piedra), **Vexi** (elegante de cuatro brazos) y **Glorp** (pez en traje de buzo). Seis acciones cada una: Reposo, Caminar, Llevar, Impaciente, Enojo y Feliz.

1. `blender -b -P Arte/Clientes/atlas.py`: atlas de color, luz, relieve y ORM.
2. `blender -b -P Arte/Clientes/construir.py`: mallas y esqueletos (`modelos.py`, con las herramientas de `taller.py`).
3. `blender -b -P Arte/Clientes/animar.py`: acciones en `Acciones/`.
4. `Tools/ImportarPuerto.py` desde el editor (`PUERTO=clientes` o `PUERTO=cocina` importa solo una parte). Termina en `PUERTO_OK`.

En el juego, `ClienteNave` elige la especie y el humor. Prueba: `-SinMenu -CocinaSoloQA -CocinaFotos -ClientesFotos` con un `-UserDir` nuevo; las fotos quedan en `Saved/Tira`.
