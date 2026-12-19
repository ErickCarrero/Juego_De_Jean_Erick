"""Revisión con iluminación de estudio. No se guarda sobre el editable."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
D=Path(__file__).resolve().parent
sc=bpy.context.scene
# Revisar también el modelo de juego, no solo la malla de alta.
if '--juego' in sys.argv:
 import json
 info=json.loads((D/'Maestras.json').read_text())
 for o in sc.objects:
  if o.type!='MESH':continue
  n=info[o.name.split('.')[0]]['tris']
  tope=784 if 'Rueda' in o.name else 2980
  mod=o.modifiers.new('LOD0','DECIMATE')
  mod.ratio=min(1,tope/n);mod.use_collapse_triangulate=True
sc.render.engine='CYCLES';sc.cycles.samples=10
sc.cycles.use_denoising=True
sc.render.resolution_percentage=100;sc.render.resolution_x=1200;sc.render.resolution_y=740
sc.world=bpy.data.worlds.new('Mineral');sc.world.color=(.16,.20,.28)
def pos(p):return Vector((p[0],-p[1],p[2]))
def apunta(o,p):o.rotation_euler=(pos(p)-o.location).to_track_quat('-Z','Y').to_euler()
def luz(a,c,w,t):
 bpy.ops.object.light_add(type='AREA',location=pos(a))
 l=bpy.context.object;l.data.energy=w;l.data.color=c;l.data.shape='DISK';l.data.size=t
 apunta(l,(0,150,60))
luz((310,-460,700),(.95,.82,.67),8.4e6,660)
luz((170,679,518),(.53,.74,1),1.08e7,535)
luz((-510,-210,371),(.77,.86,1),5.1e6,426)
luz((60,-370,135),(.52,.81,1),.73e6,330)
bpy.ops.mesh.primitive_plane_add(size=8000,location=(0,0,-2))
mat=bpy.data.materials.new('Estudio');mat.diffuse_color=(.035,.055,.065,1)
bpy.context.object.data.materials.append(mat)
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.clip_end=31000
tomas=[('Mango',(-272,-316,221),(-7,0,45),52),('Frente',(307,273,160),(4,0,47),52),
 ('Perfil',(0,-438,117),(0,0,49),62),('Depositos',(274,-1050,576),(0,370,87),47),
 ('Rescate',(-650,50,274),(-330,405,89),46)]
for nom,a,b,l in tomas:
 if '--' in sys.argv and nom not in sys.argv[sys.argv.index('--')+1:]:continue
 for o in bpy.data.objects:
  if o.type=='MESH' and o.name.startswith('SM_D_RM'):
   o.hide_render='Cierre' in o.name or 'Cuna' in o.name or ((nom in ('Depositos','Rescate')) != (o.location.y < -250))
 cam.location=pos(a);cam.data.lens=l;apunta(cam,b)
 sc.render.filepath=str(D/(nom+('Juego' if '--juego' in sys.argv else '')+'.png'))
 bpy.ops.render.render(write_still=True)
print('REMACHE_LUZ_OK')
