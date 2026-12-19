"""Reproducir en cm el trazado de Ferrocarril.py y Colonia.py sin escribir en código fuente."""
from math import pi,sin,cos,degrees,atan
from pathlib import Path
import sys
def via(x):
 if x<-8950:return 2350
 t=(x+9360)/11600
 return 650+1700*(1-t*t*(3-2*t))+280*sin(2*pi*t)
def generar():
 sitios=[]
 for x,c in [(-11920,'Piedra'),(-11570,'Cierre'),(-10450,'Veta'),(-6230,None),(-5160,'Piedra'),(-4840,'Veta')]:
  sitios.append((x,via(x)+(342 if x<-8950 else 235),2,degrees(atan((via(x+10)-via(x-10))/20)),c))
 for x,c in [(5300,None),(7650,'Cierre'),(9960,'Veta'),(10310,'Piedra')]:
  sitios.append((x,183,3,0,c))
 for k,c in [(5,None),(8,'Veta'),(10,'Piedra')]:
  a=k*pi/12+.035
  sitios.append((8450-6000*cos(a)+172*sin(a),-6000*sin(a)-172*cos(a),3-300*(k-1),k*15+182,c))
 sitios.append((14100,581,-2997,0,None))
 assert len(sitios)==14 and sum(v[-1] is None for v in sitios)==4
 texto=['// Generado con Arte/Minas/Remache/Posiciones.py a partir de los ejes originales.']
 for x,y,z,giro,c in sitios:
  figura='TEXT("RM'+c+'")' if c else 'nullptr'
  texto.append(f'TolvaRemache(FVector({x:.2f},{y:.2f},{z}),{giro:.4f}f,{figura});')
 for x,y in [(-4200,2580),(-3050,2270),(-2410,2040),(-800,1200)]:
  texto.append(f'Remache.Poner(TEXT("RMCuna"),FVector({x},{y},-14),-20.f);')
 return '\n'.join(texto)+'\n'
if __name__=='__main__':
 texto=generar()
 if '--verificar' in sys.argv:
  origen=Path(__file__).resolve().parents[3]/'Source'/'JeanErick'/'PosicionesRemache.inl'
  assert origen.read_text(encoding='utf8')==texto
  print('REMACHE_POSICIONES_OK')
 else:print(texto,end='')
