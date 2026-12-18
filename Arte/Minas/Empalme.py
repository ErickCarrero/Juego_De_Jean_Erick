def liberar(o):
    """Quita los seis tramos viejos de Colonia desde X=-160. Conserva el resto de la malla."""
    import bmesh,math
    m=bmesh.new()
    m.from_mesh(o.data)
    borrar=[]
    vistos=set()
    for v in m.verts:
        x,y,z=v.co
        if v in vistos or not (-210<x<2300 and -950<y<-300 and -5<z<11):continue
        grupo={v};cola=[v]
        while cola:
            for e in cola.pop().link_edges:
                for p in e.verts:
                    if p not in grupo:grupo.add(p);cola.append(p)
        vistos.update(grupo)
        if len(grupo)!=8:continue
        x,y,z=[sum(p.co[i] for p in grupo)/8 for i in range(3)]
        t=(x+9360)/11600
        if x<-160 or abs(y+650+1700*(1-t*t*(3-2*t))+280*math.sin(2*math.pi*t))>85:continue
        if {round(p.co.z,2) for p in grupo} in ({-4,10},{2,10}):borrar.extend(grupo)
    print('TRAMOS',len(borrar)//8)
    assert len(borrar)==36*8
    bmesh.ops.delete(m,geom=borrar,context='VERTS')
    m.to_mesh(o.data);m.free()
    o.data.calc_loop_triangles()
    return len(o.data.loop_triangles)
