# Cocina cooperativa de Puerto Madera

En patrulla en red, recoge los ingredientes en Veta-9 y descárgalos con **E** en la rampa. En Puerto Madera busca la entrada abierta de **COCINA** al lado del tablón. La mesa, la estufa y la licuadora comparten una encimera. Pueden turnarse en cualquier paso.

| Fauna | Ingrediente | Batida automática | Comida manual | Acción en la estufa |
| --- | --- | --- | --- | --- |
| Polilla | Hongo brillante | Brillo azul · 85 cr | Crema de polilla · 145 cr | Remover |
| Acechador | Huevo de bicho | Malteada solar · 155 cr | Tortilla acechador · 225 cr | Voltear |
| Fundidor | Brasa de fundidor | Sol de brasa · 125 cr | Asado fundidor · 185 cr | Sellar |

Las criaturas normales dejan un ingrediente al morir en la patrulla de red. También hay muestras sueltas en la mina. Cada receta consume una unidad. Los pedidos de los clientes aparecen en el HUD y se atiende uno a la vez. No hay una fila física de clientes.

- **Y** en la mesa o licuadora cambia de pedido antes de gastar ingredientes.
- **Batidas**. Pulsa **E** en Licuar. La máquina tarda tres segundos.
- **Platos**. Pulsa **E** en Preparar y después **E** en la estufa para encender. Tras tres segundos, pulsa **E** para la acción indicada. Al terminar la segunda cocción, pulsa **E** para emplatar. Puedes esperar a tu compañero sin perder el plato.
- **Ventas**. Pulsa **E** para servir el pedido listo. Con **Y** puedes vender tu carga restante sin cocinar. Sin pedido listo, **E** también vende esa carga.

Cada jugador recupera el valor de sus ingredientes y se reparte el margen a partes iguales con el compañero presente. Si ambos tienen el mismo ingrediente se usa primero el del preparador. La cuota mantiene sus aportaciones manuales.

Las ranuras de patrulla conservan el pedido. Una cocción interrumpida vuelve al paso manual anterior. El formato VETA3 lee VETA1 y VETA2. Los pedidos antiguos de Eclipse doble ya preparados se pueden terminar.

## Prueba de red

Usar dos procesos de desarrollo con perfiles nuevos separados y -RedQA -CocinaQA -Pacifico -UserDir=... para automatizar la descarga de seis muestras, el traslado, la preparación por turnos y los cobros repetidos. Añadir -GuardarQA -RanuraVeta=1 para probar persistencia. Se esperan los dos barridos centrales ACCESO_QA libres, seis pedidos servidos, 920 créditos totales y stock cero.

## Modelo

El script Docs/Fogon.py se ejecuta en Blender 5.3 en segundo plano con la carpeta de destino como último argumento. Genera Fogon.blend y SM_Fogon.fbx en centímetros. Importar el FBX como malla estática combinada en /Game/Cocina sin materiales ni colisión automática. El juego usa los nombres de ranura para aplicar los acabados de la nave.
