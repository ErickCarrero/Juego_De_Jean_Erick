# Rōnin de Filo

En JeanErick, el cuerpo modular se carga desde `/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo`. La malla de respaldo y el equipo independiente conservan sus recursos originales.

## Edición en Blender 5.3
Abre Ronin.blend. Las texturas están empaquetadas. Usa Alt+H en modo Objeto para mostrar el rig y el estudio. Activa las superposiciones para ver los huesos. Los grupos numerados 01 a 08 permiten seleccionar partes de la ropa en modo Edición. La pose inicial es la de referencia. Las animaciones están en el proyecto.

Al exportar selecciona únicamente Armature y SKM_Filo_Cuerpo. Usa FBX con escala 1, unidades de escena 0,01 m, suavizado por caras, sin huesos terminales añadidos y sin hornear animación. Conserva el nombre Armature y el hueso root.

## Material y movimiento
El cuerpo usa `MI_Filo`, instancia de `/Game/Personajes/Comun/M_Personaje`, que comparte con Archer (`MI_Archer`). `Tools/MaterialPersonaje.py` crea el material y las dos instancias. `M_Ronin` queda sin uso en el cuerpo.

El atlas mide 4096 × 2048 y tiene 32 celdas de 512 px (8 columnas por 4 filas). En `ronin.py`, el número de material es la celda. Color va en sRGB. ORM guarda verde para rugosidad y azul para metalicidad. La normal es OpenGL y el importador invierte el verde. Los colores de vértice traen la oclusión horneada en rojo, las aristas vivas en verde y la altura en azul. No los borres al editar a mano.

La bufanda, las cintas de la máscara y el pelo siguen las cadenas `bufanda_*`, `cinta_*` y `pelo_*` que simula ABP_Filo. El faldón del haori y las puntas de tela usan además los morphs `Caida`, `Vuelo`, `Sesgo` y `Onda`, que `UKitFilo::MoverManto` mueve con la velocidad, igual que en la capa de Archer. No hay colisión de tela: el vuelo del faldón está medido para que el pie no lo atraviese al correr.

## Reconstrucción
Ejecuta `atlas.py` con el Python de Blender (solo necesita NumPy) y después Blender en segundo plano con `-b --factory-startup -P Arte/Ronin/ronin.py`. Con la variable de entorno `RONIN_VISTAS=<carpeta>` guarda también espalda, perfil con vuelo y busto. Se lee el rig de Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx. La regeneración sobrescribe el modelo editable y el FBX, así que guarda aparte cualquier edición manual.

Para reinstalar el cuerpo usa UnrealEditor-Cmd.exe con el .uproject y los argumentos `-run=pythonscript -script="<ruta absoluta a Tools/ImportarRonin.py>" -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. Ejecuta este importador al final si antes regeneras el equipo con ImportarEquipoFilo.py, que reinstala el cuerpo anterior.
