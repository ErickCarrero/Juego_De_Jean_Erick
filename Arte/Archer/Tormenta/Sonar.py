"""python Sonar.py destino_nuevo. Fuentes sintetizadas, sin muestras externas."""
import sys,wave,numpy as np
from pathlib import Path
d=Path(sys.argv[1]);d.mkdir(exist_ok=False,parents=True)
r=48000
for i in range(3):
 rng=np.random.default_rng(472+i)
 for name,dur in dict(Seda=.42,Frasco=.32,Cortina=1.24,Ascenso=.94,Descarga=.65,Nova=1.96,Raudal=.98,Acero=.47,Impulso=.59,Chispa=.55,Retorno=.62,Silbido=.49).items():
  t=np.arange(round(dur*r))/r
  y=t*0
  def voz(g,f,b,dec,at=.002,start=0,ruido=0):
   u=np.maximum(0,t-start)
   hz=(b+(f-b)*np.exp(-u/(dec*.47)))*rng.uniform(.964,1.033)
   if ruido:
    frec=np.fft.rfftfreq(len(t),1/r)
    w=np.fft.irfft(np.fft.rfft(rng.standard_normal(len(t)))*np.exp(-.5*((frec-f)/ruido)**2),len(t))
    w/=w.std()
   else:w=np.sin(np.cumsum(hz)*2*np.pi/r)
   y[:]+=g*w*(1-np.exp(-u/at))*np.exp(-u/dec)
  if name=='Nova':
   voz(1,265,43,.39);voz(.7,1250,59,.062);voz(.9,110,0,.35,ruido=94);voz(.41,870,0,.21,ruido=630);voz(.29,3500,0,.08,ruido=2150)
   for j in range(14):voz(.11,rng.uniform(1200,5800),980,.084,start=rng.uniform(.06,.52))
   voz(.45,77,39,.53,.13,.12);voz(.22,254,0,.48,.14,.15,220)
  elif name=='Ascenso':
   voz(.6,85,391,.36,.104);voz(.24,264,782,.4,.16);voz(.22,2200,0,.26,.16,ruido=1700)
   for j,n in enumerate([587,880,1174,1760]):voz(.12,n,n,.17,.008,j*.056)
  elif name in ('Cortina','Impulso','Seda','Retorno'):
   f={'Cortina':620,'Seda':1530,'Impulso':420,'Retorno':1950}[name]
   voz(.4,f,0,dur*.19,dur*.048,ruido=f*.72);voz(.22,3400,0,dur*.17,.035,dur*.13,1950)
   if name=='Cortina':voz(.86,385,67,.14);voz(.5,126,0,.17,ruido=96);voz(.33,4900,0,.32,.014,.05,2300)
   if name=='Impulso':voz(.5,315,59,.17);voz(.21,901,240,.11,.013)
   if name=='Retorno':voz(.19,1400,659,.19,.052)
  else:
   f={'Frasco':1480,'Descarga':998,'Acero':2030,'Chispa':3130,'Raudal':1650,'Silbido':680}[name]
   voz(.38,f,0,.07,.006,ruido=f*.66);voz(.34,f*1.5,f*.31,.072,.003)
   if name=='Descarga':voz(.8,512,57,.16);voz(.47,158,0,.2,ruido=113)
   if name=='Silbido':voz(.22,1800,310,.12,.031);voz(.36,2900,0,.094,.017,ruido=1570)
   for j in range(7 if name=='Raudal' else 3):
    h=f*[1,1.49,2.02][j%3];voz(.18,h,h*.94,dur*.23,.002,j*(.095 if name=='Raudal' else .011))
  if name=='Seda':
   y*=.08
   for j in range(5):
    voz(.13,540+j*135,0,.034,.014,j*.052,340)
    voz(.035,3610,0,.046,.019,j*.049,1650)
  if name=='Ascenso':
   y*=.2
   voz(.24,150,0,.34,.043,ruido=116)
   voz(.2,1800,0,.3,.1,ruido=1010)
   for j,n in enumerate([196,294,392,587,784,1175,1760]):
    voz(.13,n*.975,n,.22,.038,j*.051)
  if name=='Nova':
   voz(.68,82,48,.53,.04,.04);voz(.18,440,0,.39,.04,.08,370)
  if name in ('Raudal','Frasco','Chispa','Silbido'):
   y*=.45
   voz(.25,1850,0,.09,.012,0,1100)
   voz(.22,440,0,.12,.008,0,380)
  if name=='Raudal':
   for j in range(6):voz(.19,930,0,.078,.017,j*.094,740)
  for delay,gain in ((.037,.18),(.084,.11),(.146,.07)):
   k=int(delay*r);y[k:]+=gain*y[:-k]
  y=np.tanh(y)*np.minimum(1,(dur-t)/.04)
  y*=(.54 if name=='Seda' else 1.)*min(.86/abs(y).max(),.18/np.sqrt(np.mean(y*y)))
  with wave.open(str(d/('Eclipse_%s_%s.wav'%(name,i))),'wb') as w:
   w.setparams((1,2,r,0,'NONE',''));w.writeframes((y*32767).astype('<i2').tobytes())
print('AUDIO_OK',len(list(d.glob('*.wav'))))
