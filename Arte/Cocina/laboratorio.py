"""Blender 5.3 -b -P laboratorio.py [-- --regenerar]. Centimetros, frente -Y."""
import bpy as b,sys,math,random
from pathlib import Path
from math import sin,cos,pi
from mathutils import Vector
D=Path(__file__).resolve().parent
dest=D/'Laboratorio.blend'
if dest.exists() and '--regenerar' not in sys.argv: raise RuntimeError('Conserva tus ediciones. --regenerar reemplaza Laboratorio.blend.')
sys.path.insert(0,str(D.parent/'Clientes'))
from atlas import LISTA,ID,COL,FIL
b.ops.wm.read_factory_settings(use_empty=True)
scene=b.context.scene
scene.unit_settings.scale_length=.01
random.seed(16)
mats={}
def mat(name):
    if name in mats:return mats[name]
    m=b.data.materials.new(name)
    rgb=LISTA[ID[name]][2] if name!='Pecera' else '12d5ab'
    m.diffuse_color=tuple((int(rgb[i:i+2],16)/255)**2.2 for i in (0,2,4))+(.2 if name=='Pecera' else 1,)
    mats[name]=m
    return m
def finish(k,bev=0):
    o=b.context.object
    o.name=k
    o.data.materials.append(mat(k))
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bev:
        a=o.modifiers.new('Canto','BEVEL');a.width=bev;a.segments=2
        o.modifiers.new('Normal','WEIGHTED_NORMAL')
    return o
def drum(z,r,h,k,x=0,y=0,bev=.6,n=32):
    b.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=h,location=(x,y,z))
    return finish(k,bev)
def box(x,y,z,w,d,h,k,v=.6):
    b.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    b.context.object.dimensions=(w,d,h)
    return finish(k,v)
def drop(x,y,z,a,d,h,k):
    b.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=7,radius=1,location=(x,y,z))
    b.context.object.scale=(a,d,h)
    b.ops.object.shade_smooth()
    return finish(k)
def hose(pts,r,k):
    c=b.data.curves.new(k,'CURVE');c.dimensions='3D';c.bevel_depth=r;c.bevel_resolution=1;c.resolution_u=6
    s=c.splines.new('BEZIER');s.bezier_points.add(len(pts)-1)
    for p,v in zip(s.bezier_points,pts):p.co=v;p.handle_left_type=p.handle_right_type='AUTO'
    o=b.data.objects.new(k,c);scene.collection.objects.link(o);o.data.materials.append(mat(k))
def export(n,x):
    b.ops.object.select_all(action='DESELECT')
    parts=[o for o in scene.objects if not o.name.startswith('SM_C_')]
    for o in parts:o.select_set(True)
    b.context.view_layer.objects.active=parts[0]
    b.ops.object.convert(target='MESH');b.ops.object.join()
    o=b.context.object;o.name='SM_C_'+n
    scene.cursor.location=(0,0,0);b.ops.object.origin_set(type='ORIGIN_CURSOR')
    b.ops.object.transform_apply(location=True,rotation=True,scale=True)
    me=o.data
    uv=me.uv_layers.active or me.uv_layers.new()
    for p in me.polygons:
        k=me.materials[p.material_index].name
        ix=ID.get(k,0)
        for l in p.loop_indices:
            v=me.vertices[me.loops[l].vertex_index].co
            a,d=uv.data[l].uv
            uv.data[l].uv=((ix%COL+.09+.82*a)/COL,1-(ix//COL+.91-.82*d)/FIL)
    orig=me.copy()
    for p in me.polygons:p.material_index=int(me.materials[p.material_index].name=='Pecera')
    # Consolidar las islas de atlas antes de exportar
    glass=any(m.name=='Pecera' for m in me.materials)
    idx=[p.material_index for p in me.polygons]
    me.materials.clear();me.materials.append(mat('hierro'))
    if glass:me.materials.append(mat('Pecera'))
    for p,i in zip(me.polygons,idx):p.material_index=i
    print(n,'tris',sum(len(p.vertices)-2 for p in me.polygons),o.dimensions)
    b.ops.export_scene.fbx(filepath=str(D/(o.name+'.fbx')),use_selection=True,bake_anim=False,mesh_smooth_type='FACE')
    o.data=orig;o.location.x=x
# Refuerzos, camisa de fluido, cierre de bayoneta, dos bombas e indicador de presion
for z,r,h,k in [(4,43,8,'hierro'),(10,42,5,'cobre'),(18,40,12,'grafito'),(25,39,3,'agua'),(29,40,5,'hierro'),(86,35,110,'Pecera'),(140,39,5,'cobre'),(145,40,6,'hierro'),(150,38,4,'agua'),(155,37,7,'grafito'),(162,28,8,'cobre'),(169,19,7,'hierro'),(174,10,5,'agua')]:
    drum(z,r,h,k)
# Fluido bajo el menisco y media camisa para separar la silueta del fondo
drum(80,33.8,98,'Pecera')
for i in range(13):
    a=(i-6)*.21
    box(32*sin(a),32*cos(a),84,7.1,1.1,106,'grafito',.22).rotation_euler.z=-a
    if i in (1,11):
        box(31*sin(a),31*cos(a),84,1.6,1.1,96,'agua',.2).rotation_euler.z=-a
for z in [34,129]:
    b.ops.mesh.primitive_torus_add(major_radius=34,minor_radius=1,major_segments=40,minor_segments=6,location=(0,0,z));finish('agua')
for i in range(12):
    a=i*pi/6
    drum(9,2.4,12,'acero',40*cos(a),40*sin(a),.25,6)
    box(39*cos(a),39*sin(a),18,4,6,5,'cobre').rotation_euler.z=a
for s in [-1,1]:
    for z,r,h,k in [(87,6,100,'grafito'),(76,8,43,'cobre'),(100,9,6,'hierro'),(111,5,17,'agua'),(126,8,12,'acero'),(47,8,9,'hierro')]:
        drum(z,r,h,k,42*s,1,.65,12)
    hose([(s*42,1,43),(s*48,-7,32),(s*45,-13,21),(s*33,-12,19)],3.6,'fuelle')
    hose([(s*42,1,128),(s*53,1,163),(s*33,2,187),(s*10,0,172)],4,'fuelle')
    hose([(s*32,14,30),(s*31,17,69),(s*22,23,110),(s*30,17,143)],2,'cobre')
    box(s*29,-21,85,2,2,110,'grafito')
    for z in range(40,133,9):box(s*26,-24,z,3 if z%2 else 5,1,1,'loza',.18)
for r,y,k in [(11,-40,'hierro'),(9,-42,'acero'),(7.8,-44,'esfera_reloj')]:
    drum(16,r,3,k,0,y,.3,20).rotation_euler.x=pi/2
box(1,-46,17,1.3,1,11,'aguja',.2).rotation_euler.y=.6
export('Incubadora',0)
for i in range(17):
    a=i*2.4;r=random.uniform(18,28);d=random.uniform(.65,2)
    drop(r*cos(a),r*sin(a),i*4,d,d,d,'agua')
export('Esporas',80)
# Colonia comestible de ojos y esporas
drum(2,21,4,'cobre',n=20);drum(4,19,3,'musgo' if 'musgo' in ID else 'hierba',n=18)
for i in range(8):
    a=i*2.4;r=5+i*1.6;x,y=r*cos(a),r*sin(a);h=40-3.6*i;w=10-i*.65
    hose([(x*.65,y*.65,4),(x,y,5+h*.5),(x*1.3,y*1.3,6+h)],w*.28,'tallo')
    x*=1.3;y*=1.3
    drop(x,y,6+h,w,w,.32*w,'crema')
    drop(x,y,8+h,w*1.04,w*1.04,.76*w,'branquia' if i%2 else 'hongo')
    for j in range(5):drop(x+.63*w*cos(j*1.26),y+.63*w*sin(j*1.26),h+8+.57*w,1.25,1.25,1,'tallo')
    if i%2==0:
        drop(x,y-w,h+8,3.3,2,3.3,'esfera_reloj');drop(x,y-w-1.6,h+8,1.2,.9,2,'pupila')
export('Cultivo',-100)
box(0,0,0,242,7,31,'hierro',1.6)
for s in [-1,1]:
    box(0,-4,13*s,238,2,1.6,'cobre',.4)
    for i in range(3):box(s*(92+9*i),-4,0,5,2,20,'pez',.4).rotation_euler.y=.38
export('Acceso',-290)
b.ops.wm.save_as_mainfile(filepath=str(dest))
