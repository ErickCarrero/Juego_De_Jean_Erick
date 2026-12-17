import bpy,math,random,json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
random.seed(984)
mat=bpy.data.materials.new('M_Forja');mat.use_nodes=True
nt=mat.node_tree; bs=nt.nodes.get('Principled BSDF')
for k,p in [('Color','Base Color'),('Luz','Emission Color'),('Normal','Normal'),('ORM','Roughness')]:
 t=nt.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(D/('T_Forja_'+k+'.png')));t.location=(-700,350-330*['Color','Luz','Normal','ORM'].index(k))
 o=t.outputs[0]
 if k in ('Normal','ORM'):t.image.colorspace_settings.name='Non-Color'
 if k=='Normal':
  m=nt.nodes.new('ShaderNodeNormalMap');m.location=(-320,-250);nt.links.new(o,m.inputs['Color']);o=m.outputs[0]
 if k=='ORM':
  m=nt.nodes.new('ShaderNodeSeparateColor');m.location=(-320,-550);nt.links.new(o,m.inputs[0]);nt.links.new(m.outputs[2],bs.inputs['Metallic']);o=m.outputs[1]
 nt.links.new(o,bs.inputs[p])
bs.inputs['Emission Strength'].default_value=2
verts=[];faces=[];uvs=[];assets={}
def face(pts,c):
 ids=tuple(range(len(verts),len(verts)+len(pts)))
 verts.extend((v[0],-v[1],v[2]) for v in pts);faces.append(ids[::-1])
 norm=(V(pts[1])-V(pts[0])).cross(V(pts[2])-V(pts[0]))
 a,b=[i for i in range(3) if i!=max(range(3),key=lambda j:abs(norm[j]))]
 def coord(j):
  l=[p[j] for p in pts];lo=min(l);span=max(.0001,max(l)-lo)
  return [.035+.93*(q-lo)/span for q in l]
 uvs.extend([((c%4+u)/4,1-(c//4+v)/4) for u,v in zip(coord(a),coord(b))][::-1])
def loft(rings,c,cap=True):
 if cap:face(rings[0][::-1],c);face(rings[-1],c)
 for a,b in zip(rings,rings[1:]):
  for j in range(len(a)):face([a[j-1],a[j],b[j],b[j-1]],c)
def rect(x,y,r):
 r=min(r,x*.85,y*.85)
 return [(-x+r,-y),(x-r,-y),(x,-y+r),(x,y-r),(x-r,y),(-x+r,y),(-x,y-r),(-x,-y+r)] if r>0 else [(-x,-y),(x,-y),(x,y),(-x,y)]
def box(p,size,c,r=0,yaw=0):
 x,y,z=[q*.5 for q in size];a=cos(yaw);b=sin(yaw); h=min(r*.3,z*.6, min(x,y)*.18)
 layers=[(-z,h),(-z+h,0),(z-h,0),(z,h)] if h else [(-z,0),(z,0)]
 loft([[(p[0]+a*u-b*v,p[1]+b*u+a*v,p[2]+w) for u,v in rect(x-d,y-d,r)] for w,d in layers],c)
def rod(p,q,r,c,n=8,wide=1):
 p,q=V(p),V(q); a=(q-p).normalized();u=a.orthogonal().normalized();v=a.cross(u)
 loft([[o+r*(u*cos(i*2*pi/n)+v*wide*sin(i*2*pi/n)) for i in range(n)] for o in [p,q]],c)
def lathe(p,rz,c,n=16,s=1,turn=0):
 loft([[(p[0]+r*cos(2*pi*i/n+turn),p[1]+s*r*sin(2*pi*i/n+turn),p[2]+z) for i in range(n)] for r,z in rz],c)
def disc(p,r,h,c,n=16):lathe(p,[(r,-h/2),(r,h/2)],c,n)
def ring(p,r,t,c,n=40,axis=2,a=0,b=2*pi):
 def pt(i,d,h):
  u=a+(b-a)*i/n;x=d*cos(u);y=d*sin(u)
  return V(p)+V([(h,x,y),(y,h,x),(x,y,h)][axis])
 loft([[pt(i,d,h) for d,h in [(r-t,-t*.45),(r-t,t*.45),(r+t,t*.45),(r+t,-t*.45)]] for i in range(n+1)],c,b-a<6.28)
def save(name,pos=(0,0,0)):
 name='SM_D_F9'+name
 m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update();m.materials.append(mat)
 layer=m.uv_layers.new(name='UVMap');layer.data.foreach_set('uv',[a for u in uvs for a in u])
 o=bpy.data.objects.new(name,m);sc.collection.objects.link(o)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.remove_doubles(threshold=.0001);bpy.ops.object.mode_set(mode='OBJECT')
 m.calc_loop_triangles()
 assets[name]=[len(m.loop_triangles),list(o.dimensions)]
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,add_leaf_bones=False,mesh_smooth_type='FACE',use_mesh_modifiers=True,path_mode='STRIP')
 o.location=pos;verts.clear();faces.clear();uvs.clear()
 print(name,assets[name],flush=True)
def orb(p,r,c,s=1,h=1,n=16):
 lathe(p,[(r*cos(j*.305),r*h*sin(j*.305)) for j in range(-5,6)],c,n,s)
# Siro • armadura segmentada, coordenadas de reposo del maniquí
weights=[]
def bind(b):
 weights.extend([b]*(len(verts)-len(weights)))
def joint(b):
 x,y,z=A.data.bones[b].head_local
 return V((x*100,-y*100,z*100))
def cone(p,q,a,b,c,n=10):
 p,q=V(p),V(q);d=(q-p).normalized();u=d.orthogonal().normalized();v=d.cross(u)
 loft([[o+r*(u*cos(i*2*pi/n)+v*sin(i*2*pi/n)) for i in range(n)] for o,r in [(p,a),(q,b)]],c)

assets=json.loads((D/'Mallas.json').read_text())
# Veta-9. Cangrejo de fundición y polilla de geodas.
orb((0,0,0),46,10,1.1,.86)
for s in [-1,1]:
 for j in range(3):
  x=-29+j*26
  box((x,s*33,4),(28,31,52),3 if j==1 else 9,7,.15*s)
  for h in [-8,0,8]:box((x,s*49,h),(16,4,4),12,1)
  a=(x,s*37,-12);b=(x*1.45,s*63,-3);c=(x*1.7,s*78,-54)
  rod(a,b,9,7);cone(b,c,11,2,0);orb(b,12,4)
 for j in range(4):
  x=-37+j*17
  cone((x,s*19,25),(x-12,s*31,58+15*sin(j*1.5)),12,.4,4 if j%2 else 12,5)
rod((5,0,14),(66,0,14),19,8,12)
for x,c in [(30,0),(47,4),(60,0)]:rod((x,0,14),(x+6,0,14),22,c,12)
rod((66,0,14),(68,0,14),15,10);rod((68,0,14),(69,0,14),10,14)
save('SiroFundidor',(0,0,0))
orb((0,0,0),29,5,.92,1.28)
ring((0,0,0),33,4,7,20,0)
for s in [-1,1]:
 for j in range(4):
  a=(-14+j*6,s*18,12-j*7);b=(-35+j*12,s*(74-j*6),48-j*21)
  cone(a,b,12,.4,6 if j%2 else 7,5)
  rod(a,b,2.8,13)
 cone((0,s*14,-18),(-14,s*23,-60),9,.25,13,5)
 rod((14,s*12,12),(30,s*27,48),2,7)
 orb((30,s*27,48),4,13)
orb((22,0,2),17,10);orb((34,0,3),10,13)
cone((-24,0,1),(-66,0,-14),13,.2,7,5)
save('SiroPolilla',(0,0,0))
(D/'Mallas.json').write_text(json.dumps(assets))
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Veta.blend'))

