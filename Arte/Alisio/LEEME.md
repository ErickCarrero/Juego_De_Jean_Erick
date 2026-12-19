# Alisio · Viaje y exterior de la lanzadera

[Comparar en el juego](Comparar.html) · [Plano inicial](Plano.svg) · [Llegada](Llegada.png) · [Esclusa](Esclusa.png) · [Propulsores](Tobera.png) · [Costado](Perfil.png) · [Configuración de vuelo](Salto.png)

Abre la comparativa desde el repositorio con los archivos de Git LFS descargados. Las flechas cambian de cámara y el deslizador alterna entre la versión anterior y la nueva. Los botones de Filo y Archer alternan entre dos repeticiones del recorrido. Las primeras cinco vistas pertenecen a la cinemática. Las siguientes muestran la salida, doce posiciones alrededor del vehículo y el regreso a la cabina con la cámara del personaje.

## Diseño

El casco toma los colores de [Brújula](../Brujula/LEEME.md). La mitad inferior en grafito queda protegida por un caparazón de esmalte marfil. Las bandas de rescate cruzan la cubierta y las góndolas. El emblema de orientación del proyector se repite en la escotilla y en el dorso. Durante el salto, la silueta de la popa recorta dos motores de crucero y un portalón recogido. En tierra, la misma hoja forma una rampa de cinco metros.

- `Caparazon.py` genera el casco por secciones de perfil variable, los nervios del visor curvo, los faros, los anclajes y la quilla doble.
- `Maquinas.py` construye góndolas, deflectores, turbinas, líneas de combustible, salidas ventrales y apoyos retráctiles.
- `Esclusa.py` aloja el cierre circular tras el plano de la rampa. La cara inferior del portalón se ve desde el espacio. La cara opuesta guía al jugador hacia la puerta al aterrizar.
- `Estela.py` genera la bóveda de salto, el plasma en tres capas, el perfil de las estelas y el inserto de la pista. El cielo curvo envuelve el recorrido de cámara. Las estelas conservan las 170 trayectorias del juego y los seis chorros siguen el empuje existente.
- `Pintura.py` pinta todos los mapas en Blender. Hay dos juegos PBR de 2048² para carenado y dársena y otro de 1024² para el visor. Cada juego incluye Color, Normal, ORM y Luz. Se añaden dos mapas emisivos para el fondo de 2048² y el plasma de 512². Las marcas del suelo y las zonas quemadas coinciden con las toberas. El óxido y las muescas se concentran en las juntas.

## Integración

`NaveExterior.cpp` sustituye la representación exterior tanto en tránsito como en el planeta y mantiene los nodos de cuerpo, patas y bisagra. Las mallas originales que resuelven la colisión siguen ocultas. La bisagra gira en X = −1050 cm, con una caída vertical de 170 cm. La puerta queda retranqueada para que el portalón pueda cerrarse. `ViajeNave.cpp` monta el cielo dentro del recinto opaco de la cinemática. `PlanetaMinas.cpp` integra el disco central de 11,54 m de radio en la plataforma, sin desplazar el anillo exterior ni alterar el suelo físico. Se conserva la nave anterior como respaldo. `NaveTiendaBlockout.cpp` añade únicamente un recorrido de prueba para desarrollo.

`Mallas.json` recoge 13 mallas y 92 308 triángulos de origen. Son recuentos de catálogo antes de instanciar las estelas y propulsores. Los ocho conjuntos grandes de metal pasan de 81 284 a 39 821 triángulos en LOD1. El visor, los efectos y el suelo conservan la forma original. Se añaden cinco materiales y 14 texturas.

## Reproducción en Blender 5.3

Usa una sesión independiente para cada comando desde esta carpeta. Si el editable ya existe, el primer paso requiere `--regenerar`. Antes de sobrescribirlo copia el archivo en `Saved/RespaldoAlisio`. Conserva aparte los cambios manuales de las exportaciones.

```powershell
blender -b --python-exit-code 1 -P Alisio.py -- --regenerar
blender -b Alisio.blend --python-exit-code 1 -P Validar.py
blender -b Alisio.blend --python-exit-code 1 -P Detalle.py
blender -b --python-exit-code 1 -P RevisarFBX.py
blender -b Alisio.blend --python-exit-code 1 -P Luz.py
```

`Validar.py` comprueba normales, UV, tangentes, escala, mallas y mapas empaquetados. Muestrea el barrido de la rampa en 31 posiciones, excluyendo los 35 cm de la bisagra. `RevisarFBX.py` lee de nuevo los 21 FBX, comprueba los triángulos y compara las cotas de ambos niveles de detalle. La desviación máxima de los extremos fue de 3,3 cm en los apoyos. Los cinco renders muestran las formas y acabados en estudio. Los gases, el fondo estelar y las luces de motor se juzgan en las capturas del juego.

## Reproducción en Unreal 5.9

Coordina la escritura de los recursos con el equipo. El importador reemplaza los recursos de Alisio bajo `/Game/Distrito`. Tras revisar los renders, usa la raíz del proyecto con `$ue` apuntando a la carpeta Engine.

```powershell
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/JeanErick.uproject" "-ExecutePythonScript=$PWD/Arte/Alisio/Importar.py" -dx11 -RenderOffscreen -unattended -nop4
& "$ue/Build/BatchFiles/Build.bat" JeanErickEditor Win64 Development "-Project=$PWD/JeanErick.uproject" -WaitMutex -NoHotReloadFromIDE
```

Confirma `ALISIO_IMPORT_OK` y ocho entradas `ALISIO_LOD1`. Inicia cada prueba de juego con `-game -dx11 -RenderOffscreen -windowed -SinMenu -FotosViaje -ViajePacifico -UseFixedTimeStep -FPS=60 -unattended -NoSplash -nop4`. Para evitar texto del editor en las fotos añade `-ExecCmds="t.MaxFPS 0,DisableAllScreenMessages"`. Usa `-UserDir` y `-abslog` diferentes para separar los perfiles de prueba de las partidas reales.

| Parámetros extra | Verificación |
| --- | --- |
| Ninguno | Viaje completo, plataforma que cede, retorno al puerto y tienda. |
| `-FotosAlisio -ResX=960 -ResY=540` | Recorrido corto con Filo hasta reembarcar. Añadir `-AlisioArcher` para Archer. Repetir ambos con `-AlisioOriginal` como referencia. |
| `-FotosAlisio -MedirAlisio -ResX=1920 -ResY=1080 -csvCaptureFrames=1920 -NoVSync -ExecCmds="t.MaxFPS 0"` | Recorrido con Filo sin escritura de capturas. Alternar la versión original y la nueva. |

Pasa los registros de importación y del recorrido a `python Pruebas.py` y los CSV del motor a `python Medir.py`. La comprobación del regreso requiere que el personaje quede dentro de la cabina después de usar la rampa.

## Resultados del 19 de diciembre de 2026

JeanErickEditor Win64 Development compiló con UE 5.9. En el viaje completo se registraron 22 fotos y el regreso a la tienda. En la prueba corta de embarque las doce posiciones de cada personaje coincidieron antes y después. El comparador incluye las 76 imágenes a 960 × 540. Los desplazamientos entre puntos están automatizados. La interacción final usa la acción de embarque del juego.

### Coste de la nueva imagen

Cuatro recorridos con Filo, DX11, 1920 × 1080, sin interfaz de editor, sin PNG, con simulación a paso fijo y render sin límite. `Medir.py` descarta los primeros 144 de 1920 cuadros en cada recorrido y promedia el tiempo de los 18 más lentos para calcular el 1 % bajo. Se incluyen el viaje, la llegada y los cortes de cámara alrededor de la nave.

| Orden | Media (fps) | 1 % bajo (fps) | Mediana (ms) | Máximo (ms) |
| --- | ---: | ---: | ---: | ---: |
| Anterior 1 | 136,7 | 74,2 | 7,28 | 31,76 |
| Alisio 1 | 133,4 | 81,2 | 7,60 | 32,70 |
| Alisio 2 | 133,4 | 90,3 | 7,61 | 15,70 |
| Anterior 2 | 137,2 | 94,2 | 7,34 | 12,99 |

El coste observado ronda 0,30 ms por cuadro en la mediana. La dispersión entre repeticiones impide atribuir una mejora a los cuadros más lentos. Estas cifras corresponden a la ruta de viaje en modo pacífico. Queda por medir el combate y una sesión en red por Internet.

### Embarque en cooperativo

La primera prueba detectó una suposición antigua de `ProbarRuta` en `RedVeta.cpp`. Tras recoger el cristal, Archer se quedaba junto al vagón, lejos del acceso. Los procesos terminaban sin errores aunque la expedición nunca llegara a puerto. El ensayo de desarrollo ahora lo coloca junto a la rampa después de comprobar que Filo no puede despegar solo. La distancia de interacción del juego sigue siendo la misma.

Para repetirlo, usa la [prueba de persistencia de RedVeta](../../Docs/RedVeta.md) con dos perfiles de prueba nuevos. Pasa los registros de ambos procesos y los de reanudación a `Pruebas.py`. El servidor debe registrar el bloqueo, la llegada del invitado a la rampa y los ocho pasos individuales entre mina, nave y puerto. El cliente debe llegar a la última fase. En la prueba local los dos llegaron al puerto y volvieron a la mina. Una venta de 70 cr y los aportes de 240 y 60 cr dejaron 20 y 10 cr en las carteras. Ambos recuperaron los mismos saldos y la mercancía restante de 35 cr tras reiniciar.

### Revisión manual sugerida

1. Durante la ida y el regreso, observar el cierre del portalón y los gases de los motores a velocidad normal.
2. Subir a pie con una muestra voluminosa y rodear las patas para comprobar la distancia entre la silueta y la colisión original.
3. Repetir el embarque con Fred desde otra red y comprobar la entrada de ambos en la nave. La validación automática utilizó dos procesos en el mismo PC.
