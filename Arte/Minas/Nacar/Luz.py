from pathlib import Path
import bpy,math
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.samples=5;sc.cycles.max_bounces=3
sc.render.resolution_x=960;sc.render.resolution_y=540;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Noche');sc.world.color=(.03,.04,.07)
for p,r,tono in [((5180,480,739),4.3e7,(1,.77,.6)),((7890,205,1114),6.7e7,(.42,.8,1)),((9110,-914,835),3.8e7,(1,.8,.57)),((8737,-3129,1143),4e7,(.26,.65,1)),((6283,-1150,197),1.6e7,(.46,.91,.92))]:
 bpy.ops.object.light_add(type='POINT',location=p)
 l=bpy.context.object;l.data.energy=r;l.data.shadow_soft_size=405;l.data.color=tono
bpy.ops.object.camera_add()
cam=bpy.context.object;cam.data.lens=23;cam.data.clip_end=68000;sc.camera=cam
for name,eye,target in [('Cauce',(4330,380,-396),(6900,-354,176)),('Leviatan',(7830,-808,2),(9330,-2460,351)),('Fondo',(9421,154,-497),(11040,0,-106))]:
 cam.location=eye
 cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
 sc.render.filepath=str(D/(name+'.png'))
 bpy.ops.render.render(write_still=True)
