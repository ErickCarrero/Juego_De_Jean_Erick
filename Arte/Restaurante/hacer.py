"""blender -b --factory-startup --python-exit-code 1 -P hacer.py -- [piezas...] [--fotos] [--exportar]
Sin nombres hace todo. --exportar escribe FBX y Mallas.json; --fotos deja renders en Saved/Restaurante."""
import sys
from pathlib import Path
AQUI = Path(__file__).resolve().parent
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
for f in ('taller', 'edificio', 'plataforma', 'muebles', 'reparto'):
    if (AQUI / (f + '.py')).exists():
        exec(compile((AQUI / (f + '.py')).read_text(encoding='utf8'), f + '.py', 'exec'))
TODO = {'edificio': 'muros', 'letrero': 'letrero', 'totem': 'totem', 'abierto': 'abierto', 'cerrado': 'cerrado', 'autoservicio': 'autoservicio', 'cubierta': 'cubierta', 'bajos': 'bajos', 'baranda': 'baranda', 'farola': 'farola',
        'patio': 'patio', 'guirnalda': 'guirnalda', 'trastos': 'trastos', 'reservado': 'reservado', 'barra': 'barra', 'auto': 'auto', 'furgon': 'furgon', 'casco': 'casco', 'porton': 'porton', 'patas': 'patas'}
pedidas = [a for a in ARGS if not a.startswith('--')] or [k for k, f in TODO.items() if f in globals()]
iniciar()
hechas = {}
CON_LETRAS = ('letrero', 'totem', 'abierto', 'cerrado', 'autoservicio', 'cubierta', 'casco')
for k in pedidas:
    separar = k in CON_LETRAS and '--exportar' in ARGS
    LETRAS = 'sin' if separar else None
    o = globals()[TODO[k]]().cerrar(ao='--rapido' not in ARGS)
    hechas[k] = o
    if '--exportar' in ARGS:
        exportar(o)
    if separar:
        azar = AZAR.getstate()
        for LETRAS in ('ES', 'EN'):
            q = globals()[TODO[k]]().cerrar(ao=False)
            exportar(q); q.hide_render = LETRAS == 'EN'
        AZAR.setstate(azar); LETRAS = None
if '--exportar' in ARGS:
    registrar()
if 'cubierta' in hechas and 'patio' in hechas:     # conjunto para las fotos
    def copia(k, x, yy, yaw):
        q = hechas[k].copy(); bpy.context.scene.collection.objects.link(q); q.location = (x, -yy, 0); q.rotation_euler[2] = -radians(yaw)
    for x, yy, w in ((-3340, 860, 0), (-3010, 1230, 25), (-3420, 1340, 50)): copia('patio', x, yy, w)
    copia('guirnalda', -3170, 1090, 0)
    copia('auto', -5735, 2180, 90); copia('furgon', -4875, 2170, -90); copia('auto', 585, -3180, 180)
    for x, yy, w in ((-4150, 600, 180), (-4150, -600, 180), (-2700, 2450, -90), (-6350, 1500, 0)): copia('farola', x, yy, w)
    copia('trastos', -420, -1750, 0)
    for k in ('patio', 'guirnalda', 'auto', 'furgon', 'farola', 'trastos'): hechas[k].hide_render = True
if 'casco' in hechas and 'porton' in hechas:
    # Muelle: frente hacia -X
    for k in ('casco', 'porton', 'patas'):
        o = hechas[k]; o.rotation_euler[2] = pi if k != 'porton' else pi
        o.location = (-4900, 1860, 170)
    a = radians(19.88); hechas['porton'].location = (-4900 + 1050, 1860, 170); hechas['porton'].rotation_euler = (0, -a, pi)
SAL = AQUI.parents[1] / 'Saved' / 'Restaurante'; SAL.mkdir(parents=True, exist_ok=True)
if '--fotos' in ARGS:
    for linea in (SAL / 'camaras.txt').read_text().splitlines():
        c = linea.split()
        if len(c) >= 7:
            n = [float(v) for v in c[1:]]
            estudio(SAL / (c[0] + '.png'), n[:3], n[3:6], lente=n[6] if len(n) > 6 else 28)
