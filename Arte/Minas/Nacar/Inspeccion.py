"""Comparar superficie de la ruta en Nacar.blend con la malla que mantiene la colisión."""
from pathlib import Path
import bpy
from mathutils.bvhtree import BVHTree
D=Path(__file__).resolve().parent
with bpy.data.libraries.load(str(D.parent/'Minas.blend')) as (a,b):b.objects=['SM_M_Gruta']
def arbol(o):
 m=o.data
 m.calc_loop_triangles()
 return BVHTree.FromPolygons([v.co.copy() for v in m.vertices],[list(t.vertices) for t in m.loop_triangles],all_triangles=True)
antes=arbol(b.objects[0]);despues=arbol(bpy.data.objects['SM_M_NCLaja'])
deltas=[]
for y in (-120,0,120):
 for x in range(3800,9951,25):
  def suelo(tree):
   hit=tree.ray_cast((x,y,-485),(0,0,-1),305)[0]
   assert hit,(x,y)
   return hit.z
  deltas.append(abs(suelo(antes)-suelo(despues)))
print('Muestras',len(deltas),'desnivel máximo en cm',max(deltas),'media',sum(deltas)/len(deltas))
assert len(deltas)==741 and max(deltas)<.1
print('NACAR_RUTA_OK')
