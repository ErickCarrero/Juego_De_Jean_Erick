# Archer en combate

Sobre las habilidades aparecen los efectos confirmados. **Espalda ×2** indica daño doble y **Rebote** indica que el rayo dañó a otro enemigo. **Quemadura** y **Sangrado** cuentan enemigos afectados por cada efecto, incluso si varias dagas alcanzaron al mismo blanco. **Aturdido** dura mientras siga el aturdimiento de la daga. En patrulla, el servidor confirma estos resultados.

En **Personajes**, elige una pestaña y pasa el cursor o pulsa una habilidad para consultar el detalle. Usa **Elegir** para cambiar de personaje. Las cifras de la ficha son anteriores al equipo, críticos, defensa y resistencias. Las teclas indicadas aquí son las predeterminadas.

| Control | Resultado |
|---|---|
| Clic izquierdo | Carga de 0,72 s, de 32 a 90 de daño. El elemento queda fijado al soltar. |
| Q | Empiezas con rayo. Hasta tres saltos de 6,5 m al 45 % del daño base de la flecha, con línea de visión y sin repetir rivales. Fuego aplica seis pulsos de 5 de daño. |
| F en tierra | 38 de daño. Desde el arco trasero de 120° hace 76 y causa sangrado. |
| C | Avanza hasta 5 m o mantén retroceso para ir hacia atrás. Desde el punto de partida lanzas una daga por 48 de daño y 1,5 s de aturdimiento. Recarga de 5 s. |
| R | Cielo roto invoca doce dagas de 26 de daño que provocan sangrado. Seis siguen al objetivo hasta su lanzamiento. Recarga de 5 s. |
| F en el aire | Cénit permite apuntar hasta 5 s. Explota al impactar, con un máximo de 125 de daño en un radio de 3,2 m. Recarga de 6 s. |
| Clic derecho | El humo te oculta durante 2 s tras detonar. Recarga base de 8 s. |

El sangrado hace seis pulsos de 6. Tanto el fuego como el sangrado duran 3 s, con pulsos cada 0,5 s. Pueden coexistir. Repetir el mismo efecto renueva su duración por atacante y víctima. El primer pulso pendiente conserva su horario.

## Comprobaciones

Ejecutar con el editor de desarrollo en modo `-game` y un directorio `-UserDir=` distinto de los perfiles de juego.

- `-PruebaInterfaz -PruebaArcher -PruebaTempestad` prueba la Polilla, cobertura, salto, daga, elementos y lluvia. Buscar `TEMPESTAD_FIN errores=0`. Añadir `-FotosImpactos` con renderizado para revisar los indicadores en `Quemadura.png` y `Espalda.png` en la pista de prueba. En la pista aislada se congelan los blancos de calibración después de probar la Polilla. Se restablece la recarga entre saltos para probar el muro y ambas direcciones en la misma ronda.
- `-PruebaInterfaz -PruebaArcher` guarda las vistas de selección, pausa, combate y humo en Saved/Vistas. Revisar la visibilidad de las dagas en el dojo. Confirmar que cada línea PRUEBA_HUMO tenga ok=1.
- `-SinMenu -PruebaCombate` y `-SinMenu -PruebaFilo` se ejecutan por separado. Ver también [pruebas de fauna y rutas](FaunaVeta9.md).
- En patrulla, comprobar con dos perfiles que la flecha siga usando el elemento seleccionado al disparar y que el invitado vea los proyectiles enemigos. El servidor decide el daño. Para simular el cambio de elemento, la lluvia y el salto en los dos procesos locales de desarrollo, usar `-RedQA -RedTempestadQA` sin otros modos de prueba de red. Buscar `SAETA_RED autoridad=1` en el registro del anfitrión. El bit 32 de la entrada transmite el elemento actual de Archer o la esquiva de Filo. El 128 indica retroceso.
