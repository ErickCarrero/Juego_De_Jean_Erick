# Bioprospectores · Puerto Madera

## Ajustes para jugar

En **Opciones → Iluminación y reflejos** hay tres perfiles. Se guardan por usuario en GameUserSettings.ini. El perfil se aplica a la cámara de Filo y la calidad gráfica general de Unreal también afecta al resultado.

| Perfil | Iluminación indirecta dinámica | Reflejos | Acabado |
|---|---|---|---|
| Rendimiento | Desactivada | Sin SSR | Oclusión ligera, menos resplandor, sin polen animado |
| Equilibrado | Luces de relleno locales | SSR moderado | Oclusión de contacto, contraste cálido y sombras frías |
| Cinemático | SSGI en SM5, Lumen solicitado en SM6 | SSR en SM5, Lumen solicitado en SM6 | Mayor calidad de oclusión, grano y destello suaves |

DirectX 11 es el inicio predeterminado en Windows tras el cierre en D3D12. Se conservan los destinos de compilación SM5 y SM6. El perfil cinematográfico impone más carga. La rama SM6 no está validada. Seleccionar un perfil no cambia la API gráfica. El método de iluminación seleccionado se registra como ORBITAL en el log. El registro confirma la selección, no la ejecución de cada pasada de GPU.

La portada y sus partículas utilizan Slate. El fondo se carga desde Content/Slate/Portada.png. Los botones, el foco de teclado y los controles son widgets separados. El mismo lenguaje de color se usa en la pausa, la terminal, el inventario y las habilidades. La sangre y los pasos tienen interruptores independientes.

## Controles y contacto

- E interactúa. Al elegir una muestra se ponderan la distancia y la orientación del personaje, y se comprueba la línea de visión. La recogida dura 210 ms.
- G busca una posición libre. Si no hay hueco en el abanico frontal, la muestra sigue en las manos. La geometría ornamental carece de colisión. El cuerpo principal usa física, amortiguación y detección continua.
- El salto tiene 100 ms de tolerancia al dejar un borde. Tras gastar los saltos, un toque hasta 120 ms antes de aterrizar se consume al tocar suelo. La cámara se adelanta hasta 30 cm con la velocidad.
- Los pasos sintetizados se disparan por distancia y aterrizaje. El timbre se elige por nombre del componente, material y actor de suelo. Los acabados que comparten colisión utilizan el mismo timbre.
- Las estelas y los destellos no cambian las cifras de daño. Los impactos fuertes usan ámbar. Las gotas siguen una trayectoria con gravedad y dejan marcas temporales sobre superficies estáticas.

## Alcance de la lista técnica

| Área | Cambios de esta versión | Base existente o límite |
|---|---|---|
| Luz y sombras | Relleno en candelas, temperatura de color, emisivos, radios de fuente, sombras de contacto y oclusión ambiental | El proyecto ya contempla Lumen y mapas de sombras virtuales. No se horneó GI. La iluminación estática está deshabilitada. |
| Superficies | Instancias dinámicas de materiales para madera, metal, tela y luces. Variaciones de color por zona. | El rōnin conserva el PBR con atlas de color, normales y metalicidad/rugosidad. No se añadieron desplazamiento, teselación ni materiales meteorológicos. |
| Escenarios | Banderines, cortinas, cenefas, anillos en el suelo, indicadores de vitrina, senderos de luz y decoración por instancias | La tienda, la nave y la sala de entrenamiento conservan sus funciones. No hay océano, carreteras ni terreno exterior nuevo. |
| Ambiente | Polen, movimiento de las hojas, caída de detalle por distancia y perfil | El cielo espacial de las ventanas ya existía. Sin ciclo meteorológico ni simulación volumétrica nueva. |
| Cámara | TAA, nitidez, adaptación de exposición, curva fílmica, color de sombras y altas luces, resplandor, grano opcional y viñeta | No se instalaron DLSS, XeSS, FSR ni generación de cuadros. Se mantiene desactivado el desenfoque de movimiento. |
| Animación | Suavizado, arranque, salto y transición al recoger | Se mantienen el rig, los Blend Spaces, el bloqueo de pies, las animaciones y Motion Warping. El abrigo sigue deformándose por huesos. |
| Efectos y sonido | Marcas de impacto, estelas, polen, pasos espaciales, reacciones de interfaz | La pausa de impacto, sacudida y cola de acciones ya existían. No se cambió la música ni se añadieron HRTF, destrucción o fluidos. |
| Rendimiento | Lotes de instancias, actualización de polen a 30 Hz como máximo, descarte por distancia, reutilización de voz de pasos y ajustes de streaming y precarga | La precarga efectiva depende del controlador y de la API. No hay objetivo de FPS certificado ni perfil de GPU exhaustivo. |

Quedan fuera de esta compilación los renderizadores alternativos como DDGI, VXGI, ReSTIR y trazado de caminos, las integraciones específicas de proveedores y los sistemas de simulación que necesitan contenido nuevo. El listado adjunto no se implementó íntegramente.

## Pruebas reproducibles

Ejecutar JeanErick.uproject con UnrealEditor y los argumentos indicados, uno por ejecución. Las pruebas automatizadas recrean sus capturas en Saved.

| Argumentos | Qué observar |
|---|---|
| `-game -PruebaInterfaz -PruebaContacto` | Menús, perfiles, daño, inventario, pausa, reinicio y caída de una muestra. Buscar CONTACTO e INTERFAZ_FIN. |
| `-game -PruebaFilo` | Movimiento, pies, saltos, pasos y animaciones. Buscar PRUEBA_ALTOS, PRUEBA_PIES y PRUEBA_FIN. |
| `-game -PruebaCombate` | Respuesta del objetivo y efectos. Buscar COMBATE_PRUEBA_FIN. |
| `-game -FotosNave` | Instalación de módulos, terminal y rumbo. Buscar FOTOS_NAVE_FIN. |

Las pruebas de una partida local no certifican el comportamiento en cooperativo, hardware diferente ni un ejecutable empaquetado.
