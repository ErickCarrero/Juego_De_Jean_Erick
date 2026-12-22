import bpy as b, math, sys, pathlib
out=pathlib.Path(sys.argv[-1])
b.ops.wm.read_factory_settings(use_empty=True)
mats=[]
for name,c in [('Azul',(.035,.095,.17)),('Acero',(.46,.61,.68)),('Cobre',(.94,.24,.045)),('Vidrio',(.009,.022,.047)),('Luz',(.08,.94,.82)),('Fuego',(1,.38,.04))]:
 m=b.data.materials.new(name)
 m.diffuse_color=(*c,1)
 mats.append(m)
def piece(p,d,i,r=1.5,kind=0):
 if kind==0:b.ops.mesh.primitive_cube_add(size=1)
 elif kind==1:b.ops.mesh.primitive_cylinder_add(vertices=32,radius=.5,depth=1)
 else:b.ops.mesh.primitive_torus_add(major_radius=.46,minor_radius=.04,major_segments=36,minor_segments=8)
 o=b.context.object
 o.location=p
 o.scale=d
 b.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if kind==1 and p[0]<-50:o.rotation_euler.y=math.pi/2
 o.data.materials.append(mats[i])
 if r and kind!=2:
  mod=o.modifiers.new('Bisel','BEVEL')
  mod.width=r
  mod.segments=2
  b.ops.object.modifier_apply(modifier=mod.name)
piece((0,0,51),(110,260,98),0,5)
piece((0,0,10),(114,262,9),2)
piece((0,0,101),(117,267,8),1)
piece((0,0,106),(97,239,3),3)
piece((49,0,156),(8,262,103),0)
for s in (-1,1):
 y=s*64
 piece((-56,y,46),(5,118,55),1)
 piece((-59,y,46),(3,105,43),3)
 piece((-64,y,70),(6,94,6),1)
 for j in (-1,0,1):
  piece((-59,y+30*j,88),(14,14,8),2,1,1)
  piece((-64,y+30*j,88),(2,3,8),4,.3)
 for x in (-25,21):
  for a in (28,40):piece((x,y,109),(a,a,24),5,0,2)
 piece((10,y,126),(54,54,31),1,3,1)
 piece((10,y,140),(55,55,33),2,0,2)
 piece((10,y,142),(53,53,4),0,1,1)
 piece((10,y,147),(13,13,9),3,1,1)
 for j in (-1,1):piece((10,y+j*30,132),(17,13,6),3)
piece((12,0,380),(80,146,220),1,5)
piece((0,0,298),(135,289,48),0,6)
piece((0,0,282),(137,290,8),2)
piece((-61,0,274),(6,254,5),4)
for y in range(-120,121,10):piece((-68,y,305),(4,6,19),3,.5)
b.ops.object.select_all(action='SELECT')
b.ops.object.join()
b.context.scene.cursor.location=(0,0,0)
b.ops.object.origin_set(type='ORIGIN_CURSOR')
b.ops.object.transform_apply(location=True,rotation=True,scale=True)
b.context.object.name='SM_Fogon'
b.ops.object.mode_set(mode='EDIT')
b.ops.mesh.select_all(action='SELECT')
b.ops.uv.smart_project(island_margin=.003)
b.ops.object.mode_set(mode='OBJECT')
b.context.scene.unit_settings.scale_length=.01
b.ops.wm.save_as_mainfile(filepath=str(out/'Fogon.blend'))
b.ops.export_scene.fbx(filepath=str(out/'SM_Fogon.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',add_leaf_bones=False)
