# Mecánica del cuerpo

Capa de animación común a los cinco personajes (Filo, Archer, Vado, Brasa y Giro). Corre dentro de `FAnimNode_BloqueoPies`, después de la locomoción y los montajes y antes del bloqueo de pies y del Leg IK. **Solo cambia cómo se ve el cuerpo:** no toca velocidades, daño, teclas, cápsula ni datos de red.

| Archivo | Qué hace |
|---|---|
| `CuerpoJE.*` | Zancada, contragiro, peso, cola, inclinación, pendiente, aire, aterrizaje, cadera en los ataques, golpe recibido, agarre y fundido por inercia |
| `CaidaJE.*` | Caída física del jugador al morir, con `PA_Mannequin` ajustado al tamaño de cada personaje |
| `AnimNode_BloqueoPies.*`, `FiloAnimInstance.*` | Pies en rampas: pendiente seguida sin retraso y altura medida donde el pie acaba |
| `FaunaAnimInstance.*` | El golpe recorre tórax, cuello y cabeza o cola de la fauna, con retraso |
| `ConstructorAnimFilo.cpp`, `ABP_Filo` | Las transiciones de la máquina de estados usan el nodo de inercia |

## Ajustes en vivo

`je.Cuerpo 0` apaga la capa y deja la animación anterior (salvo las transiciones de `ABP_Filo`). Cada parte va de 0 a 1 y admite más para exagerar: `je.Cuerpo.Zancada`, `.Contragiro`, `.Peso`, `.Cola`, `.Inclinacion`, `.Pendiente`, `.Aire`, `.Aterrizaje`, `.Ataque`, `.Golpe`, `.Agarre`. `.Fundido` y `.Caida` son 0 o 1. Cuánto recibe cada personaje está en `FCuerpoJE::Perfiles`. Giro ya trae su carrera, así que solo recibe aire, aterrizaje, pies en rampa y golpes.

## Reglas para quien lo toque

- `Preparar` corre antes que `NativeUpdateAnimation`: los datos de la animación llegan un cuadro tarde. Para el suelo y los montajes se pregunta al movimiento y a la instancia.
- El hueso del pie tiene que salir con el giro que tendrá tras el Leg IK. Si no, el bloqueo sujeta un punto que se mueve y el pie resbala.
- En los ataques el pecho se devuelve a donde lo puso el clip: la mano y la hoja no cambian de sitio ni de momento.

## Prueba

`-PruebaInterfaz -PruebaCuerpo -CuerpoPersonaje=0..4 -CuerpoNombre=x -UserDir=<perfil> -benchmark -fps=60` escribe `Saved/Cuerpo/x.csv`. Con `-CuerpoApagado` mide sin la capa y con `-CuerpoFotos=muerte+golpe` guarda esos tramos. `python -X utf8 Tools/MedirCuerpo.py antes.csv despues.csv` saca las cifras. Últimas tablas: `Docs/MedidasCuerpo.txt`.

## Límites conocidos

- La fauna no cae con física: no tiene cuerpos físicos.
- En patrulla, el compañero ve la muerte con la animación de siempre.
- Al caer, la capa de Archer queda rígida y la katana de Filo puede acabar de pie.
