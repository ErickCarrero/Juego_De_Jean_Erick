"""Comprobar los FBX de Brújula desde su escena editable. No guardar sobre el original."""
import bpy,bmesh,json,numpy as np
from mathutils.bvhtree import BVHTree
from pathlib import Path
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
assert abs(bpy.context.scene.unit_settings.scale_length-.01)<1e-6
assert Path(bpy.data.filepath).resolve()==D/'Brujula.blend'
def caja(centro,r):
 x,y,z=centro;u,v,w=r
 puntos=[(x+a*u,-y-b*v,z+c*w) for a in [-1,1] for b in [-1,1] for c in [-1,1]]
 return BVHTree.FromPolygons(puntos,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)])
libres={
 'terminal':caja((657,0,235),(1,116,48)),
 'planeta':caja((-150,0,175),(55,55,56)),
 'rampa':caja((232,0,204),(132,126,118)),
 'escotilla':caja((-622,0,134),(144,92,123))
}
for signo in [-1,1]:
 libres['paso'+str(signo)]=caja((-245,signo*162,122),(380,45,116))
 libres['lateral'+str(signo)]=caja((227,signo*162,180),(90,45,95))
for i in range(6):
 libres['bahia'+str(i)]=caja((388+82*i,-388,172),(28,23,54))
 libres['carga'+str(i)]=caja((-400+(i%3-1)*125,-363,92+100*(i//3)),(47,27,38))
for name,entry in assets.items():
 o=bpy.data.objects[name];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==entry['tris'] and o.matrix_world.is_identity
 a=np.empty(2*len(m.loops),'f');m.uv_layers.active.data.foreach_get('uv',a)
 assert np.isfinite(a).all()
 co=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',co)
 assert np.isfinite(co).all() and abs(co).max()<940
 assert not any(t.area<.0001 for t in m.loop_triangles),name
 x,y,z=co.reshape(-1,3).T
 assert z.min()>-2 and z.max()<432,(name,z.min(),z.max())
 if name.endswith('Traje'):
  assert entry['tris']<30000 and entry['tris']>15000
  assert np.hypot(x+430,y+310).max()<78 and z.min()>=27 and z.max()<273
 bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
 bm.to_mesh(m);bm.free()
 m.calc_tangents()
 assert all(min(l.normal.length,l.tangent.length,l.bitangent.length)>.98 for l in m.loops),name
 arbol=BVHTree.FromPolygons([v.co for v in m.vertices],[p.vertices[:] for p in m.polygons])
 for etiqueta,volumen in libres.items():
  assert not arbol.overlap(volumen),(name,etiqueta)
 print(name,'triangulos',entry['tris'])
for tag in ('Calafate','Bitacora','Ceramica'):
 for mapa in ('Color','Normal','ORM','Luz'):
  im=bpy.data.images.get('T_BJ_'+tag+'_'+mapa)
  assert im and tuple(im.size)==(2048,2048) and im.packed_file
print('BRUJULA_VALIDADO_OK')