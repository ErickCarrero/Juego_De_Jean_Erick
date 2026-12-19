# Estratos · Galerías de Nahra

[Plano](Diseno.svg) · [Render](Umbral.png) · [Comparar las ocho cámaras](Comparar.html)

Descarga esta carpeta con Git LFS y abre Comparar.html en el navegador para pasar de una versión a la otra. Las imágenes se guardan en Antes y Despues.

## Alcance

La base del taladro sigue conectando con la Sima en (3600, 0, −14900) cm. El volumen SM_M_Sima conserva la colisión. Su representación se oculta y los nuevos componentes carecen de colisión. El aro de salida, los puntos de aparición y la navegación se mantienen. En Sima.inl se ajusta la iluminación local. La colonia exterior y los niveles del pozo no forman parte de esta revisión.

| Malla | Triángulos | Uso |
| --- | ---: | --- |
| E9Risco | 56 054 | Remallado por vóxeles de paredes y bóveda, con erosión y estrías |
| E9Piso | 29 440 | Suelo continuo con surcos, polvo y huella circular del nido |
| E9Colonia | 81 280 | Hongos, cristales, grava, capullos, brotes, costillas y arcos de salida |
| E9Hilo | 5 200 | Seda sobre superficies curvas, material aditivo de doble cara |

Total visible de las cuatro mallas, 171 974 triángulos. Las dos mallas anteriores sumaban 125 442. El atlas de suelo usa 2048 × 1024 y el detalle local se repite cada cinco metros. Las demás texturas usan 1024 × 1024. Son doce mapas originales, incluidos normales OpenGL, ORM y emisión. La capa de polvo se mezcla en Unreal. La composición de Luz.py es una referencia de estudio.

## Regeneración

Blender 5.3 usa Sima.blend de la carpeta superior como fuente. Conserva las ediciones manuales en una copia antes de ejecutar Estratos.py con --regenerar. El proceso vuelve a crear el editable, texturas y FBX. Mantén Pintura.py junto al generador.

```
blender -b -P Estratos.py -- --regenerar
blender -b Estratos.blend -P Validar.py
blender -b Estratos.blend -P Luz.py
```

Ejecuta Importar.py mediante UnrealEditor-Cmd con -run=pythonscript -AllowCommandletRendering -dx11 -RenderOffscreen. Actualiza únicamente los recursos E9. Comprueba ESTRATOS_IMPORT_OK.

## Control de calidad

Validar.py revisa las UV, posiciones, recuentos y altura del piso. Mide la distancia de tres puntos verticales a roca y vegetación en 51 puntos por segmento en dos rutas. Es una comprobación geométrica aproximada. Para ver el resultado en partida usa -game -SinMenu -ValidarVeta -FotosEstratos -UseFixedTimeStep -FPS=60 con -UserDir aislado. Para el descenso y el combate repite con -PruebaSima en lugar de -FotosEstratos.

1. Sigue una galería y regresa por la otra con la cámara baja.
2. Esquiva junto a los grupos de cuarzo y compara los pies con el suelo.
3. Desde el centro de la arena comprueba que el arco de retorno es reconocible.
4. Comprueba la lectura de la seda a distancia y el contraste de Nahra en cada perfil gráfico.
