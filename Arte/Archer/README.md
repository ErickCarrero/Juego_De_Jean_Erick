# Archer · estudio de personaje
Abre Archer.blend con Blender 5.3.1 y Git LFS instalado para descargar el archivo. F12 renderiza la portada. Reproduce los fotogramas 1 a 96 para ver la brisa animada mediante claves de forma. El esqueleto está oculto en el visor. Usa Alt+H y activa las superposiciones para editarlo.

![Archer](Portada.png)

[Frente](Frente.png) · [Perfil](Perfil.png) · [Espalda](Espalda.png) · [Rostro](Rostro.png)

La escena reutiliza los 106 huesos de Filo. Incluye las máscaras de superficie y dos mapas normales de detalle de 4096 × 4096. Los materiales se calculan en Blender. En juego, el cuerpo y el arco usan cuatro atlas de 2048 px con el material M_Eclipse. La cuerda, la flecha y la daga siguen bajo control de KitFilo. El juego carga [Eclipse con capa dinámica](Tormenta/README.md), que combina el esqueleto y cuatro claves de forma. La brisa del estudio se conserva en el modelo original.

## Integración en Unreal

Archer.blend es la fuente del personaje jugable. Los archivos de Arte/Eclipse y Arte/Umbral contienen también versiones anteriores. Regenerarlas por separado puede sustituir recursos actuales. Si se regeneran, ejecutar el importador de Archer al final.

Desde la raíz con los ejecutables en PATH, cerrar la partida y ejecutar los comandos siguientes. El exportador trabaja en memoria. Escribe los dos FBX y los cuatro atlas junto al archivo de Blender.

```powershell
blender -b Arte/Archer/Archer.blend --python-exit-code 1 -P Arte/Archer/Exportar.py
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript "-script=$PWD/Arte/Archer/Importar.py" -unattended -dx11 -AllowCommandletRendering -RenderOffscreen
UnrealEditor.exe "$PWD/JeanErick.uproject" -game -PruebaInterfaz -PruebaArcher -UseFixedTimeStep -FPS=60 -dx11 -windowed -ResX=1280 -ResY=720
```

Verificar ARCHER_OK en la importación, UMBRAL disparo e impacto en el registro y las imágenes de Saved/Vistas. Revisar de frente, de espalda y de perfil, con la cuerda tensa, la daga y al cambiar a Filo.

## Reproducción

Desde la raíz del repositorio, con Blender en PATH y Python con Pillow y NumPy. Trabaja en una copia porque el generador sobrescribe el archivo y las vistas.

```powershell
python Arte/Archer/Tejido.py
blender -b --python-exit-code 1 -P Arte/Archer/Archer.py -- Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx 1600 36 Espalda Portada Frente Perfil Rostro
blender -b Arte/Archer/Archer.blend --python-exit-code 1 -P Arte/Archer/validar.py
```

La validación prueba los mapas empaquetados, la suma de pesos, el ciclo de la capa y la rotación del arco con la mano. No guarda la pose de prueba.

## M2 · Bomba de humo

El gesto y el material de sigilo tienen [fuente y pruebas propias](../Humo/LEEME.md). El arco y la daga se ocultan durante el sigilo. No sobrescribir los recursos de Humo al regenerar Eclipse. Tras cualquier cambio del rig, verificar el anclaje de ik_hand_gun.
