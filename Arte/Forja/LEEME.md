# Forja · Interiores de Puerto Madera

La colección de modelos editables está en Forja.blend, con escala en centímetros. Forja.py genera las mallas y los cuatro atlas de 2048 × 2048 en Blender 5.3. El conjunto se monta durante la partida en NaveTiendaBlockout, SalaEntrenamiento y NaveBase. Forja.h define los límites físicos adicionales, las luces de acento y el movimiento orbital.

## Edición

Guarda una copia de cualquier edición manual antes de regenerar. Desde la carpeta de arte, Blender en segundo plano con `--factory-startup --python-exit-code 1 -P Forja.py` sobreescribe el catálogo, los atlas y los FBX. Cada objeto usa el origen de montaje local. El catálogo separa los objetos para poder editarlos.

El importador de Unreal `Importar.py` usa la carpeta `/Game/Distrito/Forja`. Se ejecuta con UnrealEditor-Cmd, el proyecto, `-run=pythonscript -script=<ruta absoluta de Importar.py> -AllowCommandletRendering -RenderOffscreen -dx11 -unattended`. No crea colisión automática en las piezas visuales.

## Verificación

- `-game -FotosNave -FotosDistrito` genera las vistas D01 a D13 en Saved/FotosNave. D12 y D13 muestran el tráfico desde el mismo lugar.
- `-game -PruebaInterfaz -PruebaContacto` comprueba las pantallas y mide el contacto de un objeto con el piso.
- `-game -FotosViaje` recorre el viaje de ida y vuelta a Veta-9.
