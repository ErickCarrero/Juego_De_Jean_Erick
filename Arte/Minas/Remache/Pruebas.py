"""Auditar un lote de registros de prueba al terminar la sesión, sin imprimir datos de conexión."""
from pathlib import Path
import sys,re

def revisar(f):
 s=Path(f).read_text(encoding='utf8',errors='replace')
 for error in ('Error:','Fatal error','Ensure condition failed','Failed to compile Material','missing usage flag'):
  assert error not in s,(Path(f).name,error)
 assert 'LogExit: Exiting.' in s,f
 if '-ExecutePythonScript=' in s:
  assert 'REMACHE_IMPORT_OK' in s and len(set(re.findall(r'REMACHE_LOD1 (\w+)',s)))==11
  return
 nuevo='-RemacheOriginal' not in s
 for t in ['REMACHE_MOVIL ruedas=4','REMACHE_FIJOS lotes=8']:
  assert (t in s)==nuevo,(f,t)
 if '-FotosRemache' in s:
  assert re.findall(r'REMACHE_VISTA i=(\d+) acceso=1',s)==[str(i) for i in range(15)]
  assert 'REMACHE_ASIENTO ok=1' in s and 'REMACHE_CARGA n=6' in s
  assert s.count('FOTO_VIAJE Remache')==(0 if '-MedirRemache' in s else 17)
 elif '-PruebaTren' in s:
  assert s.count('VAGON guardar=1 retirar=1')==4 and 'CRUCE_VAGON empuja=1' in s
 elif '-PruebaCarro' in s:
  for t in ['CARRO agarre=1 carga=6','CARRO empuja=1','CARRO robo=5','CARRO_FIN recuperadas=6 descargadas=6']:
   assert t in s,(f,t)
 elif '-PruebaMango' in s:
  for t in ['Sobre encima=1','Sentado encima=0 asiento=1','Bajo encima=0 asiento=0',
   'Rail encima=0 asiento=0 empuja=1 guia=1 velocidad=630.0','Toque encima=0 asiento=0 empuja=1 guia=1',
   'Libre encima=0 asiento=0 empuja=1 guia=0 velocidad=210.0','Soltar encima=0 asiento=0 empuja=0']:
   assert 'MANGO_QA '+t in s,(f,t)
 elif '-RegresoVagon' in s:
  assert 'VUELTA_VAGON rampa=1 carga=1 guiado=1' in s
 elif '-RedCarroQA' in s:
  if '?listen' not in s:
   series=re.findall(r'RED_QA t=([\d.]+) archer=1 pos=(.+?) vida=.*?asiento=(\d)',s)
   trayecto=[p for t,p,m in series if m=='1']
   assert len(set(trayecto))>2 and any(m=='0' and float(t)>10 for t,p,m in series)
 else:raise ValueError('Ensayo no reconocido')
if __name__=='__main__':
 if not sys.argv[1:]:raise SystemExit('Indica los registros de la partida')
 for f in sys.argv[1:]:
  revisar(f)
  print('REMACHE_QA_OK',Path(f).name)
