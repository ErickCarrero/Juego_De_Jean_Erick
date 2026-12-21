# Cocina de Puerto Madera

En patrulla en red, descarga muestras de Veta-9 con **E** en la rampa. Viajen a Puerto Madera. Las mesas flanquean el pasillo del mostrador de Ventas.

| Pedido | Ingredientes | Venta | Ganancia sobre venta directa |
| --- | --- | ---: | ---: |
| Brillo azul | Hongo brillante | 85 | 50 |
| Malteada solar | Huevo de bicho | 155 | 60 |
| Eclipse doble | Uno de cada tipo | 240 | 110 |

1. En **01 Preparar**, pulsa **Y** para cambiar el pedido compartido o **E** para reservar los ingredientes de la bodega. El indicador muestra las unidades disponibles y necesarias.
2. En **02 Licuar**, cualquiera puede pulsar **E**. El letrero cuenta tres segundos.
3. En **Ventas**, pulsa **E** para servir. Con **Y** puedes vender directamente toda tu carga restante. Sin pedido listo, **E** también vende esa carga.

Hay un pedido activo por patrulla. Al servir, cada jugador recupera el valor de sus ingredientes y se reparte el margen a partes iguales con el compañero presente. Si ambos tienen el mismo ingrediente se usa primero el del preparador. La cuota mantiene sus aportaciones manuales.

Las ranuras de patrulla conservan el pedido. Si se interrumpe el licuado, se retoma desde la mezcla preparada. La mercancía guardada antes de VETA2 mantiene su precio de venta directa, pero carece de identificación para recetas.

## Prueba de red

Con dos procesos de desarrollo, perfiles de prueba nuevos y separados y los parámetros -RedQA -CocinaQA -Pacifico -UserDir=... se colocan las muestras en las manos de ambos jugadores y se automatiza la descarga, el traslado y el servicio. Añadir -GuardarQA -RanuraVeta=1 para probar persistencia. Usar exclusivamente perfiles de prueba. El anfitrión prepara, el invitado licúa y ambos intentan servir con solicitudes repetidas. Los dos registros deben mostrar COCINA_QA turno=12 fase=0 servidos=3 saldo=180,300 stock=0. Al recargar se esperan los mismos saldos y pedidos servidos.
