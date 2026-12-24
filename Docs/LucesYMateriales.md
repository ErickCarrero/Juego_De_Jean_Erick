# Luces y materiales

| Efecto | Dónde | Cómo se ajusta |
|---|---|---|
| Ruido procedural | Tienda, nave, sala, Veta-9 y fauna. Varía color y rugosidad | `DetalleManchas`, `DetalleRugosidad` en cada material |
| Normales | Las de cada atlas más un relieve fino sacado del ruido. El agua gana ondas | `DetalleRelieve` en cm, `OndaAltura` en `M_Agua` |
| Oclusión ambiental | Pantalla (SSAO) y cavidades pintadas de los atlas | `AplicarOpciones` en `InterfazJE.cpp`, `DetalleCavidad` |
| Sombras suaves | Sol del nivel, con penumbra que crece con la distancia. Contacto en las luces con sombra | `SombrasSuaves` en `InterfazJE.cpp` |
| Reflejo planar | Piso de la tienda y lámina baja de la gruta | `EspejoJE.cpp`. Comparar con `-SinEspejos` |
| Resplandor | Lámparas, cristales y hologramas por encima de un umbral | `BloomIntensity`, `BloomThreshold` en `InterfazJE.cpp` |
| Rugosidad | Mapas ORM de cada atlas. Piso de la tienda más pulido, espuma mate en el agua | `DetalleRugEscala` |
| Luz bajo la piel | Clientes, fauna, arácnidos, hongos, orquídeas y hueso | `Piel` en `MI_Puerto_*`, `PielFuerza` y `PielTono` en los demás |

Filo queda fuera de los cambios de material: su acabado de anime no recibe la luz del nivel. `M_Personaje` trae `Piel` en 0, así que Archer tampoco la usa.

## Perfiles

Rendimiento apaga el reflejo planar y las sombras suaves. Equilibrado y Cinemático los usan. El reflejo planar dibuja la escena otra vez, por eso solo funciona con la cámara dentro de su zona y se apaga con dos jugadores en la misma pantalla. Necesita `r.AllowGlobalClipPlane=True`: al cambiarlo, Unreal recompila los shaders.

## Regenerar

`UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>/Tools/MejorarMateriales.py -AllowCommandletRendering -dx11`

Debe terminar con `MATERIALES_FIN`. Los materiales que ya tienen el acabado salen como `MATERIAL_YA`. Los importadores de Arte rehacen sus materiales, así que ejecútalo después de ellos. Para cambiar los valores por defecto, recupera antes el `.uasset` de Git.
