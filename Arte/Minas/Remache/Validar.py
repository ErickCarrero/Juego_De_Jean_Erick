"""Validar mallas y encajes de Remache, sin modificar el archivo en disco."""
from pathlib import Path
import json,bpy,bmesh
import numpy as np
from math import sin,cos,pi,asin
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
D=Path(__file__).resolve().parent
assets=json.loads((D/'Maestras.json').read_text())
assert abs(bpy.context.scene.unit_settings.scale_length-.01)<.0001
objetos=bpy.data.objects
for name,meta in assets.items():
 o=objetos[name];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==meta['tris'] and o.scale==Vector((1,1,1))
 assert m.materials[0].name=='M_RM_'+meta['tag']
 assert all(t.area>1e-6 for t in m.loop_triangles),name
 uv=np.empty(2*len(m.loops),'f');m.uv_layers.active.data.foreach_get('uv',uv)
 assert np.isfinite(uv).all() and uv.min()>=0 and uv.max()<=1,name
 co=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',co)
 assert np.isfinite(co).all()
 x,y,z=co.reshape(-1,3).T
 bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
 bm.to_mesh(m);bm.free()
 m.calc_tangents()
 assert all(min(l.normal.length,l.tangent.length,l.bitangent.length)>.98 for l in m.loops),name
 print(name,meta['tris'])
for sufijo in ('Color','Normal','ORM','Luz'):
 im=bpy.data.images['T_RM_Patina_'+sufijo]
 assert im.packed_file and tuple(im.size)==(2048,2048)
# En CAD y en Unreal el eje del rotor queda a 57, la banda de rodadura a 70.
for s,nombre in [(-1,'RuedaI'),(1,'RuedaD')]:
 v=[v.co for v in objetos['SM_D_RM'+nombre].data.vertices]
 assert any(abs((v.x**2+v.z**2)**.5-21)<.2 and -v.y*s<13 for v in v)
 assert any(abs((v.x**2+v.z**2)**.5-21)<.2 and -v.y*s>13 for v in v)
 assert max(abs(v.y) for v in v)<23
 assert min(-v.y*s+57 for v in v)>60
carro=objetos['SM_D_RMCarro']
def tiene(p,t):
 x,y,z=p
 return any((v.co-Vector((x,-y,z))).length<=t for v in carro.data.vertices)
assert tiene((-91,24,93),17) and tiene((67,0,87),23)
# Seis puntos de apoyo de las muestras sobre el fondo.
for x in (-48,0,48):
 for y in (-24,24):
  hit,co,_,_=carro.ray_cast(Vector((x,-y,70)),Vector((0,0,-1)))
  assert hit and 48<co.z<51,(x,y,hit,co)
for parte in ('Deposito','Volquete','Tolva'):
 o=objetos['SM_D_RM'+parte]
 for x in [-30,30]:
  hit,p,_,_=o.ray_cast(Vector((x,0,233)),Vector((0,0,-1)))
  assert hit and 89<p.z<102
print('REMACHE_VALIDO',len(assets))
