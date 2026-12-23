# Rōnin de Filo

En JeanErick, el cuerpo modular se carga desde `/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo`. La malla de respaldo y el equipo independiente conservan sus recursos originales.

El aspecto sigue la portada del juego, que Fred eligió como referencia el 23 de diciembre de 2026: sombrero de paja tejida, pelo revuelto, ojos amarillos, máscara negra, capa oscura en capas con el bajo rasgado y oro a brochazos, emblema de seis pétalos en los hombros, faja roja con puntas largas, antebrazos vendados con dos aros y katana de guarda dorada.

## Edición en Blender 5.3
Abre Ronin.blend. Las texturas están empaquetadas. Usa Alt+H en modo Objeto para mostrar el rig y el estudio. Activa las superposiciones para ver los huesos. Los grupos numerados 01 a 08 permiten seleccionar partes de la ropa en modo Edición. La pose inicial es la de referencia. Las animaciones están en el proyecto.

Al exportar selecciona únicamente Armature y SKM_Filo_Cuerpo. Usa FBX con escala 1, unidades de escena 0,01 m, suavizado por caras, sin huesos terminales añadidos y sin hornear animación. Conserva el nombre Armature y el hueso root.

## Material y movimiento
El cuerpo usa `MI_Filo`, instancia de `/Game/Personajes/Comun/M_Personaje`, que comparte con Archer (`MI_Archer`). `Tools/MaterialPersonaje.py` crea el material y las dos instancias. `M_Ronin` queda sin uso en el cuerpo.

El atlas mide 4096 × 4096. Arriba hay 32 celdas de 512 px (0 a 31) y abajo 8 lienzos de 1024 px (100 a 107) para faldón, hombros, capa, sombrero, cara y puntas de la faja. En `ronin.py`, el número de material es la celda y `celda()` calcula la UV. Color va en sRGB. ORM guarda verde para rugosidad y azul para metalicidad. La normal es OpenGL y el importador invierte el verde. `T_Ronin_Luz` enciende solo el iris. Las telas van casi negras a propósito, porque las luces de la mina las aclaran. Los colores de vértice traen la oclusión horneada en rojo, las aristas vivas en verde y la altura en azul. No los borres al editar a mano.

`M_Personaje` tiene el parámetro `Cel`: una banda de luz cálida de borde duro que llega de arriba y de atrás. Vale 0 por defecto, así que Archer no cambia, y 0,55 en `MI_Filo`.

Los girones de la capa, las cintas y varios mechones siguen las cadenas `bufanda_atras_*`, `cinta_*` y `pelo_*` que simula ABP_Filo. El faldón, la capa de la espalda y las puntas de la faja usan además los morphs `Caida`, `Vuelo`, `Sesgo` y `Onda`, que `UKitFilo::MoverManto` mueve con la velocidad, igual que en la capa de Archer. No hay colisión de tela: el vuelo del faldón está medido para que el pie no lo atraviese al correr.

## Katana
`ronin.py` también genera `SKM_Arma_Katana.fbx` con el mismo atlas. Conserva el eje, el largo y la punta de la anterior porque el juego mide el corte desde la malla (`HOJA_MEDIDA`, unos 105 cm). Las demás armas no cambian.

## Reconstrucción
Ejecuta `atlas.py` con el Python de Blender (solo necesita NumPy) y después Blender en segundo plano con `-b --factory-startup -P Arte/Ronin/ronin.py`. Con la variable de entorno `RONIN_VISTAS=<carpeta>` guarda también espalda, perfil con vuelo, busto y mano. Se lee el rig de Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx. La regeneración sobrescribe el modelo editable y el FBX, así que guarda aparte cualquier edición manual.

Para reinstalar el cuerpo usa UnrealEditor-Cmd.exe con el .uproject y los argumentos `-run=pythonscript -script="<ruta absoluta a Tools/ImportarRonin.py>" -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. Ejecuta este importador al final si antes regeneras el equipo con ImportarEquipoFilo.py, que reinstala el cuerpo y la katana anteriores.
