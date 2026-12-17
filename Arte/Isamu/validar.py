import bpy as b, numpy as np
A=b.data.objects['Armature']
sc=b.context.scene
print("RIG",len(A.data.bones),len(b.data.actions),sc.render.fps)
meshes=[o for o in sc.objects if o.type=='MESH']
rest={}
def points(me):
    a=np.empty(3*len(me.vertices),np.float32)
    me.vertices.foreach_get('co',a)
    return a.reshape(-1,3)
def lengths(a,e):return np.linalg.norm(a[e[:,0]]-a[e[:,1]],axis=1)
for o in meshes:
    assert all(abs(sum(g.weight for g in v.groups)-1)<.0001 for v in o.data.vertices)
    e=np.array([tuple(ed.vertices) for ed in o.data.edges])
    rest[o]=e,lengths(points(o.data),e)
for ac in b.data.actions:
    A.animation_data.action=ac
    maximo=0;worst=''
    for f in range(1,int(ac.frame_range.y)+1):
        sc.frame_set(f)
        dg=b.context.evaluated_depsgraph_get()
        for o in meshes:
            v=points(o.evaluated_get(dg).data)
            assert np.isfinite(v).all()
            e,l=rest[o];stretch=(lengths(v,e)-l).max()
            if stretch>maximo:maximo=stretch;worst=o.name+' '+str(f)
    print('VALIDA',ac.name,worst,round(float(maximo),2),flush=True)
