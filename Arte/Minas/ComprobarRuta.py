"""blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/ComprobarRuta.py"""
import bpy
from mathutils.bvhtree import BVHTree
from mathutils import Vector

from math import pi,cos,sin
for key in ('Cueva','Gruta','Industria'):
    bpy.context.scene.objects['SM_M_'+key].location=(12500,0,-3000)
bpy.context.view_layer.update()
graph = bpy.context.evaluated_depsgraph_get()
for key in ('Cueva','Gruta','Industria'):
    obj=bpy.context.scene.objects['SM_M_'+key]
    obj.data.transform(obj.matrix_world)
    obj.location=(0,0,0)
bpy.context.view_layer.update()
trees = [BVHTree.FromObject(o, graph) for o in bpy.context.scene.objects
         if o.type == "MESH" and o.name in ("SM_M_Explanada","SM_M_Colonia","SM_M_Cueva","SM_M_Industria","SM_M_Gruta","SM_M_Pozo")]

def camino(offset):
    for x in range(-4290,3950,20):
        yield x,offset,0
    for i in range(12):
        for j in range(64):
            a=(i+j/64)*pi/12
            r=4500-offset
            yield 8450-r*cos(a),-r*sin(a),-300*min(10,max(0,i-1+max(0,j/64-.3)/.7))
    for x in range(12950,16050,20):
        yield x,offset,-3000+min(0,(14700-x)*.5)
    for x in range(16050,22500,20):
        yield x,offset,-3700

# Tres líneas longitudinales a intervalos de 20 cm. Una prolongación accidental
# de la explanada puede crear un escalón al volver por la pendiente de la gruta.
for offset in (-120, 0, 120):
    previous = None
    for x,y,z in camino(offset):
        hits = [t.ray_cast(Vector((x, -y, z+245)), Vector((0, 0, -1)), 325)[0] for t in trees]
        heights = [p.z for p in hits if p is not None]
        assert heights, ("Sin piso", x, y)
        surface = max(heights)
        assert abs(surface-z) < 42, ("Altura", x, y, z, surface)
        assert previous is None or abs(previous-surface) < 42, ("Escalón", x, y, previous, surface)
        previous = surface
    print("RUTA_OK", offset)
