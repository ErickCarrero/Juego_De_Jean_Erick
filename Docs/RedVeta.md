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
7. Salir como anfitrión termina la sesión. En caso de desconexión, cierra la ventana del invitado y vuelve a entrar con el mismo código si el anfitrión sigue en la partida.

## Alcance

El servidor controla enemigos, impactos, vida y reaparición. La partida usa replicación de movimiento y llamadas remotas para las acciones de Archer. La representación de algunos efectos y animaciones del compañero aún es parcial. Los contadores individuales de progresión son provisionales.

El recorrido completo de campaña, contratos, tienda, inventario compartido, extracción, trampas, mercancía transportable, equipo permanente, taladro, ascensor y avance a la Sima quedan fuera de esta prueba. No probéis una partida de progreso en este modo. Para el juego habitual abrid el proyecto normalmente. Para la opción de transmisión del segundo mando está [JugarRemoto.cmd](Enlace.md).

## Referencia técnica

[Redes en Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) · [Argumentos de inicio](https://dev.epicgames.com/documentation/en-us/unreal-engine/command-line-arguments-in-unreal-engine) · [RPC](https://dev.epicgames.com/documentation/en-us/unreal-engine/remote-procedure-calls-in-unreal-engine).
