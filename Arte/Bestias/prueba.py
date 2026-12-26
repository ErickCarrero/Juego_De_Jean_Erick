import sys; from pathlib import Path; sys.path.insert(0,str(Path(__file__).parent))
from taller import *; import importlib
a=sys.argv[sys.argv.index('--')+1:]; B=importlib.import_module(a[0]); out=a[1]
limpia(); m=B.materiales(); t=B.esculpe(float(a[2]) if len(a)>2 else .8); log('campo'); o=t.malla('alta',m['piel'],B.detalle); p=B.piezas(m).malla('piezas')
W=getattr(B,'VISTAS',((35,8),(90,4),(150,18),(25,2,.42,(0,-95,92))))
estudio([o,p],out,W,muestras=32,ancho=760,alto=620)
pega([out+'.png'],out+'_.png') if 0 else None
