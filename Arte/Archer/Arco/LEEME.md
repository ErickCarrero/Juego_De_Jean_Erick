# Archer · Arco

![Arco](Arco.jpg)

Arco recurvo con el acabado dibujado de [Trazo](../Trazo/LEEME.md). Reemplaza a `SM_D_F9UmbralArco` con el mismo nombre. Usa el atlas y los materiales de Archer (`MI_ArcherAnime` y `M_ArcherLinea`), sin texturas propias.

En el modelo anterior las palas volvían por detrás de la recta entre las puntas y la cuerda atravesaba la madera. Ahora quedan siempre delante.

| Archivo | Qué hace |
|---|---|
| `arco.py` | Construye la malla y se detiene si la cuerda, en reposo o tensada, pasa a menos de 0,6 cm de una pala. Deja `Arco.blend` y el FBX |
| `ImportarArco.py` | Importa la malla y pone los materiales |
| `Source/JeanErick/ArcoVisualJE.h` | Coloca el arco y la cuerda. `Cuerda` y `Alto` deben coincidir con `CUERDA` y `ALTO` de `arco.py` |

En reposo la cuerda se abre hacia fuera para no cruzar el antebrazo.

## Regenerar

```powershell
blender -b --factory-startup --python-exit-code 1 -P Arte/Archer/Arco/arco.py
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript -AllowCommandletRendering -dx11 "-script=$PWD/Arte/Archer/Arco/ImportarArco.py"
```

Buscar `HOLGURA`, `ARCO_OK` en Blender y `ARCO_OK` en Unreal. No ejecutar `Arte/Archer/Importar.py`: volvería a poner el arco anterior.

## Revisar

Añadir `-PruebaArco` a `-PruebaVistas -PruebaModelo -ArcherQA`, `-PruebaVistas -PruebaCarrera -ArcherQA -CarreraYaw=0` o `-PruebaInterfaz -PruebaArcher`. Escribe `ARCO_CUERDA` con la distancia en cm de la cuerda al hueso del antebrazo y al del torso. Lo normal son más de 6 cm al antebrazo; puede bajar un instante mientras baja el brazo después de disparar.
