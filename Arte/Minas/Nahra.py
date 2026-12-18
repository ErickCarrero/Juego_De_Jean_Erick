"""Blender 5.3 - Nahra. Centímetros, +X frontal, pivotes de AAracnidoVeta."""
import bpy, numpy as np
from mathutils import Vector as V
from math import sin, cos, pi, radians
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01

# Atlas por familias de superficie, con margen para mipmaps.
# El eje U recorre el perímetro y V sigue el perfil de cada placa.
rng=np.random.default_rng(709)
def atlas():
    w,h=2048,256
    y,x=np.mgrid[0:h,0:w]
    def ruido(nx,ny):
        grid=rng.standard_normal((ny+1,nx+1))
        grid[:,-1]=grid[:,0]
        a,b=x*nx/w,y*ny/h
        i,j=a.astype(int),b.astype(int)
        a-=i;b-=j
        return ((1-a)*grid[j,i]+a*grid[j,i+1])*(1-b)+((1-a)*grid[j+1,i]+a*grid[j+1,i+1])*b
    def clip(a):return np.clip(a,0,1)
    albedo=[]; masks=[]
    # Quitina, seda vieja, pintura minera, piel, veneno, ojos, hierro y espinas
    for k,(rgb,rough,metal,emit) in enumerate([
        ((78,48,48),.73,.0,0),((180,160,125),.79,0,0),
        ((173,81,30),.59,.53,0),((31,21,29),.7,0,0),
        ((146,216,38),.22,0,.17),((240,57,6),.16,0,.205),
        ((85,86,84),.46,.73,0),((123,73,51),.63,.02,0)]):
        dirt=ruido(21,6)*.55+ruido(89,23)*.35+ruido(310,75)*.19
        grain=ruido(68,220)*.36+rng.standard_normal(x.shape)*.27
        dist=np.minimum(y,h-1-y)/h
        wear=clip((.115-dist+.03*dirt+.012*grain)*31)
        cuts=np.zeros_like(dist)
        for _ in range(190):
            i,j=rng.integers(w),rng.integers(h)
            dx=np.arange(min(w-i,rng.integers(4,65)))
            dy=(j+dx*rng.uniform(-.8,.8)).astype(int)
            ok=(dy>=0)&(dy<h)
            cuts[dy[ok],i+dx[ok]]=rng.uniform(.11,.52)
        if k in (2,6):
            wear=clip(wear+cuts+.68*clip(dirt-1))*.88
        else:
            wear=np.zeros_like(dist)
            # Manchas y estrías longitudinales de la cutícula, sin cantos metálicos.
            dirt+=ruido(83,5)*.41+ruido(32,10)*.52
            if k==4:dirt-=clip(1-abs(ruido(26,7))*9)*2.7
            if k==7:dirt+=3*(y/h-.5)
            if k==0:dirt+=.46*np.sin(33*y/h+np.sin(38*x/w)+ruido(30,13))
        stain=clip(-dirt-.24)*(1 if not emit else 0)
        tint=np.array(rgb)[None,None,:]*(1+.21*dirt+.095*grain-.22*stain)[:,:,None]
        albedo.append(clip((tint*(1-wear[:,:,None])+wear[:,:,None]*[191,180,163])/255))
        masks.append(np.stack([clip(rough+.065*dirt+.05*grain+.16*stain-.09*wear),
                               clip(metal-.23*stain+.1*wear),np.full_like(dist,emit)],axis=-1))
    for suffix,data in [('Color',albedo),('RME',masks)]:
        im=bpy.data.images.new('T_Nahra_'+suffix,w,h*8,alpha=False)
        im.colorspace_settings.name='Non-Color'
        pixels=np.ones((h*8,w,4),np.float32)
        pixels[:,:,:3]=np.concatenate(data)
        im.pixels.foreach_set(pixels.ravel())
        im.filepath_raw=str(D/(im.name+'.png'))
        im.file_format='PNG'
        im.save()
        if suffix=='Color':im.colorspace_settings.name='sRGB'
        im.reload()
        im.pack()
atlas()
mat=bpy.data.materials.new('M_Nahra')
mat.use_nodes=True
nt=mat.node_tree
bs=nt.nodes.get('Principled BSDF')
def sampler(s,y):
    n=nt.nodes.new('ShaderNodeTexImage');n.image=bpy.data.images['T_Nahra_'+s]
    n.location=(-790,y)
    return n.outputs[0]
color=sampler('Color',440)
split=nt.nodes.new('ShaderNodeSeparateColor');split.location=(-425,20)
nt.links.new(sampler('RME',0),split.inputs[0])
nt.links.new(color,bs.inputs['Base Color'])
nt.links.new(color,bs.inputs['Emission Color'])
for i,key in enumerate(['Roughness','Metallic']):nt.links.new(split.outputs[i],bs.inputs[key])
mul=nt.nodes.new('ShaderNodeMath');mul.operation='MULTIPLY';mul.location=(-250,-330)
mul.inputs[1].default_value=7
nt.links.new(split.outputs[2],mul.inputs[0]);nt.links.new(mul.outputs[0],bs.inputs['Emission Strength'])

verts=[];faces=[];uv=[]
def shell(a,b,profile,k,n=20,arc=(-pi,pi),aspect=1):
    d=V(b)-V(a)
    axis=d.normalized()
    side=V((0,0,1)).cross(axis)
    if side.length<.01:side=V((0,1,0))
    side.normalize()
    up=axis.cross(side)
    start=len(verts)
    for j,(t,r) in enumerate(profile):
        for i in range(n+1):
            theta=arc[0]+(arc[1]-arc[0])*i/n
            verts.append(V(a)+d*t+max(r,.008)*(side*cos(theta)+up*sin(theta)*aspect))
            if not i or not j:continue
            p=start+j*(n+1)+i
            faces.append((p-n-2,p-n-1,p,p-1))
            for u,v in [(i-1,j-1),(i,j-1),(i,j),(i-1,j)]:
                uv.extend((u/n,(k+.075+.85*v/(len(profile)-1))/8))
def plate(a,b,r,s,k,n=12,aspect=1):
    shell(a,b,[(0,0),(0,r*.89),(.09,r),(.9,s),(1,s*.85),(1,0)],k,n,aspect=aspect)
def orb(c,l,r,h,k,n=24):
    shell(V(c)-V((l,0,0)),V(c)+V((l,0,0)),
          [((1-cos(pi*i/12))/2,r*sin(pi*i/12)) for i in range(13)],k,n,aspect=h/r)
def export(name):
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
    m.uv_layers.new().data.foreach_set('uv',uv)
    m.materials.append(mat)
    for p in m.polygons:p.use_smooth=True
    o=bpy.data.objects.new(name,m);sc.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE')
    verts.clear();faces.clear();uv.clear()
    return o
# Volúmenes y seis ojos de la casta Viuda de Sima.py.
def thorn(a,b,c,r,k=7):
    # Púa curvada, perfil continuo en la base, afinado en la punta.
    a,b,c=V(a),V(b),V(c)
    axis=(c-a).normalized()
    side=axis.orthogonal().normalized()
    up=axis.cross(side)
    start=len(verts)
    for j in range(7):
        t=j/6
        p=(1-t)**2*a+2*(1-t)*t*b+t*t*c
        for i in range(7):
            angle=2*pi*i/6
            verts.append(p+(side*cos(angle)+up*sin(angle))*r*(1-.995*t)**1.3)
            if not i or not j:continue
            q=start+j*7+i
            faces.append((q-8,q-7,q,q-1))
            for u,v in [(i-1,j-1),(i,j-1),(i,j),(i-1,j)]:
                uv.extend((u/6,(k+.08+.84*v/6)/8))

def silk(a,b,w=.16):
    shell(a,b,[(0,w),(.53,w*.78),(1,w)],1,5)
orb((-16,0,31),32,25,24,0,36)
orb((12,0,23),20,20,15,3,32)
orb((16,0,28),18,19.7,13,0,32)
for s in (-1,1):
    # Saco de veneno y racimo de glándulas bajo el costado.
    for j in range(3):
        orb((21-j*4,s*(8+j*2),39-j*.65),1.8,1.45,1.22,7,10)
    orb((-19,s*20,26),14,6,10,3)
    for i in range(5):
        x=-30+i*5.5
        orb((x,s*(23.6-abs(i-2)),25+sin(i)*1.7),3.7,3.6,5.2-abs(i-2),4,14)
        thorn((x,s*21,36),(x-1,s*30,31),(x-3,s*26,21),2.6,0)
    for i in range(4):
        x=-33+10*i
        z=49-abs(i-1.6)*3
        h=(16,22,19,14)[i]
        thorn((x,s*10,z-4),(x-2,s*16,z+h*.72),(x-13,s*19,z+h),6.1)
    for i in range(3):
        x=5+i*6
        thorn((x,s*13,32),(x-4,s*20,45),(x-11,s*26,47-i*2),4.5)
    # Ocelos hundidos bajo cejas de quitina.
    for i in range(3):
        p=V((32.5-i*2.65,s*(4.1+i*5.4),31-i*.8))
        r=3.25-i*.57
        orb(p,r*1.22,r*1.17,r*1.36,3,18)
        orb(p+V((1.1,.55*s,.45)),r,r*.93,r*1.09,5,18)
        orb(p+V((r+.96,.62*s,.5)),.38,.55,r*.84,3,10)
    thorn((27,s*5,34),(30,s*12,43),(13,s*25,41),3.1,0)
    # Quelíceros, colmillos ganchudos y gotas.
    orb((34,s*11,21.5),3.86,3.71,2.24,4,18)
    orb((30,s*9,20),7,6,8,0,18)
    thorn((33,s*10,19),(49,s*13,10),(36,s*4,5),4.8)
    orb((37.1,s*4.5,5.45),1,.9,1.4,4,12)
    if s<0:thorn((37.1,s*4.5,5),(36.7,s*4.4,3),(36.7,s*4.4,2),.55,4)
    thorn((25,s*14,23),(36,s*23,19),(39,s*17,13),3.1)
    for i in range(16):
        p=V((rng.uniform(17,28),s*rng.uniform(10,15),rng.uniform(19,31)))
        thorn(p,p+V((5,s*5,0)),p+V((8,s*7,-2)),.38,7)

# Retales del puesto de rescate. Placas abolladas, galones y un cartucho
# atados con seda al lomo, sin duplicar el equipo a ambos lados.
def scrap(a,b,r,arc,k):
    start=len(verts)
    shell(a,b,[(0,r-1.8),(.03,r),(.09,r+.5),(.91,r+.2),(.98,r),(1,r-1.9)],k,14,arc)
    for i in range(start,len(verts)):
        v=verts[i]
        v.x+=rng.uniform(-.6,.6)
        v.z+=rng.uniform(-.33,.33)
# Coraza rescatada sobre la parte alta, parcialmente cubierta de hilos.
scrap((-24,0,30),(-6,0,30),26.1,(1.03,2.04),6)
scrap((-22,0,30),(-8,0,30),26.9,(1.22,1.92),2)
for x in (-21,-10):
    for y in (-6,6):
        orb((x,y,56.6),.95,.95,.83,6,10)
for j in range(6):
    silk((-22+j*.72,-11,54.5),(-10+j*.42,9,56.7),.18)
    silk((-23+j*.46,10,55),(-19+j*.38,-10,56),.13)
scrap((-27,0,30),(-9,0,32),26.1,(1.96,3.23),6)
scrap((-25,0,30),(-11,0,32),27,(2.13,3.04),2)
scrap((-7,0,28),(6,0,28),23,(.14,1.02),6)
scrap((6,0,24),(20,0,26),20.4,(2.18,3.17),2)
# Fragmento de hombrera con dos bandas sobre el cefalotórax.
scrap((14,0,22),(24,0,21),20,(1.14,2.02),6)
scrap((15,0,22),(23,0,21),20.8,(1.23,1.96),2)
for x in (17,20):
    shell((x,0,22),(x+1.2,0,22),[(0,21),(1,21)],1,8,(1.31,1.89))
for i in range(3):
    x=-23+3*i
    shell((x,0,31),(x+1.5,0,31),[(0,28),(1,28)],1,8,(2.41,2.82))
for x in (-24,-12):
    for angle in (2.25,2.95):
        orb((x,27.6*cos(angle),31+27.6*sin(angle)),.88,.94,.9,6,8)
plate((-35,17,43),(-14,22,48),3.6,3.6,2)
plate((-15,22,48),(-11,23,49),2,1.5,6)
for i in range(6):
    silk((-31+i*.67,13,46),(-24-i*.4,25,43))
    silk((-29+i*.51,-15,53),(-21+i*.9,-28,32))
    silk((8+i*.5,-10,43),(16+i*.58,-21,26))
for i in range(4):
    silk((-12+i*.8,-18,52),(-18+i*.7,-26,28),.23)
body=export('SM_M_Nahra')
# Patas orgánicas. Conservar los puntos de apoyo del ciclo de marcha.
for a,b,r,s in [((0,0,0),(22,0,20),5,3.6),((22,0,20),(36,0,9),4.3,3.2),((36,0,9),(48,0,-24),3.45,1.1)]:
    a=V(a);b=V(b);d=b-a
    shell(a,b,[(0,r*.63),(.12,r),(.33,r*1.08),(.69,s*1.15),(.94,s),(1,s*.67)],0,12)
    for j in range(13):
        t=rng.uniform(.14,.87)
        p=a+d*t
        v=V((rng.uniform(-.5,1),(-1)**j,rng.uniform(-1,1))).normalized()
        length=r*(1-t)+s*t
        thorn(p+v*length*.57,p+v*(length+2),p+v*(length+3.1)+d*.14,.32)
    thorn(a+d*.3,a+d*.43+V((3,1,6)),a+d*.52+V((6,1,7)),2.3)
orb((22,0,20),4.75,4.3,4,3,14)
thorn((21,0,21),(24,0,28),(31,0,30),3.1)
orb((36,0,9),3.75,3.4,3.7,3,14)
thorn((46.8,0,-21),(50,0,-25),(46,0,-27),1.7)
leg=export('SM_M_NahraPata')
for i in range(8):
    o=leg if i==0 else leg.copy()
    if i:sc.collection.objects.link(o)
    sign=1 if i<4 else -1
    o.location=(18-11*(i%4),sign*13,27)
    o.rotation_euler.z=radians(sign*(39+34*(i%4)))
# Estudio de materiales
def mirar(o):o.rotation_euler=(V((0,0,28))-o.location).to_track_quat('-Z','Y').to_euler()
for loc,c,e,size in [((72,-65,131),(1,.87,.73),350000,85),((-76,67,92),(.45,.73,1),540000,58),
                     ((-45,-95,25),(.45,.6,1),130000,65),((87,85,42),(1,.46,.25),135000,55)]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    l=bpy.context.object;l.data.energy=e;l.data.size=size;l.data.color=c;mirar(l)
bpy.ops.object.camera_add(location=(162,-107,89))
cam=sc.camera=bpy.context.object;cam.data.lens=40;mirar(cam)
sc.world=bpy.data.worlds.new('Estudio')
sc.world.color=(.032,.045,.067)
sc.render.engine='CYCLES';sc.cycles.samples=5
sc.render.resolution_x=980;sc.render.resolution_y=700
sc.render.resolution_percentage=100
sc.render.filepath='//../../Saved/Nahra.png'
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Nahra.blend'))
bpy.ops.render.render(write_still=True)
