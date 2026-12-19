"""Blender 5.3 - usa el atlas y el exportador de Minas. +X frente del foco."""
import sys
from pathlib import Path
D=Path(__file__).resolve().parent
if (D/'Guardia.blend').exists() and '--regenerar' not in sys.argv:
 raise RuntimeError('Haz una copia de las ediciones manuales antes de usar --regenerar')
base=D.parent
src=(base/'Sima.py').read_text(encoding='utf8')
def suavizar(m):
 import bmesh
 bm=bmesh.new();bm.from_mesh(m);bm.normal_update()
 for face in bm.faces:face.smooth=True
 for edge in bm.edges:edge.smooth=edge.calc_face_angle(3.14)<.77
 bm.to_mesh(m);bm.free();m.update()
exec(src[:src.index("util('Abandono")].replace("D/'T_Minas","base/'T_Minas").replace("D/filename","base/filename").replace("exec(src[src.index(a):src.index(b,src.index(a))],globals())","exec(src[src.index(a):src.index(b,src.index(a))].replace('m.calc_loop_triangles()', 'suavizar(m); m.calc_loop_triangles()'),globals())"))
# Tubos con perfiles torneados, jaula curvada y racores.
def tubo(pts,r,c,n=6):
 pts=list(map(V,pts)); rings=[]
 for i,p in enumerate(pts):
  axis=(pts[min(i+1,len(pts)-1)]-pts[max(0,i-1)]).normalized()
  u=axis.orthogonal().normalized() if not i else (u-axis*u.dot(axis)).normalized()
  v=axis.cross(u)
  rings.append([p+r*(u*cos(2*pi*j/n)+v*sin(2*pi*j/n)) for j in range(n)])
 loft(rings,c)
def eje(perfil,c,n=24):
 with con(T(pitch=-90)):lathe((0,0,0),[(r,x) for x,r in perfil],c,n)
def rueda(y,z,r,c):
 rod((0,y-1,z),(0,y+1,z),r,c,16)
for i in range(3):
 with con(T(yaw=120*i+23)):
  lathe((45,0,0),[(8,0),(8,3),(7,4),(5,5),(4,7)],0,12)
  rod((45,0,6),(13,0,63),2.6,5,10)
  rod((44,0,7),(36,0,21),3.35,4,10)
  rod((31,0,31),(9,0,71),4.3,7,12)
  for x,z in ((29,35),(12,65)):
   rod((x+1,0,z-2),(x-1,0,z+2),4.85,5,12)
  rod((30,0,33),(31,0,31),4.8,3,12)
  rod((30,-6,33),(30,6,33),2.1,4)
  rod((9,-6,70),(9,6,70),4.6,4,12)
  rod((9,-7,70),(9,7,70),2.25,5,6)
  for s in [-1,1]:
   rod((0,s*3,24),(30,s*4,33),1.25,5,6)
lathe((0,0,0),[(4,18),(5,20),(5,56),(6,61),(12,65),(12,74),(10,77),(6,78),(6,87),(10,89),(10,94)],5,16)
for h,r in ((25,6),(64,10),(75,12),(86,9)):disc((0,0,h),r,3,4,16)
disc((0,0,70),12.6,5,3,16)
tubo([(0,-29,120),(0,-29,99),(0,-28,95),(0,-25,93),(0,-20,92),(0,20,92),(0,25,93),(0,28,95),(0,29,99),(0,29,120)],3.4,5,10)
for s in [-1,1]:
 for a,b,r,c,n in [(20,28,8,4,16),(26,32,7,5,16),(32,34,5.8,3,16),(34,36,3.9,0,6),(36,37,2,5,10)]:
  rod((0,s*a,120),(0,s*b,120),r,c,n)
with con(T((0,0,120),pitch=-12)):
 eje([(-40,6),(-37,11),(-34,15),(-31,17),(-24,20),(-18,21),(-10,21.4),(4,21.8),(9,23),(13,24)],4)
 eje([(-27,19),(-23,20.7),(-15,21.6),(-5,22),(5,22.6),(10,24)],7)
 for x,r in [(-33,16.5),(-29,18.7),(-24,21),(-16,22.3),(6,23.6)]:
  eje([(x-1,r-.65),(x-.6,r),(x+.6,r),(x+1,r-.65)],5)
 eje([(8,23),(9,24.6),(13,25),(15,24.5),(17,22),(17,19.5),(16,19)],5,32)
 eje([(15,23.9),(16,23.7),(17.45,22),(17.45,20.4)],4,32)
 eje([(17,20),(18,18),(19.5,15),(20.3,11),(21,6),(21.2,2)],14,32)
 for i in range(12):
  with con(T(roll=i*30)):
   rod((16,21,0),(18,21,0),1,5,6)
   if i%3:rod((-13,21.6,0),(4,22.5,0),1.2,4,6)
 for r in (-14,-7,0,7,14):
  h=sqrt(21.8**2-r*r)
  pts=[(17.4+7.6*(1-(r*r+(h*j/4)**2)/480),r,h*j/4) for j in range(-4,5)]
  tubo(pts,.58,5,6)
  if abs(r)!=7:tubo([(x+.84,z,y) for x,y,z in pts],.63,5,6)
 tubo([(-21,0,20),(-20,0,26),(-17,0,29),(-13,0,30),(0,0,30),(3,0,28),(4,0,21)],1.8,5,8)
 rod((-14,0,30),(-2,0,30),2.35,0,10)
 for j in range(5):rod((-40-j*1.3,0,0),(-41-j*1.3,0,0),5-j*.5,0,10)
tubo([(-41,0,129),(-47,0,130),(-51,0,128),(-54,0,124),(-57,0,116),(-58,2,98),(-56,10,68),(-53,13,30),(-54,14,15),(-58,15,7),(-66,16,4),(-74,17,3),(-85,23,3),(-96,35,3),(-103,39,3),(-111,40,3),(-123,36,3)],1.32,0,8)
with con(T((13,65,2),-32)):
 lathe((0,0,0),[(15,0),(17,4),(16.5,10),(15,14),(12,17),(9,19),(6,20),(2,20.8)],7,20)
 lathe((2,0,0),[(18,1),(19,2),(19,3),(16,5)],4,20)
 disc((0,0,7),17,3,5,20)
 tubo([(-15,0,9),(-12,0,15),(-7,0,20),(0,0,21),(7,0,20),(12,0,15),(15,0,9)],1.5,4,8)
 with con(T((16,0,9))):
  eje([(-2,5),(2,5),(3,4)],5,12)
  eje([(3,3.7),(4,3)],8,12)
save('Guardia',False)
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
tex.image.pack()
bs=nt.nodes.get('Principled BSDF')
for suffix in ['Luz','ORM']:
 q=nt.nodes.new('ShaderNodeTexImage')
 q.image=bpy.data.images.load(str(base/('T_Minas_'+suffix+'.png')))
 q.image.pack()
 if suffix=='Luz':
  nt.links.new(q.outputs[0],bs.inputs['Emission Color']);bs.inputs['Emission Strength'].default_value=3
 else:
  q.image.colorspace_settings.name='Non-Color'
  sep=nt.nodes.new('ShaderNodeSeparateColor');nt.links.new(q.outputs[0],sep.inputs[0])
  nt.links.new(sep.outputs[1],bs.inputs['Roughness']);nt.links.new(sep.outputs[2],bs.inputs['Metallic'])
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Guardia.blend'),compress=True)
# Estudio temporal
sc.render.engine='CYCLES'
sc.cycles.samples=10
bpy.ops.mesh.primitive_plane_add(size=2400)
suelo=bpy.data.materials.new('Pizarra');suelo.diffuse_color=(.024,.044,.064,1);bpy.context.object.data.materials.append(suelo)
bpy.ops.object.light_add(type='POINT',location=(35,0,111));o=bpy.context.object;o.data.energy=19000;o.data.color=(1,.41,.1);o.data.shadow_soft_size=10
sc.render.resolution_x=800;sc.render.resolution_y=700;sc.render.resolution_percentage=100
sc.world=bpy.data.worlds.new('Estudio');sc.world.color=(.083,.117,.165)
for xyz,color in [((166,-146,310),(1,.78,.52)),((-160,135,220),(.42,.73,1)),((80,150,110),(.63,.82,1))]:
 bpy.ops.object.light_add(type='AREA',location=xyz)
 o=bpy.context.object;o.data.energy=750000;o.data.shape='DISK';o.data.size=145;o.data.color=color
 o.rotation_euler=(V((0,0,77))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(345,224,190))
sc.camera=bpy.context.object;sc.camera.data.type='ORTHO';sc.camera.data.ortho_scale=200
sc.camera.rotation_euler=(V((-23,-18,67))-sc.camera.location).to_track_quat('-Z','Y').to_euler()
sc.render.filepath=str(D/'Estudio.png')
bpy.ops.render.render(write_still=True)