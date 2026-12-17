# JeanErick · Guía de continuidad

Reconstrucción del 14 al 16 de diciembre de 2026 a partir de 13 registros de Claude Code, seis archivos de memoria, el historial Git y los archivos locales. Los resultados de pruebas anteriores proceden de esos registros. Las propuestas de diseño se distinguen de lo que ya tiene código.

## Qué experiencia buscamos

Un roguelike de acción en tercera persona donde la expedición alimenta la vida de una tienda. El jugador sale de Puerto Madera en su nave, explora un planeta, supera encuentros y vuelve con mercancía. Lo que decide vender va al expositor. Lo que quiere conservar va a la nave. Las necesidades de los clientes dan motivos para volver a explorar.

El objetivo del proyecto es cooperativo. La fase de pulido de diciembre se centra en un jugador. La red y el emparejamiento quedan fuera de esta fase. Se busca mejorar lo que ya funciona, con especial atención a la respuesta de los controles, el impacto de cada golpe y la legibilidad del mundo.

## Dirección artística

3D estilizado con volumen, proporciones expresivas y materiales reconocibles a distancia de juego. Evitar tanto el fotorrealismo como la caricatura extrema. La silueta debe funcionar desde delante, de perfil y desde atrás. Reservar el desgaste fino para los detalles cercanos.

| Referencia | Qué aporta |
| --- | --- |
| Risk of Rain 2 | Siluetas, ritmo, lectura del combate y organización del HUD |
| Lethal Company | Proporciones y personalidad de los espacios |
| Moonlighter | Fantasía, calidez de la tienda y relación entre comercio y exploración |
| Monster Hunter World | Acabado de armaduras, materiales, iluminación y sensación de peso |
| Monster Hunter Wilds | Referencia secundaria para el impacto y las animaciones del combate |

El reparto **85 % Risk of Rain 2 y 15 % Monster Hunter Wilds** describe el tacto del combate. Priorizar movilidad y respuesta inmediata. Usar anticipación, pausa breve al impactar y recuperación para comunicar peso. Mantener habilidades originales. Se descartaron un desplazamiento que atraviesa a todos y un especial que encadena teletransportes entre enemigos.

### Aplicación por escenario

- **Puerto Madera y tienda.** Madera en el suelo, paredes de madera y cemento, faroles, estantes creíbles y productos visibles. La entrada, los expositores, la caja y el tablón deben explicar por dónde circulan los clientes.
- **Nave.** Base pequeña con formas de casco, superficies metálicas y piso claro pulido con aspecto de mármol. Interiores futuristas inspirados en Warframe. Armadura en una vitrina mecánica retroiluminada y casilleros iluminados. El orbe central debe reflejar el destino elegido. La terminal reúne Rumbo y Mejoras en pestañas.
- **Veta-9.** Colonia minera abandonada en una caverna enorme. Arriba dominan maquinaria, tuberías, campamento, ascensores averiados y luces de emergencia. Al descender, la industria cede terreno a hongos gigantes, cristales, costillas y bioluminiscencia. Las plataformas inestables introducen peligro en la travesía. Mantener una paleta común entre la cueva y la gruta.

La [guía visual](../Arte/Ronin/Guia-visual.md) describe los perfiles de iluminación, el contraste cálido con sombras frías y las limitaciones de SM6. Revisar también el perfil equilibrado antes de aprobar el color. La configuración documentada arranca en DX11.

## Comercio, personajes y progresión

**Tienda probada en sesiones anteriores.** Al abrir la puerta con E entran clientes. Recogen mercancía, hacen fila y el jugador cobra en caja con E. Otros dejan encargos con el empleado que aparecen como papeles en el tablón. La sala de entrenamiento es un dojo separado con un gong para reponer enemigos. Consultar `NaveTiendaBlockout`, `ClienteNave` y `SalaEntrenamiento`.

**Diseño pendiente.** Las capturas deberían producir materiales que diversas especies compran según sus necesidades. El equipo dejó esta función en pausa mientras definía personajes y planeta. Revisar los diseños antes de retomarla. La siguiente candidata es la Rastreadora, con lectura de huellas. La idea general es combinar dos o tres habilidades, movilidad y una pasiva que aporte al equipo. Contar monstruos y anticipar peligros fueron otras ideas.

**Poder por partida.** Empezar con atributos base, ganar objetos durante encuentros, combinar sus efectos y volver al punto de partida al iniciar otra expedición. El equipo debe verse en el personaje y aportar ventajas pequeñas pero perceptibles. Evitar acumulación permanente ilimitada. Aclarar qué equipo se conserva en la bodega y qué bonificaciones se reinician antes de cambiar la persistencia.

La [base de GAS](../Source/JeanErick/Sistema/LEEME.md) y [PartidaJE](../Source/JeanErick/Sistema/PartidaJE.h) separan atributos, objetos de partida y utilidades de nave. Las botas de velocidad, resortes de salto, piedra de afilar y reloj de arena son objetos provisionales. Hay rendimientos decrecientes y topes. Auditar las mejoras antiguas antes de retirar sistemas.

## Filo, el rōnin de humo

Máscara blanca esculpida con ojos rojos y sonrisa dentada, cabello negro recogido, cinta y bufanda rojas, armadura negra con ornamentos dorados, cinturón marrón, botas y hoja de brillo rojo. Separar metal, cuero y tela mediante materiales PBR. Conservar la continuidad anatómica y los dedos en la empuñadura aunque el equipo sea modular. Ver el [flujo actual de Rōnin](../Arte/Ronin/LEEME.md).

| Acción | Intención y control registrado |
| --- | --- |
| Instinto | Avisar antes de un ataque incluso fuera de cámara |
| Clic izquierdo | Combo de tres cortes y ataques normales en el aire |
| Q | Paso fantasma detrás del objetivo, con niebla, golpe y aturdimiento |
| Clic derecho | Mantener guardia o sincronizar el bloqueo para contraatacar |
| R | Círculo de filos, pose fija en el centro, tajos en el suelo y en volumen. Solo el golpe final aturde |
| F | Ataque fuerte en tierra con avance limitado. En el aire activa la picada especial con seis segundos de recarga |
| Movimiento | Doble salto, esquiva con Ctrl, caminar con Alt y sprint manteniendo Shift o L3 |

El trote normal conserva la postura erguida. El sprint ninja aprobado lleva cadera baja, rodillas flexionadas, torso casi horizontal, ambos brazos atrás y mirada al frente. La referencia de velocidad es 800 cm/s. Al atacar se conserva el 45 % de la velocidad. La katana se desenvaina al atacar y vuelve a guardarse.

Los cambios de combate usan el recorrido de la hoja frente a la cápsula del enemigo, giro asistido breve, paso durante el ataque y pausa de impacto. Comprobar el primer corte después de Paso fantasma. El monstruo de prueba sirve para validar el sistema. Los jefes y el catálogo final de enemigos siguen sin definirse en estas fuentes.

## Interfaz y viaje

Arriba a la izquierda van vida, nivel y efectos. Abajo a la derecha, ataques y movilidad. Arriba a la derecha, **Shift** como nombre de etapa, tiempo, nivel enemigo, bajas y objetivos. En pausa, separar estadísticas efectivas del personaje e inventario. Mantener el lenguaje de color entre portada, terminal, pausa y habilidades.

Para probar el viaje, abrir la consola de la nave con E, elegir Veta-9 en Rumbo y pulsar Enter para fijar destino. Pulsar Enter de nuevo para despegar. Revisar vibración, transición y aterrizaje. Salir por la escotilla, bajar a la gruta y volver a embarcar con E en la rampa. Repetir hacia Puerto Madera y confirmar que la escotilla lleva a la tienda.

## Estado técnico y trabajo paralelo

Instantánea local del 16 de diciembre. Unreal Engine 5.9, C++, Blender 5.3 y Git LFS. El mapa de inicio es `/Game/ThirdPerson/Lvl_ThirdPerson`. Hay escenarios que se generan en ejecución. Buscar solo archivos de mapa da una visión incompleta.

| Rama local en la recuperación | Trabajo registrado |
| --- | --- |
| `claude/project-thread-sp8bij` | Combate y movimiento en `5042780` y `e8cc3d3`, HUD en `eb516a1`, ataque aéreo y envainado en `a5c5783` |
| `claude/project-thread-bzeynt` | Viaje y planeta en `24dd8bb`, mina 3D en `8cdd448` |

Ambas sesiones compartían carpeta. En la rama de combate hay modificaciones locales de nave e interfaz y archivos sin seguimiento de Minas, NaveExterior, PlanetaMinas y ViajeNave. Comparar con la rama del mundo antes de integrar. Que el juego abra con ambos sistemas en esta carpeta no demuestra que estén juntos en un commit.

### Producción y errores que conviene recordar

- **Mina.** `Arte/Minas/Minas.py` genera mallas y atlas en Blender. La importación de materiales necesita `-AllowCommandletRendering`. `APlanetaMinas::PonerMallas3D` sustituye la geometría provisional. Unreal coordina colocación, iluminación, encuentros y viaje mediante `NaveBase`, `ViajeNave` y `NaveExterior`.
- **Escala.** Exportar FBX en centímetros con unidad 0.01, objeto Armature y hueso root real. Una raíz a escala 100 provocó encogimiento y piernas en V. Verificar transformaciones con SkeletonModifier. Si el personaje sale gris, revisar que las ranuras de material se guardaron y sobreviven a una recarga.
- **Animación.** Existe una ruta de generación de ABP_Filo con `Tools/ConstruirAnimFilo.py` y JeanErickHerramientas de tipo UncookedOnly. Confirmar qué malla y grafo usa la versión activa antes de regenerar recursos antiguos. La IK analítica evitó torsiones de rodilla. Las cajas demasiado finas de AnimDynamics desestabilizaron la tela. Se pospuso Motion Matching por el tamaño del conjunto de animaciones.
- **Pruebas históricas.** En modo juego, `-PruebaFilo` registra pies, tela y estado. `-PruebaVistas` genera capturas de carrera en Saved/Vistas. `-FotosViaje` genera capturas en Saved/FotosViaje. Revisar logs además del resultado visual.

## Siguiente sesión de pruebas

1. Confirmar con el equipo la picada con resortes de salto, el combo aéreo, el límite de F cargada y el retorno de la katana a reposo. Se reportó una pausa de uno o dos segundos con salto mejorado.
2. Revisar el deslizamiento residual al soltar el sprint o invertir dirección. La memoria técnica registra un caso cercano a 30 cm.
3. Recorrer la ruta de ida y vuelta y comprobar colisiones, iluminación, plataformas, enemigos y retorno. La sesión anterior informó éxito. Falta distinguir esa prueba del visto bueno del jugador.
4. Verificar que una partida nueva reinicia el poder temporal y conserva únicamente lo previsto. Definir después la relación entre botín de venta, almacén y capturas.

## Procedencia

En el índice privado local, buscar las sesiones por prefijo. `c0cd7b` reúne comercio, arte y locomoción. `6a05af` recoge el pulido y la progresión. `7bcd48` cubre combate e interfaz. `9b74c8` cubre Veta-9. Hay sesiones breves y reintentos. El índice enlaza cinco adjuntos locales. Los documentos externos mencionados en las conversaciones pueden tener contenido adicional.
