# Veta-9 · carga y botín

## Transporte

Recoge con E y suelta con G usando las teclas predeterminadas. Las jaulas, la chatarra y los objetos de escala base mayor que 0,45 ocupan ambas manos. Las muestras pequeñas ocupan la izquierda. La recogida dura 0,37 s con una mano y 0,51 s con dos. El HUD marca con una × las habilidades que no se pueden iniciar.

| Carga | Filo | Archer |
|---|---|---|
| Ligera | Corte básico y esquiva | Daga terrestre y esquiva |
| Pesada | Esquiva | Esquiva |

Los objetos de equipo ya no se filtran por personaje. Las bonificaciones y las ranuras se comparten. Archer conserva el arco y la daga como armas visibles. Siguen vigentes los límites de copias, requisitos de sinergia e incompatibilidades entre objetos.

## Llaves

Cada baja de fauna en la mina hace dos sorteos si el primero da una llave. La captura y la retirada de enemigos al cambiar de expedición no cuentan como bajas. Las últimas tres columnas son probabilidades condicionadas a haber obtenido una llave.

| Enemigo | Deja llave | Común (verde) | Rara (ámbar) | Épica (violeta) |
|---|---:|---:|---:|---:|
| Normal | 34 % | 53 % | 33 % | 14 % |
| Centinela | 80 % | 13 % | 52 % | 35 % |
| Iria | 95 % | 6 % | 27 % | 67 % |

La recogida es automática a 1,64 m con paso libre. Las llaves recogidas quedan en el perfil local y las abandonadas desaparecen en la siguiente expedición. Cada cofre consume una llave de su color. Las piezas repetidas valen 45 créditos. Los jefes siguen siendo objetivos de expedición. Su derrota ya no es un requisito de apertura.

Cada expedición sortea las cinco piezas y su posición por separado. Se conservan dos cofres comunes, dos raros y uno épico. Se prueban uno o dos descansos de la curva y el resto se reparte entre salas que pueden quedar vacías o recibir varios cofres. Se evitan los puntos del viaje anterior salvo si se agotan los intentos preferentes. Se comprueban el suelo de las esquinas, la altura libre de la caja, la línea de interacción y el trayecto para una cápsula desde el camino. Si no hay una ubicación válida se omite ese cofre. Se colocan hasta 12 trampas por viaje. Las trampas comprueban ocho puntos de apoyo y evitan los cofres. Sal del círculo antes de 0,78 s. El retorno por caída descuenta un cuarto de la vida máxima, incluso si resulta letal.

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
