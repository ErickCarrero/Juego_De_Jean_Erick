# Espacio alrededor de la plataforma

La tienda flota en órbita. La plataforma y el restaurante no cambian: esto es solo lo que se ve alrededor.
`EspacioJE` lo crea en cada equipo; no choca, no se replica y se oculta al alejarse de la plataforma.

- **Cielo** (`cielo.hlsl`, material `M_E_Boveda`): planeta, luna, sol, estrellas y galaxia calculados con la
  dirección de la mirada, por eso no se acercan al caminar. Sol, planeta y luna se colocan al inicio de `EspacioJE.cpp`.
- **Objetos a tamaño real** (`mallas.py`): estación de 3 km a 7,5 km, cinturón de asteroides de 2 a 34 km, rocas
  cercanas que giran, cargueros de 420 m.
- **Aire**: la atmósfera, las nubes y la niebla del mapa se apagan en la plataforma y vuelven al salir.
- **Otros lugares**: la mina, la nave por dentro y la sala están en el mismo mundo. La cámara de cada jugador deja de
  dibujarlos mientras está en la plataforma (`HiddenActors`, sin efecto en el otro jugador).

## Regenerar

1. `python hornear.py` hornea las texturas (`--prueba` las hace a 1024).
2. `blender -b --factory-startup -P mallas.py` exporta los FBX (`-- --fotos` guarda vistas en `Saved/esp`).
3. `Importar.py` con `UnrealEditor-Cmd -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11`. Debe terminar en
   `ESPACIO_IMPORT_OK`. `ESP_SOLO=materiales` rehace solo los materiales.

`-SinEspacio` lo quita para comparar la velocidad. `je.BrilloEspacio` cambia el brillo al empezar. En el registro aparecen `ESPACIO_LISTO` y `ESPACIO_AIRE`.

En el código de los materiales las texturas se leen con `TOMAR(textura, muestreador, uv)`, no con `.Sample`: si no, fallan en
DirectX 12 al empaquetar (`Failed to compile Material`, `Opcode Sample not valid`) y el juego avisa `invalid ShaderMap`.
