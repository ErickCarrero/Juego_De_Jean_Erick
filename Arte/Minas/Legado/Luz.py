from pathlib import Path
import bpy,math
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.samples=5;sc.cycles.max_bounces=3
sc.render.resolution_x=960;sc.render.resolution_y=540;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Noche');sc.world.color=(.03,.04,.07)
for p,r,tono in [((-1200,1550,3170),1.34e8,(1,.72,.54)),((900,-1200,1796),2.5e7,(.52,.76,1)),((6770,7310,-378),1.3e7,(.48,.76,1)),((7080,8430,-205),1.1e7,(1,.61,.33))]:
 bpy.ops.object.light_add(type='POINT',location=p)
 l=bpy.context.object;l.data.energy=r;l.data.shadow_soft_size=405;l.data.color=tono
bpy.ops.object.camera_add()
cam=bpy.context.object;cam.data.lens=23;cam.data.clip_end=68000;sc.camera=cam
for name,eye,target in [('Portico',(-1592,-756,437),(1552,121,1062)),('Bombeo',(7038,6089,-948),(6530,8394,-821))]:
 cam.location=eye
 cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
 sc.render.filepath=str(D/(name+'.png'))
 bpy.ops.render.render(write_still=True)
