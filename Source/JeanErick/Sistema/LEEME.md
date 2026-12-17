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
  `Evento.UsarHabilidad` (para objetos que reaccionen) y el Paso fantasma abre combo (`ContinuarCombo`).
- Feedback: `IntensidadSacudida` (0.6), `SacudidaMaxima` (3 cm) y `PausaMaxima` (0.09 s) en el componente de
  combate limitan todas las sacudidas y pausas. Los enemigos reaccionan a cada golpe con
  `AEnemigoJE::DesplazamientoGolpe/LadeoGolpe` (se van hacia atras y se ladean, mas en los pesados).
- Prueba de combate: `UnrealEditor.exe JeanErick.uproject -game -PruebaCombate -Build=base|dano|ritmo|movilidad|todo`
- Prueba de la picada: `UnrealEditor.exe JeanErick.uproject -game -PruebaPicada` (picada encima, en el borde y al lado del monstruo; después esquiva y ataca; líneas PICADA_*).
  pone un monstruo delante, da los objetos de la build, hace una ronda fija de 14 s (combo, fuerte, Paso, Circulo,
  combos) y anota `BUILD_RESUMEN` (dano por tipo, criticos, bajas), `ENEMIGO_GOLPE`, `FEEDBACK`; cierra sola.
- `Tools/ActualizarKatana.py` vuelve a llenar `DA_Katana_Filo` con `LlenarKatana` (pisa ajustes manuales).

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
