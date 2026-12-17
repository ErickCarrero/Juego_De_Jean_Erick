import bpy,math,random,json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
# Atlas de esmaltes, cobre, aislamiento, juntas y luces generado en Blender.
import numpy as np
N=512
rng=np.random.default_rng(399)
y,x=np.mgrid[0:N,0:N]/N
palette='272f3b 9b3521 f8e0b4 aa5d34 ffa130 174452 398987 a4abb0 536277 e66617 070f20 6a483a ffc36a 48eef5 ff501b bde2ff'.split()
maps=np.ones((4,N*4,N*4,4),dtype=np.float32)
def cloud(k,l):
 u=rng.normal(0,1,(k,l))
 return np.repeat(np.repeat(u,N//k,0),N//l,1)
for i,hexcode in enumerate(palette):
 col=np.array(list(bytes.fromhex(hexcode)))/255
 dust=cloud(512,512)*.027+cloud(64,64)*.018+cloud(8,8)*.009
 edge=np.minimum.reduce([x,y,1-x,1-y])
 chips=(edge<.043+cloud(64,64)*.009+cloud(256,256)*.006)&(cloud(128,128)>.18)
 h=dust.copy()
 if i==11:
  t=x+np.sin(7*y)*.012+np.sin(16*y+8*x)*.007
  h+=np.sin(t*352)*.061+np.sin(t*122)*.077+cloud(4,256)*.056
 elif i==8:
  a=(x+y)*10;b=(x-y)*10
  h+=((abs(a%1-.5)<.085)&(abs(b%1-.5)<.34))*.042
 elif i==7:h+=cloud(512,4)*.044
 if i<12:h-=chips*.32
 albedo=np.clip((1+h[...,None])*col,0,1)
 rough=[.53,.45,.44,.43,.45,.62,.41,.35,.59,.42,.72,.6]+[.45]*4
 metal=[.52,.24,.12,.75,.19,.32,.2,.87,.49,.16,.06,.02]+[0]*4
 orm=np.stack([np.clip(.95+h,0,1),rough[i]+h*.5,metal[i]+chips*.1],2)
 dy,dx=np.gradient(h);n=np.stack([-dx,dy,np.ones_like(dx)],2);n=n/np.linalg.norm(n,axis=2,keepdims=True)*.5+.5
 if i==11:
  # Proyección esférica con relieve continental, nubes, terminador y dispersión atmosférica.
  u=(x-.035)*2*np.pi/.93
  v=(y-.035)*np.pi/.93-np.pi/2
  X=np.cos(v)*np.cos(u);Y=np.cos(v)*np.sin(u);Z=np.sin(v)
  def noise(a,b,c,k,seed):
   g=np.random.default_rng(seed).normal(size=(64,64,64))
   A,B,C=[t*k for t in [a,b,c]]
   p,q,r=[np.floor(t).astype(int) for t in [A,B,C]]
   f,h,l=[(t%1)**2*(3-2*(t%1)) for t in [A,B,C]]
   return sum(g[(p+j)%64,(q+m)%64,(r+n)%64]*(f if j else 1-f)*(h if m else 1-h)*(l if n else 1-l) for j in range(2) for m in range(2) for n in range(2))
  def fract(a,b,c,f,seed):
   return sum(noise(a,b,c,f*2**j,seed+j)*.58**j for j in range(6))
  land=fract(X,Y,Z,3.2,67)
  warp=noise(X,Y,Z,4,132)*.055
  clouds=fract(X+warp,Y-warp,Z*2.2+warp,6,128)
  def blend(a,b,r):
   t=np.clip(r,0,1)[...,None]
   return np.array(a)*(1-t)+np.array(b)*t
  surf=blend([.025,.105,.24],[.09,.64,.67],(land+.75)*.93)
  rock=blend([.21,.36,.25],[.81,.64,.41],land*.56)
  surf=blend(surf,rock,(land-.24)*18)
  surf=blend(surf,[.73,.93,1],(np.abs(Z)+land*.047-.8)*9)
  surf=blend(surf,[.96,.99,1],(clouds+.24)*.6)
  sun=-.25*X-.87*Y+.42*Z
  rim=(1-np.clip(-.93*X-.34*Y-.04*Z,0,1))**3
  rgb=surf*(.065+.96*np.clip(sun*1.58+.12,0,1)**.65)[...,None]
  rgb+=np.array([.083,.23,.38])*np.clip(.5+sun,0,1)[...,None]
  rgb+=np.array([.27,.64,.93])*(rim*np.clip(.4+sun,0,1))[...,None]
  city=(np.abs(land-.35)<.18)&(sun<-.18)&(clouds<.48)&(dust>.027)
  rgb[city]+=[.83,.54,.22]
  albedo=np.clip(rgb,0,1);orm[:]=[1,1,0];n[:]=[.5,.5,1]
 for j,val in enumerate([albedo,orm,n,albedo if i>=12 else (albedo*.79 if i==11 else albedo*0)]):
  a=i%4*N;b=i//4*N;maps[j,b:b+N,a:a+N,:3]=val
for k,data in zip(['Color','ORM','Normal','Luz'],maps):
 im=bpy.data.images.new(k,width=N*4,height=N*4,alpha=False)
 im.colorspace_settings.name='Non-Color'
 im.pixels.foreach_set(data[::-1].copy().ravel())
 im.filepath_raw=str(D/('T_Forja_'+k+'.png'));im.file_format='PNG';im.save();bpy.data.images.remove(im)
del maps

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
 o.location=(len(assets)%5*1550,len(assets)//5*1500,0);verts.clear();faces.clear();uvs.clear()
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
# Real layered orbital port, planet, satellites and far gantries. +X is outboard.
box((4990,0,0),(35,18200,9900),10)
for s in [-1,1]:
 box((2500,s*9050,0),(5000,50,9980),10)
 box((2500,0,s*4900),(5000,18200,65),10)
for i in range(1140):
 x=random.randrange(3500,4870);y=random.randrange(-8700,8700);z=random.randrange(-3100,4200)
 r=random.choice([3,4,5,7,8]);rod((x,y,z),(x+1,y,z),r,random.choice([12,13,15,15]),5)
 if i%20==0:
  for w,h in [(3,49),(36,3)]:box((x-1,y,z),(1,w,h),15)
save("Cielo")
# Mundo oceánico, sin aros. UV equirectangular continua.
for i in range(64):
 def row(j):
  b=-pi/2+.0001+(pi-.0002)*j/64;r=810*cos(b);h=810*sin(b)
  return [(r*cos(t*pi/64),r*sin(t*pi/64)*.938-h*.347,h*.938+r*sin(t*pi/64)*.347) for t in range(128)]
 lower=row(i);upper=row(i+1)
 for l in range(128):
  m=(l+1)%128
  face([lower[l],lower[m],upper[m],upper[l]],11)
  uvs[-4:]=[((3+.035+.93*u/128)/4,1-(2+.035+.93*v/64)/4) for u,v in [(l,i+1),(l+1,i+1),(l+1,i),(l,i)]]
save('Aurea')
# Dársenas escalonadas y torres de navegación
for j in range(18):
 y=(j-8)*376;x=random.randrange(-185,380);z=random.randint(-380,70)
 box((x,y,z-690),(296,345,1340),0,14)
 box((x,y,z-74),(334,359,54),8,9)
 box((x,y,z-36),(350,364,13),3,5)
 for k in range(6):
  box((x-153,y,z-145-96*k),(16,340,31),10,3)
  for l in range(5):
   if random.random()>.26:box((x-166,y+61*l-122,z-145-96*k),(13,44,11),random.choice([12,13,15]))
 if j%4==0:
  for m in [-1,1]:rod((x,y+m*68,z-26),(x,y+m*25,z+302),12,7,8)
  for l in range(4):
   a=65-l*10
   rod((x,y-a,z+72*l),(x,y+a-10,z+72*l+72),7,3)
  box((x,y,z+294),(111,139,50),0,13)
  box((x,y,z+323),(121,151,12),13,4)
  rod((x,y,z+326),(x,y,z+482),7,7);orb((x,y,z+485),11,14)
 elif j%3==0:
  for l in [-1,0,1]:
   lathe((x,y+l*105,z-23),[(45,0),(45,130),(36,149),(12,156)],7,16)
   disc((x,y+l*105,z+87),47,11,9)
 else:
  for l in range(3):box((x,y+l*95-95,z+14),(192,87,73),[8,5,3][l],7)
save('Puerto')
# Freighter +Y
box((0,0,0),(84,375,57),0,18)
for i in range(5):
 y=-123+i*58
 box((0,y,11),(118,54,75),[9,2,5,9,3][i],7)
 for j in [-1,1]:
  for z in [0,12,24]:box((j*59,y,z),(3,44,5),0)
box((0,163,17),(94,86,90),2,21)
box((0,171,35),(99,72,25),13,15)
for s in [-1,1]:
 rod((s*51,-90,0),(s*51,-213,0),32,7,12)
 rod((s*51,-210,0),(s*51,-244,0),23,13,12)
 box((s*71,-136,26),(49,96,13),9,7)
 orb((s*92,-126,32),6,14)
save('Remolque')
# Hull sections
for s in [-1,1]:
 box((0,479*s,302),(97,48,605),0,10)
 box((-28,461*s,307),(45,17,394),7,6)
 for z in [93,496]:
  box((0,465*s,z),(118,71,57),9,7)
  rod((-51,s*454,z),(-53,s*351,z+(-1 if z>300 else 1)*85),14,7)
for z,h in [(38,114),(559,108)]:
 box((0,0,z),(74,974,h),0,6)
 for j in range(-3,4):plate(-38,j*132,z,128,77,2 if z>300 else 8)
for z in [101,506]:
 box((0,0,z),(95,947,13),7,4)
 box((-49,0,z),(3,836,5),13)
for y in [-302,302]:box((0,y,300),(33,11,410),8,5)
save('Bahia')
box((0,0,302),(28,500,614),0,6)
for i in [-1,1]:
 for j in range(3):plate(-16,117*i,102+j*197,225,191,8 if j!=1 else 5)
 for z in [45,517]:vent(-31,i*117,z,175,62)
 box((-22,i*217,298),(14,16,257),12,2)
save('Mamparo')
# Exposed painted steel ribs
for s in [-1,1]:
 for y,z,w,h,c in [(1266,175,95,361,0),(1266,52,122,89,9),(1266,220,104,148,2),(1266,350,115,48,9),(925,551,427,82,0),(939,549,271,93,2)]:
  box((0,s*y,z),(88,w,h),c,9)
 rod((0,s*1266,348),(0,s*1100,551),56,0,8)
 rod((0,s*1215,338),(0,s*1072,514),24,9,8)
 piston((0,s*1200,328),(0,s*935,507),10,7)
 box((0,s*695,550),(104,77,97),9,7)
 for j in [-1,1]:
  rod((j*47,s*695,550),(j*55,s*695,550),22,7,8)
 box((0,s*384,547),(79,578,64),8,7)
 box((0,s*394,505),(66,306,25),10,6)
 for j in [-1,1]:box((j*13,s*394,491),(17,269,7),12,2)
box((0,0,541),(102,301,77),0,10);vent(-52,0,537,244,68)
save("Costilla")
box((0,0,590),(498,2636,25),0)
for i in range(-4,5):
 box((0,i*285,575),(483,274,19),8,6)
for s in [-1,1]:
 for y,r,c in [(750,28,9),(825,19,5),(881,21,7)]:
  rod((-251,y*s,502),(251,y*s,502),r,c,12)
  for x in [-176,176]:rod((x-8,y*s,502),(x+8,y*s,502),r+6,10,12)
 cable([(-250,s*616,515),(-95,s*616,458),(70,s*616,450),(250,s*616,515)],6,10)
save('Techo')
# La huella se pinta en la cara de cubierta sin placas coincidentes.
box((0,0,0),(499,499,2),8)
save('Plancha')
for sign in [-1,1]:
 for j in range(4):
  xx=j*125-187.5
  face([(xx-34,sign*194,0),(xx+34,sign*194,0),(xx+45,sign*213,0),(xx-23,sign*213,0)],4)
box((0,0,-3),(1,1,1),0)
save('Carril')
# refinery counter with twin drawer stacks, inspection instruments and balance
box((0,0,47),(103,483,90),0,17)
for s in [-1,1]:
 for j in range(3):
  plate(-52,s*157,23+j*26,140,24,5)
  box((-61,s*157,23+j*26),(5,58,6),7,2)
 for y in [72,231]:box((-53,y*s,49),(17,13,91),9,4)
plate(-53,0,50,120,73,2);wheel(-71,0,51,33)
box((0,0,96),(125,501,11),3,8);box((0,0,103),(124,497,9),3,8)
box((-63,0,93),(3,451,4),12)
for i in range(3):
 box((0,147,112+i*8),(58,99,8),[7,5,2][i],4,.08*i)
piston((11,-138,111),(11,-138,178),6,7)
box((8,-138,175),(27,104,54),8,9);box((-6,-138,175),(4,92,43),10,2)
for i in range(14):
 h=random.uniform(3,33);box((-9,-176+i*6,157+h/2),(1,4,h),13 if i<11 else 12)
box((-18,-137,117),(52,109,17),5,4)
for i in range(12):
 for j in range(4):box((-36+j*11,-179+i*8,127),(7,6,3),[7,2,7,9][j],1)
for z,r,c in [(113,35,10),(119,26,7),(126,21,5),(131,29,3)]:disc((0,38,z),r,7,c,20)
ring((0,38,136),25,2,13)
save("Caja")
# inventory racks
box((0,0,266),(40,310,524),0,7)
for s in [-1,1]:
 box((-49,148*s,252),(84,14,493),9,3)
 piston((-88,147*s,29),(-88,147*s,435),6,8)
for j in range(5):
 z=29+j*88
 box((-54,0,z),(93,297,12),3,4)
 box((-73,0,z+79),(14,239,4),12)
 for i in range(6):
  y=i*45-112;h=random.randrange(31,62)
  if (i+j)%3:
   lathe((-59,y,z+6),[(16,0),(18,5),(18,h-8),(12,h)],random.choice([3,6,1,7,5]),12)
   disc((-59,y,z+h+8),14,7,4,12);disc((-59,y,z+h*.55),18.4,13,2,12)
   box((-78,y,z+h*.55),(2,10,7),10)
  else:
   box((-57,y,z+29),(55,41,44),2,3)
   box((-57,y,z+40),(56,43,7),9,3)
   box((-85,y,z+25),(3,27,12),5)
vent(-54,0,477,275,60)
save('Stock')
box((0,0,265),(34,312,525),0,8)
for s in [-1,1]:
 box((-43,s*142,255),(96,21,510),8,5)
 for z in [49,238,437]:box((-45,s*143,z),(104,26,28),9,3)
for j in range(3):
 z=15+j*151
 box((-45,0,z),(101,284,13),7,3)
 for k in range(3):
  y=(k-1)*88
  if j==1:
   lathe((-51,y,z),[(33,8),(35,21),(35,101),(26,119),(12,125)],6 if k==1 else 7,16)
   for t in (18,99):disc((-51,y,z+t),37,8,3,16)
   disc((-51,y,z+130),14,9,9)
   box((-87,y,z+59),(4,42,42),5,2)
   box((-90,y,z+59),(4,10,25),13)
  else:
   box((-54,y,z+61),(79,80,107),2 if (k+j)%2==0 else 5,8)
   for t in [21,98]:box((-54,y,z+t),(84,82,11),9,4)
   for t in [-26,26]:box((-54,y+t,z+58),(85,8,109),0,2)
   box((-94,y,z+70),(3,39,17),7)
 box((-83,0,z+137),(9,258,6),13)
vent(-56,0,489,238,68)
save('Reserva')
for j in range(4):
 box((0,0,[10,26,65,87][j]),([105,93,89,103][j],)*2+([16,19,47,9][j],),[0,9,5,7][j],8)
for i in [-1,1]:
 for j in [-1,1]:
  piston((i*43,j*43,16),(i*43,j*43,85),5,9)
for z,r,c in [(91,46,10),(94,40,7),(97,33,13),(99,30,5)]:disc((0,0,z),r,4,c,24)
plate(-50,0,52,84,44,10)
for s in [-1,1]:
 box((0,45*s,53),(56,5,31),2,2)
 for i in range(6):box((-20+i*8,49*s,53),(4,3,16),0)
for z in [101,163]:ring((0,0,z),26,2,3,32)
save("Expositor")
box((0,0,41),(81,81,78),5,8)
for z in [9,69]:box((0,0,z),(86,86,9),7,5)
for s in [-1,1]:box((0,24*s,41),(88,9,82),9,4)
box((-41,0,40),(3,36,23),2)
save('Carga')
# service hatch
box((0,0,289),(26,464,578),0,5)
for s in [-1,1]:
 plate(-18,s*92,151,174,295,8)
 box((-26,s*88,176),(7,154,44),9,2)
 for i in range(5):box((-31,s*(42+i*24),176),(4,9,38),10)
 box((-32,s*161,210),(12,9,167),13)
 box((-24,s*199,208),(54,31,409),2,4)
 vent(-28,s*91,67,130,71)
vent(-20,0,460,310,109)
plate(-27,0,345,334,78,5)
save('Esclusa')
plate(0,0,0,431,101,0);plate(-12,0,0,410,85,5)
for s in [-1,1]:
 box((-21,s*186,0),(5,6,55),12)
 rod((0,s*162,40),(0,s*162,178),5,7)
save('Letrero')
# sparring hall: segmented steel octagon, staggered hazard zones
for i in range(10):
 for j in range(8):
  x=i*280-1260;y=j*300-1050
  box((x,y,2),(278,298,3.7),0 if abs(x)>990 or abs(y)>800 else 8,4)
for i in range(8):
 a=i*pi/4
 for r,t,c in [(658,16,10),(682,7,9),(718,3,12),(759,2,7)]:
  ring((0,0,4),r,t,c,1,2,a,a+pi/4)
 for j in range(10):
  b=a+.09+j*.066
  box((619*cos(b),619*sin(b),4.1),(34,12,.5),4 if j in [0,9] else 7,0,b)
 for r in [310,330,518]:ring((0,0,4),r,3,5,8,2,a+.07,a+.72)
 for t in [-1,1]:rod((835*cos(a),835*sin(a),4),(1030*cos(a)+t*42*sin(a),1030*sin(a)-t*42*cos(a),4),2,9)
save('Octava')
box((0,0,345),(50,485,685),0,9)
for y in [-182,182]:
 box((-38,y,350),(81,65,656),8,13)
 piston((-90,y,47),(-90,y,556),16,9)
 box((-64,y,578),(70,83,81),9,6)
 box((-109,y,577),(10,13,64),12,2)
for z in [88,273,457]:plate(-27,0,z,260,174,5)
for z in range(49,492,25):box((-39,0,z),(15,235,8),0,2)
wheel(-63,0,316,99,9)
vent(-41,0,594,280,95)
save('Turbina')
for j in range(3):
 ring((0,0,0),[189,209,239][j],[18,7,13][j],[8,14,7][j],64,0)
wheel(-18,0,0,174,12)
for i in range(8):
 a=i*pi/4
 rod((-26,245*cos(a),245*sin(a)),(-26,329*cos(a),329*sin(a)),16,9,6)
save('Diana')
# flight deck. swivelling optical copilot
box((0,0,43),(90,292,86),0,9)
for s in [-1,1]:
 plate(-45,s*79,51,128,52,2)
 box((26,s*139,153),(46,23,154),9,6)
 piston((-46,s*136,73),(25,s*136,199),8,7)
box((31,0,157),(17,275,138),8,6)
box((0,0,94),(111,308,12),7,6)
box((0,0,101),(99,292,6),0,5)
for j in range(7):
 for i in range(22):
  if i<5 or i>16:
   if j%2==0:disc((-41+j*8,-124+i*12,108),4,9,9 if i%4==0 else 7,8)
  else:box((-41+j*8,-124+i*12,105),(6,9,4),random.choice([5,7,8,13,9]),1)
for s in [-1,1]:
 box((-130,s*32,70),(58,8,12),7,3)
 box((-130,s*32,78),(51,9,7),10,2)
box((-130,0,54),(68,62,13),3,6)
box((-162,0,93),(15,65,80),2,6)
box((-173,0,95),(9,44,58),0,3)
wheel(-186,0,94,16)
save('TimÃ³n'.replace('Ã³','o'))
orb((0,0,0),30,2,1.18,.88,24)
rod((-20,0,0),(-31,0,0),19,0,24,1.28)
for s in [-1,1]:
 rod((-31,s*10,2),(-34,s*10,2),6,13,12)
 rod((0,s*29,0),(0,s*40,0),15,9,16)
 rod((0,s*39,0),(0,s*43,0),9,7,12)
 rod((4,s*22,12),(9,s*30,42),1.6,10)
 orb((9,s*30,42),3,12)
for z,r,c in [(-26,19,10),(-29,14,7),(-33,11,13)]:disc((0,0,z),r,4,c)
save('Copiloto')
for z,r,c in [(5,91,0),(11,87,7),(16,82,9),(21,74,0),(24,70,13),(26,63,5)]:disc((0,0,z),r,6,c,32)
for j in range(8):
 a=j*pi/4
 x=82*cos(a);y=82*sin(a)
 box((x,y,26),(22,38,44),2,4,a)
 box((x,y,49),(17,33,4),5,1,a)
 box((x,y,52),(7,23,3),13,1,a)
save('Anclaje')
for s in [-1,1]:
 box((0,s*397,190),(84,62,231),2,8)
 piston((0,s*355,89),(0,s*355,288),13,9)
 rod((0,s*397,277),(0,s*285,381),34,7)
 box((0,s*271,387),(66,107,36),9,6)
 box((0,s*287,362),(58,64,9),13)
box((0,0,395),(75,510,30),8,6)
vent(-33,0,381,209,48)
save('Marco')
(D/'Mallas.json').write_text(json.dumps(assets,indent=1))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(D/'Forja.blend'))
