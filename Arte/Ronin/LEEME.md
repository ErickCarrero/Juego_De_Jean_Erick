# Rōnin de Filo

En JeanErick, el cuerpo modular se carga desde `/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo`. La malla de respaldo y el equipo independiente conservan sus recursos originales.

## Edición en Blender 5.3
Abre Ronin.blend. Las texturas están empaquetadas. Usa Alt+H en modo Objeto para mostrar el rig y el estudio. Activa las superposiciones para ver los huesos. Los grupos numerados 01 a 08 permiten seleccionar partes de la ropa en modo Edición. La pose inicial es la de referencia. Las animaciones están en el proyecto.

Al exportar selecciona únicamente Armature y SKM_Filo_Cuerpo. Usa FBX con escala 1, unidades de escena 0,01 m, suavizado por caras, sin huesos terminales añadidos y sin hornear animación. Conserva el nombre Armature y el hueso root.

## Material y movimiento
Un material de dos caras usa tres atlas de 2048 × 2048. Color va en sRGB. ORM guarda verde para rugosidad y azul para metalicidad. El canal rojo queda blanco. La normal es OpenGL y el importador invierte el verde para Unreal. Las UV reutilizan regiones del atlas. Para hornear iluminación única por pieza se necesita otro canal UV.

Los faldones se deforman con la pelvis y los muslos. No hay simulación de tela. La colisión de movimiento sigue en la cápsula del personaje de 42 cm de radio y 96 cm de semialtura. La malla utiliza PA_Mannequin. El sombrero y los bordes de tela no tienen colisión propia.

## Reconstrucción
Para volver a generar las texturas ejecuta atlas.py desde Arte/Ronin con NumPy y Pillow. Para regenerar el modelo ejecuta Blender en segundo plano con `-b --factory-startup -P ronin.py`. Se lee el rig de Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx. La regeneración sobrescribe el modelo editable y el FBX, así que guarda aparte cualquier edición manual.

Para reinstalar el cuerpo usa UnrealEditor-Cmd.exe con el .uproject y los argumentos `-run=pythonscript -script="<ruta absoluta a Tools/ImportarRonin.py>" -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. Ejecuta este importador al final si antes regeneras el equipo con ImportarEquipoFilo.py, que reinstala el cuerpo anterior.
