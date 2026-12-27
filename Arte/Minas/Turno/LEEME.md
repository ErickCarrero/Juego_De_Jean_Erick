# El último turno · galerías de Veta-9

Dos respiradores siguen en sus soportes. En la tercera plaza queda una manguera. El volante une los depósitos de bombeo. El rack se repite al otro lado del separador de mineral. Es atrezo sin interacción. No añade botín ni altera el recorrido.

## Archivos

- Turno.blend conserva piezas separadas, unidades en cm y enlaces relativos a los cuatro mapas de Legado. El grupo del volante está elevado para la lámina de estudio. El FBX usa el centro del volante como pivote.
- Turno.py para Blender 5.3. Guarda una copia antes de usar `-- --reconstruir`. La regeneración reemplaza el editable, las mallas, la lámina y Mallas.json.
- Importar.py requiere el editor completo de UE 5.9 con `-ExecutePythonScript=<ruta absoluta>/Importar.py -unattended -nullrhi`. El commandlet de Python no inicializa StaticMeshEditorSubsystem en esta instalación. Espera TURNO_IMPORT_OK. Solo sustituye los dos recursos de /Game/Minas/Turno.
- Un material por malla, M_V9_Maquina. Sin texturas adicionales. El conjunto de tres plazas tiene 11 124 triángulos y la válvula 1936. Los dos niveles reducidos apuntan al 39 % y al 16 %. Se descartan a 38 m. Las tres luces locales no proyectan sombras.

## Pruebas en Development

Usa una carpeta distinta para cada ejecución con `-UserDir=<nombre>/ -abslog=<nombre>.log`, con ruta absoluta. Usa -game -dx11 -RenderOffscreen -nosound -SinMenu.

1. -ValidarVeta -FotosLegado -FotosTurno -Pacifico. Añade -SinTurno en otra pasada para comparar. Las dos vistas laterales están en Saved y la frontal en Saved/FotosViaje/Legado10.png.
2. -ValidarVeta -ProbarGalerias para validar el suelo. Se incluye una traza de suelo independiente en Pozo6 porque su foto se solapa con la prueba de trampas.
3. -FotosViaje -ViajePacifico para el recorrido de ida y vuelta.
4. Ejecuta `python Validar.py fotos.log galerias.log viaje.log` con esos registros.

Audio para revisar con auriculares en partida. Espera cerca de la bomba, el separador y el ventilador. Las tomas mono duran unos 2,3 s y comparten una pausa de 29 a 54 s por oyente. La mezcla reduce la música al 77 % momentáneamente y respeta el ajuste de Opciones.
