"""Recorte del socavón en SM_M_Colonia, en coordenadas de Blender (Y invertida)."""
import bpy,math
from mathutils import Vector

def perforar(obj):
    # Semiespacios del volumen excavado. Se conservan las UV al partir las caras.
    mesh=obj.data
    planos=[(1,0,0,-8530),(-1,0,0,12750),(0,0,-1,60)]
    for j in range(10):
        a=math.pi*(j+.5)/10
        y,z=math.cos(a),math.sin(a)/.8
        planos.append((0,y,z,452*math.cos(math.pi/20)-2350*y+303*z))
    planos.extend([(0,1,0,-2350+452),(0,-1,0,2350+452)])
    v=[p.co.copy() for p in mesh.vertices]
    tex=mesh.uv_layers.active.data
    faces=[];uv=[]
    def add(poly):
        if len(poly)<3:return
        if len(set(k for k,t in poly))!=len(poly):return
        faces.append([k for k,t in poly])
        uv.extend(t for k,t in poly)
    def cut(poly):
        for x,y,z,d in planos:
            if not poly:return
            inside=[];outside=[]
            n=Vector((x,y,z))
            for j,(a,t) in enumerate(poly):
                b,u=poly[j-1]
                h=v[a].dot(n)-d
                g=v[b].dot(n)-d
                if (g>0)!=(h>0):
                    f=g/(g-h)
                    v.append(v[b].lerp(v[a],f))
                    q=(len(v)-1,u.lerp(t,f))
                    inside.append(q);outside.append(q)
                (outside if h>0 else inside).append((a,t))
            add(outside)
            poly=inside
    mesh.calc_loop_triangles()
    tris={}
    for tri in mesh.loop_triangles:tris.setdefault(tri.polygon_index,[]).append(tuple(tri.loops))
    for p in mesh.polygons:
        def corner(i):return (mesh.loops[i].vertex_index,tex[i].uv.copy())
        poly=[corner(i) for i in p.loop_indices]
        if any(all(v[k][axis]*sign>bound for k,t in poly) for axis,sign,bound in [(0,1,-8530),(0,-1,12750),(1,1,-1898),(1,-1,2802),(2,1,680),(2,-1,60)]):
            add(poly)
        else:
            for tri in tris[p.index]:cut([corner(i) for i in tri])
    nuevo=bpy.data.meshes.new('Colonia excavada')
    nuevo.from_pydata(v,[],faces)
    nuevo.uv_layers.new(name='UVMap').data.foreach_set('uv',[x for t in uv for x in t])
    nuevo.materials.append(mesh.materials[0])
    obj.data=nuevo
    bpy.data.meshes.remove(mesh)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.delete_loose()
    bpy.ops.mesh.remove_doubles(threshold=.005)
    bpy.ops.object.mode_set(mode='OBJECT')
    nuevo.calc_loop_triangles()
    print('BOCA_OK',len(nuevo.loop_triangles))
    return len(nuevo.loop_triangles)
