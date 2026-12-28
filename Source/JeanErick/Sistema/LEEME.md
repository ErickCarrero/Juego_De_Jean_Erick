# Sistema: GAS, daño y progresión

Base común del juego sobre **Gameplay Ability System (GAS)**. Todo es *data-driven*: un objeto nuevo es un
Data Asset en `Content/Datos/`, no código nuevo.

| Archivo | Qué es |
|---|---|
| `AtributosJE` | Atributos: Vida, VidaMax, Regeneracion, Defensa, MultDano, ProbCritico, MultCritico, VelocidadAtaque, VelocidadMov, MultSalto, ReduccionEnfriamiento (+ DanoEntrante como meta-atributo). Replicados. |
| `DanoJE` | `FInfoDanoJE` (un golpe), interfaz `IObjetivoDanoJE` (lo que puede recibir golpes) y `ULibreriaCombateJE` (calcular daño con multiplicador y crítico, aplicarlo y avisar eventos). |
| `DatosJE` | Data Assets: `UDatosReliquiaJE`, `UDatosCartaJE`, `UDatosPasivaJE`, `UDatosHabilidadJE`, `UDatosArmaJE`, `UDatosPersonajeJE`. Rareza, sinergias, restricciones, activaciones. |
| `ComponenteProgresionJE` | La única lógica de objetos: adquirir, quitar, apilar copias, sinergias, activaciones por evento y elegir al azar por rareza. |
| `EtiquetasJE` | Gameplay Tags nativas: `Evento.*`, `Ataque.*`, `Personaje.*`, `Estado.*`, `Elemento.*`. |

## Crear una reliquia (ejemplo: +15% de daño)

1. Content Browser > carpeta `Content/Datos/Reliquias` (créala si no está).
2. Clic derecho > Miscellaneous > Data Asset > `DatosReliquiaJE`. Nombre: `DA_Reliquia_PiedraAfilar`.
3. Ábrelo: Nombre, Descripción, Rareza, Icono.
4. En **Modificadores** agrega uno: Atributo `AtributosJE.MultDano`, Valor `0.15`.
5. Listo: `ComponenteProgresionJE->Adquirir(...)` la aplica, cada copia suma otro 15%, y `ElegirAlAzar("Reliquia", ...)` ya la puede sacar.

Efectos especiales ("al matar, explota"): crea un Blueprint hijo de `EfectoObjetoJE`, implementa **Activar** y ponlo en
**Activaciones** con el evento `Evento.Matar`, la probabilidad y el enfriamiento.

Las carpetas que se escanean están en `Config/DefaultGame.ini` (`/Game/Datos`).

## Combate por armas (`ComponenteCombateJE`, `SubsistemaCombateJE`)

- Un arma es un `DatosArmaJE` (`Content/Datos/Armas/`). Cada ataque (`FPasoAtaqueJE`) tiene montaje y sección,
  tiempos en segundos de animación (efecto, inicio y fin del golpe, cancelable, duración), daño, alcance, arco,
  aturdir, empuje, avance o retroceso, carga y su impacto (sonido, partículas, sacudida, pausa de golpe).
- Fases: anticipación, golpe (busca objetivos, cada uno una vez) y recuperación. Desde "Cancelable" se encadena;
  lo que se aprieta antes queda guardado 0,4 s y sale solo. Esquivar espera a que terminen los cuadros del golpe.
- Series: combo ligero, pesado (mantener para cargar), aéreo (picada: golpea al tocar el piso, al caer encima de un monstruo o si algo la frena; espera 1.5 s como mucho y rebota afuera del monstruo) y "atrás" (atrás + clic).
- La velocidad de ataque es `Velocidad del paso × VelocidadAtaque del arma × atributo VelocidadAtaque`.
- Los enemigos se registran en `SubsistemaCombateJE` y reciben golpes por `IObjetivoDanoJE`.
- `Tools/ImportarCombate.py` importa los sonidos (`Arte/Sonidos/Combate`) y crea `DA_Katana_Filo` para ajustarla
  en el editor sin compilar.
- Recuperacion: `Cancelable` (encadenar), `SalidaMovimiento` (mover el control suelta el ataque) y `Duracion`
  (fin); al soltar antes del final la animacion se mezcla en `MezclaSalida` segundos.
- Cancelaciones: `UComponenteCombateJE::PuedeCancelarCon` es la unica tabla (en el golpe nada corta; en
  anticipacion, carga y recuperacion temprana solo esquivar; desde `Cancelable` todo). Lo apretado antes de
  tiempo espera `TiempoBuffer` (0.3 s); en Filo, `UKitFilo::AccionGuardada` guarda ataques y habilidades.
- Habilidades de Filo: su enfriamiento usa `ReduccionEnfriamiento` (`UKitFilo::Enfriamiento`), avisan
  `Evento.UsarHabilidad` (para objetos que reaccionen) y el Paso fantasma con objetivo abre combo (`ContinuarCombo`).
- Mantener el ataque ligero de Filo encadena cortes en la primera ventana válida. Soltar evita el siguiente corte automático. El ataque explícito conserva su cola y la esquiva tiene prioridad. En carrera, los cortes dejan que el tren inferior siga el ciclo de locomoción.
- Sin enemigo seleccionado, Paso fantasma usa la dirección del control o el frente de la cámara. Recorre unos 6 m en 0,2 s si hay espacio y consume la misma recarga. No inflige daño en este modo.
- Para medir el combo en carrera, el salto y la colisión del paso contra una pared, ejecutar `-game -SinMenu -PruebaCombate -PruebaFluidez -usefixedtimestep -fps=60` con un perfil de prueba. Comparar `FLUIDEZ paso` a 30, 60 y 120 FPS y comprobar `FLUIDEZ soltar=1` y `FLUIDEZ muro=1`. Las seis capturas se guardan en Vistas.
- Feedback: `IntensidadSacudida` (0.6), `SacudidaMaxima` (3 cm) y `PausaMaxima` (0.09 s) en el componente de
  combate limitan todas las sacudidas y pausas. Los enemigos reaccionan a cada golpe con
  `AEnemigoJE::DesplazamientoGolpe/LadeoGolpe` (se van hacia atras y se ladean, mas en los pesados).
- Prueba de combate: `UnrealEditor.exe JeanErick.uproject -game -PruebaCombate -Build=base|dano|ritmo|movilidad|todo`
- Prueba de la picada: `UnrealEditor.exe JeanErick.uproject -game -PruebaPicada` (picada encima, en el borde y al lado del monstruo; después esquiva y ataca; líneas PICADA_*).
  pone un monstruo delante, da los objetos de la build, hace una ronda fija de 14 s (combo, fuerte, Paso, Circulo,
  combos) y anota `BUILD_RESUMEN` (dano por tipo, criticos, bajas), `ENEMIGO_GOLPE`, `FEEDBACK`; cierra sola.
- `Tools/ActualizarKatana.py` vuelve a llenar `DA_Katana_Filo` con `LlenarKatana` (pisa ajustes manuales).
- El combo ligero, el dash, el desvío y la reacción al daño de Filo salen de [las tablas de Arte/Katana](../../../Arte/Katana/LEEME.md). `bAvanceRaiz` en el paso de ataque cambia el avance por código por root motion.

## Enemigos (`EnemigoJE`)

- `DatosEnemigoJE` (`Content/Datos/Enemigos/`): nombre, tipo (Normal, Especial, Mini jefe, Jefe), vida, defensa,
  aguante y duración del stagger, resistencias a empuje y aturdir, velocidad, radios, pausa entre ataques,
  ataques y fases de jefe, malla y material.
- Cada ataque (`FAtaqueEnemigoJE`): forma (Frontal, Área, Embestida), distancia para usarlo, alcance, arco,
  telegrafía (segundos de aviso), daño, recuperación, enfriamiento, peso, fase mínima, si se puede bloquear y
  color del aviso.
- `AEnemigoJE` hace la lógica de todos: perseguir, telegrafiar (el cuerpo avisa y en el piso se dibuja la zona,
  que se llena hasta el golpe), atacar, recuperarse, stagger al romper el aguante (los pesados restan 50% más),
  knockback, aturdido, muerte y fases. Mini jefes y jefes muestran su barra arriba en la pantalla.
- Enemigo solo con datos: pon un `EnemigoJE` en el nivel y asígnale el Data Asset. Con cuerpo propio: clase hija
  que reescribe `ActualizarCuerpo` y los `Al...` (ver `AMonstruoPrueba`).

### Percepción, persecución y ajustes (`AjustesEnemigoJE`)

Cada enemigo tiene su propia vista (radio, ángulo, altura), oído, aviso a los demás, memoria, velocidad, ataques y territorio
en `UDatosEnemigoJE`. Si pierde de vista al jugador le sigue un momento, revisa el último lugar donde lo vio y después vuelve a casa.
Oye correr, avisa a sus vecinos y persigue a quien lo golpea. Valores PROVISIONALES.

**F7 en patrulla** usa las mismas pestañas para anfitrión e invitado durante las pruebas (`JE_PANEL_PRUEBAS`). Abrirlo en red no pausa ni congela la partida. Llaves, vuelo, velocidad, equipo y atributos afectan al solicitante. Congelar, vaciar el mapa, oleadas y pacífico afectan a todos. *Quitar mis llaves* borra el saldo personal completo en patrulla. El reloj del mundo y la edición persistente de enemigos quedan en solitario. En *Vuelo → Portal de Iria*, acércate al centro y usa E para despertar a la jefa. Para repetir la prueba en desarrollo, inicia anfitrión e invitado locales con perfiles desechables separados (`-UserDir=`), `-RedQA -IrisDuoQA` y la configuración habitual de patrulla. Busca `LAB_DUO` e `IRIS_DUO` en ambos registros. La prueba modifica el estado y cierra las instancias.

Panel de pruebas en solitario: **F7** lo abre a la derecha con los enemigos congelados; el jugador sigue moviéndose y *Congelar enemigos* los suelta. F7 alterna entre jugar y ajustar, Esc lo cierra. Los que saca el panel no reaparecen. En *Enemigos*:

1. Elige el enemigo y cambia un número con la rueda (Mayús ×10, Ctrl fino) o escribiéndolo. Vale al instante para los que ya están vivos.
2. *Ver los radios de todos los enemigos* dibuja lo que ven y oyen. *Quitar todos del mapa* los borra sin premio y corta las oleadas hasta la siguiente expedición (o hasta encender *Llegan enemigos nuevos a la mina*).
3. *Guardar en el juego* escribe solo lo que cambió en `Config/DefaultEnemigos.ini`, que todas las copias leen al arrancar.
   Para que le llegue al equipo hay que subir ese archivo con Git.
   En la versión de doble clic se guarda en esa PC, en `Saved/Enemigos.ini` de la carpeta del jugador.
4. **Envío automático** (`[JeanErick.Equipo] EnviarAjustes=True` en `DefaultGame.ini`; encendido el 27-dic-2026 con el acuerdo de Erick y Jean):
   Guardar también manda esos números, y nada más, a `RamaAjustes` con `Tools/EnviarAjustes.ps1`. No toca la carpeta de trabajo ni fuerza nada.
   El panel dice si llegaron. Si otra persona cambió el mismo número se conserva el suyo y se avisa; sin conexión se reintenta al abrir el panel
   (`Saved/AjustesPorEnviar.txt`). La versión de doble clic usa la carpeta del proyecto apuntada en `%USERPROFILE%\.jeanerick-proyecto`, que
   escribe el juego de desarrollo al abrir el panel; en una PC sin ella dice que quedó solo ahí.
   Prueba con un remoto de práctica: `-PruebaInterfaz -PruebaEnvio -UserDir= -AjustesEnemigos= -RepoAjustes=` y buscar `ENVIO_QA`.

El panel también está en la versión de doble clic mientras el juego está en desarrollo. Se quita antes de publicar con
`JE_PANEL_PRUEBAS=0` en `JeanErick.Build.cs`.

### Dificultad (`DificultadJE`)

Los datos de los enemigos son los de **Normal**. `FDificultadJE` es una fila de multiplicadores (vida, daño, aviso, pausa, respiro del grupo, proyectil,
puntería, crecimiento por nivel y oleadas); un modo nuevo es otra fila en `DificultadJE.cpp` y el menú lo muestra solo.
Hoy hay *Tranquila*, *Normal* y *Dura* (parecida a la dificultad anterior). Nombres, frases y números PROVISIONALES.

Se elige al pulsar **Jugar**; queda marcada la última usada. Reiniciar la conserva y para cambiarla se vuelve al menú principal.
En patrulla la elige el anfitrión (menú Multijugador o `JugarOnline.cmd`): viaja como `?Dificultad=` y llega al invitado por
`AExploradorVeta::DificultadRed`. El HUD y los resúmenes de cierre muestran la que está en uso.
Para probar sin menú: `je.Dificultad 0|1|2` (o `-dpcvars=je.Dificultad=2`); `-1` vuelve a la elegida.
Prueba: `-PruebaInterfaz -PruebaDificultad -UserDir=<perfil>` y buscar `DIFICULTAD_FIN ok=1`.

Medirla: `-SinMenu -PruebaPelea [-PeleaArcher] [-PeleaTorpe] [-PeleaNivel=N] [-PeleaParte=1|2] -UseFixedTimeStep -FPS=60 -UserDir=<perfil>`
hace peleas con el equipo inicial y un jugador simulado que falla. Leer `PELEA_RESUMEN`; sirve para comparar, no sustituye jugar. No usar `-nullrhi`: sin animación los golpes de Filo no cuadran.
Contra Iria (`-PeleaParte=3`) Filo usa también la guardia y el Paso fantasma, y sale del pulso si vio el aviso; `-PeleaBasica` vuelve al jugador que solo corta y esquiva. `-PeleaDefensa=N` prueba otra defensa.

**Filo contra Iria (27-dic, PROVISIONAL).** Con sus tres números del panel intactos, Filo ganaba 1 de 8 peleas y Archer 7 de 8. Ahora Filo gana 5 de 8. Dos cambios en Filo:
0,3 s sin recibir golpes en el Paso fantasma (Archer ya los tenía en su salto) y 20 de defensa propia (`UKitFilo::DefensaFilo`, un 17 % menos por golpe, contra todos los enemigos). Al medir daños exactos sobre Filo, contar esa defensa.

Un ajuste nuevo es una entrada en `AjustesEnemigoJE::Parametros`; el panel lo muestra solo.
Pruebas: `-PruebaInterfaz -PruebaDebugJE` (con `-UserDir=` y `-AjustesEnemigos=` aislados), `-PruebaFauna`, `-PruebaRutas`, `-PruebaGuardia`.

## Mejoras de la nave (Fase 5)

- `MejorasNaveJE.h`: catalogo de mejoras. Las 5 de siempre (botas 120, resortes 100, linterna 80,
  escaner 150, jaula 200) estan en `ULibreriaMejorasNaveJE::PorDefecto()` con los mismos precios y efectos.
- Para agregar o cambiar una sin compilar: Data Asset `DatosMejoraNaveJE` en `/Game/Datos` (tipo "MejoraNave").
  Mismo `Id` = reemplaza la de siempre; `Id` nuevo = se agrega. `Modificadores` suman a los atributos (GAS),
  `Forma` elige el modulo que se arma en la bahia, `Color` tine luz y tarjeta, `Orden` ordena.
- Bahia de instalaciones (`ANaveBase`): 6 ranuras en la pared izquierda del puente. Sin comprar se ve el
  holograma girando con su precio; al comprar baja un haz, el modulo se arma y queda con materiales reales.
- Terminal (`STerminalNave`): pestanas arriba RUMBO / MEJORAS / CONSOLA (clic o Tab / Shift+Tab, Esc sale).
  Mejoras: tarjetas (flechas/raton, Enter instala). Rumbo: lista de mundos y el planeta en vivo (lo filma
  `ANaveBase::CamaraHolo`); elegir uno lo muestra en el holograma de la nave, Enter fija el rumbo. La consola
  del centro abre directo en Rumbo. La consola de texto y todos sus comandos siguen igual.
- Sonidos en `/Game/Audio/Nave` (`Tools/ImportarNave.py`). Sin ellos todo funciona, solo sin sonido.
- Capturas: `UnrealEditor.exe JeanErick.uproject -game -FotosNave -windowed -ResX=1920 -ResY=1080`
  deja fotos en `Saved/FotosNave` y se cierra solo.

## Partida (`PartidaJE`)
- El poder sale solo de la partida: `UComponentePartidaJE` (lo agrega el kit) guarda lo ganado y lo quita todo
  en `EmpezarPartida()` (al morir fuera de entrenamiento y al empezar el juego). Al matar hay `ProbObjetoAlMatar` (35%) de ganar un objeto.
- Objetos: las reliquias de `/Game/Datos` mas 4 PROVISIONALES en codigo (`ULibreriaPartidaJE::ObjetosDePrueba`:
  botas, resortes, piedra de afilar, reloj de arena). No son el catalogo final.
- Apilado: `UDatosObjetoJE::FactorApilado` (0.35): la copia n rinde 1/(1+0.35(n-1)). Topes en `UAtributosJE`
  (velocidad 1.6, salto 1.8, velocidad de ataque 1.8, enfriamiento 50%); el dano no tiene tope.
- La nave solo vende utilidad (linterna, escaner, jaula): las botas y los resortes pasaron a la partida.

## Equipo (`EquipoJE`)
- Arma y armadura visibles: cada pieza es una Skeletal Mesh con el esqueleto del maniqui que sigue la pose del
  cuerpo (`SetLeaderPoseComponent`); una por ranura (`ERanuraEquipoJE`), con bonos chicos (`Modificadores`).
- `Arte/Filo/equipo.py` (Blender) separa la katana del cuerpo (islas 100% `hand_r`) y arma las de PRUEBA
  (nodachi, casco, grebas); `Tools/ImportarEquipoFilo.py` las importa a `/Game/Personajes/Filo/Equipo`.
  Sin ellas Filo usa `SKM_Filo` (katana pegada) y el arma no cambia de aspecto.
- El equipo sale de la partida (`Partida->Ganar`) y se pierde con ella. Fotos: `-game -PruebaEquipo` (Saved/Vistas).
- Sinergia de PRUEBA: el Reloj de arena con cualquier objeto `Rasgo.Filo` (piedra de afilar, nodachi) da +8% critico.

## Interfaz (`InterfazJE`, `MenuJuego`, `HudFilo`, `InterfazEstilo`)
- Todo en Slate. `InterfazEstilo.h` tiene colores, letras y pinceles: cambiarlos ahi cambia todos los menus y el HUD.
- `UInterfazJE` (subsistema del mundo): menu principal al arrancar, pausa (Esc, P o Start), reiniciar, volver al menu y
  opciones. Solo actua si hay un `UKitFilo` en el mundo. Dentro del editor, Esc detiene el Play: usar P para la pausa.
- La pausa tiene pestañas (PAUSA, ÍTEMS, OPCIONES, CONTROLES): Q / E, LB / RB, clic, o Tab para ir a los ítems.
- `SMenuJuego`: las pantallas. Para agregar una: valor nuevo en `EPantallaMenu`, un `Crear...` y su caso en `Mostrar`.
- `SHudFilo`: vida (arriba izq.), ítems (franja arriba al centro), habilidades (abajo al centro, `UKitFilo::HabilidadesHud`),
  aviso del ítem ganado, registro a la izquierda, Tab (panel de ítems) y muerte. Solo lee el kit. Los créditos y el contrato
  los pone `ANaveTiendaBlockout::CrearHud`, y la barra de jefe `AEnemigoJE::CrearBarraJefe` (debajo de la franja).
  Los objetos muestran su `Icono`; si no tienen, las iniciales del nombre.
- Opciones (`FOpcionesJE`) en `GameUserSettings.ini`, seccion `[JeanErick.Opciones]`.
- PROVISIONAL: la pausa detiene el mundo (en coop online habra que cambiarla), y el nombre y la frase del menu.
- `-SinMenu` entra directo a jugar. Las demas pruebas automaticas ya se saltan el menu y las opciones del jugador.
- Prueba: `UnrealEditor.exe JeanErick.uproject -game -PruebaInterfaz -windowed -ResX=1920 -ResY=1080` recorre las
  pantallas, deja fotos en `Saved/Vistas/interfaz_*`, prueba teclas, reiniciar y menu principal, y se cierra sola
  (lineas `INTERFAZ_*`).

## Movimiento y combate de Filo

### Motion Matching en Unreal 5.9

`ABP_Filo` usa los nodos Motion Matching de Pose Search en Mover y Sprint. La máquina de locomoción alimenta un historial de poses previo a las capas de torso, montajes, ajustes de los pies y tela. Así, la selección de la siguiente zancada no intenta copiar la pose de una habilidad. Se conservan los arranques frontales y frenadas con ajuste por distancia, los giros en reposo, los estados aéreos y los montajes. Al aterrizar con entrada y más de 320 cm/s se vuelve directo a Mover. La pelvis y la cámara absorben la caída.

En `/Game/Personajes/Filo/Animacion/Busqueda`, PSS_Filo define los canales de trayectoria y pose. PSD_Filo indexa las secuencias. El historial guarda 12 poses a intervalos de 40 ms y predice 10 muestras cada 120 ms. El intervalo mínimo de búsqueda es 33 ms. La cápsula conserva la autoridad sobre la posición. Las pistas de raíz generadas describen la trayectoria para el índice y se bloquean durante la reproducción.

| Familia | Secuencias | Fuente y transformación |
| --- | ---: | --- |
| Caminar, Correr | 16 | Ciclos del maniquí con trayectoria en ocho direcciones |
| Cauto | 8 | Marcha de zancada reducida para guardia y entrada analógica lenta |
| Arranque, Freno | 16 | Velocidad variable, fase por distancia y mezcla con reposo |
| Pivote | 8 | Transferencia entre direcciones opuestas y flexión de pelvis |
| CurvaIzq, CurvaDer | 16 | Cambio de rumbo de 90° con transición gradual entre ciclos |
| Sprint | 1 | Carrera propia de Filo a 800 cm/s |

Los archivos MM_* son derivados. Para cambiar las trayectorias editar `Source/JeanErickHerramientas/Private/BibliotecaFilo.cpp`. Para cambiar el grafo editar `ConstructorAnimFilo.cpp`. La regeneración reemplaza el grafo del ABP y las secuencias derivadas. Con el editor cerrado y JeanErickEditor compilado, desde la raíz en PowerShell se puede regenerar únicamente la animación sin rehacer los controles ni los montajes.

```powershell
& 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\JeanErick.uproject" -run=pythonscript "-script=$PWD\Tools\ConstruirBusquedaFilo.py" -SoloBusquedaFilo -unattended -nosplash
```

Verificar `FILO_BIBLIOTECA clips=65 canales=2`, compilación sin errores y `FILO_MM_GUARDADO`. El índice se reconstruye en la caché de Unreal. El proyecto mantiene los Blend Spaces de reserva. Para comparar locomoción, iniciar con `-game -FiloClasico` y repetir el mismo recorrido. Para registrar cambios de clip usar `-game -MedirBusqueda`. Para probar las ocho direcciones usar `-game -PruebaVistas -PruebaBusqueda`. Las imágenes quedan en Saved/Vistas/mm_*.png y las selecciones en las líneas FILO_MM del registro.

### Postura de combate de Filo

`KitFilo` mantiene la katana fuera durante 3,6 s después del último intercambio. Los ataques, la guardia, el círculo, Paso fantasma y la recepción de golpes reinician la cuenta. La postura visual por sí sola no concede defensa. Al final, el torso sigue la pose de la vaina mientras la espada cambia de la mano a la cadera izquierda. Un nuevo ataque tiene prioridad.

En `ABP_Filo`, la base de piernas de `Filo_EnArmas` cede al primer intento de moverse. El torso conserva la postura a baja velocidad y se relaja al correr. Ambos slots siguen actualizando la locomoción durante el montaje. El nodo de apoyo limita la flexión de la muñeca izquierda a 20 grados respecto al antebrazo y corrige un apoyo desplazado más de 9 cm en reposo mediante un paso de 205 ms.

Para regenerar los cuatro cortes y las dos poses desde la raíz, ejecutar `blender -b --factory-startup --python-exit-code 1 -P Arte/Filo/anim.py -- Arte/Filo/Anims combate`. El modo combate parte del FBX de Filo y conserva el esqueleto original. Usar `Tools/ImportarAnimsFilo.py` con `-SoloCortesFilo` como argumento de UnrealEditor-Cmd y regenerar el Blueprint con `Tools/ConstruirBusquedaFilo.py` y `-SoloBusquedaFilo`. Si se modifica el avance del combo, mantener sincronizados los tiempos y distancias de `cortes_con_paso` con los del arma.

Con `-game -PruebaVistas -PruebaPostura` se generan capturas en `Saved/Vistas/postura_*.png`. Revisar el ángulo de la mano en sprint, el corte en movimiento, la transferencia de peso al parar y la salida de la postura. La prueba de carga comprueba el envainado después de la picada.

### Controles y comprobaciones

El orden de actualización previo a la física es KitFilo → ComponenteCombateJE → MovimientoFilo → CharacterMovement. Antes de simular la cápsula se consulta la entrada pendiente. El grafo de animación usa la velocidad y la aceleración que resultan de la simulación. Mantener ese orden al añadir acciones.

| Prueba manual | Resultado esperado |
| --- | --- |
| Activar el sprint con Ctrl en diagonal, cambiar a la dirección opuesta y soltar | El sprint entra hasta 67° y se mantiene hasta 77°. No oscila en el límite. El cuerpo cambia de zancada y frena sin girar en círculo. |
| Arrancar con A o D, caminar por una rampa y aterrizar en carrera | Los pies transfieren el apoyo, la pelvis absorbe el aterrizaje y la cámara recupera su altura. Revisar las dos direcciones desde el frente y de lado. |
| Pulsar Q justo antes de aterrizar y soltar la dirección | La esquiva conserva la dirección original durante un máximo de 180 ms. Al vencer, la acción se descarta. |
| Recibir un impacto durante los primeros 130 ms de la esquiva | Aparece «Esquiva perfecta». Se descuentan hasta 150 ms de recarga una vez, sin acortar la animación comprometida. |
| Mantener clic derecho y desplazarse | La guardia permite caminar al 29 % del trote. El arco dorado indica el tiempo que queda para una defensa perfecta. |
| Mantener F, soltar y cambiar de dirección al confirmar contacto | El arco se llena, cambia a dorado y la mira confirma el contacto. Al terminar la pausa no vuelve el impulso en la dirección abandonada. |
| Usar Q con un enemigo junto a una pared o precipicio | Se busca un aterrizaje transitable detrás o a un lado. Si no hay espacio no se consume la recarga. |
| Separar a Filo de un grupo por un piso o una pared | Comprobar la pérdida de visión y el regreso a la persecución al volver al mismo nivel. |

Desde PowerShell, con JeanErickEditor compilado, ejecutar `./Tools/ProbarFilo.ps1` desde la raíz. Añadir `-Completa` para incluir locomoción, combate, carga, picada y viaje. Los límites de FPS se aplican a las pruebas de respuesta. Para otra instalación de Unreal usar `-Editor` con la ruta de UnrealEditor.exe. Los registros quedan en Saved/QA_Filo_*.

Comparar PRUEBA_PIES por estado y revisar PRUEBA_APOYO en los cambios de pose. El detector de contacto mide hasta que la bola del pie se levanta más de 4 cm. Puede incluir parte del despegue. La prueba de movimiento informa de la distribución sin sustituir la revisión de las poses. Para capturas laterales y frontales usar `-game -PruebaVistas`.

## Sangre (`SangreJE`)
- `ASangreJE::Crear(Herido, Donde, Dir, Fuerza, Color)`: gotas que saltan, caen y dejan manchas unos 9 s. Sale sola en
  `AEnemigoJE::RecibirDanoJE` (más con golpes pesados y críticos, mucha al morir) y cuando Filo pierde vida.
- Por enemigo, en su `DatosEnemigoJE`: `ColorSangre` y `bSangra` (apagar en robots o fantasmas). Se quita en Opciones > Sangre.

## Partida, cámara y sonido

- `UKitFilo` consulta la zona física que proporciona `ANaveTiendaBlockout`. Solo suma segundos activos en Veta-9. La sala reinicia sus enemigos, conserva equipo, objetos y Shift y proporciona un margen al reaparecer. El resumen incluye las ranuras ocupadas. El filtro de personaje también se aplica en `Equipar`.
- En consola, `je.Proteccion 0.4` fija segundos tras recibir daño. `je.MaxMelee 2` y `je.MaxRango 1` limitan las preparaciones, ataques y proyectiles activos por objetivo. Un cero deshabilita los turnos de ese tipo.
- En Opciones se conservan el volumen general y cuatro buses. El ambiente de la nave usa Ambiente. Los nuevos sonidos de mundo usan Efectos en 3D. Los menús usan Interfaz en 2D. Música queda disponible para contenido posterior.
- `UDatosEnemigoJE::BancoAudio` selecciona la especie. Sus campos de sonido y los de `FAtaqueEnemigoJE` usan sufijos. Por ejemplo, Fundidor y Aviso eligen entre tres archivos Fundidor_Aviso. Un campo vacío desactiva el evento. Las prioridades y los límites de voces independientes protegen los avisos.
- Para regenerar el banco, ejecuta `python Tools/GenerarPulido.py` con NumPy y después `UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=Tools/ImportarPulido.py -dx11`. El importador reemplaza el banco Pulido. No ejecutes la importación si tienes ediciones manuales sin guardar.
- Guarda por separado los logs de `-PruebaFilo`, `-PruebaCombate`, `-PruebaInterfaz -PruebaArcher` y `-PruebaInterfaz -PruebaPulido -EsperaReal`. Pasa sus rutas como argumentos a `python Tools/VerificarPulido.py`. Comprueba eventos instrumentados, tomas consecutivas y coincidencias por emisor y cuadro. La medición registra solicitudes de reproducción. La escucha final sigue siendo manual.

## Ciclo de Veta-9 y pruebas locales

La cuota inicial es ajustable mediante `je.CuotaInicial`. El saldo y las ventas del ciclo se llevan por separado. El tercer regreso permite vender antes del próximo intento de despegue. El guardado local usa la sección JeanErick.Economia de GameUserSettings.ini y se desactiva con -Prueba y -Fotos. La selección de personaje y las opciones tienen secciones independientes.

- `-game -SinMenu -PruebaBio` verifica captura, interrupción por contador de golpes y los dos desenlaces de cuota. Buscar BIO_FIN con 13 enemigos, 3 capturas, 3 cortes y ambos resultados a 1.
- `-game -PruebaInterfaz -PruebaArcher -PruebaTension` sostiene el arco diez segundos. Buscar TENSION_10s 1.00 y un solo UMBRAL disparo.
- En el editor, añadir `-PerfilSinFotos` a la prueba de Archer para evitar que la escritura de capturas introduzca pausas en el perfil.
- `-game -SinMenu -FotosViaje` comprueba salida y retorno. Las capturas se guardan en Saved/FotosViaje.
- Consultar Docs/Bioprospectores.md para las limitaciones y comprobaciones manuales.

## Tienda abierta, morral y cocina individual

En solitario la tienda abre sola al empezar en Puerto Madera y en cada regreso, igual que en patrulla. E en la puerta la cierra, y con la tienda cerrada también se abre desde cualquier estación de la cocina. Cada estación dice qué ingrediente falta y qué criatura lo deja.

Los ingredientes de cocina (hongos, huevos y brasas) van a un morral de seis plazas al pasar cerca. PROVISIONAL. Se gastan antes que los del casillero, se guardan con la economía y se pierden al morir en la mina. Lo que se suelta a mano no vuelve al morral. El casillero vacío permite sacarlos uno a uno. Con un encargo de mineral activo, la criatura deja el mineral y el ingrediente.

Las pruebas `-Prueba*`, `-Fotos*` y `-ValidarVeta` conservan la tienda cerrada y no usan el morral. Para esto usar `-SinMenu -CocinaTeclasQA` (camina y pulsa E de verdad, TECLAS_FIN) y `-SinMenu -ValidarVeta -MorralQA` (MORRAL_QA), siempre con `-UserDir=` propio.

## Golpes, guía de la mina, objetivos y rendimiento

- **Golpes:** `AEnemigoJE::VerImpacto` reparte a los dos PC sangre, números, chispas (`GolpeJE`) y destello. `UKitFilo::Vibrar` solo actúa si el último aparato usado fue un mando y respeta la opción Vibración del mando. Materiales: `Tools/CrearGolpes.py`. Fotos: `-PruebaCombate -GolpesFotos -benchmark -fps=60`, con `-Monstruo=Fundidor|Polilla`.
- **Mando:** `MandoJE` lleva las teclas fijas a la cruceta, también jugando solo: arriba E, abajo G, derecha Y o H. Los avisos y el HUD muestran los botones del último aparato usado. Si el jugador asigna un botón de la cruceta a una habilidad, ese botón deja de usar cosas. Para leer una tecla fija nueva usa `MandoJE::Pulso` o `Abajo`.
- **Guía:** `Guia.inl` coloca tachas ámbar en los bordes del camino, sin luces dinámicas, y un haz turquesa sobre la próxima estación de la historia o el mando del ascensor que lleva a su nivel. En patrulla no hay historia y solo salen las tachas. Comparar con `-ValidarVeta -FotosGuia` y `-GuiaOriginal`. Material del haz: `Tools/CrearGuia.py`. Piso de la tienda: `Tools/CrearPiso.py`.
- **Objetivos:** `FObjetivo.Prioridad` ordena la lista. Se ven tres pendientes y el resto con TAB. Fila y propina solo salen en la tienda.
- **Rendimiento:** en patrulla, `-RedQA -RendimientoQA` recorre la mina unos 16 minutos y escribe `RENDIMIENTO` cada 20 s en cada PC. El primer registro incluye la captura automática de la prueba.
- **Combate cargado:** `-SinMenu -PruebaPelea -PeleaParte=4 [-PeleaArcher] "-ExecCmds=t.MaxFPS 0,r.VSync 0,r.SetRes 1920x1080w"` sin paso fijo: 14 enemigos a la vez en la gruta. Leer `MULTITUD_FPS` y `TIRON`. El 27-dic, a 1080p en calidad 3, editor sin otros programas pesados: media 136-138, peor 1 % 103-111. Con Blender o una compilación abiertos no sirve. El .exe no se ha medido.
- **Cocina en solitario:** `-CocinaSoloQA` necesita `-dpcvars=je.CuotaInicial=100000`. Sin eso se cumple la cuota y cambian los pedidos.

## Cierre de la partida

Hay dos finales y los dos usan la misma pantalla (`UInterfazJE::PedirCierre`, `SMenuJuego::CrearCierre`), que detiene el mundo en solitario.

- **Cuota fallida:** tras el tercer viaje, la primera orden de despegue avisa cuánto falta y la segunda, dentro de 6 s, cierra la partida (`ANaveTiendaBlockout::FallarCuota`). Se conservan créditos, mejoras y arsenal.
- **Veta-9 completada:** al volver a Puerto Madera con los siete hitos de la historia (`CelebrarVeta`). Sale una vez por perfil (`FinalN9`) y se puede seguir jugando. En patrulla no aparece.

El daño de los enemigos crece un 4 % por nivel hasta el 14 y ahí se detiene. PROVISIONAL. Su vida y las oleadas siguen creciendo.
En Opciones, *Tamaño del texto* agranda toda la interfaz (100, 115 y 130 %). No actúa dentro del editor.

Prueba: `-SinMenu -PruebaCierre -UserDir=<perfil>`, con `-CierreEN` en inglés. Buscar CIERRE_AVISO, CIERRE_FALLO y CIERRE_FINAL con ok=1 y CIERRE_FIN libre=1. Fotos Cierre* en Saved/FotosNave. También muestra las tres jaulas con la criatura viva.

## Tensión en la mina

`FTensionJE` (`TensionJE.*`) decide lo que se oye antes del peligro y `UInterfazJE::ActualizarMusica` lo aplica. Cifras PROVISIONALES:

- **Llamadas lejanas:** cada 16 a 38 s, con calma, suena una criatura real que está entre 15 y 52 m (`AudioJE::Lejano`). Nunca es una voz falsa.
- **La mina se calla:** el ambiente baja al acercarse a menos de 15 m de un enemigo que aún no ha visto al jugador.
- **Silencio antes del ataque:** tras 12 s de calma, el primer enemigo que va por el jugador corta el ambiente 1,1 s y retrasa la música de combate.

No se oscureció ningún tramo: desde el pozo hacia abajo la mina ya es oscura y los enemigos se leen justo lo necesario.

Prueba: `-SinMenu -ValidarVeta -PruebaTension -UserDir=<perfil>`. Buscar TENSION_JE aire, llamada y silencio, y TENSION_QA_FIN. El volumen hay que juzgarlo de oído.

## Guía del primer ciclo

Durante la primera cuota, en solitario, `GuiaInicio` (`GuiaInicio.inl`) elige un único paso según lo que llevas, lo expuesto y dónde estás, y el HUD lo pone el primero de los objetivos con la cuota pendiente debajo. `SMarcaGuia` (`HudFilo.cpp`) marca el sitio con un rombo y la distancia. Si queda fuera de la vista, se pega al borde con una flecha. Desaparece al cumplir la primera cuota y la marca se oculta mientras atiendes un pedido en la cocina.

Prueba: `-PruebaPartida` con `-ResX/-ResY`. `GUIA_JE` escribe cada cambio de paso y las fotos de `Saved/Partida` muestran la marca.
