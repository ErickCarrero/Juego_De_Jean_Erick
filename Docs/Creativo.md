# Modo creativo

F7 > *Vuelo y mapa* > **Modo creativo**. Cámara libre para elegir partes del escenario y moverlas, girarlas, cambiar su tamaño, pintarlas,
copiarlas o quitarlas. Solo en solitario. Se guarda solo en la PC mientras se trabaja.

| Tecla | Qué hace |
|---|---|
| WASD, Espacio / Q, Mayús, rueda | Volar, subir / bajar, rápido, velocidad |
| Clic, Mayús + clic, V, F | Elegir, sumar, objeto entero o una pieza, sumar lo que toca |
| Mantener clic o G | Agarrar; la rueda acerca o aleja. Clic coloca, clic derecho cancela |
| R / Mayús + R, T, + − | Girar, cambiar de eje, tamaño |
| Flechas, Re Pág / Av Pág | Empujar un paso |
| X, Ctrl + D, Ctrl + Z / Y | Quitar, copiar, deshacer / rehacer |
| L, Tab, F7 | Luz de trabajo, ratón y panel, salir |

## Cómo funciona

- El escenario lo arma el código, así que no se modifica ningún mapa ni malla. Cada cambio es una línea de texto (`FCambioJE`) que se aplica
  encima al empezar: de qué pieza sale y qué se le hizo.
- `Content/Diseno/Mapa.txt` es el diseño del juego. `Saved/Diseno/Mapa.txt` es el de la PC y gana sobre el del juego solo en lo tocado ahí
  (`Base.txt` recuerda desde dónde partió). `Saved/Diseno/Historia` guarda las últimas 30 versiones. En patrulla cuenta solo el del juego.
- Las mallas grandes juntan cientos de objetos. `IslasJE` las separa en grupos de triángulos que se tocan. La malla original deja de dibujar esos
  triángulos y un componente propio los dibuja en su sitio nuevo.
- La pieza se reconoce por el actor, la malla, su posición original y la caja de la isla. Si una versión nueva cambia o quita esa pieza, el cambio
  se salta sin tocar otra (se exige la misma caja, con 1,5 cm de margen en total) y el panel dice cuántos no se aplican. No se borran del archivo.
- El choque se rehace sin las piezas movidas, también en las mallas invisibles que llevan la colisión de la mina (busca la parte con la misma caja).
- En el juego empaquetado hacen falta los triángulos en memoria: `JeanErickHerramientas` marca `bAllowCPUAccess` al cocinar las carpetas del escenario.
- `Tools/CrearMaterialesCreativo.py` crea los dos materiales de `Content/Creativo`.

## Límites

- Lo que el juego mueve por sí mismo (puertas, ascensores) se puede pintar o quitar, no mover.
- Mover un mueble mueve su aspecto y su choque, no el punto donde se pulsa E.
- Una malla repetida varias veces se edita entera, no por piezas.

## Pruebas

`-SinMenu -PruebaCreativo -UserDir=<perfil>` recorre todo (`CREATIVO_FIN ok=1`, fotos en `Saved/Creativo`). Repetir con el mismo perfil y
`-CreativoVerifica` comprueba que lo guardado vuelve a aparecer. `-CreativoMallas=` elige dónde. `-SinDiseno` juega sin ningún diseño.

## Publicar

**Publicar en el juego** pide confirmación y sube a `main` solo `Content/Diseno/Mapa.txt`, con `Content/Diseno/Enviar.ps1`: nunca sale solo ni
fuerza la subida. Si otra persona cambió la misma pieza antes, se respeta la suya y el panel lo dice. *Volver a uno guardado* recupera una versión
de `Historia` en la PC; para llevarla también al juego se publica otra vez. Un diseño que tape la ruta hace fallar `-PruebaPartida`, y el
actualizador se queda con la versión anterior. Para probar: `-PruebaCreativo -RepoDiseno=<clon de práctica con su propio origin>`.

## Colocar modelos nuevos

*Colocar algo nuevo* muestra la lista de `Source/JeanErick/CreativoLista.inl`: ruta, nombre en los dos idiomas y grupo. Son decorado: un cofre
colocado no tiene botín y un farol no trae luz propia. Las partes de la mina que no están en la lista se copian desde su sitio con Ctrl + D.
