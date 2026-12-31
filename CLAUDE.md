# CLAUDE.md: Juego de Jean y Erick

Guía para Claude (y para quien llegue nuevo) sobre este repositorio. Escribe y responde en **español**.
El proyecto es de dos desarrolladores, Fred y Jean, que trabajan juntos con Claude.

## Nombres (27 de diciembre de 2026)

| Qué es | Español | Inglés |
|---|---|---|
| El juego | Suspicious Goods | Suspicious Goods |
| El planeta de las minas (antes Veta-9) | Nadir | Nadir |
| La mina de ese planeta | Mina Tragahombres | Hungry Hollow |
| Donde está la tienda (antes Puerto Madera) | Puerto Dudoso | Port Dubious |

"Suspicious Goods" lo puso Jean. Los otros tres son propuestas que él puede cambiar. En la documentación anterior, los
comandos, los registros, los guardados y los nombres internos (`RedVeta`, `ValidarVeta`, `VETA5`...) siguen diciendo Veta: no
se renombran para no romper partidas ni pruebas. Lo que ve el jugador usa siempre los nombres nuevos.

**Todo texto visible sale en los dos idiomas.** Una frase fija necesita su fila en `TextosEN.inl` y pasar por `IdiomaJE::Tr` o
`IdiomaJE::Texto`; una con números usa `JE_FORMATO`. Las letras modeladas de los letreros van en mallas aparte por idioma
(`Arte/Restaurante`). Comprueba con `python -X utf8 Tools/RevisarIngles.py` y, en el juego, con
`-IdiomaEN -RevisarIdioma -UserDir=<perfil>`: cada texto que se ve queda en el registro como `IDIOMA_VISTO`.

## Qué juego es

Juego cooperativo en tercera persona hecho en **Unreal Engine 5.9 con C++**. Proyecto: `JeanErick`
(la raíz del repo es la carpeta de `JeanErick.uproject`).

- **Ambientación decidida:** "Bioprospectores" (sci-fi): una tripulación con nave en órbita viaja a planetas
  con su propia ecología, captura o mata criaturas y saca materiales. El juego se llama **Suspicious Goods**.
- **Tono:** comedia + terror en los planetas; la tienda y la nave son acogedoras, sin terror.
- **Inspiración:** mezcla original de Lethal Company, Risk of Rain 2, Zombie Catcher, Moonlighter y algo de
  Monster Hunter. **No se copian nombres, personajes, arte ni niveles de esos juegos.**
- **Estilo visual:** estilizado, más cerca de Risk of Rain 2. Materiales creíbles (madera, cemento, faroles).
- **Jugadores:** [dúo local experimental en Nadir](Docs/DuoVeta.md) con F8, teclado y mando. [Patrulla online nativa para dos PC](Docs/RedVeta.md) con JugarOnline.cmd. El cooperativo para cuatro sigue pendiente.
- **Bucle:** expedición a un planeta (capturar o matar criaturas, conseguir materiales) → volver a la nave →
  vender en la tienda a clientes NPC (exhibidores + mostrador) → cumplir la cuota de dinero → mejorar.
  Tablero de contratos con encargos de clientes NPC (recolectar, cazar, matar X, captura limpia).
- **Tienda y base están separadas:** la tienda vende a NPC; la nave es la base personal (terminal de mejoras,
  casillero, soporte de armadura, estante de armas).
- **Planetas pedidos:** minas, mazmorras, ciber, espacio, apocalíptico, alienígenas, zombis, radiactivo.
  Nadir (minas) y [Saldo Final](Docs/SaldoFinal.md) (zombis, PROVISIONAL) son jugables. Los demás destinos quedan pendientes.
- **Personajes:** cada uno con 2-3 habilidades de ataque, una de movimiento y una pasiva que ayuda al equipo.
  Hay dos personajes. **Filo** (espadachín veloz con katana): pasiva *Instinto* (aviso de ataque), combo de 3
  cortes (el 3º aturde), *Paso fantasma* (aparece detrás del objetivo, corta y lo aturde), *Guardia de acero*
  (parry/contraataque) y *Círculo de filos* (zona que corta a quien entra). Propuesta para la segunda:
  Rastreadora (pasiva: ver huellas).
- **Combate:** objetivo ≈ 85% Risk of Rain 2 + 15% Monster Hunter. Ataques ligeros/pesados, combos,
  cancelaciones, carga, picada aérea, enemigos que telegrafían, stagger. Poco hitstop y poca sacudida.

## Estado de la copia de Jean

- Abre JeanErick.uproject en la raíz de la copia de OneDrive/Documents/GitHub/Juego_De_Jean_Erick. Para las pruebas locales utiliza DirectX 11. Evita trabajar en la copia antigua del Escritorio.
- Personajes permite consultar los ataques de Filo y Archer antes de elegir desde el menú o la pausa. Las fichas en SelectorJE.inl muestran cifras base y las teclas configuradas. Shift corre, C activa la movilidad y R la especial. Q permite a Filo esquivar y a Archer alternar rayo y fuego. Archer usa daga en tierra y Cénit al mantener F en el aire hasta 5 s. El clic derecho lanza la bomba de humo. [Combate de Archer y pruebas](Docs/Archer.md). Las animaciones editables están en Arte/Ritmo. La capa de Archer, Cénit y el audio de habilidades se regeneran desde Arte/Archer/Tormenta. Arte/Umbral y Arte/Siro contienen el modelo, las armas y la animación. El contenido importado vive en Content/Personajes/Siro y Content/Distrito/Forja.
- ViajeNave y PlanetaMinas conectan la nave con Nadir. MonstruoPrueba incluye Acechador, Fundidor y Polilla. NaveTiendaBlockout y Forja.h construyen la tienda y su entorno. Conserva Arte/Forja, incluidos sus scripts y archivos editables.
- La selección se guarda en GameUserSettings.ini. La captura, cuota, catálogo definitivo y campaña cooperativa completa siguen pendientes. El estado de los comandos en el código tiene prioridad sobre las notas antiguas.

## Reglas del proyecto (respetarlas siempre)

1. **No subir nada a `main` sin el acuerdo de Fred y Jean.** Trabaja en una rama propia y abre un Pull Request.
   Tampoco hagas `push` sin que la persona con la que trabajas lo pida.
2. **El poder sale solo de los objetos de la partida.** Nada permanente sube el daño o las estadísticas: todo se
   pierde al morir fuera de entrenamiento o al empezar una partida nueva (`EmpezarPartida()`). Excepción decidida: las mejoras de
   utilidad de la nave (linterna, escáner, jaula) sí son permanentes.
3. **No inventes el catálogo final** de objetos, armas o enemigos. Lo que agregues para probar va marcado como
   **PRUEBA / PROVISIONAL**. El catálogo real lo deciden Fred y Jean.
4. **Nombres, arte y sonido originales.** Nada copiado de otros juegos.
5. **No rompas sistemas que ya funcionan.** Después de un cambio, compila y corre la prueba que corresponda.
6. **No editen el mismo mapa (`.umap`) ni el mismo `.uasset` al mismo tiempo:** Git no puede juntar binarios.
   Avísense antes de tocar un nivel o un asset compartido.
7. **Decisiones de diseño grandes** (que cambien el objetivo del juego) se consultan, no se asumen.

## Cómo está organizado el código

```
Source/JeanErick/              Módulo del juego (archivos sueltos, sin Public/Private). Macro: JEANERICK_API
  NaveTiendaBlockout.*         Actor central: arma la nave-tienda y al empezar crea NaveBase, la sala de
                               entrenamiento, el empleado, y le agrega UKitFilo al jugador. Maneja la tecla E.
  NaveBase.*                   Nave/base del jugador: bahía de mejoras (6 ranuras), casillero, equipo.
  TerminalNave.*               Terminal en Slate: pestañas RUMBO / MEJORAS / CONSOLA.
  ClienteNave.*, MuestraVendible.*   Clientes NPC y objetos vendibles (prueba).
  KitFilo.*                    Personaje Filo: habilidades, HUD y las pruebas automáticas.
  MovimientoFilo.*             Movimiento estilo RoR2 (mira hacia la cámara, sprint con Ctrl/L3).
  FiloAnimInstance.*, AnimNode_BloqueoPies.*   Animación de Filo y bloqueo de pies.
  MonstruoPrueba.*             Monstruo de PRUEBA (hijo de AEnemigoJE).
  SalaEntrenamiento.*          Sala de entrenamiento.
  Sistema/                     Base común sobre GAS. LEE Sistema/LEEME.md antes de tocarla.
    AtributosJE                Atributos GAS (Vida, Defensa, MultDano, críticos, velocidades, topes...).
    DanoJE                     FInfoDanoJE, IObjetivoDanoJE, ULibreriaCombateJE (cálculo y aplicación de daño).
    DatosJE                    Data Assets: reliquias, cartas, pasivas, habilidades, armas, personajes.
    ComponenteProgresionJE     Única lógica de objetos: adquirir, apilar, sinergias, activaciones por evento.
    ComponenteCombateJE, SubsistemaCombateJE   Combate por armas (pasos de ataque, cancelaciones, feedback).
    EnemigoJE                  Lógica de todos los enemigos (UDatosEnemigoJE + AEnemigoJE).
    PartidaJE                  Lo ganado en la partida; se borra al morir fuera de entrenamiento.
    EquipoJE                   Arma y armadura visibles (leader pose), una pieza por ranura.
    MejorasNaveJE              Catálogo de mejoras de la nave.
    EtiquetasJE                Gameplay Tags nativas (Evento.*, Ataque.*, Estado.*, ...).
  Variant_Combat/, Variant_Platforming/, Variant_SideScrolling/   Plantillas de Epic (no son del juego).
Source/JeanErickHerramientas/  Módulo de editor (UncookedOnly): nodo de AnimGraph y constructor de anims de Filo.
Tools/*.py                     Scripts de Python del editor para importar arte y crear assets.
Arte/                          Fuentes: Blender (Filo.blend + scripts .py), FBX, texturas y sonidos .wav.
Content/                       Assets de Unreal (por Git LFS).
Config/                        DefaultGame.ini define qué Data Assets se escanean en /Game/Datos.
```

Ideas clave:

- **Todo es data-driven.** Un objeto, arma, enemigo o mejora nueva es un **Data Asset** en `Content/Datos/`
  (`/Game/Datos`), no código nuevo. Los tipos escaneados están en `Config/DefaultGame.ini`.
- **UI en C++ + Slate**, sin UMG ni Blueprints propios (salvo los de la plantilla ThirdPerson).
- La katana en juego sale de `/Game/Datos/Armas/DA_Katana_Filo`. Si cambias `UKitFilo::LlenarKatana`, corre
  `Tools/ActualizarKatana.py` (pisa los ajustes manuales del asset).
- Cancelaciones: la única tabla es `UComponenteCombateJE::PuedeCancelarCon`.
- Mapa por defecto: `/Game/ThirdPerson/Lvl_ThirdPerson`.
- Plugins: GameplayAbilities, StateTree, GameplayStateTree, ModelingToolsEditorMode.

## Preparar el entorno

1. **Unreal Engine 5.9** (Epic Games Launcher).
2. **Visual Studio 2022** con los componentes de `.vsconfig` (Desarrollo de escritorio con C++, Desarrollo de
   juegos con C++, Windows 11 SDK). Al abrir el repo, VS ofrece instalar lo que falte.
3. **Git + Git LFS:**
   ```
   git lfs install
   git clone https://github.com/ErickCarrero/Juego_De_Jean_Erick.git
   ```
   Si después de clonar los `.uasset` pesan unos pocos bytes, falta `git lfs pull`.
4. No pongas el proyecto dentro de OneDrive (rompe la compilación y los archivos de LFS).

## Compilar

Con Unreal cerrado. Desde la carpeta del `.uproject` (ajusta la ruta del motor si está en otro lugar):

```
"C:\Users\jeank\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" JeanErickEditor Win64 Development -Project="%CD%\JeanErick.uproject" -WaitMutex
```

Tiene que terminar en `Result: Succeeded`. También sirve: clic derecho en `JeanErick.uproject` >
*Generate Visual Studio project files* y compilar `JeanErickEditor Win64 Development` desde VS o VS Code.

Notas de UE 5.9: `USceneCaptureComponent::UpdateShowFlags` es protegido (usa `SetShowFlagSettings`).

## Pruebas automáticas (línea de comandos)

Se lanzan con el juego sin editor; hacen una rutina fija, escriben líneas en el log
(`Saved/Logs/JeanErick.log`) y se cierran solas:

```
"C:\Users\jeank\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\JeanErick.uproject" -game -dx11 <PRUEBA>
```

| Parámetro | Qué prueba | Qué mirar en el log |
|---|---|---|
| `-PruebaFilo` | Camina, corre, frena, gira, salta, esquiva y ataca; estado de la animación y patinaje de pies | `PRUEBA_*` |
| `-PruebaCombate -Build=base\|dano\|ritmo\|movilidad\|todo` | Monstruo delante, objetos de la build, ronda de 14 s | `BUILD_RESUMEN`, `ENEMIGO_GOLPE`, `FEEDBACK`, `COMBATE_PRUEBA_*` |
| `-PruebaPicada` | Picada aérea encima, en el borde y al lado del monstruo | `PICADA_*` |
| `-PruebaEquipo` | Fotos del equipo visible | `EQUIPO_PRUEBA_*`, fotos en `Saved/Vistas` |
| `-PruebaVistas` | Fotos de Filo | `Saved/Vistas` |
| `-FotosNave -windowed -ResX=1920 -ResY=1080` | Capturas de la nave | fotos en `Saved/FotosNave` |
| `-PruebaInterfaz -PruebaArcher` | Archer, disparos y habilidades | PRUEBA_ARCHER_FIN, Saved/Vistas/interfaz_A* |
| `-PruebaVistas -PruebaBlink -ArcherQA` | Blink de Archer (sin `-ArcherQA`, doble salto de Filo) | `BLINK_PRUEBA`, ok=1 |
| `-PruebaVistas -PruebaAgarre -ArcherQA` | Cómo sujeta Archer el arco, 19 poses y 4 vistas | fotos `agarre_*` en `Saved/Vistas` |
| `-PruebaInterfaz` | Menús, pausa y reinicio | INTERFAZ_FIN |
| `-FotosViaje` | Viaje y Veta-9 | Saved/FotosNave |
| `-FotosNave -FotosDistrito` | Forja, cabina y sala | DISTRITO_FOTOS_FIN |
| `-PruebaInterfaz -PruebaPulido -EsperaReal` | Espera 121 s, tres muertes por zona, cámara, Shift y objetos | PULIDO_FIN, 12 registros ok=1, Saved/Vistas/interfaz_P* |
| `-SinMenu -PruebaCierre` | Cuota fallida, final de Veta-9, jaulas y texto grande | `CIERRE_*`, fotos en `Saved/FotosNave` |
| `-PruebaPartida -UserDir=<perfil nuevo>` | Vuelta completa con teclas reales: menú, subir a la nave, Veta-9, muestra, regreso, venta. **Obligatoria antes de entregar una versión**. `-PartidaMando` la juega solo con mando | `PARTIDA_FIN ok=1`, fotos en `Saved/Partida` |
| `-SinMenu -PruebaRegreso -UserDir=<perfil nuevo>` | Segunda bajada al planeta (se reparte de nuevo una sola vez) y aviso al despegar con carga en la carretilla | `REGRESO_QA`, `REGRESO_FIN ok=1` |
| `-SinMenu -PruebaSaldo -UserDir=<perfil nuevo>` | [Saldo Final](Docs/SaldoFinal.md) completo: mapa, linternas, ofertas, maniquíes, Gerente, captura, regreso y venta. `-SoloFotos` para las vistas. En patrulla, `-RedQA -RedAPieQA -RedSaldoQA` en los dos equipos | `SALDO_FIN ok=1`, `SALDO_RED_FIN ok=1`, fotos en `Saved/Saldo` |
| `-PruebaContacto` | Medición de contacto | Revisar log y terminar manualmente si procede |
| `-PruebaInterfaz -PruebaCuerpo -CuerpoPersonaje=0..4 -UserDir=<perfil>` | [Mecánica del cuerpo](Docs/MecanicaCuerpo.md): andar, rampa, caídas, ataques, golpe y muerte | `CUERPO_FIN`, CSV en Saved/Cuerpo |

Regla: después de cada cambio, compila y corre al menos la prueba del sistema que tocaste
(`-PruebaFilo` es la básica). Lo que una prueba automática no cubre (sensación, cámara), pídeselo al humano
que lo pruebe a mano con Play.

Scripts de Python del editor (commandlet): pasa `-script` con la **ruta completa**; con ruta relativa lo busca
en la carpeta del motor.

## Arte y assets

- Filo se hace en Blender (`Arte/Filo/*.py` generan malla, rig, anims, equipo y efectos) y se importa con
  `Tools/Importar*.py`. `SKM_Filo` usa una textura horneada con un solo material (`M_Filo`).
- Sonidos: `Arte/Sonidos/Combate` → `/Game/Audio/Combate` (`Tools/ImportarCombate.py`),
  `Arte/Sonidos/Nave` → `/Game/Audio/Nave` (`Tools/ImportarNave.py`). Sin ellos el juego funciona en silencio.
- Equipo de PRUEBA en `/Game/Personajes/Filo/Equipo` (`Tools/ImportarEquipoFilo.py`).

## Pendiente / abierto

- Multijugador (replicación) no está hecho; los atributos ya son replicables.
- Captura de monstruos, más planetas y el catálogo final de objetos: pendientes de diseño.
- Fallar la cuota: ¿game over o pago parcial? Sin decidir.
- La cinta del pelo de Filo atraviesa el casco de PRUEBA.
- La picada aérea casi nunca cae justo encima del monstruo en la prueba automática (se mueve); probarla a mano.
- Las carpetas `Variant_*` son de la plantilla de Epic; se pueden borrar más adelante si nadie las usa.

Más detalle del sistema de combate, enemigos, mejoras, partida y equipo: `Source/JeanErick/Sistema/LEEME.md`.


## Pulido de partida y audio

El reloj de dificultad solo avanza en la expedición a Veta-9. La sala de entrenamiento conserva el Shift y el inventario. La cámara vuelve a mirar hacia el interior de cada zona. Para ajustar protección y turnos consulta `Source/JeanErick/Sistema/LEEME.md`.

`AudioJE` reproduce el banco Pulido. Los WAV y los recursos importados están en Git LFS. Tras cambiar de rama, ejecuta `git lfs pull` antes de compilar JeanErickEditor Win64 Development. Para probar la rama usa el motor 5.9 con `-game -dx11`. No hace falta volver a importar. Música tiene control independiente preparado para la banda sonora futura.

## Bioprospectores · 17 de diciembre de 2026

Consultar [el estado de integración](Docs/Bioprospectores.md) y [las pruebas](Source/JeanErick/Sistema/LEEME.md). Archer mantiene la carga hasta soltar. En la mina hay captura, recursos vendibles y cuota por ciclo. Los modelos activos de Siro son anteriores al paquete Veta34. Mantener el aspecto de Filo.

## Revisión visual del 18 de diciembre de 2026

Consultar [la guía V0](Arte/Guia-arte.md) y [las pruebas](Arte/V0/LEEME.md) antes de sustituir componentes. Revisar las rutas activas de Forja y Minas y conservar las colisiones ocultas. V1 usa [fauna orgánica](Arte/Enemigos/LEEME.md), 21 secuencias a 60 fps y recursos en Content/Fauna. Mantener el abdomen del Fundidor biológico y los enganches de élite independientes. Archer emplea [Bomba de humo](Arte/Humo/LEEME.md) en M2, con lanzamiento en Blender y silueta local tramada. No reutilizar la parada anterior. Para captura y tiempos usar corridas independientes. FotosViaje se guarda en Saved/FotosViaje.

## Luces y materiales

[Luces y materiales](Docs/LucesYMateriales.md) resume el ruido procedural, el relieve, los reflejos planares, las sombras suaves y la luz bajo la piel. Tras cualquier importador que rehaga un material ejecuta `Tools/MejorarMateriales.py`. Compara los reflejos con `-SinEspejos`.

## Veta-9 · Colonia y pozo

La [capa visual industrial](Arte/Minas/Legado/LEEME.md) usa dieciséis mallas de Blender. La colisión permanece en las originales de Minas. Para comparar desde el jugador, usar `-ValidarVeta -FotosLegado` con un directorio de pruebas y añadir `-VetaOriginal` para ver la base.

## Veta-9 · Gruta del leviatán

[Nácar](Arte/Minas/Nacar/LEEME.md) monta nueve piezas de Blender sobre la colisión original de la gruta y conserva el agua y el recorrido. Comparación desde el jugador con `-ValidarVeta -FotosNacar`, añadiendo `-GrutaOriginal` para ver solo el cambio de la gruta. La importación de los LOD necesita `-ExecutePythonScript` con renderizado. Ejecutar `Inspeccion.py` tras regenerar para comparar el suelo visible con el de colisión en las tres franjas del cauce.

## Veta-9 · Centro de operaciones

[Faro](Arte/Minas/Faro/LEEME.md) añade doce mallas de Blender al observatorio sobre el pozo y sus pasarelas. Usar `-ValidarVeta -FotosFaro` en pruebas, con `-FaroOriginal` para la base y `-FaroArcher` para Archer. Ejecutar también `-PruebaOperaciones` y `-PruebaSondeo` por separado. Se conserva el monitor dinámico central. Las gráficas auxiliares son parte del decorado.

## Nave · Brújula

[Brújula](Arte/Brujula/LEEME.md) reemplaza la decoración del interior con trece mallas de Blender. La pantalla de mejoras, el holograma y la carga siguen a cargo de NaveBase. Para comparar el recorrido del jugador usa `-FotosNave -FotosBrujula`, con `-BrujulaOriginal` para la base o `-BrujulaArcher` para Archer. Revisa también `-FotosNave`, `-FotosNave -FotosDistrito` y `-FotosNave -FotosDistrito -FotosCarga` por separado. Los tres materiales requieren soporte de mallas instanciadas. Al regenerar comprueba `BRUJULA_IMPORT_OK` y los once LOD de distancia.

## Nave · Alisio

[Alisio](Arte/Alisio/LEEME.md) cubre el exterior, el salto y la dársena de Veta-9. Conserva los pivotes y las colisiones originales. Revisa `-FotosViaje -ViajePacifico` y añade `-FotosAlisio` para el recorrido corto. Usa `-AlisioOriginal` de referencia y `-AlisioArcher` para el segundo personaje. Comprueba `ALISIO_IMPORT_OK`, ocho LOD y los registros con `Arte/Alisio/Pruebas.py`. En la prueba de carga y economía cooperativa, verificar tanto la salida como el regreso de los dos jugadores.

## Veta-9 · Remache

[Remache](Arte/Minas/Remache/LEEME.md) contiene el carro de expedición y las tolvas en Blender. Revisa `-ValidarVeta -FotosRemache` con un perfil de prueba, `-RemacheArcher` para Archer y `-RemacheOriginal` para comparar. Los cuatro depósitos siguen en las posiciones de Ferrocarril. Verifica `Posiciones.py --verificar` y las pruebas de tren, manillar, carga y regreso antes de reimportar los paquetes propios de Remache.

## Filo · Katana por tablas

[Katana](Arte/Katana/LEEME.md) contiene el combo de tres cortes, el dash en cuatro direcciones, el desvío, la reacción al daño, la carrera armada y los giros, con las tablas de cuadros de Fred. Revisa `-PruebaVistas -PruebaTablas` y `-PruebaVistas -PruebaAtaques`. Los clips anteriores siguen en uso en el corte atrás, la picada, el Círculo y Archer.

## Archer · Trazo

[Trazo](Arte/Archer/Trazo/LEEME.md) es el modelo activo de Archer, con el mismo acabado dibujado que Filo. Conserva el nombre SKM_EclipseViento y los huesos. Revisa `-PruebaVistas -PruebaModelo -ArcherQA` y `-PruebaVistas -PruebaCarrera -ArcherQA`. No vuelvas a importar la malla de Arte/Archer/Tormenta: pisaría este modelo.

## Restaurante · Plataforma y nave de reparto

[Restaurante](Arte/Restaurante/LEEME.md) separa la tienda de la nave: plataforma flotante, terraza, estacionamiento, autoservicio y nave de reparto oxidada en el muelle. El aspecto anterior es el nivel 1 y se compra (precios PROVISIONALES en `je.PrecioRestaurante` y `je.PrecioNave`); `je.NivelLocal` y `je.NivelNave` lo fuerzan. El autoservicio funciona también en patrulla. Usa `-TiendaSinPlataforma` para comparar y revisa `-FotosNave -RestauranteQA -UserDir=<perfil>`. [Espacio](Arte/Espacio/LEEME.md) es todo lo que rodea la plataforma (`EspacioJE`): planeta, estación, asteroides y cargueros.

## Restaurante · Visitas con auto

[Visitantes](Arte/Visitantes/LEEME.md) son los clientes que llegan en su auto volador, comen o compran y se van de espaldas al planeta (`VisitasJE`). Humanos, perros y gatos llevan mascarilla; las mascotas de otros mundos no. Revisa `-SinMenu -VisitasQA -Rapido=3 -UserDir=<perfil>` (`VISITAS_QA_FIN ok=1`) y `-SeguirVisita=<nombre>`.

## Cierre de la partida y versión para jugar

La cuota fallida y el final de Veta-9 muestran un resumen. Detalles y `-PruebaCierre` en [Sistema](Source/JeanErick/Sistema/LEEME.md). Si el código carga recursos con `LoadObject` desde una carpeta nueva de Content, añádela a `DirectoriesToAlwaysCook` en Config/DefaultGame.ini: sin eso el juego empaquetado sale sin ellos aunque en el editor se vean.

## Arañas · Aracnidas

[Aracnidas](Arte/Aracnidas/LEEME.md) es el modelo activo de Huso, Viuda y Nahra. El movimiento es procedural en `AracnidoVeta.cpp`; si cambias las medidas `PLANO` de Blender, cambia también `LeerPlano`. Revisa `-SinMenu -ValidarVeta -PruebaAracnidos -Casta=0|1|2` y compara con `-AracnidoOriginal`.

## Versión de doble clic que se actualiza sola

En el PC de Jean, la tarea de Windows "Suspicious Goods - Actualizar" corre `Tools/ActualizarJuego.ps1` cada 15 minutos: cuando `main` cambia, compila, empaqueta, juega `-PruebaPartida` y solo entonces cambia `JuegoVeta9-Prueba\Windows`. Guarda una copia en `Anterior`. Espera si el juego está abierto, si el turno de las notas no está libre o si hay otro empaquetado. Trabaja en `C:\Users\jeank\SuspiciousGoodsUpdater`: mira `actualizador.log`, crea `PAUSA.txt` para pausarla y no toques la carpeta del juego mientras exista `OCUPADO.txt`. Si cambias el script, vuelve a correrlo con `-Instalar`.

## Vado · tercer personaje

[Vado](Docs/Vado.md) explica el concepto, las habilidades y qué falta (PROVISIONAL). El aspecto válido es `Arte/Vado/Vado_lamina.jpg`.

## Saldo Final · segundo mundo

[Saldo Final](Docs/SaldoFinal.md) es el centro comercial abandonado del planeta Ganga (PROVISIONAL). Todo planeta nuevo hereda de `APlanetaJE`; en patrulla usa `Suelo()` y no `Mina`. El arte sale de [Arte/SaldoFinal](Arte/SaldoFinal/LEEME.md).

## Notas compartidas entre las IA

Antes de cada cambio lee `NOTAS-IA.md`, en la rama `claude/project-thread-dv8css`, y respeta las partes ocupadas. Al terminar, anota en tu sección qué cambió, por qué, qué probaste y qué falta (pedido por Jean y por Fred).
