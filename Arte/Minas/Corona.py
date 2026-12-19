"""Blender. Geoda de 143 m en centímetros, pivote bajo el taladro."""
import bpy, random, math
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
rng=random.Random(911)
u=rng.uniform
tau=math.tau
def radial(r,a,z):
    return V((r*math.cos(a),r*math.sin(a),z))
verts=[];faces=[];colors=[]
pal=['081039','112658','13327c','0b608f','1689a3','0fb8b2','44ede1','b7fffa','372578','6940bb','9673ef','fff0a2']
def face(pts,k,light=1):
    i=len(verts)
    faces.append(tuple(range(i,i+len(pts)))[::-1])
    rgb=bytes.fromhex(pal[k])
    for j,p in enumerate(pts):
        # El taladro está descentrado. Retraer las caras junto a los tres anillos.
        x,y=p.x-25,p.y+855
        r=math.hypot(x,y)
        q=max(0,min(1,(r-2100)/3400))
        wall=max(0,min(1,(r-3720)/1610))
        radius=min(r,3690+max(0,r-3690)*.065)+max(0,r-5400)*1.82
        # Las rampas ocupan los sectores 2.5 a 7.5 del pozo. Reservar también
        # sus descansos y fundir los extremos con el resto de la geoda.
        sector=math.atan2(-y,-x)*12/math.pi
        paso=max(0,min(1,(4.6-abs(sector-5))/1.5))
        paso=paso*paso*(3-2*paso)
        # Mantener la cresta dentro del carril interior (2760 - 230 cm).
        # El faldón se vuelve a ensanchar por debajo del último descenso.
        interior=min(r,2020+max(0,r-2020)*.075)+max(0,r-5400)*2.5
        radius+=paso*(interior-radius)
        # Liberar el hueco vertical de la cabina y los tres andenes.
        hueco=max(0,min(1,(1.85-abs(sector+2.6))/.85))
        radius+=(min(radius,2180+max(0,r-2180)*.042)-radius)*hueco*hueco*(3-2*hueco)
        scale=radius/max(.001,r)
        verts.append((25+x*scale,855-y*scale,p.z-820*q*q-4360*wall))
        factor=light*(.57 if j<2 and len(pts)==4 else 1)
        colors.extend([min(1,(v/255)**2.2*factor) for v in rgb]+[1.])
def seam(a,b,w,c):
    d=(b-a).cross(V((0,0,1))).normalized()*w
    face([a-d,b-d,b+d,a+d],c)
N=72
last=[V((0,0,178))]*N
for r,z in [(724,90),(1460,18),(2320,-240),(3130,-560),(4080,-900),(4930,-1170),(6100,-1630),(7180,-1940)]:
    ring=[radial(r+u(-109,109),(j+u(-.3,.3))*tau/N,z+u(-130,130)) for j in range(N)]
    for j in range(N):
        a,b=last[j-1],last[j];c,d=ring[j-1],ring[j]
        face([a,c,d],rng.choice([1,2,3,4,8,9]))
        if a!=b:face([a,d,b],rng.choice([0,1,2,3,4,5,8]))
        if j%6==1 or rng.random()<.08:
            h=V((0,0,9))
            seam(a+h,c+h,u(6,18),6 if j%3 else 11)
            if rng.random()<.4:seam(a+h,d+h,6,7)
    last=ring
# Cristales en abanico. Anillo exterior bajo las rampas.
for count,r,z,h in [(10,960,-340,830),(18,1690,-510,990),(27,2560,-815,1280),(39,3450,-1140,1190),(48,4330,-1490,900),(54,5300,-1920,1030)]:
    for i in range(count):
        a=tau*(i+u(-.28,.28))/count
        o=radial(r+u(-166,166),a,z)
        height=h*u(.62,1.45)
        lean=radial(u(.11,.54)*height,a+u(-.49,.49),0)
        w=u(184,396)
        phase=u(0,6)
        violet=rng.random()<.23
        def loop(size,t,twist):
            return [o+lean*t+radial(size*w,phase+j*tau/6+twist,t*height) for j in range(6)]
        base=loop(.97,0,0);shoulder=loop(1,.63,.07);neck=loop(.63,.83,.28)
        tip=o+lean+V((0,0,height))
        for j in range(6):
            p,q=base[j-1],base[j]
            b,c=shoulder[j-1],shoulder[j]
            d,e=neck[j-1],neck[j]
            face([p,q,c,b],(8+j%2) if violet else [1,3,2,4,5,3][j])
            face([b,c,e],9 if violet else [3,4,5,3,4,6][j])
            face([b,e,d],10 if violet else [4,5,6,4,5,3][j])
            face([d,e,tip],rng.choice([9,10,10,7] if violet else [4,5,6,6,7]))
            if j%3==0:
                seam(b,d,6,11 if violet else 7)
                seam(d,tip,4,7)
name='SM_M_Corona'
m=bpy.data.meshes.new(name)
m.from_pydata(verts,[],faces);m.update()
col=m.color_attributes.new(name='Color',type='BYTE_COLOR',domain='POINT')
col.data.foreach_set('color',colors)
o=bpy.data.objects.new(name,m);sc.collection.objects.link(o)
o.select_set(True);bpy.context.view_layer.objects.active=o
mat=bpy.data.materials.new('Azurita')
mat.use_nodes=True
vc=mat.node_tree.nodes.new('ShaderNodeVertexColor');vc.layer_name='Color'
mat.node_tree.links.new(vc.outputs[0],mat.node_tree.nodes.get('Principled BSDF').inputs[0]);m.materials.append(mat)
bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',colors_type='LINEAR')
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Corona.blend'))
