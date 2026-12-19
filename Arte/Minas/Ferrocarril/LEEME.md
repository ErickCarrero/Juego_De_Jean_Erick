# Veta-9 · Ferrocarril

La boca está excavada en la montaña con Boca.py. El empalme con la vía de la colonia comienza en X=-8530 cm. Para recorrer el pasillo de ida y vuelta, ejecutar -SinMenu -ValidarVeta -RecorridoVeta -SoloTunel y comprobar PASEO_TUNEL_OK sin ATASCO. Empalme.py retira los últimos seis segmentos de la vía antigua en la colonia. Ferrocarril.py conecta la curva con el centro del portón de cuarentena y conserva la única vía de la derecha para el vagón móvil. La prueba -PruebaTren registra CRUCE_VAGON al empujarlo hacia el interior. La línea central termina en un tope pasado el eje del pozo. Los ramales siguen el descenso, las galerías 5, 8 y 10, los anillos superiores e inferiores, las rampas y el acceso a la gruta. Se mantienen los huecos de salto.

![Túnel desde la colonia](EntradaJuego.png)
![Paso por el pozo](CruceJuego.png)

Las cuatro tolvas azules con banda turquesa almacenan una muestra cada una. Usar E con la muestra en mano y volver con las manos libres para recogerla. Son depósitos fijos de expedición. Se vacían al preparar la siguiente salida. Hay una en la explanada, otra en el viaducto, otra en la galería 5 y la última en el desvío hacia la gruta. Las otras diez son de ambientación.

## Cambios de vía

Con el vagón alineado, E toma o suelta el manillar por detrás. Encima del vagón, E permite sentarse o bajar. W y S siguen el trazado sin depender de la orientación de la cámara. La velocidad máxima en vía es el triple de la de suelo libre. Suelta W y S y mantén A o D medio segundo para salir. Para volver a encarrilar, alinear el vagón sobre un tramo recto y avanzar sin pulsar A ni D. Tras soltar la dirección lateral hay 0,65 s de margen para maniobrar. Los pares de reflectores turquesa señalan el trazado activo en cada desvío.

Acercarse a la palanca con las manos vacías o empujando el vagón. E selecciona la otra ruta. Si el vagón ocupa la aguja, retroceder hasta despejarla. El vagón se recoge en la vía del cabrestante. En ese apartadero también se puede descargar. Al cruzar el portón, pasar de puente a descenso para bajar al pozo. En las galerías 5, 8 y 10 se puede seguir bajando o desviarse a la galería. La última palanca alterna entre la gruta y el depósito. Las tolvas fijas siguen siendo topes de carga. Desde las mesetas 3 y 7 se accede a las rampas superiores y profundas. Las agujas de las rampas alternan entre el siguiente piso y el anillo local. En el anillo se elige el sentido.

El montacargas tiene cinco paradas. Pulsa E junto al botón del andén para llamarlo. Dentro, pulsa E en el centro para subir o cerca del panel lateral para bajar. En los extremos solo se ofrece la dirección disponible. El botón y la compuerta de las tres galerías inferiores están al oeste de la cabina.

Usa -PruebaAndenes para verificar el guiado desde la colonia y el descenso y regreso en ascensor. -PruebaRamales recorre las dos rutas interiores con el carro. Usa los parámetros de validación de abajo y un perfil distinto en cada prueba.

![Vía al puente](HaciaPuente.png)
![Vía hacia las galerías](HaciaDescenso.png)

## Prueba en Unreal

Ejecutar con -game -SinMenu -ValidarVeta -PruebaAgujas -UseFixedTimeStep -FPS=60 y -UserDir apuntando a un perfil de pruebas. El paseo inicial sale al puente, vuelve en reversa y cambia a la bajada. A continuación se coloca el personaje y el carro en el apartadero para bajar con una muestra. Comprobar VIA_LIBRE libre=1 y reenganche=1, CAMBIO_QA Fondo, las capturas y PALANCA_QA en ambos sentidos para cada destino. Con -RegresoVagon se sustituye el repaso individual de palancas por el regreso por la misma vía. Comprobar VUELTA_VAGON rampa=1 carga=1 guiado=1.

## Regeneración

Desde la raíz, elegir un destino que todavía no exista. Se reutiliza el atlas M_Minas de Blender. La prueba superpone las colisiones de las tolvas y el socavón a la mina base. Los rieles y las traviesas no tienen colisión.

```powershell
blender -b --python-exit-code 1 -P Arte/Minas/Ferrocarril/Ferrocarril.py -- "$PWD" "$PWD/RevisionTren"
blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/Ferrocarril/RutaTren.py -- "$PWD/RevisionTren"
```

Red.py muestrea la superficie de Minas.blend en ambos rieles y genera RedVeta.inl a partir de las mismas líneas que usa Blender. Copiar ese archivo en Source/JeanErick junto con cualquier actualización del trazado. Ejecutar python Arte/Minas/Ferrocarril/ComprobarAgujas.py para verificar los 32.768 estados y el regreso por la misma ruta. No editar a mano el archivo generado.

Revisar los renders antes de sustituir los FBX, el catálogo y el editable. Importar con UnrealEditor-Cmd.exe y el proyecto, usando -run=pythonscript -script=<ruta absoluta a ImportarTren.py> -nullrhi -unattended. Buscar MINAS_IMPORT_OK.

Ejecutar el juego con -SinMenu -ValidarVeta -UserDir=<perfil de prueba> y por separado -PruebaTren y -ProbarGalerias. Revisar cuatro líneas VAGON guardar=1 retirar=1, las fotos y los contadores de fallos de pozo, galerías y gruta.

## Frentes abandonados

Ferrocarril.py ejecuta Frentes.py después de Tolvas. Los cuatro extremos superiores tienen topes, tolva de clasificación, perforadora, grúa y descarga abandonada. Los cuatro inferiores tienen puestos laterales para dejar libres los saltos. Las vagonetas de estos puestos son estáticas. El vagón de expedición mantiene su recorrido. SM_M_Frentes usa el atlas de Minas y suma 36 420 triángulos entre los ocho destinos.

Genera en una carpeta nueva para conservar ediciones manuales del .blend. Para reimportar solo SM_M_Frentes, define VETA_FRENTES=1 en el proceso que ejecuta ImportarTren.py. Comprueba el paso con RutaTren.py y ComprobarAgujas.py. En el juego, -SinMenu -ValidarVeta -FotosFrentes guarda Frente0 a Frente7 en Saved/FotosViaje. Prueba los ramales con -PruebaRamales y la vuelta con -PruebaAgujas -RegresoVagon en ejecuciones separadas.

[Grúa](GruaJuego.png) · [Descarga](DescargaJuego.png)

## Veta-9 · Remache

[Remache](../Remache/LEEME.md) aporta las nuevas piezas visuales del vagón, las catorce tolvas y los cuatro carros de la colonia. El trazado, los pivotes y las colisiones siguen definidos en los archivos originales.
