# Suspicious Goods
Desarrollo · repositorio Juego_De_Jean_Erick

Juego coop en tercera persona hecho en Unreal Engine 5.9 (C++). Proyecto: `JeanErick`.

## Qué hay en el repositorio

- `.gitignore`: deja fuera lo que Unreal genera solo (`Binaries`, `Intermediate`, `Saved`, `DerivedDataCache`, `.vscode`, `.sln`).
- `.gitattributes`: manda los `.uasset`, `.umap` y otros archivos grandes a Git LFS.
- `Source/JeanErick/NaveTiendaBlockout.h/.cpp`: la nave-tienda armada con cubos de colores (blockout). Se arrastra al nivel y se arma sola.

## La nave en bloques

Plano visto desde arriba (el fondo de la nave es +X, la entrada es -X):

```
                 (fondo de la nave)
 +-----------------------------------------------+
 | [Computadora]  [Mostrador de ventas]  [Bodega] |
 |                                               |
 | T        [Exh] [Exh] [Exh]                    |
 | a                                [Misiones]   |
 | b        [Exh] [Exh] [Exh]                    |
 |                                               |
 +---------------[  Entrada  ]-------------------+
                 (clientes entran)
```

Colores: ventas naranja, exhibidores azul, tablero verde, misiones amarillo, computadora morado, entrada celeste, bodega rojo.
La bodega/rampa todavía no estaba en el plano; es una propuesta y se puede apagar.

En el panel **Details** del actor, en la sección **Nave**, se puede cambiar: largo, ancho, alto de paredes, ancho de la entrada, techo, filas y columnas de exhibidores, separación, colores y carteles.

## Pasos para Fred (CMD)

Todo en la carpeta del proyecto, la que tiene `JeanErick.uproject`:

```
cd C:\Users\notch\Documents\JeanErick\JeanErick
```

### 1. Traer los cambios

Primero acepta (Merge) el Pull Request en GitHub. Luego:

```
git lfs install
git pull origin main
```

Revisa que ahora existan `.gitignore`, `.gitattributes` y `Source\JeanErick\NaveTiendaBlockout.cpp`.

### 2. Compilar

1. Cierra Unreal.
2. Clic derecho en `JeanErick.uproject` > **Generate Visual Studio project files** (o en Unreal: Tools > Refresh Visual Studio Code Project), para que VS Code vea los archivos nuevos.
3. En VS Code: `Ctrl+Shift+B` y elige **JeanErickEditor Win64 Development Build**.

Si prefieres CMD, esto hace lo mismo:

```
"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" JeanErickEditor Win64 Development -Project="C:\Users\notch\Documents\JeanErick\JeanErick\JeanErick.uproject" -WaitMutex
```

Tiene que terminar con `Result: Succeeded`. Si sale un error, copia el texto del error y pásaselo a Claude.

### 3. Poner la nave en el nivel

1. Abre `JeanErick.uproject`.
2. En el **Content Browser**, entra a **C++ Classes > JeanErick** y arrastra **NaveTiendaBlockout** al nivel (o búscalo como "Nave Tienda" en el panel Place Actors).
3. Con el actor elegido, presiona `End` para apoyarlo en el suelo.
4. Mueve el **PlayerStart** delante de la entrada celeste (afuera de la nave, mirando hacia adentro).
5. Presiona **Play** y camina por la tienda.
6. Guarda el nivel (`Ctrl+S`).

### 4. Primer commit del proyecto

```
git lfs install
git add .
git status
```

En `git status` no deben aparecer `Binaries`, `Intermediate`, `Saved` ni `DerivedDataCache`. Si están, avisa antes de seguir.

```
git commit -m "Proyecto JeanErick inicial con la nave en bloques"
git branch -M main
git push -u origin main
```

Para Jean: `git lfs install`, luego `git clone https://github.com/ErickCarrero/Juego_De_Jean_Erick.git`, compilar igual que en el paso 2 y abrir el `.uproject`.

Regla de oro: no editen el mismo mapa (`.umap`) al mismo tiempo, porque Git no puede juntar dos cambios de un mapa.
