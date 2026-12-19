# Transporte en Veta-9 y entrada de Forja

El vagón azul aparece sobre el apartadero del cabrestante en cada expedición. Sustituye a la carretilla y se puede empujar fuera de los rieles por el suelo transitable. Tiene espacio para seis muestras. Pulsa E detrás del manillar para agarrar o soltar el vagón. Para sentarte, salta encima y pulsa E. Pulsa E otra vez para bajar.

El vagón se guía al tomarlo alineado sobre la vía. W avanza y S retrocede. En el riel el límite pasa de 210 a 630 cm/s. Para salir, suelta W y S y mantén A o D medio segundo. Para enganchar de nuevo, avanzar en línea con la vía. Al alcanzar un tope, el HUD indica el sentido de salida. E acciona la palanca cercana si la aguja está libre. Ver [guía del ferrocarril](../Arte/Minas/Ferrocarril/LEEME.md).

## Prueba local

1. En la tienda, intenta atravesar ambos mostradores, los expositores, las cajas y el tablón. Cierra y abre la tienda. Las hojas metálicas deben cerrar el paso y deslizarse con la colisión.
2. Viaja a Veta-9. Pulsa E detrás del mango. Prueba sprint, salto, ataque y habilidades. Solo debes poder caminar y orientar el carro. Pulsa E para recuperar las acciones.
3. Recoge una muestra, acércate al carro y pulsa E para depositarla. Fuera de la rampa puedes retirar la última con E si no hay otra muestra cercana.
4. Acerca el carro cargado a un monstruo fuera de la zona segura de la rampa. Dispone de 2,5 segundos para robar una muestra. Suelta el carro y golpéalo durante el intento o dentro de los 8 segundos de huida para recuperarla.
5. Empuja hasta la rampa y pulsa E sin soltar el manillar. Comprueba el casillero. Si faltan espacios, el resto queda en el carro. El terminal pide repetir el despegue en 6 segundos para abandonar esa carga.

## Prueba automatizada

Usa un perfil de prueba y los argumentos `-SinMenu -PruebaCarro -usefixedtimestep -fps=60`. La prueba genera cinco capturas en `Saved/FotosViaje` y se cierra. En Development, busca CARRO y CARRO_FIN en el registro. La prueba simula las entradas durante la marcha y llama directamente a las funciones de agarre, daño y descarga. No cubre la navegación completa de vuelta ni el terminal.
