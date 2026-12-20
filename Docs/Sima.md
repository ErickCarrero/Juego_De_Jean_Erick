# Veta-9 · La sima

## Recorrido para probar

1. Entra por la brecha central del portón. Sigue el recorrido al montacargas y sube a operaciones. Los uniformes azules llevan galones dorados. Hay tres oficiales abatidos.
2. Acércate al pulsador bajo el monitor y pulsa **E** una vez. El taladro continúa aunque salgas de la sala. La segunda pulsación conserva el progreso.
3. Al terminar los 60 segundos, espera a que caiga el mineral. Salta hacia el interior del pozo desde la pasarela. Las caídas fuera de la abertura siguen penalizadas. El paso a la sima se realiza en el mismo mapa.
4. Elige una de las dos galerías. Las crías y los murciélagos son fauna ambiental. Huso usa mordidas. La Viuda de cobre añade tres dosis de veneno al hacer daño. La Matriarca también tiene embestida y barrido.
5. Comprueba el objetivo de la sima y la barra de Nahra al acercarte. Con **F6** puedes alternar el modo pacífico. Los aros turquesa del desembarco y del extremo opuesto permiten regresar con **E** incluso con botín en las manos. Para soltarlo usa **G**. El sondeo vuelve a empezar con una expedición nueva.

## Recursos y pruebas

- El archivo editable es `Arte/Minas/Sima.blend`. Para reconstruir los FBX ejecuta `Arte/Minas/Sima.py` en Blender desde la carpeta de arte, después `ImportarSima.py` con Unreal Python. El generador usa las funciones de `Minas.py` y `Abandono.py` y el atlas de la mina. Regenerar sobrescribe los cambios manuales.
- `Arte/Eclipse/README.md` describe cómo regenerar a Archer. Conserva el esqueleto de los personajes y sus animaciones.
- Prueba del recorrido con Unreal Editor en modo juego y un directorio de usuario de pruebas separado. Usa `-SinMenu -PruebaSima -ValidarVeta -UseFixedTimeStep -FPS=60 -UserDir=<perfil_de_pruebas>`. Incluye desplazamiento por la barricada, cambios de posición entre puntos de interés, activación del taladro, descenso, combate y daño de prueba a la jefa. Las capturas van a `Saved/FotosViaje` en ese perfil.
- El argumento `-PruebaSima` es solo para verificación. Para una partida normal no hace falta ninguna opción de prueba.


## Comprobación de carga en solitario

Repite la prueba anterior con otro perfil y añade `-AroEntrada`. La variante predeterminada recoge equipo del suelo y utiliza el aro del fondo. La alternativa recoge una muestra y usa el de entrada. Verifica en ambos registros `SIMA_TOMAR ok=1`, `SIMA_CARGA regreso=1 misma=1` y `SIMA_CASILLERO ok=1`. La última comprobación exige que el casillero devuelva la misma pieza, conserve su precio y recupere su ocupación inicial. Las capturas son AroConPremio, RegresoConPremio, PremioCasillero y PremioRetirado.
