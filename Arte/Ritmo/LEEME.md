# Bioprospectores · Animación en Blender 5.3

[Trío de cortes de Filo a media velocidad](Muestras/Filo.mp4) · [Fauna de Veta-9](Muestras/Fauna.mp4) · [Arco en el dojo](Muestras/Arco.png) · [Daga](Muestras/Daga.png)

Los vídeos son revisiones de Blender sin la mezcla de locomoción, los efectos ni las correcciones de manos de Unreal. Los cortes se presentan consecutivos, sin las transiciones del montaje. Los archivos de trabajo de los héroes usan el maniquí de Filo de 106 huesos. Cortes.py viste ese rig con el Ronin. El aspecto de Archer y sus accesorios se verifica en el juego.

## Alcance

### Carrera con la katana desenvainada

Generar con `blender -b --python-exit-code 1 -P Arte/Ritmo/CarreraKatana.py -- Arte/Ritmo/Filo`. El ciclo dura 28 intervalos a 60 fps. La capa desde spine_01 sigue al grupo Pasos y se mezcla antes de la vaina y los montajes. Los pies del archivo de Blender sirven para previsualizar la zancada. Unreal conserva las piernas de locomoción.

Importar con ImportarRitmo.py y `-SoloCarreraKatana`. Para reconstruir el grafo usar Tools/ConstruirBusquedaFilo.py con `-SoloBusquedaFilo`. Verificar con `-game -PruebaVistas -PruebaPostura -PruebaKatana` en un perfil aislado. Buscar CARRERA_KATANA con atras=1 en avance, sprint_armado y espalda, y atras=0 en movil.

### Personajes y acciones

- 25 secuencias de Filo. Incluyen los tres cortes, ataque fuerte, paso, círculo, impacto, guardia, giros, salida, frenada, marcha, carrera, sprint, salto y evasión. Se mantienen las poses estáticas de vaina y brazo. Agarre.py articula quince huesos de la mano en seis ataques.
- Archer conserva su carga, con aproximación al anclaje y una suelta animada a partir de 0,46 s. Los disparos anteriores a ese momento vuelven desde la pose alcanzada. La daga tiene un clip propio con contacto en el cuadro 14 de 60 a velocidad 1,65 (0,141 s). Los eventos de daño y el proyectil siguen en KitFilo. Humo conserva la trayectoria del frasco.
- Cinco gestos comunes. Avión y Sentarse cierran con una pose completa para evitar que una clave parcial herede el pie o la mirada anterior.
- Siete acciones para cada una de las tres criaturas con rig de Fauna. El movimiento del tórax, las alas y la mandíbula responde con desfase a la carga, el ataque y la caída. Nahra y las arañas articuladas por código quedan fuera de esta tanda.

## Reproducción

Desde la raíz del repositorio con Git LFS hidratado, Blender en PATH y una carpeta nueva por generación. Ritmo.py utiliza los generadores locales de Filo, Siro, Humo y Enemigos. Conserva los originales. Los controles editables de los personajes están en la línea de tiempo con marcadores y las acciones de fauna en el editor de acciones.

```powershell
$dest="$PWD/Saved/RitmoNuevo"
foreach ($grupo in 'Filo','Archer','Humo','Gestos','Fauna') {
    blender -b --python-exit-code 1 -P Arte/Ritmo/Ritmo.py -- "$PWD" "$dest" $grupo
}
blender -b "$dest/Filo/Filo.blend" --python-exit-code 1 -P Arte/Ritmo/Agarre.py -- "$dest/Revision/Filo"
blender -b --python-exit-code 1 -P Arte/Ritmo/validarRitmo.py -- "$PWD/Arte/Ritmo"
```

Tras revisar las poses, integrar manualmente las salidas en Arte/Ritmo. Los seis FBX y el archivo Filo.blend de Revision/Filo tienen prioridad. Omitir Filo_anims.blend, Filo_BrazoKatana y Filo_Vaina. Ejecutar ImportarRitmo.py mediante UnrealEditor-Cmd con -run=pythonscript. Las opciones -SoloArcherRitmo, -SoloGestosRitmo y -SoloAgarre limitan la reimportación. Buscar RITMO_IMPORT_OK y revisar cualquier RITMO_OMITIR. Validación de esta versión con 55 FBX y 21 ciclos, tolerancia de cierre de posición de 0,05 cm.

## Pruebas e incidencias

Usar -game -dx11 -UseFixedTimeStep -FPS=60 y perfiles -UserDir separados. Para Archer usar -PruebaInterfaz -PruebaArcher. Para cada una de las otras pruebas usar -SinMenu con -PruebaFilo, -PruebaGestos, -PruebaFauna o -PruebaCombate -Build=base. El seguimiento de fauna fue intermitente en el ensayo de oclusión, dos de tres en la primera ejecución y tres de tres en las dos repeticiones, una con -FixedSeed. La prueba de movimiento sigue detectando deslizamiento durante algunas transiciones. El cierre de los ciclos en Blender y el deslizamiento en el mundo miden fenómenos distintos.

El estudio por intervalos incluyó [poses de ataque](https://www.youtube.com/watch?v=Kq2L951viB4&t=352s) y [curvas y contacto de pies](https://www.youtube.com/watch?v=JQT9sT1YuAI&t=1809s).

[Comparar Archer en el dojo](Muestras/Comparar.html) · Abre el HTML local con las imágenes en la misma carpeta. La comparación del arco usa 6a5c6d0 como referencia y la daga conserva la de 1e25cb9. En la [preparación](Muestras/Alza.png) Archer lleva la cuerda desde el pecho y ancla la mano derecha junto al rostro. La orientación de la muñeca izquierda se calcula en Blender a partir del índice, el meñique y la palma. Unreal coloca la empuñadura entre el pulgar y el dedo medio. Se mantienen las duraciones de carga y suelta.
## Archer en combate

[Preparación anterior](Muestras/AlzaAntes.png) · [Carga aérea](Muestras/CenitCarga.png) · [Explosión](Muestras/CenitImpacto.png) · [Repliegue](Muestras/Repliegue.png) · [Cielo roto](Muestras/Cielo.png) · [Humo](Muestras/Humo.png)

Generar Archer y Humo por separado con Ritmo.py en un destino nuevo. El brazo derecho de Archer queda horneado en FK. Para volver a editar la cadena IK, reactivar su restricción y regenerar desde las poses del script en otra carpeta. ImportarRitmo.py con -KitArcher actualiza los seis clips de esta revisión y conserva la daga. Comprobar RITMO_IMPORT_OK 6.

En el aire, F dispara Cénit a los 0,30 s. Daño base máximo de 125, radio de 320 cm y atenuación lineal hasta el 35 %. Revisar los registros CENIT impacto y PRUEBA_FRASCO con -PruebaInterfaz -PruebaArcher. Ejecutar -PruebaInterfaz -PruebaTeclas y repetir con -Segunda en el mismo perfil aislado para verificar que persiste la reasignación.

## Archer · anclaje y puntería

![Codo anterior y actual en Blender. Mira, Repliegue y Cénit en Unreal](Muestras/ArcherMira.png)

Ritmo.py gira el brazo derecho sobre la línea entre el hombro y la muñeca y compensa la rotación de la mano en Tensar, Soltar y Cénit. En el cuadro 40 el codo queda a 142 cm y la muñeca a 151 cm. [Comparación de la última corrección desde el juego](Muestras/AntesDespuesCodo.png). La mira dorada señala adquisición de blanco, sin garantizar impacto. Las marcas de C y R muestran el destino al activar la habilidad. El círculo de Cénit indica el tiempo restante.

Con -PruebaInterfaz -PruebaArcher se disparan doce flechas verticales en el dojo. Comparar PRUEBA_CLAVADAS con los impactos en suelo de poder 0, descontando los que intercepten enemigos. Sólo se conservan las diez últimas flechas normales de suelo, sin colisión.

## Pies, peso y telas

AnimNode_BloqueoPies levanta el pie en vuelo al caminar y al detenerse, recoloca un pie cada vez al quedar quieto y no deja que la bola del pie baje del piso. FiloAnimInstance baja y adelanta la cadera en los cortes de Filo según la velocidad de la mano. La bufanda y las cintas tienen un plano límite bajo el ala del sombrero. El amortiguado de AnimDynamics es una fracción por segundo y debe ser menor que 1.

Con -PruebaFilo, añadir -PruebaParadas para detenerse en 32 fases de la zancada y -TrazaPies para registrar ambos pies en cada cuadro. Con -PruebaVistas, -PruebaAtaques guarda la carrera y los cortes de perfil. -ArcherQA elige a Archer en estas pruebas. Usar siempre -UseFixedTimeStep -FPS=60 para comparar.

Con Shift y la katana guardada, Filo usa `Filo_SprintNinja` completa. Con la katana en la mano corre a la misma velocidad con el trote de piernas y `Filo_CarreraKatana` en el torso, que lleva la espada hacia atrás. `PesoNinja` hace el paso entre las dos al sacar o guardar la hoja, y `bBusquedaSprint` apaga la búsqueda de poses solo en la ninja, porque elegía el trote. Archer la conserva. Revisar con `-PruebaVistas`, `-PruebaVistas -PruebaPostura -PruebaKatana` (sprint_armado y espalda con atras=1) y `-PruebaVistas -ArcherQA`.
