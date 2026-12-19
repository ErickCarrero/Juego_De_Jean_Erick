# Veta-9 · dúo remoto experimental

El anfitrión simula la expedición en Unreal. El navegador transmite únicamente vídeo de la ventana seleccionada al invitado. Este juega abajo con ratón y teclado. El mundo, las dos cámaras y la partida guardada viven en el PC del anfitrión. No hay sonido ni voz en esta versión. Usad una llamada aparte. No se requiere cuenta ni un segundo Unreal.

## Primera partida

1. Anfitrión en Windows con Node.js 22 o superior, Unreal 5.9 y el proyecto compilado como JeanErickEditor Win64 Development. Si Unreal está en otra ruta, define UE59 con la carpeta UE_5.9. Cierra el juego antes de abrir **JugarRemoto.cmd** en la raíz del proyecto. Deja la consola y el panel local abiertos.
2. Aterriza en Veta-9, cierra los menús y pulsa **F8** en terreno libre. Confirma que el juego se divide. En el panel local pulsa **Elegir ventana** y selecciona exclusivamente JeanErick. No minimices esa ventana. Si el navegador predeterminado no funciona, abre la URL local de la consola en Chrome.
3. Fred descarga **Tools/Enlace/Invitado.html** y lo abre localmente en Chrome, Edge o Brave. La vista de código de GitHub no ejecuta la página.
4. El anfitrión envía su código por privado. Fred lo pega y pulsa **Crear respuesta**, devuelve el segundo código y mantiene la página abierta. Para códigos largos existe **Guardar .txt**. El anfitrión pega la respuesta, pulsa **Conectar** y vuelve al juego.
5. Fred pulsa sobre el vídeo para capturar el ratón. WASD, espacio, Mayús, clic izquierdo y derecho, F, Q, C y R usan los controles del juego. E permite sentarse encima del vagón o bajar, H toca la bocina. Esc libera el ratón. El anfitrión maneja el vagón y las interacciones de misión.
6. **Desconectar** detiene la transmisión. F8 solo retira al personaje. Cierra la sesión de vídeo antes de cambiar de actividad. Para reconectar, recargad las dos páginas y cread códigos nuevos.

## Conexión y límites

Las dos pestañas deben quedar abiertas. Los códigos incluyen datos de red y son privados. No compartas la URL local de la consola. WebRTC consulta STUN de Google. Si la conexión directa falla, intentad una red privada compartida o configurad vuestro propio servidor TURN en ambas páginas antes de crear los códigos. No hay un servicio TURN incluido. No expongas el panel local a internet.

El puente de Node escucha en 127.0.0.1 y entrega estados de seis bytes a un socket de bucle local con clave por sesión. Solo se aceptan las acciones enumeradas en EnlaceWeb.cpp. Al perder paquetes durante 380 ms se sueltan los controles. La latencia de vídeo depende de la conexión. Las limitaciones de [Dúo local](DuoVeta.md) también aplican aquí.
