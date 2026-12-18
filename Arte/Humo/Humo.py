import sys,math,os,bpy
from pathlib import Path
from mathutils import Matrix,Vector
out,repo=map(lambda x:Path(x).resolve(),sys.argv[sys.argv.index('--')+1:][:2])
out.mkdir(parents=True,exist_ok=True)
if any(out.iterdir()):raise FileExistsError('Usa un destino vacío. Se conservan las ediciones.')
arte=repo/'Arte'
sys.argv=['blender','--',str(arte/'Filo/SKM_Filo.fbx'),str(out)]
# Utilizar los controles IK de Siro sin correr su exportador.
rig=(arte/'Siro/Tensar.py').read_text(encoding='utf-8-sig')
exec(rig.split('if "--gestos" in argv:')[0])
scn.render.fps=60
animacion('AN_Humo',0,[(0,LISTO),
 (4,dict(mano=(.06,.265,1.18),manoL=(-.05,.287,1.23),cadera=(.02,0,-.1),torso=-12,cabeza=9,inclina=9)),
 (8,dict(mano=(.24,.23,1.60),manoL=(-.13,.38,1.38),torso=-25,giro=-13,ladea=-11,inclina=-6,pieR=(.13,-.08,.04,32))),
 (11,dict(mano=(.32,.30,1.66),manoL=(-.09,.39,1.42),torso=-17,ladea=-7,inclina=2)),
 (15,dict(mano=(.11,.55,.98),manoL=(-.35,.22,1.46),torso=18,giro=14,inclina=25,cadera=(0,.05,-.22),pieL=(-.09,.16,0,-19))),
 (19,dict(mano=(-.09,.43,.52),manoL=(-.48,.05,1.34),cadera=(0,.04,-.34),torso=29,inclina=32,ladea=15)),
 (25,dict(mano=(.06,.38,.66),manoL=(-.16,.31,1.26),torso=13,inclina=23,ladea=7,cadera=(0,0,-.31))),
 (32,dict(mano=(.36,.18,.92),manoL=(-.38,.19,1.12),torso=-9,inclina=13,cadera=(0,0,-.16))),(38,LISTO)])
assert 'ik_hand_gun' in PB
prop=PB['ik_hand_gun']
for f in range(39):
 scn.frame_set(f)
 if f<=15:
  pt=PB['middle_01_r'].head.copy()+Vector((0,-3,0));release=pt.copy()
 else:
  t=min(1,(f-15)/12)
  pt=release.lerp(Vector((-5,-38,4)),t)+Vector((0,0,4.905*4*t*(1-t)))
 prop.matrix=Matrix.Translation(pt)@Matrix.Rotation(.12*f+.22*max(0,f-15),4,'X')
 prop.keyframe_insert('location',frame=f);prop.keyframe_insert('rotation_quaternion',frame=f)
exec(rig[rig.index('for nombre, (ini, fin, loop) in ANIMS.items():'):])
# Frasco estriado con doble virola. Misma cuadrícula de materiales que el muestrario.
from math import sin,cos,tau
vs=[];faces=[];uvs=[]
def torno(profile,N=24):
 start=len(vs)
 for z,r,k in profile:
  for i in range(N):
   a=tau*i/N
   vs.append((r*cos(a),r*sin(a),z))
 for j,(z,r,k) in enumerate(profile[:-1]):
  for i in range(N):
   a=start+j*N+i;b=start+j*N+(i+1)%N
   faces.append((a,b,b+N,a+N))
   uvs.extend([((k%4+.05+.9*u)/4,(k//4+.05+.9*v)/4) for u,v in [(i/N,0),((i+1)/N,0),((i+1)/N,1),(i/N,1)]])
torno([(-5,.05,1),(-5,2.5,1),(-4.6,3.2,6),(-3.6,3.6,1),(-3.2,4,1),(-2.7,4,6),(-2.5,3.9,7),(-1.9,4.1,6),(-.4,4.5,6),(.4,4.5,6),(1.9,4.1,7),(2.5,3.9,1),(2.7,4,1),(3.3,4,1),(3.6,3.55,6),(4,2.55,1),(4.6,2.45,7),(5,2.45,1),(5.35,2,6),(5.35,.05,6)],20)
mesh=bpy.data.meshes.new('Granada')
mesh.from_pydata(vs,[],faces);mesh.update();mesh.uv_layers.new().data.foreach_set('uv',[x for v in uvs for x in v])
o=bpy.data.objects.new('SM_Humo',mesh);scn.collection.objects.link(o)
with bpy.data.libraries.load(str(arte/'V0/Base/Muestrario.blend')) as (src,dst):dst.materials=['M_Muestrario']
o.data.materials.append(dst.materials[0])
sel([o]);bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.fill_holes(sides=20);bpy.ops.object.mode_set(mode='OBJECT')
o.modifiers.new('Normales','WEIGHTED_NORMAL')
bpy.ops.export_scene.fbx(filepath=str(out/'SM_D_F9Humo.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
o.parent=A;o.parent_type='BONE';o.parent_bone='ik_hand_gun';o.location=(0,-prop.length,0)
for f,val in [(0,False),(26,False),(27,True)]:
 o.hide_render=val;o.keyframe_insert('hide_render',frame=f)
for ob in mallas:ob.hide_render=True
def modelo(folder,fn,tex,off,shade):
 bpy.ops.import_scene.fbx(filepath=str(arte/folder/fn))
 group=list(bpy.context.selected_objects)
 ar=next(q for q in group if q.type=='ARMATURE')
 ob=max([q for q in group if q.type=='MESH'],key=lambda q:len(q.data.vertices))
 sel(group,ar);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 if ob.dimensions.z<5:
  ar.scale=(100,)*3;bpy.context.view_layer.update();bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if shade:
  for mod in ob.modifiers:
   if mod.type=='ARMATURE':mod.object=A
 ar.location.x=off;ar.hide_set(True)
 if not shade:globals()["filo"]=ar
 mat=bpy.data.materials.new(folder);mat.use_nodes=True
 ob.data.materials.clear();ob.data.materials.append(mat)
 nt=mat.node_tree;bs=nt.nodes.get('Principled BSDF')
 image=nt.nodes.new('ShaderNodeTexImage');image.image=bpy.data.images.load(str(arte/folder/tex))
 nt.links.new(image.outputs[0],bs.inputs[0])
 if shade:
  trans=nt.nodes.new('ShaderNodeBsdfTransparent');mix=nt.nodes.new('ShaderNodeMixShader')
  nt.links.new(bs.outputs[0],mix.inputs[1]);nt.links.new(trans.outputs[0],mix.inputs[2])
  nt.links.new(mix.outputs[0],nt.nodes.get('Material Output').inputs[0])
  bs.inputs['Emission Color'].default_value=(.09,.035,.22,1);bs.inputs['Emission Strength'].default_value=1.1
  mix.inputs[0].default_value=.52
 print(folder,ob.dimensions,flush=True)
modelo('Archer','SKM_Eclipse.fbx','T_Eclipse_Color.png',0,True)
modelo('Ronin','SKM_Filo_Cuerpo.fbx','T_Ronin_Color.png',126,False)
ron=(arte/'Ronin/ronin.py').read_text(encoding='utf-8-sig')
sc=scn;V=Vector
sc.render.fps=60;sc.render.fps_base=1;sc.frame_start=0;sc.frame_end=38
def aim(o,v):o.rotation_euler=(Vector(v)-o.location).to_track_quat('-Z','Y').to_euler()
exec(ron[ron.index("sc.world=bpy.data.worlds.new('Estudio')"):ron.index('for screen in bpy.data.screens:')])
sc.render.resolution_x=1080;sc.render.resolution_y=760;sc.cycles.samples=8;sc.cycles.max_bounces=4
try:
 pref=bpy.context.preferences.addons['cycles'].preferences
 pref.compute_device_type='OPTIX';pref.get_devices()
 for q in pref.devices:q.use=q.type=='OPTIX'
 if any(q.use for q in pref.devices):sc.cycles.device='GPU'
except Exception:pass
cam.data.ortho_scale=318
for frame,name,loc in [(10,'Frente',(55,-580,155)),(19,'Perfil',(-560,-18,155)),(23,'Espalda',(198,590,180))]:
 sc.frame_set(frame);filo.location.y=138 if frame==19 else 0;cam.location=loc;aim(cam,(55,55 if frame==19 else 0,95))
 sc.render.filepath=str(out/(name+'.png'))
 if frame==10:
  bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(out/'Humo.blend'),compress=True)
 bpy.ops.render.render(write_still=True)
