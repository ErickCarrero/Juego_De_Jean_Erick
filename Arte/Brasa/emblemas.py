"""Emblemas del HUD y mallas de efecto de Brasa.

    python Arte/Brasa/emblemas.py

Escribe T_Hab_B_*.png (128) y SM_BrasaRoca, SM_BrasaAro (radio 50), SM_BrasaLlama (1 m) y SM_BrasaGrietas (radio 50).
En los efectos el rojo de vertice es el calor: 1 casi blanco, 0 rojo oscuro. El retrato sale de los renders del modelo.
"""
import math, random
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector as V, noise
AQUI=Path(__file__).resolve().parent; tau=math.tau; sin,cos=math.sin,math.cos
s=(AQUI.parent/'Vado'/'insignias.py').read_text(encoding='utf-8').split('\ndef dibuja()')[0]
for a,b in (("Path(__file__).resolve().parent","Path(%r)"%str(AQUI)),("('0b1c24', '7a3413', 'e08a3c', '118f86', '5cf2dc', 'fff1cf')","('1b1016', '5c4048', 'f0851e', 'c23a12', 'ffd24a', 'fff3dc')"),('[.02, .17, .18]','[.34, .10, .02]')):
    assert a in s,a; s=s.replace(a,b)
exec(compile(s,'insignias','exec'))   # Hoja y colores: TINTA OXIDO COBRE AGUA(rojo) CLARA(amarillo) CREMA(blanco)
ROJO,ORO=AGUA,CLARA
def llama(h,x,y,t,c=(ROJO,COBRE,ORO)):
    for k,(q,col) in enumerate(zip((1,.72,.42),c)):
        w=t*q; p=[(x+w*a,y+t*.06*k-w*b) for a,b in ((0,-.05),(.34,.0),(.44,.28),(.34,.52),(.40,.78),(.14,.60),(.02,1.12),(-.16,.66),(-.36,.86),(-.34,.5),(-.46,.26),(-.34,.0))]
        h.poli(p,col,2.4 if k==0 else 0)
def puerta(h,x,y,r,ancho=1.):
    q=np.hypot((X-x)/ancho,Y-y); a=np.arctan2(Y-y,(X-x)/ancho)
    h.pon((q-r-2.6)*ancho,TINTA); h.pon((q-r)*ancho,OXIDO); h.pon((q-r*.88)*ancho,CREMA); h.pon(np.maximum(np.abs(((a/tau*8)%1)-.5)*r*.7-r*.075,np.maximum(q-r*.88,r*.36-q))*ancho,TINTA)
    h.pon((q-r*.36)*ancho,TINTA); h.pon((q-r*.29)*ancho,COBRE); h.pon((q-r*.12)*ancho,ORO)
def guante(h,x,y,giro,t=1.):
    g=lambda p:[(x+t*(a*cos(giro)-b*sin(giro)),y+t*(a*sin(giro)+b*cos(giro))) for a,b in p]
    h.poli(g([(-38,-13),(-12,-15),(-12,15),(-38,13)]),CREMA,2.8)
    for q in (-31,-23): h.linea(g([(q,-13),(q,13)]),3*t,TINTA)
    h.poli(g([(-13,-17),(-5,-17),(-5,17),(-13,17)]),COBRE,2.4); h.poli(g([(-5,-16),(14,-17),(20,-10),(20,11),(13,17),(-5,16)]),OXIDO,2.8)
    for b in (-8,0,8): h.linea(g([(3,b),(20,b)]),2*t,TINTA)
    for b in (-12,-4,4,12): h.pon(np.hypot(X-g([(19,b)])[0][0],Y-g([(19,b)])[0][1])-2.6*t,ORO)
def emblemas():
    h=Hoja(); h.chispa(74,48,25,9); guante(h,45,50,0,1.12); h.guarda('B_Punos')
    h=Hoja()
    for i,(a,b) in enumerate(((4,86),(16,93),(3,68))): h.linea([(a,b),(a+26,b-20)],8,TINTA); h.linea([(a,b),(a+26,b-20)],4.6,(COBRE,ROJO,ORO)[i])
    h.poli([(60+27*cos(i*tau/9+.2)*(1+.16*(-1)**i),40+27*sin(i*tau/9+.2)*(1+.16*(-1)**i)) for i in range(9)],OXIDO,3.2); h.linea([(44,30),(56,40),(52,54)],4,ORO); h.linea([(56,40),(74,36),(80,46)],4,ORO); h.linea([(74,36),(70,22)],3.4,COBRE); h.guarda('B_Escoria')
    h=Hoja(); puerta(h,50,50,38); h.guarda('B_Puerta')
    h=Hoja()
    for y,x in ((26,4),(50,0),(74,4)): h.linea([(x,y),(x+24,y)],9,TINTA); h.linea([(x,y),(x+24,y)],5,COBRE)
    puerta(h,60,50,36,.5); h.poli([(82,34),(98,50),(82,66)],ORO,2.6); h.guarda('B_Embestida')
    h=Hoja(); puerta(h,50,44,33); h.poli([(6,82),(94,82),(86,95),(14,95)],OXIDO,2.6)
    for x in (24,50,76): h.linea([(x,82),(x+5,92)],2.6,ORO)
    h.guarda('B_Plantar')
    h=Hoja()
    for r,c in ((42,ROJO),(33,COBRE)): h.pon(np.abs(np.hypot(X-50,Y-50)-r)-4,TINTA); h.pon(np.abs(np.hypot(X-50,Y-50)-r)-2.4,c)
    h.poli([(30,40),(36,26),(64,26),(70,40),(66,68),(50,78),(34,68)],CREMA,3); h.poli([(35,43),(65,43),(62,52),(38,52)],TINTA); h.pon(np.hypot(X-43,Y-47)-2.6,ORO); h.pon(np.hypot(X-57,Y-47)-2.6,ORO)
    h.poli([(50,57),(66,60),(74,54),(68,67),(50,63),(32,67),(26,54),(34,60)],COBRE,1.8); h.guarda('B_Desafio')
    h=Hoja(); h.chispa(50,86,24,10); llama(h,26,50,34); guante(h,52,48,math.pi/2,1.05); h.guarda('B_Martillo')
    h=Hoja(); llama(h,50,86,72); h.guarda('B_Calor')
def malla(nombre,vs,fs,rojo,suave=True):
    me=bpy.data.meshes.new(nombre); me.from_pydata([tuple(v) for v in vs],[],fs); me.polygons.foreach_set('use_smooth',[suave]*len(fs))
    c=me.color_attributes.new('AO','FLOAT_COLOR','POINT')
    for d,q in zip(c.data,rojo): d.color=(q,0,0,1)
    me.color_attributes.active_color=c; me.uv_layers.new(name='UVMap'); m=bpy.data.materials.get('Efecto') or bpy.data.materials.new('Efecto'); me.materials.append(m)
    o=bpy.data.objects.new(nombre,me); bpy.context.scene.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=str(AQUI/(nombre+'.fbx')),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',use_mesh_modifiers=False,bake_anim=False,colors_type='LINEAR',prioritize_active_color=True)
    print(nombre,len(fs),[round(x,1) for x in o.dimensions],flush=True)
def lengua(vs,fs,col,p,h,w,ph,lean=V((0,0,0)),n=9,k=8):
    b=len(vs)
    for i in range(n+1):
        t=i/n; r=w*max(.02,(math.sin(math.pi*min(1,t*.86+.14))**.8)*(1-t**2.2)); c=p+lean*t*t*h+V((w*.4*sin(5*t+ph)*t,w*.4*cos(4.2*t+ph)*t,h*t))
        for j in range(k): vs.append(c+V((r*cos(j*tau/k),r*sin(j*tau/k),0))); col.append(max(0,1-t*1.15))
    for i in range(n):
        for j in range(k): q=(j+1)%k; fs.append((b+i*k+j,b+i*k+q,b+(i+1)*k+q,b+(i+1)*k+j))
def efectos():
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.unit_settings.scale_length=.01
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4,radius=1); o=bpy.context.object; vs=[];col=[]
    for v in o.data.vertices:
        n=v.co.normalized(); d=noise.noise(n*1.7+V((3,1,7))); g=abs(noise.noise(n*2.6+V((9,2,4)))); vs.append(n*(17+6*d-(3.2 if g<.055 else 0))); col.append(max(0,1-g/.13))
    fs=[tuple(p.vertices) for p in o.data.polygons]; bpy.data.objects.remove(o); malla('SM_BrasaRoca',vs,fs,col,False)
    r=random.Random(5); vs,fs,col=[],[],[]
    for i in range(26):
        a=i*tau/26; d=V((cos(a),sin(a),0)); lengua(vs,fs,col,d*47,r.uniform(9,19),r.uniform(5.5,7.5),r.uniform(0,6),d*.7,6,6)
    n=48; b=len(vs)
    for i in range(n):
        a=i*tau/n; d=V((cos(a),sin(a),0))
        for q,z,c in ((38,.4,.0),(47,3.,.85),(51,.4,1.)): vs.append(d*q+V((0,0,z))); col.append(c)
    for i in range(n):
        j=(i+1)%n
        for q in (0,1): fs.append((b+i*3+q,b+i*3+q+1,b+j*3+q+1,b+j*3+q))
    malla('SM_BrasaAro',vs,fs,col)
    vs,fs,col=[],[],[]; lengua(vs,fs,col,V((0,0,-4)),104,17,1.,V((0,0,0)),12,12)
    for a,h,w in ((.5,66,11),(2.7,74,12),(4.6,58,10)): lengua(vs,fs,col,V((13*cos(a),13*sin(a),-4)),h,w,a*2,V((.25*cos(a),.25*sin(a),0)),9,10)
    malla('SM_BrasaLlama',vs,fs,col)
    r=random.Random(11); vs,fs,col=[],[],[]
    def grieta(p,a,l,w,prof=0):
        n=max(2,int(l/6)); pts=[p]
        for i in range(n): a+=r.uniform(-.45,.45); p=p+V((cos(a),sin(a),0))*l/n; pts.append(p)
        b=len(vs)
        for i,q in enumerate(pts):
            t=i/n; t_=(pts[min(i+1,n)]-pts[max(i-1,0)]).normalized(); z=V((-t_.y,t_.x,0)); e=w*(1-t)**.8+.05
            for k,c in ((-1,.25),(0,1.-.6*t),(1,.25)): vs.append(q+z*e*k+V((0,0,.35 if k==0 else .15))); col.append(c)
        for i in range(n):
            for k in (0,1): fs.append((b+i*3+k,b+i*3+3+k,b+i*3+4+k,b+i*3+1+k))
        if prof<2:
            for i in range(1,n): 
                if r.random()<.5: grieta(pts[i],a+r.choice((-1,1))*r.uniform(.5,1.),l*(1-i/n)*.55,w*.55,prof+1)
    for i in range(9): grieta(V((0,0,0)),i*tau/9+r.uniform(-.2,.2),r.uniform(36,50),2.6)
    malla('SM_BrasaGrietas',vs,fs,col,False)
emblemas(); efectos(); print('EMBLEMAS_OK')
