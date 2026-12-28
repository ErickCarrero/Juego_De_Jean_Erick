## Comportamiento de fauna en Veta-9

Las criaturas normales patrullan cerca del punto de aparición cuando hay un jugador a menos de 32,5 m. Durante la búsqueda conservan la última posición visible. El rastreo por sí solo no autoriza ataques nuevos. Los tiradores comprueban la cobertura mientras preparan su disparo y durante la recuperación. Los proyectiles en vuelo siguen su trayectoria. El dojo usa los mismos perfiles de combate. Se conserva la prioridad del saqueo de la carretilla.

El límite territorial se mide en horizontal desde el nido y se suspende durante la provocación por daño. La memoria empieza cuando termina el rastreo.

| Criatura | Radio de ronda | Límite del objetivo desde el nido | Memoria |
|---|---:|---:|---:|
| Acechador | 2,30 m | 65 m | 8 s |
| Fundidor | 0,85 m | 42 m | 6 s |
| Polilla | 2,75 m | 60 m | 7 s |

Con -game -SinMenu -PruebaFauna, una pista aislada usa una pared móvil que bloquea Visibility. Se mide desplazamiento sin objetivo, detección con la vía despejada, pérdida del objetivo con avance hacia la última posición y regreso a menos de 3,15 m del origen. La salida esperada es FAUNA_FIN ok=1 patrulla=3 deteccion=3 rastro=3 regreso=3.

## Navegación local

Las criaturas normales de Veta-9 comprueban si cabe su cuerpo en el tramo directo. Cuando el tramo falla, buscan un desvío con A* sobre celdas de 64 cm. Cada criatura puede expandir hasta cinco nodos por cuadro y el grupo hasta 24. La búsqueda se interrumpe tras 240 nodos y espera antes de reintentar. Los obstáculos se consultan por Visibility en el mundo actual. La Polilla puede volar sobre huecos. Acechador y Fundidor requieren apoyo del suelo. El Acechador comprueba el corredor antes de iniciar una embestida.

Ejecutar con -game -SinMenu -PruebaRutas y buscar RUTAS_FIN aprobadas=6/6. Cada pista desplaza una criatura lejos de su punto de aparición y comprueba su retorno tras 13 segundos. La tolerancia es de 3 m horizontales y 45 cm verticales, acorde con las rondas de descanso. RUTA_VETA indica el desplazamiento final por pista.

| Pista | Obstáculo |
|---|---|
| 0 | Encierro en U con salida en dirección contraria al destino |
| 1 | Abertura de 80 cm, más estrecha que el Fundidor |
| 2 | Zanja de 240 cm con puente lateral para el Acechador |
| 3 | La misma zanja para la Polilla |
| 4 | Rampa de 150 cm de desnivel |
| 5 | Puerta que se cierra durante el recorrido |

En la mina, corta la línea de visión detrás de un pilar, cambia de dirección y observa dónde termina la búsqueda. Comprueba el regreso al abandonar el territorio y la respuesta del Acechador frente al pozo. El cálculo local tiene un alcance limitado. Los laberintos grandes y los pisos superpuestos pueden requerir rutas adicionales.

## Presión en combate

Los valores siguientes corresponden a los perfiles de código de nivel 1 en dificultad Normal, antes de aplicar defensa o cambios del panel de pruebas. La velocidad es la de desplazamiento, en metros por segundo. La distancia es la máxima para iniciar un ataque en el plano horizontal. El impacto sigue dependiendo del contacto o del recorrido del proyectil.

| Criatura | Velocidad | Ataque | Distancia | Preparación | Daño base |
|---|---:|---|---:|---:|---:|
| Acechador | 3,45 | Mordida | 1,83 m | 0,55 s | 12 |
| Acechador | 3,45 | Arremetida | 5,38 m | 0,75 s | 13,6 |
| Polilla | 3,62 | Aguja | 13,2 m | 0,70 s | 9 |
| Fundidor | 2,65 | Escoria | 10,9 m | 0,85 s | 14 |
| Huso | 3,55 | Mordida | 1,58 m | 0,55 s | 10 |
| Viuda | 3,40 | Mordida | 1,58 m | 0,55 s | 7 |

Los perseguidores intentan cortar el paso. Los tiradores se apartan de la mira y anticipan el movimiento al soltar el disparo. La aguja viaja a 9,5 m/s y la escoria a 8,5 m/s. El servidor resuelve el primer choque de la esfera, incluidos los obstáculos. La altura de la criatura solo restringe un golpe de contacto. Para probar el disparo desde arriba y la cobertura, ver [Archer](Archer.md).

## Probar puntería y cobertura

La Polilla y el Fundidor estiman dónde estará el objetivo al llegar el proyectil. Solo cuentan la velocidad horizontal, hasta 6 m/s. En Normal la Polilla aplica el 95 % del adelanto y el Fundidor el 91 %. Esos porcentajes describen distancia anticipada, no probabilidad de acierto. Si una pared corta la anticipación, prueban la mitad, luego un cuarto y por último la posición actual. Una vez disparado, el proyectil viaja en línea recta.

En desarrollo, usa una carpeta de perfil separada por prueba.

- Con `-game -SinMenu -PruebaPelea -PeleaTiro -PruebaTrayectoria -UseFixedTimeStep -FPS=60 -UserDir=<perfil>`, Filo se desplaza lateralmente sin atacar en tres rondas de 22 s por tirador. Repite con `-PeleaArcher`. Comprueba `TRAYECTORIA_QA fallos=0` y revisa tiros, golpes y daño en `PELEA_RESUMEN`. No se espera derrotar al enemigo en este ejercicio.
- Sustituye `-PeleaTiro` por `-PeleaParte=2` para incluir cinco grupos y dos duelos con el Centinela. Archer prioriza blancos visibles. Si una pelea con ataques agota el tiempo, revisa la imagen `Limite_*` en `Saved/FotosViaje` del perfil antes de atribuir la demora al enemigo. Los golpes de un grupo pueden incluir ataques cuerpo a cuerpo.
