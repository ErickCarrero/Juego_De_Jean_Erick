"""Estudio de materiales, escala de aterrizaje y estado de vuelo en Blender."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
from math import radians
D=Path(__file__).resolve().parent
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.samples=9
sc.cycles.use_denoising=True
sc.render.resolution_percentage=100;sc.render.resolution_x=1200;sc.render.resolution_y=700
sc.world=bpy.data.worlds.new('Gris');sc.world.color=(.15,.19,.28)
def pos(p):return Vector((p[0],-p[1],p[2]))
def apunta(o,p):o.rotation_euler=(pos(p)-o.location).to_track_quat('-Z','Y').to_euler()
def luz(a,c,w,t):
 bpy.ops.object.light_add(type='AREA',location=pos(a))
 l=bpy.context.object;l.data.energy=w;l.data.color=c;l.data.shape='DISK';l.data.size=t
 apunta(l,(0,0,240))
luz((1850,-1200,2450),(.99,.83,.7),1.31e8,1710)
luz((-1105,1920,1510),(.44,.76,1),1.14e8,1210)
luz((-2200,-550,630),(.7,.84,1),3.8e7,1000)
luz((1300,1320,300),(.52,.81,1),2.45e7,950)
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.clip_end=31000
tomas=[('Llegada',(2630,-3080,1330),(20,0,220),46),('Esclusa',(-2432,280,278),(-974,0,191),27),('Tobera',(-1716,-1400,605),(-821,-655,246),42),('Perfil',(225,4200,668),(5,0,205),53),('Salto',(-2633,2405,1610),(-66,0,241),42)]
for nom,a,b,l in tomas:
 if '--' in sys.argv and nom not in sys.argv[sys.argv.index('--')+1:]:continue
 if nom=='Salto':
  bpy.data.objects['SM_D_ALPortalon'].rotation_euler.y=radians(90)
  bpy.data.objects['SM_D_ALApoyos'].scale.z=.05
  bpy.data.objects['SM_D_ALDarsena'].hide_render=True
 cam.location=pos(a);cam.data.lens=l;apunta(cam,b)
 sc.render.filepath=str(D/(nom+'.png'))
 bpy.ops.render.render(write_still=True)
print('ALISIO_LUZ_OK')
