# Restaurante y nave de reparto (PRUEBA / PROVISIONAL)

El restaurante y la nave son dos lugares separados. El restaurante flota sobre una plataforma con terraza,
estacionamiento, autoservicio y muelle; la nave de reparto está aparcada afuera y se aborda por la rampa.

## Niveles de aspecto

| Consola / línea de comandos | 0 (primera versión) | 1 |
|---|---|---|
| `je.NivelLocal` / `-NivelLocal=` | Oxidado | Pintura limpia, interior de Forja sin óxido |
| `je.NivelNave` / `-NivelNave=` | Reparto oxidado | Alisio por fuera y Brújula por dentro, tal como estaban |

Todavía no hay mejoras a la venta ni precios: lo deciden Fred y Jean. `-TiendaSinPlataforma` devuelve la tienda de
antes y `-SinCapaOxido` quita el óxido de los interiores.

## Archivos

- `edificio.py`, `plataforma.py`, `muebles.py`, `reparto.py`: modelos. `taller.py`: herramientas. `texturas.py`: texturas.
- Exportar: `blender -b --factory-startup --python-exit-code 1 -P hacer.py -- [piezas] --exportar`
- Importar: `UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta completa>/Importar.py -RenderOffscreen -dx11`.
  `REST_SOLO=materiales|mallas` y `REST_PIEZA=SM_L_...` limitan el trabajo. Termina con `RESTAURANTE_IMPORT_OK`.
- Código: `RestauranteJE.*` (exterior, autos, cielo), `Comedor.inl` (mesas y prueba), `ANaveExterior::ArmarReparto`.

## Autoservicio

Con la tienda abierta llega un auto a la ventanilla de la cocina. Acepta cualquier plato terminado; paga el precio
y una propina de 25 % si fue rápido o 10 % si tardó. En línea la tienda no ejecuta esta parte.

## Pruebas

- `-FotosNave -RestauranteQA -UserDir=<perfil de prueba>`: camina a la nave, sube, baja, entrega y rescata al caer.
  Termina con `RESTAURANTE_QA_FIN fallos=0`.
- `-FotosNave -FotosPunto=<archivo> [-TiendaAbierta]`: fotos desde los puntos del archivo (formato en `FotosPunto.inl`).
