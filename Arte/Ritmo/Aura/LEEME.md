# Cénit · aura de Archer

En el aire, mantener F. Dos capas de llamas y chispas ascienden a contragiro. El material aditivo usa el color de los vértices y el parámetro Brillo. KitFilo sincroniza su fase con la suspensión. El disparo, la cancelación y el cambio de personaje retiran el efecto.

Generar con Blender 5.3 en una carpeta nueva para conservar la edición manual.

```powershell
blender -b --python-exit-code 1 -P Arte/Ritmo/Aura/Aura.py -- "$PWD/RevisionAura"
```

Revisar Aura.png antes de sustituir el editable y el FBX. Ejecutar ImportarAura.py en Unreal con -run=pythonscript -dx11 -AllowCommandletRendering -RenderOffscreen. Verificar AURA_IMPORT_OK. Usar -PruebaInterfaz -PruebaArcher -PruebaSuspension en un perfil aislado y revisar CenitAire y CenitLimite.
