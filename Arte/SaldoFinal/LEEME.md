# Arte de Saldo Final (PRUEBA / PROVISIONAL)

Todo sale de código, con Blender como módulo de Python (`bpy`) y numpy. Nada viene de bibliotecas externas.

1. `plano.py` dibuja la planta, comprueba los pasillos y escribe `Source/JeanErick/SaldoPlano.inl` y `SaldoCasco.inl`. Termina con `fallos 0`.
2. `texturas.py` hornea las texturas en `Texturas/`.
3. `hacer.py` genera las mallas en `FBX/` y `Mallas.json` (usa `base.py`, `criaturas.py`, `muebles.py` y `materiales.py`). `ver.py` hace láminas para revisarlas.
4. `Importar.py`, en el editor con render (`-ExecutePythonScript`), importa todo a `/Game/SaldoFinal`. Termina con `SALDO_IMPORT_OK`.
5. `sonidos.py` sintetiza los WAV de `Arte/Sonidos/Saldo` e `ImportarSonidos.py` los importa. Termina con `SALDO_SONIDOS_OK`.

Las criaturas van por piezas (torso, cabeza, brazos y piernas) y las mueve `ClienteSaldo.cpp`. Los letreros tienen una malla por idioma.
Si cambias un punto del plano, vuelve a correr `plano.py` y compila.
