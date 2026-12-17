# Bioprospectores · revisión del 17 de diciembre de 2026

La base local d6c4a76 incluía el trabajo 2f51ccd que cita el Word. El documento contiene cuatro imágenes. Blender encontró dos mallas estáticas y ninguna acción en Arte/Siro/Veta.blend. La escena corresponde a la Polilla y el Fundidor anteriores. Faltan el paquete Bioprospectores-34.zip, la escena con cuatro prototipos, los FBX, las 28 acciones, los mapas y el parche descritos.

## Comparación y pendientes

| Fase | Estado local | Pendiente para darla por terminada |
|---|---|---|
| 0–2 | Historial integrado, comprobación de punteros LFS correcta. Ya había selección de personaje, cámara, reaparición, opciones, mezcla por canales y pasos. VerificarPulido.py pasó con los registros de Filo, Archer, combate e interfaz con sonido. | Copia de seguridad separada, escucha de la mezcla por superficies, contratos y prueba de todas las zonas con mando. |
| 3 | Se conservan las tres especies y la vida base de 300, 215 y 115. Avisos verde, naranja y celeste y fluidos diferenciados. | Integrar los modelos aprobados, acciones, materiales y efectos de muerte. Sustituir geometría provisional, revisar contorno, menú y siluetas en gris a 20 m. |
| 4 | Archer carga en 0,72 s, mantiene la pose y dispara al soltar. Tras cancelar exige otra pulsación. Mira progresiva. Se conserva Filo con su ajuste de brazos anterior. | Archer B, carcaj, agarre y clips específicos de daga, habilidades y locomoción. Revisar cada cancelación con controles reales. En Filo faltan nuevos clips y afinar apoyos. La prueba midió desplazamiento del pie en movimiento de 1,9 cm de mediana y 13,5 cm en el percentil 90. Incluye despegues. |
| 5 | Barras Slate al apuntar o dañar, último impacto opcional y críticos con signo de admiración. Créditos, cuota, ayuda del tablero, ocultación de indicadores de tienda en vuelo, DESPEGAR y destinos Próximamente. | Selector 3D, oclusión, revisión de textos, unificación visual, letrero y columna, navegación completa con mando y ultrapanorámico. |
| 6 | Había cinco enemigos y muestras de tienda. Ahora aparecen 13 enemigos y cinco recursos en Veta-9. Hay botín, captura, jaulas vendibles y maduración. La cuota usa ventas acumuladas. Se guardan créditos, compras de utilidad y progreso de cuota localmente. | Ajustar posiciones, dificultad y precios. Las jaulas y muestras reutilizan geometría provisional. Faltan pose de transporte, variantes de clientes, maniquí y validación de una partida completa con venta y recarga de guardado. El inventario físico de muestras no se guarda al cerrar. |
| 7 | Ocho temas originales con transiciones y canal de música, más los controles de sensibilidad y sacudida existentes. Se generó Shipping Win64. | Escuchar y ajustar música y ambiente, accesibilidad de texto y reasignación de teclas, iluminación, rendimiento en la PC objetivo y sesión manual de al menos 30 minutos. |

## Decisiones de esta versión

La captura se inicia a menos de 230 cm con línea de visión y manos libres si la criatura está aturdida o por debajo del 25 % de vida. El aturdimiento normal dura 1,4 s. Se comprueba al empezar y el jugador debe mantener E durante 1,5 s sin soltar, recibir daño ni alejarse. La jaula vale tres veces el material. Una captura sustituye a la baja.

La meta inicial es de 300 créditos en tres expediciones. Sube 100 por ciclo completado. Al tercer regreso se puede vender hasta intentar despegar. Si falta cuota, se cancela ese despegue y EmpezarPartida retira el poder temporal. Se conservan el saldo y las mejoras de utilidad a falta de decisión del equipo. El siguiente intento inicia el nuevo ciclo. Las muestras de prueba de la tienda siguen disponibles y permiten completar cuotas sin explorar, por lo que el equilibrio económico queda abierto.

## Evidencia local

- Saved/BioBio.log registró 13 enemigos, tres capturas, tres interrupciones mediante incremento simulado del contador de golpes, cuota y reinicio. La prueba invoca las funciones de juego y simula ventas. No recorre la caja con un cliente.
- Saved/BioTension.log registró carga máxima al final de diez segundos y un único disparo. Terminaron las pruebas de Archer, picada, combate, interfaz y Filo. Saved/PerfViaje.log registró ida y regreso a Puerto Madera. Las imágenes de Saved/Vistas y Saved/FotosViaje provienen de Unreal.
- Saved/Perfil1080.csv contiene la prueba sin capturas a 1920 × 1080, editor en modo juego, renderizado fuera de pantalla y límite de 120 FPS. Entre los cuadros 595 y 1003 del dojo, 408 muestras promediaron 8,33 ms. La media equivale a 120 FPS y el promedio de los cinco cuadros más lentos a 90,9 FPS. El primer ensayo con capturas tuvo cuatro esperas de unos 200 ms. Esta medición no garantiza el rendimiento de una expedición.
- Saved/ShippingBio.log registra empaquetado correcto, cero errores y 15 avisos de cocción de textos. Se conservó el mapa compartido. El empaquetador avisó de Portada.uasset ausente del manifiesto. La portada que lee el menú es Portada.png y se comprobó en el pak. El índice contiene las ocho pistas, Siro, Filo, Distrito, Nave, Minas, el banco Pulido y el único asset presente en Datos, DA_Katana_Filo. El ejecutable terminó una prueba breve con código 0. Mantener completa la carpeta Saved/EntregaBio/Windows.

## Pruebas en partida

1. Con Archer en el dojo mantener disparo diez segundos. Soltar una vez. Repetir cancelando con daga, esquiva o habilidad. Verificar que no se rearme hasta pulsar de nuevo.
2. Con Filo alternar carrera y sprint, frenar, girar y atacar. Revisar apoyos y ocultación de la barra al perder de vista al enemigo. Desactivar números de daño en opciones.
3. Aceptar contrato en la tienda, fijar Veta-9 y pulsar DESPEGAR. Comparar la música de nave, viaje y mina. Confirmar que los destinos cerrados estén desactivados.
4. Capturar manteniendo E y repetir recibiendo un golpe. Llevar la jaula a la nave, madurarla y venderla. Verificar que comprar una mejora no disminuya las ventas acumuladas.
5. Cerrar y volver a abrir. Comprobar saldo, mejoras, personaje y cuota. En un ciclo fallido verificar el aviso antes del tercer viaje y el reinicio al intentar salir otra vez.
