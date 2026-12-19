# Patrulla de Veta-9 · cooperativo nativo experimental

Cada PC ejecuta Unreal 5.9 con una cámara propia. El equipo anfitrión también simula la partida y acepta un invitado. Los jugadores entran directamente en la colonia, sin abrir la tienda ni compartir pantalla. La prueba está centrada en explorar y combatir en pareja.

## Antes de entrar

- Ambos necesitan la misma revisión de main, los archivos de Git LFS, Unreal Engine 5.9, herramientas C++ del proyecto y Node.js 22 o posterior. Con el juego y el editor cerrados, sincronizad con `git pull --ff-only origin main` y `git lfs pull`. Si el motor está en otra ruta, define UE59 con la carpeta UE_5.9.
- En la misma LAN usad la dirección privada de la PC anfitriona. Desde casas distintas, conectad primero ambas PC a una VPN privada que permita comunicación entre pares, por ejemplo [Tailscale](https://tailscale.com/docs/features/sharing). Usad la dirección del adaptador compartido. No hay búsqueda de salas ni relay incluido.
- La partida utiliza UDP 7777 en la interfaz elegida. Limitad el acceso a la red de confianza. No se necesita exponer el puerto del router a internet. El código es de una sola sesión y puede aparecer en el registro local de Unreal. No publiquéis los registros sin borrar los datos de conexión.

## Entrar

1. Los dos abren **JugarOnline.cmd** en la raíz. El lanzador verifica la compilación. La primera vez puede tardar.
2. El anfitrión pulsa **1**, selecciona el número del adaptador de red y espera a que aparezca Filo en la mina.
3. Envía por privado al compañero la línea completa que contiene la dirección y la clave separadas por una barra.
4. El invitado pulsa **2** y pega la línea. Aparecerá como Archer. En el HUD se ve la vida y distancia del compañero.
5. Los dos usan sus controles normales de movimiento y combate. Filo usa **T** cerca del vagón y **W/S** para empujar. Archer se acerca al costado y pulsa **Z** para sentarse o bajar. Si falla el asiento, detened el vagón y comprobad que queda espacio alrededor.
6. Las llaves que sueltan los enemigos se recogen al acercarse. Cada jugador lleva las suyas y pierde las que conserva al morir. Mira los tres contadores bajo tu nivel. Para abrir un cofre, acércate a pie con una llave del mismo grado y pulsa **E**. El servidor consume una llave de quien abre y sortea una reliquia temporal para cada jugador vivo con una recompensa disponible. Los cofres abiertos quedan abiertos para el equipo. Las reliquias y llaves de patrulla no se transfieren al arsenal de campaña ni se recuperan al desconectarse.
7. Pulsa **E** cerca de una muestra del terreno para recogerla, **G** para soltarla y **T** junto al vagón para guardarla. Con las manos libres, **G** retira la última muestra. La capacidad es de seis. Suelta el manillar antes de manipular la carga.
8. Cerca del pie de la rampa pulsa **X** para poner a salvo lo que llevas en la mano. Si el vagón está junto a ti en la zona de la rampa, también se descarga. Ambos ven en el HUD el número de muestras extraídas y su valor estimado. Son totales de la patrulla actual. La extracción conserva la mercancía hasta que su dueño decida venderla.
9. Para subir juntos, entren en el centro de la plataforma antes de pulsar **E**. Cualquiera puede llamar al ascensor desde el desembarco si está en el otro piso. En operaciones, **E** en la consola inicia un único ciclo del taladro de 60 segundos.
10. Salir como anfitrión termina la sesión. En caso de desconexión, cierra la ventana del invitado y vuelve a entrar con el mismo código si el anfitrión sigue en la partida.

## Nave compartida (PRUEBA)

JugarOnline.cmd añade `-RedNave`: los dos aparecen en órbita, dentro de la nave, y caminan juntos por ella. Sin esa bandera la patrulla empieza en la colonia como antes.

- **E** en la consola central despega. En órbita el destino es Veta-9; posada en Veta-9, el destino es la órbita. El vuelo dura unos 4 s con fundido a negro.
- **Regla:** la nave no despega si algún jugador vivo está fuera. Un jugador muerto no bloquea el despegue. Al llegar a la órbita, vuelve a bordo con el resto. Con un solo jugador conectado tampoco despega, salvo con `-RedNaveSolo`.
- Con la nave en Veta-9, **E** en la escotilla baja a la mina y **E** junto a la rampa de la colonia sube a bordo. En órbita la escotilla está sellada y se reaparece dentro de la nave.
- El anfitrión decide la posición de los jugadores y el estado del vuelo. Cada PC arma su propia copia de la nave en el mismo lugar. La tienda, la terminal y las mejoras no están activas en este modo.
- Prueba local: dos procesos con `-RedVeta -RedNave -RedNaveQA -UserDir=<carpeta>` (sin `-RedQA`). El anfitrión debe registrar `RED_NAVE_PASO` con dos bloqueos (`archer_fuera_bloqueo`, `archer_en_mina_bloqueo`), dos despegues y `RED_NAVE_FIN`. Las fotos quedan en `Saved/NaveRed_*.png` de cada carpeta.

## Créditos individuales y cuota común

Cada puesto de la patrulla empieza con 0 cr. La cuota inicial del equipo es de 300 cr por defecto, configurable con `je.CuotaInicial`. La bodega cuenta para ambos. El dinero de una venta se acredita únicamente al dueño de la mercancía.

- En la rampa, **Y** vende todas tus muestras extraídas. Si una muestra se extrae a mano, pertenece a quien la lleva. En el vagón cuenta quién la guardó por última vez, aunque el compañero descargue el vagón.
- Junto a la rampa, **U** aporta hasta 10 cr, **I** hasta 50 cr y **O** intenta cubrir lo que falta. El servidor limita cada aporte al saldo del jugador y al importe pendiente. No hay aportes automáticos ni devoluciones.
- El HUD indica tus créditos, tu aporte acumulado y el total de la cuota. Cumplirla marca el objetivo y cierra los aportes. La patrulla puede seguir explorando.
- Las cuentas pertenecen a las plazas de Filo y Archer durante esa sesión. Si se reconecta el invitado, recupera la cuenta de Archer. Cerrar la partida del anfitrión borra las cuentas, la bodega y la cuota de patrulla. Nada de esto altera la campaña individual.

## Alcance

El servidor controla enemigos, impactos, vida y reaparición. La partida usa replicación de movimiento y llamadas remotas para las acciones de Archer. La representación de algunos efectos y animaciones del compañero aún es parcial. Los contadores individuales de progresión son provisionales.

El recorrido completo de campaña, contratos, tienda, inventario permanente compartido, trampas y equipo permanente quedan fuera de esta prueba. No probéis una partida de progreso en este modo. Para el juego habitual abrid el proyecto normalmente. Para la opción de transmisión del segundo mando está [JugarRemoto.cmd](Enlace.md).

## Prueba local automatizada

Usar dos procesos de desarrollo con los argumentos normales de patrulla, servidor limitado a loopback y directorios de prueba separados. En ambos procesos añadir `-RedQA -RedCargaQA -UserDir=<carpeta_de_prueba>`. No usar un perfil habitual. La prueba carga un cristal de 70 cr, lo retira y lo vuelve a cargar. Comprueba la bodega, lleva a los dos personajes a la plataforma, hace que Archer accione el ascensor y el taladro y que Filo ponga en marcha el descenso. Una vez roto el mineral, coloca a los personajes dentro del pozo. Un golpe de prueba contra Nahra verifica la aparición del botín. Los traslados entre puntos de prueba son automáticos y no verifican la ruta a pie.

Buscar en ambos registros `CARGA_QA` con la plataforma a 3620 y después a 0, las dos posiciones en la Sima, `SIMARED aranas=7 matriarcas=1` y dos muestras al morir la jefa. El anfitrión debe registrar una única línea `PATRULLA_BODEGA unidades=1 valor=70`. Los totales de bodega se leen del actor de Filo en las dos instancias.

## Referencia técnica

[Redes en Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) · [Argumentos de inicio](https://dev.epicgames.com/documentation/en-us/unreal-engine/command-line-arguments-in-unreal-engine) · [RPC](https://dev.epicgames.com/documentation/en-us/unreal-engine/remote-procedure-calls-in-unreal-engine).
