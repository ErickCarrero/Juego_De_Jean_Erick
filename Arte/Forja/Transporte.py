"""Blender -b -P Transporte.py. Usa la geometría y el atlas original de Forja."""
import ast, bpy, json, math
from math import sin, cos, pi
from mathutils import Vector as V
from pathlib import Path

D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
mat=bpy.data.materials.new('M_Forja')
mat.use_nodes=True
tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(D/'T_Forja_Color.png'))
bs=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
mat.node_tree.links.new(tex.outputs[0],bs.inputs['Base Color'])
# Importar solo las primitivas sin generar ni sobrescribir los mapas de la tienda.
src=ast.parse((D/'Forja.py').read_text(encoding='utf-8-sig'))
src.body=[n for n in src.body if isinstance(n,ast.FunctionDef) and n.name in
          ('face','loft','rect','box','rod','lathe','disc','ring','save','plate','vent','piston')]
exec(compile(src,'Forja.py','exec'))
verts=[]; faces=[]; uvs=[]; assets={}

# Chasis bajo de seis casillas. El origen toca el suelo.
box((0,0,36),(154,108,11),0,7)
box((0,0,42),(146,101,5),8,4)
for x in (-48,0,48):
 for s in (-1,1):
  box((x,s*24,45),(46,46,2),5,5)
  for y in (5,43):box((x,s*y,46),(32,2,1),6,1)
for s in (-1,1):
 y=s*52
 box((0,y,58),(150,6,28),9,3)
 box((0,y,72),(156,8,6),7,2)
 box((0,y*1.065,58),(108,3,15),0,1)
 for i in range(-3,4):box((i*13,y*1.1,58),(8,2,7),12 if i%2 else 4,1)
 for x in (-72,72):box((x,y,53),(10,11,45),3,3)
 box((74*s,0,56),(6,97,25),5,2)
 box((74*s,0,69),(7,96,4),7,1)
 box((78*s,0,56),(3,55,7),13,1)
 piston((-68,s*37,42),(-106,s*32,99),4,9)
 rod((-106,s*32,99),(-106,s*15,99),5,10,12)
 for x in (-50,50):
  box((x,s*47,30),(21,11,23),7,2)
  rod((x,s*46,21),(x,s*62,21),5,3)
rod((-106,-18,99),(-106,18,99),3,7,12)
save('Carretilla')
# Rueda independiente, eje Y.
rod((0,-7,0),(0,7,0),21,10,24)
for s in (-1,1):
 rod((0,s*7,0),(0,s*9,0),16,8,24)
 ring((0,s*9,0),14,1.6,9,24,1)
 rod((0,s*9,0),(0,s*11,0),6,7,12)
 for i in range(6):
  a=i*pi/3
  rod((6*cos(a),s*9,6*sin(a)),(12*cos(a),s*9,12*sin(a)),1.6,4)
save('RuedaCarga')
# Marco abierto y hojas corredizas independientes.
box((0,0,479),(26,464,198),0,4)
for s in (-1,1):
 box((0,s*216,193),(52,32,386),2,4)
 box((-28,s*215,177),(8,15,322),9,2)
 box((-33,s*215,185),(3,5,243),13)
vent(-20,0,481,310,109)
plate(-27,0,393,343,54,5)
box((-34,0,393),(4,245,8),12)
save('MarcoAcceso')
box((0,0,189),(20,199,378),0,4)
plate(-13,0,182,187,341,8)
box((-20,0,184),(7,169,54),9,3)
for i in range(-2,3):box((-25,i*25,184),(4,11,39),10)
box((-21,-87,195),(9,10,244),13,2)
vent(-18,0,69,138,73)
for z in (123,263,305):box((-20,0,z),(4,142,7),7,1)
save('HojaAcceso')
(D/'Transporte.json').write_text(json.dumps(assets,indent=1))
for name,x,y in [('Carretilla',0,0),('RuedaCarga',50,57),('MarcoAcceso',350,0),('HojaAcceso',350,100)]:
 bpy.data.objects['SM_D_F9'+name].location=(x,y,0)
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Transporte.blend'))
