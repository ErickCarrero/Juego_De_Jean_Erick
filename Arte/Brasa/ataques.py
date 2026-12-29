"""Animaciones de Brasa en el suelo: espera, trote, carrera, tres golpes, guardia, embestida, escoria, martillazo, plantar, desafio y herida.

    python Arte/Brasa/ataques.py [clip ...]        (despues de brasa.py)

Cada pose da el tronco en grados y las manos y los pies en centimetros (afuera, adelante, arriba); el codo y la rodilla salen solos.
Las manos van con el pecho. Deja Anims/Brasa_*.fbx, en el sitio, a 60 cuadros por segundo. La cadera va encogida como en anim.py.
"""
import bpy, math, sys
from pathlib import Path
from mathutils import Matrix, Vector as V
D=Path(__file__).resolve().parent
for q in ('Vado','Giro'): sys.path.insert(0,str(D.parent/q))
sys.dont_write_bytecode=True
import postura as P, carrera
CADERA=95.9/107; TAU=math.tau; sin,cos=math.sin,math.cos
bpy.ops.wm.open_mainfile(filepath=str(D/'Brasa.blend')); sc=bpy.context.scene; sc.render.fps=60
A=bpy.data.objects['Armature']
for o in list(sc.objects):
    if o!=A: bpy.data.objects.remove(o,do_unlink=True)
R0={b.name:b.matrix_local.copy() for b in A.data.bones}; PA={b.name:b.parent.name if b.parent else None for b in A.data.bones}
COL=['spine_01','spine_02','spine_03','spine_04','spine_05']; SOLO=sys.argv[1:]
def pose(b=None,**k):
    """mD/mI: mano (afuera, adelante, arriba). cD/cI: hacia donde sale el codo. pD/pI: pie (afuera, adelante, alza, punta abajo, abre).
    tronco/cadera/cabeza inclinan al frente; giro/vira/mira giran: + adelanta el hombro derecho; lado ladea a su derecha."""
    p=dict(sube=(0,),ade=(0,),cadera=(0,),vira=(0,),tronco=(3,),giro=(0,),lado=(0,),cabeza=(-2,),mira=(0,),hombro=(0,0),
           mD=(66,14,106),mI=(66,14,106),cD=(.7,-1,0),cI=(.7,-1,0),pD=(27,0,0,0,10),pI=(27,4,0,0,10)) if b is None else dict(b)
    for n,v in k.items(): assert n in p,n; p[n]=tuple(v) if isinstance(v,(tuple,list)) else (v,)
    return p
def cuerpo(p):
    m={b:q.copy() for b,q in R0.items()}; rx=lambda g:Matrix.Rotation(math.radians(g),3,'X'); rz=lambda g:Matrix.Rotation(math.radians(g),3,'Z'); ry=lambda g:Matrix.Rotation(math.radians(g),3,'Y')
    P.lleva(m,PA,'pelvis',Matrix.Translation((0,-p['ade'][0],p['sube'][0]))); P.gira(m,PA,'pelvis',rz(p['vira'][0])@rx(p['cadera'][0]))
    for b in COL: P.gira(m,PA,b,rz(p['giro'][0]/5)@ry(-p['lado'][0]/5)@rx(p['tronco'][0]/5))
    for b,k in (('neck_01',.3),('neck_02',.3),('head',.4)): P.gira(m,PA,b,rz(p['mira'][0]*k)@rx(p['cabeza'][0]*k))
    falta=0.
    for l,s,L in (('l',1,'I'),('r',-1,'D')):
        P.gira(m,PA,'clavicle_'+l,ry(-s*p['hombro'][0 if L=='D' else 1]))
        x,f,z,g,y=p['p'+L]; meta=V((s*x,R0['foot_'+l].translation.y-f,R0['foot_'+l].translation.z+z))
        falta=max(falta,(meta-m['thigh_'+l].translation).length-LP[l]); estira(m,'thigh_','calf_','foot_',l,meta,V((s*(.12+y/60),-1,.1)),LP[l])
        P.gira(m,PA,'foot_'+l,rz(s*y)@rx(g)@R0['foot_'+l].to_3x3()@m['foot_'+l].to_3x3().inverted())
        if g>0 and z<14: P.gira(m,PA,'ball_'+l,rx(-g*.8))
        T=m['spine_05']@R0['spine_05'].inverted(); x,f,z=p['m'+L]; c=p['c'+L]
        estira(m,'upperarm_','lowerarm_','hand_',l,T@V((s*x,-f,z)),T.to_3x3()@V((s*c[0],-c[1],c[2])),LB[l])
    return m,falta
largo=lambda *q:sum((R0[a].translation-R0[b].translation).length for a,b in zip(q,q[1:]))
LP={l:largo('thigh_'+l,'calf_'+l,'foot_'+l)*.996 for l in 'lr'}; LB={l:largo('upperarm_'+l,'lowerarm_'+l,'hand_'+l)*.985 for l in 'lr'}
def estira(m,a,b,c,l,meta,codo,L):
    v=meta-m[a+l].translation
    if v.length>L: meta=m[a+l].translation+v*L/v.length
    P.miembro(m,PA,a+l,b+l,c+l,meta,codo)
EASE={'s':lambda t:t*t*(3-2*t),'a':lambda t:t**2.2,'d':lambda t:1-(1-t)**2.2,'l':lambda t:t}
def mezcla(a,b,t): return {k:tuple(x*(1-t)+y*t for x,y in zip(a[k],b[k])) for k in a}
def clip(nombre,claves=None,bucle=None,dur=0,tope=6.):
    """claves: (cuadro, pose, entrada): s suave, a acelera, d frena."""
    if SOLO and nombre not in SOLO: return
    fin=claves[-1][0] if claves else dur; A.animation_data_clear(); falta=0.; ult={}
    for f in range(fin+1):
        if claves:
            i=max(k for k in range(len(claves)-1) if claves[k][0]<=f); a,b=claves[i],claves[i+1]; p=mezcla(a[1],b[1],EASE[b[2]]((f-a[0])/(b[0]-a[0])))
        else: p=bucle(f/dur)
        m,q=cuerpo(p); falta=max(falta,q)
        for pb in A.pose.bones:
            n,pa=pb.name,PA[pb.name]; M=m[n].copy()
            if n=='pelvis': M.translation=M.translation*CADERA
            B=((m[pa]@R0[pa].inverted()@R0[n]) if pa else R0[n]).inverted()@M; q=B.to_quaternion()
            if n in ult and q.dot(ult[n])<0: q.negate()
            ult[n]=q.copy(); pb.rotation_mode='QUATERNION'; pb.rotation_quaternion=q; pb.location=B.translation if n=='pelvis' else (0,0,0)
            pb.keyframe_insert('rotation_quaternion',frame=f)
            if n=='pelvis': pb.keyframe_insert('location',frame=f)
    sc.frame_start,sc.frame_end=0,fin; bpy.ops.object.select_all(action='DESELECT'); A.select_set(True); bpy.context.view_layer.objects.active=A
    bpy.ops.export_scene.fbx(filepath=str(D/'Anims'/('Brasa_%s.fbx'%nombre)),use_selection=True,object_types={'ARMATURE'},add_leaf_bones=False,use_armature_deform_only=False,
        bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)
    print('CLIP',nombre,'%.2f s'%(fin/60),'pierna corta %.1f cm'%max(0,falta),flush=True); assert falta<tope,(nombre,falta)
def corre(vel,n,apoyo,pisa,baja,bote,cadera,tronco,talon,vuelo,brazo):
    zancada=carrera.pie(dict(n=n,vel=vel,apoyo=apoyo,pisa=pisa,talon=talon,vuelo=vuelo),R0); vuela=apoyo+(.5-apoyo)/2; z0=R0['foot_l'].translation.z; y0=R0['foot_l'].translation.y
    def f(t):   # el izquierdo pisa en 0 y el derecho en 0.5
        a=cos(TAU*(t-.10)); b=cos(2*TAU*(t-vuela)); peso=cos(TAU*(t-apoyo/2)); k={}
        for L,q in (('I',0),('D',.5)):
            y,z,g=zancada(t+q); k['p'+L]=(17,y+y0,z-z0,g,4)
        kd,ki=a,-a   # la mano va con la pierna contraria
        e=lambda q:max(q,0)
        return pose(sube=-baja+bote*b,cadera=cadera,vira=-7*a,tronco=tronco+1.5*b,giro=17*a,lado=-3*peso,cabeza=-(cadera+tronco)*.75,mira=-9*a,hombro=(2*b,2*b),
                    mD=(58-10*e(kd),2+brazo*kd,116+16*e(kd)),mI=(62-4*e(ki),8+brazo*.7*ki,118+8*e(ki)),cD=(.6,-1,-.3),cI=(.6,-1,-.3),**k)
    return f
FIRME=pose(sube=-7,cadera=3,vira=6,tronco=5,giro=6,cabeza=-7,mira=-10,mD=(58,20,112),mI=(54,30,120),pD=(29,-14,0,0,16),pI=(29,17,0,0,8))
def espera(t):
    a=TAU*t; r=.5-.5*cos(2*a)   # respira hondo: el pecho sube como un fuelle
    m=lambda x,y,e:carrera.R.pulso(t,x,y,e)
    return pose(sube=-3-.8*r,cadera=1,vira=2+1.2*sin(a),tronco=4-3.2*r,lado=1.2*sin(a),cabeza=-3+1.5*r,mira=16*m(.08,.40,.08)-15*m(.54,.90,.08),hombro=(2.6*r,2.6*r),
                mD=(65+1.5*r,14,107+1.6*r),mI=(63+1.5*r,20,110+1.6*r),pD=(30,-6,0,0,16),pI=(30,9,0,0,14))
clip('Reposo',bucle=espera,dur=240)
clip('Trote',bucle=corre(510,34,.27,33,12,2.2,6,8,40,((.16,-46,29,58),(.38,-26,38,62),(.60,16,34,26),(.80,43,21,-4),(.93,44,11,-7)),22),dur=34)
clip('Carrera',bucle=corre(680,30,.23,33,14,3.2,13,13,48,((.14,-50,36,72),(.35,-32,48,84),(.57,16,46,40),(.78,49,30,0),(.92,48,14,-8)),30),dur=30)
# ---- Punos de forja: carga, contacto en el cuadro 14 y 14, y remate de arriba abajo en el 24
A1=pose(FIRME,vira=-20,giro=-34,tronco=2,mira=40,mD=(66,-26,132),cD=(1,-1,-.1),mI=(44,44,136),sube=-10)
G1=pose(FIRME,ade=16,vira=22,giro=38,tronco=12,cabeza=-12,mira=-44,mD=(13,66,152),cD=(1,-.2,-.2),mI=(60,4,124),sube=-12,pD=(27,-24,3,24,18),pI=(29,30,0,0,4))
clip('Golpe',[(0,FIRME,'s'),(7,A1,'d'),(13,G1,'a'),(17,pose(G1,giro=43,ade=18),'d'),(34,FIRME,'s')])
A2=pose(FIRME,vira=20,giro=34,tronco=3,mira=-40,mI=(70,-14,134),cI=(1,-1,0),mD=(42,40,138),sube=-10,pD=(29,-10,0,0,16),pI=(29,14,0,0,8))
G2=pose(FIRME,ade=17,vira=-24,giro=-40,tronco=10,cabeza=-10,mira=48,mI=(8,64,150),cI=(1,-.1,.15),mD=(62,2,122),sube=-12,pD=(28,18,0,0,8),pI=(28,-16,4,24,18))
clip('GolpeIzq',[(0,pose(G1,giro=30,vira=16),'s'),(7,A2,'s'),(13,G2,'a'),(17,pose(G2,giro=-46,ade=19),'d'),(34,FIRME,'s')])
A3=pose(FIRME,sube=1,cadera=-6,tronco=-16,cabeza=10,mD=(24,8,238),mI=(24,8,236),cD=(1,.2,.2),cI=(1,.2,.2),pD=(31,-12,0,0,16),pI=(31,14,0,0,10),hombro=(14,14))
G3=pose(FIRME,sube=-34,ade=20,cadera=22,tronco=40,cabeza=-36,mD=(10,54,112),mI=(12,54,114),cD=(1,0,0),cI=(1,0,0),pD=(31,-20,2,20,20),pI=(31,38,0,0,12))
clip('Remate',[(0,pose(G2,giro=-28,vira=-14),'s'),(14,A3,'s'),(17,A3,'l'),(23,G3,'a'),(33,pose(G3,sube=-36),'d'),(56,FIRME,'s')])
# ---- La puerta delante: el antebrazo izquierdo cruza el pecho y la derecha empuja por dentro
DEF=pose(sube=-17,cadera=7,vira=-16,giro=-14,tronco=8,cabeza=-8,mira=26,mI=(-6,50,146),cI=(1,.3,-.75),mD=(34,30,132),cD=(1,-.6,-.4),pD=(33,-28,0,0,22),pI=(31,26,0,0,6),hombro=(4,6))
def guarda(t): r=.5-.5*cos(TAU*t); return pose(DEF,sube=-17-.9*r,tronco=(8+.9*r))
clip('Guardia',bucle=guarda,dur=90)
clip('Bloqueo',[(0,DEF,'s'),(4,pose(DEF,ade=-13,sube=-23,tronco=0,cabeza=2,mI=(-4,38,144)),'d'),(20,DEF,'s')])
EMB=pose(DEF,cI=(1,.3,-.1),sube=-19,cadera=20,tronco=20,cabeza=-34,giro=-20,mI=(-2,52,140),mD=(60,-18,120))
def embiste(t):
    z=corre(900,24,.19,30,0,0,0,0,50,((.14,-50,34,72),(.35,-34,46,84),(.57,16,44,40),(.78,47,29,0),(.92,43,13,-8)),0)(t); b=cos(2*TAU*(t-.355))
    return pose(EMB,sube=-19+2*b,vira=-16-5*cos(TAU*(t-.1)),pD=z['pD'],pI=z['pI'])
clip('Embestida',bucle=embiste,dur=24)
# ---- Escoria: arranca una brasa del pecho y la lanza; sale en el cuadro 20
T0=pose(FIRME,tronco=10,giro=-10,mira=6,mD=(8,30,140),cD=(1,0,-.2)); T1=pose(FIRME,vira=-22,giro=-40,tronco=-6,cabeza=0,mira=52,mD=(72,-34,176),cD=(1,-.6,.2),mI=(34,56,150),hombro=(8,0),sube=-6)
T2=pose(FIRME,ade=18,vira=24,giro=40,tronco=22,cabeza=-16,mira=-48,mD=(22,62,150),cD=(1,0,.3),mI=(62,-2,122),sube=-14,pD=(28,-26,4,28,18),pI=(29,32,0,0,4))
clip('Escoria',[(0,FIRME,'s'),(7,T0,'d'),(14,T1,'s'),(20,T2,'a'),(26,pose(T2,giro=48,mD=(4,50,126)),'d'),(42,FIRME,'s')])
# ---- Martillazo: cae con el puno por delante (bucle corto) y golpea el suelo
CAE=pose(sube=0,cadera=24,tronco=22,cabeza=-34,giro=-26,mira=26,mD=(48,-20,214),cD=(1,-.3,.4),mI=(40,46,134),cI=(1,0,0),pD=(24,-34,46,56,8),pI=(24,14,42,20,8),hombro=(12,0))
def cae(t): return pose(CAE,mD=(48,-20+1.5*sin(TAU*t),214+1.5*cos(TAU*t)),pD=(24,-34+3*sin(TAU*t),46,56,8))
clip('Martillo',bucle=cae,dur=20)
IMP=pose(sube=-52,ade=8,cadera=24,vira=14,giro=22,tronco=38,cabeza=-34,mira=-18,mD=(6,34,80),cD=(1,-.2,.5),mI=(74,-24,130),cI=(1,-.4,.4),pD=(33,-36,6,44,16),pI=(33,34,0,0,14))
clip('Impacto',[(0,pose(IMP,sube=-40,mD=(20,20,130)),'s'),(3,IMP,'a'),(20,pose(IMP,sube=-54),'d'),(46,FIRME,'s')])
# ---- Plantar la puerta, desafio y herida
PL0=pose(FIRME,tronco=-6,giro=-12,mI=(26,36,206),cI=(1,0,.2),mD=(30,36,200),hombro=(10,10),sube=-3); PL1=pose(FIRME,sube=-36,cadera=18,tronco=30,cabeza=-26,mI=(20,52,108),mD=(24,46,110),pI=(30,28,0,0,8),pD=(31,-20,2,18,16))
clip('Plantar',[(0,FIRME,'s'),(9,PL0,'s'),(16,PL1,'a'),(24,PL1,'l'),(40,FIRME,'s')])
RU0=pose(FIRME,sube=-14,tronco=28,cabeza=8,mD=(20,34,118),mI=(20,34,116),cD=(1,0,0),cI=(1,0,0)); RU1=pose(FIRME,sube=-5,cadera=-5,tronco=-18,cabeza=-8,mira=0,giro=0,vira=0,mD=(96,10,150),mI=(96,10,150),cD=(.2,-1,-.6),cI=(.2,-1,-.6),hombro=(8,8),pD=(35,-4,0,0,20),pI=(35,6,0,0,20))
clip('Desafio',[(0,FIRME,'s'),(12,RU0,'s'),(19,RU1,'a'),(26,pose(RU1,mD=(98,6,146),mI=(98,6,146)),'d'),(44,pose(RU1,tronco=-15),'s'),(62,FIRME,'s')])
clip('Herida',[(0,FIRME,'s'),(4,pose(FIRME,ade=-9,sube=-11,tronco=-9,giro=16,cabeza=10,mD=(68,4,118),mI=(60,20,128)),'d'),(20,FIRME,'s')])
print('ATAQUES_OK')
