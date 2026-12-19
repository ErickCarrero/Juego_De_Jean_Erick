"""Tres cámaras de revisión de la envolvente y las piezas nuevas en Blender 5.3."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
# Referencias externas de la estructura y los rotores originales. No se salva en Faro.blend.
with bpy.data.libraries.load(str(D.parent/'Legado'/'Legado.blend')) as (src,dst):
 dst.objects=[s for s in src.objects if s in ('SM_M_V9Motor','SM_M_V9Torre','SM_M_V9Cubierta')]
for o in dst.objects:
 sc.collection.objects.link(o)
 o.location=(-8330,-1250,-3620)
sc.render.engine='CYCLES';sc.cycles.samples=6
sc.cycles.use_denoising=True;sc.render.resolution_percentage=100
sc.render.resolution_x=960;sc.render.resolution_y=540
sc.world=bpy.data.worlds.new('Gris')
sc.world.color=(.16,.19,.24)
def pos(p):return Vector((p[0],-p[1],p[2]))
def apunta(o,p):o.rotation_euler=(pos(p)-o.location).to_track_quat('-Z','Y').to_euler()
def luz(a,b,c,w,t):
 bpy.ops.object.light_add(type='AREA',location=pos(a))
 l=bpy.context.object;l.data.energy=w;l.data.color=c;l.data.shape='DISK';l.data.size=t
 apunta(l,b)
luz((-600,-150,432),(0,-500,180),(.63,.92,1.),6300000,402)
luz((430,89,508),(511,-367,115),(1.,.68,.35),3900000,338)
luz((764,141,345),(925,523,151),(.68,.86,1.),3900000,394)
luz((2050,45,621),(1250,0,211),(1.,.74,.5),8700000,461)
luz((850,1205,461),(819,486,175),(.39,.75,1.),6800000,522)
luz((-2130,1542,1356),(-720,600,340),(.49,.76,1.),16500000,1056)
luz((-1004,-371,1460),(-800,268,345),(1.,.62,.39),6300000,676)
bpy.ops.object.camera_add()
cam=bpy.context.object;sc.camera=cam;cam.data.clip_end=4200
for nom,a,b,l in [('Puesto',(174,-12,260),(819,414,128),29),('Vigia',(90,-112,186),(281,-491,145),30),('Esclusa',(2590,484,337),(1370,0,306),23),('Antena',(-2150,2100,514),(-521,180,486),20)]:
 if '--antena' in sys.argv and nom!='Antena':continue
 cam.location=pos(a);cam.data.lens=l
 apunta(cam,b)
 sc.render.filepath=str(D/(nom+'.png'))
 bpy.ops.render.render(write_still=True)
print('FARO_LUZ_OK')