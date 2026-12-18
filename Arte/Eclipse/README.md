# Archer · Eclipse

El personaje sigue apareciendo como Archer. El modelo de juego es `/Game/Personajes/Eclipse/SKM_Eclipse`. Comparte el esqueleto del maniquí y las animaciones actuales. El arco, la daga y los iconos se mantienen en sus rutas originales. El carcaj y las flechas de reserva forman parte del traje. Los faldones se deforman con el esqueleto y no tienen simulación de tela.

## Edición

Abre Eclipse.blend en Blender 5.3. El material incluye los cuatro mapas de 1024 px empaquetados. Para editar la forma a mano, exporta el cuerpo y el esqueleto sin huesos terminales ni animaciones. Conserva los nombres y la escala. Regenerar por código sobrescribe las ediciones manuales.

Desde la raíz del proyecto, con Blender y UnrealEditor-Cmd en PATH, se puede reconstruir la versión procedural desde PowerShell.

```powershell
blender -b --factory-startup --python-exit-code 1 -P Arte/Eclipse/Eclipse.py -- "$PWD/Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx" "$PWD/Arte/Eclipse"
UnrealEditor-Cmd "$PWD/JeanErick.uproject" -run=pythonscript "-script=$PWD/Arte/Eclipse/ImportarEclipse.py" -dx11 -AllowCommandletRendering -RenderOffscreen -unattended -nop4
```

## Prueba en partida

1. Selecciona Archer. Gira la cámara alrededor de la capucha y mira la caída de la capa al correr y esquivar.
2. Recoge un cristal. Prueba la daga con F. Suelta con G y dispara una flecha contra un objetivo de entrenamiento.
3. Recoge una jaula. Revisa la posición de las manos al girar y comprueba que los ataques queden bloqueados hasta soltarla.
