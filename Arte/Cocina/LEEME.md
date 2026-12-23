# Cocina viva

`blender -b -P Arte/Cocina/cocina.py` genera utensilios, ingredientes y platos en `FBX/`. Se importan con `Tools/ImportarPuerto.py` (`PUERTO=cocina`), que también crea `M_Vapor`. Los sonidos salen de `Tools/GenerarPulido.py --cocina` y `Tools/ImportarPulido.py` (`JE_SOLO_COCINA=1`).

`Source/JeanErick/CocinaViva` solo representa la fase del pedido: no cambia recetas, tiempos ni pagos, y no se replica. Coloca las manos por medio de `UKitFilo::Trabajo` y asoma la cámara mientras se cocina; caminar la suelta.

Pruebas, siempre con un `-UserDir` nuevo: `-SinMenu -CocinaSoloQA` (seis pedidos), `-CocinaFotos` añade una tira cada 0,28 s y `-CamaraJugador` la toma desde quien juega. En patrulla: `-RedVeta -RedQA -CocinaQA -Pacifico`.
