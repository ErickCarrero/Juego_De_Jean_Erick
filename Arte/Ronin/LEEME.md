# Rōnin de Filo

En JeanErick, el cuerpo modular se carga desde `/Game/Personajes/Filo/Equipo/SKM_Filo_Cuerpo`. La malla de respaldo y el equipo independiente conservan sus recursos originales.

El aspecto sigue la portada del juego, que Fred eligió como referencia el 23 de diciembre de 2026: sombrero de paja tejida, pelo revuelto, ojos amarillos, máscara negra, capa oscura en capas con el bajo rasgado y oro a brochazos, emblema de seis pétalos en los brazos, faja roja con puntas largas, antebrazos vendados con dos aros y katana de guarda dorada.

## Edición en Blender 5.3
Abre Ronin.blend. Las texturas están empaquetadas. Usa Alt+H en modo Objeto para mostrar el rig y el estudio. Activa las superposiciones para ver los huesos. Los grupos numerados 01 a 08 permiten seleccionar partes de la ropa en modo Edición. La pose inicial es la de referencia. Las animaciones están en el proyecto.

Al exportar selecciona únicamente Armature y SKM_Filo_Cuerpo. Usa FBX con escala 1, unidades de escena 0,01 m, suavizado por caras, sin huesos terminales añadidos y sin hornear animación. Conserva el nombre Armature y el hueso root.

## Acabado de anime
Filo se dibuja como una ilustración. No recibe la luz del nivel: el material lleva su propia luz cálida, siempre arriba a la izquierda de la cámara, como en la portada. `Tools/MaterialFilo.py` crea dos materiales en `/Game/Personajes/Filo/Ronin`:

- `M_FiloAnime`, del que cuelga `/Game/Personajes/Comun/MI_Filo`: dos sombras de borde duro, borde de luz cálido y morado, oro por bandas, brillo del pelo y parpadeo. Compensa la exposición y la curva de cine para que en pantalla salga el color pintado. `Curva` sube o baja el brillo general, `Pintado` cuánto manda la sombra pintada, `BordeFuerza` el borde de luz y `Cerrar` cierra los ojos para revisar los párpados.
- `M_FiloLinea`: la línea de dibujo. Es una segunda piel volteada, en la ranura `Linea` de la malla, con grosor constante en pantalla (`Pixeles`).

Los dos solo los usa Filo. Archer sigue con `MI_Archer` y `M_Personaje` (`Tools/MaterialPersonaje.py`), que no cambian. `M_Ronin` queda sin uso en el cuerpo.

`trazos.py` es el plano común: dice dónde vive cada prenda en el atlas y por dónde pasan sus pliegues. `ronin.py` levanta la tela con esos pliegues y `atlas.py` pinta la sombra, la luz y el oro sobre las mismas líneas. Si cambias una semilla, regenera las dos cosas. El atlas mide 4096 × 4096:

- `T_Ronin_Color`, en sRGB.
- `T_Ronin_Mascara`: rojo, luz u oscuridad pintada (0,5 es neutro). Verde, dónde se permite el borde de luz. Azul, metal. Alfa, pelo.
- `T_Ronin_Luz`: rojo, luz propia. Verde, piel. Azul, altura dentro del ojo, que usa el parpadeo.

`T_Ronin_ORM` y `T_Ronin_Normal` son de la versión anterior. Filo ya no los usa, pero siguen siendo los mapas por defecto de `M_Personaje`. No los borres.

Los colores de vértice traen la oclusión en rojo, el grosor de la línea en verde y el interior de la tela en azul. Las normales también vienen de Blender: mezclan la malla con un volumen liso del cuerpo para que la sombra caiga en manchas grandes y limpias. El importador las conserva, así que no pidas a Unreal que las recalcule.

## Movimiento
Los girones de la capa, las cintas y varios mechones siguen las cadenas `bufanda_atras_*`, `cinta_*` y `pelo_*` que simula ABP_Filo. El faldón, la capa y las puntas de la faja usan además los morphs `Caida`, `Vuelo`, `Sesgo` y `Onda`, que `UKitFilo::MoverManto` mueve con la velocidad, igual que en la capa de Archer. No hay colisión de tela: el vuelo del faldón está medido para que el pie no lo atraviese al correr. Las animaciones no cambian.

## Katana
`ronin.py` también genera `SKM_Arma_Katana.fbx` con el mismo atlas. Conserva el eje, el largo y la punta de la anterior porque el juego mide el corte desde la malla (`HOJA_MEDIDA`, unos 105 cm). Las demás armas no cambian.

## Reconstrucción
Ejecuta `atlas.py` con el Python de Blender (solo necesita NumPy) y después Blender en segundo plano con `-b --factory-startup -P Arte/Ronin/ronin.py`. Se lee el rig de Arte/Filo/Equipo/SKM_Filo_Cuerpo.fbx. La regeneración sobrescribe el modelo editable y el FBX, así que guarda aparte cualquier edición manual.

Para reinstalar el cuerpo, los mapas y los dos materiales usa UnrealEditor-Cmd.exe con el .uproject y los argumentos `-run=pythonscript -script="<ruta absoluta a Tools/ImportarRonin.py>" -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. Ejecuta este importador al final si antes regeneras el equipo con ImportarEquipoFilo.py, que reinstala el cuerpo y la katana anteriores.
