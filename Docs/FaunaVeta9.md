## Comportamiento de fauna en Veta-9

Las criaturas normales patrullan cerca del punto de aparición cuando hay un jugador a menos de 32,5 m. Durante la búsqueda conservan la última posición visible. El rastreo por sí solo no autoriza ataques nuevos. Los tiradores comprueban la cobertura mientras preparan su disparo y durante la recuperación. Los proyectiles en vuelo siguen su trayectoria. El dojo usa los mismos perfiles de combate. Se conserva la prioridad del saqueo de la carretilla.

| Criatura | Radio de ronda | Límite del objetivo desde el nido | Memoria |
|---|---:|---:|---:|
| Acechador | 2,30 m | 26,50 m | 3,4 s |
| Fundidor | 0,85 m | 14,60 m | 1,6 s |
| Polilla | 2,75 m | 24,50 m | 2,6 s |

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

Los valores siguientes son de nivel 1. La velocidad es la de desplazamiento, en metros por segundo. La distancia es la máxima para iniciar un ataque en el plano horizontal. El impacto sigue dependiendo del contacto o del recorrido del proyectil.

| Criatura | Velocidad | Ataque | Distancia | Preparación | Daño base |
|---|---:|---|---:|---:|---:|
| Acechador | 3,73 | Mordida | 1,83 m | 0,35 s | 21,6 |
| Acechador | 3,73 | Arremetida | 5,38 m | 0,56 s | 24,48 |
| Polilla | 3,62 | Aguja | 13,2 m | 0,42 s | 13 |
| Fundidor | 2,65 | Escoria | 10,9 m | 0,62 s | 20 |
| Huso | 4,42 | Mordida | 1,85 m | 0,34 s | 14 |
| Viuda | 3,92 | Mordida | 1,85 m | 0,34 s | 9 |

Los perseguidores intentan cortar el paso. Los tiradores se apartan de la mira y anticipan el movimiento al soltar el disparo. La aguja viaja a 15 m/s y la escoria a 11,3 m/s. El servidor resuelve el primer choque de la esfera, incluidos los obstáculos. La altura de la criatura solo restringe un golpe de contacto. Para probar el disparo desde arriba y la cobertura, ver [Archer](Archer.md).
