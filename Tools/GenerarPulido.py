"""Python 3 + numpy. Síntesis determinista y control de los WAV de Bioprospectores."""
import wave
import zlib
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1] / 'Arte' / 'Sonidos'
FS = 32000
EVENTOS = {
    'Fondo': 'Veta Gruta Ventilacion',
    'Mina': 'Aviso Estallido',
    'Nido': 'Fase Carga_Aviso Cristal_Aviso Pulso_Aviso Garra_Aviso',
    'Filo': 'Salida Destello Llegada AbrirCorte Barrido Cierre Picada Ligero Pesado Acero Martillo Corte Coraza Parry Bloqueo Carga Critico',
    'Archer': 'Tensar Lista Soltar Vuelo Carne Coraza Piedra Daga Repliegue Cielo Abanico Espejo Parry',
    'Jugador': 'Esquiva Herida Pulso Morir Revivir Saltar Caer Nivel',
    'Objetos': 'Tomar Soltar Colocar Premio Llave Cofre',
    'Mercado': 'Abrir Cerrar Cliente Venta Contrato Cumplido Fondos',
    'Cabina': 'Puerta Despegue Viaje Aterrizar Instalar',
    'Cocina': 'Cortar Licuar Hervir Freir Encender Remover Voltear Sellar Emplatar Listo',
    'Cliente': 'Contento Impaciente Enojo',
    'UI': 'Mover Confirmar Volver Error',
    'Pies': ' '.join(m+s for m in ('Andar','Correr','Sprint') for s in ('Metal','Madera','Roca','Gruta')),
}
for especie in ('Acechador','Fundidor','Polilla'):
    EVENTOS[especie] = 'Reposo Paso Aviso Ataque Herida Stagger Morir' + (' Proyectil' if especie!='Acechador' else '')
# PROVISIONAL: voces propias de los que usaban la del Acechador, y lo que faltaba a los tres de siempre.
VOZ = 'Reposo Paso Descubre Herida Stagger Morir'
NUEVOS = {
    'Acechador': 'Descubre Arremetida Caida',
    'Fundidor': 'Descubre Impacto',
    'Polilla': 'Descubre Impacto',
    'Centinela': VOZ+' Tijera Carga Caida Salva Impacto Pulso',
    'Huso': VOZ+' Ataque',
    'Viuda': VOZ+' Ataque',
    'Nahra': VOZ+' Ataque Avalancha Caida Corona',
}
for especie,eventos in NUEVOS.items():
    EVENTOS[especie] = (EVENTOS[especie]+' ' if especie in EVENTOS else '')+eventos


def sintetizar(grupo, evento, toma):
    """Capas originales de aire filtrado, impactos y resonancias de materiales."""
    g,e = grupo,evento
    rng=np.random.default_rng(zlib.crc32(f'{g}/{e}/{toma}'.encode()))
    rand=rng.uniform
    pitch=rand(.955,1.045)
    buf=np.zeros(3*FS)
    def layer(start,dur,vol,attack,hz,end=None,width=0,flutter=0):
        i=round(start*FS)
        t=np.arange(round(dur*FS))/FS
        if width:
            # Espectro de banda suave, sin el siseo de ruido blanco directo.
            f=np.fft.rfftfreq(len(t),1/FS)
            spec=np.exp(-.5*((f-hz*pitch)/width)**2)*np.minimum(f/85,1)
            x=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*spec,len(t))
            x=x/(x.std()+1e-8)*.54
        else:
            stop=hz if end is None else end
            phase=stop*t+(hz-stop)*dur/6*(1-np.exp(-6*t/dur))
            x=np.sin(2*np.pi*pitch*phase)
        env=np.minimum(t/attack,1)**1.45*np.exp(-5.6*np.maximum(t-attack,0)/(dur-attack))
        if flutter:
            env*=.58+.42*np.sin(2*np.pi*flutter*t)
        buf[i:i+len(t)] += x*vol*env
    def air(s,d,a,f,w,rise=.003,mod=0):
        layer(s,d,a,rise,f,width=w,flutter=mod)
    def hit(s,f,v):
        layer(s,.144,v*.76,.002,f*1.46,f*.77)
        air(s,.192,v*.86,f*1.2,f*.52)
        air(s,.085,v*.75,245,170)
        air(s,.033,v*.75,1600,900,.001)
    def ring(s,f,v,d=.4,ratios=(1,1.48,2.69,4.07)):
        for j,r in enumerate(ratios):
            layer(s,d/(1+.28*j),v/(1+j*.69),.0015,f*r*rand(.992,1.008))
    def chips(s,d,n,v,f):
        for k in range(n):
            b=rand(.0,d)
            a=v*(1-.7*b/d)*rand(.4,1)
            h=f*rand(.55,1.65)
            air(s+b,rand(.021,.064),a,h,h*.49,.001)
            layer(s+b,.042,a*.6,.001,h,h*.8)
    def slash(d,v=1):
        for h,w,a,r in [(520,380,1,.27),(1880,940,.72,.38),(4300,1800,.27,.46)]:
            air(0,d,v*a,h,w,d*r)
        air(d*.21,d*.54,v*.64,156,100,d*.14)
    def plate(s,v):
        hit(s,116,v)
        ring(s,483,v*.34,.53)
        air(s+.002,.28,v*.64,1720,770)
        ring(s,1670,v*.23,.27)
        chips(s,.098,8,v*.44,3100)
    def cut(s,v):
        hit(s,86,v)
        air(s,.13,v,1150,780)
        chips(s,.091,14,v*.6,1860)
        air(s+.018,.154,v*.55,3420,1690,.016)
    def crystal(s,v):
        ring(s,1120,v*.48,.57,(1,1.34,2.19,3.09))
        ring(s+.043,1680,v*.31,.42)
        chips(s,.14,8,v*.31,3400)
    def sosten(s,d,v,f,w,mod=0,hondo=.4):
        # Banda sostenida con entrada y salida suaves: fritura, hervor y motor.
        n=round(d*FS); i=round(s*FS); t=np.arange(n)/FS
        fr=np.fft.rfftfreq(n,1/FS)
        x=np.fft.irfft(np.fft.rfft(rng.normal(size=n))*np.exp(-.5*((fr-f*pitch)/w)**2)*np.minimum(fr/85,1),n)
        env=np.minimum(1,t/.09)*np.minimum(1,(d-t)/.16)
        if mod: env=env*(1-hondo+hondo*np.sin(2*np.pi*mod*t+rand(0,6)))
        buf[i:i+n]+=x/(x.std()+1e-8)*.5*v*env
    def voz(s,d,a,b,v,vocal=(620,1250),tiembla=6.):
        # Garganta inventada: armonicos con dos formantes que se deslizan.
        n=round(d*FS); i=round(s*FS); t=np.arange(n)/FS; u=t/d
        f=(a+(b-a)*u)*pitch*(1+.025*np.sin(2*np.pi*tiembla*t))
        fase=2*np.pi*np.cumsum(f)/FS; x=np.zeros(n)
        for k in range(1,18):
            h=k*f
            x+=np.sin(k*fase)*(np.exp(-((h-vocal[0]*(1+.35*u))/190)**2)+.6*np.exp(-((h-vocal[1]*(1-.18*u))/260)**2)+.10/k)*(h<6500)
        buf[i:i+n]+=x*v*np.minimum(1,t/.018)*np.minimum(1,(d-t)/.05)*(.75+.25*np.sin(np.pi*u))
    gain=.105
    if g=='Cocina':
        if e=='Cortar':
            hit(.004,190,.8); ring(.005,318,.34,.09,(1,2.1,3.4)); air(0,.05,.5,3300,1500,.004); chips(.006,.05,7,.4,2100)
            gain=.085
        elif e=='Licuar':
            for f,v in ((118,.5),(236,.42),(355,.25),(710,.16)):
                n=round(2.45*FS); t=np.arange(n)/FS; sube=1-.42*np.exp(-t*5)
                buf[:n]+=np.sin(2*np.pi*np.cumsum(f*pitch*sube*(1+.012*np.sin(2*np.pi*9*t)))/FS)*v*np.minimum(1,t/.05)*np.minimum(1,(2.45-t)/.3)
            sosten(0,2.45,.55,1500,800,23,.3); sosten(.05,2.3,.5,320,190,7,.35)
            for k in range(16): hit(.06+.045*k+rand(0,.03),rand(150,280),.34*(1-k/17))
            gain=.082
        elif e=='Hervir':
            sosten(0,2.75,.34,420,260,3.1,.25)
            for k in range(46):
                q=rand(0,2.55); f=rand(210,620); layer(q,rand(.035,.09),rand(.2,.6),.006,f,f*rand(1.5,2.3))
            gain=.05
        elif e=='Freir':
            sosten(0,2.75,.62,4300,1900,11,.16); sosten(0,2.7,.3,1500,700)
            for k in range(70): q=rand(0,2.6); air(q,rand(.008,.026),rand(.3,1.2),rand(2600,6400),1300,.001)
            gain=.046
        elif e=='Encender':
            for q in (0,.085): ring(q,2300,.4,.05); air(q,.022,.8,4200,1500,.001)
            air(.15,.62,1.25,230,150,.045); air(.16,.5,.6,900,520,.05); hit(.15,74,.5)
            gain=.095
        elif e=='Remover':
            for k in range(5):
                q=.02+k*.27; air(q,.26,.6,640+90*(k%2),380,.09); air(q+.05,.17,.35,1900,800,.06); ring(q+.13,410,.16,.12,(1,2.2,3.7))
            gain=.06
        elif e=='Voltear':
            air(0,.34,.95,700,460,.15); air(.02,.28,.5,2300,1100,.12); ring(.01,520,.24,.2); ring(.02,1310,.12,.16)
            gain=.085
        elif e=='Sellar':
            air(0,.8,1.2,3600,2100,.02); sosten(0,2.7,.7,4600,1900,13,.2); sosten(0,2.5,.5,260,150,5,.3); hit(0,88,.8)
            for k in range(80): q=rand(0,2.4); air(q,rand(.008,.03),rand(.4,1.5),rand(2200,6400),1300,.001)
            gain=.085
        elif e=='Emplatar':
            ring(.002,1480,.5,.24,(1,1.52,2.41,3.6)); hit(0,210,.5); ring(.12,1930,.28,.22,(1,1.5,2.4)); air(.02,.12,.3,1200,600)
            gain=.075
        else:
            ring(0,1318,.6,.6,(1,2,3.01)); ring(.11,1760,.55,.75,(1,2,3.01))
            gain=.062
    elif g=='Cliente':
        # Tres gargantas: aguda, honda y burbujeante. Silabas sin idioma.
        base=(330,128,235)[toma%3]; oo=((700,1500),(430,950),(560,1900))[toma%3]
        if e=='Contento':
            for k,(q,d,a,b) in enumerate(((0,.13,1,1.35),(.16,.12,1.3,1.6),(.31,.34,1.45,2.05))): voz(q,d,base*a,base*b,.9,oo)
            gain=.085
        elif e=='Impaciente':
            for q,d,a,b in ((0,.34,1.15,.92),(.42,.16,.95,1.02),(.62,.40,1.05,.78)): voz(q,d,base*a,base*b,.8,(oo[0]*.75,oo[1]*.8),3.5)
            air(.02,.5,.18,800,500,.1); gain=.07
        else:
            for k,(q,d,a,b) in enumerate(((0,.15,1.2,1.5),(.17,.13,1.45,1.2),(.32,.16,1.3,1.75),(.51,.52,1.75,1.05))): voz(q,d,base*a,base*b,1,(oo[0]*1.25,oo[1]*1.1),19)
            air(0,.9,.3,1500,900,.05,17); gain=.10
        if toma%3==2:
            for k in range(14): q=rand(0,.9); f=rand(320,800); layer(q,.05,.35,.004,f,f*2)
    elif g=='Pies':
        k=0 if e.startswith('Andar') else 1 if e.startswith('Correr') else 2
        gain=[.058,.074,.083][k]
        heel=rand(.038,.066)-k*.008
        hit(0,100-k*10,.84)
        air(heel,.124,.54,760,550,.014)
        if e.endswith('Metal'):
            ring(.004,184,.29,.29)
            air(heel,.21,.51,1230,670,.019)
            ring(heel,620,.19,.16)
            air(.01,.105,.42,2650,1050)
        elif e.endswith('Madera'):
            ring(.006,174,.61,.16,(1,2.19,3.31))
            air(heel,.08,.42,510,240)
        else:
            chips(.005,.133,24,.42,2600)
            air(.024,.15,.53,1640,810,.015)
            if e.endswith('Gruta'):
                air(.078,.21,.29,510,350,.015)
                chips(.047,.13,6,.32,1000)
    elif g=='Filo':
        if e in ('Acero','Martillo','Coraza','Bloqueo','Parry'):
            plate(.001,1)
            if e=='Martillo': hit(.026,60,1.4)
            if e in ('Parry','Bloqueo','Coraza'):
                ring(.008,1080 if e=='Parry' else 781,.65,.81 if e=='Parry' else .32)
            gain=.14
        elif e=='Corte':
            cut(0,1)
            gain=.134
        elif e in ('Carga','Critico'):
            ring(0,810,.58,.3)
            ring(.046,1215,.37,.32)
            if e=='Critico': cut(.003,1)
        else:
            d={'Ligero':.192,'Pesado':.34,'Barrido':.22,'Destello':.14,'Picada':.26}.get(e,.32)
            slash(d)
            if e in ('Picada','Cierre','Llegada'):
                hit(.012,64,1.24)
                chips(.02,.24,17,.47,1500)
            elif e in ('Salida','Destello','AbrirCorte'):
                ring(.023,720,.24,.48)
                air(.043,.36,.48,570,380,.02)
            elif e=='Pesado': air(.02,.32,.76,167,93,.08)
            else: air(.043,.112,.32,3140,430,.044)
    elif g=='Archer':
        if e=='Tensar':
            air(0,.74,.53,640,385,.31,23)
            air(.032,.61,.64,2070,980,.16)
            for j in range(12):
                s=j*.049+rand(.001,.039)
                ring(s,270+9*j,.086,.094,(1,1.89,3.2))
                air(s,.084,.32,1570,860,.004)
            gain=.064
        elif e=='Lista':
            crystal(0,.62)
            gain=.064
        elif e=='Soltar':
            hit(0,107,.9)
            for j in (1,2.03,3.06,5.08):
                layer(.004,.296,.51/j,.001,188*j,164*j)
                layer(.009,.216,.21/j,.002,196*j,168*j)
            air(.007,.32,1.16,1970,1200,.024)
            ring(.017,1210,.15,.29)
            gain=.139
        elif e=='Vuelo':
            air(0,.31,1,2850,1040,.04)
            air(.019,.18,.58,980,245,.05)
            gain=.057
        elif e=='Carne': cut(0,1)
        elif e in ('Coraza','Parry','Espejo'):
            plate(0,.92)
            if e!='Coraza': crystal(.024,.9)
        elif e=='Piedra':
            hit(0,192,.84)
            chips(0,.27,21,.82,2150)
        else:
            slash(.158 if e=='Daga' else .35)
            if e!='Daga':
                crystal(.065,.64)
                air(.056,.6,.54,490,250,.056)
    elif e in NUEVOS.get(g,'').split():
        # Tono de la garganta, sus dos formantes, temblor y peso del cuerpo (Hz del golpe en el suelo).
        f,vocal,tiembla,peso={'Acechador':(132,(520,1150),23,92),'Fundidor':(84,(360,820),15,70),'Polilla':(610,(1500,2900),41,170),
            'Centinela':(61,(270,690),11,52),'Huso':(455,(1300,2600),37,190),'Viuda':(330,(950,2150),29,170),'Nahra':(74,(340,1180),17,48)}[g]
        chico=g in ('Huso','Viuda','Polilla'); grande=g in ('Centinela','Nahra')
        largo=1.45 if grande else .8 if chico else 1.
        def siseo(s,d,v): air(s,d,v,3300 if chico else 1900,1300 if chico else 850,d*.22,tiembla*1.6)
        if e=='Reposo':
            voz(0,.52*largo,f*1.04,f*.86,.8,vocal,tiembla); siseo(.05,.42*largo,.28); gain=.05
            if chico: chips(.04,.3,9,.35,2900)
        elif e=='Paso':
            hit(.002,peso,1.1 if grande else .42); chips(0,.07 if chico else .13,4 if chico else 9,.4,2700 if chico else 1500)
            if grande: air(.01,.26,.7,120,70,.012)
            gain=.075 if grande else .036
        elif e=='Descubre':
            voz(0,.2*largo,f*1.05,f*1.55,.85,vocal,tiembla); voz(.17*largo,.46*largo,f*1.6,f*1.08,1,(vocal[0]*1.25,vocal[1]*1.1),tiembla)
            siseo(.12*largo,.42*largo,.4); gain=.088
            if chico: chips(.02,.36,16,.5,3100)
        elif e=='Herida':
            voz(0,.17*largo,f*1.7,f*1.1,1,vocal,tiembla); air(0,.12,.5,1500,800); gain=.07
        elif e=='Stagger':
            hit(0,peso*1.3,.7); voz(.02,.44*largo,f*1.75,f*.74,1,vocal,tiembla*.6); siseo(.05,.36*largo,.35); gain=.1
        elif e=='Morir':
            voz(0,.95*largo,f*1.6,f*.5,1,vocal,tiembla*.5); siseo(.1,.8*largo,.45)
            cae=.5 if grande else .4
            hit(cae,peso,1.5 if grande else .7); chips(cae,.4,22 if grande else 10,.45,1500); gain=.11
        elif e in ('Ataque','Tijera'):
            slash(.2 if chico else .25); voz(0,.17 if chico else .3,f*1.45,f*1.1,.6,vocal,tiembla)
            if g=='Centinela':
                ring(.055,1190,.5,.36,(1,1.41,2.33,3.7)); ring(.075,1310,.4,.3,(1,1.52,2.6)); cut(.05,.7)
            else:
                # Dos quelíceros que se cierran.
                hit(.035,240 if chico else 130,.6); chips(.03,.06,8,.6,2600 if chico else 1700)
            gain=.105
        elif e in ('Arremetida','Carga','Avalancha'):
            voz(0,.36*largo,f*1.2,f*1.75,1,vocal,tiembla); slash(.4); hit(0,peso,.8); chips(0,.16,12,.4,1500)
            air(.03,.42,.7,peso*2.4,60,.12); gain=.105
        elif e=='Caida':
            hit(0,peso*.95,1.7 if grande else .9); chips(.004,.3,26 if grande else 12,.55,1500); air(.004,.42,.7,320,200,.01)
            gain=.13 if grande else .08
        elif e in ('Pulso','Corona'):
            hit(0,46,2.); hit(.05,61,1.2); air(.003,.85,1.1,150,95,.006); air(.01,.6,.8,900,620,.01); chips(.02,.6,38,.6,1600)
            if e=='Pulso': ring(.01,151,.5,.9); ring(.06,980,.28,.5)
            else: voz(0,.5,f*1.7,f*.9,.8,vocal,tiembla)
            gain=.15
        elif e=='Salva':
            crystal(.004,.9); slash(.22); hit(0,96,.8); gain=.11
        else: # Impacto del proyectil contra algo
            if g=='Fundidor': hit(0,88,1); air(.004,.5,.9,2600,1500,.008,31); chips(.01,.3,12,.4,900)
            elif g=='Polilla': crystal(0,.6); chips(0,.12,12,.7,3600)
            else: crystal(0,1); hit(0,120,.8); chips(0,.24,22,.8,3000)
            gain=.09
    elif g in ('Acechador','Polilla','Fundidor','Nido'):
        if e=='Paso':
            gain=.046
            if g=='Polilla': air(0,.24,.7,650,344,.05,52)
            else:
                hit(.002,76 if g=='Fundidor' else 155,.69)
                chips(0,.108,6,.4,1630)
                if g=='Fundidor': ring(.013,260,.31,.16)
        elif e in ('Herida','Stagger','Morir','Reposo','Fase','Aviso') or e.endswith('_Aviso'):
            dying=e in ('Morir','Fase')
            alarm=e.endswith('Aviso')
            d=1.26 if dying else .43 if alarm else .54 if e=='Reposo' else .212
            gain=.045 if e=='Reposo' else .066 if e=='Herida' else .128 if alarm else .098
            base={'Polilla':710,'Acechador':323,'Fundidor':155,'Nido':107}[g]
            if e=='Cristal_Aviso': crystal(.004,1)
            elif e=='Pulso_Aviso':
                hit(.003,76,1)
                hit(.177,71,.92)
            elif e=='Garra_Aviso':
                ring(0,630,.56,.153)
                ring(.082,540,.55,.164)
            elif e=='Carga_Aviso':
                air(.003,.48,1,357,132,.21,36)
                chips(0,.25,14,.55,1100)
            mod=rand(26,41) if g!='Polilla' else 71
            for j in (1,2.1,3.25):
                air(.001,d,1/j,base*j,base*j*.29,d*(.31 if alarm else .056),mod)
            if alarm or dying:
                layer(.012,d,.49,.056,base*.69 if alarm else base,base*1.43 if alarm else base*.36,flutter=mod)
                air(.03,d,.44,1800,800,.09,mod)
            if dying:
                hit(.27,58,1.1)
                chips(.21,.63,26,.46,1100)
                if e=='Fase': ring(.13,290,.44,1.27)
        else:
            slash(.23)
            if g=='Fundidor': hit(.01,77,1.04)
            if g=='Polilla':air(0,.29,.7,1420,600,.034,59)
            if e=='Proyectil': chips(.01,.17,9,.48,2130)
    elif g=='Mina':
        if e=='Aviso':
            ring(0,562,.65,.131)
            for j,s in enumerate((0,.19,.35,.49,.603,.698)):
                layer(s,.085,.58,.003,1180+55*j)
                air(s,.032,.42,2900,900)
        else:
            hit(0,61,1.65)
            air(0,.81,1.2,188,132)
            air(.004,.61,.91,1310,920)
            air(.018,1.27,.88,70,36,.044)
            chips(.031,.85,48,.73,1710)
            gain=.164
    elif g=='Fondo':
        gain=.065
        if e=='Gruta':
            air(0,2.7,.5,198,133,.52)
            for s in (0,.39,.91):
                h=rand(530,980)
                layer(s,.134,.35,.006,h,h*1.67)
                ring(s+.026,h*1.65,.075,.64)
        elif e=='Veta':
            air(0,2.84,.92,137,72,.38,13)
            air(.08,2.68,.37,440,220,.47)
            hit(.12,58,.7)
            chips(.2,1.2,22,.11,1180)
        else:
            air(0,2.62,.72,322,180,.52)
            air(.02,2.34,.54,972,488,.29)
            ring(.045,265,.17,.53)
            ring(.15,384,.09,.43)
    elif g=='Objetos':
        if e=='Llave':
            ring(0,1770,.54,.21)
            ring(.038,2110,.46,.28)
            ring(.097,1380,.35,.2)
            chips(0,.094,8,.26,3100)
        elif e=='Cofre':
            plate(.001,.77)
            hit(.106,98,.85)
            air(.063,.4,.49,1250,691,.06)
            ring(.187,292,.41,.39)
            crystal(.276,.68)
        elif e=='Premio': crystal(0,.86)
        else:
            air(0,.19,.59,774,536,.021)
            hit(.027,145 if e=='Tomar' else 96,.76)
            if e=='Colocar': ring(.05,343,.19,.15)
            if e=='Tomar': ring(.044,656,.19,.17)
            gain=.072
    elif g=='Jugador':
        if e=='Esquiva': slash(.245)
        elif e in ('Herida','Caer'):
            hit(0,71,1)
            air(.005,.26,.77,350,230)
            chips(.007,.094,9,.44,1250)
            if e=='Herida':air(0,.21,.67,1770,950)
        elif e=='Saltar':
            air(0,.24,1,627,420,.04)
            hit(.014,121,.51)
        elif e in ('Morir','Pulso'):
            for s in (0,.146,.59,.74):
                hit(s,53,.78 if s<.5 else .52)
                air(s,.39,.6,94,42)
            if e=='Morir': air(.01,1.64,.7,210,136,.24)
        else:
            air(0,.61,.5,440,180,.12)
            crystal(.042,.78)
            ring(.14,549,.38,.67)
    elif g=='Cabina' or e in ('Abrir','Cerrar'):
        d=.61 if e in ('Puerta','Abrir','Cerrar','Instalar') else 1.88
        hit(.001,94,.83)
        air(.018,d,.76,212,147,d*.21,18)
        air(.03,d,.49,1500,800,d*.16)
        hit(d*.54,73,.63)
        ring(d*.54,280,.29,.31)
        if d>1: air(.1,2.53,.84,75,35,.54)
    else:
        gain=.061 if g=='UI' else .088
        hit(0,226,.49)
        if e in ('Venta','Contrato','Cumplido'):
            ring(0,944,.54,.18)
            ring(.068,1416,.39,.29)
            chips(0,.134,9,.24,2400)
        elif e=='Cliente':
            ring(0,760,.54,.43)
            ring(.116,612,.36,.49)
        elif e in ('Error','Fondos'):
            ring(0,330,.48,.17)
            ring(.08,254,.44,.13)
        else:
            ring(0,{'Mover':740,'Confirmar':978,'Volver':522}.get(e,550),.32,.091)
    # Reflexiones tempranas de sala, con poca energía aguda.
    if g not in ('UI','Mercado'):
        dry=buf.copy()
        for delay,a in ((.018,.105),(.031,.063),(.058,.043),(.095,.025)):
            i=int(delay*FS)
            buf[i:]+=dry[:-i]*a
    # Cola difusa corta con reflexiones irregulares, sin eco rítmico.
    if g not in ('UI','Mercado','Fondo','Cocina'):
        length=.67 if e in ('Estallido','Fase','Cofre','Cristal_Aviso') or e.endswith('Gruta') else .32
        a=np.arange(round(FS*length))/FS
        ir=rng.standard_normal(len(a))*np.exp(-6*a/length)*np.minimum(1,a/.014)
        ir=np.convolve(ir,[.13,.22,.3,.22,.13],mode='same')
        ir*=.195/np.linalg.norm(ir)
        n=131072
        buf+=np.fft.irfft(np.fft.rfft(buf,n)*np.fft.rfft(ir,n),n)[:len(buf)]
    y=np.tanh(buf*1.12)
    y=y[:np.flatnonzero(abs(y)>.001)[-1]+1]
    y*=np.minimum(1,np.arange(len(y))[::-1]/140)
    y*=min(.81/max(abs(y)),gain/np.mean(y*y)**.5)
    y=y[:np.flatnonzero(abs(y)>.006)[-1]+round(.026*FS)]
    y*=np.minimum(1,np.arange(len(y))[::-1]/420)
    return y


if __name__=='__main__':
    niveles = []
    import sys
    for grupo,eventos in EVENTOS.items():
        if '--cocina' in sys.argv and grupo not in ('Cocina','Cliente'):
            continue
        if '--nido' in sys.argv and grupo not in ('Nido','Mina'):
            continue
        if '--bestias' in sys.argv and grupo not in NUEVOS:
            continue
        carpeta = ROOT/grupo
        carpeta.mkdir(exist_ok=True,parents=True)
        for nombre in eventos.split():
            if '--bestias' in sys.argv and nombre not in NUEVOS[grupo].split():
                continue
            for toma in range(3):
                ruta = carpeta/f'{grupo}_{nombre}_{toma}.wav'
                with wave.open(str(ruta),'wb') as archivo:
                    archivo.setparams((1,2,FS,0,'NONE',''))
                    archivo.writeframes((sintetizar(grupo,nombre,toma)*32767).astype('<i2').tobytes())
                with wave.open(str(ruta),'rb') as archivo:
                    y = np.frombuffer(archivo.readframes(archivo.getnframes()),'<i2')/32768.
                activos = np.flatnonzero(abs(y)>.005)
                hueco = np.diff(np.r_[0,activos,len(y)]).max()/FS
                if hueco>=.2: print(ruta.name,hueco)
                niveles.append([20*np.log10(max(abs(y))),20*np.log10(np.mean(y*y)**.5),hueco])
    print(len(niveles),'archivos, pico dBFS / RMS dBFS / silencio s, min y max')
    print(np.min(niveles,axis=0), np.max(niveles,axis=0))
    assert max(p for p,r,h in niveles)<-1 and max(h for p,r,h in niveles)<.2
