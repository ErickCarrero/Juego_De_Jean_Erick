# Bioprospectores · Guía de arte V0

**Jean y Fred** · Revisión del 18 de diciembre de 2026 · Base de juego `9f9103a`. El único cambio jugable de esta entrega es visual y afecta al humo de Archer. Las demás zonas conservan su estado de referencia. [Ver la comparación de M2](Humo/LEEME.md).

![Seis materiales modelados bajo las luces de Ronin](V0/Base/Muestrario.png)

[Estudio editable](V0/Base/Muestrario.blend) · [Inventario de primitivas](V0/BasicShapes.csv) · [Mallas para revisar](V0/Revisar.csv) · [Registro completo](V0/Mallas.csv) · [Capturas originales](V0/Antes)

## Lectura del mundo

Una forma dominante ocupa el 70 % de la lectura, las piezas funcionales el 20 % y el desgaste, remaches y costuras el 10 %. El acento más brillante identifica una acción, una fuente de energía o un peligro. Con la imagen en grises, a 20 m deben separarse cabeza, arma, dirección de avance y contorno.

| Lugar | Base y acento propuestos en sRGB | Decisión de producción | Referencia actual |
|---|---|---|---|
| Puerto Madera | Cedro #A35E36, latón #CF944D, papel #E9D7B1, menta #69E4BA y ámbar #FFB761 | Luz cálida sobre mostradores, etiquetas de papel y marcas de uso en cantos. Reservar la menta para puntos de atención. | [Ventas](V0/Antes/Distrito/D02_ventas.png) |
| Nave | Grafito #424E61, marfil #DCDCD2, cian #48D8ED | Metal pintado, juntas de servicio y botones físicos. Evitar reflejos blancos sobre pantallas. | [Terminal](V0/Antes/Distrito/D07_terminal.png) |
| Dojo | Nogal #402D2A, tatami #BEA77B, paño #913045 | Separar el suelo de combate de la tienda por fibra y valor. Mantener el rótulo completo desde el pasillo. | [Acceso](V0/Antes/Distrito/D14_entrenamiento.png) |
| Colonia | Arenisca #BD8056, óxido #954628, veta #7640AC | Reservar metal pulido para contacto reciente. Polvo en superficies altas y mineral brillante en fracturas. | [Exterior](V0/Antes/Viaje/09_veta9_colonia.png) |
| Pozo y gruta | Basalto #41566E, hueso #DAC9AC, turquesa #47DACA, violeta #BB86FA | Oscurecer el fondo por capas. Conservar el borde caminable y el punto de aterrizaje más claros que la pared. | [Pozo](V0/Antes/Viaje/11_veta9_pozo.png) · [Gruta](V0/Antes/Viaje/12_veta9_gruta.png) |

El mineral violeta une la fauna. Propuesta para revisar en V1, con ámbar para la mandíbula del Acechador, rojo fundido para el vientre del Fundidor y cian para las alas de Polilla. La acción debe leerse por postura incluso sin color. No añadir indicadores de ataque.

## Superficies y escala

| Acabado | Rugosidad base | Metal | Lectura a corta distancia |
|---|---:|---:|---|
| Cedro | 0,59 | 0 | Veta siguiendo la tabla, juntas entre piezas |
| Latón | 0,36 | 0,86 | Desgaste direccional en zonas de agarre |
| Grafito | 0,43 | 0,62 | Pintura y arañazos de uso |
| Paño | 0,82 | 0 | Trama cruzada, pliegues en la silueta |
| Basalto | 0,86 | 0 | Grano desigual y fracturas grandes |
| Veta | 0,29 | 0,13 | Luz concentrada en grietas |

- Blender 5.3, unidad de escena 0,01 m. Medir primero pivote, cápsula y dimensiones del actor. Ajustar la geometría al espacio existente. Mantener las colisiones invisibles.
- Bisel de 0,5 a 2 cm según escala, normales ponderadas sobre piezas duras. Evitar aristas perfectas de 90°. Separar caras coincidentes. Dos o tres variantes para elementos repetidos, con dos niveles de detalle como mínimo.
- Apuntar a 512 texeles por metro en utilería cercana. Una pieza de 50 cm requiere unos 256 texeles útiles. Comprobar con cuadrícula, margen entre islas y mipmaps desde la cámara normal.
- Un juego de atlas de 2048² por grupo. Color y Luz en sRGB. Normal OpenGL lineal con inversión de verde al importar. ORM lineal con rojo blanco, verde rugosidad y azul metal. Reutilizar los atlas de Forja y Minas donde correspondan. El muestrario añade dos celdas para el frasco de Archer.
- 15 000–30 000 triángulos por personaje o enemigo, 500–3 000 por mueble, 100–800 por pieza pequeña repetida. Paredes con los segmentos mínimos del bisel. Son presupuestos para futuras entregas. El Archer de estudio supera ese objetivo y se conserva sin remodelar.
- Usar los 106 huesos de Filo para humanoides y rig propio para cada enemigo. Clips en el sitio a 60 FPS. Exportar malla y animación por separado, escala 1, normales por cara y sin huesos terminales añadidos. Mantener los prefijos SM_, SKM_, T_, M_, MI_ y AN_.
- Render frontal, lateral y trasero con Filo, luces de Ronin y prueba en gris para enemigos. Presentar el render antes de importar. Versionar fuente, generador, catálogo y validación. Los directorios de regeneración deben estar vacíos. Avisar antes de editar mapas o recursos compartidos.

## Qué sigue visible

Los conteos del encargo mezclaban llamadas, instancias y geometría reemplazada. [Las 37 referencias literales](V0/BasicShapes.csv) incluyen dos cargas del material básico y cinco referencias de ensayo en KitFilo. [Las 228 líneas de colocación](V0/Colocaciones.csv) usan AgregarCaja, Caja o CajaMinas. Una línea dentro de un bucle puede emitir muchas piezas. [Montajes](V0/Montajes.csv) amplía la búsqueda a funciones auxiliares y cambios de visibilidad. [Llamadas](V0/Llamadas.csv) incluye rutas de carga y cambios de material. Las líneas corresponden al código entregado.

| Zona | Comprobación | Prioridad |
|---|---|---|
| Tienda · 19 líneas de caja | NaveTiendaBlockout.cpp 2824–2844 oculta las antiguas paredes, mostradores y buena parte de Decor si monta Forja. Mantiene vidrio, holograma y papel. En [D04](V0/Antes/Distrito/D04_botica.png) se repiten tapas y envases. [D27](V0/Antes/Distrito/D27_columnas.png) permite revisar juntas y soportes. | Revisar la pieza que realmente se dibuja y las molduras de ArteOrbital.h 35. El arco de 64 segmentos es el valor por defecto de Orbita. |
| Ventas y personajes | MuestraVendible.cpp 145–170 selecciona Hongo, Huevo, Cristal y Carga. La esfera que rueda queda oculta cuando Vista carga. ClienteNave.cpp 37–41 mantiene ojos y cabeza simples bajo abrigo y tocado. | Conservar el núcleo, revisar jaulas y clientes en movimiento. |
| Nave · 87 líneas | NaveBase.cpp 1180–1185 oculta la consola antigua. [D06](V0/Antes/Distrito/D06_nave.png) y [D16](V0/Antes/Distrito/D16_ventanal.png) muestran bahías, soportes y teclado. NaveExterior.cpp 307–315 mantiene toberas y llamas. ViajeNave.cpp 56 monta el túnel. | Revisar los cantos del terminal y la lectura de botones. Conservar el recorrido orbital. |
| Dojo · 47 líneas | SalaEntrenamiento.cpp 271–272 oculta tatami y lámpara anteriores. [D14](V0/Antes/Distrito/D14_entrenamiento.png) y [D15](V0/Antes/Distrito/D15_entrenamiento.png) muestran el acceso detrás del soporte. | Liberar la línea de visión del rótulo en V3. |
| Veta-9 · 75 líneas | PlanetaMinas.cpp 271–281 y 324–334 oculta los lotes originales al cargar SM_M_Cueva. Los lotes de refugio, anclas y pulso se arman aparte en 1487–1496 y 1594–1639. [La repisa](V0/Antes/Viaje/13_veta9_repisa.png) pierde contraste contra el fondo. | Comprobar arena y pasarelas desde la ruta. Preservar alturas y rescate. |
| Fauna | [Acechador](V0/Antes/Distrito/D29_acechador.png), [Polilla](V0/Antes/Archer/interfaz_A09_polilla.png) y [Fundidor](V0/Antes/Archer/interfaz_A10_fundidor.png) ya tienen sustitutos en MonstruoPrueba.cpp. El constructor sigue definiendo esferas y cuernos. No confirmé la criatura morada en las vistas actuales. | Revisar las uniones de patas, volumen del vientre y lectura de alas. |
| Efectos | SangreJE.cpp 42–44, KitFilo.cpp 168 y 369. Los discos y esferas son transitorios. [Impacto](V0/Antes/Interfaz/interfaz_12_sangre_golpe.png). | Sustituir la niebla compartida y el anillo en V5. |
| Interfaz | [Menú](V0/Antes/Interfaz/interfaz_01_principal.png) ya tiene ilustración. [Panel](V0/Antes/Interfaz/interfaz_06_panel_objetos.png) e [inventario](V0/Antes/Interfaz/interfaz_08_pausa_objetos.png) ya muestran iconos en varias posiciones. | Distinguir los casos de abreviatura de los sprites ya existentes. |

## Materiales sin imagen propia

El [registro anterior al cambio](V0/Registro.json) enumera 145 mallas. En 118 se detectan texturas de proyecto en todas las dependencias de material. [Revisar.csv](V0/Revisar.csv) enumera las otras 27 por archivo, línea cuando se pudo localizar y zona. Una dependencia sin imagen puede ser un shader procedural, un material de reserva o una ranura sobrescrita.

- Ocho pertenecen a LevelPrototyping. SM_Bio_Trampa tampoco tiene llamada directa confirmada. La mina activa se crea como Mina.
- El arco conserva una referencia al material del motor además de M_Eclipse con cuatro texturas. No contarlo como arco sin pintar.
- Revisar las ocho piezas activas de botín y equipo de fauna, las tres de equipo de Veta, los tres efectos de Filo, el cubo biselado, la corona de azurita y el firmamento. Materiales como M_Horizonte y M_Azurita pueden generar detalle sin imagen.
- El registro describe los paquetes en disco. No identifica cada instancia o ranura efectiva después de construir actores, ejecutar Blueprints o aplicar materiales dinámicos. Los CSV son un índice de revisión y las fotos documentan el recorrido muestreado. No se verificó cada combinación posible de objetos, clientes y estados.

## Comparación y revisión

| Estudio de Archer | Cámara en la nave | Vista de juego |
|---|---|---|
| ![Archer](Archer/Portada.png) | ![Frente](V0/Antes/Archer/interfaz_A03_retrato.png) | ![Espalda](V0/Antes/Archer/interfaz_A02_archer.png) |

El contorno de la capucha, las hombreras y el carcaj se conservan. Los negros pierden separación en el pecho y el contorno de posproceso endurece el tejido. Revisar los valores del material con la luz real antes de decidir cambios de modelado.

1. Comparar el cedro y el latón con la tienda y confirmar cuánto naranja industrial conservar.
2. Revisar desde ambos lados del pasillo qué tapa el rótulo del dojo.
3. Confirmar la lectura de las tres siluetas de fauna antes de iniciar V1.
4. Comparar las rutas de pozo y gruta con [Colonia](Conceptos/Veta-9/01-Colonia.png), [Pozo](Conceptos/Veta-9/02-Pozo.png) y [Gruta](Conceptos/Veta-9/03-Gruta.png).
5. Probar M2 al correr y junto a una pared. Confirmar la lectura del frasco, la transparencia y la recuperación del material.

[Pruebas y reproducción](V0/LEEME.md) · [Humo de Archer](Humo/LEEME.md)

## Nave · Brújula

[Ver el antes y después en tercera persona](Brujula/Comparar.html) · [Modelos y pruebas](Brujula/LEEME.md)

La cubierta clara separa los abrigos oscuros del suelo. El cobre se reserva para el perímetro de la escotilla, los anclajes y los indicadores. El cian identifica la iluminación funcional. Los aros concéntricos reúnen la silueta del proyector, la vitrina de armadura y la puerta de popa. Los elementos de exposición son estáticos. Las pantallas principales y el cristal conservan su comportamiento en Unreal.

## Nave · Alisio

[Comparar el viaje y el embarque](Alisio/Comparar.html) · [Modelos y pruebas](Alisio/LEEME.md)

El exterior prolonga el grafito, marfil y cobre de Brújula. Los marcos oscuros separan el cristal de la carcasa y las bandas naranjas marcan las piezas móviles. Dejar visible el eje de acceso a la rampa entre los dos propulsores. La luz cian dibuja los apoyos al aterrizar. La pista conserva la corona exterior y el hollín se concentra debajo de las cuatro salidas de empuje.

## Veta-9 · Remache

[Comparativa de la vagoneta y los depósitos](Minas/Remache/Comparar.html) · [Plano y pruebas](Minas/Remache/LEEME.md)

El esmalte azul y las flechas cian identifican los almacenes operativos. La chapa oxidada señala los volquetes de ambientación. La vagoneta de expedición se reconoce por su manillar, el asiento de cuero y la bocina de latón. Mantener las ruedas alineadas con la vía de 140 cm sin mover los pivotes del juego.
