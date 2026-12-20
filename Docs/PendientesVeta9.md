# VETA-9 · Lista de trabajo y memoria del proyecto

Actualizada el 20 de diciembre de 2026. Consolidación de la revisión del 17, los documentos de juego y las pruebas de Jean. Una casilla abierta puede ser una comprobación pendiente de algo ya implementado. Reproducir antes de cambiar. Conservar el avance en este archivo e indicar la prueba que permite repetir cada hallazgo.

## Verificado

- [x] Selector animado, anclajes del arco y la katana, retratos, HUD y cambio de idioma. Prueba local con anfitrión e invitado y composición simulada de cuatro modelos (ecfaf5a).
- [x] Cifras de daño y pérdida de vida separadas con dos blancos. PruebaTempestad pasó 25 casos, incluidos daño y cobertura de la polilla (429eb49).

## Orden de trabajo para Veta-9

1. [x] Cuatro impactos en la gruta con la cámara del personaje. Ejecutar -SinMenu -FotosViaje -GrupoGrutaQA con -UserDir aislado. Comparar GRUTA_GOLPES=4 con FotosViaje/ImpactosGruta.png. En otra prueba revisar ocultación con muros completos.
2. [x] Vagoneta. Controles, recorrido, descarga y salida del pasajero en cooperativo local. Ver [Carretilla](Carretilla.md).
   - [x] PruebaCarro recuperó y descargó 6/6. Con -SinMenu -ValidarVeta -PruebaMango a 60 Hz, E sentó y bajó al jugador, agarró y soltó el mango. Un toque lateral mantuvo la guía. Velocidad 630 cm/s en riel y 210 fuera.
   - [x] Añadir -BordeQA al comando anterior con perfil aislado. En un andén de prueba con un lado sin colisión de personaje, BAJADA_QA pasó de seguro=0 a seguro=1. La salida usa la colisión de la cápsula para elegir el suelo.
   - [x] -SinMenu -ValidarVeta -PruebaAgujas a 60 Hz. Curva y marcha atrás, 15/15 palancas, desenganche y reenganche. El vagón termina en X=14660,8 con el riel de la gruta hasta X=14670 en RedVeta.inl. La ayuda distingue el final de vía del bloqueo físico en español e inglés.
   - [x] -PruebaAgujas -RegresoVagon bajo -ValidarVeta. VUELTA_VAGON rampa=1 carga=1 guiado=1. Capturas Fondo y LlegadaNave. En -PruebaCarro se descargaron seis piezas distintas, la segunda descarga transfirió cero y el intento de guardar dos veces la misma pieza se rechazó en el vagón y en el casillero.
   - [x] Dos procesos en el mismo PC con perfiles separados, -RedVeta -RedQA -RedCarroQA -GolpePasajeroQA. El servidor simula un hueco un fotograma y aplica un golpe de 12. Archer sigue sentado con 88. Segundo golpe de 12 en suelo firme, sale con 76 y coincide la posición en ambas instancias. PruebaRespuesta 9/9. Queda la prueba remota con Fred.
3. [x] Recorridos por el centro de los cinco anillos en ambos sentidos. -SinMenu -ValidarVeta -RecorridoVeta -CompletarAnillos con paso fijo de 60 Hz y perfil aislado DX11. ANILLO_QA completos=5 fallos=0. La prueba espera cada regreso y apunta a las plataformas de mantenimiento de cada vano en vez de apuntar al vacío. El traslado solo ocurre al inicio de cada zona. No equivale a probar cada borde lateral.
   - [x] -ValidarVeta -RecorridoVeta -SoloSalas completó ida y vuelta en las zonas 4, 5 y 6. Sin ATASCO en esas tres salas ni en los tramos de los cinco anillos. -ProbarGalerias verificó 481 puntos del pozo y 1498 de galerías sin fallos.
   - [x] -ValidarVeta -PruebaRescate en perfil aislado ocupa los dos destinos y sitúa una mina en la primera alternativa del fondo. RESCATE_QA dio ok=1 en ambos lados, con 75 y 50 de vida restante. El bloque gris solo existe en esa prueba. Antes del ajuste se reprodujo una explosión que sumó 24 de daño a la caída.
4. [x] Ascensor y taladro con dos procesos locales y perfiles aislados según Docs/RedVeta.md. En -RedCargaQA, Archer activó la subida y el taladro, Filo el descenso. Los dos llegaron a 3620, volvieron a 0 y entraron a la Sima tras la fractura. Se automatizan traslados entre puntos. Queda probar por internet y caminar el puente juntos. El plazo de cierre del anfitrión de prueba se cuenta desde que se une el invitado.
   - [x] -SinMenu -ValidarVeta -SondeoTardio simula un primer estado final del sondeo. Había 19 prismas y cero luces con el hueco abierto. Ahora no quedan prismas, hay 30 luces y al reiniciar vuelven los 19 prismas y la colisión. No sustituye una reconexión real.
   - [x] Ascensor individual. -SinMenu -ValidarVeta -PruebaMuelles a 60 Hz en DX11, perfil aislado, repetir con -MuellesEN y puerto MCP propio. MUELLE_QA fallos=0 en ambos idiomas. Traslado a cada andén, llamada, rechazo de pulsación repetida, entrada a pie y viaje al nivel vecino. Destino y segundos visibles al esperar y viajar. Capturas Llamada1 y Cabina1.
5. [ ] Revisar apariciones en distintas semillas, rutas a cofres, minas y llaves, navegación de enemigos y ubicación de Iria. Probar modo pacífico y escalado con dos jugadores.
6. [ ] Probar encuentros de la gruta, acceso y regreso de la Sima, Nahra, botín y extracción. Revisar ataques que atraviesen paredes, alcance y defensa. Ver [Expedición](ExpedicionVeta9.md) y [Sima](Sima.md).
7. [ ] Cooperativo. Revisar efectos y animaciones del compañero, cambio de zona, interacción simultánea con mercancía, desconexión y reingreso, créditos individuales, aportes a cuota y ventas sin duplicar. Ver [Red](RedVeta.md).
8. [ ] Jugar un contrato de ida y vuelta con Filo y Archer. Probar guardado durante compra, restauración de vitrinas, cobro y persistencia del equipo. Revisar precios y dificultad con resultados de expedición. Ver [Revisión](Revision17.md).
9. [ ] Traducir «Señal perdida» y «Radio junto a la rampa» visibles en Cabina1 con -MuellesEN. Acabar textos inglés/español en eventos de inventario, tienda y paneles. Revisar textos integrados en imágenes, mando, escalas de UI y legibilidad a 720p.
10. [ ] Revisar pasos por material, mezcla de la cabina y menú, impactos y repeticiones de ambiente. Comprobar iluminación con y sin linterna. Medir FPS medios y 1 % bajo a 1080p en combate con los tres perfiles.
11. [ ] Revisar los remates de tubos que penetran la roca en los anillos altos, cuerpos de mineros, barandas y uniones del riel fuera de la ruta central. Revisar arte pendiente por zona, animaciones, enemigos, materiales y efectos frente a las referencias de Blender. Validar geometría visible, pivotes, colisiones y presupuesto de texturas.

## Requiere una prueba o decisión adicional

- La red actual admite dos jugadores. Validar por internet en dos PC con Fred cuando esté disponible. Antes de extenderla a cuatro, revisar asignación de personajes, carteras, guardados y escalado. La composición del selector por sí sola no verifica esto.
- Revisar el alcance de campaña, contratos, tienda, mejoras, trampas y progresión permanente en red según Docs/RedVeta.md. Evitar mezclar perfiles reales con pruebas experimentales.
- Conservar la prioridad de terminar Veta-9 antes de otro planeta. Si falta alguna fuente artística citada en la revisión antigua, comprobar el catálogo vigente y continuar con otra tarea.
