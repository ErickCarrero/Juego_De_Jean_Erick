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
def barrido(poses,f,p):
    # Hermite monótona. Atravesar las claves de contacto sin frenar en cada
    # una, con velocidad cero sólo al invertir el sentido o cerrar el clip.
    j=next(i for i in range(1,len(poses)) if f<=poses[i][0])
    a,u=poses[j-1]; b,v=poses[j]
    t=(f-a)/(b-a)
    for k in ('mano','manoL','hoja','filo','giro','torso','inclina','cadera'):
        def valor(i):
            x=poses[i][1][k]
            return x[c] if isinstance(x,tuple) else x
        def pendiente(i):
            if not 0<i<len(poses)-1:return 0.
            l=(valor(i)-valor(i-1))/(poses[i][0]-poses[i-1][0])
            r=(valor(i+1)-valor(i))/(poses[i+1][0]-poses[i][0])
            return 2*l*r/(l+r) if l*r>0 else 0.
        x=p[k]
        # La pelvis ya incluye la compensación de avance de cortes_con_paso.
        vals=[]
        for c in range(len(x) if isinstance(x,tuple) else 1):
            ajuste=(b-a)*t*(1-t)*((1-t)*pendiente(j-1)-t*pendiente(j))
            if k=='cadera':ajuste*=(1,.30,0)[c]
            vals.append((x[c] if isinstance(x,tuple) else x)+ajuste)
        p[k]=tuple(vals) if isinstance(x,tuple) else vals[0]
    return p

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
        if n in ('Corte1','Corte2','Corte3'):
            # Describir el arco exterior de la mano desde la preparación.
            # El desplazamiento se anula en contacto y al final del arrastre.
            inicio,fin={'Corte1':(4,10),'Corte2':(4,11),'Corte3':(6,12)}[n]
            if inicio<f<hit:
                arco=sin(pi*(f-inicio)/(hit-inicio))**2
                mover('mano',(.012 if alto else .062*lado)*arco,.025*arco,.038*arco)
                if alto:mover('manoL',.012*arco,.025*arco,.038*arco)
            elif hit<f<fin and not alto:
                arco=sin(pi*(f-hit)/(fin-hit))**2
                mover('mano',-.026*lado*arco,.036*arco,-.015*lado*arco)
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
# La mano derecha acompaña la cuerda desde el pecho hasta la mejilla.
tensa=dict(baseArco,agarre=.14,mano=(.092,.052,1.512),manoL=(-.205,.773,1.52),giro=-31,torso=-32,cabeza=60,hoja=(-.34,1,0),filo=(0,0,1),codo=(.89,-.42,.35),inclina=2,ladea=-2,cabeza_alza=1)
prepara=dict(tensa,agarre=.22,mano=(.015,.405,1.345),manoL=(-.183,.543,1.34),giro=-22,torso=-16,cabeza=35,codo=(.46,-.18,.04),cadera=(.02,-.04,-.08))
animacion('Siro_Tensar',0,[
 (0,LISTO),(3,dict(prepara,mano=(.145,.307,1.12),manoL=(-.26,.381,1.13),pieR=(.09,-.135,.045,25),cadera=(0,-.02,-.095))),
 (6,prepara),(9,dict(prepara,mano=(.015,.345,1.465),manoL=(-.192,.66,1.46),torso=-24,cabeza=45,codo=(.63,-.29,.21))),
 (13,dict(tensa,mano=(.078,.158,1.50),manoL=(-.209,.74,1.502),torso=-29,cabeza=56)),
 (18,tensa),(20,tensa),(55,tensa)])
animacion('Siro_Soltar',100,[
 (0,tensa),(1,dict(tensa,mano=(.117,.005,1.508),torso=-33)),
 (2,dict(tensa,mano=(.14,-.032,1.506),manoL=(-.211,.774,1.533),torso=-35,cabeza=63)),
 (4,dict(tensa,mano=(.166,-.051,1.49),manoL=(-.219,.746,1.495),torso=-35)),
 (6,dict(tensa,mano=(.26,.015,1.38),manoL=(-.22,.57,1.31),torso=-26,cabeza=51)),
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
# Salto asimétrico. Suelta al cuadro 18 (0,30 s).
vuelo=dict(tensa,pieL=(-.14,.28,.31,-12,-24),pieR=(.095,-.24,.12,24,-40),inclina=9,ladea=-8,cadera=(0,0,-.09))
animacion('Siro_Cenit',300,[
 (0,LISTO),(3,dict(prepara,mano=(.12,.36,1.38),manoL=(-.29,.49,1.51),pieL=(-.1,.19,.24,-15,-18),pieR=(.08,-.2,.09,20,-35))),
 (6,dict(vuelo,mano=(.096,.19,1.52),manoL=(-.23,.69,1.46))),
 (8,dict(vuelo,manoL=(-.225,.762,1.40))),(9,dict(vuelo,manoL=(-.225,.762,1.40))),
 (11,dict(vuelo,mano=(.17,-.055,1.46),manoL=(-.22,.77,1.47),torso=-38,inclina=3)),
 (14,dict(vuelo,mano=(.34,.02,1.26),manoL=(-.29,.58,1.27),torso=-22,pieL=(-.12,.18,.15,-10,-10))),
 (18,LISTO)])
animacion('Siro_Repliegue',350,[
 (0,LISTO),(3,dict(mano=(.06,.38,1.27),manoL=(-.23,.46,1.21),giro=-19,torso=-17,inclina=18,cadera=(0,0,-.16))),
 (6,dict(mano=(.57,.42,1.51),manoL=(-.55,.44,1.35),giro=11,torso=12,inclina=-6,cadera=(0,-.04,-.08),pieL=(-.13,.22,.21,-18),pieR=(.12,-.16,.07,24))),
 (9,dict(mano=(.78,-.01,1.32),manoL=(-.69,.22,1.11),torso=19,inclina=6,pieR=(.11,-.21,.16,19))),
 (14,LISTO)])
animacion('Siro_Cielo',400,[
 (0,LISTO),(4,dict(mano=(.27,.27,1.06),manoL=(-.32,.32,1.02),cadera=(0,0,-.18),inclina=16,giro=-18,torso=-21)),
 (9,dict(mano=(.34,.18,1.98),manoL=(-.55,.12,1.16),inclina=-8,giro=9,torso=12,cabeza_alza=15,cadera=(0,0,-.035))),
 (11,dict(mano=(.21,.46,1.86),torso=19,cabeza_alza=8)),
 (14,dict(mano=(.08,.7,1.24),manoL=(-.53,-.14,1.03),cadera=(0,.03,-.125),inclina=19,torso=25,cabeza=-23)),
 (19,dict(mano=(.29,.42,.98),torso=6,inclina=10)),(23,LISTO)])
"""
if grupo in ('Filo','Archer','Gestos','Humo'):
    filo=grupo=='Filo'
    src=arte/('Filo/anim.py' if filo else 'Siro/Tensar.py')
    txt=leer(src)
    sys.argv=['blender','--']+([str(out),'combate'] if filo else [str(arte/'Filo/SKM_Filo.fbx'),str(out),'--gestos'])
    if filo:
        txt=cambiar(txt,'        yield f,p\n\ndef animacion','        yield f,barrido(poses,f,p)\n\ndef animacion')
        txt=cambiar(txt,'elif COMBATE and nombre not in','elif False and nombre not in')
        txt=cambiar(txt,'if not COMBATE:', 'if True:')
    if grupo=='Gestos':
        # Las poses parciales arrastraban la pierna y el cuello de la clave anterior.
        txt=cambiar(txt,'avion=dict(mano=', 'avion=dict(LISTO,mano=')
        txt=cambiar(txt,'asiento=dict(cadera=', 'asiento=dict(LISTO,cadera=')
        txt=cambiar(txt,'(39,dict(inclina=9,cabeza=14))','(18,dict(inclina=7,cabeza=6,manoL=(-.29,.33,.42))),(39,dict(inclina=9,cabeza=14,manoL=(-.30,.34,.41)))')
        txt=cambiar(txt,'(19,dict(cabeza=43))','(19,dict(cabeza=43,mano=(.51,.2,1.44),giro=6))')
        txt=cambiar(txt,'duda=dict(mano=', 'duda=dict(LISTO,mano=')
    if grupo=='Archer':
        # Ajustar la dirección de flexión en cada muestra exportada sin mover la muñeca.
        exportar='for nombre, (ini, fin, loop) in ANIMS.items():'
        ajuste="""
ik=iks['mano_r']
inicial=ik.pole_angle
def situar(n):return A.matrix_world @ PB[n].head
def orientar(f,peso):
    scn.frame_set(f)
    h=situar('hand_r')
    eje=(situar('middle_01_l')-situar('middle_01_r')).normalized()
    ideal=h-eje*27+Vector((0,0,.5))
    # La guía acompaña la subida antes de que la cuerda entre en tensión.
    guia=Vector((-30,0,h.z-6))
    meta=guia.lerp(ideal,peso)
    def evaluar(a):
        ik.pole_angle=a
        bpy.context.view_layer.update()
        return (situar('lowerarm_r')-meta).length_squared,ik.pole_angle
    mejor=min(evaluar(math.radians(k)) for k in range(-180,181,15))[1]
    mejor=min(evaluar(mejor+math.radians(k)) for k in range(-14,15,2))[1]
    ik.pole_angle=mejor
    ik.keyframe_insert('pole_angle',frame=f)
for f in (0,216,400):
    ik.pole_angle=inicial
    ik.keyframe_insert('pole_angle',frame=f)
for f in range(1,37):
    orientar(f,min(1,max(0,(f-10)/16)))
for f in (110,200):
    scn.frame_set(36)
    ik.keyframe_insert('pole_angle',frame=f)
for f in range(201,213):
    orientar(f,min(1,(215-f)/6))
for f in (600,636,700):
    ik.pole_angle=inicial
    ik.keyframe_insert("pole_angle",frame=f)
for f in range(604,629):
    orientar(f,min(1,(f-604)/9,(629-f)/6))
# Hornear el brazo en FK. Conservar los controles IK silenciados para futuras ediciones.
cadena=[PB[n] for n in ('upperarm_r','lowerarm_r','hand_r')]
poses={}
for nombre,(ini,fin,_) in ANIMS.items():
    filas=[]
    for f in range(ini,fin+1):
        scn.frame_set(f)
        filas.append([A.convert_space(pose_bone=b,matrix=b.matrix.copy(),from_space='POSE',to_space='LOCAL').to_quaternion() for b in cadena])
    if nombre!='Siro_Daga':
        # Filtro simétrico sin retrasar la suelta. Respetar los dos extremos de cada clip.
        for paso in range(5 if nombre=='Siro_Cenit' else 3):
            filas=[filas[0]]+[[q.slerp(filas[j-1][i].slerp(filas[j+1][i],.5),.5) for i,q in enumerate(filas[j])] for j in range(1,len(filas)-1)]+[filas[-1]]
    poses[ini]=filas
ik.mute=True
for ini,filas in poses.items():
    for j,fila in enumerate(filas):
        for b,q in zip(cadena,fila):
            b.rotation_mode='QUATERNION'
            b.rotation_quaternion=q
            b.keyframe_insert("rotation_quaternion",frame=ini+j)
# Girar el plano del brazo sobre hombro-muñeca. Compensar la mano en espacio local.
from mathutils import Quaternion
for inicio,fin,claves in [
    (0,110,[(0,0),(14,0),(20,39),(24,57),(28,53),(36,46),(110,46)]),
    (200,216,[(200,46),(204,25),(208,8),(216,0)]),
    (600,636,[(600,0),(606,0),(612,47),(616,43),(618,43),(624,9),(636,0)])]:
    for f in range(inicio,fin+1):
        scn.frame_set(f)
        u,e,h=cadena
        ang=curva(f,*claves)
        if not ang:continue
        rot=Quaternion((h.head-u.head).normalized(),math.radians(ang))
        qu=u.matrix.to_quaternion()
        qh=h.matrix.to_quaternion()
        u.rotation_quaternion=u.rotation_quaternion @ (qu.inverted() @ rot @ qu)
        h.rotation_quaternion=h.rotation_quaternion @ (qh.inverted() @ rot.inverted() @ qh)
        for b in (u,h):b.keyframe_insert("rotation_quaternion",frame=f)
"""
        # Orientar la palma por sus ejes anatómicos en lugar de arrastrar la pose de reposo.
        clave='    poner_matriz(E_ManoL, Tv @ mat_hueso_en("hand_l", rl, g(W(*p["manoL"]))))'
        txt=cambiar(txt,clave,'''    if p.get("agarre",0):
        eje=rest("middle_01_l").translation-rest("hand_l").translation
        dedos=rest("index_01_l").translation-rest("pinky_01_l").translation
        destino=marco(D(-.086,1,p["agarre"]),D(0,0,1)) @ marco(eje,dedos).transposed()
        rl=destino
'''+clave)
        txt=txt[:txt.index('if "--gestos" in argv:')]+ARCHER+'\n'+ajuste+txt[txt.index('for nombre, (ini, fin, loop) in ANIMS.items():'):]
    txt=cambiar(txt,'    previo = dict(REPOSO)\n    fin = inicio','    inicio*=2\n    previo = dict(REPOSO)\n    fin = inicio')
    txt=cambiar(txt,'        aplicar(previo, inicio + frame)\n        fin = inicio + frame','        aplicar(detalle(nombre,frame,claves[-1][0],previo), inicio + 2*frame)\n        fin = inicio + 2*frame')
    txt=txt.replace('scn.render.fps = 30','scn.render.fps = 60')
    if grupo=='Humo':
        humo=leer('Humo/Humo.py')
        txt=txt[:txt.index('if "--gestos" in argv:')].replace('inicio*=2','inicio*=1').replace('2*frame','frame')+humo[humo.index("animacion('AN_Humo'"):humo.index('exec(rig[rig.index')]+txt[txt.index('for nombre, (ini, fin, loop) in ANIMS.items():'):]
    ctx=dict(__file__=str(src),detalle=detalle,curva=curva,barrido=barrido)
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
    txt=cambiar(txt,'strike=sin(pi*min(1,t*1.7))**2 if kind==\'Ataque\' else 0',"""strike=eco=0
   # El reloj de IA dispara en la unión Carga/Ataque. Compartir pose
   # y dejar el rebote de la cabeza y los apéndices para después.
   salida,rebote={'Acechador':(.86,.19),'Fundidor':(.78,.34),'Polilla':(.83,.24)}[name]
   if kind=='Carga':
    charge=curva(t,(0,0),(.65,.94),(salida,1),(1,0))
    strike=curva(t,(0,0),(salida,0),(1,1))
    eco=curva(t,(0,0),(salida,0),(1,.32))
   elif kind=='Ataque':
    charge=0
    strike=curva(t,(0,1),(.35*rebote,1.055),(.68,-.11),(1,0))
    eco=curva(t,(0,.32),(rebote,1),(.82,-.13),(1,0))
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
     compresion=curva(t,(0,0),(.34,1),(.82,-.13),(1,0)) if kind=='Ataque' else 0
     k=.062*sin(w-.9)*(kind=='Reposo')+.065*retro-.071*compresion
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
