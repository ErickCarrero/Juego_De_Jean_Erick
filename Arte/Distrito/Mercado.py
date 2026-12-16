import bpy,math,random,json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
random.seed(651)
mat=bpy.data.materials.new('M_Distrito');mat.use_nodes=True
nt=mat.node_tree; bs=nt.nodes.get('Principled BSDF')
for k,p in [('Color','Base Color'),('Luz','Emission Color'),('Normal','Normal'),('ORM','Roughness')]:
 t=nt.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(D/('T_Distrito_'+k+'.png')));t.location=(-700,350-330*['Color','Luz','Normal','ORM'].index(k))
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
 name='SM_D_'+name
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
def lantern(p,r):
 x,y,z=p
 lathe(p,[(r*a,r*b) for a,b in [(.54,-1.32),(.84,-1.14),(1,-.72),(1.05,0),(1,.72),(.84,1.14),(.54,1.32)]],12,16)
 for k in range(-4,5):
  disc((x,y,z+k*.26*r),r*(1.067-.009*k*k),r*.036,3)
 for a in range(0,16,2):
  f=a*pi/8
  for s in [-1,1]:rod((x+r*1.07*cos(f),y+r*1.07*sin(f),z),(x+r*.82*cos(f),y+r*.82*sin(f),z+s*r*1.16),r*.035,1,5)
 for s in [-1,1]:
  disc((x,y,z+s*1.34*r),.71*r,.19*r,10);disc((x,y,z+s*1.46*r),.54*r,.09*r,4)
 rod((x,y,z-1.5*r),(x,y,z-2.15*r),.085*r,4)
 lathe((x,y,z-2.15*r),[(.18*r,-.67*r),(.1*r,0),(.17*r,.17*r),(.06*r,.27*r)],9,8)
def bloom(x,y,z,r,axis=2):
 for i in range(8):
  a=i*pi/4
  def h(b,d):
   X=r*d*cos(b);Y=r*d*sin(b)
   return [(x,y+X,z+Y),(x+Y,y,z+X),(x+X,y+Y,z)][axis]
  face([h(a,.19),h(a-.29,.58),h(a,1),h(a+.29,.58)],4)
 ring((x,y,z),r*.16,r*.05,12,16,axis)
# vitrina de boticario con basamento facetado y corona
lathe((0,0,0),[(53,2),(58,7),(58,13),(48,20),(43,63),(54,77),(52,90)],5,8,1,pi/8)
for z,r,h,c in [(10,59,4,4),(19,52,6,3),(24,51,2,13),(67,51,3,4),(78,57,6,0),(85,61,7,4),(91,58,5,10),(96,43,6,3),(100,30,3,13),(164,30,4,4),(168,34,5,5),(172,32,2,13)]:disc((0,0,z),r,h,c,12)
lathe((0,0,173),[(34,0),(24,5),(15,7),(6,14),(2,19)],3,12)
for i in range(8):
 a=2*pi*i/8+pi/8
 rod((49*cos(a),49*sin(a),17),(52*cos(a),52*sin(a),74),3,4,6)
 if i%2==0:rod((28*cos(a),28*sin(a),100),(28*cos(a),28*sin(a),164),1.7,4,6)
box((-50,0,49),(7,83,41),4,3);box((-54,0,49),(2,78,36),10)
save('Vitrina')
# farol
lantern((0,0,0),35);rod((0,0,52),(0,0,166),2,4);save('Farol',(0,0,360))
# Mercancía y artefactos
def jar(x,y,z,r,c):
 lathe((x,y,z),[(.64*r,0),(.97*r,.26*r),(r,1.3*r),(.54*r,1.64*r),(.5*r,1.9*r)],c,10)
 disc((x,y,z+1.87*r),r*.61,r*.22,4,10);disc((x,y,z+.8*r),r*1.03,r*.25,7,10)
def chest(x,y,z,w):
 box((x,y,z+w*.48),(w,w,w*.94),0,w*.08)
 for j in [-1,1]:
  box((x+w*.32*j,y,z+w*.48),(w*.09,w*1.04,w*.98),3)
  box((x,y,z+w*(.48+j*.405)),(w*1.05,w*1.05,w*.09),4,w*.05)
 box((x,y-w*.51,z+w*.48),(w*.33,w*.055,w*.28),5)
for i in range(4):
 if i==0:
  lathe((0,0,0),[(8,-19),(10,-15),(6,-4),(8,5)],7,12)
  lathe((0,0,0),[(7,1),(18,5),(17,9),(11,15),(3,17)],6,14)
  disc((0,0,5),18.3,1.5,13)
  for j in range(6):disc((11*cos(j*pi/3),11*sin(j*pi/3),13.6),2.5,1.8,15,6)
 if i==1:
  for j in [-1,0,1]:
   h=27-abs(j)*14
   lathe((j*6,0,0),[(3,-26),(7,-12),(6,h-12),(.25,h)],13 if j else 6,5)
  disc((0,0,-15),10,4,4,8)
 if i==2:
  lathe((0,0,0),[(5,-19),(14,-13),(17,-6),(16,4),(11,14),(5,19),(1,20)],7,16)
  for z,r in [(-8,17),(-3,17.5),(2,17)]:disc((0,0,z),r,2,4 if z!=-3 else 14,12)
 if i==3:
  chest(0,0,-15,31);ring((0,0,0),18,2,11,10,1)
 save(['Hongo','Cristal','Huevo','Carga'][i],(-110,i*60,32))
# Estantería de módulos, con cajoneras, tarros y estuches
box((0,27,133),(303,6,264),10)
for x in [-150,0,150]:
 box((x,0,139),(10,66,276),0,2)
 for z in [14,207,254]:box((x,0,z),(14,70,7),4,3)
for z in [9,71,126,184,243,266]:
 box((0,0,z),(310,68,9),0,3);box((0,-34,z),(304,3,3),4)
 if z>100:box((0,-26,z-6),(290,5,3),12)
for i in range(6):
 x=-123+49*i
 box((x,0,40),(46,62,49),5,4);box((x,-33,40),(38,4,39),1,2);ring((x,-37,41),6,1.6,4,12,1)
for j in range(3):
 for i in range(8):
  x=-129.5+37*i
  if (j+i)%4==0:chest(x,0,76+56*j,31)
  else:jar(x,-4,76+56*j,random.uniform(10,16),random.choice([6,7,8,9,11,5]))
for x in [-105,-52,0,52,105]:
 box((x,-37,239),(49,4,38),8);bloom(x,-40,238,14,1)
save('Botica',(0,420,0))
# Pórticos de columna en celosía y ménsulas; sección transversal de la tienda
for s in [-1,1]:
 y=s*1270
 lathe((0,y,0),[(42,2),(48,20),(33,65),(28,120),(29,448),(52,503),(55,551)],1,12)
 for z,r in [(26,47),(68,37),(114,33),(380,35),(407,39),(460,47),(503,63)]:
  disc((0,y,z),r,10,4,12);disc((0,y,z+8),r,5,10,12)
 for i in range(4):
  box((0,s*(1230-i*55),448+i*29),(88+24*i,155+i*122,23),0,6)
  box((0,s*(1151-i*116),448+i*29),(68+19*i,10,17),4,3)
 for h,c,r in [(0,1,18),(27,4,4)]:
  pts=[(0,s*(1256-950*i/14),315+245*sqrt(i/14)+h) for i in range(15)]
  for p,q in zip(pts,pts[1:]):rod(p,q,r,c,8)
 for j in range(3):
  k=350+j*250
  box((0,s*k,544),(89,72,57),1,4)
  box((0,s*k,516),(65,57,10),4,3)
box((0,0,565),(54,2600,56),0,8)
box((0,0,538),(57,2530,7),4)
save('Portico',(550,0,0))
# Mostrador de laca tallada
box((0,0,55),(122,498,102),5,12)
for z,w,h,c in [(9,138,16,0),(18,135,5,4),(83,135,7,4),(96,149,16,0),(105,147,4,4),(108,143,3,1)]:
 box((0,0,z),(w,500+w-120,h),c,9)
for j in range(-2,3):
 y=j*97
 box((-63,y,50),(5,92,55),3,2);box((-66,y,50),(3,86,48),1)
 bloom(-68,y,50,22,0)
for i in range(5):jar(0,-190+i*31,110,13,[9,6,7,8,5][i])
box((0,151,125),(57,68,35),2,6)
for j in range(6):box((-30,129+j*9,127),(5,5,23),4)
save('Mostrador',(740,0,0))
# Fachada de tejado curvo. Visto desde -X.
for s in [-1,1]:
 y=s*380
 lathe((0,y,0),[(32,2),(42,21),(27,37),(23,353),(34,388)],1,12)
 for z in [22,66,301,360]:disc((0,y,z),34,9,4,12)
 rod((0,y,274),(0,y+s*115,379),15,0,8)
 lantern((-56,s*448,276),46)
 rod((-56,s*448,344),(-56,s*448,436),4,4)
for i in range(-24,25):
 y=i*23
 def roof(k):return (-128+k*51,y,388+124*(k/7)**1.75+75*(i/24)**4*(1-k/11))
 for j in range(7):
  p=V(roof(j));q=V(roof(j+1));v=V((0,12,0))
  face([p-v,q-v,q+v,p+v],5 if i%2 else 2)
  rod(p,q,6,5 if i%3 else 3,6)
 for d,r,c in [(0,10,4),(5,6,5)]:rod(V(roof(0))-V((12+d,0,0)),V(roof(0))-V((5+d,0,0)),r,c,10)
 box((-113,y,roof(0)[2]-16),(26,24,23),1)
for i in range(-5,6):
 y=i*62
 h=83+14*cos(i*pi/3)
 box((-57,y,377-h*.5),(7,59,h),8 if i%2 else 9)
 box((-62,y,383-h),(3,60,4),4)
 bloom(-62,y,340,22,0)
box((-141,0,439),(16,368,91),4,7)
box((-150,0,439),(6,354,78),10)
for s in [-1,1]:bloom(-155,s*143,439,29,0)
save('Santuario',(940,0,0))
# Gran disco celeste con aro de bronce y rayos de luz
rod((0,0,0),(11,0,0),210,12,64)
for r,t,c in [(208,11,3),(220,3,15),(239,7,4),(257,2,12)]:ring((-8,0,0),r,t,c,80,0)
for i in range(48):
 a=i*pi/24
 rod((-2,230*cos(a),230*sin(a)),(-2,262*cos(a),262*sin(a)),3,4,5)
for j in range(-6,7):box((-12,0,j*29),(6,2*sqrt(210**2-(j*29)**2),4),3)
bloom(-16,0,0,159,0)
save('Sol',(1180,0,287))
# Puerta con embutido radial
box((0,0,150),(12,244,300),10,4)
for i in range(-4,5):box((-8,i*26,150),(7,24,284),0 if i%2 else 1,2)
for s in [-1,1]:
 box((0,s*127,159),(40,32,318),1,4)
 for z in [18,42,261,301]:box((0,s*127,z),(49,43,9),4,3)
 lantern((-37,s*178,229),25)
 rod((-37,s*178,261),(-37,s*178,307),3,3)
for z,w,h,c in [(303,398,22,4),(324,376,27,5),(344,354,45,10),(371,398,13,4),(389,430,25,5)]:box((-8,0,z),(73,w,h),c,6)
for r,t,c in [(92,5,4),(77,2,12),(58,3,3)]:ring((-16,0,150),r,t,c,48,0)
bloom(-21,0,150,53,0)
box((-24,0,150),(3,4,291),10)
save('Puerta',(1150,-775,0))
# Suelo de parquet en espiga, banda de brocado, medallón y guardas.
for s in [-1,1]:
 for j in range(11):
  y=s*(235+j*104)
  for i in range(-10,10):
   x=i*237+118.5
   for a in [-1,1]:
    p=x+118.5*a
    face([(x,y-51,2.15),(p,y-51+s*37*a,2.15),(p,y+51+s*37*a,2.15),(x,y+51,2.15)][::a],0)
 for y,w,c in [(184,49,5),(161,5,4),(207,6,4),(147,2,4),(793,8,3),(801,3,4)]:
  box((0,s*y,2.42),(4736,w,.26),c)
 for i in range(-24,25):
  x=i*96
  bloom(x,s*184,2.8,20,2)
  box((x+48,s*184,2.82),(36,3,.22),4)
for i in range(-12,12):box((i*197+98.5,0,2.26),(197,320,.34),8)
for i in range(-5,6):
 ring((i*422,0,2.76),99,.96,3,48)
 bloom(i*422,0,3.02,79,2)
save('Parquet')
# Paneles de pared y artesonado de techo
for s in [-1,1]:
 for z,h,c in [(46,90,0),(109,15,4),(296,350,2),(504,62,1),(552,20,4)]:box((0,s*1318,z),(4740,3,h),c)
 for x in range(-2200,2201,200):
  if abs(x)<380:continue
  box((x,s*1306,285),(15,12,552),0)
  for k in [-1,1]:box((x+k*8,s*1299,285),(3,4,552),3)
 for y in [0,410,825,1180]:
  if y or s==1:
   box((0,s*y,568),(4740,53,48),1)
   box((0,s*y,542),(4740,40,6),4)
 for x in [-1800,-960,960,1800]:
  for z in (316,483):box((x,s*1296,z),(335,20,12),4)
  for k in [-1,1]:box((x+k*157,s*1296,400),(14,20,175),4)
 for j in range(7):
  y=s*(211+j*165)
  for X in [-2366,2366]:
   box((X,y,292),(8,162,586),2)
   box((X-12*(1 if X>0 else -1),y+69,297),(19,12,590),0)
for x in (-2360,2360):
 box((x,0,500),(12,410,190),5)
 for j in [-1,1]:box((x,j*210,216),(30,38,428),1,5)
for i in range(-6,6):
 x=395*i+197.5
 for j in range(-3,3):
  y=428*j+214
  box((x,y,596),(391,423,5),10)
  for s in [-1,1]:
   box((x+174*s,y,591),(6,365,5),3);box((x,y+181*s,591),(355,6,5),3)
  if j in [-1,0]:bloom(x,y,587,132)
save('Artesonado')
# Cerámica y hojas curvas
lathe((0,0,0),[(27,0),(42,13),(45,52),(36,69),(43,73),(42,79)],5,16)
for z,r in [(12,43),(48,46),(74,44)]:disc((0,0,z),r,5,4)
for j in range(32):
 a=j*2.4;h=random.uniform(47,158);r=random.uniform(34,112)
 def leaf(t,k):
  w=k*sin(t*pi)*random.uniform(13,19)
  return (r*t*cos(a)+w*sin(a),r*t*sin(a)-w*cos(a),73+sin(t*2.15)*h-(t*t*44))
 for i in range(5):
  t=i/5+.001;v=(i+1)/5-.001
  face([leaf(t,-1),leaf(t,1),leaf(v,1),leaf(v,-1)],6 if j%3 else 5)
save('Jardin',(700,590,0))
# Arcón de almacenaje con refuerzos
chest(0,0,0,80)
for s in [-1,1]:
 rod((-42,-30*s,9),(-42,30*s,67),4,4,6)
save('Arcon',(400,0,0))
# Puente. Consola naval acorazada
for z,d,w,h,c in [(9,104,300,18,10),(22,102,295,9,4),(53,91,272,62,2),(85,107,306,13,11),(93,111,309,6,5),(97,99,297,3,10)]:
 box((0,0,z),(d,w,h),c,14)
box((33,0,157),(23,267,123),2,9)
for s in [-1,1]:
 box((11,s*129,156),(24,21,136),5,6)
 box((-3,s*129,157),(5,8,106),13,2)
 box((7,0,155+s*57),(18,267,9),3,4)
 rod((-47,s*130,97),(17,s*129,193),9,11)
 for k in range(6):
  box((-14,s*(30+k*14),100),(32,10,4),5,2)
  box((-14,s*(30+k*14),103),(19,5,2),13 if k%2 else 12)
  rod((-48,s*(26+k*16),26),(-48,s*(47+k*16),76),4,3)
for z,r,h,c in [(4,41,8,10),(12,34,8,11),(31,11,40,5),(51,40,8,4),(57,36,4,10)]:disc((-130,0,z),r,h,c,8)
box((-162,0,90),(12,62,71),2,6)
for s in [-1,1]:rod((-161,s*32,65),(-161,s*32,122),3,4)
bloom(-169,0,90,22,0)
save('Terminal',(-500,0,0))
# Cuna modular
box((0,-40,55),(70,7,125),10,3)
for j in range(-4,5):box((0,-35,53+j*11),(58,3,3),5)
for z,r,h,c in [(-29,38,10,2),(-20,31,13,11),(-13,34,3,13),(-7,37,7,2),(-3,32,4,4),(118,26,4,13),(125,32,9,10),(132,34,5,3)]:
 disc((0,0,z),r,h,c,12)
for s in [-1,1]:
 for start,end,r,c in [((33*s,-6,0),(33*s,-6,120),5,11),((32*s,0,77),(18*s,0,119),4,4),((32*s,-3,25),(32*s,-3,77),3,13)]:rod(start,end,r,c)
 box((s*23,34,-17),(8,6,19),3,2)
box((0,31,-19),(65,5,22),2,3)
save('Dique',(-500,333,0))
# Proyector con emisores y cables
lathe((0,0,0),[(100,1),(109,10),(100,21),(61,29),(55,69),(82,87),(74,99)],2,32)
for z,r,c in [(9,111,4),(19,104,13),(68,63,4),(83,79,11),(93,82,13),(99,75,4)]:disc((0,0,z),r,5,c,32)
for i in range(24):
 a=i*pi/12
 rod((92*cos(a),92*sin(a),16),(68*cos(a),68*sin(a),86),5,3 if i%2 else 11)
 rod((82*cos(a),82*sin(a),30),(75*cos(a),75*sin(a),66),2,13)
save('Proyector',(-790,0,0))
# Revestimiento industrial curvo de los laterales del casco
for s in [-1,1]:
 for i in range(14):
  a=i*pi/28;b=(i+1)*pi/28
  p=(0,s*(267+162*cos(a)),243+162*sin(a));q=(0,s*(267+162*cos(b)),243+162*sin(b))
  rod(p,q,14,2)
  for j in [-1,1]:rod(V(p)+V((j*12,0,0)),V(q)+V((j*12,0,0)),4,4)
  if i%3==0:rod(V(p)-V((0,7*s,10)),V(q)-V((0,7*s,10)),6,13)
 for j in range(5):box((0,s*(55+j*50),399),(33,45,18),11,4)
box((0,0,410),(54,551,16),10,4)
save('Cuaderna',(-1200,0,0))
# Tatami y rosetón de la sala de entrenamiento
for x in range(-5,6):
 for y in range(-6,7):
  box((x*240,y*177,4.75),(239,176,.65),7 if (x+y)%2 else 0)
  for s in [-1,1]:box((x*240,y*177+84*s,5.35),(238,7,.45),5)
for r,t,c in [(489,17,8),(457,7,3),(420,3,1),(158,8,4)]:ring((150,0,5.7),r,min(t,1.2),c,96)
disc((150,0,5.93),154,.2,8,64);bloom(150,0,6.3,133)
save('Tatami',(0,3100,0))
# celosía retroiluminada
box((0,0,0),(402,12,314),7)
for i in range(-7,8):box((26*i,-10,0),(5,13,321),0)
for j in range(-3,4):box((0,-13,j*49),(398,8,6),1)
for s in [-1,1]:
 box((s*201,0,0),(13,35,344),3,3)
 box((0,-11,s*163),(425,35,10),3,3)
ring((0,-23,0),113,7,4,64,1)
bloom(0,-32,0,105,1)
save('Celosia',(0,1450,300))
# Carcasa viva y máscara del mismo enemigo. Pivotes en las articulaciones de la animación existente.
def oval(p,s,c,n=16):
 lathe(p,[(s[0]*cos(a),s[2]*sin(a)) for a in [-1.5,-1.14,-.77,-.38,0,.38,.77,1.14,1.5]],c,n,s[1]/s[0])
oval((0,0,0),(47,47,48),10)
for s in [-1,1]:
 for a in (-1,1):
  oval((a*22,s*28,-35),(15,14,15),2,10)
  for j in (-1,0,1):oval((a*22+10,s*28+j*6,-43),(7,3,4),7,8)
 for j in range(3):
  z=-13+j*11
  lathe((-5,s*(37-j*1.6),z),[(19,0),(22,3),(20,9),(15,16)],8 if j==1 else 5,12,.61)
  lathe((-5,s*(37-j*1.6),z),[(22,2),(22.4,4)],4,12,.61)
 for i in range(3):
  rod((-28+16*i,22*s,27),(-38+14*i,30*s,46+4*i),4,3)
for j in range(4):
 lathe((0,0,0),[(42-j*2,14+j*5),(46-j*2,17+j*5),(43-j*2,22+j*5)],9 if j%2 else 8,20)
for j in range(9):
 a=j*2*pi/9
 oval((45*cos(a),45*sin(a),14),(4.3,4.3,5.2),4,8)
save('Caparazon',(-400,700,75))
oval((0,0,0),(49,49,49),2,20)
for s in [-1,1]:
 oval((36,s*19,11),(10,18,15),10,12)
 rod((47,s*6,18),(38,s*40,33),5.5,9)
 rod((47,s*6,22),(38,s*40,37),2.1,4)
 for j in range(3):
  rod((44,s*12,-5-j*7),(32,s*37,-1-j*7),3.4,4 if j==1 else 8)
 lathe((42,19*s,-17),[(2,-16),(5,0),(4,5)],7,9)
oval((40,0,-13),(11,17,12),1,12)
oval((50,0,-9),(4,10,5),10,10)
for j in range(3):
 box((47-j*2,0,24+j*6),(4,13-j*3,4),4)
save('Mascara',(-343,700,120))
lathe((0,0,0),[(40,-50),(51,-38),(44,-10),(36,14),(22,35),(4,61)],7,12)
for z,r,c in [(-32,53,4),(-24,49,1),(-13,47,3),(3,41,4)]:disc((0,0,z),r,6,c,12)
save('Cuerno',(-340,730,167))
# Vestuario de los clientes, con el color de especie visible en la cabeza original
lathe((0,0,0),[(46,-41),(56,-37),(49,-12),(42,7),(53,36),(33,51)],5,16)
for z,r,c in [(-37,56,4),(-30,54,6),(2,50,8),(8,49,9),(42,52,8),(47,50,4)]:disc((0,0,z),r,6,c)
for s in [-1,1]:
 oval((4,s*24,-42),(24,18,8),10,10)
 oval((6,s*48,18),(22,19,21),1,10)
 oval((20,s*48,3),(14,12,10),7,10)
 rod((45,26*s,39),(52,0,10),3,4)
bloom(54,0,2,12,0)
save('Abrigo',(-900,700,50))
lathe((0,0,0),[(58,29),(64,33),(43,40),(32,51),(19,55),(7,64)],1,20)
disc((0,0,33),65,3,4,20);disc((0,0,42),43,6,5,20)
for s in [-1,1]:
 ring((43,s*17,10),12,2.7,3,16,0)
 rod((42,30*s,12),(4,51*s,8),2,4)
 oval((0,47*s,3),(11,7,19),4,10)
 rod((0,49*s,-9),(0,50*s,-38),3,9)
save('Tocado',(-900,700,128))
# Marco de contratos, con espacio central para las hojas en movimiento
for s in [-1,1]:
 box((s*256,0,225),(26,42,292),1,7)
 for z in (89,119,333,357):box((s*256,0,z),(34,48,10),4,3)
 lantern((s*311,0,251),24)
 rod((s*311,0,288),(s*311,0,372),2,4)
for z,r,c in [(87,17,3),(100,6,4),(356,12,4),(369,19,5),(379,5,12)]:
 box((0,0,z),(664 if z>360 else 555,52,r),c,4)
box((0,0,430),(497,20,80),5,6)
for x in [-205,205]:bloom(x,13,429,31,1)
save('Tablon',(-400,800,0))

(D/'Mallas.json').write_text(json.dumps(assets,indent=1))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Distrito.blend'))
