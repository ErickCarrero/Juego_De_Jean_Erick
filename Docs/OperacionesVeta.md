# Veta-9 · recorrido de operaciones

## Controles

- F6 alterna el modo pacífico durante la sesión. Suspende también a los guardianes y la fauna de entrenamiento. Al desactivarlo se reanuda el combate. Las minas explosivas y el daño por caída siguen activos. El parámetro `-Pacifico` permite arrancar una sesión de exploración.
- Desde la nave, atraviesa la entrada industrial y gira a la derecha al llegar al borde del pozo. Sigue la pasarela hasta el montacargas.
- Usa E dentro del montacargas. Si está en la otra planta, usa E en la botonera del muelle. La subida dura ocho segundos. Cruza el puente para llegar al centro de operaciones. La otra puerta conecta con la pasarela superior.

## Regresión en Unreal

Usa un directorio de pruebas distinto del perfil de jugador. Agrega `-game -SinMenu -ValidarVeta -UserDir=<perfil_de_pruebas> -dx11` y una de las siguientes combinaciones.

| Parámetros | Qué comprobar |
| --- | --- |
| `-PruebaOperaciones` | PAZ_QA alterna todos, ninguno y todos. VIAJE_QA llega a ambas plantas. PUENTE_QA recorre diez tramos en los dos sentidos. |
| `-RecorridoVeta -ExecCmds="t.MaxFPS 50"` | Diez minutos de reloj real, 16 sectores y una captura cada seis segundos. |
| `-RecorridoVeta -SoloSalas` | REGRESO_QA en 4, 5 y 6. Revisar las juntas al salir de bombas, mineral y turbinas. |
| `-RecorridoVeta -SoloOrilla` | Revisar el tramo de agua junto a la vagoneta volcada. |
| `-RecorridoVeta -SoloOrilla` | Prueba ida y vuelta junto al agua y comprueba si un cofre aleatorio obliga a rodearlo. |
| `-RecorridoVeta -CompletarAnillos` | Barrido en sentido contrario de los niveles elevados y por la otra mitad de las galerías profundas. |

La prueba de exploración mueve al personaje mediante entradas de movimiento. Lo recoloca al cambiar de sector, al detectar un bloqueo o si se aleja demasiado de la ruta. Cada recuperación se registra como ATASCO. Puede corresponder a un salto fallido o un obstáculo intencional. El final del temporizador por sí solo no certifica las colisiones. Las capturas se guardan en `Saved/FotosViaje` del perfil indicado.
