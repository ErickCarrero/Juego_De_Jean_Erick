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

El 24 de diciembre de 2026, a 1080p sin límite en una RTX 5070 Ti, la mediana de cuadro pasó de 3,7 a 6,3 ms en la gruta y de 4,2 a 6,8 ms en la tienda (4,4 ms con `-SinEspejos`).

Pendiente: al entrar en la tienda, el piso no refleja hasta el primer giro o paso de la cámara. Se ve en `interfaz_04_hud` y ya no en `interfaz_11_despues_de_morir`. La causa no está encontrada.

## Regenerar

`UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>/Tools/MejorarMateriales.py -AllowCommandletRendering -dx11`

Debe terminar con `MATERIALES_FIN`. Los materiales que ya tienen el acabado salen como `MATERIAL_YA`. Los importadores de Arte rehacen sus materiales, así que ejecútalo después de ellos. Para cambiar los valores por defecto, recupera antes el `.uasset` de Git.
