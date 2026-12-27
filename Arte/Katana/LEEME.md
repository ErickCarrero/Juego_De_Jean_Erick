# Filo · Combate de katana por tablas

Clips hechos con las tablas de cuadros de Fred (23 de diciembre de 2026). `Katana.py` los genera en Blender sobre el rig de Filo, a 60 fps, con los cuadros de la tabla a 30 fps y empezando en 1. `Katana.blend` queda editable, con marcadores por tabla. No usa animaciones de otros juegos.

| Clip | Cuadros | Avance | Contacto o ventana |
|---|---|---|---|
| Filo_Ataque1, 2 y 3 | 24, 26 y 34 | 75, 95 y 145 cm | 8, 9 y 13 |
| Filo_Desvio | 18 | en el sitio | 1 a 5 |
| Filo_Dash Frente, Atras, Izq y Der | 20 | 250 cm | invulnerable hasta el 9, ataca desde el 10 |
| Filo_Herida Frente, Atras, Izq y Der | 18 | 40 cm | se corta desde la mitad |
| Filo_SprintKatana | ciclo de 14 | en el sitio | pasos en 1 y 8 |
| Filo_Giro90 y Giro180, Izq y Der | 16 y 22 | en el sitio | |
| Filo_EnGuardia y Filo_GuardiaAlta | ciclos | en el sitio | |

## En el juego
- `AM_Katana_Combo` (Attack1, Attack2, Attack3), `AM_Filo_Dash` y `AM_Filo_Herida` usan root motion. Las secciones no están enlazadas: `ComponenteCombateJE` guarda la pulsación y salta a la siguiente, así que no hacen falta notifies de Blueprint.
- El combo se reproduce a 1,5 veces la tabla para conservar el daño por segundo. Se cambia en `Pisar`, dentro de `UKitFilo::LlenarKatana`.
- Con un enemigo delante, Motion Warping (`Objetivo`) ajusta el avance hasta `PasoMaximo`. Corriendo sin objetivo o en el aire se ignora la raíz y solo ataca el torso (`UComponenteCombateJE::PisaConRaiz`).
- El dash elige una de las cuatro direcciones y Filo no da la espalda. Siempre lleva la katana en la mano.
- La carrera con la katana en la mano usa `BS_Filo_SprintKatana`. La carrera ninja sigue con la katana envainada.
- Los clips anteriores se conservan. El corte atrás, la picada, el Círculo de filos y Archer los siguen usando.

## Regenerar
```powershell
blender -b --python-exit-code 1 -P Arte/Katana/Katana.py -- Arte/Katana --blend
```
Después, con Unreal cerrado, `UnrealEditor-Cmd.exe` con el .uproject y `-run=pythonscript -script="<ruta completa>/Arte/Katana/ImportarKatana.py" -SoloBusquedaFilo -AllowCommandletRendering -RenderOffscreen -unattended -nop4`. Comprobar `KATANA_IMPORT_OK 19`. Rehace los montajes, ABP_Filo y DA_Katana_Filo, y pisa los ajustes hechos a mano en ellos. Con `-SoloClipsKatana` solo entran los clips.

## Codos, cuello y hombros
`Brazos.py` vuelve a resolver los brazos de cada clip terminado. El codo ya no salta al otro lado del brazo entre dos cuadros, la clavícula sigue a la mano y el cuello reparte el giro de la cabeza. Las manos, la hoja, los pies y el avance no cambian. `Katana.py` lo ejecuta solo. Los clips de `Arte/Ritmo/Filo` también lo llevan (menos `Filo_CarreraKatana`): al regenerarlos, repetirlo después de `Agarre.py`, una sola vez:
```powershell
blender -b --python-exit-code 1 -P Arte/Katana/Brazos.py -- Arte/Ritmo/Filo/Filo.blend carpeta_nueva --blend Filo.blend
```
`Filo_EnGuardia` y `Filo_Idle` llevan además la capa de [Reposos](../Reposos/LEEME.md): si se regeneran, ejecutarla al final. `Largos.json` guarda la duración de cada clip. En esos `.blend` los brazos quedan horneados y el IK apagado. Para importar los de Ritmo, `ImportarRitmo.py` con `-SoloFiloRitmo`.

## Agarre, muñecas y dedos
La espada estaba pegada a `hand_r` a lo largo de los dedos y obligaba a quebrar las muñecas. Ahora cruza la palma. `Manos.py` resuelve codos, muñecas y dedos de cada clip con ese agarre y cierra las dos manos sobre el mango. El recorrido de la hoja, los pies y el avance no cambian. También suaviza los brazos de Archer y de los gestos.

- El agarre está en `UComponenteEquipoJE` (`AgarreAncla`, `AgarreEje`, `AgarreArriba`). El arma, los clips y esos valores van juntos: no cambiar uno sin los otros.
- Tras regenerar un arma de mano (`SKM_Arma_Katana`, `SKM_Arma_Nodachi`, `SKM_Veta_Aguijon`, `SKM_Veta_Colmillo`) ejecutar `Empunar.py` sobre su FBX.
- Tras regenerar clips con `Katana.py`, `Brazos.py` o los de `Arte/Ritmo`, ejecutar `procesa.py` (escribe un JSON por clip) y después `Exportar.py` (los guarda en el `.blend` y exporta). Los clips de Archer, Gestos y Humo se procesan uno por ejecución de Blender: varios seguidos se estropean entre sí.
```powershell
blender -b --python-exit-code 1 -P Arte/Katana/procesa.py -- Arte/Katana/Katana.blend carpeta_json Filo_Ataque1
```
- `ImportarAgarre.py` importa las cuatro armas y los clips corregidos de los clientes sin tocar materiales. Comprobar `AGARRE_IMPORT_OK`.
- En el juego, `AnimNode_BloqueoPies` deja 58° a la muñeca izquierda con la espada y 20° en el resto.

## Pruebas
- `-game -PruebaVistas -PruebaTablas`: las líneas `TABLA` dan los centímetros y el giro de cada dash, golpe y vuelta. Con `-UseFixedTimeStep -FPS=60` salen exactos.
- `-game -PruebaVistas -PruebaAtaques`: combo quieto y corriendo. Añadir `-SinFotos -benchmark -fps=30 -dumpmovie` para grabarlo.
- En red, `-RedVeta -RedQA -RedInvitadoQA` con `-RedComboQA` o `-RedPasoQA`: `INVITADO_RED` mide el recorrido de Filo visto desde el invitado.
