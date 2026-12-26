# Luces y materiales

| Efecto | Dónde | Cómo se ajusta |
|---|---|---|
| Ruido procedural | Tienda, nave, sala, Veta-9 y fauna. Varía color y rugosidad | `DetalleManchas`, `DetalleRugosidad` en cada material |
| Normales | Las de cada atlas más un relieve fino sacado del ruido. El agua gana ondas | `DetalleRelieve` en cm, `OndaAltura` en `M_Agua` |
| Oclusión ambiental | Pantalla (SSAO) y cavidades pintadas de los atlas | `AplicarOpciones` en `InterfazJE.cpp`, `DetalleCavidad` |
| Sombras suaves | Sol del nivel, con penumbra que crece con la distancia. Contacto en las luces con sombra | `SombrasSuaves` en `InterfazJE.cpp` |
| Reflejo planar | Piso de la tienda y lámina baja de la gruta | `EspejoJE.cpp`. Comparar con `-SinEspejos`. Se atenúa entre 0,2 y 0,3 de rugosidad: por encima no se ve |
| Resplandor | Lámparas, cristales y hologramas por encima de un umbral | `BloomIntensity`, `BloomThreshold` en `InterfazJE.cpp` |
| Rugosidad | Mapas ORM de cada atlas. Piso de la tienda más pulido, espuma mate en el agua | `DetalleRugEscala` |
| Luz bajo la piel | Clientes, fauna, arácnidos, hongos, orquídeas y hueso | `Piel` en `MI_Puerto_*`, `PielFuerza` y `PielTono` en los demás |

Filo queda fuera de los cambios de material: su acabado de anime no recibe la luz del nivel. `M_Personaje` trae `Piel` en 0, así que Archer tampoco la usa.

## Perfiles

Rendimiento apaga el reflejo planar y las sombras suaves. Equilibrado y Cinemático los usan. El reflejo planar dibuja la escena otra vez, por eso solo funciona con la cámara dentro de su zona y se apaga con dos jugadores en la misma pantalla. Necesita `r.AllowGlobalClipPlane=True`: al cambiarlo, Unreal recompila los shaders.

## Fotos y rendimiento

`-FotosNave` y `-FotosViaje` no aplican las opciones del jugador: muestran materiales y reflejo planar, pero no las sombras suaves, la oclusión ni el resplandor de `InterfazJE.cpp`. Para eso usa `-ValidarVeta -FotosNacar`, `-FotosLegado` o `-PruebaInterfaz`. La primera ejecución compila shaders y puede enseñar la cuadrícula gris; repítela.

Medición del 24 de diciembre de 2026, a 1080p sin límite en una RTX 5070 Ti, Equilibrado, mediana en ms por cuadro:

| Zona | Antes de los efectos | Con todo | Con `-SinEspejos` | Costo del reflejo |
|---|---|---|---|---|
| Tienda | 4,2 | 5,5 | 4,3 | 1,2 |
| Gruta | 3,7 | 4,8 | 3,7 | 1,1 |

El límite parece ser el procesador, que prepara la segunda pasada: bajar la resolución del reflejo de 40 a 25 % no ahorra nada. Las sombras de esa pasada cuestan entre 0,4 y 1 ms y solo están en Cinemático (unos 2 ms en total). La atmósfera costaba 0,5 ms sin verse y está apagada en los dos perfiles.

## Detalles que conviene conservar

- El plano del espejo va 0,5 cm por encima de la superficie. El motor recorta la segunda pasada justo en ese plano: a ras del piso, el redondeo dejaba entrar el propio piso en unas inclinaciones de cámara y en otras no, y tapaba el reflejo. Era el fallo del piso que no reflejaba al entrar en la tienda.
- Lo que no sobresale 6 cm del plano queda fuera del reflejo.
- El sol del nivel llega a la colonia de Veta-9 solo como relleno: el contorno de las sombras que se ven allí viene de las luces propias del planeta. La penumbra suave se distingue en las franjas del piso de la tienda.

## Regenerar

`UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>/Tools/MejorarMateriales.py -AllowCommandletRendering -dx11`

Debe terminar con `MATERIALES_FIN`. Los materiales que ya tienen el acabado salen como `MATERIAL_YA`. Los importadores de Arte rehacen sus materiales, así que ejecútalo después de ellos. Para cambiar los valores por defecto, recupera antes el `.uasset` de Git.
