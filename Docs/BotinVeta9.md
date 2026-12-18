# Veta-9 · carga y botín

## Transporte

Recoge con E y suelta con G usando las teclas predeterminadas. Las jaulas, la chatarra y los objetos de escala base mayor que 0,45 ocupan ambas manos. Las muestras pequeñas ocupan la izquierda. La recogida dura 0,37 s con una mano y 0,51 s con dos. El HUD marca con una × las habilidades que no se pueden iniciar.

| Carga | Filo | Archer |
|---|---|---|
| Ligera | Corte básico y esquiva | Daga terrestre y esquiva |
| Pesada | Esquiva | Esquiva |

Los objetos de equipo ya no se filtran por personaje. Las bonificaciones y las ranuras se comparten. Archer conserva el arco y la daga y lleva la espada seleccionada al cinto. Siguen vigentes los límites de copias, requisitos de sinergia e incompatibilidades entre objetos.

## Arsenal persistente

En pausa, abre Arsenal con el ratón o cambia de pestaña con Q/E o LB/RB. Selecciona una fila y confirma con clic, Enter o A. Una segunda confirmación retira la pieza. Las seis ranuras son arma, cabeza, pecho, hombros, manos y pies. La fila indica el origen, la rareza y los efectos. Las reliquias temporales siguen en Ítems.

La primera pieza de una ranura libre se equipa automáticamente si el atuendo está activo. Una pieza que compite con otra equipada se guarda sin sustituirla. Las opciones de la nave permiten alternar la armadura elegida y recorrer las armas obtenidas. La colección y la selección se comparten entre Filo y Archer en el perfil local. La clave SeleccionV2 de JeanErick.Arsenal guarda un bit por pieza. Los índices 0 a 4 se conservan al migrar desde Coleccion, Espada y Vestir.

| Pieza | Rareza | Procedencia |
| --- | --- | --- |
| Grebas de prospector | Común | Cofre común |
| Hombreras de basalto | Poco común | Cofre común |
| Nodachi de escoria | Rara | Cofre raro |
| Coraza de quitina | Rara | Cofre raro |
| Guantes de fundición | Épica | Cofre épico |
| Yelmo del Centinela | Legendaria | Centinela |
| Aguijón de Iria | Legendaria | Iria |
| Colmillo de Nahra | Biológica | Primera victoria sobre Nahra |
| Manto de la Matriarca | Biológica | Segunda victoria sobre Nahra |

Los jefes entregan la pieza automáticamente al morir. Si ya tienes todos sus trofeos recibes una llave épica adicional. El Colmillo aporta 36 de daño adicional antes de defensa cada tres impactos contra el mismo enemigo, con hasta cuatro segundos entre impactos. El Manto reduce un 60 % el daño de las dosis de veneno. El botín de equipo queda registrado al obtenerlo y es independiente de la mercancía vendible.

Para reconstruir las piezas nuevas ejecuta Blender con Arte/Filo/Arsenal.py y después Tools/ImportarEquipoFilo.py como comando Python de Unreal con -ArsenalVeta -AllowCommandletRendering. Usa perfiles temporales separados para estas pruebas.

- -game -PruebaInterfaz -PruebaArsenal -UserDir=<ruta absoluta a QAArsenal01> genera la colección de prueba y captura ambos personajes y el menú. Repite el arranque para comprobar ARSENAL_QA inicio con colección 511 y selección 357.
- -game -SinMenu -ValidarVeta -PruebaSima -UserDir=<perfil temporal> comprueba el Colmillo. Añade -SegundaNahra para simular que el personaje ya lo posee, comprobar el tercer golpe y obtener el Manto.
- -game -SinMenu -ValidarVeta -PruebaBotin -UserDir=<perfil temporal> comprueba también las entregas de Centinela e Iria en ARSENAL_JEFE.

## Llaves

Cada baja de fauna en la mina hace dos sorteos si el primero da una llave. La captura y la retirada de enemigos al cambiar de expedición no cuentan como bajas. Las últimas tres columnas son probabilidades condicionadas a haber obtenido una llave.

| Enemigo | Deja llave | Común (verde) | Rara (ámbar) | Épica (violeta) |
|---|---:|---:|---:|---:|
| Normal | 34 % | 53 % | 33 % | 14 % |
| Centinela | 80 % | 13 % | 52 % | 35 % |
| Iria | 95 % | 6 % | 27 % | 67 % |

La recogida es automática a 1,64 m con paso libre. Las llaves recogidas quedan en el perfil local y las abandonadas desaparecen en la siguiente expedición. Cada cofre consume una llave de su color. Las piezas repetidas valen 45 créditos. Los jefes siguen siendo objetivos de expedición. Su derrota ya no es un requisito de apertura.

Cada expedición sortea las cinco piezas y su posición por separado. Se conservan dos cofres comunes, dos raros y uno épico. Se prueban uno o dos descansos de la curva y el resto se reparte entre salas que pueden quedar vacías o recibir varios cofres. Se evitan los puntos del viaje anterior salvo si se agotan los intentos preferentes. Se comprueban el suelo de las esquinas, la altura libre de la caja, la línea de interacción y el trayecto para una cápsula desde el camino. Si no hay una ubicación válida se omite ese cofre. Las minas comprueban ocho puntos de apoyo y evitan los cofres. Sal del círculo antes de 0,78 s. El retorno por caída descuenta un cuarto de la vida máxima, incluso si resulta letal.

## Arte y pruebas

Ejecuta Blender en segundo plano con el script CrearBotin.py para regenerar la escena editable, los cuatro FBX y CurvaBotin.h. Copia esa cabecera a Source/JeanErick y ejecuta el comando pythonscript de Unreal con ImportarBotin.py. La curva de Blender guía el desplazamiento del objeto y la altura de las manos. El nodo de animación resuelve los brazos en tiempo de ejecución.

En Unreal usa un directorio de usuario de pruebas separado. Los siguientes ensayos se ejecutan con -game -dx11 -UseFixedTimeStep -FPS=60.

- -SinMenu -PruebaManos comprueba en cámara las dos cargas, el arco, la daga y el corte básico.
- -SinMenu -ValidarVeta -PruebaBotin comprueba generación, apertura, rechazo, consumo, caída, trampa y botín de las bajas.
- -PruebaInterfaz -PruebaArcher comprueba Nodachi y las acciones del arquero.
- -PruebaMercado y luego -PruebaMercado -RecargarMercado comprueban la mercancía al reiniciar.

Revisar manualmente el ajuste de las manos durante giros, la legibilidad de cada color y el reparto de rarezas durante varias partidas.

## Lectura del HUD

Debajo del nivel se ve el saldo de llaves comunes, raras y épicas. Arriba al centro se agrupan las reliquias y el equipo activo por objeto. Tab muestra los atributos. Encima de la barra de habilidades aparecen estados temporales, sinergias y, para objetos con activaciones, el tiempo de recarga restante. Las piezas que solo dan atributos no generan temporizadores.

Para comprobar los repartos, ejecuta la prueba de Veta anterior varias veces guardando un log distinto por arranque. Ejecuta `python Tools/VerificarSorteos.py sorteo1.log sorteo2.log`. Cada arranque verifica el acceso y consumo de llaves del primer viaje y la distribución de ambos.

## Encuentros del nido

Se generan hasta cinco minas por expedición, tres en salas y dos en descansos si hay suelo libre. Cada mina se arma dentro de 106 cm y explota una vez tras 0,78 s. El cerco marca los 182 cm del estallido. Un obstáculo sólido detiene el daño. Las muestras ligeras ruedan al rozarlas, mientras que las cargas pesadas conservan su colisión.

El Centinela y la Matriarca tienen tres fases. Conservan sus recompensas. La barra superior muestra el nombre, la vida, la fase y el ataque en preparación. Los patrones de combate son presión cercana (tijera y pulso), carga perforante y tiro de cristal. Al 66 % de vida el tiro se abre en abanico y al 30 % se acelera de nuevo. Una salva solo puede hacer daño una vez por jugador en la partida individual.

### Repetir la prueba de juego

Usa UnrealEditor-Cmd con el proyecto, un directorio de usuario exclusivo para cada prueba, sin menús y sin paso de tiempo fijo. Por ejemplo, desde la raíz del repositorio en PowerShell, con UnrealEditor-Cmd en PATH.

```powershell
UnrealEditor-Cmd "$PWD/JeanErick.uproject" -game -dx11 -SinMenu -PruebaNido "-UserDir=$PWD/Saved/TestFilo/" -RenderOffscreen -windowed -ResX=1152 -ResY=648 -unattended
UnrealEditor-Cmd "$PWD/JeanErick.uproject" -game -dx11 -SinMenu -PruebaNido -NidoArcher "-UserDir=$PWD/Saved/TestArcher/" -RenderOffscreen -windowed -ResX=1152 -ResY=648 -unattended
```

Cada sesión dura 300 segundos reales desde la selección del personaje. Añadir `-NidoCorto` limita el ensayo a 32 segundos. Se usan entradas por controlador, teletransporte entre zonas y apuntado automático al enemigo cercano. Incluye pisar una mina sin esquivarla, por lo que las muertes no sirven para comparar la dificultad entre personajes. Los registros `NIDO`, `NIDO_FIN` y `VETA_PATRON` acompañan las capturas en Saved/FotosViaje. La prueba queda excluida de Shipping.
