"""Ejecutar con los logs de -ValidarVeta -PruebaBotin de uno o más arranques."""
import re
import sys
from pathlib import Path


def comprobar(ruta):
    datos = ruta.read_bytes()
    texto = datos.decode("utf-16" if datos.startswith(b"\xff\xfe") else "utf-8-sig", errors="replace")
    mapas = []
    lote = {}
    for linea in texto.splitlines():
        punto = re.search(r"VETA_SORTEO id=(\d+) grado=(\d+) pos=(X=.+)", linea)
        if punto:
            pieza, grado, pos = punto.groups()
            if pieza in lote or grado != dict(zip("01235", "01012")).get(pieza):
                raise ValueError(f"{ruta}: pieza repetida o grado incorrecto. {linea}")
            lote[pieza] = pos.strip()
        total = re.search(r"BOTIN_VETA cofres=(\d+) trampas=(\d+)", linea)
        if total:
            if len(lote) != 5 or total[1] != "5" or not 0 < int(total[2]) <= 5:
                raise ValueError(f"{ruta}: reparto incompleto o fuera de límites. {linea}")
            mapas.append(frozenset(lote.values()))
            lote.clear()
    if len(mapas) != 2 or not mapas[0].isdisjoint(mapas[1]):
        raise ValueError(f"{ruta}: faltan dos viajes independientes o se repitió una posición")
    for patron in (r"VETA_QA cofre=(\d+) .*acceso=1 libre=1 abierto=1", r"LLAVE_QA id=(\d+) rechazo=1 consumo=1"):
        if sorted(re.findall(patron, texto)) != list("01235"):
            raise ValueError(f"{ruta}: falló el acceso o el uso de llaves. Revisa {patron}")
    if not re.search(r"VETA_QA trampa aviso=1 .*consumida=1", texto):
        raise ValueError(f"{ruta}: falta aviso o la mina no se consumió")
    caida = re.search(r"VACIO_QA perdidos=([\d.]+) esperado=([\d.]+)", texto)
    if not caida or abs(float(caida[1]) - float(caida[2])) > 0.02:
        raise ValueError(f"{ruta}: el retorno del pozo no descontó el 25 % de vida")
    if texto.count("PREMIO_QA suelo=1 recogido=1") != 5:
        raise ValueError(f"{ruta}: cada cofre debe soltar una pieza y una reliquia antes de recoger")
    if "MUERTE_QA llaves=0" not in texto:
        raise ValueError(f"{ruta}: quedan llaves tras la pérdida de inventario")
    if not re.search(r"OLA_VETA nivel=2 .*nuevos=[1-4]", texto):
        raise ValueError(f"{ruta}: sin refuerzos al pasar al nivel 2")
    if len(re.findall(r"IRIA_VETA opciones=[1-5] lugar=X=1[3-9]\d{3}|IRIA_VETA opciones=[1-5] lugar=X=2[0-2]\d{3}", texto)) != 2:
        raise ValueError(f"{ruta}: revisar la aparición de Iria lejos de la nave")
    return mapas


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("Uso: python Tools/VerificarSorteos.py sorteo1.log [sorteo2.log ...]")
    mapas = [m for ruta in sys.argv[1:] for m in comprobar(Path(ruta))]
    if len(set(mapas)) != len(mapas):
        sys.exit("Se repitió una distribución entre arranques")
    print(f"{len(mapas)} distribuciones distintas. {5 * len(sys.argv[1:])} aperturas verificadas.")
