"""Blender 5.3 -b -P Carcaj.py -- nueva_carpeta. No reemplaza originales."""
from pathlib import Path
import bpy, math, sys
root=Path(sys.argv[sys.argv.index('--')+1]).resolve()
root.mkdir(exist_ok=True,parents=True)
name='T_Hab_U_Carcaj'
if (root/'Carcaj.blend').exists() or (root/(name+'.png')).exists():
    raise FileExistsError('Conserva las ediciones. Elige otra carpeta.')
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=8
s.cycles.use_denoising=False
s.render.resolution_x=s.render.resolution_y=256
s.render.resolution_percentage=100
s.view_settings.view_transform='Standard'
bpy.ops.object.camera_add(location=(0,0,300))
cam=s.camera=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=100
def plate(label,c,*points):
    mat=bpy.data.materials.get(c)
    if not mat:
        mat=bpy.data.materials.new(c)
        mat.use_nodes=True
        nodes=mat.node_tree
        emit=nodes.nodes.new('ShaderNodeEmission')
        mat.diffuse_color=emit.inputs[0].default_value=[(x/255)**2.2 for x in bytes.fromhex(c)]+[1]
        nodes.links.new(emit.outputs[0],nodes.nodes['Material Output'].inputs[0])
    me=bpy.data.meshes.new(label)
    me.from_pydata([(x,y,0) for x,y in points],[],[list(range(len(points)))])
    ob=bpy.data.objects.new(label,me)
    s.collection.objects.link(ob)
    ob.location.z=len(s.objects)*.35
    me.materials.append(mat)
    ob.modifiers.new('Esmalte','SOLIDIFY').thickness=.12
ink='100c25'
plate('Fondo',ink,(-51,-51),(51,-51),(51,51),(-51,51))
for side,c in [(-1,'162e62'),(1,'562043')]:
    plate('Halo',c,*[(side*46*math.sin(t*math.pi/48),46*math.cos(t*math.pi/48)) for t in range(49)])
    for y in (-23,2,25):
        plate('Ráfaga','44306b',(0,y-13),(49*side,y+4),(49*side,y+9))
    plate('Astil',ink,(0,-38),(side*26,16),(side*15,18),(-side*8,-38))
    plate('Astil','bdadff',(0,-33),(side*23,15),(side*18,14),(-side*4,-33))
plate('Rayo','24ccff',(-13,46),(-47,12),(-29,12),(-39,-6),(-5,24),(-23,24))
plate('Descarga','dcffff',(-13,46),(-40,15),(-24,15),(-39,-6),(-13,21),(-28,21))
plate('Chispa','ffffff',(-42,37),(-39,32),(-34,31),(-39,29),(-42,23),(-43,29),(-48,31),(-43,32))
plate('Fuego','ff4933',(9,2),(5,15),(18,31),(16,47),(33,35),(36,21),(42,31),(46,14),(39,2),(25,-5))
plate('Llama','ffaf33',(13,3),(10,12),(22,26),(23,36),(33,23),(32,12),(41,18),(36,5),(24,-2))
plate('Brasa','fff1a6',(17,2),(17,12),(25,21),(31,8),(28,2))
plate('Ascua','ffaf33',(39,34),(41,44),(45,37))
plate('Carcaj',ink,(-32,4),(32,4),(18,-41),(0,-50),(-18,-41))
plate('Cuero','793bd1',(-24,-6),(24,-6),(14,-38),(0,-44),(-14,-38))
plate('Pliegue','341555',(0,-6),(24,-6),(14,-38),(0,-44))
plate('Boca','ffbb60',(-29,1),(29,1),(26,-7),(0,-13),(-26,-7))
plate('Bisel','fff1c5',(-29,1),(29,1),(24,-2),(-28,-4))
plate('Sello',ink,(-12,-14),(0,-4),(12,-14),(0,-31))
plate('Cuarzo','f374ff',(-7,-15),(0,-8),(7,-15),(0,-24))
plate('Faceta','fffaff',(-7,-15),(0,-8),(0,-24))
s.render.filepath=str(root/(name+'.png'))
bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Carcaj.blend'),compress=True)
