# Internet con Epic · PRUEBA / PROVISIONAL

El juego admite dos participantes. Cada participante elige Filo o Archer al crear o unirse. Pueden repetir personaje. El guardado mantiene las cuentas por posición (anfitrión e invitado), independientemente del personaje. El modo Internet usa el transporte P2P de EOS mediante el identificador del anfitrión y una clave de partida. No requiere un listado público de salas. La invitación contiene un identificador de producto del usuario. Compartirla en privado. El modo LAN conserva el lanzador anterior.

## Configurar una copia de desarrollo

1. En [Epic Developer Portal](https://dev.epicgames.com/portal/) registrar el producto, identificar su sandbox y deployment de desarrollo. Vincular un cliente de juego con permisos para P2P y una aplicación Epic Account Services para el inicio de sesión por Account Portal. Dar acceso al entorno de prueba a las dos cuentas según las opciones disponibles en el portal.
2. En cada PC completar localmente una copia de EpicVeta.ini.example en Config/UserEngine.ini. Si ya existe, combinar las secciones. Usar las credenciales del cliente de juego y la misma configuración de producto, sandbox y deployment. Nunca publicar el archivo ni compartir claves por chat. Para un paquete de distribución preparar la configuración de build por separado.
3. Reiniciar el juego. Abrir Multijugador y dejar Internet / Epic. Elegir nombre, red y ranura en LAN o solo nombre y ranura en Internet. Al crear o unirse, EOS intenta recuperar la sesión de ese usuario de Windows. Si falta o caduca, completar la autorización en el navegador. El aviso de aplicación sin verificar depende de Epic y puede volver a aparecer. Esperar el aviso de invitación copiada y compartirla con el segundo jugador.
4. En el otro equipo elegir Unirse, escoger personaje y pegar el código V9- completo. Verificar la entrada de ambos, movimiento, daño, recogida y reconexión en redes diferentes. No afirmar que se usó relay sin comprobar el diagnóstico de transporte. Si falla el viaje reiniciar el juego antes de reintentar.

[Configuración de OSS EOS](https://dev.epicgames.com/documentation/en-us/unreal-engine/online-subsystem-eos-plugin-in-unreal-engine) y [opciones de relay](https://dev.epicgames.com/docs/api-ref/enums/eos-e-relay-control).
