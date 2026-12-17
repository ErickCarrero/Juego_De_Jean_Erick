# Continuidad de la tienda de Puerto Madera

Revisión sobre 1a30e4b. La nota de Fred partía de d6c4a76. La rama principal ya incluía carretilla, puertas móviles, jefes, trampas, cofres y equipo de Filo. Esta revisión se concentra en el circuito de entrega y cobro.

## Guardado local

La clave MercanciaV1 de la sección de economía de GameUserSettings.ini conserva casillero en orden, jaulas con tiempo y valor, exhibidores y mercancía suelta dentro de la tienda o en la zona inmediata de la nave. En Puerto también conserva lo que se lleva en la mano. Al reiniciar, una compra pendiente de cobro vuelve a un exhibidor disponible o al suelo si están ocupados. La operación de caja retira la muestra antes de guardar el ingreso.

Se comprueban cambios cada tres segundos y se guarda al cerrar el mundo. Un cierre forzado puede perder los últimos cambios. La carretilla y las muestras en la mina quedan fuera del guardado. Descarga en el casillero antes de salir. El inventario anterior a esta versión no se puede reconstruir si nunca se guardó.

Las muestras de demostración de la tienda requieren -PruebaMuestras o -FotosDistrito. Las jaulas muestran versiones estáticas de las criaturas actuales con bandas de identificación. Se conserva la colisión de la muestra.

## Reproducción en Unreal

En modo -game -dx11, usar un mismo -UserDir de pruebas separado para estos procesos, uno por vez.

1. -PruebaMercado acepta dos hongos para Glorp, entrega uno por 35 cr y deja otra oferta de Vexi en el tablero. Un comprador recoge un cristal y llega a caja. Tras cobrar 88 cr, MERCADO_VENTA debe mostrar saldo 623 y ventas 123.
2. -PruebaMercado -RecargarMercado verifica con MERCADO_RECARGA ok=1 que persisten la entrega 1/2, el bono de 80 cr, la oferta pendiente, el casillero, la jaula y la mercancía. Entrega el segundo hongo.
3. -PruebaMercado -RecargarMercado -FinContrato comprueba en un tercer proceso que se cobró una vez el bono, que el contrato completado desapareció y que la segunda oferta sigue disponible. CONTRATO_FIN ok=1 requiere saldo 738 y ventas 238.
4. -PruebaMercado -PrimerEncargo comprueba que el objetivo guía al jugador desde la apertura hasta la oferta. El primer visitante recorre la tienda y registra el encargo. Buscar PRIMER_ENCARGO ok=1 y FotosViaje/ContratoQA.png.
5. -PruebaMercado -VerJaulas produce FotosViaje/JaulasQA.png.
6. -PruebaBio comprueba captura e interrupción simulada, cuota y reinicio. -PruebaCarro comprueba recuperación y descarga de seis unidades.

## Contratos

Las tres hojas se guardan en EncargoV1_0 a EncargoV1_2 con su posición, cliente, muestra, cantidad, entregas, bono y estado activo. Con el tablero vacío y sin otros visitantes, el primer cliente trae un encargo si se permiten encargos. Las siguientes visitas mantienen la probabilidad configurada.

Queda por probar manualmente una expedición completa con contrato, salida durante una compra pendiente, audio por superficies, mando y rendimiento sostenido. Siguen pendientes las animaciones de personajes, los modelos y acciones del paquete Bioprospectores-34.zip ausente de esta copia, el selector 3D y el ajuste de dificultad y precios.
