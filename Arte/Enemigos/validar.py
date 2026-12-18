"""Verificar Fauna.blend sin guardar cambios en la escena."""
import bpy as b,json,math,bmesh
from pathlib import Path
s=b.context.scene
assert abs(s.unit_settings.scale_length-.01)<1e-7
assert all(i.packed_file and tuple(i.size)==(2048,2048) for i in b.data.images if i.name.startswith('T_Fauna_'))
assert len([i for i in b.data.images if i.name.startswith('T_Fauna_')])==4
catalog={}
for name in ['Acechador','Fundidor','Polilla','Escoria','Aguja','Aturdimiento','Savia','Chispas','Polvo']:
 ob=s.objects[name];me=ob.data;me.calc_loop_triangles();n=len(me.loop_triangles)
 bm=bmesh.new();bm.from_mesh(me);bad=sum(not e.is_manifold for e in bm.edges);bm.free()
 assert bad==0,(name,'bordes',bad)
 assert all(p.normal.length>.99 and p.area>0 for p in me.polygons),name
 assert all(0<=x<=1 for q in me.uv_layers.active.data for x in q.uv),name
 if name in ['Acechador','Fundidor','Polilla']:
  assert 15000<=n<=30000 and 90<ob.dimensions.z<170,(name,n,ob.dimensions)
  rig=ob.find_armature();assert rig and all(g.name in rig.data.bones for g in ob.vertex_groups)
  assert all(abs(1-sum(g.weight for g in v.groups))<.0001 for v in me.vertices)
  assert all(p.head_local!=p.tail_local for p in rig.data.bones)
  assert min(v.co.z for v in me.vertices)>-1
 else:assert 100<=n<801
 catalog[name]=[n,[round(d,2) for d in ob.dimensions]]
print('FAUNA_OK',catalog)
if '--catalogo' in __import__('sys').argv:
 Path(b.data.filepath).with_name('Mallas.json').write_text(json.dumps(catalog,indent=2)+'\n')
