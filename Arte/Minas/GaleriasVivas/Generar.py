import bpy as b, math, random, sys, json
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
if (D/'Galerias.blend').exists() and '--reconstruir' not in sys.argv:
    raise RuntimeError("Respalda Galerias.blend y añade -- --reconstruir para reemplazarlo")
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
random.seed(37)
m=b.data.materials.new('M_V9_Maquina')
m.use_nodes=True
n=m.node_tree
bs=n.nodes.get("Principled BSDF")
for k,key in enumerate(['Color','Luz','Normal','ORM']):
    tex=n.nodes.new('ShaderNodeTexImage')
    tex.image=b.data.images.load(str(D.parent/'Legado'/('T_V9_Maquina_'+key+'.png')))
    tex.image.filepath='//../Legado/T_V9_Maquina_'+key+'.png'
    tex.location=(-800,550-k*350)
    if k<2:n.links.new(tex.outputs[0],bs.inputs[['Base Color','Emission Color'][k]])
    else:
        tex.image.colorspace_settings.name='Non-Color'
        if k==2:
            norm=n.nodes.new('ShaderNodeNormalMap');norm.location=(-390,-210)
            n.links.new(tex.outputs[0],norm.inputs[1]);n.links.new(norm.outputs[0],bs.inputs['Normal'])
        else:
            sep=n.nodes.new('ShaderNodeSeparateColor');sep.location=(-410,-470)
            n.links.new(tex.outputs[0],sep.inputs[0])
            for i,d in [(1,'Roughness'),(2,'Metallic')]:n.links.new(sep.outputs[i],bs.inputs[d])
bs.inputs['Emission Strength'].default_value=.56

from math import pi, sin, cos, tau
import bmesh
verts=[];faces=[];tones=[];stats={}
def loft(rings,c):
    base=len(verts);n=len(rings[0])
    for ring in rings:
        verts.extend((x,-y,z) for x,y,z in ring)
    for a in range(len(rings)-1):
        k=base+a*n
        for j in range(n):
            i=k+j;h=k+(j+1)%n
            faces.append((i,h,h+n,i+n));tones.append(c)
    for i in (0,len(rings)-1):
        r=list(range(base+i*n,base+(i+1)*n))
        faces.append(r if i else r[::-1]);tones.append(c)
def bar(a,b,w,c,h=None,n=4):
    p=V(a);q=V(b);d=(q-p).normalized()
    u=d.cross(V((0,0,1)) if abs(d.z)<.98 else V((0,1,0))).normalized()
    v=d.cross(u)
    r=[u*x*w/2+v*y*(h or w)/2 for x,y in ([(-1,-1),(1,-1),(1,1),(-1,1)] if n==4 else [(cos(tau*j/n),sin(tau*j/n)) for j in range(n)])]
    loft([[k+i for i in r] for k in (p,q)],c)
def box(x,y,z,w,l,h,c):
    bar((x-w/2,y,z),(x+w/2,y,z),l,c,h)
def pipe(a,b,w,c,n=10):bar(a,b,w,c,None,n)
def loop(x,y,z,r,w,c,n=24):
    for j in range(n):
        p,q=[(x,y+r*cos(a),z+r*sin(a)) for a in [tau*j/n-.012,tau*(j+1)/n+.012]]
        pipe(p,q,w,c,8)
def bend(pts,w,c):
    for a,b in zip(pts,pts[1:]):
        d=(V(b)-V(a)).normalized()*w*.19
        pipe(V(a)-d,V(b)+d,w,c)
def emit(key):
    name='SM_GV_'+key
    me=b.data.meshes.new(name)
    me.from_pydata(verts,[],faces)
    bm=bmesh.new();bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(me);bm.free()
    ob=b.data.objects.new(name,me);s.collection.objects.link(ob)
    me.materials.append(m);uv=me.uv_layers.new()
    for f,i in zip(me.polygons,tones):
        normal=max(range(3),key=lambda a:abs(f.normal[a]))
        axis=[a for a in range(3) if a!=normal]
        low,high=[fn(me.vertices[j].co[axis[1]] for j in f.vertices) for fn in [min,max]]
        for j in f.loop_indices:
            p=me.vertices[me.loops[j].vertex_index].co
            uv.data[j].uv=(p[axis[0]]/330,(i+.5+.8*(p[axis[1]]-(high+low)/2)/max(60,high-low))/8)
    b.ops.object.select_all(action='DESELECT');ob.select_set(True);b.context.view_layer.objects.active=ob
    mod=ob.modifiers.new('Bisel','BEVEL');mod.width=.1 if key=='Arco' else 1.6;mod.angle_limit=1.25;mod.segments=1;mod.harden_normals=True;mod.use_clamp_overlap=False
    b.ops.object.modifier_apply(modifier=mod.name)
    w=ob.modifiers.new('Normales','WEIGHTED_NORMAL');w.keep_sharp=True
    b.ops.object.modifier_apply(modifier=w.name)
    assert not me.validate() and me.uv_layers
    stats[name]=sum(len(f.vertices)-2 for f in ob.data.polygons)
    b.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
    verts.clear();faces.clear();tones.clear()
    return ob
# Corredor de acceso con arcos estructurales, canales y luces empotradas
for sign in (-1,1):
    for j in range(3):
        x=195+390*j
        for z,h in [(92,166),(348,314)]:
            box(x,sign*315,z,289,17,h,0)
            box(x,sign*304,z,256,11,h-27,3 if not j else 1)
        for z in range(50,170,28):box(x,sign*294,z,232,11,12,0)
        for z in [203,440]:
            pipe((x-148,sign*292,z),(x+148,sign*292,z),21,2)
        for k in [-1,1]:
            bar((x,sign*289,240),(x+k*104,sign*289,395),15,0,13)
        box(x,sign*286,241,134,9,10,4)
        box(x,sign*249,6,196,10,6,4)
        box(x,sign*141,575,310,246,38,0)
        for n in range(6):box(x-121+n*47,sign*145,548,21,223,15,3)
    for x in [0,390,780,1170]:
        box(x,sign*276,87,110,42,168,1)
        for h in (33,151,364):box(x,sign*264,h,117,30,22,2)
        bar((x,sign*275,364),(x,sign*136,498),65,0,52)
        bar((x,sign*246,381),(x,sign*152,471),72,4,9)
tunnel=emit('Acceso')
# Costillas, paneles y pasarela técnica en las paredes de la nave
for sign in [-1,1]:
    for j in range(4):
        x=1682+685*j
        for k in range(3):
            z=218+k*428
            if j==0 and k==0:continue
            box(x,sign*1102,z,584,28,414,0)
            box(x,sign*1081,z,534,20,367,1 if (j+k)%3==1 else 3)
            if (j+k)%2:
                for q in range(8):box(x,sign*1062,z-132+38*q,473,28,17,0)
            else:
                for d in [-1,1]:
                    bar((x+d*236,sign*1061,z-155),(x,sign*1061,z+145),31,0,30)
            box(x,sign*1051,z+178,568,32,22,2)
            for d in [-1,1]:
                box(x+d*249,sign*1047,z,18,35,333,0)
        for dz in [524,562]:
            pipe((x-287,sign*1031,dz),(x+286,sign*1031,dz),23,1)
        box(x,sign*629,1359,573,890,23,0)
        for n in range(4):box(x-188+125*n,sign*617,1325,50,874,49,1)
    for x in (1340,2025,2710,3395,4080):
        for h in [114,486,815,1058]:
            box(x,sign*1000,h,135,69,52,0)
            box(x,sign*962,h,104,12,20,2)
        box(x,sign*976,307,66,40,280,3)
        for h in [230,270,310,350]:box(x,sign*951,h,57,14,17,0)
    for y in (513,761):
        box(4135,sign*y,944,49,228,772,0)
        for z in range(614,1310,64):box(4101,sign*y,z,33,186,36,1)
        box(4079,sign*(y+95),936,26,12,578,4)
    for h in [113,300]:
        box(1275,sign*706,h,23,640,175,0)
        for z in range(-60,80,34):box(1294,sign*706,z+h,19,592,15,1)
    for x in range(1550,3310,320):
        box(x,sign*458,6,245,22,5,2)
        box(x,sign*423,6,129,9,5,3)
    pipe((1330,sign*112,1277),(4120,sign*112,1277),117,1,16)
    for x in range(1530,4130,400):
        pipe((x,sign*112,1277),(x+35,sign*112,1277),142,0,16)
        box(x,sign*112,1204,22,67,11,4)
# Franja de carga del altillo y contrafuertes
for y in [-445,445]:
    box(3334,y,345,60,85,225,1)
    bar((3375,y,190),(3720,y,455),53,0,62)
    for j in range(7):box(3298,y+j*48-144,497,12,22,33,2)
shell=emit('Casco')
# Piezas exclusivas de cada proceso
rooms=[]
for i in [5,8,10]:
    col={5:4,8:5,10:6}[i]
    sign=-1 if i==8 else 1
    for j in range(4):
        x=1810+j*420;h=110*(j+1);y=-sign*748
        box(x-149,y,h-52,12,330,74,0)
        for dy in range(-126,127,42):box(x-158,y+dy,h-52,8,22,40,1)
        box(x-159,y,h-19,8,125,9,col)
        box(x,y+sign*191,h-61,265,18,69,1)
        box(x,y+sign*202,h-62,232,13,33,0)
        for q in [-1,1]:box(x+q*112,y+sign*207,h-62,14,15,52,2)
    for j in range(18):
        x=1800+85*j;h=4+(x-1710)*546/1610
        for d in [-1,1]:
            bar((x,sign*748+d*165,h+2),(x+28,sign*748+d*165,h+11.5),43,col if j%4==0 else 0,5)
    if i==5:
        # Manómetro suspendido; dos colectores convergen en el cuerpo de la bomba
        for d in [-1,1]:
            bend([(2650,d*224,603),(2400,d*224,603),(2230,d*377,764),(2230,d*377,1077),(2480,d*490,1318)],85,1)
            for h in [794,988]:
                pipe((2230,d*377,h),(2230,d*377,h+42),112,2,14)
            pipe((2230,d*350,885),(2230,d*168,885),100,3)
            for h in [182,379]:
                for j in range(10):
                    a=2*pi*j/10
                    pipe((2650+138*cos(a),224*d+138*sin(a),h),(2650+138*cos(a),224*d+138*sin(a),h+36),22,3,6)
        for x,r,c in [(2250,430,1),(2200,381,2),(2175,346,0),(2161,302,7)]:
            pipe((x,0,885),(x+62,0,885),r,c,32)
        for j in range(19):
            a=-.6+j*.24
            bar((2146,121*cos(a),885+121*sin(a)),(2146,144*cos(a),885+144*sin(a)),11,1 if j<5 else 0,10)
        bar((2132,-28,849),(2132,84,981),17,1,15)
        pipe((2114,0,885),(2164,0,885),47,0,12)
        loop(2181,0,885,199,13,4)
    elif i==8:
        # Mordazas suspendidas de la trituradora
        for x in [2230,2870]:
            for z,d,h,c in [(1170,293,398,3),(948,540,108,0),(876,475,63,2),(832,440,25,5),(788,414,65,0)]:
                pipe((x,0,z-h/2),(x,0,z+h/2),d,c,12)
            for j in range(6):
                a=j*pi/3
                def claw(r,h):return (x+cos(a)*r,sin(a)*r,h)
                bar(claw(194,909),claw(291,668),61,1,73)
                bar(claw(291,671),claw(230,533),46,3,63)
                bar(claw(236,554),claw(207,478),26,5,23)
                pipe(claw(270,665),claw(323,665),72,2)
    else:
        # Jaula de la turbina con contrapesos y filtros concéntricos
        for x,r,w,c in [(3870,372,37,0),(3848,347,15,5),(3812,304,19,3),(3812,207,13,3),(3812,107,27,2)]:
            loop(x,0,969,r,w,c,32)
        for j in range(12):
            a=j*pi/6
            bar((3812,87*cos(a),969+87*sin(a)),(3812,340*cos(a+.24),969+340*sin(a+.24)),21,0,26)
        for d in [-1,1]:
            bend([(3930,d*385,1090),(3480,d*628,1090),(3130,d*793,810),(2570,d*793,803),(2230,d*1050,780)],142,1)
            for x in [2640,2820,3000]:pipe((x,d*793,803),(x+33,d*793,803),181,2)
    rooms.append(emit(str(i)))
# Fragmento de 100 cm y relámpago ramificado normalizado sobre X
loft([[(x,y,z) for x,y in ring] for z,ring in [(-44,[(-7,-3),(4,-6),(8,2),(-3,6)]),(-12,[(-21,-7),(8,-14),(18,12),(-6,16)]),(56,[(-3,-2),(3,-2),(6,3),(-2,4)])]],5)
shard=emit('Esquirla')
bolt=[(0,0,0),(17,3,7),(26,-1,-2),(47,2,5),(43,0,-5),(66,-2,-1),(81,0,-8),(100,0,0)]
for line in (bolt,[bolt[2],(28,1,-11),(44,3,-20)],[bolt[5],(79,-4,10),(82,0,17),(94,1,22)]):
    for a,c in zip(line,line[1:]):pipe(a,c,1.45 if line is bolt else .83,5,5)
arc=emit('Arco')
for o in [arc,shard]:o.hide_render=True
(D/'Mallas.json').write_text(json.dumps(stats,indent=2))
s.render.engine='CYCLES';s.cycles.samples=4;s.cycles.use_denoising=True
s.render.resolution_x=960;s.render.resolution_y=540;s.render.resolution_percentage=100
s.world=b.data.worlds.new('Estudio');s.world.color=(.09,.11,.16)
b.ops.object.camera_add(location=(1260,-26,315));cam=b.context.object;s.camera=cam
cam.rotation_euler=(V((2650,0,586))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.lens=16;cam.data.clip_end=10000
for pos,col in [((1640,426,489),(1,.62,.32)),((3450,63,895),(.24,.76,1)),((2000,-663,400),(.24,.68,1))]:
    b.ops.object.light_add(type='POINT',location=pos);lamp=b.context.object;lamp.data.energy=6100000;lamp.data.color=col;lamp.data.shadow_soft_size=130
for j,o in enumerate(rooms):
    for obj in rooms:obj.hide_render=obj!=o;obj.hide_set(obj!=o)
    s.render.filepath='//'+o.name+'.png'
    if not j:b.ops.wm.save_as_mainfile(filepath=str(D/'Galerias.blend'),relative_remap=False)
    b.ops.render.render(write_still=True)
print('GV_OK',stats)
