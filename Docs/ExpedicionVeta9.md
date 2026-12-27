# Veta-9 · Expedición y arsenal

## Recorrido para jugar

Viaja a Veta-9 y sal de la nave. Busca las puertas con dos franjas luminosas. Las placas circulares naranjas se disparan después de 0,78 segundos y tardan tres segundos en rearmarse. Sal del círculo, salta o usa la esquiva. Suelta la carretilla con **T** y deja las manos libres para abrir los cofres con **E**.

| Lugar | Recompensa fija de la primera visita | Bonificación |
| --- | --- | --- |
| Vestuario de la colonia | Grebas de prospector | +10 defensa |
| Armería al principio del pozo | Nodachi de escoria | +18 % daño |
| Fundición al pie del descenso | Hombreras de basalto | +12 defensa |
| Criadero en la gruta | Coraza de quitina | +20 defensa |
| Tesoro en el nido | Aguijón de Iria | +30 % daño |

El Centinela del taladro custodia la armería. Iria custodia el tesoro final, llama a sus crías y pelea volando desde su segunda fase. El pulso violeta de los jefes atraviesa la guardia. Al bajar a la mitad de la vida, entran en una fase más agresiva. Los insectos normales se pueden capturar. Los jefes se tienen que derrotar.

El equipo se guarda en el perfil local al abrir el cofre. No ocupa espacio en la carretilla. La ropa, los atributos y la espada seleccionada corresponden a Filo. Si usas al arquero, el hallazgo se conserva para cuando cambies a Filo. Las piezas repetidas dan 45 créditos cada una. Las salas se reinician al comenzar una nueva expedición.

## A bordo

Con las manos libres pulsa **E** ante el expositor de armas para recorrer las hojas desbloqueadas y la katana inicial. En la vitrina del maniquí, **E** alterna entre el atuendo original y las placas obtenidas. Al quitar las placas se retiran sus bonificaciones. Al volver a vestirlas se aplican de nuevo.

## Comprobaciones de desarrollo

La prueba requiere un directorio de usuario exclusivo y vacío al inicio. Los parámetros son `-SinMenu -ValidarVeta -UserDir=<directorio_de_prueba> -usefixedtimestep -fps=60`. Usa siempre un directorio de prueba porque abre los cofres y escribe el arsenal. Repite con el mismo directorio para validar la carga. En Development busca `VETA_QA`, `POZO ruta` y `GRUTA ruta` en el registro. Las seis capturas se guardan bajo Saved/FotosViaje en el perfil de prueba.

La prueba mueve al personaje entre encuentros y aplica daño programado a los jefes. Para ajustar dificultad, recorre el mapa a pie, prueba el combate con equipo inicial, regresa con la carretilla y compara la siguiente salida con el arsenal desbloqueado.
