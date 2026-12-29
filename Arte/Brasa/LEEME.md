# Brasa (PROVISIONAL): el tanque

Un horno que camina; su escudo es la puerta del horno. Idea de Jean (Titán de Destiny + Escanor), con nombre, aspecto y poderes propios.
Habilidades, teclas y pruebas: [Docs/Brasa.md](../../Docs/Brasa.md).

## Rehacerlo

    python Arte/Brasa/brasa.py     # malla, esqueleto, texturas de 4096 y Brasa.blend (~1 min)
    python Arte/Brasa/anim.py      # Anims/Brasa_*.fbx
    python Arte/Brasa/ataques.py   # Anims/Brasa_*.fbx de pelea, espera y carrera
    python Arte/Brasa/emblemas.py  # iconos y mallas de fuego
    python Arte/Brasa/salto.py     # altura del salto frente al de Filo

Sirve Python 3.13 con `bpy` 5.3 y `numpy`, o `blender -b --factory-startup --python-exit-code 1 -P <archivo>`.
`ImportarBrasa.py` lo lleva todo a `/Game/Personajes/Brasa` desde el editor (`-SoloMaterial` o `-SoloClips` para una parte) y usa `Tools/MaterialBrasa.py`.
`piezas.py` son las herramientas de modelado y pintura; `cuerpo.py`, las piezas de la armadura.

## Archivos

| Archivo | Qué es |
|---|---|
| `SKM_Brasa.fbx` | Cuerpo. Ranuras `Brasa`, `Linea` (tinta) y `Fuego`. Morphs `Caida`, `Vuelo`, `Sesgo`, `Onda` (tela), `Apagar` (0 = llamas de la chimenea normales, 1 = apagadas, negativo = más grandes) y `Chorro` (0 = nada, 1 = fuego en las suelas) |
| `SKM_Brasa_Puerta.fbx` | Puerta-escudo con el mismo esqueleto, sujeta a `lowerarm_l` |
| `SM_Brasa_Puerta.fbx` | La misma puerta suelta, para plantarla en el suelo |
| `T_Brasa_Color` | Color (sRGB) |
| `T_Brasa_Mascara` | R brochazo (.5 neutro), G admite borde de luz, B metal |
| `T_Brasa_Calor` | R = 1 - 4 x distancia a la grieta, G = orden en que aparecen, B = brillo propio (brasas, ojos) |

Color de vértice: R oclusión, G grosor de la tinta. El material `Brasa` debe ser de dos caras: las chapas no tienen cara interior.

Grietas según el Calor `c` (0 a 1): se ven donde `G > .60 - .24c`; ancho `.012 + .022c`; halo hasta `.20 + .1c`; intensidad `max(0, c - .12) x 2.4`.

## Esqueleto

Los 106 huesos de `SKM_Filo_Cuerpo` con los mismos nombres y giros de reposo, y otras medidas (cadera a 107 cm, no a 96).
Usa el esqueleto común `SK_Mannequin`, como Vado y Giro. Los clips llevan `SKM_Brasa` como origen de medidas (`retarget_source_asset`, lo pone `ImportarBrasa.py`): sin eso Unreal separa los brazos del pecho. Los pies se corrigen en `PoseVado.cpp`.
Probado en Blender con Idle, Caminar, Correr, Golpe, Saltar y Guardia de Filo, y con Ataque1 y Ataque3 de katana. Al caminar, la punta de la bota baja hasta 6 cm bajo el piso: hace falta el IK de pies.

## El salto que flota (pedido de Jean, 2026-12-28)

Un solo salto, sin segundo toque. Mantener la tecla empuja hacia arriba cada vez más rápido; soltarla corta el empuje.

- `JumpMaxCount = 1`, `JumpMaxHoldTime = 1.15`, `bApplyGravityWhileJumping = false`
- cada cuadro, `JumpZVelocity = (300 + 180 x JumpKeyHoldTime) x MultSalto`; empuje mínimo de 0,18 s aunque sea un toque
- resultado calculado: toque 113 cm, sostenido 595 cm en 1,67 s. Filo, con su doble salto, 621 cm en 1,59 s (gravedad 980)
- animaciones: `SaltoInicio` (17 cuadros), `Flotar` (bucle, 40), `Caer` (bucle, 30), `Aterrizar` (23), a 30 por segundo; `Chorro` a 1 y `Apagar` a -.55 mientras empuja
