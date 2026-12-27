# Galerías industriales y sondeo

Recursos para el revestimiento de las tres galerías de Veta-9. Las piezas se superponen a la estructura de Minas y Legado. Las láminas de Blender solo muestran lo añadido, sin el suelo, las escaleras ni las máquinas originales.

- Acceso y Casco se comparten en las tres salas. El conjunto 5 es un colector de presión, el 8 es el separador de mineral y el 10 es la jaula de la turbina.
- En Galerias.blend los tres equipos están en el mismo origen. Muestra solo uno a la vez. Generar.py usa cm, pivote del túnel, eje Y invertido al exportar y atlas M_V9_Maquina. Haz una copia antes de regenerar con Blender 5.3 y el argumento adicional `-- --reconstruir`.
- Ejecuta Importar.py mediante -ExecutePythonScript en el editor de UE 5.9. Los cinco conjuntos tienen dos niveles reducidos. No se añaden colisiones, mapas ni texturas. El sector 10 conserva el escalado especial del tramo corto.
- Esquirla y Arco están ocultos en el render de estudio. Son mallas de efecto de 100 cm. Sondeo.inl usa dos lotes instanciados y un máximo de 88 esquirlas y nueve arcos sin colisión ni sombras. Los fragmentos no son botín.
- Para las vistas usa -game -dx11 -SinMenu -ValidarVeta -FotosGaleriasVivas y un -UserDir aislado. Añade -SinGaleriasVivas para la comparación. PruebaSondeo captura la carga, la fractura, la caída y el monitor. SondeoTardio prueba ingreso tardío y rearme. ProbarGalerias comprueba la ruta antes de mover al jugador a una trampa.
- Validar.py lee los registros de Saved con los nombres GVNew, GVBase, GVDrill, GVTarde, GVRuta y GVViaje. El último usa -FotosViaje -ViajePacifico sin -ValidarVeta. Las pruebas silenciosas verifican los disparos de sonido, no la mezcla percibida.
