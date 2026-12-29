"""Animaciones de Brasa en el aire (las demas, en ataques.py): el salto que flota (un solo salto, sostenido).

    python Arte/Brasa/anim.py            (despues de brasa.py)

Cada pose son giros por hueso en ejes del personaje (mira a -Y, su derecha es -X): X+ inclina hacia delante el tronco y
lleva hacia atras lo que cuelga. Deja Anims/Brasa_*.fbx a 30 cuadros por segundo, en el sitio: la altura la pone el juego.
"""
import bpy, math
from pathlib import Path
from mathutils import Euler, Matrix, Vector
D=Path(__file__).resolve().parent; (D/'Anims').mkdir(exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(D/'Brasa.blend')); sc=bpy.context.scene; sc.render.fps=30
A=bpy.data.objects['Armature']
for o in list(sc.objects):
    if o!=A: bpy.data.objects.remove(o,do_unlink=True)
# Unreal estira la cadera del clip con las medidas de la malla (AnimationScaled, SK_Mannequin a 95,9 cm): aqui va encogida.
CADERA=95.9/107
H=A.data.bones; R={b.name:b.matrix_local.copy() for b in H}
def pose(tronco=0,cabeza=0,cadera=0,der=(0,0),izq=(0,0),codo=(0,0),musloD=(0,0),musloI=(0,0),rodD=0,rodI=0,pieD=0,pieI=0,sube=0,suelo=0.):
    """der/izq: brazo (adelante-atras, afuera). suelo=1 mantiene los pies en el piso."""
    g={'pelvis':(cadera,0,0),'head':(cabeza,0,0),'upperarm_r':(der[0],der[1],0),'upperarm_l':(izq[0],-izq[1],0),'lowerarm_r':(codo[0],0,0),'lowerarm_l':(codo[1],0,0),
       'thigh_r':(musloD[0],musloD[1],0),'thigh_l':(musloI[0],-musloI[1],0),'calf_r':(rodD,0,0),'calf_l':(rodI,0,0),'foot_r':(pieD,0,0),'foot_l':(pieI,0,0)}
    for n in ('spine_01','spine_02','spine_03','spine_04'): g[n]=(tronco/4,0,0)
    return {**{(n,i):v for n,q in g.items() for i,v in enumerate(q)},('sube',0):sube,('suelo',0):suelo}
def mezcla(a,b,t): t=t*t*(3-2*t); return {k:a[k]*(1-t)+b[k]*t for k in a}
QUIETO=pose(tronco=2,der=(2,-9),izq=(2,-9),codo=(-12,-12),suelo=1)
AGACHA=pose(tronco=20,cabeza=-16,cadera=8,der=(32,4),izq=(26,4),codo=(-24,-24),musloD=(-52,7),musloI=(-52,7),rodD=84,rodI=84,pieD=-40,pieI=-40,suelo=1)
EMPUJA=pose(tronco=-6,cabeza=6,der=(14,-6),izq=(10,-6),codo=(-14,-14),musloD=(6,3),musloI=(2,3),rodD=8,rodI=12,pieD=30,pieI=26)
FLOTA=pose(tronco=4,cabeza=-6,cadera=4,der=(8,15),izq=(2,13),codo=(-34,-38),musloD=(-30,6),musloI=(-6,5),rodD=46,rodI=30,pieD=6,pieI=2)
CAE=pose(tronco=9,cabeza=6,cadera=2,der=(-4,30),izq=(-8,25),codo=(-28,-30),musloD=(-34,7),musloI=(-18,7),rodD=44,rodI=40,pieD=4,pieI=8)
HUNDE=pose(tronco=34,cabeza=-22,cadera=12,der=(4,16),izq=(-6,16),codo=(-34,-34),musloD=(-70,10),musloI=(-66,10),rodD=106,rodI=102,pieD=-48,pieI=-48,suelo=1)
def pon(p,f):
    q={}
    def gl(n):
        if n not in q:
            pa=H[n].parent; e=Euler([math.radians(p.get((n,i),0)) for i in range(3)]).to_matrix().to_4x4()
            q[n]=(gl(pa.name) if pa else Matrix.Identity(4))@e
        return q[n]
    pos={}
    def ps(n):
        if n not in pos:
            pa=H[n].parent; pos[n]=ps(pa.name)+(gl(pa.name).to_3x3()@(R[n].translation-R[pa.name].translation)) if pa else R[n].translation.copy()
        return pos[n]
    baja=Vector((0,0,p[('sube',0)]))
    if p[('suelo',0)]>0:   # la cadera baja lo justo para que los tobillos sigan donde estaban
        d=sum(((R[n].translation-ps(n)) for n in ('foot_l','foot_r')),Vector())/2; d.x=0; baja+=d*p[('suelo',0)]
    for b in A.pose.bones:
        n=b.name; b.rotation_mode='QUATERNION'; pa=H[n].parent
        L=(gl(pa.name).to_3x3()@R[pa.name].to_3x3()).inverted()@(gl(n).to_3x3()@R[n].to_3x3()) if pa else R[n].to_3x3()
        l0=(R[pa.name].to_3x3().inverted()@R[n].to_3x3()) if pa else R[n].to_3x3()
        b.rotation_quaternion=(l0.inverted()@L).to_quaternion(); b.location=(0,0,0)
        if n=='pelvis': b.location=R[n].to_3x3().inverted()@((R[n].translation+baja)*CADERA-R[n].translation); b.keyframe_insert('location',frame=f)
        b.keyframe_insert('rotation_quaternion',frame=f)
    bpy.context.view_layer.update()
def clip(nombre,claves=None,bucle=None,dur=0):
    A.animation_data_clear(); fin=claves[-1][0] if claves else dur
    for f in range(fin+1):
        if claves:
            i=max(k for k in range(len(claves)-1) if claves[k][0]<=f); (a,p),(b,q)=claves[i],claves[i+1]; w=mezcla(p,q,(f-a)/(b-a))
        else: w=bucle(f/dur*math.tau)
        pon(w,f)
    sc.frame_start=0; sc.frame_end=fin; bpy.ops.object.select_all(action='DESELECT'); A.select_set(True); bpy.context.view_layer.objects.active=A
    bpy.ops.export_scene.fbx(filepath=str(D/'Anims'/('Brasa_%s.fbx'%nombre)),use_selection=True,object_types={'ARMATURE'},add_leaf_bones=False,use_armature_deform_only=False,
        bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)
    print('CLIP',nombre,fin+1,'cuadros',flush=True)
def onda(base,**k):
    """k: hueso_eje=(amplitud, fase); una vuelta exacta para que el bucle no salte."""
    def f(a):
        p=dict(base)
        for n,(m,s,v) in k.items(): h,i=n.rsplit('_',1); p[(h,int(i))]+=m*math.sin(v*a+s)
        return p
    return f
clip('SaltoInicio',[(0,QUIETO),(3,AGACHA),(7,EMPUJA),(16,FLOTA)])
clip('Flotar',bucle=onda(FLOTA,sube_0=(1.6,0,1),upperarm_r_1=(3,.6,1),upperarm_l_1=(-3,1.1,1),thigh_r_0=(4,1.2,1),thigh_l_0=(4,2.6,1),calf_r_0=(5,.4,1),calf_l_0=(5,2.,1),spine_02_0=(1.4,.3,1),lowerarm_r_0=(4,1.6,1),lowerarm_l_0=(3,2.2,1)),dur=40)
clip('Caer',bucle=onda(CAE,upperarm_r_1=(3,0,2),upperarm_l_1=(-3,.5,2),thigh_r_0=(3,.8,1),thigh_l_0=(3,2.,1)),dur=30)
clip('Aterrizar',[(0,CAE),(3,HUNDE),(8,HUNDE),(22,QUIETO)])
print('ANIM_OK')
