# Bioprospectores · Audio y expresión

## Qué debe entender el jugador

En Veta-9 la pregunta principal es qué acaba de pasar y dónde. Conservar la animación preparatoria natural, pero sin alarmas de ataque de enemigos, marcas en el suelo, rótulos de ataque ni pitidos anticipados. La mina es una trampa independiente y conserva su cuenta atrás. El cambio de fase confirma un estado del jefe. Las referencias antiguas a la pasiva Instinto ya no describen la experiencia.

- Filo. El aire sigue la ventana de la hoja. El contacto confirmado añade un sonido según el objetivo. El golpe contra el caparazón tiene más resonancia. Los críticos añaden un acento corto.
- Archer. La tensión tiene su propio componente de audio que se desvanece al soltar, cancelar o morir. Distinguir la salida de la flecha, el vuelo y el impacto. La daga también confirma el contacto.
- Exploración. Los pasos dependen de superficie y ritmo. En el ambiente aparecen ventilación, grava y gotas según la zona. Usar el canal Ambiente para estas capas y Efectos para las acciones. Llave, cofre y muestra tienen sonidos distintos.
- Mezcla. AudioJE reduce pasos y ambiente al iniciar sonidos durante daño, transición de fase y alarma de mina. Agrupa contactos próximos en el tiempo y limita la distancia de pasos de fauna. Las comprobaciones de distancia parten del oyente. Una voz iniciada no cambia de ganancia por este mecanismo.
- Fauna (PROVISIONAL, 27 dic 2026). Centinela, Huso, Viuda y Nahra tienen voz propia (`BancoAudio`), y cada ataque del Centinela y de Nahra su sonido. `Descubre` suena una vez al ver a alguien, no en cada ataque. `Caida` suena al aterrizar una embestida e `Impacto` cuando un proyectil da en algo. Los pasos de las bestias y las arañas salen al apoyar la pata. Los invitados de una patrulla también oyen ataques, heridas, aturdimientos y muertes (dos procesos con `-RedQA -RedVenenoQA -VenenoLibreQA -PruebaOir`, mirar SONIDO_JE en ambos). Para rehacer solo estos sonidos: `python Tools/GenerarPulido.py --bestias` y el importador con `JE_SOLO_BESTIAS=1` (`JE_REHACER=1` para pisar los que ya están).
- Los archivos antiguos de aviso de enemigos siguen como recursos inactivos. No reconectarlos al comenzar un ataque. Conservar sonidos de ejecución y reacción.

## Referencias de estudio

Las descripciones de las entrevistas con Nick Kallman identifican dos temas útiles para el equipo. En [Behind the Sound, parte 1](https://www.youtube.com/watch?v=QDNA0yY6L_M) se presenta la creación de la identidad sonora en Nuendo. [Parte 2, minuto 46:48](https://www.youtube.com/watch?v=lZfpsA_1O3w&t=2808s) identifica mezcla dinámica y prioridad de efectos en Wwise. Usamos herramientas propias de Unreal y síntesis original. Estos criterios y valores de mezcla son decisiones del proyecto.

## Reproducción y verificación

1. Desde la raíz ejecutar `python Tools/GenerarPulido.py` con NumPy. El generador usa semillas independientes por acción y toma. Verificar nivel, colas y huecos. Cerrar la partida antes de reimportar con `UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarPulido.py -unattended -nullrhi`. Inspeccionar errores de guardado además del contador de WAV.
2. En un perfil de pruebas aislado ejecutar `-game -SinMenu -PruebaNido -NidoCorto`, luego repetir con `-NidoArcher`. Usar siempre `-UserDir=` con una carpeta temporal independiente. Buscar SONIDO_JE, comprobar el instante del golpe y que el único evento de aviso sea Mina_Aviso. Hacer otra escucha con música y sin ella, con auriculares y altavoces. El registro por sí solo no mide la percepción.
3. Mantener B estando quieto y con las manos libres. Apuntar con el ratón o usar 1–5, soltar B. Centro cancela. V alterna la cámara frontal. Moverse interrumpe la pose. Probar -PruebaGestos con -SinMenu y -UserDir temporal para capturas en Saved/FotosViaje.
4. Para regenerar los gestos usar `blender -b --factory-startup -P Arte/Siro/Tensar.py -- Arte/Filo/SKM_Filo.fbx Arte/Siro --gestos` y después el comando de importación del punto 1 con `Arte/Siro/ImportarGestos.py`. Las secuencias usan el esqueleto compartido y no tienen desplazamiento de raíz.
