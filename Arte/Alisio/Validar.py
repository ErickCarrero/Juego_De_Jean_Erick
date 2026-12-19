"""Validar mallas y encajes de Alisio, sin modificar el archivo en disco."""
from pathlib import Path
import json,bpy,bmesh
import numpy as np
from math import sin,cos,pi,asin
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
assert abs(bpy.context.scene.unit_settings.scale_length-.01)<.0001
objetos=bpy.data.objects
for name,meta in assets.items():
 o=objetos[name];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==meta['tris'] and o.scale==Vector((1,1,1))
 assert m.materials[0].name=='M_AL_'+meta['tag']
 assert all(t.area>1e-6 for t in m.loop_triangles),name
 uv=np.empty(2*len(m.loops),'f');m.uv_layers.active.data.foreach_get('uv',uv)
 assert np.isfinite(uv).all() and uv.min()>=0 and uv.max()<=1,name
 co=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',co)
 assert np.isfinite(co).all()
 x,y,z=co.reshape(-1,3).T
 if meta['tag'] in ('Carenado','Visor'):
  assert abs(y).max()<906 and x.min()>-1160 and x.max()<1250 and z.min()>=-170.1 and z.max()<715,name
 if name.endswith('Apoyos'):assert abs(z.min()+170)<.01
 if name.endswith('Portalon'):assert abs(x.min()+500)<.01 and x.max()<=0 and abs(y).max()<197
 if name.endswith('Darsena'):assert abs(z.max()-13.21)<.01 and abs(x).max()<1160
 if name.endswith('Cielo'):assert abs(x).max()<12900 and abs(y).max()<7400 and abs(z).max()<7400
 bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
 bm.to_mesh(m);bm.free()
 m.calc_tangents()
 assert all(min(l.normal.length,l.tangent.length,l.bitangent.length)>.98 for l in m.loops),name
 print(name,meta['tris'])
for tag in ('Carenado','Visor','Darsena','Profundo','Plasma'):
 for mapa in (['Luz'] if tag in ('Profundo','Plasma') else ['Color','Normal','ORM','Luz']):
  im=bpy.data.images.get('T_AL_'+tag+'_'+mapa)
  assert im and im.packed_file and tuple(im.size)==({'Visor':(1024,1024),'Plasma':(512,512)}.get(tag,(2048,2048)))
def arbol(name,mat=Matrix.Identity(4)):
 m=objetos['SM_D_AL'+name].data
 return BVHTree.FromPolygons([mat@v.co for v in m.vertices],[p.vertices[:] for p in m.polygons])
# La bisagra es la única unión permitida. Se descartan sus primeros 35 cm.
esc=arbol('Esclusa')
m=objetos['SM_D_ALPortalon'].data
tramo=[p.vertices[:] for p in m.polygons if all(m.vertices[i].co.x<-35 for i in p.vertices)]
for k in range(31):
 ang=-pi/2+(pi/2+asin(.34))*k/30
 M=Matrix.Translation((-1050,0,0))@Matrix.Rotation(-ang,4,'Y')
 r=BVHTree.FromPolygons([M@v.co for v in m.vertices],tramo)
 assert not esc.overlap(r),('portalón',k,len(esc.overlap(r)))
assert abs((M@Vector((-500,0,0))).z+170)<.01
print('ALISIO_VALIDADO_OK')
