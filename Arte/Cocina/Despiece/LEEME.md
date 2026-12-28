# Sala de despiece · Puerto Dudoso

Desde la entrada de personal, sigue hasta la cocina y gira hacia el oeste. La mesa exhibe un fundidor. La preparación de pedidos sigue en los puestos originales. No hay una nueva receta ni interacción en la mesa.

La fachada oeste pasa de X −260 a −1260 cm, una estimación basada en la captura del patio. La ventanilla sigue centrada en X 585. La ampliación ocupa X −1165 a −165 e Y −2690 a −1450 en el espacio local de la tienda. El piso continúa en Z 2. Hay 6 m de paso bajo el dintel, medidos de lado a lado.

## Archivos y reproducción

- Despiece.blend incluye SM_L_Anexo (cascarón completo) y SM_L_Despiece (sala). Las texturas y los materiales son los del restaurante. El cascarón se oculta en la vista de montaje. El escenario de Unreal aporta las incubadoras, muestras, cultivos y luces.
- Blender 5.3 en segundo plano con -P Arte/Cocina/Despiece/despiece.py. Para regenerar, guarda primero las ediciones manuales en otra carpeta y añade -- --regenerar. El script deriva el perímetro de Arte/Restaurante/edificio.py en memoria. Si se modifica muros(), vuelve a revisar ambos edificios.
- Para la lámina de montaje abre el .blend con -b y ejecuta -P Arte/Cocina/Despiece/Vista.py.
- UnrealEditor-Cmd con -run=pythonscript y -script apuntando a Importar.py. Verifica DESPIECE_OK. Solo escribe las dos mallas nuevas de /Game/Nave/Cocina.
- RestauranteJE coloca las colisiones y luces. NaveTiendaBlockout abre el tabique cuando existe restaurante. CocinaViva monta los especímenes. CocinaIndividual reconoce el área para el HUD y el inventario seguro.
- Prueba en Development con -game -SinMenu -DespieceQA y un UserDir aislado. Revisa DESPIECE_QA, las tres capturas Sala1, Sala3 y Sala5 y la prueba de pedidos -CocinaTeclasQA -DespensaQA.
