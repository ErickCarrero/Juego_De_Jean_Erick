"""Ejecutar sobre Faro.blend. Comprobar mallas de escenario y escala de la sala y gálibos del mobiliario."""
import bpy,numpy as np,json
from pathlib import Path
from mathutils.bvhtree import BVHTree
from mathutils import Vector
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
assert abs(bpy.context.scene.unit_settings.scale_length-.01)<1e-6
assert len(assets)==12
def volumen(centro,radio):
 # Un volumen convexo en cm. Aproximación a los huecos del equipo en Operaciones.py.
 puntos=[Vector((centro[0]+radio[0]*a,-centro[1]+radio[1]*b,centro[2]+radio[2]*c)) for a in (-1,1) for b in (-1,1) for c in (-1,1)]
 return BVHTree.FromPolygons(puntos,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)])
libres={
 'corredor':volumen((0,0,157),(2090,124,152)),
 'pasarela':volumen((-2180,1500,157),(122,1380,152)),
 'pantalla':volumen((0,-609,329),(318,3,177)),
 'contador':volumen((0,-603,136),(268,3,8)),
 'pulsador':volumen((0,-467,141),(31,31,15)),
}
def garganta(x,y):
 # La abertura útil de las aspas de Legado es circular, de 115 cm de radio.
 from math import sin,cos,tau
 n=40
 puntos=[Vector((x+t,-y+115*cos(tau*i/n),346+115*sin(tau*i/n))) for t in (-23,23) for i in range(n)]
 caras=[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
 return BVHTree.FromPolygons(puntos,caras+[tuple(range(n)),tuple(range(n,2*n))])
for lado in (-1,1):
 for y in [-520,532]:
  libres['turbina%d/%d'%(lado,y)]=garganta(lado*1337,y)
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
 assert m.uv_layers.active
 # El FBX triangula tapas convexas. Comprobar esa topología sin guardar en el editable.
 import bmesh
 bm=bmesh.new()
 bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
 bm.to_mesh(m)
 bm.free()
 assert m.uv_layers.active
 m.calc_tangents()
 fallos=sum(min(l.tangent.length,l.bitangent.length)<.98 for l in m.loops)
 print('Tangentes nulas',fallos)
 assert not fallos

 # Coordenadas locales en Blender, eje Y invertido al exportar.
 x,y,z=co.reshape(-1,3).T
 y=-y
 if name.endswith('Baliza'):
  assert z.min()>=-106 and z.max()<1210
 else:assert z.min()>-1 and z.max()<650,(name,z.min(),z.max())
 assert not ((abs(y)<124)&(z>5)&(z<310)).any(),name
 assert not ((abs(x)<320)&(z>148)&(z<510)&(y>-610)&(y<-599)).any(),name
 assert not ((x*x+(y+467)**2<43**2)&(z>125)&(z<159)).any(),name
 arbol=BVHTree.FromPolygons([v.co for v in m.vertices],[p.vertices[:] for p in m.polygons])
 for etiqueta,caja in libres.items():
  assert not arbol.overlap(caja),(name,etiqueta)
for t in ('Astillero','Lectura'):
 for mapa in ('Color','Luz','Normal','ORM'):
  assert bpy.data.images.get('T_FO_'+t+'_'+mapa)
for im in bpy.data.images:
 if im.name.startswith('T_FO_'):assert tuple(im.size)==(2048,2048) and im.packed_file
print('FARO_VALIDADO_OK')
