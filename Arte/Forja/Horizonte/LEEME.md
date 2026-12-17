# Horizonte orbital

El material M_Horizonte recibe la dirección de la cámara y evalúa un campo tridimensional de nebulosas, polvo y estrellas en Boveda.ush. La esfera de soporte no usa sus UV para dibujar el cielo. Se excluye de sombras y colisiones. No hay caras planas de fondo. La posición de las estrellas permanece fija al trasladar la cámara.

Horizonte.blend contiene la esfera en vista alámbrica, el campo de rocas, el viaducto y la sonda. El cielo procedural solo se ve en Unreal. El planeta y el remolcador proceden de Forja. La tienda y la nave tienen escalas distintas en Forja.h. El movimiento de la sonda y el carguero se calcula en tiempo de juego.

## Regeneración

- Blender 5.3 en segundo plano con --factory-startup --python-exit-code 1 -P Horizonte.py. Sobrescribe los FBX, el catálogo y el .blend de esta carpeta. Conserva aparte cualquier edición manual.
- Ejecuta ImportarHorizonte.py como comando de Python de Unreal con el proyecto cerrado. Necesita M_Forja. Tras cambiar Boveda.ush vuelve a ejecutar el importador para que el nodo de material reciba el nuevo código.
- Para revisar las seis vistas cercanas usa -game -FotosNave -FotosDistrito. D18 y D19 miran a los lados, D20 hacia arriba y D21 desde la cabina. D22 y D23 se separan 314 cm con la misma orientación.
