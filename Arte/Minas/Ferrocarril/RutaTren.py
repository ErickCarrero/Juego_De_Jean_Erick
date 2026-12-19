import bpy,sys
from pathlib import Path
p=Path(sys.argv[-1])
with bpy.data.libraries.load(str(p/'Ferrocarril.blend')) as (a,b):
 b.objects=['SM_M_Frentes','SM_M_Socavon','SM_M_Tolvas']
for ob in b.objects:bpy.context.scene.collection.objects.link(ob)
s=(Path(bpy.data.filepath).parent/'ComprobarRuta.py').read_text(encoding='utf-8-sig')
exec(s.replace('"SM_M_Explanada",','"SM_M_Frentes","SM_M_Socavon","SM_M_Tolvas","SM_M_Explanada",'))
assert not comprobar('Paso central',[(x,-167,0) for x in range(4700,10700,15)])


for y in (2140,2560):
 assert not comprobar('Socavón',[(x,y,0) for x in range(-12100,-8700,15)])
for o in b.objects:
 t=BVHTree.FromObject(o,graph)
 for x in range(-7000,-4900,125):
  for z in range(220,3900,140):
   eye=Vector((-8270,-3800,490))
   r=Vector((x,0,z))-eye
   assert t.ray_cast(eye,r.normalized(),r.length)[0] is None,(x,z,o.name)
print('ATERRIZAJE_LIBRE')
