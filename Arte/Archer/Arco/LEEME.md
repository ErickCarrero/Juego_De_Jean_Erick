# Archer · Arco

![Arco](Arco.jpg)

Arco recurvo con el acabado dibujado de [Trazo](../Trazo/LEEME.md). Reemplaza a `SM_D_F9UmbralArco` con el mismo nombre. Usa el atlas y los materiales de Archer (`MI_ArcherAnime` y `M_ArcherLinea`), sin texturas propias.

En el modelo anterior las palas volvían por detrás de la recta entre las puntas y la cuerda atravesaba la madera. Ahora quedan siempre delante.

| Archivo | Qué hace |
|---|---|
| `arco.py` | Construye la malla y se detiene si la cuerda, en reposo o tensada, pasa a menos de 0,6 cm de una pala. Deja `Arco.blend` y el FBX |
| `ImportarArco.py` | Importa la malla y pone los materiales |
| `Source/JeanErick/ArcoVisualJE.h` | Coloca el arco y la cuerda. `Cuerda` y `Alto` deben coincidir con `CUERDA` y `ALTO` de `arco.py` |

## Cómo se sujeta

El vientre y la cuerda miran a Archer y el lomo mira al blanco, como en un arco real. Referencias: [antes de soltar](https://commons.wikimedia.org/wiki/File:Aiming_Technique_With_Slightly_Raised_Elevation.jpg), [después de soltar](https://commons.wikimedia.org/wiki/File:After_Shooting_the_Arrow.jpg) y [de perfil](https://commons.wikimedia.org/wiki/File:Archer_Doreen_Roberts_(14845626809).jpg).

- El arco es rígido con el puño izquierdo (`ArcoVisualJE::EnMano`). El mango cruza la palma y la cuerda pasa por la cara interna del antebrazo, a unos 8 cm del hueso.
- `ArcoVisualJE::Sujetar` coloca muñeca, giro del antebrazo y dedos después de las animaciones. Al andar y correr sostiene el brazo junto a la cadera para que el arco no se balancee. Lo llaman `FAnimNode_BloqueoPies` en la partida y `ModeloSelectorJE` en el selector.
- Al tensar, el arco gira hacia la línea entre las dos manos y la flecha.

## Regenerar

```powershell
blender -b --factory-startup --python-exit-code 1 -P Arte/Archer/Arco/arco.py
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript -AllowCommandletRendering -dx11 "-script=$PWD/Arte/Archer/Arco/ImportarArco.py"
```

Buscar `HOLGURA`, `ARCO_OK` en Blender y `ARCO_OK` en Unreal. No ejecutar `Arte/Archer/Importar.py`: volvería a poner el arco anterior.

## Revisar

`-PruebaVistas -PruebaAgarre -ArcherQA` fotografía 19 poses (quieto, disparo, daga, andar, correr, salto y Cénit) de frente, desde su izquierda, por detrás y la mano de cerca, en `Saved/Vistas/agarre_*`.

Añadir `-PruebaArco` a `-PruebaVistas -PruebaModelo -ArcherQA`, `-PruebaVistas -PruebaCarrera -ArcherQA -CarreraYaw=0` o `-PruebaInterfaz -PruebaArcher`. Escribe `ARCO_CUERDA` con la distancia en cm de la cuerda al hueso del antebrazo y al del torso. Lo normal son más de 6 cm al antebrazo; puede bajar un instante mientras baja el brazo después de disparar.
