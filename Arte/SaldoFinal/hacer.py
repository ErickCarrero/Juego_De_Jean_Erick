"""Genera las mallas de Saldo Final. python hacer.py [Pieza,...] [--ver]   (bpy 5.3)"""
import sys, muebles, criaturas, plano, base
from base import *
def genera(solo, letra):
    T.LETRAS = letra; T.iniciar(); T.AZAR.seed(3); M = {}
    if letra in (None, 'sin'):
        M.update(muebles.todo()); M.update(muebles.casco(plano)); M.update({p.nombre[5:]: p for p in criaturas.cuerpos() + criaturas.gorros() + criaturas.maniquies() + criaturas.utiles() + criaturas.gerente()})
    else: muebles.rotulos(M)
    for n, p in M.items():
        if solo and n not in solo: continue
        p.nombre = 'SM_S_' + n + (letra if letra in ('ES', 'EN') else '')
        o = p.cerrar(ao=not n.startswith(('Casco', 'Afiche', 'Rotulo', 'Luna')), distancia=60); T.exportar(o); o.hide_render = True
if __name__ == '__main__':
    solo = [a for a in sys.argv[1:] if not a.startswith('-')]; solo = solo[0].split(',') if solo else []
    (D / 'FBX').mkdir(exist_ok=True)
    for l in ('sin', 'ES', 'EN'): genera(solo, l)
    registrar()
    from pathlib import Path
    import json
    casco = [n[5:] for n in sorted(json.loads((D / 'Mallas.json').read_text())) if n.startswith('SM_S_Casco')]
    (D.parents[1] / 'Source/JeanErick/SaldoCasco.inl').write_text('// GENERADO por Arte/SaldoFinal/hacer.py.\nnamespace PlanoSaldo\n{\ninline const TCHAR* const Casco[]={' + ','.join('TEXT("%s")' % n for n in casco) + '};\n}\n')
