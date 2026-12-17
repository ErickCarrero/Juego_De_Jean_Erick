## Comportamiento de fauna en Veta-9

Las criaturas normales patrullan cerca del punto de aparición cuando hay un jugador a menos de 32,5 m. Durante la búsqueda conservan la última posición visible. El rastreo por sí solo no autoriza ataques nuevos. Los golpes ya anunciados mantienen sus reglas de impacto. Los jefes, el dojo y la prioridad del saqueo de la carretilla conservan su lógica.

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
