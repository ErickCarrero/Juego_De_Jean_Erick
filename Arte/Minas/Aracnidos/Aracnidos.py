"""Blender 5.3 - Arácnidos articulados de la Sima. Centímetros, +X frontal.

Parte SM_M_Nahra y SM_M_NahraPata en piezas móviles sin cambiar su aspecto y modela
el Huso y la Viuda con las mismas herramientas y el mismo atlas (T_Nahra_*).
Cada pieza sale con el origen en su articulación. Los tramos de pata tienen +X a lo largo.
"""
import bpy, numpy as np
from mathutils import Vector as V, Matrix
from math import sin, cos, pi, atan2
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
rng=np.random.default_rng(1722)
mat=bpy.data.materials.new('M_Aracnido')
mat.use_nodes=True
nt=mat.node_tree
im=nt.nodes.new('ShaderNodeTexImage')
im.image=bpy.data.images.load(str(D.parent/'T_Nahra_Color.png'))
nt.links.new(im.outputs[0],nt.nodes.get('Principled BSDF').inputs[0])

fuente=(D.parent/'Nahra.py').read_text(encoding='utf-8')
exec(fuente[fuente.index('verts=[]'):fuente.index('def export(')])
exec(fuente[fuente.index('def thorn('):fuente.index("orb((-16,0,31)")])

# Articulaciones. Las mismas cifras están en AracnidoVeta.cpp.
CADERA=(0,0,0); RODILLA=(22,0,20); TOBILLO=(36,0,9); PUNTA=(48,0,-25.5)
CINTURA=V((3,0,28)); BOCA=V((28,9,21.5))

def exportar(nombre,P,F,UV,quitar=(0,0,0),giro=0.):
    R=Matrix.Rotation(giro,4,'Y')
    m=bpy.data.meshes.new(nombre)
    m.from_pydata([R@(V(p)-V(quitar)) for p in P],[],F)
    m.update()
    m.uv_layers.new().data.foreach_set('uv',UV)
    m.materials.append(mat)
    for p in m.polygons:p.use_smooth=True
    o=bpy.data.objects.new(nombre,m);sc.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=str(D/(nombre+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE')
    print('PIEZA',nombre,len(P),len(F),[round(min(v.co[k] for v in m.vertices),1) for k in range(3)],
          [round(max(v.co[k] for v in m.vertices),1) for k in range(3)])
    assert F,nombre
    o.hide_set(True)
    return o

def partir(P,F,UV,grupo):
    """Reparte islas enteras: grupo(centro, minimo, maximo) devuelve la pieza."""
    par=list(range(len(P)))
    def raiz(a):
        while par[a]!=a:
            par[a]=par[par[a]];a=par[a]
        return a
    for f in F:
        for a in f[1:]:par[raiz(a)]=raiz(f[0])
    islas={}
    for i in range(len(P)):islas.setdefault(raiz(i),[]).append(i)
    destino={}
    for r,g in islas.items():
        q=np.array([P[i] for i in g])
        destino[r]=grupo(V(q.mean(0)),V(q.min(0)),V(q.max(0)))
    piezas={}
    c=0
    for f in F:
        d=piezas.setdefault(destino[raiz(f[0])],({},[],[],[]))
        ids,p2,f2,u2=d
        nuevo=[]
        for a in f:
            if a not in ids:
                ids[a]=len(p2);p2.append(P[a])
            nuevo.append(ids[a])
        f2.append(nuevo);u2.extend(UV[2*c:2*(c+len(f))]);c+=len(f)
    return {k:v[1:] for k,v in piezas.items()}

def leer(nombre):
    antes=set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(D.parent/(nombre+'.fbx')))
    o=[x for x in set(bpy.data.objects)-antes if x.type=='MESH'][0]
    # El archivo guarda metros. El juego usa centímetros.
    P=[(o.matrix_world@v.co) for v in o.data.vertices]
    if max(abs(p.x) for p in P)<5:P=[p*100 for p in P]
    F=[tuple(p.vertices) for p in o.data.polygons]
    UV=np.empty(2*len(o.data.loops),np.float32);o.data.uv_layers[0].data.foreach_get('uv',UV)
    UV=list(UV)
    bpy.data.objects.remove(o)
    return P,F,UV

def cuerpo(casta,P,F,UV):
    def grupo(c,a,b):
        if c.x>29 and c.z<24.6:return 'ColmilloI' if c.y>0 else 'ColmilloD'
        return 'Abdomen' if c.x<4.5 else 'Torax'
    piezas=partir(P,F,UV,grupo)
    for k,(p,f,u) in piezas.items():
        piv={'Torax':(0,0,0),'Abdomen':CINTURA,'ColmilloI':BOCA,'ColmilloD':(BOCA.x,-BOCA.y,BOCA.z)}[k]
        exportar('SM_A_%s_%s'%(casta,k),p,f,u,piv)
    assert len(piezas)==4,piezas.keys()

def pata(casta,P,F,UV):
    puntos=[V(CADERA),V(RODILLA),V(TOBILLO),V(PUNTA)]
    def grupo(c,a,b):
        # La esfera de cada articulación acompaña al tramo que sale de ella.
        for j in (1,2):
            if (c-puntos[j]).length<2.6:return j
        dist=[]
        for j in range(3):
            s=puntos[j+1]-puntos[j]
            t=max(0,min(1,(c-puntos[j]).dot(s)/s.length_squared))
            dist.append((c-puntos[j]-s*t).length)
        return dist.index(min(dist))
    for j,(p,f,u) in partir(P,F,UV,grupo).items():
        s=puntos[j+1]-puntos[j]
        exportar('SM_A_%s_Tramo%d'%(casta,j+1),p,f,u,puntos[j],atan2(s.z,s.x))

def tomar():
    r=(list(verts),list(faces),list(uv))
    verts.clear();faces.clear();uv.clear()
    return r

cuerpo('Nahra',*leer('SM_M_Nahra'))
pata('Nahra',*leer('SM_M_NahraPata'))

def ojos(filas,r0,k=5):
    for s in (-1,1):
        for i in range(filas):
            p=V((31.6-i*2.7,s*(3.4+i*4.7),29.6-i*.7+(i%2)*2.1))
            r=(r0,r0*.74,r0*.56,r0*.43)[i]
            orb(p,r*1.2,r*1.16,r*1.28,3,12)
            orb(p+V((.95,.45*s,.35)),r,r*.93,r*1.05,k,12)

def boca(gancho,k=7):
    for s in (-1,1):
        orb((30,s*8.6,20.4),6.4,4.7,6.2,0,14)
        thorn((33.4,s*9.4,18.4),(41+gancho,s*10.6,9),(34.5+gancho*.4,s*4.2,3.6),3.2,k)
        # Palpos junto a la boca.
        thorn((25,s*13.5,22),(37,s*19,21),(40,s*14.5,11),2.2,0)

# Huso: cazador de galería. Abdomen largo y estriado, placas en teja y espinas hacia atrás.
shell((8,0,29),(-49,0,37),[(0,5),(.06,11.5),(.2,17.4),(.42,19.6),(.63,17),(.82,11),(.95,5.2),(1,.1)],0,26,aspect=.86)
for i in range(6):
    x=-1-i*8
    z=29.8-(x-8)*.14
    r=(18.8,20.4,20.1,17.5,13.3,8.7)[i]
    shell((x,0,z),(x-9.5,0,z+1.7),[(0,r*.8),(.1,r+.55),(.72,r+1.5),(1,r+.7),(1,r-1.4)],0,20,(.42,pi-.42),.87)
    if i<5:
        thorn((x-3,0,z+r*.8),(x-7,0,z+r+7-i),(x-17,0,z+r+8.5-i*1.6),2.7-i*.23)
    for s in (-1,1):
        thorn((x-3,s*r*.78,z+r*.36),(x-8,s*(r+4),z+r*.58),(x-15,s*(r+4.5),z+r*.7),1.9-i*.17)
        orb((x-4,s*(r*.93),z-3),2.4-i*.2,1.1,1.6,5,10)
for s in (-1,1):
    thorn((-46,s*2,37),(-54,s*4,38),(-60,s*3,45),2)
    silk((-10,s*17,38),(-27,s*15,44),.2)
shell((-6,0,25),(33,0,25.5),[(0,.1),(.05,9),(.22,16.4),(.5,18),(.78,14),(.94,8.4),(1,.1)],3,26,aspect=.72)
shell((-3,0,26.4),(27,0,27),[(0,12),(.12,17.6),(.52,18.9),(.88,13.7),(1,11.6),(1,9)],0,22,(.26,pi-.26),.77)
for s in (-1,1):
    thorn((22,s*8,36),(29,s*12,42),(20,s*20,45),2.5)
    thorn((10,s*14,34),(9,s*22,41),(-2,s*25,44),2.6)
ojos(4,2.75)
boca(5)
cuerpo('Huso',*tomar())

# Viuda: abdomen globoso en alto, sacos de veneno y placas oxidadas.
orb((-20,0,40),29,27,27.5,0,34)
shell((9,0,28),(-6,0,33),[(0,7),(.4,9.4),(1,13)],3,18)
for i in range(4):
    a=1.02-.4*i
    c=V((-20-25*sin(a)*.0,0,40))
    x=-20+27.5*sin(a)-2
    r=max(6,27.2*cos(a))
    shell((x+4,0,40),(x-6,0,40),[(0,r*.94),(.12,r+1.1),(.8,r+2.2),(1,r+1),(1,r-1.5)],0,22,(.62,pi-.62),1.02)
for s in (-1,1):
    # Racimos que delatan el veneno desde lejos.
    for x,y,z,r in [(-6,23.5,42,5.6),(-15,26.4,37,6.8),(-26,25.8,38.5,6.2),(-34,21.5,43,4.8),(-20,24,48.5,4.1),(-10,20.6,51,3.3)]:
        orb((x,s*y,z),r,r*.72,r*1.03,4,16)
        orb((x,s*(y-1.7),z),r*1.28,r*.75,r*1.3,3,16)
    for i in range(4):
        x=-7-i*9.5
        thorn((x,s*8,64-abs(i-1.2)*3),(x-3,s*13,75-i*2),(x-12,s*14.5,79-i*4),3-.3*i,7)
    thorn((-45,s*4,34),(-54,s*6,31),(-58,s*4,24),2.6)
    for j in range(4):
        silk((-12+j*1.3,s*21,56),(-26+j*1.1,-s*9,66),.21)
shell((-5,0,25),(34,0,25),[(0,.1),(.06,10.5),(.24,18),(.5,19.6),(.76,16),(.93,9.6),(1,.1)],3,26,aspect=.74)
shell((-2,0,26),(27,0,26.6),[(0,13),(.12,19),(.5,20.6),(.86,15.6),(1,13),(1,10)],0,22,(.22,pi-.22),.78)
for s in (-1,1):
    thorn((24,s*7,35),(31,s*13,41),(18,s*22,42),2.9)
    for j in range(3):orb((17-j*5,s*(9+j*2),40.4-j*.8),1.7,1.4,1.2,4,10)
ojos(3,3.1,4)
boca(2,4)
cuerpo('Viuda',*tomar())

# Pata común de las castas menores, con los mismos apoyos que la de Nahra.
for a,b,r,s in [(CADERA,RODILLA,3.7,2.6),(RODILLA,TOBILLO,3,2.2),(TOBILLO,PUNTA,2.35,.34)]:
    a=V(a);b=V(b);d=b-a
    shell(a,b,[(0,r*.62),(.1,r),(.3,r*1.12),(.68,s*1.18),(.93,s),(1,s*.7)],0,10)
    for j in range(4):
        t=.2+.17*j
        p=a+d*t
        l=r*(1-t)+s*t
        v=V((.3,(-1)**j,.55)).normalized()
        thorn(p+v*l*.5,p+v*(l+1.6),p+v*(l+2.4)+d*.13,.4)
    thorn(a+d*.34+V((0,0,r*.6)),a+d*.45+V((1,0,r+3)),a+d*.6+V((2.5,0,r+4.4)),1.25)
orb(RODILLA,3.4,3.1,3,3,12)
orb(TOBILLO,2.7,2.5,2.6,3,12)
pata('Menor',*tomar())
for f in D.glob('*.fbx'):assert f.stat().st_size>5000,f

# Lámina de conjunto en reposo.
def montar(casta,tramo,x0,esc,yaw=0):
    base=Matrix.Translation((x0,0,0))@Matrix.Rotation(yaw,4,'Z')@Matrix.Scale(esc,4)
    def poner(n,m):
        o=bpy.data.objects[n].copy();o.hide_set(False) if False else None
        sc.collection.objects.link(o);o.matrix_world=base@m
    for k,p in [('Torax',(0,0,0)),('Abdomen',CINTURA),('ColmilloI',BOCA),('ColmilloD',(BOCA.x,-BOCA.y,BOCA.z))]:
        poner('SM_A_%s_%s'%(casta,k),Matrix.Translation(p))
    pts=[V(CADERA),V(RODILLA),V(TOBILLO),V(PUNTA)]
    for i in range(8):
        s=1 if i<4 else -1
        h=Matrix.Translation((18-11*(i%4),s*13,27))@Matrix.Rotation(s*(39+34*(i%4))*pi/180,4,'Z')
        for j in range(3):
            d=pts[j+1]-pts[j]
            poner('SM_A_%s_Tramo%d'%(tramo,j+1),h@Matrix.Translation(pts[j])@Matrix.Rotation(-atan2(d.z,d.x),4,'Y'))
montar('Nahra','Nahra',0,1.5,-.5);montar('Huso','Menor',-165,1,-.5);montar('Viuda','Menor',165,1,-.5)
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Aracnidos.blend'),compress=True)
for loc,c,e,size in [((180,-160,230),(1,.87,.73),2.6e6,120),((-200,120,190),(.45,.73,1),3e6,90),((-40,-220,60),(.6,.7,1),1e6,120)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object;l.data.energy=e;l.data.size=size;l.data.color=c
    l.rotation_euler=(V((0,0,30))-l.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(150,-370,190))
cam=sc.camera=bpy.context.object;cam.data.lens=36;cam.data.clip_end=5000
cam.rotation_euler=(V((0,0,28))-cam.location).to_track_quat('-Z','Y').to_euler()
sc.world=bpy.data.worlds.new('Estudio');sc.world.color=(.05,.06,.08)
sc.render.engine='CYCLES';sc.cycles.samples=16
sc.render.resolution_x=1600;sc.render.resolution_y=760
sc.render.filepath=str(D/'Aracnidos.png')
bpy.ops.render.render(write_still=True)
print('ARACNIDOS_OK')
