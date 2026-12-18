# Veta-9 · El botín de Nahra

![Cinco trofeos de la Sima](Botin.png)

## Cómo probar la decisión

Derrota a Nahra y recoge el botín con E. Aparecen una pieza de equipo al azar entre tres y una muestra entre dos, con probabilidades iguales dentro de cada grupo. Cada recompensa ocupa un espacio físico. El Colmillo requiere dos manos. Usa el casillero para transportar ambas. Sal con la carga y llévala al mostrador de ventas de Puerto Madera. Con una pieza en la mano, E vende y suma el importe a la cuota. Y incorpora la pieza al arsenal del personaje. La venta consume la copia. Conservarla desbloquea la pieza sin pagar créditos. Si ya usas otra en la misma ranura, cámbiala en Pausa → Arsenal. No se puede convertir una pieza desbloqueada de nuevo en mercancía. Las copias repetidas se pueden vender, poner a la venta en los expositores o guardar como carga.

| Recompensa | Venta base en cr | Al conservar |
| --- | ---: | --- |
| Colmillo de Nahra | 340 | +20 % de daño. Un golpe directo suma una dosis, hasta tres por enemigo. Cada dosis hace 3 de daño cada 0,75 s durante cuatro pulsos. Otro impacto renueva la duración. Archer conserva el arco y la daga, lleva el Colmillo en la cintura y aplica el veneno con sus ataques. |
| Coraza de la Matriarca | 315 | +24 defensa y 60 % menos de daño por veneno antes de aplicar defensa. Sustituye a la coraza de quitina. |
| Corazón de la Sima | 365 | Artefacto que invoca dos crías en torno al objetivo. La camada da cuatro mordidas de 12 de daño cada una, con 8 s de recarga. Desaparece si muere el objetivo. |
| Glándula venenosa | 245 | Material de venta. |
| Huevo de Nahra | 185 | Espécimen vivo compatible con las jaulas. |

**Balance PROVISIONAL.** La cuota inicial es de 300 cr. Conservar la pieza exige complementar la venta de la muestra con otros ingresos para cubrirla. El precio en el mostrador usa el valor actual del ejemplar.

## Equipo e inventario

Durante el combate, el HUD muestra la mayor cantidad de dosis activas en un mismo blanco y la recarga de la camada. TAB muestra las piezas equipadas, con una ranura nueva para el artefacto. El armero de la nave alterna las espadas y el maniquí cambia el conjunto. Las nueve piezas anteriores conservan sus índices. El Aguijón legendario amplifica el daño de habilidades un 20 % adicional. Las llaves mantienen sus propias categorías.

## Arquitectura y cooperativo

- El catálogo de recompensas está en Sistema/BotinNahra.h. La muerte con autoridad genera dos muestras registradas en RecursosVeta. Colmillo y Coraza conservan los índices 7 y 8. El artefacto usa el 9. No se han cambiado los índices publicados ni el valor serializado de Única.
- Las dosis y la recarga pertenecen al componente del atacante. Los pulsos secundarios carecen de etiqueta de ataque y no vuelven a aplicar veneno o invocar otra camada. La muerte del portador cancela los efectos activos. Las crías son una invocación visual ligada al objetivo, sin navegación autónoma.
- Todavía es un juego local. Para cooperativo, sustituir la única Cargada de la tienda por carga por jugador, validar distancia, propietario y transacción en servidor, replicar el inventario y mover el guardado de GGameUserSettingsIni al perfil correspondiente. La mercancía sigue usando nombres en MercanciaV1. Antes de localizar los nombres, migrar a identificadores estables con lectura de la versión anterior. Consolidar arsenal y mercancía en una transacción persistente.
- La progresión permanente y las mejoras de nave de la fase siguiente quedan separadas de este balance. Los precios no se han probado durante una campaña completa.

## Arte y pruebas

Desde la raíz, con Blender 5.3 y Git LFS. Trabajar en directorios nuevos para preservar cambios manuales.

```powershell
blender -b --python-exit-code 1 -P Arte/BotinNahra/Botin.py -- "$PWD" "$PWD/Saved/RevisionBotin"
blender -b Saved/RevisionBotin/Botin.blend --python-exit-code 1 -P Arte/BotinNahra/Iconos.py -- "$PWD/Saved/RevisionIconos"
```

Las mallas usan los atlas de Fauna y el rig de Filo. El generador comprueba los 106 huesos, los grupos y los pesos. En el personaje se conservan los modelos del Colmillo y la Coraza de Arte/Filo. Sus variantes esqueléticas de esta carpeta quedan como alternativas de estudio. El Corazón usa SKM_Corazon. Las cinco mallas de carga incluyen LOD1. Tras revisar los renders, copiar las fuentes aprobadas al directorio del importador. ImportarBotin.py e ImportarIconos.py se ejecutan con UnrealEditor-Cmd y -ExecutePythonScript, DX11 y RenderOffscreen. Escriben en /Game/BotinNahra. Comprobar BOTIN_IMPORT_OK e ICONOS_BOTIN_OK.

Para reproducir las pruebas, usar un UserDir aislado y -game -SinMenu -PruebaBotinNahra -UseFixedTimeStep -FPS=60. Añadir -BotinArcher para Archer. La prueba crea una matriarca de control en el puerto, simula daño letal dos veces, comprueba dos objetos, guarda y recupera la pieza, ejecuta la decisión de conservar y la venta, y prueba dos impactos. Buscar NAHRA_INVENTARIO ok=1, NAHRA_PODERES ok=1 y NAHRA_FIN. Esta prueba no recorre la Sima completa.

Para probar la venta con el teclado, usar -SinMenu -PruebaMostradorNahra con los mismos ajustes de tiempo. Simula Y al conservar, Y con el duplicado y E al vender. Comprobar MOSTRADOR_Y, MOSTRADOR_DUP y MOSTRADOR_E con ok=1. Usar -Pacifico con -PruebaEquipo, porque ese escenario de rotación de cámara comparte zona con los enemigos de Veta-9.

[Inventario de Filo](Juego/Filo.png) · [Inventario de Archer](Juego/Archer.png) · [Decisión en caja](Juego/Decidir.png)
[Arsenal](Juego/Arsenal.png)
