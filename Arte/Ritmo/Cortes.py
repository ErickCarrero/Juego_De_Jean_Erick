import bpy as b,sys
from pathlib import Path
from mathutils import Vector
D=Path(sys.argv[-1])
arte=Path(sys.argv[-2])
s=b.context.scene
a=b.data.objects['Armature']
for ob in s.objects:
 if ob.type=='MESH':ob.hide_render=True
def vestir(path,atlas):
 b.ops.import_scene.fbx(filepath=str(arte/path),use_anim=False)
 for ob in list(b.context.selected_objects):
  if ob.type!='MESH':continue
  for mod in ob.modifiers:
   if mod.type=='ARMATURE':mod.object=a
  m=b.data.materials.new('Prueba');m.use_nodes=True
  if atlas:
   tex=m.node_tree.nodes.new('ShaderNodeTexImage');tex.image=b.data.images.load(str(arte/atlas));m.node_tree.nodes.active=tex
   m.node_tree.links.new(tex.outputs[0],m.node_tree.nodes.get('Principled BSDF').inputs[0])
  else:m.diffuse_color=(.84,.69,.38,1)
  ob.data.materials.clear();ob.data.materials.append(m)
vestir('Ronin/SKM_Filo_Cuerpo.fbx','Ronin/T_Ronin_Color.png')
vestir('Filo/Equipo/SKM_Arma_Katana.fbx',None)
b.ops.mesh.primitive_plane_add(size=5000,location=(0,0,-.6))
m=b.data.materials.new('Fondo');m.diffuse_color=(.073,.105,.169,1);b.context.object.data.materials.append(m)
data=b.data.cameras.new('Vista');cam=b.data.objects.new('Vista',data);s.collection.objects.link(cam);s.camera=cam
cam.location=(-445,-500,230);cam.rotation_euler=(Vector((0,-30,89))-cam.location).to_track_quat('-Z','Y').to_euler()
data.type='ORTHO';data.ortho_scale=410;data.clip_end=5000
s.world=b.data.worlds.new('Base')
r=s.render;r.engine='BLENDER_WORKBENCH';r.resolution_x=960;r.resolution_y=600;r.resolution_percentage=100
sh=s.display.shading;sh.light='STUDIO';sh.color_type='TEXTURE';sh.show_cavity=True;sh.show_shadows=True
s.display.render_aa='5'
s.frame_set(14)
r.image_settings.file_format='PNG';r.filepath=str(D/'Contacto.png')
b.ops.render.render(write_still=True)
if 'video' in sys.argv:
 # Remapear la zona de cada acción con pistas NLA.
 for ob in s.objects:
  ad=ob.animation_data
  if not ad or not ad.action:continue
  act=ad.action;slot=ad.action_slot;ad.action=None
  tr=ad.nla_tracks.new()
  for i,(p,q,f) in enumerate([(0,44,1),(200,244,45),(400,460,89)]):
   strip=tr.strips.new('Corte',f,act)
   strip.action_slot=slot;strip.action_frame_start=p;strip.action_frame_end=q;strip.frame_start=f;strip.frame_end=f+q-p
 s.frame_start=1;s.frame_end=148;r.fps=30
 r.image_settings.media_type='VIDEO';r.ffmpeg.format='MPEG4';r.ffmpeg.codec='H264';r.ffmpeg.constant_rate_factor='HIGH'
 r.filepath=str(D/'Filo-')
 b.ops.render.render(animation=True)
