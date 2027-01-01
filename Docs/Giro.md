# Giro, el velocista (PROVISIONAL)

Pedido por Fred. Aprobó el aspecto el 28 de diciembre de 2026. Falta que Jean lo vea. Nombre, habilidades y cifras se pueden cambiar.

## Concepto

- **Quién es:** una tormenta que aprendió a correr. Dentro no hay nadie: bobinas de cobre y una armadura de templo sujetan el relámpago. La cara es una sola línea de rayo.
- **Papel:** entra y sale antes que nadie, junta a los enemigos y los deja aturdidos para el equipo.
- **Arma:** dos dagas de energía (Energy Daggers), con empuñadura de oro y hoja de rayo, que se unen por el pomo en una lanza doble. Son las medidas que dio Fred: 50 cm, 15 de empuñadura y 35 de hoja. Sustituyen a las varas.
- **Carga:** de 0 a 6, la gana al correr. Cada una sube un 5 % el daño y la Punta de lanza las gasta todas. Se nota en los rayos cortos que le corren por el cuerpo y en un sonido que sube. Es un estado de combate: no guarda nada entre partidas (regla 2). Hasta el 29 de diciembre de 2026 la enseñaban seis tambores; Fred pidió quitarlos.
- **Color:** relámpago azul que pasa a dorado a máxima velocidad.
- **Energía:** nunca está quieta. Los rayos del cuerpo y las hojas ondulan y llevan pulsos que corren; al correr, a fondo y en dorado van más deprisa.
- **Aspecto válido:** `Arte/Giro/Giro_lamina.jpg`, menos el arco y los tambores, que ya no existen, y con las dagas de `Arte/Giro/Daga/Daga_vistas.jpg`. Cómo queda en el juego: `Arte/Giro/Giro_unreal.jpg`. Es original: sin trajes ni emblemas de otros velocistas.

## Habilidades

| Tecla | Nombre | Qué hace |
|---|---|---|
| Clic izquierdo | Redoble (Drumroll) | Cuatro golpes de cuerpo entero con rayo a 4,8 m: estocada baja, giro, tirabuzón y voltereta. El cuarto salta a dos enemigos más y aturde |
| F | Punta de lanza (Spearhead) | Une las dagas y cruza 9 m golpeando hasta a cinco enemigos. Gasta la carga |
| F en el aire | Taladro (Drill) | Cae girando y aturde alrededor |
| Clic derecho | Imagen (Afterimage) | Deja un doble que atrae a los enemigos y estalla a los 2,5 s |
| Q | Doble quiebro (Double Step) | Dos esquivas seguidas de 3,8 m |
| C | A fondo (Full Throttle) | 4 s a 13,5 m/s con las seis cargas; atraviesa enemigos y les da una descarga. Recarga de 12 s. El 29 de diciembre se probó sin límite y Fred pidió volver a esto |
| R | Vórtice (Vortex) | Corre alrededor de un enemigo, lo levanta, arrastra a los demás y termina con un rayo |

Los jefes no se levantan. Las cifras están en `Giro.h` y las leen el combate, el HUD y la ficha.

## Cómo está hecho

- `Giro.inl` (`FEstadoGiro`) se incluye en `KitFilo.cpp` después de `Vado.inl`. Es el personaje **4**; el 3 está reservado para Brasa.
- **Patrulla online:** el anfitrión decide daño, blancos y esperas. El invitado que juega a Giro adelanta gestos y tramos; mientras duran vale su posición (`Holgar`). Al compañero le llegan avisos cortos por el mismo canal de Vado (`FTrazoVado`, con el enum de `FEstadoGiro`) y su copia pinta los rayos. El Vórtice viaja como estado (`VorticeGiro`): si el anfitrión no lo confirma, el invitado lo suelta. En red la cápsula se frena con `Factor()` a cero, no apagando el movimiento.
- **Traslados en patrulla:** mientras Giro corre a fondo vale la posición del invitado (`Confiar`, cuadro a cuadro). Todo `TeleportTo` del anfitrión avisa solo (`AJeanErickCharacter::TeleportSucceeded` → `Trasladado`) y durante un segundo vuelve a mandar él. Si mueves a un jugador con `SetActorLocation`, llama tú a `Trasladado()`: sin eso el invitado vuelve a donde estaba.
- El Vórtice deja quieta la cápsula y mueve solo la malla alrededor del enemigo. Así la cámara no da vueltas y no puede atravesar paredes.
- A fondo es `FEstadoGiro::Fondo`; usa `UMovimientoFilo::bFondo` y `FactorVelocidad`. Se corta con una carga o de pasajero. En patrulla el anfitrión manda con `AExploradorVeta::FondoGiro`. La lanza y el quiebro son fuentes de movimiento y respetan las paredes.
- **Si el anfitrión da un tirón:** un toque corto de tecla también cuenta (`Pulsadas`, el mismo arreglo para todos los personajes), la Punta de lanza mide desde donde se preparó y, al llegar una tecla, vale la posición del invitado (`Confiar`, salvo el segundo siguiente a un traslado).
- La carga la pinta `Chispear` con los mismos rayos de siempre. Cada equipo calcula los suyos: no viajan por la red. `SM_GiroTambor` sigue en el repositorio, sin uso.
- **Dagas:** `UDagasGiro` (`DagasGiro.*`) lleva las dos hojas, auras y estelas. `SetDaggerPowerUpState(bool)` se puede llamar desde Blueprint: pasa a dorado en 0,2 s, sube `EmissiveIntensity` de 12 a 20 y vuelve sola a los 2 s. La C y el Vórtice usan `Mantener`, que dura lo que dure la habilidad. Son instancias dinámicas por daga y no una colección de parámetros: con dos Giro en la partida, una colección pintaría a los dos a la vez.
- **Materiales de la daga:** `Tools/MaterialDaga.py` crea `M_DaggerEnergy`, `M_DaggerAura` y `M_DaggerTrail_Ribbon`; la estela `FX_Dagger_Trail` la arma `ConstructorEstelaDaga` (módulo de editor). `Ajuste` adapta el 12 y el 20 a la exposición del juego para que no deslumbren.
- **Movimiento de la energía:** `Fase` y `Brio` salen de `FEstadoGiro::Cargar`. Al escribir HLSL para los nodos Custom no repitas nombres (`t`, `y`) que ya use el dibujo: en `M_GiroAnime` el editor no da error, se queda compilando sin fin.
- `FPoseVado` sirve ahora para los dos: mezcla los clips de marcha de Giro (768, 1024 y 1728 cm/s: los clips de 600, 800 y 1350 por 1,28, porque las piernas son más largas) con la misma fase.
- `AEnemigoJE` gana `Arrastrar` (lo empuja sin daño) y `Despistar` (deja de ver a un jugador un rato). Nadie más los usa.

## Carrera (29 de diciembre de 2026)

Fred la veía rígida. Los clips `Giro_Trote`, `Giro_Carrera`, `Giro_Fondo` y `Giro_Reposo` son nuevos (`Arte/Giro/carrera.py`) y lo demás está en `PoseVado` (solo para Giro) y en `MoverPlacas` (`Giro.inl`). Antes y después, lado a lado: `Arte/Giro/Giro_carrera.mp4`.

| Medido en el juego a 60 fps | Antes | Ahora |
|---|---|---|
| Giro de los hombros contra la cadera (sprint) | ±10° y ±9° | ±34° y ±15° |
| Torso hacia delante: trote, sprint y C | 9°, 12° y 36° | 18°, 19° y 31° |
| Subida y bajada de la cadera: sprint y C | 5,7 y 7,8 cm | 8,7 y 11,4 cm |
| Codo en sprint | 75° a 100° | 75° a 108° |
| Inclinación lateral en curva cerrada | ±10° | ±21°, hacia dentro |
| Pie apoyado que patina | 0 % | 0 % (hasta 2 % en curva) |
| Mayor salto de los brazos en un cuadro al frenar | 21° | 15° |

- Las seis formas de `SKM_Giro` (`HombroAlto_*`, `HombroAtras_*`, `CuernoAtras` y `CuernoLado`) llevan un resorte por pieza. Con la C rozan los 17°; el tope es 18°.
- Al frenar y al despegar, el grafo de Filo cambiaba de pose de un cuadro a otro. `FPoseVado::Inerciar` lo detecta (más de 720° por segundo) y lo funde en 0,18 s. No se aplica durante los ataques.
- El antebrazo llega 1,8 cuadros tarde al trote, 1,3 en sprint y 0,8 con la C (Fred pidió de 2 a 3). Más retraso obliga a abrir y cerrar el codo todavía más, y ya va de 69° a 109°. Con la C la mano pasa a unos 15 cm del eje de la pierna.
- Prueba: `-PruebaInterfaz -PruebaCarrera -UserDir=<perfil> -benchmark -fps=60` deja `Saved/Carrera/datos.csv` con la pose de cada cuadro. Con `-fps=30 -CarreraFotos=espalda` o `lado` guarda todos los cuadros.

## Tamaño (31 de diciembre de 2026)

Fred lo veía muy grande. `GiroJE::Talla = .87` (en `Giro.h`) escala la malla entera, sin cambiar el modelo, los clips ni las dagas por separado. Medido en el juego, del suelo a la cabeza: Giro pasa de 178 a 154 cm; Filo mide 156 y Brasa 179. Solo hay que cambiar ese número para probar otro tamaño.

- La cápsula, los alcances, el daño y los datos de red son los de antes (`VersionPatrulla` 7).
- `ElegirPersonaje` pone la escala y la devuelve a 1 con los demás. La marcha de los clips, los apoyos del pie, los agarres del carro y de la carga, la ficha y la caída física ya la tienen en cuenta. **Lo que coloque un hueso o un pie en centímetros del mundo tiene que dividir por la escala de la malla.**
- La bandeja de la cocina no divide a propósito: va en el espacio de la malla y el plato sigue a la palma.
- Prueba: `-PruebaInterfaz -PruebaTalla -UserDir=<perfil>` pone a los cinco en el mismo sitio con la misma cámara, mide alturas, manos con el carro y con carga, y los pies en un escalón y en una rampa (líneas `TALLA`, fotos `interfaz_T*`).
- Filo y Brasa dan en `-PruebaCuerpo` las mismas cifras que antes. En Giro, al morir, los huesos de brazos y piernas cambian menos de un 3 %.
- Comparación: `Arte/Giro/Giro_talla.jpg`.

## Combo (31 de diciembre de 2026)

Fred lo quería más movido y dio como referencia de estilo un paquete comercial de animaciones de daga. Se tomó la idea (posturas muy bajas, vueltas completas, cuerpo en el aire, golpes que se encadenan sin volver a la guardia); la coreografía es propia y no se copió ningún clip.

- `Arte/Giro/combo.py` tiene **una sola toma** de 1,38 s cortada en `Giro_Combo1` a `4`. `CORTES` tiene que coincidir con `Dura` en `GiroJE::Combo` (`Giro.h`), que lleva también el instante, el daño y la mano de cada toque.
- El giro y el tirabuzón tocan dos veces, una con cada daga. Daño: 26, 16×2, 18×2 y 68. Por segundo es el mismo que antes (unos 117).
- Va siempre de cuerpo entero, también corriendo. Cada golpe avanza (`Entrar`): hacia donde mueve el jugador sin perder velocidad o, quieto, hacia el rival. Si no hay suelo delante no avanza solo.
- Si después de un golpe se mueve sin volver a pegar, `SeguirCombo` suelta la recuperación y corre.
- A fondo (C) o con algo en la mano se usan los tres golpes de brazos de antes.
- Tras un quiebro el combo vuelve al primer golpe: los demás nacen a media vuelta y desde el quiebro entraban de un salto.
- La inercialización de `PoseVado.cpp` no actúa durante un gesto de cuerpo entero. Congelaba un cuadro al enlazar y hundía un pie 8 cm.
- La voltereta corriendo aterriza a 300 cm/s (`Clavado`) y después sigue la carrera.
- **`VersionPatrulla` 9:** cambian los gestos que viajan por la red.
- Prueba: `-PruebaInterfaz -PruebaCarrera -CarreraCombo -UserDir=<perfil> -benchmark -fps=30 -CarreraFotos=espalda` (o `lado`) guarda todos los cuadros. Video: `Arte/Giro/Giro_combo.mp4`.

## Prueba

`-PruebaInterfaz -PruebaGiro -UserDir=<perfil nuevo>`: busca `GIRO_QA_FIN ok=1` y mira `Saved/Vistas/interfaz_G*`. Comprueba también el paso de azul a dorado, la estela y que los pies no patinen. `interfaz_GE0` a `GE5` son seis fotos en medio segundo para ver moverse la energía. `-PruebaPartida -GiroQA` juega la vuelta completa con Giro. Las fotos están reunidas en `Arte/Giro/Giro_habilidades.jpg`.

En red, dos procesos con `-GiroRedQA -UserDir=<perfil>` y `?ClaseVeta=Giro` en uno o en los dos; busca `GIRO_RED_FIN ok=1` en los dos registros. Con dos Giro, `-GiroRedInvitado` hace actuar al invitado. Latencia: `-PktLag=60 -PktLoss=2`.

Lanza, quiebro, taladro y vórtice usan el clip de cuerpo entero aunque se mueva (`CuerpoEnteroGiro`), igual que el combo; a fondo los golpes son solo de torso.

## Pendiente

- Correr por paredes y la pasiva de equipo, Rebufo (Slipstream): quien corra detrás de Giro irá más rápido.
- Dos PC reales, mando, versión empaquetada y que lo prueben Fred y Jean.

## Cómo está probado (29 de diciembre de 2026)

- `-PruebaGiro`: 51 de 51 (55 de 55 con las cuatro comprobaciones de tamaño). Incluye enganches de la daga, brillo 12 → 20 → 12, color, estela y pies al correr y a fondo.
- En línea: Giro de anfitrión, Giro de invitado con 60 ms y 2 % de pérdida, y dos Giros con y sin retraso. El dorado de uno no pinta las dagas del otro.
- `-PruebaVado` (34 de 34), porque comparte `PoseVado.cpp`, y `-PruebaPartida -GiroQA`.
- Unida con Brasa: `VersionPatrulla` 7. Los toques cortos los guarda solo `Pulsadas`; el `PulsosNuevos` de Giro se quitó para que ninguno cuente dos veces.
- Con la unión: Giro 51/51, Brasa 35/35, Vado 34/34, Filo y Archer completan su rutina, y dos partidas completas. En línea, Giro con Brasa en los dos sentidos (también con retraso), dos Giros, y Vado con Giro.
- Fallo intermitente de la prueba en red: la primera pareja tras compilar puede ir con el reloj del invitado 0,3 a 0,5 s atrás. Repetida, pasa. No es por compilar materiales: el registro no muestra ninguno durante el juego y con materiales recién creados también pasa. La causa sigue sin confirmar.
