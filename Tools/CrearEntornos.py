"""Paisajes originales. Python 3 y numpy. Sin muestras externas."""
from pathlib import Path
import numpy as np
import wave

out = Path(__file__).resolve().parents[1] / 'Arte/Sonidos/Entornos'
out.mkdir(exist_ok=True)
sr = 24000
N = 42*sr
t = np.arange(N)/sr

def banda(lo,hi,n=N):
    f=np.fft.rfftfreq(n,1/sr)
    curva=(f/(lo+f))**3 / (1+(f/hi)**4)
    x=np.fft.irfft(np.fft.rfft(rng.normal(size=n))*curva,n)
    return x/x.std()

def oleada(k):
    return .5+.5*np.sin(2*np.pi*k*t/42+rng.uniform(0,6.28))

def capa(lo,hi,vol):
    # Movimiento lento sin componente tonal fija, espectro y fase continuos en la union.
    centro=banda(lo,hi)
    env=vol*(.45+.35*oleada(3)+.2*oleada(7))
    for ch in y:
        ch+=env*(.81*centro+.58*banda(lo,hi))

def espacio(s,instante,pan,cola):
    # Reflexiones iniciales difusas y cola filtrada, distinta por oido.
    n=int(sr*cola)
    for i,ch in enumerate(y):
        ir=banda(110,1600,n)*np.exp(-np.arange(n)*5/n)
        ir[:340]=0
        ir*=.68/np.linalg.norm(ir)
        ir[round(8+(1-2*i)*pan*7)]=np.sqrt(1+(2*i-1)*pan)
        m=len(s)+n
        v=np.fft.irfft(np.fft.rfft(s,m)*np.fft.rfft(ir,m),m)
        ch[(int(instante*sr)+np.arange(m))%N]+=v

def hilo(inicio,duracion,vol,pan):
    # Agua sobre piedra: impactos de varios tamaños agrupados en regueros.
    n=int(sr*duracion)
    a=np.zeros(n+3600)
    for _ in range(int(duracion*270)):
        k=rng.integers(n)
        u=t[:3600]
        f=rng.uniform(580,2100)
        a[k:k+len(u)]+=np.sin(2*np.pi*f*u*(1+u*.42))*np.exp(-u*rng.uniform(180,420))*np.minimum(1,u*900)*rng.random()**2
    a[:n]=.18*a[:n]+.31*banda(780,3100,n)
    a[:n]*=np.sin(np.pi*np.arange(n)/n)**2
    espacio(a[:n]*vol,inicio,pan,2.3)

def generar(nombre):
    if nombre=='Gruta':
        capa(50,170,.65)
        capa(330,1700,.24)
        hilo(3,11,.94,-.56)
        hilo(23,15,.77,.45)
        for i in (1,15,15.48,28,39):
            hilo(i,.15,1.12,rng.uniform(-.65,.65))
    elif nombre=='Pozo':
        capa(60,205,.69)
        capa(230,680,.38)
        capa(900,1800,.055)
        for i in (7,32):
            u=t[:sr*4]
            # Tension lejana de acero bajo el peso de las plataformas.
            s=banda(95,245,len(u))*np.sin(np.pi*u/4)**3
            for f in [158,249,389,605]:
                s+=.31*np.sin(2*np.pi*f*(u+.0007*np.sin(u*6)))*np.exp(-u*1.3)*np.minimum(1,u*6)
            espacio(s*.59,i,rng.uniform(-.55,.55),3)
    elif nombre=='Mina':
        capa(70,285,.68)
        capa(260,740,.34)
        capa(950,2900,.08)
        for i in (5,19,34):
            u=t[:sr*6]
            espacio(banda(370,1250,len(u))*.47*np.sin(np.pi*u/6)**3,i,rng.uniform(-.62,.62),.7)
    elif nombre=='Nave':
        capa(55,133,.53)
        capa(195,405,.23)
        capa(470,940,.08)
    else:
        capa(88,244,.42)
        capa(345,880,.15)
        # Madera que cede lentamente, con resonancia corta.
        for i in (8,29):
            u=t[:sr]
            s=banda(138,550,sr)*np.sin(np.pi*u)**4*(.6+.4*np.cos(85*u+80*u*u))
            espacio(s*.41,i,rng.uniform(-.48,.48),.46)
    y[:]*=.056/np.sqrt(np.mean(y*y))
    assert np.isfinite(y).all() and abs(y).max()<.7
    assert np.max(abs(y[:,0]-y[:,-1]))<.05
    print(nombre,round(20*np.log10(abs(y).max()),1),'dBFS pico')
    with wave.open(str(out/('AMB_'+nombre+'.wav')),'wb') as w:
        w.setparams((2,2,sr,0,'NONE','NONE'))
        w.writeframes((32767*y.T).astype('<i2').tobytes())

for j,nombre in enumerate(('Tienda','Nave','Mina','Pozo','Gruta')):
    rng=np.random.default_rng(1470+j)
    y=np.zeros((2,N))
    generar(nombre)
