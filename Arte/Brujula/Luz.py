"""Revisión en Cycles. Las pantallas vivas, los rótulos y el cristal se montan en Unreal."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.samples=8
sc.cycles.use_denoising=True;sc.render.resolution_percentage=100
sc.render.resolution_x=1056;sc.render.resolution_y=660
sc.world=bpy.data.worlds.new('Gris')
sc.world.color=(.18,.21,.26)
def pos(p):return Vector((p[0],-p[1],p[2]))
def apunta(o,p):o.rotation_euler=(pos(p)-o.location).to_track_quat('-Z','Y').to_euler()
def luz(a,b,c,w,t):
 bpy.ops.object.light_add(type='AREA',location=pos(a))
 l=bpy.context.object;l.data.energy=w;l.data.color=c;l.data.shape='DISK';l.data.size=t
 apunta(l,b)
luz((-606,55,340),(-430,310,152),(1.,.8,.62),1420000,231)
luz((-264,314,289),(-425,302,129),(.33,.71,1.),750000,122)
luz((-400,407,247),(-420,301,167),(.52,.86,1.),440000,127)
luz((87,42,310),(-45,383,152),(.6,.85,1.),1470000,238)
luz((-465,-16,329),(-835,0,158),(.54,.87,1.),2790000,283)
luz((521,10,343),(625,0,176),(1.,.78,.51),1120000,239)
luz((-172,-193,270),(-398,-346,129),(.91,.82,.68),749000,95)
bpy.ops.object.camera_add()
cam=bpy.context.object;sc.camera=cam;cam.data.clip_end=4300
tomas=[('Escafandra',(-546,18,169),(-430,310,129),28),('Casco',(-352,123,217),(-430,307,191),48),('Armero',(-89,71,161),(-20,403,164),34),('Umbral',(-376,76,178),(-875,0,178),26),('Interior',(-737,-95,174),(210,82,189),19)]
for nom,a,b,l in tomas:
 if '--' in sys.argv and nom not in sys.argv[sys.argv.index('--')+1:]:continue
 cam.location=pos(a);cam.data.lens=l
 apunta(cam,b)
 sc.render.filepath=str(D/(nom+'.png'))
 bpy.ops.render.render(write_still=True)
print('BRUJULA_LUZ_OK')