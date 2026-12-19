"""Compara capturas CSV de Unreal de -ValidarVeta -FotosRemache -MedirRemache.
Uso: python Medir.py antes.csv despues.csv
"""
import csv
import math
from pathlib import Path
from statistics import mean,median
import sys

def medir(origen):
    csv.field_size_limit(64*1024*1024)
    muestras=[]
    with Path(origen).open(encoding='utf-8-sig',newline='') as f:
        reader=csv.DictReader(f)
        for row in reader:
            try:
                ms=float(row['FrameTime'])
            except (ValueError,TypeError):
                continue
            if not math.isfinite(ms) or ms<=0:
                raise ValueError(f'Duración de cuadro inválida en {origen}')
            muestras.append(ms)
            if len(muestras)>=1560:
                break
    if len(muestras)<1560:
        raise ValueError(f'Faltan cuadros en {origen}')
    tramo=muestras[120:1560]
    lentos=sorted(tramo,reverse=True)[:math.ceil(.01*len(tramo))]
    return 1000/mean(tramo),1000/mean(lentos),median(tramo),max(tramo)

if __name__=='__main__':
    for origen in sys.argv[1:]:
        print(Path(origen).name, 'media %.1f fps, 1%% bajo %.1f fps, mediana %.2f ms, máximo %.2f ms'%medir(origen))
