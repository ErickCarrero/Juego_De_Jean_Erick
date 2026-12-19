from pathlib import Path
import bpy,math
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.samples=5;sc.cycles.max_bounces=3
sc.render.resolution_x=960;sc.render.resolution_y=540;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Noche');sc.world.color=(.03,.04,.07)
for s in [-1,1]:
 for i in range(5):
  bpy.ops.object.light_add(type='POINT',location=(265+1980*i,s*1325,443))
  l=bpy.context.object;l.data.energy=4600000;l.data.shadow_soft_size=140;l.data.color=(.33,.79,1) if s==-1 else (.68,.35,1)
for p in [(470,-864,143),(7430,0,741),(3490,1310,151)]:
 bpy.ops.object.light_add(type='POINT',location=p)
 l=bpy.context.object;l.data.energy=3300000;l.data.shadow_soft_size=98;l.data.color=(1,.42,.16)
bpy.ops.object.camera_add(location=(-186,-202,186))
cam=bpy.context.object;cam.data.lens=21;cam.data.clip_end=30000;sc.camera=cam
cam.rotation_euler=(Vector((1590,-1520,293))-cam.location).to_track_quat('-Z','Y').to_euler()
sc.render.filepath=str(D/'Umbral.png')
bpy.ops.render.render(write_still=True)