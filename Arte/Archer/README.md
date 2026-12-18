# Archer · estudio de personaje
Abre Archer.blend con Blender 5.3.1 y Git LFS instalado para descargar el archivo. F12 renderiza la portada. Reproduce los fotogramas 1 a 96 para ver la brisa animada mediante claves de forma. El esqueleto está oculto en el visor. Usa Alt+H y activa las superposiciones para editarlo.

![Archer](Portada.png)

[Frente](Frente.png) · [Perfil](Perfil.png) · [Espalda](Espalda.png) · [Rostro](Rostro.png)

La escena reutiliza los 106 huesos de Filo. Incluye las máscaras de superficie y dos mapas normales de detalle de 4096 × 4096. Los materiales se calculan en Blender. Antes de sustituir el modelo de Unreal quedan la optimización, el horneado de materiales y las pruebas de locomoción, tensado, daga y transporte con la cámara del juego.

## Reproducción

Desde la raíz del repositorio, con Blender en PATH y Python con Pillow y NumPy. Trabaja en una copia porque el generador sobrescribe el archivo y las vistas.

```powershell
python Arte/Archer/Tejido.py
blender -b --python-exit-code 1 -P Arte/Archer/Archer.py -- Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx 1600 36 Espalda Portada Frente Perfil Rostro
blender -b Arte/Archer/Archer.blend --python-exit-code 1 -P Arte/Archer/validar.py
```

La validación prueba los mapas empaquetados, la suma de pesos, el ciclo de la capa y la rotación del arco con la mano. No guarda la pose de prueba.
