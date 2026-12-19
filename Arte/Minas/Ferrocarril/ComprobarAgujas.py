"""python ComprobarAgujas.py [ruta/RedVeta.inl]"""
from pathlib import Path
import re,sys,itertools
from collections import defaultdict
archivo=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[3]/'Source/JeanErick/RedVeta.inl'
lineas=[]
for linea in archivo.read_text(encoding='utf-8-sig').splitlines():
    m=re.match(r'Linea\((-?\d+),(\d+),',linea)
    if not m: continue
    ruta=[tuple(map(float,t.split(','))) for t in re.findall(r'FVector\(([^)]+)\)',linea)]
    assert len(ruta)>1 and all(a!=b for a,b in zip(ruta,ruta[1:]))
    lineas.append((int(m[1]),int(m[2]),ruta))
assert {i for i,_,_ in lineas}==set(range(-1,15))
inicio=(-12350,2350,3)
# El conjunto de tramos debe formar una única red, incluso en los anillos.
grafo=defaultdict(set)
for i,modo,ruta in lineas:
    for a,b in zip(ruta,ruta[1:]):
        grafo[a].add(b);grafo[b].add(a)
vistos=set()
pila=[inicio]
while pila:
    v=pila.pop()
    if v not in vistos:
        vistos.add(v)
        pila.extend(grafo[v]-vistos)
assert vistos==set(grafo),set(grafo)-vistos
assert (-4400,205,0) not in grafo
assert (-4160,1720.830,3) in grafo
# Sigue el mismo criterio de extremos coincidentes del juego.
salidas=defaultdict(list)
for i,m,ruta in lineas:
    for a,b in zip(ruta,ruta[1:]):
        salidas[a].append((i,m,b));salidas[b].append((i,m,a))
def seguir(origen,estado):
    anterior=None
    v=origen
    camino=[v]
    while True:
        rutas=[b for i,m,b in salidas[v] if b!=anterior and (i<0 or estado[i]==m)]
        if not rutas:return camino
        assert len(rutas)==1 and len(camino)<=len(grafo),(estado,v,rutas)
        anterior,v=v,rutas[0]
        camino.append(v)
cubiertos=set()
for estado in itertools.product((0,1),repeat=15):
    curso=seguir(inicio,estado)
    fin=curso[-1]
    cubiertos.update(curso)
    assert seguir(fin,estado)==curso[::-1]
    if not estado[0]:assert fin==(10800,0,1)
    elif estado[1]:assert fin[2]==(3620 if estado[8] else 1740)
    elif estado[2]:assert fin[2]==-1200
    elif estado[3]:assert fin[2]<-3500
    elif estado[4] or estado[5]:assert fin[2]==(-2100 if estado[4] else -2700)
    else:assert fin==((14440,366,-3000) if estado[6] else (14670,0,-3000))
assert cubiertos==vistos,vistos-cubiertos
print("AGUJAS_OK 32768 combinaciones de ida y vuelta,",len(vistos),"nodos")
