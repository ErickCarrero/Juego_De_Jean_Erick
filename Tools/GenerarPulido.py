"""Python 3 + numpy. Síntesis determinista y control de los WAV de Bioprospectores."""
import wave
import zlib
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1] / 'Arte' / 'Sonidos'
FS = 32000
EVENTOS = {
    'Mina': 'Aviso Estallido',
    'Nido': 'Fase Carga_Aviso Cristal_Aviso Pulso_Aviso Garra_Aviso',
    'Filo': 'Salida Destello Llegada AbrirCorte Barrido Cierre Picada Ligero Pesado Acero Martillo',
    'Archer': 'Tensar Lista Soltar Vuelo Carne Coraza Piedra Daga Repliegue Cielo Abanico Espejo Parry',
    'Jugador': 'Esquiva Herida Pulso Morir Revivir Saltar Caer Nivel',
    'Objetos': 'Tomar Soltar Colocar Premio',
    'Mercado': 'Abrir Cerrar Cliente Venta Contrato Cumplido Fondos',
    'Cabina': 'Puerta Despegue Viaje Aterrizar Instalar',
    'UI': 'Mover Confirmar Volver Error',
    'Pies': ' '.join(m+s for m in ('Andar','Correr','Sprint') for s in ('Metal','Madera','Roca','Gruta')),
}
for especie in ('Acechador','Fundidor','Polilla'):
    EVENTOS[especie] = 'Reposo Paso Aviso Ataque Herida Stagger Morir' + (' Proyectil' if especie!='Acechador' else '')


def sintetizar(grupo, evento, toma):
    rng = np.random.default_rng(zlib.crc32(f'{grupo}/{evento}/{toma}'.encode()))
    f = rng.uniform(.93,1.07)
    t = np.arange(2*FS)/FS
    mezcla = np.zeros_like(t)

    def capa(inicio, largo, hz, fin, nivel, ruido=0., ataque=.003, vib=0.):
        a = round(inicio*FS)
        x = t[:round(largo*FS)]
        u = x/largo
        fase = 2*np.pi*f*(hz*x+(fin-hz)*u*x/2)
        env = np.minimum(1,x/ataque)*(1-u)**2
        if vib:
            env *= .59+.41*np.cos(2*np.pi*x*vib)
        osc = np.sin(fase)
        if ruido:
            n = rng.normal(size=len(x))
            espectro = np.fft.rfft(n)
            frecs = np.fft.rfftfreq(len(x),1/FS)
            aire = np.fft.irfft(espectro*np.exp(-((frecs-hz)/fin)**2),n=len(x))
            osc = (1-ruido)*osc+ruido*aire/(aire.std()+1e-8)
        mezcla[a:a+len(x)] += env*osc*nivel

    def golpe(hz, fuerza=1., inicio=0.):
        capa(inicio,.157,hz*1.8,hz*.74,.95*fuerza)
        capa(inicio,.064,1450,1900,.39*fuerza,1)
        capa(inicio+.012,.22,hz,hz*.82,.42*fuerza,.23)

    def metal(hz, inicio=0., nivel=1.):
        for r in (1,1.47,2.79,4.12):
            capa(inicio,.43/r**.55,hz*r,hz*r*.984,nivel/r)

    if grupo=='Mina':
        if evento=='Aviso':
            for i,s in enumerate((0,.21,.39,.55,.68)):
                capa(s,.084,860+i*140,1040+i*140,.58)
                capa(s,.045,1710+i*280,1950+i*280,.16)
        else:
            golpe(86,1.6)
            capa(0,1.25,119,27,1.1,.42)
            capa(.01,.82,1600,110,.84,1)
            for s in sorted(rng.uniform(.08,.58,8)):
                capa(s,.16,rng.uniform(860,2400),280,.23,.4)
    elif grupo=='Nido':
        if evento=='Fase':
            golpe(76)
            for r in (1,1.49,2.04):
                capa(0,1.26,92*r,262*r,.46,.13,.14,5)
                capa(.38,1.05,260*r,69*r,.32,.19,.07,4)
        elif evento=='Carga_Aviso':
            for r in (1,2,3.04):
                capa(0,.5,75*r,328*r,.48,.12,.05)
        elif evento=='Cristal_Aviso':
            for i,r in enumerate((1,1.19,1.5)):
                metal(820*r,i*.082,.82)
        elif evento=='Pulso_Aviso':
            for s in (0,.21):
                golpe(116,1,s)
                capa(s,.29,390,113,.44,.16)
        else:
            for s in (0,.13):
                capa(s,.23,1580,256,.7,.46)
                metal(580,s,.45)
    elif grupo=='Pies':
        peso = 0 if evento.startswith('Andar') else 1 if evento.startswith('Correr') else 2
        base = [126,102,76][peso]
        golpe(base)
        capa(.055-peso*.013,.14,520,840,.22+.19*peso,1)
        if evento.endswith('Metal'):
            metal(418,.008,.55)
        elif evento.endswith('Madera'):
            golpe(204,.56,.044)
            capa(.01,.14,612,365,.22,0,.005,53)
        else:
            for i in range(10):
                capa(rng.uniform(.01,.086),.037,2850,1740,.22,1)
            if evento.endswith('Gruta'):
                metal(721,.035,.38)
                golpe(142,.31,.129)
    elif grupo in ('Acechador','Fundidor','Polilla'):
        k = EVENTOS[grupo].split().index(evento)
        tono = [1,.72,1.4,.88,1.67,.54,.43,1.8][k]
        largo = [.52,.16,.51,.29,.22,.49,.81,.32][k]
        if grupo=='Acechador':
            capa(0,largo,1650,1100,.54,1,.008,47)
            for i in range(3):
                capa(i*largo*.18,.055,932*tono,190,.91,.16)
        elif grupo=='Fundidor':
            capa(0,largo,196,352,.85,1,.013,16)
            for i in range(6):
                capa(i*largo*.12,.085,94*tono,423*tono,.65)
        else:
            capa(0,largo,277*tono,437*tono,.83,.08,.016,75)
            metal(1280*tono,.032,.48)
        if evento=='Aviso':
            capa(.008,.42,290*tono,920,.86,0,.097,9)
            metal({'Fundidor':310,'Polilla':1180,'Acechador':685}[grupo],.14,.7)
        elif evento=='Morir':
            capa(0,.86,420,47,1,.12,.023,22)
            golpe(68,.85,.34)
        elif evento in ('Ataque','Stagger','Herida'):
            golpe(85+18*k)
        elif evento=='Proyectil':
            capa(0,.28,1480,245,.9,.11)
    elif grupo=='UI':
        a,b = [(760,958),(660,990),(880,554),(285,209)][EVENTOS[grupo].split().index(evento)]
        capa(0,.058,a,a,.7)
        capa(.034,.087,b,b,1)
        if evento=='Error':
            capa(.109,.109,191,158,.65,.14)
    elif grupo=='Archer':
        k = EVENTOS[grupo].split().index(evento)
        capa(0,.33,88+8*k,52,.5,.09,.017,15)
        if evento=='Tensar':
            capa(0,.65,190,580,1,.12,.23,39)
            capa(.02,.58,1700,1160,.37,1,.12,18)
        elif evento=='Lista':
            metal(1046)
        elif evento=='Soltar':
            capa(0,.12,2200,1850,1,1)
            for r in (1,2,3):
                capa(0,.24,345*r,142*r,1/r,0,.001,34)
        elif evento in ('Carne','Coraza','Piedra'):
            golpe([68,179,121][k-4])
            if evento=='Coraza':
                metal(763)
            elif evento=='Piedra':
                for i in range(6):
                    capa(i*.014,.06,2970,2240,.29,1)
            else:
                capa(.018,.137,316,550,.71,1,.009,59)
        else:
            for i in range(4 if evento in ('Cielo','Abanico') else 1):
                capa(i*.078,.24,774+45*k,176,.71,.12,.042)
                capa(i*.078,.19,2800,1450,.53,1,.04)
            if evento in ('Parry','Daga','Espejo'):
                metal(280+52*k)
            if evento=='Repliegue':
                golpe(95)
    elif grupo=='Filo':
        k = EVENTOS[grupo].split().index(evento)
        capa(0,.24,500+175*k,900,.68,1,.051)
        capa(.008,.21,640+43*k,75,.92,0,.038)
        if evento in ('Picada','Acero','Martillo','Cierre','Pesado','Llegada'):
            golpe(69+k*4,1.4,.065)
        metal(410+56*k,.054,.45 if evento in ('Ligero','Barrido') else .88)
    elif grupo=='Cabina':
        k = EVENTOS[grupo].split().index(evento)
        largo = [.61,1.32,1.85,1.27,.57][k]
        capa(0,largo,178,301,.87,1,.18,24)
        capa(0,largo,42+k*14,211 if k<3 else 44,1,0,.16)
        golpe(93,1.1,.37 if k==0 else .02)
        if k in (3,4):
            metal(392,.258)
    elif grupo=='Jugador' and evento not in ('Revivir','Nivel'):
        k = EVENTOS[grupo].split().index(evento)
        if evento=='Pulso':
            golpe(59)
            golpe(72,.82,.149)
        else:
            capa(0,.79 if evento=='Morir' else .267,246+156*k,650,.68,1,.029)
            capa(0,.68 if evento=='Morir' else .25,230,58,.76,.12,.013,22)
            if evento in ('Herida','Caer','Morir'):
                golpe(64,1.34)
    else:
        k = EVENTOS[grupo].split().index(evento)
        raiz = {'Mercado':329,'Objetos':440,'Jugador':523}[grupo]*2**(k/12)
        notas = [1,1.25,1.5,2] if evento in ('Venta','Revivir','Nivel','Cumplido','Premio') else [1,1.5]
        if evento in ('Cerrar','Fondos','Soltar'):
            notas = [1,.72]
        if grupo=='Objetos' or evento in ('Abrir','Cerrar'):
            golpe(169,.75)
        for i,r in enumerate(notas):
            metal(raiz*r,i*.092,.78)
    y = mezcla[:np.flatnonzero(abs(mezcla)>1e-4)[-1]+1]
    y = np.tanh(y*1.6)
    y *= np.minimum(1,np.arange(len(y))[::-1]/150)
    return y*min(.79/max(abs(y)),.135/np.mean(y*y)**.5)


if __name__=='__main__':
    niveles = []
    import sys
    for grupo,eventos in EVENTOS.items():
        if '--nido' in sys.argv and grupo not in ('Nido','Mina'):
            continue
        carpeta = ROOT/grupo
        carpeta.mkdir(exist_ok=True,parents=True)
        for nombre in eventos.split():
            for toma in range(3):
                ruta = carpeta/f'{grupo}_{nombre}_{toma}.wav'
                with wave.open(str(ruta),'wb') as archivo:
                    archivo.setparams((1,2,FS,0,'NONE',''))
                    archivo.writeframes((sintetizar(grupo,nombre,toma)*32767).astype('<i2').tobytes())
                with wave.open(str(ruta),'rb') as archivo:
                    y = np.frombuffer(archivo.readframes(archivo.getnframes()),'<i2')/32768.
                activos = np.flatnonzero(abs(y)>.005)
                hueco = np.diff(np.r_[0,activos,len(y)]).max()/FS
                niveles.append([20*np.log10(max(abs(y))),20*np.log10(np.mean(y*y)**.5),hueco])
    print(len(niveles),'archivos, pico dBFS / RMS dBFS / silencio s, min y max')
    print(np.min(niveles,axis=0), np.max(niveles,axis=0))
    assert max(p for p,r,h in niveles)<-1 and max(h for p,r,h in niveles)<.2
