# Giro, el velocista (PROVISIONAL)

Pedido por Fred. Aprobó el aspecto el 28 de diciembre de 2026. Falta que Jean lo vea. Nombre, habilidades y cifras se pueden cambiar.

## Concepto

- **Quién es:** una tormenta que aprendió a correr. Dentro no hay nadie: bobinas de cobre y una armadura de templo sujetan el relámpago. La cara es una sola línea de rayo.
- **Papel:** entra y sale antes que nadie, junta a los enemigos y los deja aturdidos para el equipo.
- **Arma:** dos pararrayos cortos (Storm Rods) que se unen en una lanza doble.
- **Carga:** de 0 a 6, la gana al correr. Cada una sube un 5 % el daño y la Punta de lanza las gasta todas. Se nota en los rayos cortos que le corren por el cuerpo y en un sonido que sube. Es un estado de combate: no guarda nada entre partidas (regla 2). Hasta el 29 de diciembre de 2026 la enseñaban seis tambores; Fred pidió quitarlos.
- **Color:** relámpago azul que pasa a dorado a máxima velocidad.
- **Aspecto válido:** `Arte/Giro/Giro_lamina.jpg`, menos el arco y los tambores, que ya no existen. Es original: sin trajes ni emblemas de otros velocistas.

## Habilidades

| Tecla | Nombre | Qué hace |
|---|---|---|
| Clic izquierdo | Redoble (Drumroll) | Tres golpes con rayo a 4,8 m. El tercero salta a dos enemigos más y aturde |
| F | Punta de lanza (Spearhead) | Une las varas y cruza 9 m golpeando hasta a cinco enemigos. Gasta la carga |
| F en el aire | Taladro (Drill) | Cae girando y aturde alrededor |
| Clic derecho | Imagen (Afterimage) | Deja un doble que atrae a los enemigos y estalla a los 2,5 s |
| Q | Doble quiebro (Double Step) | Dos esquivas seguidas de 3,8 m |
| C | A fondo (Full Throttle) | Se enciende y se apaga con la misma tecla, sin límite de tiempo ni recarga (pedido de Fred). Corre a 13,5 m/s, llena la carga enseguida, atraviesa enemigos y les da una descarga |
| R | Vórtice (Vortex) | Corre alrededor de un enemigo, lo levanta, arrastra a los demás y termina con un rayo |

Los jefes no se levantan. Las cifras están en `Giro.h` y las leen el combate, el HUD y la ficha.

## Cómo está hecho

- `Giro.inl` (`FEstadoGiro`) se incluye en `KitFilo.cpp` después de `Vado.inl`. Es el personaje **4**; el 3 está reservado para Brasa.
- **Patrulla online:** el anfitrión decide daño, blancos y esperas. El invitado que juega a Giro adelanta gestos y tramos; mientras duran vale su posición (`Holgar`). Al compañero le llegan avisos cortos por el mismo canal de Vado (`FTrazoVado`, con el enum de `FEstadoGiro`) y su copia pinta los rayos. El Vórtice viaja como estado (`VorticeGiro`): si el anfitrión no lo confirma, el invitado lo suelta. En red la cápsula se frena con `Factor()` a cero, no apagando el movimiento.
- **Traslados en patrulla:** mientras Giro corre a fondo vale la posición del invitado (`Confiar`, cuadro a cuadro). Todo `TeleportTo` del anfitrión avisa solo (`AJeanErickCharacter::TeleportSucceeded` → `Trasladado`) y durante un segundo vuelve a mandar él. Si mueves a un jugador con `SetActorLocation`, llama tú a `Trasladado()`: sin eso el invitado vuelve a donde estaba.
- El Vórtice deja quieta la cápsula y mueve solo la malla alrededor del enemigo. Así la cámara no da vueltas y no puede atravesar paredes.
- A fondo es `FEstadoGiro::Fondo`; usa `UMovimientoFilo::bFondo` y `FactorVelocidad`. Con una carga o de pasajero queda en pausa. No envía `Evento.UsarHabilidad`: sin recarga activaría gratis los objetos. En patrulla el anfitrión manda con `AExploradorVeta::FondoGiro`. La lanza y el quiebro son fuentes de movimiento y respetan las paredes.
- **Si el anfitrión da un tirón:** un toque corto de tecla también cuenta (`PulsosNuevos`), la Punta de lanza mide desde donde se preparó y, al llegar una tecla, vale la posición del invitado (`Confiar`, salvo el segundo siguiente a un traslado).
- La carga la pinta `Chispear` con los mismos rayos de siempre. Cada equipo calcula los suyos: no viajan por la red. `SM_GiroTambor` sigue en el repositorio, sin uso.
- `FPoseVado` sirve ahora para los dos: mezcla los clips de marcha de Giro (600, 800 y 1350 cm/s) con la misma fase.
- `AEnemigoJE` gana `Arrastrar` (lo empuja sin daño) y `Despistar` (deja de ver a un jugador un rato). Nadie más los usa.

## Prueba

`-PruebaInterfaz -PruebaGiro -UserDir=<perfil nuevo>`: busca `GIRO_QA_FIN ok=1` y mira `Saved/Vistas/interfaz_G*`. Las fotos están reunidas en `Arte/Giro/Giro_habilidades.jpg`.

En red, dos procesos con `-GiroRedQA -UserDir=<perfil>` y `?ClaseVeta=Giro` en uno o en los dos; busca `GIRO_RED_FIN ok=1` en los dos registros. Con dos Giro, `-GiroRedInvitado` hace actuar al invitado. Latencia: `-PktLag=60 -PktLoss=2`.

Lanza, quiebro, taladro y vórtice usan el clip de cuerpo entero aunque se mueva (`CuerpoEnteroGiro`); los golpes, solo el torso.

## Pendiente

- Correr por paredes y la pasiva de equipo, Rebufo (Slipstream): quien corra detrás de Giro irá más rápido.
- Dos PC reales, mando, versión empaquetada y que lo prueben Fred y Jean.
