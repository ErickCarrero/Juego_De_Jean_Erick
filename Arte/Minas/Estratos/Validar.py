"""Ejecutar sobre Estratos.blend. Medir suelo y distancias de las dos rutas."""
import bpy,numpy as np,json
from pathlib import Path
from mathutils.bvhtree import BVHTree
from mathutils import Vector
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
trees={}
for name,entry in assets.items():
 o=bpy.data.objects[name];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==entry['tris']
 a=np.empty(2*len(m.loops),'f');m.uv_layers.active.data.foreach_get('uv',a)
 assert np.isfinite(a).all()
 co=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',co)
 assert np.isfinite(co).all()
 print(name,'triangulos',len(m.loop_triangles),'caras minimas',sum(t.area<.001 for t in m.loop_triangles))
 if entry['tag']=='Piso':
  print('Altura suelo',min(co[2::3]),max(co[2::3]))
  assert min(co[2::3])>0 and max(co[2::3])<2.5
 if entry['tag'] in ['Risco','Colonia']:
  trees[entry['tag']]=BVHTree.FromObject(o,bpy.context.evaluated_depsgraph_get())
minimos=[]
for sign in [-1,1]:
 route=[(0,0),(420,1050),(960,1380),(1950,1360),(3350,1270),(4490,1410),(5370,1320),(6210,610),(7660,0),(9200,0)]
 for key,tree in trees.items():
  samples=[]
  for a,b in zip(route,route[1:]):
   for t in np.linspace(0,1,51):
    x,y=np.array(a)*(1-t)+np.array(b)*t
    for z in (52,100,155):
     dist=tree.find_nearest(Vector((x,-sign*y,z)))[3]
     samples.append((round(dist,1),int(x),int(sign*y),z))
  print(key,sign,'distancia minima cm',min(samples),'a menos de 45 cm',sum(s[0]<45 for s in samples))
  minimos.append(min(samples)[0])
assert min(minimos)>45
print('RUTAS_ESTRATOS_OK')
