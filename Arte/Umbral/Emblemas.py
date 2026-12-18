"""Blender -b -P Emblemas.py -- carpeta_nueva"""
import bpy as b,sys,math as m
from pathlib import Path
dest=Path(sys.argv[-1])
dest.mkdir(exist_ok=True,parents=True)
assert not (dest/'Emblemas.blend').exists(), 'Usa otra carpeta para conservar ediciones'
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=5
s.cycles.use_denoising=False
s.render.resolution_x=s.render.resolution_y=256
s.render.resolution_percentage=100
s.render.film_transparent=True
s.view_settings.view_transform='Standard'
b.ops.object.camera_add(location=(0,0,300))
cam=s.camera=b.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=100
dark,plum,v,pink,ice,w,gold,blue='100c25 331858 9451fa ff70db b0edff fff7ff ffd180 539bfe'.split()
def paint(c):
 if c in b.data.materials:return b.data.materials[c]
 mat=b.data.materials.new(c)
 mat.use_nodes=True
 n=mat.node_tree.nodes.new('ShaderNodeEmission')
 mat.diffuse_color=n.inputs[0].default_value=[(x/255)**2.2 for x in bytes.fromhex(c)]+[1]
 mat.node_tree.links.new(n.outputs[0],mat.node_tree.nodes['Material Output'].inputs[0])
 return mat
def poly(c,*pts):
 global z
 z+=.25
 me=b.data.meshes.new(c)
 me.from_pydata([(dx+x,y,z) for x,y in pts],[],[list(range(len(pts)))])
 ob=b.data.objects.new(c,me)
 group.objects.link(ob)
 me.materials.append(paint(c))
 ob.modifiers.new('Relieve','SOLIDIFY').thickness=.07
def disk(c,x,y,r):
 poly(c,*[(x+r*m.cos(i*m.pi/24),y+r*m.sin(i*m.pi/24)) for i in range(48)])
def arc(c,x,y,r,start,end,t):
 def pt(i,d):a=m.radians(start+(end-start)*i/44);return x+d*m.cos(a),y+d*m.sin(a)
 poly(c,*[pt(i,r) for i in range(45)],*[pt(i,r-t*(1-i/45)) for i in reversed(range(45))])
def spark(c,x,y,r):
 poly(c,(x-r,y),(x-2,y+2),(x,y+r*1.4),(x+2,y+2),(x+r,y),(x+2,y-2),(x,y-r*1.4),(x-2,y-2))
def weapon(x,y,angle,size,accent,arrow=False):
 a=m.radians(angle)
 def p(c,*pts):
  poly(c,*[(x+size*(i*m.cos(a)-j*m.sin(a)),y+size*(j*m.cos(a)+i*m.sin(a))) for i,j in pts])
 if arrow:
  p(dark,(-51,0),(-43,13),(-25,5),(13,5),(6,19),(53,0),(6,-19),(13,-5),(-25,-5),(-43,-13))
  p(accent,(-50,0),(-41,10),(-25,3),(19,3),(12,14),(49,0),(12,-14),(19,-3),(-25,-3),(-41,-10))
  p(w,(-44,0),(-30,3),(19,3),(12,14),(49,0))
 else:
  p(dark,(-47,6),(-24,6),(-30,21),(-14,13),(-11,9),(17,12),(52,0),(14,-12),(-11,-9),(-14,-13),(-30,-21),(-24,-6),(-47,-6))
  p(ice,(-44,4),(-18,4),(-18,-4),(-44,-4))
  p(accent,(-16,6),(18,9),(48,0),(12,-9),(-16,-6))
  p(w,(-16,6),(18,9),(48,0),(-16,0))
  p(gold,(-26,16),(-15,10),(-15,-10),(-26,-16),(-21,0))
  p(plum,(-19,5),(-14,0),(-19,-5),(-24,0))
names='Arco Daga Guardia Rodar Paso Corona Picada'.split()
for i,name in enumerate(names):
 dx=i*120
 z=0
 group=b.data.collections.new(name)
 s.collection.children.link(group)
 poly(dark,(-50,-50),(50,-50),(50,50),(-50,50))
 disk(plum,0,0,47)
 for j in (-35,-26,16,34):
  poly('522788',(-50,j-13),(50,j+10),(50,j+15))
 arc(v,0,0,46,120,345,2)
 if i==0:
  poly(ice,(-43,23),(-32,-34),(24,-43),(-36,-38))
  arc(pink,-18,-18,48,-31,121,10)
  arc(w,-18,-18,48,121,-31,6)
  weapon(0,0,45,1.19,pink,True)
 elif i==1:
  arc(pink,6,3,41,174,359,14)
  arc(w,6,3,41,206,360,4)
  weapon(0,3,38,1.13,v)
  spark(ice,-28,25,9)
 elif i==2:
  for x,y,r in [(28,19,15),(14,30,12),(5,16,10),(20,9,11)]:
   disk(w,x,y,r);disk(ice,x+1,y-4,r*.81)
  disk(w,-8,-11,30);disk(v,-8,-11,26);disk(dark,-4,-15,22)
  poly(gold,(-7,15),(4,25),(13,14),(2,5))
  spark(pink,-9,-11,13)
 elif i==3:
  arc(blue,0,0,44,-90,203,15)
  arc(ice,0,0,44,91,325,8)
  disk(w,15,12,9)
  poly(w,(-31,3),(-11,21),(3,15),(11,-3),(-6,-13),(9,-20),(32,-8),(14,-29),(-14,-24),(-23,-11),(-6,1),(-10,10))
  poly(ice,(-43,-10),(-18,7),(-13,5))
 elif i==4:
  for j in (-1,1):weapon(2,24*j,24*j,.79,pink)
  weapon(3,0,0,.92,v)
 elif i==5:
  for j in (-1,1):weapon(29*j,6,-103,.74,pink)
  weapon(0,0,-103,1,gold)
  spark(pink,21,-30,8)
 elif i==6:
  for j in range(9):
   a=j*.698
   poly(gold,(13,-21),(22,-17),(max(-45,min(46,20+38*m.cos(a))),max(-46,-20+38*m.sin(a))))
  disk(pink,21,-20,15)
  spark(w,21,-20,15)
  weapon(-7,8,-45,1.04,blue,True)
 cam.location.x=dx
 cam.keyframe_insert(data_path='location',frame=i+1)
 s.frame_set(i+1)
 s.render.filepath=str(dest/('T_Hab_U_'+name+'.png'))
 b.ops.render.render(write_still=True)
s.frame_end=7
s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=str(dest/'Emblemas.blend'),compress=True)
