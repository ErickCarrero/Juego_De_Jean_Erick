# Retratos y selector

Las ilustraciones originales están en Filo.png y Archer.png. El HUD y las pestañas de Personajes usan las versiones de 128 × 128 en Content/Slate/Patrulla_*.png.

Retratos.py abre las escenas de Blender 5.3 de Arte/Ronin y Arte/Archer y renderiza las referencias de los rostros en Saved/ReferenciasPatrulla. Las ilustraciones finales se crearon a partir de esas referencias. El script conserva los originales y las imágenes del juego.

La vista giratoria del selector usa las mismas mallas esqueléticas de la partida. El estudio temporal de ModeloSelectorJE.h solo existe mientras está abierta la pantalla. Renderiza el personaje sobre Content/Slate/Anden.png. La portada de inicio se carga desde Content/Slate/Portada.png. El reposo lleva la katana a la cintura mediante EquipoJE. Las posiciones del arco y su cuerda se comparten con el combate en ArcoVisualJE.h. Al arrastrar se mueve la cámara. Inspeccionar otro personaje mantiene el equipamiento actual hasta pulsar Elegir.

## Comprobación

Abre Personajes desde el menú y desde la pausa. Alterna entre ambos retratos. Gira cada modelo, consulta las siete habilidades y comprueba que Volver mantiene al personaje equipado. Repite en inglés desde Opciones → Idioma.

## Idioma y pruebas

En Opciones → Idioma se elige Español o English. Se guarda por instalación en GameUserSettings.ini. TextosEN.inl contiene las cadenas de interfaz. JE_FORMATO valida con el compilador los formatos de las cantidades en ambos idiomas. Los nombres de red y los identificadores de juego se mantienen. Los textos incrustados en imágenes 3D y parte de los mensajes de inventario y eventos continúan en español.

Con -PruebaInterfaz -PruebaIdioma y un -UserDir separado se puede probar el cambio, ambos personajes, la entrada, el giro y el HUD. El segundo arranque con ese mismo directorio comprueba el idioma guardado. Las capturas quedan en Saved/Vistas. Añade -SelectorCuatro exclusivamente para la prueba visual de cuatro modelos repetidos. El servidor de RedVeta mantiene las dos plazas de la campaña. En una prueba de red local, el cliente con -RedQA -SelectorRed -PruebaInterfaz abre el selector de la pausa.
