# Continuidad de la tienda de Puerto Madera

Revisión sobre 1a30e4b. La nota de Fred partía de d6c4a76. La rama principal ya incluía carretilla, puertas móviles, jefes, trampas, cofres y equipo de Filo. Esta revisión se concentra en el circuito de entrega y cobro.

## Guardado local

La clave MercanciaV1 de la sección de economía de GameUserSettings.ini conserva casillero en orden, jaulas con tiempo y valor, exhibidores y mercancía suelta dentro de la tienda o en la zona inmediata de la nave. En Puerto también conserva lo que se lleva en la mano. Al reiniciar, una compra pendiente de cobro vuelve a un exhibidor disponible o al suelo si están ocupados. La operación de caja retira la muestra antes de guardar el ingreso.

Se comprueban cambios cada tres segundos y se guarda al cerrar el mundo. Un cierre forzado puede perder los últimos cambios. La carretilla y las muestras en la mina quedan fuera del guardado. Descarga en el casillero antes de salir. El inventario anterior a esta versión no se puede reconstruir si nunca se guardó.

Las muestras de demostración de la tienda requieren -PruebaMuestras o -FotosDistrito. Las jaulas muestran versiones estáticas de las criaturas actuales con bandas de identificación. Se conserva la colisión de la muestra.

## Reproducción en Unreal

En modo -game -dx11, usar un mismo -UserDir de pruebas separado para estos procesos, uno por vez.

1. -PruebaMercado prepara mercancía, espera al cliente en la fila y ejecuta el cobro. Buscar MERCADO_VENTA con saldo 588 y ventas 88.
2. -PruebaMercado -RecargarMercado lee el perfil en un segundo arranque. MERCADO_RECARGA ok=1 comprueba dinero, cuota, viaje, casillero, exhibidores, jaula y objeto en mano.
3. -PruebaMercado -VerJaulas produce FotosViaje/JaulasQA.png.
4. -PruebaBio comprueba captura e interrupción simulada, cuota y reinicio. -PruebaCarro comprueba recuperación y descarga de seis unidades.

Queda por probar manualmente una expedición completa con contrato, salida durante una compra pendiente, audio por superficies, mando y rendimiento sostenido. Siguen pendientes las animaciones de personajes, los modelos y acciones del paquete Bioprospectores-34.zip ausente de esta copia, el selector 3D y el ajuste de dificultad y precios.
