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
# Exposed painted steel ribs
for s in [-1,1]:
 for y,z,w,h,c in [(1266,175,95,361,0),(1266,52,122,89,9),(1266,220,104,148,2),(1266,350,115,48,9),(925,551,427,82,0),(939,549,271,93,2)]:
  box((0,s*y,z),({52:104,220:98,350:110,549:100}.get(z,84),w,h),c,9)
 rod((0,s*1266,348),(0,s*1100,551),56,0,8)
 rod((0,s*1215,338),(0,s*1072,514),24,9,8)
 piston((0,s*1200,328),(0,s*935,507),10,7)
 box((0,s*695,550),(104,77,97),9,7)
 for j in [-1,1]:
  rod((j*47,s*695,550),(j*55,s*695,550),22,7,8)
 box((0,s*384,547),(79,578,64),8,7)
 box((0,s*394,499),(66,306,25),10,6)
 for j in [-1,1]:box((j*13,s*394,485),(17,269,7),12,2)
box((0,0,541),(102,301,77),0,10);vent(-52,0,537,244,68)
save("ArmaduraD",(-730,0,0))
# Exterior acoplado por la escotilla del lado de babor. Cristales ahumados con instrumentos visibles.
def section(x,y,z,w,h):
 return [(x,y+a*w,z+b*h) for a,b in [(-.74,-1),(.74,-1),(1,-.58),(1,.43),(.66,1),(-.66,1),(-1,.43),(-1,-.58)]]
def hull(rows,c):
 loft([section(x,0,z,w,h) for x,z,w,h in rows],c)
hull([(-90,0,248,192),(110,0,272,215),(406,0,270,215),(553,-32,214,147),(682,-60,172,79)],0)
hull([(36,0,283,227),(77,0,283,227)],9)
hull([(100,0,280,224),(314,0,278,224)],2)
hull([(320,0,284,229),(355,0,284,229)],7)
hull([(369,0,278,222),(394,0,278,222)],9)
hull([(405,0,275,218),(544,-28,222,151),(632,-48,198,108)],5)
hull([(637,-46,200,111),(699,-62,169,85),(726,-70,117,53)],2)
for s in [-1,1]:
 for y in [0,90,178]:
  rod((400,s*y,219),(644,s*y*.72,61),9,7)
 for z,h in [(106,20),(18,102),(-72,33)]:
  rod((400,s*276,z),(617,s*206,z-24),h*.5,10,8)
 for j in range(3):
  x=436+j*65;y=s*(272-j*21)
  box((x,y,26),(56,16,79),6,6,-s*.31)
  box((x,y+12*s,56),(53,9,6),13,2,-s*.31)
  rod((x-28,y+16*s,76),(x-28,y+13*s,-48),5,2)
 for j in range(4):
  box((140+j*46,s*281,-22),(42,17,158),8,5)
  for t in range(6):box((140+j*46,s*292,-76+t*19),(28,7,8),10)
 box((205,s*300,102),(167,54,56),1,10)
 box((205,s*328,103),(142,8,9),12)
 piston((65,s*176,-150),(635,s*142,-122),21,7)
 orb((325,285*s,118),12,14)
for j in [-1,1]:
 rod((201,j*119,210),(201,j*119,332),5,8)
 orb((201,j*119,332),9,14)
 for x in [168,217,266]:
  box((x,j*78,231),(37,141,14),8,3)
for j in range(6):box((724,-75+j*30,-70),(11,14,51),0)
save('Acople',(0,1050,300))
# Acechador: abdomen acorazado, placas solapadas, branquias y espinas.
def shell(p,profile,c,n=14):
 x,y,z=p
 loft([[(x+dx,y+w*cos(j*2*pi/n),z+dz+h*sin(j*2*pi/n)) for j in range(n)] for dx,w,h,dz in profile],c)
def spike(points,c):
 loft([[(x+r*cos(t*pi/5),y+r*sin(t*pi/5),z) for t in range(10)] for x,y,z,r in points],c)
shell((0,0,0),[(-97,7,8,-4),(-71,39,36,6),(-23,52,44,4),(21,47,43,3),(57,31,27,7)],10,20)
for j in range(5):
 x=28-j*24;h=[30,39,38,32,19][j];w=[49,57,55,47,32][j]
 shell((x,0,0),[(-24,w*.76,h*.79,19),(-17,w,h,12),(-7,w*.98,h,10),(12,w*.84,h*.84,9)],5 if j%2 else 0)
 spike([(x-5,0,h+4,11),(x-13,0,h+17,9),(x-36,0,h+32,1)],2 if j==0 else 8)
 for sign in [-1,1]:
  rod((x-14,sign*w*.94,14),(x-9,sign*w*.86,-5),3,13,6)
  spike([(x-5,sign*(w-9),6,9),(x-17,sign*w,22,7),(x-36,sign*(w+9),32,1)],6)
for j in range(4):
 x=18-j*18
 shell((x,0,-18),[(-12,29,16,0),(-5,36,22,0),(5,33,17,0)],3)
save('Quitina',(0,0,86))
shell((0,0,0),[(-41,18,19,-4),(-16,39,36,0),(6,36,30,0),(37,21,16,-5),(47,11,9,-8)],10,20)
shell((0,0,0),[(-36,21,16,18),(-15,40,20,22),(10,34,18,22),(42,17,9,7),(53,4,4,2)],2)
for sign in [-1,1]:
 spike([(-9,sign*24,25,12),(-21,sign*32,49,8),(-53,sign*42,72,1)],2)
 for j in range(3):
  orb((29-10*j,sign*(22+6*j),8+5*j),5-j*.6,14,1,.76)
  spike([(22-j*10,sign*(15+j*5),-9,4),(24-j*10,sign*(16+j*6),-18,3),(30-j*10,sign*(13+j*6),-29,1)],2)
for j in range(3):rod((1+j*8,0,41-j*4),(9+j*8,0,37-j*4),2.6,9)
save('Testa',(55,0,105))
for sign in [-1,1]:
 shell((0,0,0),[(-12,9,10,0),(0,14,17,0),(22,8,13,-8),(41,5,9,-3),(56,1,1,13)],2)
 rod((1,0,9),(26,0,0),4,3)
 break
save('Colmillo',(69,26,99))
# Articulaciones sobre eje X, longitud de referencia 100 cm.
shell((0,0,0),[(0,11,12,0),(21,17,18,0),(56,13,14,1),(90,9,9,1),(101,8,9,0)],5,12)
shell((0,0,0),[(12,15,16,0),(24,19,21,1),(49,17,17,1),(72,13,14,0)],0)
orb((98,0,0),12,3);orb((98,0,0),12.8,6,.62,1)
save('Femur',(0,0,315))
shell((0,0,0),[(-6,11,11,0),(18,12,14,0),(64,6,7,0),(96,3,3,0),(101,.5,.5,0)],2,10)
shell((0,0,0),[(3,11,11,0),(15,16,16,0),(42,11,11,0),(66,7,9,0)],0,10)
rod((18,0,15),(47,0,10),2,13)
save('Garra',(0,0,362))
(D/'Mallas.json').write_text(json.dumps(assets,indent=1))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(D/'Delta.blend'))
