# Sonidos del ferrocarril de Veta-9

Ejecutar `python Vias.py carpeta_nueva` con NumPy. Revisar las doce tomas antes de sustituir los WAV de esta carpeta. Importar con `UnrealEditor-Cmd.exe JeanErick.uproject -run=pythonscript -script=<ruta absoluta de ImportarVia.py> -nullrhi -unattended`. Añadir `-SoloBocina` para importar únicamente las tres variantes de la bocina de goma sintetizadas en Vias.py. Buscar VIA_AUDIO_OK.

- Via_Cambio dura 0,69 s. El segundo golpe coincide con el final del giro de 78°.
- Via_Rodaje se activa cada 184 cm sobre la vía. La carga aumenta ligeramente la ganancia.
- Via_Freno marca la llegada al tope y el nuevo enganche. Mantener pulsado el avance frente al tope no debe repetir el sonido.

Tres variantes mono de 48 kHz y 16 bits por evento. El volumen se controla con Efectos. El código de reproducción está en AgujasVeta.cpp y CarretillaJE.cpp.
