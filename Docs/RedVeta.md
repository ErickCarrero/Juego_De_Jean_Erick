# Patrulla de Veta-9 · cooperativo nativo experimental

Cada PC ejecuta Unreal 5.9 con una cámara propia. El equipo anfitrión también simula la partida y acepta un invitado. Los jugadores empiezan en la colonia y pueden viajar juntos a Puerto Madera para vender la carga y volver a la misma mina.

## Primera salida

Puedes esperar a tu compañero en el punto de llegada. La protección es individual y termina al alejarte más de 1,2 m en horizontal, saltar más de 95 cm, usar una acción de combate, entrar en la nave, tomar carga, usar el vagón o abrir un cofre. Puedes girar la cámara o elegir munición con Q de Archer mientras esperas. Regresar a la rampa no reactiva la protección.

El reloj de dificultad avanza una vez por segundo mientras al menos uno esté vivo y activo en la mina. Cada 90 segundos sube el nivel de los enemigos. Un invitado que entra tarde comparte ese nivel. La espera en la rampa de un jugador no congela la expedición del otro.

Debajo de las llaves aparecen el retrato, el nombre de juego y la vida del compañero. Tu propia ficha conserva el nivel, la experiencia y la especialidad. Al recibir un golpe directo, un arco rojo marca brevemente la dirección del impacto aunque gires la cámara.

### Explorar sin enemigos

En Veta-9, el anfitrión puede alternar el modo pacífico con F6 fuera de menús. El invitado recibe el modo actual al entrar y los cambios posteriores. El HUD indica cuándo está activo. Las criaturas dejan de atacar, moverse y bloquear el paso. El reloj de la expedición sigue corriendo.

Para verificar en dos procesos locales con perfiles separados y servidor en loopback, usar `-RedVeta -RedQA -PazRedQA` sin otras pruebas. La prueba inicia en pacífico, vuelve a combate seis segundos después de la conexión y activa la paz cinco segundos más tarde. Comparar `PAZ_RED` y las capturas Paz3, Paz8 y Paz13 del invitado. Los dos procesos deben coincidir en el modo y mostrar 15 cofres. La prueba automática simula la orden de cambio en el anfitrión.

## Selección en red

Abre Pausa → Personajes para ver a la patrulla. El rol de la sesión permanece asignado. Puedes inspeccionar al otro personaje sin cambiar de cuenta. La vista admite hasta cuatro figuras y la partida nativa mantiene dos jugadores. Cerrar el menú devuelve el control sin pausar al otro jugador.

## Antes de entrar

- Ambos necesitan la misma revisión de main, los archivos de Git LFS, Unreal Engine 5.9, herramientas C++ del proyecto y Node.js 22 o posterior. Con el juego y el editor cerrados, sincronizad con `git pull --ff-only origin main` y `git lfs pull`. Si el motor está en otra ruta, define UE59 con la carpeta UE_5.9.
- En la misma LAN usad la dirección privada de la PC anfitriona. Desde casas distintas, conectad primero ambas PC a una VPN privada que permita comunicación entre pares, por ejemplo [Tailscale](https://tailscale.com/docs/features/sharing). Usad la dirección del adaptador compartido. No hay búsqueda de salas ni relay incluido.
- La partida utiliza UDP 7777 en la interfaz elegida. Limitad el acceso a la red de confianza. No se necesita exponer el puerto del router a internet. El código es de una sola sesión y puede aparecer en el registro local de Unreal. No publiquéis los registros sin borrar los datos de conexión.

## Entrar

1. Los dos abren **JugarOnline.cmd** en la raíz. El lanzador verifica la compilación. La primera vez puede tardar. Tras elegir el rol, escribe un nombre de hasta 16 letras, números, guiones o guiones bajos. Elige Filo, Archer, Vado o Giro; los dos pueden llevar el mismo. Enter usa el nombre del personaje. El nombre solo afecta a la ficha.
2. El anfitrión pulsa **1**, selecciona el adaptador de red, elige una ranura de equipo (Enter usa la 1) y espera a que aparezca su personaje en la mina.
3. Envía por privado al compañero la línea completa que contiene la dirección y la clave separadas por una barra.
4. El invitado pulsa **2** y pega la línea. Aparecerá con el personaje que eligió. Comprueba la ficha del compañero bajo las llaves.
5. Los dos usan sus controles normales de movimiento y combate. Filo usa **E** en el mango y **W/S** para empujar. Salta encima y pulsa **E** para sentarte. Pulsa **E** otra vez para bajar. Si falla el asiento, detened el vagón y comprobad que queda espacio alrededor.
6. Las llaves que sueltan los enemigos se recogen al acercarse. Cada jugador lleva las suyas y pierde las que conserva al morir. Mira los tres contadores bajo tu nivel. Para abrir un cofre, acércate a pie con una llave del mismo grado y pulsa **E**. El servidor consume una llave de quien abre y sortea una reliquia temporal para cada jugador vivo con una recompensa disponible. Los cofres abiertos quedan abiertos para el equipo. Las reliquias y llaves de patrulla no se transfieren al arsenal de campaña ni se recuperan al desconectarse.
7. Pulsa **E** cerca de una muestra del terreno para recogerla, **E** junto al vagón para guardarla y **E** en terreno libre para soltarla. Con las manos libres, **E** al costado retira la última muestra fuera del apartadero. G se conserva como atajo. La capacidad es de seis. Suelta el manillar antes de manipular la carga.
8. Cerca del pie de la rampa pulsa **E** para poner a salvo lo que llevas en la mano. Si el vagón está junto a ti en la zona de la rampa, también se descarga. Ambos ven en el HUD el número de muestras extraídas y su valor estimado. Son totales de la patrulla actual. La extracción conserva la mercancía hasta que su dueño decida venderla.
9. Para subir juntos, entren en el centro de la plataforma antes de pulsar **E**. Cualquiera puede llamar al ascensor desde el desembarco si está en el otro piso. En operaciones, **E** en la consola inicia un único ciclo del taladro de 60 segundos.
10. Salir como anfitrión termina la sesión. En caso de desconexión, cierra la ventana del invitado y vuelve a entrar con el mismo código si el anfitrión sigue en la partida.

## Ida y vuelta a Puerto Madera

1. Asegura la mercancía con **E** al pie de la rampa. Suelta el manillar o baja del vagón. Con las manos libres pulsa **E** en la rampa para subir. El compañero puede seguir explorando mientras esperas.
2. Cuando todos los jugadores conectados estén a bordo, cualquiera puede pulsar **E** junto al holograma central: se abre la consola con el destino elegido y **Enter** despega. Si falta alguien, la consola lo dice. Junto a la terminal de la pared, **E** abre las mejoras del equipo (Renovar local y Nave nueva), que cada uno paga con su saldo. Esc cierra. El trayecto dura tres segundos. La escotilla permanece bloqueada durante el viaje.
3. Usa **E** en la escotilla para entrar en la tienda. Busca el mostrador **VENTAS**. Cada jugador vende únicamente su parte de la bodega.
4. Vuelve a la nave por la puerta **A LA NAVE** con **E**. Reúnete con el compañero y activa el holograma con **E**. Al terminar el viaje, **E** en la escotilla devuelve a cada uno a la rampa de Veta-9. La visita al puerto no genera otra mina.

## Créditos individuales y cuota común

Cada puesto de la patrulla empieza con 0 cr. La cuota inicial del equipo es de 300 cr por defecto, configurable con `je.CuotaInicial`. La bodega cuenta para ambos. El dinero de una venta se acredita únicamente al dueño de la mercancía.

- En el mostrador VENTAS de Puerto Madera, **E** vende todas tus muestras extraídas. Si una muestra se extrae a mano, pertenece a quien la lleva. En el vagón cuenta quién la guardó por última vez, aunque el compañero descargue el vagón.
- En el mostrador de ventas o junto a la rampa, **U** aporta hasta 10 cr, **I** hasta 50 cr y **O** intenta cubrir lo que falta. El servidor limita cada aporte al saldo del jugador y al importe pendiente. No hay aportes automáticos ni devoluciones.
- El HUD separa los avisos de las tareas y muestra tus créditos, tu aporte y una barra de cuota común. Al cumplirla comienza el siguiente ciclo con aportes a cero. Cada jugador conserva el saldo de su cartera. [O] aporta el menor importe entre el saldo disponible y la deuda. [U] y [I] siguen funcionando aunque el HUD oculta importes duplicados. Si otra persona completa la cuota antes de que llegue tu pago, el servidor descarta tu solicitud y conserva tu saldo.
- Las cuentas pertenecen a las plazas de anfitrión e invitado, independientemente del personaje elegido. Todo invitado que entre ocupa la segunda plaza y puede gastar su saldo en la cuota. Usa una ranura distinta para otro compañero o elige **0** para una partida temporal. La campaña individual permanece separada.

## Guardado de patrulla

El anfitrión elige **1**, **2** o **3**. Para reanudar, la misma PC debe alojar otra vez con la misma ranura y compartir la nueva invitación. Cada extracción, venta y aporte guarda el saldo y el aporte por plaza, la meta de cuota y la cantidad y valor de las muestras ya extraídas por cada uno. Al cerrar una cuota se guarda la nueva meta con los aportes a cero. La mina se genera de nuevo y se reinician los enemigos, las llaves, las reliquias y las muestras en mano o en el vagón.

En la PC anfitriona, cada equipo alterna dos archivos en `Saved/Patrullas`. Para respaldar el progreso, copia ambos archivos del equipo con el juego cerrado. Si la última copia no se puede leer, se intenta recuperar la anterior. Si ninguna copia existente sirve, el HUD avisa y la patrulla sigue sin sobrescribir esos archivos. El invitado no guarda una segunda copia.

## Alcance

El servidor controla enemigos, impactos, vida y reaparición. La partida usa replicación de movimiento y llamadas remotas para las acciones de Archer. La representación de algunos efectos y animaciones del compañero aún es parcial. Los contadores individuales de progresión son provisionales.

El recorrido completo de campaña, contratos, clientes y vitrinas de la tienda, mejoras de la nave, inventario permanente compartido y equipo permanente quedan fuera de esta prueba. No probéis una partida de progreso en este modo. Para el juego habitual abrid el proyecto normalmente. Para la opción de transmisión del segundo mando está [JugarRemoto.cmd](Enlace.md).

## Prueba local automatizada

Usar dos procesos de desarrollo con los argumentos normales de patrulla, servidor limitado a loopback y directorios de prueba separados. En ambos procesos añadir `-RedQA -RedCargaQA -UserDir=<carpeta_de_prueba>`. No usar un perfil habitual. La prueba carga un cristal de 70 cr, lo retira y lo vuelve a cargar. Comprueba la bodega, lleva a los dos personajes a la plataforma, hace que Archer accione el ascensor y el taladro y que Filo ponga en marcha el descenso. Una vez roto el mineral, coloca a los personajes dentro del pozo. Un golpe de prueba contra Nahra verifica la aparición del botín. Los traslados entre puntos de prueba son automáticos y no verifican la ruta a pie.

Buscar en ambos registros `CARGA_QA` con la plataforma a 3620 y después a 0, las dos posiciones en la Sima, `SIMARED aranas=10 matriarcas=1` con los tres refuerzos del segundo jugador (siete de base, incluida Nahra) y dos muestras al morir la jefa. El anfitrión debe registrar una única línea `PATRULLA_BODEGA unidades=1 valor=70`. Los totales de bodega se leen del actor de Filo en las dos instancias.

Comprobar una sola línea `SONDEO fractura` por proceso y ambos jugadores bajo Z local -12000. Para comprobar la rotura con entrada tardía ejecutar aparte `-SinMenu -ValidarVeta -SondeoTardio` con perfil aislado. Simula la recepción del primer estado del taladro a 63 s, sin conexión real. Buscar dos líneas `TARDIO_QA` con ok=1. En Ingreso.png la corona debe haber desaparecido y en Restaurado.png debe volver tras preparar otra expedición.

Para probar persistencia, usa perfiles de prueba nuevos, añade `-Pacifico -GuardarQA -RedEconomiaQA` a la prueba de carga y `-RanuraVeta=3` solo en el servidor. La prueba de economía ahora comprueba que el anfitrión no pueda despegar solo y que el invitado no cobre en la mina. Ambos pasan por la escotilla, venden en el mostrador, pagan la cuota y regresan. Para acortar la prueba se colocan automáticamente junto a los puntos de interacción. Revisa las líneas `PUERTO_PASO`, los dos eventos `PUERTO_ATRAQUE` y la captura `Ventas.png`. Cierra los dos procesos y repite con los mismos directorios, sustituyendo `-RedCargaQA -RedEconomiaQA` por `-ReanudarQA`. Comprueba `REANUDAR_QA` en ambos registros. Estas pruebas escriben en `CuentasQA`, separado del guardado normal.

### Comprobar la salida y el combate

En dos procesos locales de desarrollo usa perfiles nuevos y añade `-RedQA -RedLlegadaQA -RedTempestadQA -PruebaArcher`. Espera a que cargue el anfitrión antes de conectar al invitado. Comprueba `LLEGADA_QA bloqueo=1` y `LLEGADA_QA vulnerable=1` en el servidor. Archer selecciona fuego antes de salir, avanza y activa el reloj. Filo ataca al segundo 4 de expedición y vuelve a su origen al segundo 8 sin recuperar la protección. Compara `equipo` en ambos registros y revisa las capturas `Llegada*.png`. La presencia de efectos y golpes reales depende de la fauna de la partida.

## Referencia técnica

[Redes en Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) · [Argumentos de inicio](https://dev.epicgames.com/documentation/en-us/unreal-engine/command-line-arguments-in-unreal-engine) · [RPC](https://dev.epicgames.com/documentation/en-us/unreal-engine/remote-procedure-calls-in-unreal-engine).

### Veneno cooperativo de Nahra

En dos procesos locales con servidor en loopback, perfiles de prueba separados y ranura 0, añadir a ambos `-RedQA -RedVenenoQA`. La prueba coloca al grupo a cuatro metros de Nahra y la aturde tras su primer ataque para aislar las dosis. Comparar RED_QA de ambos procesos y los tres TOXINA_QA del invitado, además de Saved/DosisRed.png. La captura espera 0,35 s para que se actualicen el indicador y la salud replicada. Comprobar el resultado al segundo 13 del cliente (76/76). Añadir `-SalirVenenoQA -VenenoEN` para retirar a Filo tras la primera dosis y mostrar Poison -3 encima de las habilidades del invitado (82/76). No combinar con otros escenarios de RedQA.

### Minas explosivas en patrulla

El servidor elige los lugares al crear la expedición. Replica las coordenadas locales de las minas y su estado desde el capitán. Solo el servidor comprueba la distancia, la altura, la cobertura y el daño. Los invitados reproducen la mecha, el sonido y la explosión. Una mina ya gastada se carga oculta sin volver a explotar al incorporarse.

Prueba en dos procesos locales, sin guardar y con directorios nuevos. Añadir a ambos `-RedQA -RedMinaQA`. Tras ocho segundos juntos el servidor coloca a Archer encima de la primera mina. Comparar MINA_RED en ambos registros (cinco, misma posición y reloj final negativo, visible=0) y RED_QA justo después de detonar. Esperar 24 puntos por la mina, sin contar posibles golpes de la fauna. La captura Mecha.png muestra el anillo y Explosion.png o Red.png el destello según el fotograma. Repetir con `-EvitarMinaQA` para retirar al invitado automáticamente antes de detonar. No prueba el recorrido a pie.

Para probar la entrada tardía, añadir `-MinaDobleQA` a `-RedQA -RedMinaQA` sin EvitarMinaQA. Esperar a que Filo haya detonado la primera antes de conectar al invitado. El ensayo desactiva la fauna y coloca a los dos jugadores en lados opuestos de la segunda mina. Esperar MINA_TARDE agotada=1 oculta=1 sinPulso=1 y una HERIDA_QA con rumbo +90 en el invitado. En ambas instancias deben quedar Filo con 52 y Archer con 76, alejados en sentidos opuestos. Revisar que cuota y vagón estén en líneas distintas en el HUD de ambos.

### Reingreso en puerto
En loopback y con perfiles aislados nuevos, usar en los tres procesos -RedQA -Pacifico -ReingresoPuertoQA -RanuraVeta=0. Añadir -RedCargaQA -RedEconomiaQA al servidor y al primer invitado. Tras pagar la cuota el invitado sale y el anfitrión espera en el mostrador. Conectar al mismo servidor con el mismo código y otro perfil añadiendo solo -ReanudarQA a los argumentos comunes. Comprobar CUOTA_CERRADA meta=300 aportes=240,60 y CICLO_RED ciclo=2 meta=500 en el servidor. El invitado debe recuperar el ciclo 2 con los aportes a cero y saldos de 20 y 10. Esperar REINGRESO_QA cabina=1 cuenta=1 zona=1 y revisar Sale.png, Vuelve.png y Reingreso.png. El servidor de prueba se cierra a los 90 s. Esta prueba comprueba los saldos de los dos puestos en una sesión viva. Añade -AporteTardioQA al primer invitado para enviar otro pago de la ronda anterior después del cierre. Comprueba APORTE_CADUCADO visto=0 actual=1 en el servidor y los mismos saldos al volver.

## Mando

En patrulla la cruceta hace lo mismo que las teclas: arriba es E, derecha es Y (vender ingredientes, renovar el local, equipar) e izquierda es O (aportar todo lo que falta) o U en la terminal (nave nueva). La ayuda muestra el botón cuando se juega con mando. Si el jugador asigna ese botón a una habilidad, manda la habilidad. Prueba en dos procesos: `-RedQA -CocinaQA -AutoservicioQA -CrucetaQA -Pacifico`; al final `ASPECTO_QA mejoras=3`. Abajo es G (soltar o retirar del vagón).
