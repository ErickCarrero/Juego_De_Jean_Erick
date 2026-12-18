"""Resumen anónimo de los 1000 cuadros finales de la captura CSV de Unreal."""
import csv,sys,statistics
from pathlib import Path
csv.field_size_limit(16000000)
with open(sys.argv[1],encoding='utf-8-sig') as file:
 rows=csv.reader(file)
 k=next(rows).index('FrameTime')
 ms=[]
 for row in rows:
  if len(row)<=k or row[k]=='FrameTime':break
  ms.append(float(row[k]))
assert len(ms)>=1000 and min(ms[-1000:])>0
with Path(sys.argv[2]).open('w',encoding='utf8',newline='') as f:
 writer=csv.writer(f,lineterminator='\n')
 writer.writerow(['Fotograma CSV','Duración en ms'])
 writer.writerows(enumerate(ms[-1000:],len(ms)-999))
print(len(ms),1000/statistics.mean(ms[-1000:]),1000/statistics.mean(sorted(ms[-1000:])[-10:]),sum(ms[-1000:])/1000,max(ms[-1000:]))
