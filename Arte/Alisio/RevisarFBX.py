"""Importación de vuelta en una escena de prueba. Ejecutar en Blender con -b y sin abrir el editable."""
import bpy,json
from pathlib import Path
d=Path(__file__).resolve().parent
if bpy.data.filepath:raise RuntimeError('Usar una sesión de Blender sin archivo abierto')
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=1.0
def medir(p):
 bpy.ops.object.select_all(action='DESELECT')
 bpy.ops.wm.fbx_import(filepath=str(p))
 objs=[o for o in bpy.context.selected_objects if o.type=='MESH']
 assert len(objs)==1,(p,len(objs))
 o=objs[0];m=o.data;m.calc_loop_triangles()
 # El importador nativo lee metros. Medir en centímetros.
 vs=[(o.matrix_world@v.co)*100 for v in m.vertices]
 return [min(v[i] for v in vs) for i in range(3)]+[max(v[i] for v in vs) for i in range(3)],len(m.loop_triangles)
mallas=json.loads((d/'Mallas.json').read_text())
detalles=json.loads((d/'Detalle.json').read_text())
for nombre,meta in mallas.items():
 a,n=medir(d/(nombre+'.fbx'))
 assert n==meta['tris'],(nombre,n,meta)
 if nombre.endswith('Portalon'):assert abs(a[0]+500)<.1 and abs(a[3])<.1,(nombre,a)
 if nombre in detalles:
  b,n=medir(d/(nombre+'_LOD1.fbx'))
  assert n==detalles[nombre],(nombre,n,detalles[nombre])
  delta=max(abs(u-v) for u,v in zip(a,b))
  print(nombre,round(delta,2))
  assert delta<8,(nombre,a,b)
print('ALISIO_FBX_OK')
