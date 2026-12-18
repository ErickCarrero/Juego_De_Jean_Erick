import bpy as b,sys
from pathlib import Path
from mathutils import Vector
D=Path(sys.argv[-1])
s=b.context.scene
cam=s.camera
cam.location=(-77,-1100,320);cam.rotation_euler=(Vector((-77,0,88))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.ortho_scale=715
r=s.render;r.engine='BLENDER_WORKBENCH';r.resolution_x=1024;r.resolution_y=448;r.resolution_percentage=100
sh=s.display.shading;sh.light='STUDIO';sh.color_type='TEXTURE';sh.show_cavity=True;sh.show_shadows=True
s.display.render_aa='5'
for o in s.objects:
 if o.type=='MESH' and o.name not in ('Acechador','Fundidor','Polilla','Plane'):o.hide_render=True
for m in b.data.materials:
 if m.name.startswith('Fondo'):m.diffuse_color=(.035,.051,.085,1)
 if m.use_nodes:
  for nd in m.node_tree.nodes:
   if nd.type=='TEX_IMAGE' and nd.image and 'Color' in nd.image.name:m.node_tree.nodes.active=nd
for name in ('Acechador','Fundidor','Polilla'):
 a=b.data.objects[name].find_armature()
 a.animation_data_create()
 tr=a.animation_data.nla_tracks.new()
 f=1
 for part in ('Reposo','Marcha','Marcha','Carga','Ataque','Carga','Ataque','Golpe','Aturdido','Muerte'):
  act=b.data.actions['AN_'+name+'_'+part]
  strip=tr.strips.new(part,f,act)
  strip.scale=.5
  f=int(strip.frame_end)
s.frame_start=1;s.frame_end=f+10;r.fps=30
s.frame_set(130)
r.image_settings.file_format='PNG';r.filepath=str(D/'Ciclo.png')
b.ops.render.render(write_still=True)
r.image_settings.media_type='VIDEO'
r.ffmpeg.format='MPEG4';r.ffmpeg.codec='H264';r.ffmpeg.constant_rate_factor='HIGH'
r.filepath=str(D/'Fauna-')
b.ops.render.render(animation=True)
