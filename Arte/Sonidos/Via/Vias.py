"""Generar tomas mono de mecanismos de Veta-9 en una carpeta nueva."""
from pathlib import Path
import sys, wave
import numpy as np
out=Path(sys.argv[1])
out.mkdir(exist_ok=False)
hz=48000
for toma in range(3):
 rng=np.random.default_rng(401+toma)
 def roce(t,n):
  v=rng.standard_normal(len(t))
  return np.convolve(v,np.hanning(n),'same')/np.sqrt(n)
 def golpe(t,base,cola):
  f=base*rng.uniform(.96,1.04)
  y=sum(g*np.sin(2*np.pi*t*f*r)*np.exp(-t/(cola*b)) for r,g,b in
   [(1,.95,.5),(2.33,.49,.48),(4.82,.26,.71),(7.06,.17,1),(11.3,.14,.55),(16.66,.08,.32)])
  return (y+roce(t,9)*np.exp(-t/.012)*.8)*(1-np.exp(-t/.0007))
 for evento,largo in [('Cambio',.69),('Rodaje',.48),('Freno',.44),('Bocina',.55)]:
  t=np.arange(int(hz*largo))/hz
  if evento=='Bocina':
   # Pera de goma, lengüeta doble y una segunda nota que pierde presión.
   y=golpe(t,156,.045)*.13
   for inicio,dur,tono,vol in [(0,.153,415,.93),(.18,.325,332,.75)]:
    m=(t>=inicio)&(t<inicio+dur)
    u=(t[m]-inicio)/dur
    fase=np.cumsum(2*np.pi*tono*(1+.017*toma+.09*np.sin(np.pi*u)-.19*u**3)/hz)
    env=(1-np.exp(-u*45))*(1-u**3)
    y[m]+=vol*env*(np.sin(fase)+.44*np.sin(2*fase+.12)+.25*np.sin(3*fase)+.14*np.sin(1.027*fase))
  elif evento=='Cambio':
   # Pestillo, corredera y encaje de las agujas tras el giro de 78 grados.
   y=golpe(t,322,.047)*.45
   m=(t>.027)&(t<.228)
   y[m]+=roce(t[m],29)*np.sin(np.pi*(t[m]-.027)/.201)**.7*.4
   for dt,h,g in [(.068,253,.13),(.135,189,.19),(.228,116,1),(.252,292,.42),(.334,216,.12)]:
    y+=g*golpe(np.maximum(t-dt,0),h,.095)
  elif evento=='Rodaje':
   y=.32*roce(t,113)*np.sin(np.pi*t/largo)**2
   for dt,h,g in [(0,97,.88),(.035,304,.24),(.126,151,.35),(.16,232,.17)]:
    y+=g*golpe(np.maximum(0,t-dt),h,.064)
  else:
   y=roce(t,18)*np.exp(-t/.064)*.6+golpe(t,133,.069)+.54*golpe(np.maximum(t-.074,0),225,.073)
  y-=y.mean()
  y[:32]*=np.linspace(0,1,32)
  y[-960:]*=np.linspace(1,0,960)
  y=.72*y/np.max(abs(y))
  with wave.open(str(out/f'Via_{evento}_{toma}.wav'),'wb') as w:
   w.setparams((1,2,hz,0,'NONE','not compressed'))
   w.writeframes((y*32767).astype('<i2').tobytes())
  print(evento,toma,'RMS dB',round(10*np.log10(np.mean(y*y)),1))
