"""Genera los archivos intermedios para Unreal desde Archer.blend."""
import bpy, numpy as np
from pathlib import Path
from mathutils import Vector
D=Path(__file__).resolve().parent
s=bpy.context.scene
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
a=next(o for o in s.objects if o.type=='ARMATURE')
a.hide_set(False)
a.name='Armature'
parts=[o for o in s.objects if o.type=='MESH' and o.vertex_groups and not o.users_collection[0].name.startswith('06 ')]
bow=[o for o in parts if o.users_collection[0].name.startswith('05 ') and o.name!='Cuerda']
body=[o for o in parts if not o.users_collection[0].name.startswith('05 ')]
mats=sorted({o.data.materials[0] for o in body+bow},key=lambda m:m.name)
assert len(mats)<=16
# Una sección por malla. Margen de 18 texeles para mipmaps.
n=512
def sample(name):
 im=bpy.data.images[name+'.png']
 p=np.empty(4096*4096*4,np.float32)
 im.pixels.foreach_get(p)
 return p.reshape(n,8,n,8,4).mean((1,3))[:,:,:3]
fib=sample('Fibra')
norms=[sample('Piel'),sample('Trama')]
atlas={k:np.ones((4*n,4*n,4),np.float32) for k in ['Normal','Color','ORM','Luz']}
for i,m in enumerate(mats):
 bs=m.node_tree.nodes.get('Principled BSDF').inputs
 k=next((next(j for j,y in enumerate(x.outputs) if y.is_linked) for x in m.node_tree.nodes if x.type=='SEPARATE_COLOR'),-1)
 c=np.array(bs['Base Color'].default_value[:3])
 r=bs['Roughness'].default_value
 met=bs['Metallic'].default_value
 light=bs['Emission Strength'].default_value
 z=fib[:,:,k] if k>=0 else np.full((n,n),.5)
 f=np.clip((z-.18)/.61,0,1)
 color=c*(.21+f[:,:,None]*(3.39 if k==2 else 1.89)) if k>=0 else c
 normal=np.array([.5,.5,1.])
 if k>=0:
  normal=normal+(norms[int(k==1)]-normal)*[.52,.54,.2][k]
  normal[:,:,1]=1-normal[:,:,1]
 orm=np.ones((n,n,3))
 orm[:,:,1]=np.clip(r+.23-.46*z,.15,1)
 orm[:,:,2]=met
 for key,val in [('Normal',normal),('Color',color*(2.45 if k in (0,1) else 1.43)),('ORM',orm),('Luz',c*light*.56+color*(.17 if k>=0 else 0))]:
  atlas[key][i//4*n:i//4*n+n,i%4*n:i%4*n+n,:3]=val
for k,p in atlas.items():
 im=bpy.data.images.new('T_Eclipse_'+k,4*n,4*n,alpha=False)
 im.colorspace_settings.name='Non-Color'
 if k in ['Color','Luz']:
  c=p[:,:,:3]
  p[:,:,:3]=np.where(c<.0031308,c*12.92,1.055*c**(1/2.4)-.055)
 im.pixels.foreach_set(p.ravel())
 im.filepath_raw=str(D/(im.name+'.png'))
 im.file_format='PNG'
 im.save()
def select(obs):
 bpy.ops.object.select_all(action='DESELECT')
 for o in obs:o.select_set(True)
 bpy.context.view_layer.objects.active=obs[0]
def join(obs,name):
 for o in obs:
  if o.data.shape_keys:o.shape_key_clear()
  o.modifiers.clear()
  i=mats.index(o.data.materials[0])
  uv=o.data.uv_layers.active.data
  coords=np.array([x.uv[:] for x in uv])
  coords=(coords-coords.min(0))/np.maximum(coords.max(0)-coords.min(0),.001)
  uv.foreach_set('uv',((coords*.926+.037+[i%4,i//4])*.25).astype('f').ravel())
  o.data.materials.clear()
 select(obs)
 bpy.ops.object.join()
 o=obs[0];o.name=name
 o.data.materials.append(mats[0])
 print(name,len(o.data.vertices),len(o.data.polygons))
 return o
grip=sum((v.co for v in s.objects['Empuñadura'].data.vertices),Vector())/len(s.objects['Empuñadura'].data.vertices)
b=join(bow,'SM_D_F9UmbralArco')
for v in b.data.vertices:
 x,y,z=(v.co-grip)*100
 h=(z+.22*x)/1.0484
 v.co=(-y+.19*h+5*abs(h)/84,x-.22*h,h*78/84)
b.vertex_groups.clear()
select([b])
bpy.ops.export_scene.fbx(filepath=str(D/(b.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
o=join(body,'SKM_Eclipse')
o.parent=a
o.modifiers.new('Pose','ARMATURE').object=a
select([a,o])
a.scale=(100,)*3
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
bpy.ops.export_scene.fbx(filepath=str(D/(o.name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,use_tspace=False,path_mode='STRIP')
