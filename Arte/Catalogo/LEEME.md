# Guía de campo

El catálogo usa una lámina de 1024 × 640 con ocho columnas y cinco filas de 128 px. La última celda sirve de reserva. Los números del inspector son estables aunque cambie el orden de los filtros.

Abre Catalogo.blend en Blender 5.3 para pintar T_Catalogo. Exporta el resultado a Content/Slate/Catalogo.png y vuelve a empaquetar la imagen en el archivo de Blender. Guarda una copia de las correcciones a mano antes de regenerar.

`blender -b --factory-startup --python-exit-code 1 --python Arte/Catalogo/Pintar.py -- --replace` reconstruye el archivo editable y la lámina. Sin --replace el script protege ambos.

Las fichas usan los datos de juego en Source/JeanErick/Catalogo.inl. Prueba con -PruebaInterfaz -PruebaCatalogo y un -UserDir aislado. Añade -IdiomaEN para la versión inglesa. Revisa la ficha seleccionada tras derecha, abajo y confirmar.
