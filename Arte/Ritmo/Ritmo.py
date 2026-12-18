"""Blender 5.3 -b -P Ritmo.py -- repo destino Filo|Archer|Gestos|Fauna|Humo"""
from pathlib import Path
import sys, bpy, math
from math import sin,cos,pi,tau
repo,out,grupo=sys.argv[sys.argv.index('--')+1:]
arte=Path(repo).resolve()/'Arte'
out=Path(out).resolve()/grupo
out.mkdir(parents=True,exist_ok=False)
def leer(path):return (arte/path).read_text(encoding='utf-8-sig')
def cambiar(txt,a,b):
    assert txt.count(a)==1,a
    return txt.replace(a,b)
def curva(t,*puntos):
    for (a,x),(b,y) in zip(puntos,puntos[1:]):
        if t<=b:
            k=max(0,(t-a)/(b-a))
            return x+(y-x)*k*k*(3-2*k)
    return puntos[-1][1]
def detalle(nombre,f,d,p):
    # Ajustes sobre las poses completas. Los objetivos de pie y la raíz siguen el recorrido original.
    p=p.copy()
    t=f/d
    a=t*tau
    n=nombre.split('_')[-1]
    def mover(k,x,y,z):
        p[k]=tuple(i+j for i,j in zip(p[k],(x,y,z)))
    def pecho(g,i,l):
        p['torso']+=g;p['inclina']+=i;p['ladea']+=l
    if n in ('Corte1','Corte2','Corte3','CorteFuerte','Paso','CirculoFinal','Daga'):
        lado=-1 if n=='Corte2' else 1
        hit={'Corte1':7,'Corte2':8,'Corte3':10,'Daga':7}.get(n,.47*d)
        alto=n in ('Corte3','CorteFuerte')
        def impulso(v):
            return curva(v,(0,0),(.52*hit,-1),(hit,.45),(hit+3,1),(hit+6,.55),(d,0))
        c=impulso(f+1) if 0<f<d else 0
        b=impulso(f)
        h=impulso(f-1) if f<d else 0
        p['giro']+=lado*6*c
        pecho(lado*5*b, (7 if alto else 4)*b, lado*4*h)
        mover('cadera',lado*.032*c,.019*b,-.026*abs(c))
        p['cadera_lad']+=lado*3*c
        p['cabeza_alza']+=3*h
        if not alto and n!='Daga':
            mover('manoL',-.036*abs(h),-.06*h,.04*abs(h))
            mover('mano',-.024*lado*h,0,.039*(b-h))
    elif n in ('Caminar','Correr','SprintNinja','Baile'):
        fuerza={'Caminar':1,'Correr':1.25,'SprintNinja':.75,'Baile':1.8}[n]
        pecho(5*fuerza*sin(a-.38),1.7*cos(2*a-.4),3*fuerza*sin(a+.25))
        p['cadera_lad']-=2.4*sin(a)
        p['cabeza_alza']+=1.6*cos(2*a-.85)
        mover('manoL',-.018*cos(a),.036*sin(a-.35),.022*sin(2*a-.8))
        mover('mano',.012*cos(a),-.028*sin(a-.35),.017*sin(2*a-.6))
    elif n in ('Idle','Guardia','EnArmas','CirculoCarga','Caer','SaltoBucle','Sentarse','Avion'):
        # Leve desfase respiratorio entre caja torácica, cabeza y puños.
        r=sin(a-.7)+.644217687
        pecho(2.4*sin(a),-1.35*r,1.8*sin(a))
        p['cabeza_alza']+=1.1*sin(a)
        mover('mano',.008*sin(a),.005*sin(a),.011*r)
        mover('manoL',0,.01*sin(a),.014*sin(a))
    elif n in ('DobleSalto','Esquivar','Saltar','Aterrizar','Golpe','Humo','Saludo','Duda','GirarDer90','GirarIzq90','FrenarCorrer','ArrancarCaminar','ArrancarCorrer'):
        q=sin(pi*t)**2
        giro=-1 if n=='GirarIzq90' else 1
        pecho(giro*6*sin(a)*q,(-5 if n.startswith('Arrancar') else 6)*q,3*giro*sin(a)*q)
        p['cabeza_alza']+=4*sin(a-.6)*q
        if n in ('Aterrizar','FrenarCorrer','Golpe'):
            mover('cadera',0,0,-.044*curva(t,(0,0),(.3,1),(.7,.1),(1,0)))
            mover('manoL',-.04*q,.045*q,-.055*q)
        if n in ('Esquivar','DobleSalto'):
            mover('manoL',.045*q,.04*q,.045*sin(a))
        if n=='Saludo':mover('manoL',0,.03*sin(5*a)*q,.045*cos(5*a)*q)
    return p
ARCHER="""
baseArco=dict(pieL=(-.12,.255,0,-18),pieR=(.13,-.26,0,41),cadera=(0,0,-.075))
tensa=dict(baseArco,agarre=.14,mano=(.046,.109,1.54),manoL=(-.205,.773,1.54),giro=-31,torso=-32,cabeza=60,hoja=(0,1,0),filo=(0,0,1),codo=(.55,-.42,.64),inclina=2,ladea=-2,cabeza_alza=1)
alza=dict(tensa,agarre=.64,mano=(.12,.265,1.91),manoL=(-.17,.48,1.87),giro=-22,torso=-16,cabeza=35,codo=(.58,-.12,.24),cadera=(.02,-.04,-.045))
animacion('Siro_Tensar',0,[
 (0,LISTO),(3,dict(alza,agarre=.06,mano=(.53,.12,1.275),manoL=(-.43,.27,1.28),pieR=(.09,-.135,.057,25),cadera=(0,-.02,-.108))),
 (7,alza),(9,dict(alza,agarre=.4,mano=(.105,.35,1.815),manoL=(-.22,.615,1.83),torso=-24,cabeza=45)),
 (13,dict(tensa,mano=(.119,.19,1.59),manoL=(-.21,.74,1.61),torso=-34,cabeza=63)),
 (18,tensa),(20,tensa),(55,tensa)])
animacion('Siro_Soltar',100,[
 (0,tensa),(1,dict(tensa,mano=(.135,-.06,1.55),torso=-35)),
 (2,dict(tensa,mano=(.154,-.247,1.565),manoL=(-.211,.774,1.56),torso=-37,cabeza=64)),
 (4,dict(tensa,mano=(.195,-.29,1.50),manoL=(-.219,.746,1.515),torso=-35)),
 (6,dict(tensa,mano=(.39,-.17,1.32),manoL=(-.22,.57,1.31),torso=-26,cabeza=51)),
 (8,dict(LISTO,agarre=0,mano=(.35,.13,1.12),manoL=(-.33,.27,1.04),cadera=(0,0,-.07)))])
animacion('Siro_Daga',200,[
 (0,LISTO),
 (2,dict(giro=-17,torso=-29,mano=(.49,.01,1.30),hoja=(.72,.14,.65),cadera=(.06,-.035,-.15),manoL=(-.26,.39,1.12),pieL=(-.13,-.13,0,-27),pieR=(.065,.052,.036,15))),
 (4,dict(giro=-26,torso=-32,ladea=-13,mano=(.63,.045,1.55),hoja=(.91,-.28,.37),filo=(0,1,-.42),cadera=(.09,-.045,-.20),inclina=14,pieR=(.13,.22,.105,21))),
 (6,dict(giro=2,torso=-12,mano=(.47,.46,1.42),hoja=(.57,.82,-.10),filo=(-.5,.26,-.66),cadera=(.072,.10,-.20),manoL=(-.54,-.03,1.19),pieR=(.138,.354,0,19),inclina=23,ladea=1)),
 (7,dict(giro=15,torso=13,mano=(.075,.775,1.19),hoja=(-.29,.91,-.29),filo=(-.62,-.3,-.59),cadera=(.044,.153,-.225),manoL=(-.59,-.155,1.33),inclina=27,ladea=11)),
 (9,dict(mano=(-.41,.49,.83),hoja=(-.91,.05,-.42),filo=(.12,-.65,-.81),torso=36,giro=22,cadera=(-.042,.16,-.251),manoL=(-.50,-.37,1.33),inclina=29,ladea=15)),
 (12,dict(mano=(-.46,.29,.79),hoja=(-.8,-.47,-.38),torso=28,giro=19,manoL=(-.47,-.21,1.10),inclina=23,ladea=9)),
 (15,dict(mano=(-.065,.46,.89),torso=7,giro=5,cadera=(0,.056,-.14),inclina=14,pieR=(.076,.18,.078,12),manoL=(-.43,.036,1.02))),
 (19,LISTO)])
"""
if grupo in ('Filo','Archer','Gestos','Humo'):
    filo=grupo=='Filo'
    src=arte/('Filo/anim.py' if filo else 'Siro/Tensar.py')
    txt=leer(src)
    sys.argv=['blender','--']+([str(out),'combate'] if filo else [str(arte/'Filo/SKM_Filo.fbx'),str(out),'--gestos'])
    if filo:
        txt=cambiar(txt,'if COMBATE and nombre not in','if False and nombre not in')
        txt=cambiar(txt,'if not COMBATE:', 'if True:')
    if grupo=='Gestos':
        # Las poses parciales arrastraban la pierna y el cuello de la clave anterior.
        txt=cambiar(txt,'avion=dict(mano=', 'avion=dict(LISTO,mano=')
        txt=cambiar(txt,'asiento=dict(cadera=', 'asiento=dict(LISTO,cadera=')
        txt=cambiar(txt,'(39,dict(inclina=9,cabeza=14))','(18,dict(inclina=7,cabeza=6,manoL=(-.29,.33,.42))),(39,dict(inclina=9,cabeza=14,manoL=(-.30,.34,.41)))')
        txt=cambiar(txt,'(19,dict(cabeza=43))','(19,dict(cabeza=43,mano=(.51,.2,1.44),giro=6))')
        txt=cambiar(txt,'duda=dict(mano=', 'duda=dict(LISTO,mano=')
    if grupo=='Archer':
        # Orientar la palma por sus ejes anatómicos en lugar de arrastrar la pose de reposo.
        clave='    poner_matriz(E_ManoL, Tv @ mat_hueso_en("hand_l", rl, g(W(*p["manoL"]))))'
        txt=cambiar(txt,clave,'''    if p.get("agarre",0):
        eje=rest("middle_01_l").translation-rest("hand_l").translation
        dedos=rest("index_01_l").translation-rest("pinky_01_l").translation
        destino=marco(D(-.086,1,p["agarre"]),D(0,0,1)) @ marco(eje,dedos).transposed()
        rl=destino
'''+clave)
        txt=txt[:txt.index('if "--gestos" in argv:')]+ARCHER+'\n'+txt[txt.index('for nombre, (ini, fin, loop) in ANIMS.items():'):]
    txt=cambiar(txt,'    previo = dict(REPOSO)\n    fin = inicio','    inicio*=2\n    previo = dict(REPOSO)\n    fin = inicio')
    txt=cambiar(txt,'        aplicar(previo, inicio + frame)\n        fin = inicio + frame','        aplicar(detalle(nombre,frame,claves[-1][0],previo), inicio + 2*frame)\n        fin = inicio + 2*frame')
    txt=txt.replace('scn.render.fps = 30','scn.render.fps = 60')
    if grupo=='Humo':
        humo=leer('Humo/Humo.py')
        txt=txt[:txt.index('if "--gestos" in argv:')].replace('inicio*=2','inicio*=1').replace('2*frame','frame')+humo[humo.index("animacion('AN_Humo'"):humo.index('exec(rig[rig.index')]+txt[txt.index('for nombre, (ini, fin, loop) in ANIMS.items():'):]
    ctx=dict(__file__=str(src),detalle=detalle)
    exec(compile(txt,str(src),'exec'),ctx)
    s=bpy.context.scene
    for k,(i,j,loop) in ctx['ANIMS'].items():
        s.timeline_markers.new(k,frame=i)
    s.frame_start=0;s.frame_end=max(v[1] for v in ctx['ANIMS'].values());s.frame_set(0)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/(grupo+'.blend')),compress=True)
    print('RITMO_OK',grupo,len(ctx['ANIMS']))
elif grupo=='Fauna':
    # Las curvas se expresan en tiempo normalizado para respetar las ventanas de IA.
    txt=leer('Enemigos/Animar.py')
    txt=cambiar(txt,'out.mkdir(exist_ok=False)','b.ops.wm.open_mainfile(filepath=str(arte/"Enemigos/Fauna.blend"))')
    txt=cambiar(txt,'strike=sin(pi*min(1,t*1.7))**2 if kind==\'Ataque\' else 0',"""strike=curva(t,(0,0),(.22 if name=='Acechador' else .31,1),(.66,-.13),(1,0)) if kind=='Ataque' else 0
   eco=curva(t,(0,0),(.39,1),(.77,-.17),(1,0)) if kind=='Ataque' else 0
   retro=sin(pi*t)**2 if kind=='Carga' else 0
   ruido=sin(w*4)*sin(pi*t)**2 if kind=='Golpe' else 0""")
    txt=cambiar(txt,'    r=p.bone.matrix_local.to_3x3()',"""    # Segundo movimiento de las masas tras la aceleración principal.
    if n in ('Torax','Caldera'):
     if name=='Acechador':
      x+=2.8*sin(w)*run
      rz+=.072*sin(w-.4)*run+.075*retro
      rx+=.12*retro-.11*eco+.08*ruido
      z+=3.6*strike-2.2*eco
     elif name=='Fundidor':
      ry+=.055*sin(w)*run+.07*eco
      z+=1.6*cos(2*w+.6)*run-2*retro
      rx+=.1*eco-.08*retro
     else:
      rz+=.095*sin(w)*run+.1*retro
      z+=2.8*sin(2*w+.45)*run+4*retro
      rx+=.12*eco
     if dead:
      z+=4.2*curva(t,(0,0),(.19,-1),(.32,.4),(.56,0),(1,0))
      rz+=.16*fall
    elif n=='Mandibula':
     rx+=.13*retro+.085*eco+.038*sin(w*2-.7)*(kind=='Reposo')+.06*ruido
    elif n in ('Testa','Visor'):
     rz+=.085*sin(w-.8)*(kind=='Reposo')-.058*sin(w)*run+.1*eco
     rx+=.09*ruido+.14*eco+.045*cos(w*2)*run
    elif n=='Fuelle':
     x+=1.3*sin(w-.35)*run
     k=.062*sin(w-.9)*(kind=='Reposo')+.065*retro-.071*eco
     scale=tuple(v+k for v in scale)
    elif n.startswith('Ala'):
     freq={'Reposo':7,'Marcha':4,'Aturdido':3}.get(kind,2)
     peso=1 if run or stun or kind=='Reposo' else sin(pi*t)**2
     rz=side*((.76 if run else .53)*sin(freq*w)*peso+1.19*fall+.39*charge+.26*eco)
     rx+=.19*sin(freq*w-.65)*peso+.23*retro
     ry+=side*.12*sin(freq*w-1.2)*peso
    elif n.startswith('Tibia'):
     rx+=.13*max(0,sin(phase-.48))*run+.18*eco*(j==0)
    elif n.startswith('Piston'):
     z+=2.6*max(0,sin(phase-.35))*run
     ry+=side*.13*retro
    r=p.bone.matrix_local.to_3x3()""")
    sys.argv=['blender','--',str(out)]
    exec(compile(txt,'Animar.py','exec'),globals())
