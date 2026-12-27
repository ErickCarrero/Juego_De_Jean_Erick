# Visitantes: gente con auto propio

Quien viene a Puerto Dudoso llega volando en su auto, se estaciona, baja, entra, come o compra, regresa y despega de
espaldas al planeta. El autoservicio usa los mismos autos y la misma gente.

## Archivos

- `coches.py`: seis autos voladores (Burbuja, Crucero, Yunque, Batiscafo, Ranchera y Avispa), capotas, estela y plazas pintadas.
- `modelos_v.py`, `construir_v.py`: cuatro humanos (Rosa, Ramon, Pia, Noa) y cinco mascotas. Perro y Gato son de la Tierra; Pompon,
  Globito y Guijarro son de otros mundos.
- `atlas_v.py`: textura comun `T_Visita_*`, con dos juegos de ropa (A y B).
- `animar_v.py`: clips. Los de los extraterrestres (`Comer` y `Conducir`) salen de `Arte/Clientes/animar.py`.
- `Importar.py`: lo trae a `/Game/Visitantes` y `/Game/Personajes/Visitantes`. `VISITAS=texturas,gente` y `VISITA_SOLO=Perro` limitan la importacion.

Orden: `atlas_v.py`, `construir_v.py`, `animar_v.py` (siempre despues de cambiar huesos), `Importar.py`.

## Reglas decididas

- Humanos, perros y gatos llevan mascarilla y tanque. Las mascotas de otros mundos no la necesitan, y un humano puede tener una.
- Los humanos se bajan la mascarilla para comer (hueso `Mascara`), por eso solo comen adentro.
- Nadie se va hacia el planeta (rumbo 190): los estacionados salen entre 45 y 112 grados y el carril dobla a la izquierda.
- El elenco y los nombres son PROVISIONALES (`Elenco` en `VisitasJE.cpp`).

## En el juego

`VisitasJE` decide las visitas y mueve autos y cuerpos; `ClienteNave` pone el modelo y la animacion. En patrulla el anfitrion decide
y el invitado recibe `VisitasRed`. Hay 12 plazas, 10 asientos adentro y 12 en la terraza.

## Pruebas (con `-SinMenu -UserDir=<perfil>`)

- `-VisitasQA`: atiende sola y termina con `VISITAS_QA_FIN ok=1` tras nueve visitas completas. `-Rapido=3` acelera, `-Limite=<s>` corta.
- `-SeguirVisita=Rosa` (o un numero; 0 es el autoservicio) con `-Lado=`, `-Lejos=` y `-Cada=`: fotos siguiendo a alguien, en `Saved/Tira`.
- `-VisitasDe=Rosa,Beto`: quienes llegan primero. `-SinVisitas`: los clientes de antes, para comparar.
