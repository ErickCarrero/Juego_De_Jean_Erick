import bpy, bmesh, math, sys, os
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:]
FBX, SALIDA = argv[0], argv[1]
os.makedirs(SALIDA, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
scn = bpy.context.scene

def sel(objs, activo=None):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = activo or objs[0]

# ---------------------------------------------------------------- importar (todo a metros, escala 1)
bpy.ops.import_scene.fbx(filepath=FBX)
A = [o for o in scn.objects if o.type == "ARMATURE"][0]
mallas = [o for o in scn.objects if o.type == "MESH"]
M = max(mallas, key=lambda o: len(o.data.vertices))
sel([A] + mallas, A)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
print("IMPORT armadura", A.name, "huesos", len(A.data.bones), "malla", M.name, "verts", len(M.data.vertices),
      "materiales", [m.name for m in M.data.materials])
lo = Vector([min(v.co[i] for v in M.data.vertices) for i in range(3)])
hi = Vector([max(v.co[i] for v in M.data.vertices) for i in range(3)])
print("BOUNDS", tuple(round(x, 3) for x in lo), tuple(round(x, 3) for x in hi))

import bpy,math,random,json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V
from pathlib import Path
D=Path(SALIDA).resolve()
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
random.seed(984)
import numpy as np
pal=['323049','292039','834dac','553335','dea85d','070a19','593b81','ffdc93','48546b','bda5d4','101121','251938','421e92','9251ff','ba8aff','f3daff']
y,x=np.indices((1024,1024));idx=x//256+(3-y//256)*4
rng=np.random.default_rng(271)
weave=np.sin(.76*x+.58*y)*np.cos(.76*x-.58*y)
motif=np.maximum(0, np.cos(x*.098)*np.cos(y*.098))**6
metal=(idx==7)|(idx==4)|(idx==8)
grain=1+rng.normal(0,.036,x.shape)+np.where(metal,.065*np.sin(y*.75)+.14*np.sin(x*.032),.09*weave+.2*motif)
for layer in ['Color','Luz','Normal','ORM']:
 a=np.ones((1024,1024,4),dtype=np.float32)
 if layer=='Color':
  a[:,:,:3]=np.array([list(bytes.fromhex(p)) for p in pal])[idx]/255*grain[:,:,None]
 elif layer=='Luz':
  a[:,:,:3]=np.where((idx>=12)[:,:,None],np.array([.68,.28,1.]),np.array([.012,.012,.022]))
 elif layer=='Normal':
  a[:,:,0]=.5+.08*(grain-1);a[:,:,1]=.5-.1*(grain-1)
 else:
  a[:,:,1]=np.where(metal,.38,.78)/grain;a[:,:,2]=np.where(metal,.56,.025)
 im=bpy.data.images.new('U'+layer,width=1024,height=1024,alpha=True)
 im.colorspace_settings.name='Non-Color'
 im.pixels.foreach_set(a.ravel());im.filepath_raw=str(D/('T_Eclipse_'+layer+'.png'));im.file_format='PNG';im.save()
mat=bpy.data.materials.new('M_Eclipse');mat.use_nodes=True
nt=mat.node_tree; bs=nt.nodes.get('Principled BSDF')
for k,p in [('Color','Base Color'),('Luz','Emission Color'),('Normal','Normal'),('ORM','Roughness')]:
 t=nt.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(D/('T_Eclipse_'+k+'.png')));t.location=(-700,350-330*['Color','Luz','Normal','ORM'].index(k))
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

def orb(p,r,c,s=1,h=1,n=16):
 lathe(p,[(r*cos(j*.305),r*h*sin(j*.305)) for j in range(-5,6)],c,n,s)
# Eclipse • armadura segmentada, coordenadas de reposo del maniquí
weights=[]
def bind(b):
 weights.extend([b]*(len(verts)-len(weights)))
def joint(b):
 x,y,z=A.data.bones[b].head_local
 return V((x*100,-y*100,z*100))
def cone(p,q,a,b,c,n=10):
 p,q=V(p),V(q);d=(q-p).normalized();u=d.orthogonal().normalized();v=d.cross(u)
 loft([[o+r*(u*cos(i*2*pi/n)+v*sin(i*2*pi/n)) for i in range(n)] for o,r in [(p,a),(q,b)]],c)
def torso(rows,c):
 loft([[(x*cos(t*pi/10),y+r*sin(t*pi/10),z) for t in range(20)] for z,x,r,y in rows],c)
def cord(path,r,c):
 for a,b in zip(path,path[1:]):rod(a,b,r,c,6)
def star(p,w,h,c):
 v=V(p);e=1 if v.y>0 else -1
 rim=[v+V((w*sin(t*pi/4),0,h*cos(t*pi/4)))*(1 if t%2==0 else .34) for t in range(8)]
 for j in range(8):
  a=[rim[j-1],rim[j],v+V((0,e*w*.38,0))]
  face(a if e>0 else a[::-1],c)
def clasp(p,r):
 x,y,z=p;e=1 if y>0 else -1
 rod(p,(x,y+.8*e,z),r,3,24)
 ring((x,y+e,z),r,.46,4,32,1)
 ring((x,y+e,z),.82*r,.16,7,32,1)
 star((x,y+1.2*e,z),r*.67,r*.94,7)
 orb((x,y+2*e,z),.29*r,13,.65,1.44,8)
torso([(85,14,11,2),(94,18,13,2),(105,16,12,2)],10)
for i in range(4):
 loft([[(r*cos(a),2+r*.76*sin(a),95+i*2.6+z+3*cos(a+i*.4)) for a in (k*pi/14 for k in range(28))] for r,z in [(18,0),(19,2),(18,3)]],3 if i==2 else 6)
for s in [-1,1]:
 box((s*14,11,98),(8,6,10),3,1,-s*.62)
 box((s*14,12,101),(9,6,5),1,1,-s*.62)
 orb((s*15,15,100),1,4)
clasp((0,17,100),4.6)
bind('pelvis')
for z,r,b in [(102,16,'spine_01'),(109,17,'spine_02'),(116,18,'spine_03')]:
 torso([(z-3,r,12,2),(z+5,r+1,12,3),(z+7,r-1,11,3)],1)
 for s in [-1,1]:
  cord([(s*15,9,z+5),(s*9,14,z+2),(0,15.5,z)],.54,8)
 bind(b)
torso([(117,17,12,3),(129,21,14,3),(138,23,14,2),(146,20,11,0),(151,10,9,0)],0)
for s in [-1,1]:
 for i in range(3):
  z=119+i*5
  row=[(0,17,z),(s*9,16,z+4),(s*18,10,z+7)]
  up=[(x,y-1,h+6) for x,y,h in row]
  for j in range(2):
   v=[row[j],row[j+1],up[j+1],up[j]]
   face(v if s<0 else v[::-1],8 if i==2 else 1)
  cord(row,.46,4 if i==2 else 6)
  orb(row[1],.7,4,n=8)
for k in range(-3,4):
 cord([(-16+k*.68,11,147),(-6+k*.68,18,135),(6+k*.68,18,122),(15+k*.68,12,112)],.54,4 if abs(k)==3 else 3)
clasp((-6,19,135),3.4)
bind('spine_04')
lathe((0,1,156),[(9,-9),(10,5)],10)
bind("neck_01")
# Capucha plisada con visera suspendida y máscara interior
torso([(151,6,7,3),(161,9,9,2),(170,10,10,1),(178,8,7,1),(181,4,5,0)],5)
for s in [-1,1]:
 cone((s*1.42,12.25,166),(s*7,10.4,168),.95,.24,15)
 cone((s*1.52,11.35,167.6),(s*7,10,169.5),.39,.12,8)
 for j in range(3):
  z=165-j*3
  pts=[(0,13,z),(s*8,8,z-1),(s*6,9,z-4),(0,13,z-5)]
  face(pts if s>0 else pts[::-1],1 if j else 8)
  cord(pts[:2],.23,4 if not j else 0)
rows=[(149,16,-15,14,2.68),(155,15,-16,15,2.56),(161,14,-16,16,2.46),(168,13.6,-15,16,2.39),(173,13,-14,18,2.49),(177,12,-13,19,2.74),(180,11,-12,20,pi),(183,9,-12,12,pi),(185,6,-13,4,pi),(186,3,-14,-6,pi),(186.3,.1,-15,-14.8,pi)]
def hood(i,t):
 z,w,y,f,a=rows[i];u=t*a
 fl=1+(.038*cos(8*u+i*.32)+.029*sin(13*u))*(1-abs(t)**4)
 return V((w*sin(u)*fl,y+(f-y)*(1-cos(u))/(1-cos(a))+(fl-1)*5,z+(-4 if i==6 else -2 if i==7 else 1.6)*abs(t)**6))
for i in range(len(rows)-1):
 for j in range(-20,20):
  face([hood(i,j/20),hood(i,(j+1)/20),hood(i+1,(j+1)/20),hood(i+1,j/20)],1 if i<6 else 0)
for s in [-1,1]:
 pts=[hood(i,s) for i in range(7)]
 cord(pts,1.1,6)
 cord([v+V((0,1,0)) for v in pts],.36,7)
 cord([hood(i,s*.94)+V((.36*s,0,0)) for i in range(7)],.29,4)
star((0,21,176),2.25,3.8,7)
bind('head')
# Cuello cruzado y hombreras en escamas
for j in range(4):
 def neck(r,d):
  return [(r*cos(a),r*.83*sin(a),144+3.2*j+d+3*sin(a*2+j*.7)-4*max(0,sin(a))**4) for a in (i*pi/18 for i in range(36))]
 loft([neck(19-j,0),neck(24-1.7*j,3),neck(22-1.7*j,6),neck(15-j,8)],(6,2,9,6)[j])
for s in [-1,1]:
 for j in range(3 if s>0 else 2):
  def scale(t):
   a=t*pi/13
   return V((s*(16+17*cos(a)+2*j),16*sin(a)-2,144-5*j-5*abs(sin(a))-4*max(0,cos(a))**8))
  pts=[scale(t) for t in range(-7,8)]
  scales=[[q+V((0,0,-1)) for q in pts],pts,[V((s*19,-2,151-j*3)).lerp(q,.43) for q in pts]]
  loft([row[::s] for row in scales],8 if j==0 else 1)
  cord(pts,.57,4 if j!=1 else 6)
  orb(scale(3),1.08,7,n=8)
clasp((10,17,144),4.5)
bind('spine_05')
# Manto partido, orlas tejidas y contracapa
def drape(s,u,t,short):
 z=149-t*((33+17*(1-u)-7*u*u) if short else (79+26*sin(u*4.6)-7*u*u+(14 if s<0 else 0)))
 x=s*(u*(22+(7 if short else 3)*t)+ (0 if short else t*t*11))
 y=-17-7*t-15*t*t+u*u*11+2.25*sin(15*u+3*t+s*.5*u)*(t+.49)
 if short:y+=-3+7*t*t
 return V((x,y,z))
for short in [False,True]:
 for s in [-1,1]:
  steps=[0,.08,.18,.3,.43,.59,.72,.85,.90,.92,.95,.964,.986,1]
  for i in range(24):
   for j,(a,b) in enumerate(zip(steps,steps[1:])):
    pts=[drape(s,u,t,short) for u,t in [(i/24,a),(i/24,b),((i+1)/24,b),((i+1)/24,a)]]
    c=(4 if j==11 or i==23 else 7 if j==8 else 6 if j>=9 else 0 if short else 1)
    for pt in pts:weights.append('spine_05' if short or pt.z>134 else 'spine_03' if pt.z>112 else 'pelvis')
    face(pts if s>0 else pts[::-1],c)
  for i in [3,8,13,18]:
   q=drape(s,i/24,.822,short)
   star(q+V((0,-1,0)),1.6,3 if short else 5,7)
  bind('spine_05' if short else 'pelvis')
# Emblema de eclipse sobre el canesú
ring((0,-29,134),8,.72,4,48,1,.6,5.68)
ring((0,-29,134),6.5,.24,7,48,1,.87,5.41)
star((0,-30,134),5,10,7)
star((0,-32,134),2,6,13)
bind('spine_05')
# Carcaj lateral de cuero con brocales torneados y plumas hendidas
p=V((-8,-30,105));q=V((-27,-24,155));d=q-p
cone(p,q,4.8,6.4,3,16)
for t in [0,.09,.55,.86,.96]:
 r=5.4+t*1.72
 rod(p+d*t,p+d*(t+.05),r,1,16)
 rod(p+d*t,p+d*(t+.014),r+.15,4,16)
for i in range(5):
 v=V((3.7*cos(i*1.257),3.7*sin(i*1.257),0))
 b=q+v*1.43+d*(.26+.055*(i%3))
 rod(q+v,b,.43,7,6)
 for side in [-1,1]:
  o=V((1.38*side,0,.42*side))
  face([b-d*.22,b-d*.14+o,b+o,b-d*.04],9 if side>0 else 2)
 rod(b,b+d*.03,.66,13,6)
bind('spine_04')

for s,suf in [(1,'_l'),(-1,'_r')]:
 for a,b,r,h in [('upperarm','lowerarm',7.3,5.7),('lowerarm','hand',6.7,4.4),('thigh','calf',9.1,7.6),('calf','foot',8.3,5.4)]:
  bone=a+suf;p=joint(bone);q=joint(b+suf);d=q-p
  orb(p,r,10);cone(p,q,r,h,1)
  if a=='upperarm':
   for j in range(3):cone(p+d*(j*.11-.13),p+d*(j*.11+.016),9+j*.35,10+j*.35,8 if j==1 else 1)
  if a in ['lowerarm','calf']:
   cone(p+d*.15,p+d*.8,r+1.3,h+1,8)
   for t in [.16,.32,.78,.9]:rod(p+d*t,p+d*(t+.055),r+(h-r)*t+1.55,4 if t in [.16,.78] else 10)
   rod(p+d*.25+V((s*r,1,0)),p+d*.74+V((s*h,1,0)),.9,13)
  if a=='thigh':
   for t in [.37,.45]:rod(p+t*d,p+(t+.06)*d,9.9,3)
   # faldón abierto articulado sobre cada pierna
   def panel(z,w,y):
    return [(s*(9+w*cos(t*.21)),y+w*sin(t*.21),z) for t in range(-8,5)]
   for z1,z2,c in [(100,65,1),(65,63,4),(63,55,1)]:
    def row(z):return panel(z,12+(100-z)*.1,-1-(100-z)*.16)
    u,v=row(z1),row(z2)
    for j in range(12):
     l=[u[j],v[j],v[j+1],u[j+1]]
     face(l if s==1 else l[::-1],c)
     face([V(k)+V((-s*.35,.24,0)) for k in (l[::-1] if s==1 else l)],10)
  bind(bone)
 p=joint('hand'+suf);q=joint('middle_01'+suf)
 orb(p,3.5,10)
 for i,dig in enumerate(['thumb','index','middle','ring','pinky']):
  bones=[dig+'_%02d'%k+suf for k in (1,2,3)]
  v=list(map(joint,bones))
  v.append(v[2]+(v[2]-v[1]).normalized()*(1.75 if i==4 else 2.25))
  cone(p,v[0],3,1.59,3 if not i else 10)
  if i:
   off=V((1.35*s,.45,1))
   cone(p.lerp(v[0],.27)+off,v[0]+off,1.62,.92,8)
   orb(v[0]+off,.81,4,n=8)
  bind('hand'+suf)
  for k,bone in enumerate(bones):
   a,b=v[k:k+2];r=(1.35 if not i else 1.16 if i<4 else .97)-k*.115
   orb(a,r,10,n=8);cone(a,b,r,r*.86,3 if k==2 else 1,8)
   if k==0:rod(a.lerp(b,.22),a.lerp(b,.43),r+.07,4 if i==2 else 8)
   if k==2:orb(b,r*.86,3,n=8)
   bind(bone)


 box((s*15,6,6),(14,27,11),0,4);box((s*15,6,1.7),(15,28,3),10,2)
 box((s*15,15,6),(14,9,7),7,2);bind('foot'+suf)
m=bpy.data.meshes.new('Eclipse');m.from_pydata([V(v)/100 for v in verts],[],faces);m.update();m.materials.append(mat)
m.uv_layers.new(name='UVMap').data.foreach_set('uv',[q for uv in uvs for q in uv])
body=bpy.data.objects.new('SKM_Eclipse',m);sc.collection.objects.link(body)
for b in sorted(set(weights)):body.vertex_groups.new(name=b).add([j for j,k in enumerate(weights) if b==k],1,'REPLACE')
body.parent=A;body.modifiers.new('Pose','ARMATURE').object=A
sel([body]);bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.remove_doubles(threshold=.00001);bpy.ops.object.mode_set(mode='OBJECT')
nuevas=[body]


bpy.data.objects.remove(M, do_unlink=True)
for o in list(scn.objects):
    if o.type == "MESH" and o not in nuevas:
        bpy.data.objects.remove(o, do_unlink=True)
scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01
sel([A] + nuevas, A)
A.scale = (100, 100, 100)
bpy.context.view_layer.update()
bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
for o in nuevas:
    sel([A, o], A)
    ruta = os.path.join(SALIDA, o.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=ruta, use_selection=True, object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                             mesh_smooth_type="FACE", use_mesh_modifiers=False, use_tspace=False)
    print("EXPORT", ruta, "verts", len(o.data.vertices))

bpy.data.orphans_purge(do_recursive=True)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Eclipse.blend'),compress=True)
