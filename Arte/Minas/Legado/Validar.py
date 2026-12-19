"""Ejecutar sobre Legado.blend. Comprobar mallas de escenario y holgura de la entrada."""
import bpy,numpy as np,json
from pathlib import Path
from mathutils.bvhtree import BVHTree
from mathutils import Vector
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
for name,entry in assets.items():
 o=bpy.data.objects[name];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==entry['tris']
 a=np.empty(2*len(m.loops),'f');m.uv_layers.active.data.foreach_get('uv',a)
 assert np.isfinite(a).all()
 co=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',co)
 assert np.isfinite(co).all()
 print(name,'triangulos',len(m.loop_triangles),'caras minimas',sum(t.area<.001 for t in m.loop_triangles))

 assert o.matrix_world.is_identity
 assert np.max(abs(co))<60000
 normas=np.empty(3*len(m.polygons),'f');m.polygons.foreach_get('normal',normas)
 assert np.isfinite(normas).all()
 if entry['tag'] in ('Distrito','Torre','Cantera','Estria'):
  m.calc_tangents()
  fallos=sum(min(l.tangent.length,l.bitangent.length)<.98 for l in m.loops)
  print('Tangentes nulas',fallos)
  assert not fallos
 if entry['tag']=='Maquina':
  tree=BVHTree.FromPolygons([v.co for v in m.vertices],[p.vertices[:] for p in m.polygons])
  for x0,z in [(1420,0),(13320,-3000)]:
   for x in range(x0,x0+1400,40):
    for y in range(-450,451,90):
     assert not tree.ray_cast(Vector((x,y,z)),Vector((0,0,1)),330)[0]
print('LEGADO_VALIDADO_OK')
