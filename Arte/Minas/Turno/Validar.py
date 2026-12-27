"""Comprueba las rutas, el viaje y las capturas de Turno. No toca partidas."""
from pathlib import Path
import sys, re
root=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(root/'Tools'))
from ProbarVersion import validate

def check(log, markers):
    s=log.read_text(encoding='utf8',errors='replace')
    for token in markers:
        if token not in s:
            raise RuntimeError(f'{log}: falta {token}')
    if re.search(r': Error:|Fatal error:|Ensure condition failed|Assertion failed:|Failed to load .*Turno',s,re.I):
        raise RuntimeError(f'Revisar errores en {log}')
    return s

if __name__=='__main__':
    a,b,c=[Path(x) for x in sys.argv[1:]]
    check(a,['TURNO_MINA puestos=2 valvula=1','FOTO_VIAJE Legado13'])
    for name in ('Turno5','Turno8','FotosViaje/Legado10'):
        photo=a.with_suffix('')/'Saved'/(name+'.png')
        if not photo.exists() or photo.stat().st_size<10000:
            raise RuntimeError(f'Falta captura {photo}')
    check(b,['TURNO_MINA puestos=2 valvula=1','POZO ruta muestras=481 fallos=0',
             'GALERIAS muestras=1499 fallos=0','GRUTA ruta muestras=741 fallos=0'])
    errors=validate('viaje',c)
    if errors: raise RuntimeError(errors)
    print('TURNO_QA_OK')
