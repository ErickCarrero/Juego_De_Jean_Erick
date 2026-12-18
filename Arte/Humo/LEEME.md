# Archer · Bomba de humo

| Antes · M2 | Ahora · M2 |
|---|---|
| ![Archer desaparecía por completo](../V0/Antes/Archer/interfaz_A14_humo.png) | ![Archer durante el lanzamiento](Juego/interfaz_A14_humo.png) |
| ![Final anterior](../V0/Antes/Archer/interfaz_A15_visible.png) | ![Material normal recuperado](Juego/interfaz_A15_visible.png) |

[Preparación](Juego/interfaz_A16_prepara.png) · [Nube](Juego/interfaz_A17_nube.png) · [Escena editable](../Ritmo/Humo/Humo.blend)

| Preparación · cuadro 10 | Caída · cuadro 19 | Espalda · cuadro 23 |
|---|---|---|
| ![Preparación](Frente.png) | ![Soltar](Perfil.png) | ![Espalda](Espalda.png) |

El personaje levanta el frasco con la derecha y lo suelta en el cuadro 15. El hueso ik_hand_gun transporta el frasco sin física y completa la caída en el cuadro 27. La animación en el sitio dura 38 intervalos a 60 FPS. El frasco cae 9 cm delante del centro de la cápsula. La nube aparece a los 0,45 s. Tras 60 ms de expansión arranca el sigilo de dos segundos. El lanzamiento es visible y la recarga empieza al pulsar M2. Ver [comparación en el dojo](ComparacionArcher.jpg), arriba la versión anterior y abajo la actual.

En el visor local, M_Velo usa el color de Eclipse y una trama de dos píxeles de cada cinco. Es transparencia simulada. El posproceso de contorno puede oscurecer los bordes y la trama puede percibirse en movimiento. Se mantiene la ocultación de armas y el comportamiento de la IA. La presentación remota no se ha verificado en red.

## Regeneración

Partir de la raíz del repositorio con Blender 5.3.1 en PATH. Usar un directorio nuevo. No ejecutar sobre una edición manual. El generador reutiliza los controles IK de Siro, el esqueleto de 106 huesos de Filo, el atlas de V0 y las luces de Ronin. No modifica esas fuentes.

```powershell
blender -b --python-exit-code 1 -P Arte/Humo/Humo.py -- "$PWD/RevisionHumo" "$PWD"
blender -b "$PWD/RevisionHumo/Humo.blend" --python-exit-code 1 -P Arte/Humo/validar.py
```

Revisar el resultado antes de reemplazar los archivos del grupo. El importador escribe AN_Humo, M_Velo, M_Capsula y las cuatro texturas en Content/Personajes/Humo. La pieza rígida SM_D_F9Humo se carga desde Distrito/Forja por Forja::Movil. Avisar al equipo antes de reimportar. No es necesario regenerar nada para jugar.

```powershell
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript "-script=$PWD/Arte/Humo/ImportarHumo.py" -unattended -dx11 -AllowCommandletRendering -RenderOffscreen
```

Buscar HUMO_OK 0.633333 y V0_OK. El frasco tiene 796 triángulos y no añade colisión. Cuatro mapas de 2048² salen de Blender. La trama se genera en el material de Unreal. La escena de referencia incluye a Filo para escala y usa transparencia de estudio.
