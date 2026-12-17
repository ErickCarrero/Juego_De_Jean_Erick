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
D=Path(__file__).resolve().parent
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
random.seed(984)
import numpy as np
pal=['363352','1d1b32','55446b','2e233c','8960ac','080819','423267','746492','302946','493a55','090819','24163c','491ca4','934cff','b07cff','d8aaff']
y,x=np.indices((1024,1024));idx=x//256+(3-y//256)*4
rng=np.random.default_rng(271)
grain=1+.05*np.sin(x*.59+y*.45)+.05*np.cos(y*1.2-x*1.24)+rng.normal(0,.06,x.shape)
for layer in ['Color','Luz','Normal','ORM']:
 a=np.ones((1024,1024,4),dtype=np.float32)
 if layer=='Color':
  a[:,:,:3]=np.array([list(bytes.fromhex(p)) for p in pal])[idx]/255*grain[:,:,None]
 elif layer=='Luz':
  a[:,:,:3]=np.where((idx>=12)[:,:,None],np.array([.58,.15,1.]),np.array([.027,.019,.049]))
 elif layer=='Normal':
  a[:,:,0]=.5+.08*(grain-1);a[:,:,1]=.5-.1*(grain-1)
 else:
  a[:,:,1]=np.where((idx==7)|(idx==4),.34,.82);a[:,:,2]=np.where((idx==7)|(idx==4),.64,.06)
 im=bpy.data.images.new('U'+layer,width=1024,height=1024,alpha=True)
 im.colorspace_settings.name='Non-Color'
 im.pixels.foreach_set(a.ravel());im.filepath_raw=str(D/('T_Umbral_'+layer+'.png'));im.file_format='PNG';im.save()
mat=bpy.data.materials.new('M_Forja');mat.use_nodes=True
nt=mat.node_tree; bs=nt.nodes.get('Principled BSDF')
for k,p in [('Color','Base Color'),('Luz','Emission Color'),('Normal','Normal'),('ORM','Roughness')]:
 t=nt.nodes.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(D/('T_Umbral_'+k+'.png')));t.location=(-700,350-330*['Color','Luz','Normal','ORM'].index(k))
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
def torso(rows,c):
 loft([[(x*cos(t*pi/10),y+r*sin(t*pi/10),z) for t in range(20)] for z,x,r,y in rows],c)
torso([(86,15,10,2),(94,18,13,2),(103,16,11,2)],10)
for z,c in [(97,3),(102,0),(105,4)]:lathe((0,2,z),[(18,-1.8),(18.5,1.7)],c,20,.75)
box((0,16,101),(11,4,7),7,1);box((0,18,101),(6,1,4),13)
bind('pelvis')
for z,r,b in [(102,16,'spine_01'),(109,17,'spine_02'),(116,18,'spine_03')]:
 torso([(z-3,r,12,2),(z+5,r+1,12,3),(z+7,r-1,11,3)],0)
 for s in [-1,1]:rod((s*13,10,z+3),(s*2,15,z),.85,7)
 bind(b)
torso([(117,17,12,3),(129,21,14,3),(138,23,14,2),(146,20,11,0),(151,10,9,0)],10)
for s in [-1,1]:
 for j in range(3):
  rod((s*(16+j),11,126+j*6),(s*2,17,121+j*6),1.35,8)
 rod((s*2,17,138),(s*16,9,149),1.4,4)
 rod((s*17,9,149),(s*17,-10,145),2,3)
 rod((s*16,-10,145),(-s*13,-10,119),1.9,3)
box((0,17,139),(4,2,8),13,1)
bind('spine_04')
# Capucha de doble paño. La boca se adelanta sobre el rostro y deja el interior en sombra.
lathe((0,1,156),[(9,-9),(10,5)],10)
bind("neck_01")
torso([(154,6,6,3),(162,9,8,2),(172,9,9,1),(179,7,7,1)],10)
for s in [-1,1]:
 rod((s*5.7,10,167),(s*1.8,11,166),.52,13)
def hrow(i,j):
 z,w,y,f=[(151,16,-14,10),(157,15,-15,14),(166,13,-14,16),(174,12,-12,16),(181,9,-10,11),(185,5,-10,6),(188,.5,-8,-6)][i]
 a=j*pi/15
 return V((w*sin(a)*(.94+.06*cos(a*9)),(y+f)/2-(f-y)*.5*cos(a),z+(3 if i in [3,4] else 0)*max(0,-cos(a))**3))
for i in range(6):
 limit=[11,10,10,11,13,15][i]
 for j in range(-limit,limit):
  face([hrow(i,j),hrow(i,j+1),hrow(i+1,j+1),hrow(i+1,j)],1 if (j%5 or i>3) else 0)
for s in [-1,1]:
 pts=[hrow(i,s*j) for i,j in enumerate([11,10,10,11,13,15,15])]
 for a,b in zip(pts,pts[1:]):
  rod(a,b,1.12,0);rod(a+V((0,1,0)),b+V((0,1,0)),.38,4)
 for i in range(3):
  cone((s*10,-5,169-i*4),(s*(16+i*2),-18,145-i*5),4,.1,1,5)
bind('head')
for j in range(3):
 torso([(141+j*3,23-j,16,0),(147+j*3,25-j*2,18,0),(150+j*3,18-j,14,0)],1 if j!=1 else 0)
for s in [-1,1]:
 for j in range(4):
  cone((s*(16+j*2),1,149-j*1.6),(s*(32+j*2),-9,139-j*6),6,.05,0 if j%2 else 1,5)
 rod((s*16,12,149),(0,18,137),1.4,7)
 rod((s*10,-16,149),(0,-20,138),1,4)
for sign in [-1,1]:
 for a,b in [((0,-21,145),(sign*5,-21,136)),((sign*5,-21,136),(0,-22,127))]:rod(a,b,.87,7)
cone((0,-22,142),(0,-22,129),2.6,.1,13,5)
bind('spine_05')
# Pliegues, bordes asimétricos y jirones del manto.
for j in range(-18,18):
 def edge(i,k):
  t=[0,.13,.31,.52,.76,1][k];u=i/18
  end=19+abs(u)*42+11*sin(12*i)+9*cos(i*4.2)+(19 if i%6==0 else 0)
  z=147+(end-147)*t
  return V((u*(22+21*t)+8*t*t*sin(2+u*3),-18-22*t*t+11*u*u+3*sin(i*1.85+t*3)+3*sin(t*7+2*u),z))
 for k in range(5):
  l=[edge(j,k),edge(j,k+1),edge(j+1,k+1),edge(j+1,k)]
  face(l,1 if j%5 else 0)
  for pt in l:weights.append('spine_05' if pt.z>132 else 'spine_03' if pt.z>113 else 'pelvis')
 if j%6==1:
  for k in range(3,5):
   rod(edge(j,k)+V((0,-.6,0)),edge(j,k+1)+V((0,-.6,0)),.47,4)
  bind('pelvis')
for s in [-1,1]:
 for j in range(5):
  a=V((s*(16+j),-12,142-j*5));b=V((s*(28+4*j),-23,121-j*5));q=V((s*(25+j*6),-36-j*5,113-j*12))
  cone(a,b,3,.96,1,5);cone(b,q,1,.05,0,5)
bind('spine_04')

for s,suf in [(1,'_l'),(-1,'_r')]:
 for a,b,r,h in [('upperarm','lowerarm',7.3,5.7),('lowerarm','hand',6.7,4.4),('thigh','calf',9.1,7.6),('calf','foot',8.3,5.4)]:
  bone=a+suf;p=joint(bone);q=joint(b+suf);d=q-p
  orb(p,r,10);cone(p,q,r,h,0)
  if a=='upperarm':
   for j in range(3):cone(p+d*(j*.11-.13),p+d*(j*.11+.016),9+j*.35,10+j*.35,1 if j!=2 else 4)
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
    def row(z):return panel(z,13+(100-z)*.12,-1-(100-z)*.16)
    u,v=row(z1),row(z2)
    for j in range(12):
     l=[u[j],v[j],v[j+1],u[j+1]]
     face(l if s==1 else l[::-1],c)
     face([V(k)+V((-s*.35,.24,0)) for k in (l[::-1] if s==1 else l)],10)
  bind(bone)
 p=joint('hand'+suf);q=joint('middle_01'+suf)
 cone(p,q,4,5,10);orb(q,4.8,0)
 for j in range(4):rod(q+V((s*(j-2)*1.6,1,0)),q+V((s*(j-2)*1.6,4,-4)),1.1,3)
 bind('hand'+suf)
 box((s*15,6,6),(14,27,11),0,4);box((s*15,6,1.7),(15,28,3),10,2)
 box((s*15,15,6),(14,9,7),7,2);bind('foot'+suf)
m=bpy.data.meshes.new('Siro');m.from_pydata([V(v)/100 for v in verts],[],faces);m.update();m.materials.append(mat)
m.uv_layers.new(name='UVMap').data.foreach_set('uv',[q for uv in uvs for q in uv])
body=bpy.data.objects.new('SKM_Umbral',m);sc.collection.objects.link(body)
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
print("EQUIPO_FIN")

verts.clear();faces.clear();uvs.clear()
for s in [-1,1]:
 pts=[(0,0,0),(0,0,s*14),(4,0,s*26),(1,0,s*41),(-10,0,s*59),(-14,0,s*69),(-9,0,s*78)]
 for j,(a,b) in enumerate(zip(pts,pts[1:])):
  cone(a,b,2.8-j*.32,2.6-j*.32,[3,4,8,0,4,7][j])
  rod(V(a)+V((2,0,0)),V(b)+V((2,0,0)),.6,13)
 for j in [1,2,4]:orb(pts[j],3.45,4)
 for j in range(6):
  z=s*(20+j*6)
  cone((2-j*1.6,0,z),(-12-j*2.7,0,z+s*(7+j)),3.45,.08,0,5)
 cone((-14,0,69*s),(-2,0,86*s),3.5,.1,1,6)
 rod((0,0,14*s),(-8,0,30*s),1.3,7);rod((-8,0,30*s),(1,0,41*s),1,7)
save('UmbralArco',(0,43,92))
rod((-70,0,0),(0,0,0),1.05,13)
cone((-15,0,0),(3,0,0),4.3,.01,13,4)
cone((-73,0,0),(-62,0,0),2.1,.68,13,4)
for sign in [-1,1]: cone((-21,0,6*sign),(-1,0,0),1.55,.12,13,4)
save('UmbralFlecha',(23,67,125))
rod((-10,0,0),(6,0,0),1.7,3);rod((5,-7,0),(5,7,0),1.5,4)
loft([[(x,w,0),(x,0,h),(x,-w,0),(x,0,-h)] for x,w,h in [(5,3,.9),(27,2.3,.7),(39,.05,.05)]],7)
rod((6,0,1),(27,0,.8),.4,13);orb((-10,0,0),2.3,4)
save('UmbralDaga',(0,45,31))
rod((-100,0,0),(0,0,0),.42,13,6)
save('UmbralHilo',(0,0,0))
(D/'Mallas.json').write_text(json.dumps(assets))
bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(D/'Umbral.blend'))
