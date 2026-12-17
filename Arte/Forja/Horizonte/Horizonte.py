import bpy,math,random,json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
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
def plate(x,y,z,w,h,c):
 box((x,y,z),(12,w,h),c,5)
 for i in (-1,1):
  for j in (-1,1):rod((x-6,y+i*(w/2-9),z+j*(h/2-9)),(x-9,y+i*(w/2-9),z+j*(h/2-9)),2.6,7,6)
def wheel(x,y,z,r,c=9):
 rod((x,y,z),(x+12,y,z),r,10,32)
 for t,d,f in [(1,.043,7),(.86,.033,c),(.52,.02,7),(.39,.046,c)]:ring((x-2,y,z),r*t,r*d,f,48,0)
 for j in range(12):
  a=j*pi/6
  rod((x-2,y+.54*r*cos(a),z+.54*r*sin(a)),(x-2,y+.81*r*cos(a),z+.81*r*sin(a)),r*.032,2 if j%3 else c,6)
 rod((x-8,y,z),(x,y,z),r*.24,5,12)
 ring((x-9,y,z),r*.19,r*.025,13,18,0)
def vent(x,y,z,w,h):
 plate(x,y,z,w,h,7)
 box((x-6,y,z),(4,w-21,h-17),10)
 for i in range(6):box((x-11,y,z+(i-2.5)*(h-21)/6),(10,w-27,h/17),8,2)
def piston(p,q,r,c):
 u,v=V(p),V(q)
 rod(p,q,r,7,12)
 for a,b,k,m in [(0,.55,1.45,c),(.04,.11,1.57,10),(.46,.52,1.56,3),(.86,1,1.4,0)]:rod(u.lerp(v,a),u.lerp(v,b),r*k,m,12)
def cable(points,r,c):
 for a,b in zip(points,points[1:]):rod(a,b,r,c,8)
 for p in points[1:-1]:orb(p,r*1.12,c,n=8)
# El radio contiene la tienda completa y deja margen entre zonas.
R=5770
rows=[[(R*cos(i*pi/32)*cos(j*pi/32),R*cos(i*pi/32)*sin(j*pi/32),R*sin(i*pi/32)) for j in range(64)] for i in range(-15,16)]
loft(rows,10,False)
for i in range(64):
 face([(0,0,-R),rows[0][i],rows[0][i-1]],10)
 face([(0,0,R),rows[-1][i-1],rows[-1][i]],10)
save('Firmamento')
# Restos de basalto con costuras de mineral, a varias distancias.
random.seed(408)
def roca(p,r):
 a=random.uniform(.58,1.4);b=random.uniform(.61,1.35)
 rings=[]
 for h,w in [(-.89,.28),(-.7,.58),(-.38,.94),(-.08,.98),(.27,1),(.56,.69),(.82,.43),(.9,.21)]:
  row=[]
  for i in range(14):
   t=i*pi/7+random.uniform(-.106,.106);k=w*random.uniform(.7,1.16)
   row.append(V(p)+V((a*k*cos(t),k*sin(t),b*(h+random.uniform(-.065,.065))))*r)
  rings.append(row)
 face(rings[0][::-1],10);face(rings[-1],8)
 for j in range(7):
  for i in range(14):
   x,y=rings[j],rings[j+1]
   c=random.choice([10,0,0,5,8] if j<5 else [0,8,0,8,10])
   face([x[i-1],x[i],y[i]],c);face([x[i-1],y[i],y[i-1]],random.choice([c,c,0]))
for i in range(72):
 y=random.uniform(-3850,3850);x=random.uniform(1400,3370)
 z=490+.28*y+random.gauss(0,227)
 if abs(y+1170)<345 and abs(z-260)<280:continue
 r=random.uniform(10,46) if i%9 else random.uniform(54,97)
 roca((x,y,z),r)
for x,y,z,r in [(1760,-1880,-283,168),(1920,2170,615,128),(2380,2900,-737,245),(2430,-2800,997,269),(1630,-530,-480,143)]:
 roca((x,y,z),r)
save('Deriva')
# Anillo de transporte en perspectiva, con tramos de servicio, balizas y muelles.
def pt(i,b,h):
 t=i*.071
 return V((4300-(2460+b)*cos(t),(2460+b)*sin(t),-395+290*sin(t)+h))
for i in range(-19,19):
 for b in [-121,121]:
  for h in [-58,57]:
   rod(pt(i,b,h),pt(i+1,b,h),10,7,8)
  rod(pt(i,b,55),pt(i+1,b,-55),8,9 if i%4==0 else 8)
  rod(pt(i,b,-55),pt(i,b,55),10,0)
 for h in [-48,36]:
  rod(pt(i,-120,h),pt(i,120,h),9,0,6)
 base=pt(i+.5,0,56)
 box(base,(230,163,29),8,5,-.071*(i+.5))
 box(pt(i+.5,-103,77),(10,138,7),13 if i%5 else 12,0,-.071*(i+.5))
 if i%5==0:
  box(pt(i,0,-42),(334,129,221),0,16,-.071*i)
  box(pt(i,0,-39),(348,107,62),9,9,-.071*i)
  box(pt(i,-175,-48),(7,79,14),12,0,-.071*i)
  rod(pt(i,0,52),pt(i,0,163),6,7)
  orb(pt(i,0,165),10,14,n=8)
for i in [-11,-5,8,14]:
 h=312 if i!=8 else 178
 base=pt(i,0,87)
 for k in [-1,1]:piston(base+V((0,74*k,0)),base+V((0,32*k,h)),10,8)
 box(base+V((0,0,h)),(184,184,75),2,19)
 for t,c in [(8,10),(25,13)]:box(base+V((0,0,h+t)),(191,191,14),c,22)
 rod(base+V((0,0,h)),base+V((0,0,h+123)),6,3)
 orb(base+V((0,0,h+125)),11,14)
save('Viaducto')
# Satélite de prospección con paneles, reflector y mástil.
rod((-80,0,0),(62,0,0),38,7,12)
for x in [-63,43]:rod((x,0,0),(x+15,0,0),42,9,12)
for s in [-1,1]:
 rod((0,0,0),(0,s*252,0),5,7)
 for j in range(3):
  y=s*(87+j*68)
  box((0,y,0),(11,67,119),7,3)
  for h in range(6):
   for i in [-1,1]:
    box((-6,y+i*15,h*18-45),(4,27,16),5 if h%2 else 0)
  box((-5,y,61),(6,62,3),4)
 rod((12,0,s*35),(12,0,s*104),3,7)
 orb((12,0,s*104),5,14)
for i in range(24):
 def dish(j,x,r):return (x,cos(j*pi/12)*r,sin(j*pi/12)*r)
 face([dish(i,-81,23),dish(i+1,-81,23),dish(i+1,-111,71),dish(i,-111,71)],2)
 if i%6==0:rod(dish(i,-111,71),(-159,0,0),2,8)
orb((-159,0,0),9,12)
save('Sonda',(1440,868,332))
(D/'Mallas.json').write_text(json.dumps(assets,indent=1))
bpy.data.objects['SM_D_F9Firmamento'].display_type='WIRE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Horizonte.blend'))


