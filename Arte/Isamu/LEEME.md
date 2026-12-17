# Isamu

Samurái humano de prueba para JeanErick. El modelo de Blender conserva 23.076 triángulos con arma y funda, 29 huesos y diez acciones a 60 FPS. Abrir Visor.html para revisar las etapas y las secuencias. En Blender seleccionar Armature y cambiar la acción en el editor de acciones. Guardia está seleccionada inicialmente.

## Juego

Tras compilar JeanErickEditor, usar Tools/ProbarIsamu.ps1. La opción -Isamu conserva los controles y la cápsula de Filo. La capa visual usa el esqueleto propio de Isamu y mezcla los huesos locales. El Blueprint original sigue activo bajo la malla para aportar movimiento de raíz y eventos. La hoja visual de Isamu y la detección de impactos original pueden diferir. El modo es opcional y no modifica las partidas ni la selección predeterminada.

En el dojo, caminar, correr y pulsar Shift. Encadenar tres ataques ligeros. Verificar el paso del pie derecho y los tres arcos de espada. Mantener el botón derecho, recibir un golpe, esquivar y volver a correr. Comprobar la separación entre rodilla y faldón, la mano izquierda y la funda, y el borde de la máscara bajo el kasa.

Los clips son en el sitio. El desplazamiento lo aporta el juego. La esquiva usa el recorrido original de Filo. La guardia visual mantiene el arma desenfundada. No hay clips específicos para retroceso, saltos, muerte ni habilidades especiales. Las piezas de tela y las hombreras se animan mediante huesos con movimiento secundario horneado. No hay solver de tela en tiempo real. Las manos tienen dedos modelados con agarre fijo. Las UV de transferencia se solapan para reutilizar celdas por material. El sombreado de nodos de Blender y su aproximación en el atlas de Unreal se ven distintos.

## Regeneración

Ejecutar desde la raíz con Blender 5.3. Los índices 1 a 4 generan vistas acumulativas. La etapa 5 genera pruebas de poses. La etapa 6 reemplaza los FBX, mapas y archivo editable de esta carpeta. Conservar aparte cualquier modificación manual.

    blender -b --factory-startup --python-exit-code 1 -P Arte/Isamu/isamu.py -- 6
    blender -b Arte/Isamu/Isamu.blend --python-exit-code 1 -P Arte/Isamu/validar.py

El validador revisa los pesos, posiciones finitas y el aumento máximo de longitud de arista por acción en centímetros. No detecta todas las intersecciones. Reimportar con UnrealEditor-Cmd.exe, el proyecto, -run=pythonscript, -script apuntando a Tools/ImportarIsamu.py, -AllowCommandletRendering, -RenderOffscreen, -unattended y -nop4.
