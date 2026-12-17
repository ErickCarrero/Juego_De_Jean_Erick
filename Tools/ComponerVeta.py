"""Partitura de Veta-9. Genera WAV mono sin muestras externas."""
from pathlib import Path
from math import sin, tau, exp
from array import array
import wave

destino = Path(__file__).resolve().parents[1] / "Arte/Sonidos/Musica"
destino.mkdir(exist_ok=True)
hz = 24000
# Duración de pulso, raíces y motivo en semitonos sobre re, silencios con None.
temas = {
    "Menu": (.8,[0,-5,-2,-7],[12,None,19,17,None,15,12,None]),
    "Tienda": (.56,[0,5,7,0],[16,19,None,21,19,None,14,16]),
    "Nave": (.72,[0,-2,-5,-7],[7,None,14,None,12,7,None,None]),
    "Viaje": (.48,[0,3,5,7],[0,7,12,14,19,14,12,7]),
    "Mina": (.87,[0,0,-1,-5],[12,None,None,7,None,13,None,None]),
    "Gruta": (1.06,[0,5,-2,0],[24,None,19,None,None,None,14,None]),
    "Combate": (.4,[0,0,-2,-5],[0,7,12,0,15,14,7,12]),
    "Derrota": (.94,[0,-2,-5,-12],[15,14,None,12,7,None,None,None]),
}
def generar(nombre, pulso, bajos, motivo):
    n = round(32*pulso*hz)
    salida = array('f',[0])*n
    def nota(inicio, tono, duracion, nivel, tipo):
        inicio = round(inicio*pulso*hz)
        largo = round(duracion*pulso*hz)
        w = tau*146.8324*2**(tono/12)/hz
        for j in range(largo):
            u=j/largo
            fase=j*w
            if tipo == 'aire':
                v=sin(u*3.14159)**2*(sin(fase)+.45*sin(fase*1.006))
            elif tipo == 'golpe':
                v=sin(fase+12*(1-exp(-20*u)))*exp(-7*u)
            else:
                v=(sin(fase)+.29*sin(fase*2.01)+.12*sin(fase*3.99))*exp(-5*u)*min(1,j/180)
            salida[(inicio+j)%n]+=v*nivel*min(1,(largo-j)/360)
    for compas in range(8):
        raiz=bajos[compas%4]
        t=compas*4
        nota(t-.5,raiz-12,5.5,.28,'aire')
        nota(t,raiz+7,4.6,.09,'aire')
        for i,m in enumerate(motivo):
            if m is None or (nombre in ('Gruta','Derrota') and compas%2): continue
            tono=raiz+m+(12 if compas==6 and i>3 else 0)
            nota(t+i*.5,tono,2.3,.17,'campana')
            nota(t+i*.5+.75,tono,1.8,.038,'campana')
        if nombre in ('Combate','Viaje','Tienda'):
            for k in ([0,1.5,2,3.5] if nombre=='Combate' else [0,2]):
                nota(t+k,-17,.65,.24 if nombre=='Combate' else .10,'golpe')
    with wave.open(str(destino/('MUS_'+nombre+'.wav')),'wb') as f:
        f.setparams((1,2,hz,0,'NONE',''))
        f.writeframes(array('h',(round(24500*v) for v in salida)).tobytes())

if __name__=="__main__":
    for nombre, datos in temas.items():
        generar(nombre,*datos)
