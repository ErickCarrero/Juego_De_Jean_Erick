"""Blender -b Arte/Archer/Archer.blend -P Viento.py -- destino_nuevo"""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
dest=Path(sys.argv[-1])
dest.mkdir(parents=True,exist_ok=False)
export=Path(bpy.data.filepath).parent/'Exportar.py'
src=export.read_text(encoding='utf-8-sig')
src=src[:src.index('n=512')]+src[src.index('def select'):src.index('grip=sum')]
exec(src)
for obj in body:
 obj.shape_key_clear()
 if obj.data.shape_keys:obj.shape_key_clear()
 if obj.data.shape_keys:
  select([obj]);bpy.ops.object.shape_key_remove(all=True)
 if obj.users_collection[0].name.startswith('03 '):
  g=obj.vertex_groups.new(name='MascaraTela')
  g.add(list(range(len(obj.data.vertices))),1.,'REPLACE')
 if obj.name.startswith('Cinta del cuello'):
  obj.vertex_groups.new(name='MascaraNudo').add(list(range(len(obj.data.vertices))),1.,'REPLACE')
o=join(body,'SKM_EclipseViento')
mask=o.vertex_groups['MascaraTela']
verts=[v for v in o.data.vertices if any(g.group==mask.index for g in v.groups)]
o.vertex_groups.remove(mask)
nudo=o.vertex_groups['MascaraNudo']
cintas={v.index for v in verts if any(g.group==nudo.index for g in v.groups)}
o.vertex_groups.remove(nudo)
print('TELA',len(verts),min(v.co.z for v in verts),max(v.co.z for v in verts))
assert len(verts)>500
o.shape_key_add(name='Basis')
for nombre in ('Caida','Vuelo','Sesgo','Onda'):
 k=o.shape_key_add(name=nombre,from_mix=False);k.slider_min=-1
 for v in verts:
  x,y,z=v.co*100
  u=max(0,min(1,(142-z)/115))**1.8
  c=max(0,min(1,(-x-17)/48))**2 if v.index in cintas else 0
  w=u*max(0,min(1,(y+3)/15)) if v.index not in cintas else 0
  vec={'Caida':(-x*.09*w+15*c,-min(13,max(0,y-18)*.47)*w-9*c,-5*w-38*c),
   'Vuelo':(3*w,31*w+6*c,21*w+11*c),
   'Sesgo':(21*w+9*c,4*w*math.sin(x*.08),.13*x*w+6*c),
   'Onda':(6*w*math.sin(z*.09+x*.035),6*w*math.cos(z*.09+x*.07),4*w*math.sin(x*.1)+9*c)}[nombre]
  k.data[v.index].co=v.co+Vector(vec)*.01
o.parent=a
o.modifiers.new('Pose','ARMATURE').object=a
select([a,o])
a.scale=(100,)*3
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
bpy.ops.export_scene.fbx(filepath=str(dest/(o.name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,path_mode='STRIP')
for ob in s.objects:ob.hide_render=ob not in [o,a] and ob.type=='MESH'
for name in ('Caida','Vuelo','Onda'):
 k=o.data.shape_keys.key_blocks[name]
 for f,v in zip((1,25,49,73,97),{'Caida':(1,.3,0,.7,1),'Vuelo':(0,.75,1,.13,0),'Onda':(0,1,-1,.3,0)}[name]):
  k.value=v;k.keyframe_insert('value',frame=f)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Viento.blend'),compress=True)
print('VIENTO_OK')
