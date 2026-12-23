# Archer · Cénit y humo

En el aire, mantener F suspende al arquero y permite apuntar con la cámara. Soltar dispara tras la preparación de 0,28 s. A los 5 s sale automáticamente. Q cancela la suspensión. El enfriamiento completo cuenta a partir del disparo. La flecha conserva 125 de daño base y un radio de 3,2 m. El arma de inventario conserva sus modificadores y se oculta al vestir el arco.

## Arte

La capa de SKM_EclipseViento conserva el esqueleto de Eclipse. Las cuatro claves de forma afectan la tela y los lazos. Caida y Vuelo se combinan mediante un resorte amortiguado que responde a la velocidad vertical y horizontal. Sesgo añade arrastre lateral y Onda aporta movimiento residual. Es una aproximación visual de la gravedad, sin colisiones por vértice. La escena de Blender enseña extremos del movimiento en los cuadros 1 y 49.

### Huesos de tela

Capa.py abre Viento.blend sin modificarlo y añade cinco cadenas de cuatro huesos: `manto_der`, `manto_medio` y `manto_izq` en la espalda, y `lazo_a` y `lazo_b` en las cintas del cuello. ABP_Filo las mueve con AnimDynamics, igual que la bufanda de Filo, con esferas en el torso y las piernas para que la capa no las cruce. Las formas de viento siguen por debajo y las cintas dependen solo de la física. La malla de Filo no tiene esos huesos y los nodos se saltan.

- `blender -b Arte/Archer/Tormenta/Viento.blend -P Arte/Archer/Tormenta/Capa.py` escribe Capa.blend y SKM_EclipseViento.fbx.
- ImportarCapa.py importa la malla y guarda el esqueleto. Después, Tools/ConstruirAnimFilo.py rehace ABP_Filo.
- Revisar con `-PruebaVistas -ArcherQA` y `-PruebaVistas -ArcherQA -PruebaPostura -PosturaYaw=20` (de espaldas).

![Caída](Viento1.png) ![Vuelo](Viento49.png)

Generar siempre en directorios nuevos y comparar los resultados antes de reemplazar cualquier edición a mano.

- Abrir Arte/Archer/Archer.blend en Blender 5.3 y ejecutar Viento.py en segundo plano pasando después de -- el destino nuevo.
- Ejecutar Corona.py, Aguja.py y Bruma.py en Blender de fábrica de la misma manera, cada uno en su propio destino. La punta de SM_Aguja está en el origen y su eje de avance en Unreal es Y. Conservar el orden Nucleo y Aletas de las ranuras.
- Para el lanzamiento del frasco, regenerar Humo con Arte/Ritmo/Ritmo.py y mantener el FBX y el editable bajo Arte/Ritmo/Humo.
- Ejecutar Sonar.py con Python y NumPy indicando un directorio nuevo como argumento. Revisar los 36 WAV mono de 48 kHz antes de copiarlos a Sonidos. El banco es de síntesis original y usa tres variantes por evento.
- Ejecutar ImportarTormenta.py, ImportarBruma.py y finalmente Acabado.py con UnrealEditor-Cmd y -run=pythonscript. El último necesita -AllowCommandletRendering -dx11 -RenderOffscreen. Comprobar TORMENTA_OK, BRUMA_OK y TORMENTA_ACABADO_OK. Al importar el esqueleto Unreal puede reconstruir la pose de enlace. Revisar las manos en el juego.

## Verificación

Ejecutar -PruebaInterfaz -PruebaArcher con -UseFixedTimeStep -FPS=60 y perfil de prueba aislado. Repetir añadiendo -PruebaSuspension. Comprobar PRUEBA_FRASCO, PRUEBA_HUMO, CENIT suelta, SUSPENSION activa, deriva y gravedad. Solo el ensayo largo concede protección temporal para medir la posición en presencia de enemigos.

[Apuntar](CenitAire.png) · [Impacto](CenitImpacto.png) · [Cortina de humo](NubePlena.png)
