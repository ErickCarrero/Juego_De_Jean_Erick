# Archer · Trazo

![Antes y después](Archer_antes_despues.jpg)

Modelo de Archer con el mismo acabado dibujado que Filo: pintura propia, contorno de tinta y sombra en dos tonos, en noche, plata y amatista. Reemplaza a `SKM_EclipseViento` con el mismo nombre, esqueleto de 106 huesos, huesos de tela (`manto_*`, `lazo_*`) y formas `Caida`, `Vuelo`, `Sesgo` y `Onda`. El código no cambia. La daga sigue siendo la de Umbral y el arco está en [Arco](../Arco/LEEME.md).

| Archivo | Qué hace |
|---|---|
| `trazos_archer.py`, `atlas_archer.py` | Pintan `T_Archer_Color`, `T_Archer_Mascara` y `T_Archer_Luz` (4096) con los pinceles de `Arte/Ronin` |
| `archer.py` | Construye la malla y el contorno. Usa partes de `Arte/Ronin/ronin.py` y el esqueleto de `Arte/Archer/Tormenta`. Deja `Archer.blend` y el FBX |
| `ImportarArcher.py` | Importa texturas, material y malla. `-SoloMaterial` deja la malla como está |
| `Tools/MaterialArcher.py` | Crea `M_ArcherAnime`, `MI_ArcherAnime` y `M_ArcherLinea` a partir de `MaterialFilo.py`, sin tocar los de Filo |

Si cambia `ronin.py`, vuelve a generar Archer y revísalo: comparte sus funciones.

## Regenerar

Desde la raíz del repositorio. El atlas necesita un Python con numpy y Pillow (sirve el de Blender).

```powershell
python Arte/Archer/Trazo/atlas_archer.py
blender -b --factory-startup --python-exit-code 1 -P Arte/Archer/Trazo/archer.py
UnrealEditor-Cmd.exe "$PWD/JeanErick.uproject" -run=pythonscript -AllowCommandletRendering -dx11 "-script=$PWD/Arte/Archer/Trazo/ImportarArcher.py"
```

Buscar `ARCHER_RANURAS ['Amatista=MI_ArcherAnime', 'Linea=M_ArcherLinea']` y `ARCHER_OK`. Las dos ranuras deben llamarse así; con otros nombres Unreal deja ranuras de sobra al reimportar.

## Revisar

- `-PruebaVistas -PruebaModelo -ArcherQA`: seis vistas, piernas y zancada. Sin `-ArcherQA` sale Filo.
- `-PruebaVistas -PruebaCarrera -ArcherQA`: ataque y arranque a correr. `-CarreraYaw=20` lo mira casi desde atrás.
- `-PruebaInterfaz -PruebaArcher`: habilidades y selector. `PRUEBA_HUMO` debe salir con `ok=1`.

El arco se queda en la mano con la daga. Solo pasa a la espalda en gestos, trabajo, carga y asiento. La capa de carrera de Filo usa `Filo_SprintKatana` para que la hoja quede fuera del cuerpo.

![Correr después de atacar](Correr_antes_despues.jpg)
