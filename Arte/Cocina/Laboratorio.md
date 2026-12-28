# Cocina de personal

El eje local de los cuatro modelos es Z arriba, frente hacia -Y y escala en centímetros. Incubadora y Cultivo tienen el origen en su apoyo. Se reutilizan el atlas de Puerto, el vidrio de los clientes y las dos mallas de fauna de Siro. No se generan colisiones.

Para volver a exportar desde Blender 5.3, guarda primero una copia de cualquier edición manual. Ejecuta `blender -b --python-exit-code 1 -P Arte/Cocina/laboratorio.py -- --regenerar`. Sin la última opción el generador protege el archivo existente. El segundo paso usa UnrealEditor-Cmd con `-run=pythonscript -script=<ruta absoluta a ImportarLaboratorio.py> -AllowCommandletRendering`. Solo reemplaza SM_C_Acceso, SM_C_Incubadora, SM_C_Cultivo y SM_C_Esporas en /Game/Nave/Cocina. Verifica LAB_OK.

Para probar el recorrido a pie con E, usa un perfil vacío y separado en desarrollo con `-SinMenu -CocinaTeclasQA -DespensaQA -dpcvars=je.CuotaInicial=100000 -UserDir=<perfil>`. Se esperan cinco pedidos, saldo 1382 y una brasa restante. Sin DespensaQA no se regalan ingredientes. El ensayo de seis pedidos con casillero usa `-CocinaSoloQA` en lugar de ambas opciones de cocina. Revisa EntradaSolo.png y EstufaSolo.png. Comprueba que el cambio de ambiente termine al salir del comedor y que las dos estaciones sigan accesibles por ambos lados.
