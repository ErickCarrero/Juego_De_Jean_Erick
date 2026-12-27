# Restaurante y nave de reparto (PRUEBA / PROVISIONAL)

El restaurante y la nave son dos lugares separados. El restaurante flota sobre una plataforma con terraza,
estacionamiento, autoservicio y muelle; la nave de reparto está aparcada afuera y se aborda por la rampa.

## Niveles de aspecto

| Consola / línea de comandos | 0 (primera versión) | 1 |
|---|---|---|
| `je.NivelLocal` / `-NivelLocal=` | Oxidado | Pintura limpia, interior de Forja sin óxido |
| `je.NivelNave` / `-NivelNave=` | Reparto oxidado | Alisio por fuera y Brújula por dentro, tal como estaban |

Los dos aspectos se compran y quedan guardados. Los precios son **PROVISIONALES** y los deciden Fred y Jean: restaurante
600 cr (`je.PrecioRestaurante`) y nave 900 cr (`je.PrecioNave`), ajustables en `[ConsoleVariables]` de
`Config/DefaultEngine.ini`. Solo cambian el aspecto. En individual están en la terminal de la nave, pestaña MEJORAS. En
patrulla se compran junto a esa terminal con **Y** (local) y **U** (nave): paga quien compra y lo ven los dos.
`ARestauranteJE::AplicarMejoras` repinta en el momento. `-MejorasQA -UserDir=<perfil>` compra y guarda; al repetirla con el
mismo perfil comprueba la carga (`MEJORAS_QA`).

`-TiendaSinPlataforma` devuelve la tienda de
antes y `-SinCapaOxido` quita el óxido de los interiores.

## Archivos

- `edificio.py`, `plataforma.py`, `muebles.py`, `reparto.py`: modelos. `taller.py`: herramientas. `texturas.py`: texturas.
- Exportar: `blender -b --factory-startup --python-exit-code 1 -P hacer.py -- [piezas] --exportar`
- Letras: Letrero, Autoservicio, Cubierta y Reparto se exportan sin letras, y cada una lleva dos mallas más, `...ES` y `...EN`. El juego pone la del idioma elegido (`ARestauranteJE::PonerLetras`). Los textos en inglés están en `ROTULOS_EN` de `taller.py`.
- Importar: `UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta completa>/Importar.py -RenderOffscreen -dx11`.
  `REST_SOLO=materiales|mallas` y `REST_PIEZA=SM_L_...` limitan el trabajo. Termina con `RESTAURANTE_IMPORT_OK`.
- Código: `RestauranteJE.*` (exterior, autos, cielo), `Comedor.inl` (mesas y prueba), `ANaveExterior::ArmarReparto`.

## Autoservicio

Con la tienda abierta llega un auto a la ventanilla de la cocina. Acepta cualquier plato terminado; paga el precio
y una propina de 25 % si fue rápido o 10 % si tardó. En patrulla el anfitrión mueve los
autos y el invitado los refleja. Cualquiera de los dos entrega y el pago se reparte como en la caja. Se prueba con dos
procesos y `-RedQA -CocinaQA -AutoservicioQA` (`PEDIDO_RED ... auto=1`, `ASPECTO_QA`).

## Pruebas

- `-FotosNave -RestauranteQA -UserDir=<perfil de prueba>`: camina a la nave, sube, baja, entrega y rescata al caer.
  Termina con `RESTAURANTE_QA_FIN fallos=0`.
- `-PruebaPartida -UserDir=<perfil nuevo>`: sube andando por la rampa y juega la vuelta entera con teclas. `-PartidaPorPie`
  aborda con E al pie; `-NivelNave=1` prueba la otra nave. `RestauranteQA` llama a la función de subir desde el pie exacto,
  así que no detecta fallos en el resto de la rampa.
- `-FotosNave -FotosPunto=<archivo> [-TiendaAbierta]`: fotos desde los puntos del archivo (formato en `FotosPunto.inl`).
