# Nácar · Gruta del leviatán

[Comparar diez vistas de Unreal con Filo y Archer](Comparar.html) · [Boceto del cauce](Diseno.svg) · [Boceto de la geoda](Geoda.svg)

El primer plano desde las galerías queda enmarcado por las costillas. Mirando a la derecha, las raíces y esporas de los hongos reaparecen dentro de las cuencas del fósil. Al fondo, dos afloramientos de cuarzo flanquean las losas. Dejamos el centro del salto despejado para que se lea la silueta de cada plataforma. Al volver, el reflejo azul guía hacia la salida.

![Cauce en Blender](Cauce.png)

## Montaje

- `PlanetaMinas.cpp` monta las nueve piezas visuales sin colisión, solapamientos ni navegación. Si falta alguna, conserva la vista original. La colisión sigue en `SM_M_Gruta`. El cauce, las plataformas móviles, los recursos, el agua y los hongos pequeños siguen usando sus ubicaciones originales. Las esporas de la gruta tienen un pulso de luz de 7,6 segundos.
- El cráneo se esculpe por volumen a partir de arcos y placas. Los incisivos, defensas y barbas están en la misma pasada de dibujo que las cuencas. El bloque de las costillas y los doce hongos mayores se reconstruyen por separado.
- `Nacar.blend` usa centímetros y el origen de `Minas.blend`. El suelo en Blender se sitúa a −700 cm. En Unreal se añade el desplazamiento de la gruta. Nueve piezas con 190 262 triángulos en primer plano. Las seis de mayor detalle tienen otro nivel generado en Blender, con 92 908 triángulos en conjunto. Sumando las tres piezas fijas resultan 97 466 triángulos con todos los niveles lejanos.
- Cuatro juegos PBR a 2048 × 2048 para piedra, laja, marfil y crecimiento orgánico. Cada uno incluye color, normal OpenGL, ORM y emisión. El quinto material usa un atlas de luz aditivo de la misma resolución. El nido y el carro mantienen el material de la gruta original.
- La caída de la primera plataforma se comprueba en `-FotosViaje`. El mensaje que indica que el jugador cayó es el resultado esperado.

## Regeneración

Desde esta carpeta, con Blender 5.3 y el repositorio completo con Git LFS. Conservar las ediciones manuales aparte. Para reemplazar el editable se exige `--regenerar` y se guarda antes una copia de seguridad en `Saved/RespaldoNacar`. Si cambia la topología de `Minas.blend`, revisar los intervalos de caras en `roca()`.

```powershell
blender -b --python-exit-code 1 -P Nacar.py -- --regenerar
blender -b Nacar.blend --python-exit-code 1 -P Validar.py
blender -b Nacar.blend --python-exit-code 1 -P Inspeccion.py
blender -b Nacar.blend --python-exit-code 1 -P Detalle.py
blender -b Nacar.blend --python-exit-code 1 -P Luz.py
```

Revisar los tres renders antes de reimportar. Usar el editor completo de UE 5.9 porque se requiere `StaticMeshEditorSubsystem` para importar LOD1 y el renderizador para compilar los materiales. Desde la raíz del proyecto, con `UnrealEditor-Cmd.exe` en PATH se ejecuta así.

```powershell
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" "-ExecutePythonScript=$PWD/Arte/Minas/Nacar/Importar.py" -unattended -dx11 -RenderOffscreen -NoSound -NoRestoreOpenAssets -nop4 -NoSplash
```

Comprobar las seis líneas `NACAR_LOD1` y el cierre `NACAR_IMPORT_OK`. `Inspeccion.py` compara 741 alturas de la base y del suelo visible. Las dos superficies coinciden en esos puntos. La validación evita el paso de cristales por el centro de las losas.

## Cámara y pruebas

En `-game -dx11 -SinMenu -ValidarVeta -FotosNacar -UseFixedTimeStep -FPS=60`, los archivos van a `Saved/FotosViaje/Nacar0.png` hasta `Nacar9.png`. Usar un `-UserDir` de prueba distinto por toma. Añadir `-NacarArcher` para cambiar de personaje, `-GrutaOriginal` para comparar con el mismo recorrido sin la nueva capa, y `-MedirNacar -csvCaptureFrames=1290 -NoVSync -ResX=1920 -ResY=1080 "-ExecCmds=t.MaxFPS 0"` para medir sin guardar capturas. `Medir.py` compara los CSV tras descartar los primeros 360 cuadros. El 1 % bajo es el inverso del promedio de los diez fotogramas más lentos.

### Comprobación del 19 de diciembre de 2026

JeanErickEditor Win64 Development, DX11 a 1080p, sin límite de cuadros, ruta de diez posiciones en modo pacífico. Se midieron 930 cuadros útiles por pasada. Las cifras describen esta cámara y este equipo. La medición corresponde a Filo. Queda pendiente medir un combate con dos jugadores.

| Versión | Media | 1 % bajo | Mediana de cuadro | Cuadro más lento |
| --- | ---: | ---: | ---: | ---: |
| Gruta original | 139,1 fps | 92,1 fps | 6,79 ms | 11,99 ms |
| Nácar | 128,3 fps | 85,3 fps | 7,42 ms | 15,43 ms |

La renovación costó 0,63 ms de mediana en estas dos pasadas. Los dos rescates, la caída de la losa y la vuelta a Puerto Madera pasaron la prueba de viaje. El pozo, las galerías y la gruta sumaron 2 720 muestras de recorrido sin fallos.

### Revisión manual

1. Desde la boca de la gruta, girar hacia los hongos y volver a mirar el cráneo. Comprobar el contraste de las raíces frente a las cuencas.
2. Saltar por las tres losas y mirar las geodas desde arriba. Las agujas deben dejar libre el centro.
3. Volver por la orilla con Archer para revisar en movimiento los bordes finos de las costillas y la iluminación de la capa. En las tomas con Filo, su espalda sigue bastante oscura en el centro de la sala.
