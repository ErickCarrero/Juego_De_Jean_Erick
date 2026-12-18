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
    # grafito, titanio, bronce, goma, visor, núcleo, acero, esmalte oscuro
    for k,(rgb,rough,metal,emit) in enumerate([
        ((60,65,74),.34,.74,0),((161,163,162),.32,.87,0),
        ((161,106,67),.38,.79,0),((25,24,29),.61,.15,0),
        ((255,19,4),.21,.14,.52),((255,145,68),.19,.1,1),
        ((102,106,116),.39,.82,0),((78,23,28),.37,.58,.27)]):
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
        wear=clip(wear+cuts)*(0 if emit else .14 if k==3 else .84)
        stain=clip(-dirt-.24)*(1 if not emit else 0)
        tint=np.array(rgb)[None,None,:]*(1+.12*dirt+.065*grain-.22*stain)[:,:,None]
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
# Caparazón segmentado sobre el abdomen. La corona conserva los ocho picos.
orb((-16,0,30),32,24,22,3)
for i,(x,r,s) in enumerate([(-48,5,19),(-40,19,25),(-30,25,27),(-19,27,26),(-8,26,21),(3,21,14)]):
    a=(x,0,31);b=(x+11,0,31)
    arc=(-.51,pi+.51)
    shell(a,b,[(0,r-2),(.04,r),(.48,(r+s)/2+1),(.93,s),(1,s-2)],0,36,arc,.91)
    shell(a,b,[(.86,s+.05),(.91,s+.36),(.98,s-.85)],2 if i in (1,4) else 6,36,arc,.91)
    for sign in (-1,1):
        orb((x+7,sign*(.35*r+.65*s),34),1,1,.9,1,10)
for sign in (-1,1):
    for i in range(4):
        x=-33+9*i
        a=V((x,sign*11,44))
        d=V((-8,sign*(4+i),19+6*(i%2)))
        plate(a,a+d*.39,5.4,4.6,6,8)
        plate(a+d*.32,a+d*.39,4.9,4.7,2)
        plate(a+d*.39,a+d,4.5,.13,0,8)
    for i in range(3):
        x=-35+11*i
        plate((x,sign*21,22),(x+6,sign*23,22),1.1,1.1,4)
# Cabeza acorazada, óptica concéntrica con hendidura incandescente.
orb((14,0,25),21,21,16,0)
for x,r,k in [(23,18,6),(26,16,2),(28,15,0),(31,13,1),(32,12.4,3),(33,10.8,2),(34,10,7)]:
    plate((x,0,27),(x+3,0,27),r,r*.94,k,32,.78)
orb((37,0,27),1.6,10,1.44,4)
orb((38.4,0,27),.7,7.7,.48,5)
for sign in (-1,1):
    for j in range(3):
        a=V((27-j*4,sign*(13+j*2.4),31-j))
        orb(a,3.35,3.12,3.55,2,16)
        orb(a+V((1.55,sign*1.2,0)),2.05,2.05,2.1,4,16)
    a=(22,sign*10,21);b=(38,sign*13,15)
    plate(a,b,6,4.8,6)
    orb(b,4.7,5,4.9,2,16)
    plate(b,(36,sign*9,5),3.8,.24,1,8)
    for i in range(3):
        a=V((2+i*7,sign*16,35))
        d=V((-13,sign*12,14-i*3))
        plate(a,a+d,5.8,.36,0,8)
        plate(a+d*.17,a+d*.26,5.2,4.9,2,8)
body=export('SM_M_Nahra')
# Coxa, fémur y tibia con el mismo origen y punto de apoyo del ciclo original.
for a,b,r,s in [((0,0,0),(22,0,20),5,4),((22,0,20),(36,0,9),4,3.6),((36,0,9),(48,0,-24),3.8,2)]:
    a=V(a);b=V(b);d=b-a
    plate(a,b,r*.79,s*.81,3)
    plate(a+d*.12,a+d*.81,r*1.12,s,0,10)
    for t,k in [(.13,6),(.25,2),(.76,1)]:
        w=(1-t)*r*1.12+t*s+.52
        plate(a+d*t,a+d*(t+.054),w,w*.99,k)
    for sign in (-1,1):
        off=V((0,sign*r*.91,0))
        plate(a+d*.33+off,a+d*.72+off*.92,.55,.44,6,8)
for x,z,r in [(22,20,5.5),(36,9,4.4)]:
    plate((x,-r,z),(x,r,z),r,r,6,16)
    for sign in (-1,1):
        for i,k in enumerate([2,3,7]):
            w=r*(.82-.27*i)
            plate((x,sign*(r+i*.43),z),(x,sign*(r+i*.43+.51),z),w,w,k,16)
plate((47,0,-21),(48,0,-24),2.8,2.9,6)
plate((48,0,-24),(45,0,-27),2.6,.25,1)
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
cam=sc.camera=bpy.context.object;cam.data.lens=44;mirar(cam)
sc.world=bpy.data.worlds.new('Estudio')
sc.world.color=(.032,.045,.067)
sc.render.engine='CYCLES';sc.cycles.samples=5
sc.render.resolution_x=980;sc.render.resolution_y=700
sc.render.resolution_percentage=100
sc.render.filepath='//../../Saved/Nahra.png'
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Nahra.blend'))
bpy.ops.render.render(write_still=True)
