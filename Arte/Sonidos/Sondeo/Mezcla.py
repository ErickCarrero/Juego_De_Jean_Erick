"""Mezcla offline mono del barreno. Sólo usa el banco del proyecto."""
import numpy as np, wave
from pathlib import Path
D=Path(__file__).resolve().parent
R=32000
rng=np.random.default_rng(299)
def read(name,i=0):
    with wave.open(str(D.parent/name.split('_')[0]/f'{name}_{i}.wav')) as f:
        assert f.getsampwidth()==2 and f.getnchannels()==1
        a=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(float)/32768
        return np.interp(np.arange(0,len(a),f.getframerate()/R),np.arange(len(a)),a)
def add(out,t,a,g=1,speed=1):
    start=int(R*t)
    if start>=len(out):return
    x=np.interp(np.arange(0,len(a),speed),np.arange(len(a)),a)[:len(out)-start]
    w=min(len(x)//2,110)
    if w:
        fade=np.linspace(0,1,w)
        x[:w]*=fade;x[-w:]*=fade[::-1]
    out[start:start+len(x)]+=g*x
def save(name,a):
    a=np.tanh(a)
    a*=.91/max(abs(a))
    assert np.isfinite(a).all()
    with wave.open(str(D/(name+'.wav')),'wb') as f:
        f.setparams((1,2,R,0,'NONE',''))
        f.writeframes((a*32767).astype('<i2').tobytes())
    print(name,len(a)/R,round(10*np.log10(np.mean(a*a)),1),'dB RMS')
def grit(n,lo,hi):
    f=np.fft.rfftfreq(n,1/R)
    x=np.fft.irfft(np.fft.rfft(rng.normal(size=n))*np.minimum(1,f/lo)**2/(1+(f/hi)**4),n)
    return x/x.std()
t=np.arange(R*60)/R
run=np.clip((t-.15)/2,0,1)
rpm=run*(7+2.5*t/60+.24*np.sin(2.7*t)+.16*np.sin(5.7*t)+1.7*np.clip((t-52)/8,0,1))
phase=np.cumsum(rpm)*2*np.pi/R
load=(.78+.15*np.sin(t*.81)+.07*np.sin(t*2.16))
tooth=(.5+.5*np.cos(phase*3))**6
mix=run*(.095*grit(len(t),52,160)+(.03+.11*tooth)*grit(len(t),285,1080)*load+
    .042*np.sin(phase*9+.2*np.sin(phase*4))+.023*np.sin(phase*18)+
    (.008+.032*tooth)*grit(len(t),1800,4400))
for i in range(3):
    add(mix,i*.19,read('Via_Cambio',i),.87-i*.18,.63+i*.17)
for j,x in enumerate(np.arange(.32,60,1.34)):
    add(mix,x,read('Via_Rodaje',j%3),.46,.62+.21*x/60)
for j,x in enumerate([6,12,21,28,36,43,47,51,54,56,57,58,58.6,59.2,59.6]):
    add(mix,x,read('Objetos_Soltar',j%3),.65,.75+float(rng.random())*.7)
    add(mix,x+.08,read('Pies_AndarRoca',j%3),.64,.61+.36*rng.random())
mix*=np.clip((60-t)/.14,0,1)*(.78+.32*(t/60)**4)
save('Barrena',mix)
t=np.arange(R*5)/R
a=grit(len(t),39,124)*np.exp(-3*t)*.62
add(a,0,read('Mina_Estallido'),1.42,.77)
add(a,.17,read('Via_Freno'),.52,.58)
add(a,.05,mix[-R*2:][::-1],.76,1.05)
a[int(.05*R):]*=np.maximum(.26,1-t[int(.05*R):]*.45)
for i in range(90):
    x=.018+2.5*rng.random()**4
    tone=rng.uniform(1380,4900)
    u=t[:R//2]
    shard=sum(np.sin(2*np.pi*tone*k*u)*np.exp(-u*k*29)/k for k in (1,1.46,2.31))
    add(a,x,shard,.099/(1+2*x))
    if i%3==0:add(a,x,read('Objetos_Soltar',i%3),.4/(1+x),rng.uniform(1.2,2.35))
for delay,gain in [(.119,.22),(.312,.14),(.56,.085)]:
    add(a,delay,a.copy(),gain)
for i in range(48):
    x=.18+3.55*rng.random()**2
    add(a,x,read('Pies_AndarRoca',i%3),.48/(1+x),rng.uniform(.65,1.8))
a*=np.clip((5-t)/.8,0,1)
save('Fractura',a)
