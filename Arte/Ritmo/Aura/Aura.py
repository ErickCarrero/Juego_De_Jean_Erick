"""Blender 5.3 -b -P Aura.py -- carpeta_nueva"""
import bpy, math, random, sys
from pathlib import Path
from math import sin, cos, pi
from mathutils import Vector
d=Path(sys.argv[-1])
d.mkdir(parents=True,exist_ok=False)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
r=random.Random(621)
v=[]; f=[]; colors=[]
def lengua(a,z,h,radio,ancho,viento,tono,chispa=False):
    # Perfil radial con núcleo fino, penumbra aditiva y dos quiebros ascendentes.
    pasos=4 if chispa else 23
    for i in range(pasos+1):
        t=i/pasos
        b=a+viento*t+.065*sin(t*6+a*3)
        wave=sin(t*pi)**.65
        R=radio+(0 if chispa else 24*sin(t*2.45)+7*sin(t*11+a*3)*wave+22*t**6)
        w=ancho*(.008+wave*(1.25-t))
        j=len(v)
        for k,u in enumerate([-1,-.28,-.055,0,.09,.42,1]):
            x=R+w*u
            v.append((cos(b)*x,sin(b)*x,z+t*h))
            l=[0,.16,.76,1,.43,.08,0][k]*min(1,wave*1.8)
            colors.append((tono*l,(.016+.43*t**4+.22*(k==3))*l,l,1))
            if i and k:f.append((j+k-8,j+k-7,j+k,j+k-1))
for i in range(13):
    a=i*2*pi/13
    lengua(a,-99+r.uniform(-5,32),r.uniform(164,244),r.uniform(39,57),r.uniform(13,30),r.uniform(.03,.34),r.uniform(.28,.59))
    lengua(a+.14,r.uniform(-97,-31),r.uniform(65,132),r.uniform(53,76),r.uniform(3,10),.22,.63)
for i in range(46):
    lengua(r.random()*6.28,r.uniform(-85,137),r.uniform(4,29),r.uniform(64,107),r.uniform(1,4),.028,.65,True)
m=bpy.data.meshes.new('Corona')
m.from_pydata(v,[],f)
attr=m.color_attributes.new(name='Llama',type='FLOAT_COLOR',domain='POINT')
for p,c in zip(attr.data,colors):p.color=c
m.uv_layers.new()
for l in m.loops:
    m.uv_layers.active.data[l.index].uv=((l.vertex_index%7)/6,(v[l.vertex_index][2]+110)/330)
o=bpy.data.objects.new('SM_AuraCenit',m)
sc.collection.objects.link(o)
o.select_set(True)
bpy.context.view_layer.objects.active=o
bpy.ops.export_scene.fbx(filepath=str(d/'SM_AuraCenit.fbx'),use_selection=True,mesh_smooth_type='FACE',colors_type='SRGB',bake_anim=False,add_leaf_bones=False)
mat=bpy.data.materials.new('Violeta')
mat.use_nodes=True
m.materials.append(mat)
nt=mat.node_tree
em=nt.nodes.new('ShaderNodeEmission')
em.inputs[1].default_value=3
nt.links.new(nt.nodes.new('ShaderNodeVertexColor').outputs[0],em.inputs[0])
nt.links.new(em.outputs[0],nt.nodes.get('Material Output').inputs[0])
sc.world=bpy.data.worlds.new('Noche')
sc.world.color=(.005,.003,.015)
sc.render.engine='CYCLES'
sc.cycles.samples=2
sc.render.resolution_x=440
sc.render.resolution_y=510
bpy.ops.object.camera_add(location=(500,0,55))
cam=sc.camera=bpy.context.object
cam.rotation_euler=(Vector((0,0,25))-cam.location).to_track_quat('-Z','Y').to_euler()
sc.render.filepath=str(d/'Aura.png')
sc.render.fps=60
for frame in [1,121]:
    o.rotation_euler.z=pi*(frame-1)/120
    o.keyframe_insert(data_path='rotation_euler',frame=frame)
sc.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(d/'Aura.blend'),compress=True)
bpy.ops.render.render(write_still=True)
print('AURA_OK',len(f)*2)
