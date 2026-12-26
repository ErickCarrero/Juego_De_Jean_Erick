# Reposos, guardia y saludo

`Reposos.py` toma clips ya hechos y les suma cambio de peso, respiración, mirada y hombros. Los pies no se mueven del piso, las manos acompañan al pecho y el primer y el último cuadro coinciden.

| Clip | Quién | Duración | Qué hace |
|---|---|---|---|
| Filo_Idle | Filo | 6 s | pasa el peso de una pierna a la otra y mira a los lados |
| Filo_EnGuardia | Filo con la katana lista | 6 s | respira y se mece sin soltar el mango |
| Siro_Reposo | Archer | 7 s | cadera cargada a un lado, brazo derecho suelto, vigila más |
| Gesto_Saludo | los dos | 2,27 s | el saludo de antes, ahora con cadera, torso y cabeza |

```powershell
blender -b --python-exit-code 1 -P Arte/Reposos/Reposos.py
```
Lee `Katana.blend`, `Filo.blend` y `Gestos.blend`, que no cambia, así que se puede repetir. Los ajustes están en las cuatro funciones del principio. Ejecutarlo después de `Katana.py`, `Ritmo.py` o `Brazos.py`, porque esos pisan los FBX.

## En Unreal
1. `Arte/Ritmo/ImportarRitmo.py` con `-SoloReposos`: `RITMO_IMPORT_OK 3`, sin `RITMO_OMITIR`.
2. Compilar y ejecutar `Arte/Katana/ImportarKatana.py -SoloBusquedaFilo`: importa la guardia y rehace `ABP_Filo`. El estado `Quieto` elige el reposo con `PesoDosManos` (1 Filo, 0 Archer).
3. Pruebas: `-PruebaFilo`, `-PruebaInterfaz -PruebaArcher` y `-SinMenu -PruebaGestos`.

El caminar de Bruk y Vexi está en [Clientes](../Clientes/LEEME.md).
