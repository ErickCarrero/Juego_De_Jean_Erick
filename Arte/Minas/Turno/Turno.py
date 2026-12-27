import bpy as b, math, random, sys, json
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
if (D/'Turno.blend').exists() and '--reconstruir' not in sys.argv:
    raise RuntimeError("Respalda Turno.blend y añade -- --reconstruir para reemplazarlo")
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
parts=[]
def finish(i,name,bev=0):
    o=b.context.object;o.name=name
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bev:
        mod=o.modifiers.new('Cantos','BEVEL');mod.width=bev;mod.segments=2 if bev>=2 else 1;mod.harden_normals=True
        b.ops.object.modifier_apply(modifier=mod.name)
        w=o.modifiers.new('Normales','WEIGHTED_NORMAL');w.keep_sharp=True
        b.ops.object.modifier_apply(modifier=w.name)
    mesh=o.data;uv=mesh.uv_layers.active or mesh.uv_layers.new()
    offset=random.random()*.7
    for f in mesh.polygons:
        axis=max(range(3),key=lambda a:abs(f.normal[a]))
        for j in f.loop_indices:
            v=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=(offset+v[(axis+1)%3]/220,(i+.5+.41*math.tanh(v[(axis+2)%3]/32))/8)
    mesh.materials.append(m);parts.append(o)
def box(p,d,i,bev=1,name='Chapa',a=0):
    b.ops.mesh.primitive_cube_add(size=1,location=p,rotation=(0,a,0));b.context.object.dimensions=d
    finish(i,name,bev)
def rod(p,q,r,i,n=12):
    v=V(q)-V(p)
    b.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=v.length,location=(V(q)+V(p))*.5,rotation=v.to_track_quat('Z','Y').to_euler())
    finish(i,'Herraje')
def cable(pts,r,i):
    c=b.data.curves.new('Manguera','CURVE');c.dimensions='3D';c.bevel_depth=r;c.bevel_resolution=1;c.resolution_u=4;c.use_fill_caps=True
    sp=c.splines.new('BEZIER');sp.bezier_points.add(len(pts)-1)
    for bp,p in zip(sp.bezier_points,pts):
        bp.co=p;bp.handle_left_type=bp.handle_right_type='AUTO'
    o=b.data.objects.new('Retorno',c);s.collection.objects.link(o)
    b.ops.object.select_all(action='DESELECT');o.select_set(True);b.context.view_layer.objects.active=o
    b.ops.object.convert(target='MESH');finish(i,'Goma')
def head(p,d,i):
    b.ops.mesh.primitive_uv_sphere_add(segments=14,ring_count=8,location=p);b.context.object.scale=d
    finish(i,'Escafandra')
stats={}
def export(name):
    b.ops.object.select_all(action='DESELECT')
    for o in parts:o.select_set(True)
    b.context.view_layer.objects.active=parts[0]
    tris=sum(len(f.vertices)-2 for o in parts for f in o.data.polygons)
    assert tris<12000 and all(o.data.uv_layers and not o.data.validate() for o in parts)
    stats[name]=tris
    b.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
    parts.clear()
# Pared en Y=0. La manguera de la tercera plaza acaba sin botella.
box((0,4,118),(288,10,224),0,4,'Bastidor')
for x in [-139,139]:
    box((x,13,118),(13,17,224),2,3)
    for z in [21,94,208]:rod((x,20,z),(x,24,z),3.7,3,6)
for z in [15,80,221]: box((0,14,z),(276,18,11),3,2)
for x in [-88,0,88]:
    box((x,12,148),(80,9,122),1,2)
    for j in range(6):box((x,18,100+j*18),(66,4,7),0,.6)
    box((x,29,84),(78,38,6),2,1.5)
    for d in [-1,1]:rod((x+d*31,22,83),(x+d*31,22,207),2.5,3)
    box((x,21,205),(44,11,9),0,1)
    box((x,27,205),(32,2,4),4 if x==88 else 5,.5)
    if x==88:
        cable([(x-22,24,180),(x-29,38,153),(x-3,40,100),(x+19,35,134),(x+8,38,151)],3,0)
        rod((x+8,38,151),(x+4,39,159),4,7)
        continue
    for a in [-18,18]:
        u=x+a
        rod((u,33,88),(u,33,151),12,7 if x else 2,16)
        head((u,33,150),(12,12,10),3)
        for z in [92,127,144]:rod((u,33,z),(u,33,z+5),12.9,0)
        rod((u,33,157),(u,33,164),5,1)
    head((x,36,173),(28,22,23),2 if x else 7)
    head((x,48,174),(26,15,17),0)
    head((x,51,175),(23,13,12),3)
    box((x-5,64,177),(21,1.4,2),5,.35)
    rod((x,51,159),(x,68,159),7,0)
    rod((x,68,159),(x,70,159),5,3,8)
    cable([(x,67,156),(x-2,64,133),(x+28,53,113),(x+33,41,142),(x+19,42,155)],3,0)
    box((x,48,52),(78,5,32),1,2)
    box((x,31,49),(76,30,55),0,2)
    box((x,52,54),(28,4,6),3,1)
for j in range(5):box((61+j*14,21,50),(9,4,27),2,.8,a=.35)
box((0,23,234),(184,26,16),0,3)
box((0,36,232),(155,3,7),4,1)
# Acometida de oxígeno, caja de corte y derivación que vuelve a la pared.
for x in [-180,180]:
    for z in [65,184,303]:box((x,3,z),(66,7,116),0,1.4)
    box((x,14,24),(66,24,26),1,2)
    for dx in [-14,14]:
        rod((x+dx,20,34),(x+dx,20,349),8,1 if dx<0 else 3)
        for z in [42,209,340]:rod((x+dx,20,z),(x+dx,20,z+9),11,2,10)
        cable([(x+dx,20,345),(x+dx,16,365),(x+dx,-6,372)],8,0)
    for z in [92,223,311]:box((x,30,z),(61,7,8),3,1)
for x in [-111,0,111]:
    box((x,5,302),(109,11,126),0,1.8)
    for z in range(265,342,14):box((x,12,z),(96,6,6),1,.8)
box((0,10,360),(434,21,13),3,1.5)
box((0,13,350),(307,10,6),2,1)
box((178,34,157),(73,25,89),1,3)
box((178,49,157),(62,9,74),0,1)
for j in range(4):box((178,56,137+12*j),(36,7,5),4 if j==0 else 3,.6)
for j in range(3):
    cable([(-196,30,335),(-91,42,282-j*11),(36,40,298-j*8),(176,38,309-j*5),(185,42,192)],3.5,0 if j!=1 else 2)
cable([(-180,29,220),(-213,38,183),(-210,56,82),(-161,54,112),(-159,40,215)],4,0)

export('SM_Turno_Rescate')
# Puente de presión entre los dos depósitos, rueda con cinco radios.
for x in [-1,1]:
    rod((x*32,0,0),(x*125,0,0),19,1,16)
    for a in [42,89,113]:rod((x*a,0,0),(x*(a+8),0,0),23,3,14)
    cable([(x*10,0,20),(x*44,2,60),(x*113,3,67),(x*143,8,110)],5,2)
box((0,0,0),(88,55,100),0,5)
for r,y,i in [(43,34,2),(37,42,0),(32,45,4),(29,47,0),(12,61,3)]:
    rod((0,26,0),(0,y,0),r,i,24)
b.ops.mesh.primitive_torus_add(major_radius=45,minor_radius=4.6,major_segments=30,minor_segments=6,location=(0,61,0),rotation=(math.pi/2,0,0))
finish(1,'Volante')
for j in range(5):
    a=j*math.tau/5;rod((0,59,0),(45*math.sin(a),59,45*math.cos(a)),3,2,8)
for j in range(3):box((-22+j*22,31,-41),(13,5,5),5 if j==0 else 2,.8)
export('SM_Turno_Valvula')
for o in s.objects:
    if o.select_get():o.location+=V((0,50,461))
(D/'Mallas.json').write_text(json.dumps(stats,indent=2))
b.context.preferences.filepaths.save_version=0
s.render.engine='CYCLES';s.cycles.samples=8;s.cycles.use_denoising=True
s.render.resolution_x=820;s.render.resolution_y=840;s.render.resolution_percentage=100
s.world=b.data.worlds.new('Estudio');s.world.color=(.045,.059,.092)
b.ops.object.camera_add(location=(280,850,405));cam=b.context.object;s.camera=cam
cam.rotation_euler=(V((0,20,272))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=675;cam.data.clip_end=4000
for p,col in [((280,320,560),(1,.78,.56)),((-440,100,410),(.45,.77,1))]:
    b.ops.object.light_add(type='AREA',location=p);o=b.context.object;o.data.energy=3200000;o.data.shape='DISK';o.data.size=380;o.data.color=col;o.rotation_euler=(V((0,20,140))-o.location).to_track_quat('-Z','Y').to_euler()
s.render.filepath=str(D/'Turno.png')
b.ops.wm.save_as_mainfile(filepath=str(D/'Turno.blend'),relative_remap=False)
b.ops.render.render(write_still=True)
print('TURNO_OK',stats)
