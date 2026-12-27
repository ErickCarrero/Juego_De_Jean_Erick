# Cocina de Puerto Madera

## Clientes y propinas

En individual, pulsa **E** en la puerta principal para abrir la tienda. Al cerrar, termina los pedidos de quienes ya entraron. En patrulla la tienda abre al atracar y empiezan a llegar clientes cuando alguien entra. Cada cliente lleva el nombre de su pedido sobre la cabeza. La fila de cocina admite tres personas junto a Ventas, separadas de la fila de compradores de mercancía.

El primer pedido aparece al entrar el cliente. Puedes empezar a prepararlo mientras camina. Para cobrar hay que esperar a que llegue a Ventas. El tiempo de sus compañeros en la fila no reduce sus propinas. El HUD muestra la propina actual y los segundos hasta la próxima reducción.

| Tiempo al frente | Propina sobre el precio |
| --- | ---: |
| Menos de 45 segundos | 20 % |
| Desde 45 hasta antes de 75 segundos | 10 % |
| Desde 75 hasta antes de 120 segundos | 5 % |
| Desde 120 segundos | 0 % |

Las propinas se redondean al crédito más cercano. Si pasan 120 segundos y nadie empezó su plato, el cliente se marcha y pasa el siguiente. Un pedido que ya está en la cocina se conserva aunque se agote la propina. En individual la propina cuenta para la cuota. En patrulla se reparte entre los dos jugadores presentes y se alterna el crédito sobrante por número de pedido.

## Ciclos y rondas

La cuota sube en cada ciclo: 300, 500, 750, 1050… (`CocinaJE::MetaDeCiclo`). Vale igual para el juego individual y la patrulla. En patrulla, el aporte que completa la meta cierra el ciclo y pone en marcha el siguiente. El archivo VETA4 no cambia: el ciclo se deduce de la meta guardada.

Cada ciclo trae otra ronda de pedidos (`CocinaJE::Rondas`, cuatro en total). Todas pasan una vez por cada plato, así que con dos hongos, dos huevos y dos brasas se cubre una ronda entera.

## Individual

La entrada está a la derecha del tablón de Contratos. Usa las mismas estaciones, recetas y precios de la patrulla. Hay hongos brillantes, huevos de bicho y brasas de fundidor en Veta-9. Trae el ingrediente en la mano o déjalo en el casillero de la nave. Se usa primero el de la mano si coincide. La cocina no retira mercancía de las jaulas ni de los expositores.

Con las manos libres pulsa **E** en Ventas para servir. Recibes el precio completo y la venta cuenta para la cuota. Si llevas otro objeto en la mano se conserva su interacción normal de venta. El pedido se guarda con el inventario. Al volver a entrar, un temporizador interrumpido reinicia su etapa sin consumir otra unidad.

Para probar con un perfil vacío y aislado, ejecutar en desarrollo con -SinMenu -CocinaSoloQA -UserDir=... . Añadir -dpcvars=je.CuotaInicial=100000 para que la ronda no cambie a mitad de la prueba. Se esperan seis pedidos por 920 créditos más 184 en propinas rápidas y el casillero vacío. Usar -PropinasQA para simular las cuatro franjas de espera. Añadir -PararFogon para interrumpir el primer plato caliente. Reabrir el mismo perfil de prueba sin ese último parámetro para reanudarlo con cuatro ingredientes restantes.

## Patrulla

En patrulla en red, recoge los ingredientes en Veta-9 y descárgalos con **E** en la rampa. En Puerto Madera busca la entrada abierta de **COCINA** al lado del tablón. La mesa, la estufa y la licuadora comparten una encimera. Pueden turnarse en cualquier paso.

| Fauna | Ingrediente | Batida automática | Comida manual | Acción en la estufa |
| --- | --- | --- | --- | --- |
| Polilla | Hongo brillante | Brillo azul · 85 cr | Crema de polilla · 145 cr | Remover |
| Acechador | Huevo de bicho | Malteada solar · 155 cr | Tortilla acechador · 225 cr | Voltear |
| Fundidor | Brasa de fundidor | Sol de brasa · 125 cr | Asado fundidor · 185 cr | Sellar |

Las criaturas normales dejan su ingrediente al morir. En individual, la Polilla y el Fundidor dejan cristal o chatarra cuando el encargo activo del tablón pide ese material. También hay muestras sueltas en la mina. Cada receta consume una unidad. Los pedidos de los clientes aparecen en el HUD y se atiende uno a la vez. El primer cliente tiene prioridad hasta que se atienda o se pase su pedido.

- **Y** en la mesa o licuadora despide al primer cliente sin cobrar y da paso al siguiente antes de gastar ingredientes.
- **Batidas**. Pulsa **E** en Licuar. La máquina tarda tres segundos.
- **Platos**. Pulsa **E** en Preparar y después **E** en la estufa para encender. Tras tres segundos, pulsa **E** para la acción indicada. Al terminar la segunda cocción, pulsa **E** para emplatar. Puedes esperar a tu compañero sin perder el plato.
- **Ventas**. Pulsa **E** para servir el pedido listo. Sin pedido listo, **E** vende tu carga pero aparta los ingredientes de la cocina. Con **Y** (o cruceta derecha) los vendes también, crudos.

Cada jugador recupera el valor de sus ingredientes y se reparte el margen a partes iguales con el compañero presente. Si ambos tienen el mismo ingrediente se usa primero el del preparador. La cuota mantiene sus aportaciones manuales.

Las ranuras de patrulla conservan el pedido. Una cocción interrumpida vuelve al paso manual anterior. El formato VETA5 conserva los tiempos de la fila y los aspectos comprados, y permite cargar las cuatro versiones anteriores. Los pedidos antiguos de Eclipse doble ya preparados se pueden terminar.

## Prueba de red

Usar dos procesos de desarrollo con perfiles nuevos separados y -RedQA -CocinaQA -Pacifico -UserDir=... para automatizar la descarga de seis muestras, el traslado, la preparación por turnos y los cobros repetidos. Añadir -GuardarQA -RanuraVeta=1 para probar persistencia. Se esperan los dos barridos centrales ACCESO_QA libres, seis pedidos servidos, 1104 créditos totales con propina máxima y stock cero.

## Modelo

El script Docs/Fogon.py se ejecuta en Blender 5.3 en segundo plano con la carpeta de destino como último argumento. Genera Fogon.blend y SM_Fogon.fbx en centímetros. Importar el FBX como malla estática combinada en /Game/Cocina sin materiales ni colisión automática. El juego usa los nombres de ranura para aplicar los acabados de la nave.
