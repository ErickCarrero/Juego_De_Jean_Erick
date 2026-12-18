# Veta-9 · Ferrocarril

La boca está excavada en la montaña con Boca.py. El empalme con la vía de la colonia comienza en X=-8530 cm. Para recorrer el pasillo de ida y vuelta, ejecutar -SinMenu -ValidarVeta -RecorridoVeta -SoloTunel y comprobar PASEO_TUNEL_OK sin ATASCO. Empalme.py retira los últimos seis segmentos de la vía antigua en la colonia. Ferrocarril.py conecta la curva con el centro del portón de cuarentena y añade el apartadero del vagón móvil. La prueba -PruebaTren registra CRUCE_VAGON al empujarlo hacia el interior. La línea central termina en un tope pasado el eje del pozo. Los ramales siguen el descenso, las galerías 5, 8 y 10, los anillos superiores e inferiores, las rampas y el acceso a la gruta. Se mantienen los huecos de salto.

![Túnel desde la colonia](EntradaJuego.png)
![Paso por el pozo](CruceJuego.png)

Las cuatro tolvas azules con banda turquesa almacenan una muestra cada una. Usar E con la muestra en mano y volver con las manos libres para recogerla. Son depósitos fijos de expedición. Se vacían al preparar la siguiente salida. Hay una en la explanada, otra en el viaducto, otra en la galería 5 y la última en el desvío hacia la gruta. Las otras diez son de ambientación.

## Regeneración

Desde la raíz, elegir un destino que todavía no exista. Se reutiliza el atlas M_Minas de Blender. La prueba superpone las colisiones de las tolvas y el socavón a la mina base. Los rieles y las traviesas no tienen colisión.

```powershell
blender -b --python-exit-code 1 -P Arte/Minas/Ferrocarril/Ferrocarril.py -- "$PWD" "$PWD/RevisionTren"
blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/Ferrocarril/RutaTren.py -- "$PWD/RevisionTren"
```

Revisar los renders antes de sustituir los FBX, el catálogo y el editable. Importar con UnrealEditor-Cmd.exe y el proyecto, usando -run=pythonscript -script=<ruta absoluta a ImportarTren.py> -nullrhi -unattended. Buscar MINAS_IMPORT_OK.

Ejecutar el juego con -SinMenu -ValidarVeta -UserDir=<perfil de prueba> y por separado -PruebaTren y -ProbarGalerias. Revisar cuatro líneas VAGON guardar=1 retirar=1, las fotos y los contadores de fallos de pozo, galerías y gruta.
