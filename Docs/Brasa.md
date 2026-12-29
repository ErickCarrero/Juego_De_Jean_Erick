# Brasa (PROVISIONAL)

El tanque. Un horno que camina y lleva la puerta del horno como escudo. Idea de Jean: un tanque que también es poderoso, con el espíritu de un Titán de Destiny y de Escanor. Nombre, aspecto y poderes son propios. Concepto con imágenes: https://claude.ai/artifact/TECeB4va15jK2rfof9b51i

Es el personaje 3 (`IdPersonaje`, `Papel`, `?ClaseVeta=Brasa`). Código en `Brasa.h` (cifras), `Brasa.inl` (combate), `PoseVado.cpp` (carrera, espera y aire) y `JeanErickCharacter.cpp` (salto). Arte en [Arte/Brasa](../Arte/Brasa/LEEME.md).

| Tecla | Habilidad | Qué hace |
|---|---|---|
| Clic izquierdo | Puños de forja | 40, 40 y 90 a todos los que tenga delante. El tercero lanza y aturde |
| Clic derecho (mantener) | Puerta del horno | Bloquea de frente, también para el compañero que esté detrás. No detiene imparables |
| F en tierra | Tiro de escoria | Roca al rojo hasta 20 m que estalla. 4 s |
| F en el aire | Martillazo | Cae sobre la zona y aturde. 6 s, comparte recarga |
| Q | Embestida | 9 m detrás de la puerta. Se lleva a los pequeños y los aplasta contra las paredes. 6 s |
| C | Plantar la puerta | La clava 8 s y detiene los golpes que la cruzan. C otra vez la recoge. 12 s |
| R | Desafío | Los enemigos a 10 m van a por Brasa 4 s y los compañeros reciben un escudo de 30. 14 s |
| R con Calor 100 | Rojo blanco | 8 s: cada puñetazo explota y nada lo empuja. Después se enfría y va lento 3 s |
| Pasiva | Calor | Sube al recibir, bloquear y acertar. Con 40 pega un 30 % más y con 80 un 60 % |

Vida 180, defensa 35 y un 15 % más lento. Cambiar de personaje conserva la fracción de vida: no cura.

**Salto:** uno solo, mantenido. El impulso crece mientras se pulsa (`SaltoBase`, `SaltoCrece`, `SaltoDura`) y llega casi tan alto como el doble salto de Filo. Sale solo de `JumpKeyHoldTime`, así el servidor y las correcciones repiten el mismo salto.

**Patrulla online:** el anfitrión decide daño, bloqueos y Calor, y los cuenta en `AExploradorVeta::Brasa` (`FBrasaRed`). Los gestos y efectos viajan en `FTrazoVado`, como los de Vado y Giro. Una pulsación corta del invitado cuenta aunque llegue y se suelte dentro de un mismo cuadro del anfitrión (`AExploradorVeta::Pulsadas`); vale para todos los personajes.

## Pruebas

- `-PruebaInterfaz -PruebaBrasa -UserDir=<perfil nuevo>`: `BRASA_QA_FIN ok=1` y fotos `interfaz_B*`.
- `-BrasaRedQA -UserDir=<perfil>` en dos procesos, uno con `?ClaseVeta=Brasa`: `BRASA_RED_FIN ok=1` en los dos. Con `-BrasaRedInvitado` actúa el invitado. Las dos partidas necesitan `-SinMenu`, el anfitrión `-ClaveVeta=<clave>` y el invitado `?Clave=<clave>`. Retraso simulado: `-PktLag=60`.
- Fotos: [Arte/Brasa/Fotos](../Arte/Brasa/Fotos).

Los enemigos pueden caminar a través de la puerta plantada: solo detiene golpes y disparos, no estorba su camino.
