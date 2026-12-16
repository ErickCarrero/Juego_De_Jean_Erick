import bpy,json,math
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(D/'PuertoMadera.blend'))
data=json.loads((D/'Mallas.json').read_text())
meshes=[m for m in bpy.data.meshes if m.name.startswith('SM_D_')]
assert len(meshes)==len(data)
for m in meshes:
 assert len(m.uv_layers.active.data)==len(m.loops)
 assert len(m.materials)==1
 assert all(math.isfinite(a) for v in m.vertices for a in v.co)
 assert not m.validate(verbose=False),m.name
tx=[t for t in bpy.data.images if t.name.startswith('T_Distrito')]
assert len(tx)==4 and all(t.packed_file and t.size[0]==2048 for t in tx)
print('DISTRITO_VALIDADO',len(meshes),'mallas',len(tx),'texturas',sum(item[0] for item in data.values()),'triangulos')
