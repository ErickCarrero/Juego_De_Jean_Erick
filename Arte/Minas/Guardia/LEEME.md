# La última guardia · Sima de Veta-9

[Dirección visual](Concepto.png) · [Planta y alzado](Plano.svg) · [Estudio en Blender](Estudio.png)

El boceto muestra la intención de luz y silueta. La planta simplifica el relieve y usa los puntos de Sima.inl. La roca central separa dos recorridos. Al caer se ve una luz cálida a la derecha. El casco y el cable cortado cuentan por qué el puesto sigue encendido y vacío. Al volver por la otra galería, la segunda lámpara apunta hacia la entrada.

## Montaje

El pivote está entre los pies del trípode, +X hacia el haz y +Z hacia arriba. La óptica mira 12 grados hacia el suelo. La altura del conjunto con asa es de 154,5 cm. El prop comparte M_Minas, tiene 8 172 triángulos y se utiliza dos veces. Queda al margen sin colisión. Se conserva el atlas de color, normales, ORM y emisión de la mina. La lámpara es estática.

Guardia.blend es editable. Para generar desde cero en Blender 5.3, guarda primero una copia de cualquier ajuste manual. El script requiere los archivos de su carpeta padre. Usa `blender -b -P Guardia.py -- --regenerar` solo si quieres sobrescribir el editable. Importar.py actualiza exclusivamente SM_M_Guardia.

## Encuentro

Huso y Viuda oyen una carrera en suelo firme a menos de 19,1 m y con menos de 2,3 m de desnivel. Investigan un punto durante 2,35 s y esperan al menos 4,4 s entre muestras. Marcha y trote conservan la detección visual. El humo impide registrar nuevos pasos. Solo la autoridad decide el destino. Si una araña ve primero al jugador a distancia, se acerca con cautela durante un máximo de 1,35 s. Sigue usando la navegación, los ataques y el daño existentes.

## Pruebas

En un perfil de prueba aislado, usa `-game -dx11 -SinMenu -ValidarVeta -PruebaGuardia -UseFixedTimeStep -FPS=60` con `-UserDir` y repite con `-SprintGuardia`. Busca SIMA ruido y GUARDIA en el log. La prueba normal de progresión usa -PruebaSima en lugar de -PruebaGuardia.

1. Compara las dos entradas y comprueba que puedes ver la silueta de las patas contra el suelo.
2. Acércate caminando y repite corriendo. Al romper la línea de visión, cambia de dirección.
3. Prueba el humo de Archer al perder contacto y cruza a la otra galería.
4. Comprueba en cooperativo que ambos veis la misma persecución.
