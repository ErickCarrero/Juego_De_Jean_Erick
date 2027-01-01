# Saldo Final, segundo mundo (PRUEBA / PROVISIONAL)

Centro comercial abandonado en el planeta **Ganga** (en inglés, *Final Sale* en *Bargain*). Pedido por Fred el 31 de diciembre
de 2026. Nombres, cifras, criaturas y botín son propuestas: los deciden Fred y Jean.

## Cómo se juega

Se elige en la consola de la nave, igual que Nadir, y se puede ir de un planeta al otro sin pasar por el puerto.

- **Es de noche.** En los pasillos unas lámparas funcionan, otras están apagadas y otras parpadean. Dentro de las tiendas no hay luz.
- **Linternas.** Hay algunas tiradas por el mapa y una máquina en la entrada las vende por 35 cr. Duran esa visita y son de cada jugador.
- **Clientes.** Son hongos vestidos con ropa ajena. Cada par de minutos se anuncia una oferta: todos corren a esa tienda. Conviene
  saquear lejos de ella.
- **Maniquíes.** Unos son maniquíes. Otros solo se mueven cuando ningún jugador los mira. Al golpearlos pierden el disimulo unos segundos.
- **Televisor de CHISPA FINAL** (220 cr). Se puede arrancar, y suena la alarma, o quitarle la etiqueta manteniéndose al lado ocho segundos.
- **Cocina del patio de comidas.** Dos ingredientes hacen un plato que vale más.
- **Almacén.** Las dos mitades de la tarjeta están en los extremos. Abren la puerta del personal, y dentro está el **Gerente**:
  a dos tercios de vida enciende las cintas, a un tercio cierra el local con un círculo que se achica.
- **Montacargas** del almacén: vuelve al estacionamiento.
- **Compradores y acaparadores** se pueden enjaular y vender.

Cada bajada desde la segunda reparte todo de nuevo. En patrulla, el carro conserva lo que llevaba.

## Dónde está cada cosa

| Archivo | Qué hace |
|---|---|
| `PlanetaSaldo.*` | Edificio, luces, linternas, ofertas, puerta, televisor, olla, botín y `AEstadoSaldo`, que llega a los dos en patrulla |
| `ClienteSaldo.*` | Las siete criaturas en un solo actor articulado por código, hijo de `AEnemigoJE` |
| `SaldoBotin.h` | Botín, precios y mallas |
| `SaldoPlano.inl`, `SaldoCasco.inl` | Se generan con `Arte/SaldoFinal/plano.py`: no se editan a mano |
| `RedVeta.*` | `PlanetaRed` y `Suelo()`: en qué planeta está la patrulla |

Variables para ajustar: `je.Saldo.Exposicion`, `je.Saldo.Luz`, `je.Saldo.Linterna`, `je.Saldo.Rebote` y `je.Saldo.Sombras`.
El dibujo de los personajes lleva su propia luz y no recibe la del escenario. Aquí `SombrearPersonajes` baja el escalar `Penumbra` de
todos sus materiales según las lámparas y linternas que los alcanzan: también contornos, llamas, rayos y dagas. Lo ponen `Tools/Penumbra.py`
y `MaterialFilo.cerrar`. El mínimo a oscuras es `je.Saldo.Personaje`. `TaparLoAjeno` deja de dibujar Nadir, cuyo cielo de día asomaba
sobre el estacionamiento.
El arte se regenera como explica [Arte/SaldoFinal](../Arte/SaldoFinal/LEEME.md).

## Pruebas

| Parámetros | Qué hace | Qué mirar |
|---|---|---|
| `-SinMenu -PruebaSaldo -UserDir=<perfil nuevo>` | La vuelta completa en solitario, con fotos | `SALDO_AUDITA_FIN`, `SALDO_QA`, `SALDO_FIN ok=1`, fotos en `Saved/Saldo` |
| lo mismo con `-SoloFotos` | Solo las vistas del mapa, sin y con linterna | fotos en `Saved/Saldo` |
| lo mismo con `-Elenco` | Los cinco personajes a oscuras, con linterna y bajo una lámpara que parpadea; muerte y vuelta a la nave | `SALDO_QA claridad_*`, `SALDO_FIN ok=1` |
| lo mismo con `-Recorrido` | Anda sin saltos por rampa, escaleras y segundo piso y empuja la puerta y los muebles; un cliente sube tras él por la escalera | `SALDO_FIN ok=1`, fotos `90_*` |
| `-RedQA -RedAPieQA -RedSaldoQA -UserDir=<perfil>` en los dos equipos | Viajes, linternas, botín, puerta, Gerente, caída y regreso entre dos | `SALDO_RED_FIN ok=1` en los dos registros, fotos en `Saved/SaldoRed` |

## Límites conocidos

- El dúo local (F8) sigue siendo solo de Nadir.
- No da reliquias ni equipo: faltan por decidir.
- El panel F7 no incluye todavía a estas criaturas.
