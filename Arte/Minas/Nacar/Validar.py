"""Ejecutar sobre Nacar.blend. Comprobar mallas de escenario y orientacion y escala de la gruta."""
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
 assert not any(t.area<.001 for t in m.loop_triangles)
 if entry['tag']!='Nido':
  m.calc_tangents()
  fallos=sum(min(l.tangent.length,l.bitangent.length)<.98 for l in m.loops)
  print('Tangentes nulas',fallos)
  assert not fallos
 if name.endswith(('Sombreros','Costillas','Leviatan','Geoda')):
  assert not any(3820<v.co.x<10450 and -600<v.co.y<820 and -646<v.co.z<-420 for v in m.vertices)
 if name.endswith('Geoda'):
  assert not any(9940<v.co.x<11300 and abs(v.co.y)<375 and -665<v.co.z<259 for v in m.vertices)
for im in bpy.data.images:
 if im.name.startswith('T_NC_'):assert tuple(im.size)==(2048,2048) and im.packed_file
print('NACAR_VALIDADO_OK')
