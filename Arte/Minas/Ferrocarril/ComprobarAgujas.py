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
assert {i for i,_,_ in lineas}==set(range(-1,6))
for estado in itertools.product((0,1), repeat=6):
    grafo=defaultdict(set)
    for i,modo,ruta in lineas:
        if i>=0 and estado[i]!=modo:continue
        for a,b in zip(ruta,ruta[1:]):
            grafo[a].add(b);grafo[b].add(a)
    def seguir(origen):
        ruta=[origen]
        while True:
            p=ruta[-1]
            assert 0<len(grafo[p])<=2,(estado,p)
            salidas=grafo[p]-set(ruta[-2:])
            if not salidas:return ruta
            assert len(salidas)==1 and len(ruta)<500,(estado,p)
            ruta.append(next(iter(salidas)))
    inicio=(-4400,205,0) if estado[0] else (-12350,2350,3)
    curso=seguir(inicio)
    final=curso[-1]
    if not estado[1]:assert final==(10800,0,1)
    elif any(estado[2:5]):
        k=estado[2:5].index(1)
        assert final[2]==(-1200,-2100,-2700)[k] and final[1]<-2000
    else:assert final==((14440,366,-3000) if estado[5] else (14670,0,-3000))
    assert seguir(final)==curso[::-1]
print('AGUJAS_OK 64 combinaciones de ida y vuelta')
