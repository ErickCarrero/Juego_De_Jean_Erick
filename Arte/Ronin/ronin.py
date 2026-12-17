import bpy,bmesh,math,os
from math import sin,cos,pi
from mathutils import Vector as V
from pathlib import Path
D=Path(__file__).resolve().parent
os.chdir(D)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
base=D/'Base.fbx'
if not base.exists():base=D.parent/'Filo/Equipo/SKM_Filo_Cuerpo.fbx'
bpy.ops.import_scene.fbx(filepath=str(base),use_anim=False)
A=next(o for o in sc.objects if o.type=='ARMATURE')
for o in list(sc.objects):
 if o!=A:bpy.data.objects.remove(o,do_unlink=True)
A.scale=(1,1,1)
A.show_in_front=True
A.data.display_type='STICK'
A.name='Armature'
B=A.data.bones
def pos(b):return B[b].head_local.copy()
verts=[]; faces=[]; uv=[]; weights=[]; parts={}
def blend(a,b,f):
 if f<=0:return a
 if f>=1:return b
 return {a:1-f,b:f}
def spine(p):
 z=p[2]
 for h,t,a,b in [(96,106,'pelvis','spine_02'),(106,118,'spine_02','spine_04'),(118,140,'spine_04','spine_05')]:
  if z<t:return blend(a,b,(z-h)/(t-h))
 return 'spine_05'
def mesh(rows,m,w,loop=True,caps=True):
 n=len(rows[0]); L=len(rows); start=len(verts)
 def face(idx,coords):
  faces.append(tuple(start+i for i in idx))
  uv.extend([((m%4+.02+.96*u)/4,1-(m//4+.98-.96*v)/4) for u,v in coords])
 for j,row in enumerate(rows):
  for i,p in enumerate(row):
   verts.append(tuple(p)); k=w(p) if callable(w) else w
   weights.append({k:1} if isinstance(k,str) else k)
  if j:
   N=n if loop else n-1
   for i in range(N):
    a=(j-1)*n+i;b=(j-1)*n+(i+1)%n
    u=i/N;v=(j-1)/(L-1);t=(j)/(L-1)
    if m==12 and L==8:v,t=[0,.066,.21,.35,.54,.7,.86,1][j-1:j+1]
    face([a,b,b+n,a+n],[(u,v),((i+1)/N,v),((i+1)/N,t),(u,t)])
 if caps:
  for j in ([L-1] if caps=='top' else [0,L-1]):
   ids=list(range(n))
   if not j:ids.reverse()
   face([n*j+i for i in ids],[(.5+.25*cos(2*pi*i/n),.5+.25*sin(2*pi*i/n)) for i in ids])
 parts.setdefault(part,[]).extend(range(start,len(verts)))
def lathe(m,w,levels,n=24,x=0,y=0,pleat=0,warp=None,caps=True):
 rows=[]
 for j,l in enumerate(levels):
  z,r,d,*q=l;row=[]
  for i in range(n):
   a=2*pi*i/n; f=1+pleat*(sin(8*a+z*.09)+.48*cos(13*a-z*.1))
   p=V(((q[0] if q else x)+r*sin(a)*f,(q[1] if len(q)>1 else y)-d*cos(a)*f,z))
   row.append(warp(p,a,j) if warp else p)
  rows.append(row)
 mesh(rows,m,w,caps=caps)
def tube(m,w,path,r,n=8,ref=(0,1,0),ratio=1):
 rows=[]; path=list(map(V,path))
 for i,p in enumerate(path):
  t=(path[min(i+1,len(path)-1)]-path[max(0,i-1)]).normalized()
  if abs(t.dot(V(ref)))>.97:ref=(1,0,0)
  u=t.cross(V(ref)).normalized();v=t.cross(u)
  rad=r[i] if isinstance(r,list) else r
  rows.append([p+rad*(u*cos(j*2*pi/n)+v*ratio*sin(j*2*pi/n)) for j in range(n)])
 mesh(rows,m,w)
def oval(m,w,c,r,n=16,k=8):
 x,y,z=c;a,b,d=r
 lathe(m,w,[(z+d*sin(t),a*cos(t),b*cos(t)) for t in [-1.49+2.98*j/k for j in range(k+1)]],n,x,y)
def trim(m,w,z,x,y,r,d,h,n=24):
 lathe(m,w,[(z-h/2,r*.98,d*.98),(z-h*.33,r,d),(z+h*.33,r,d),(z+h/2,r*.98,d*.98)],n,x,y)
def crest(x,y,z,r,w,side=-1):
 tube(6,w,[(x,y,z),(x,y+side*.8,z)],r,24)
 tube(5,w,[(x,y+side*.75,z),(x,y+side*.94,z)],.92*r,24)
 tube(3,w,[(x,y+side*.93,z),(x,y+side,z)],.79*r,24)
 for i in range(6):
  a=pi*i/3
  tube(11,w,[(x+sin(a)*r*t,y+1.05*side,z+cos(a)*r*t) for t in [.09,.43,.78]],[.05,.15*r,.04],5)
part='01 Hakama'
for s,side in [(1,'_l'),(-1,'_r')]:
 th='thigh'+side;cal='calf'+side;ft='foot'+side
 def leg(p):
  z=p.z
  if z>83:return blend(th,'pelvis',(z-83)/14)
  return blend(cal,th,(z-42)/17)
 lathe(0,leg,[(24,6,6,14*s,1),(28,7,7,14*s,1),(31,11,11,14*s,0),(35,13,13,14*s,0),(39,12,12,14*s,-1),(44,13,14,14*s,-1),(50,12,14,13*s,-2),(56,13,14,13*s,-2),(67,13,15,12*s,-2),(84,11.7,14,11*s,-2),(97,10,12,10*s,-2)],32,pleat=.085)
 lathe(3,cal,[(6,5,6),(13,5.6,6),(22,7,7),(29,7.5,8),(31,7,7)],16,14*s,1)
 for z,r in [(12,6.2),(16,6.6),(21,7.1),(26,7.7),(29,8)]:
  trim(15 if z in (12,26) else 7,cal,z,14*s,1,r,r+.5,3.4,16)
  if z in (12,26):
   trim(5,cal,z+1.4,14*s,1,r+.2,r+.7,.6,16)
   oval(5,cal,(18*s,-r+.8,z),(1.3,.65,1.1),10,4)
 def shoe(p,a,j):
  p.x-=s*p.y*.11
  return p
 for m,ls in [(3,[(0,6.2,13),(1,6.9,13.6),(3,7,13.6)]),(10,[(2.7,7.1,13.7),(3.5,7.1,13.7)]),(7,[(3.4,6.8,13.3),(5.3,6.7,13),(7,6.1,11.8,14*s,-5),(9,5.7,9,14*s,-2),(14,5.1,5.6,14*s,1)])]:
  lathe(m,ft,ls,24,14*s,-6,warp=shoe)
 for e in (-1,1):
  tube(15,ft,[(14*s+e*6.5,-6,3),(14*s+e*5,-9,7.8),(15*s,-13,8),(16*s,-17,5)],1.1)
part='02 Kosode'
lathe(1,spine,[(88,18,13),(100,18,13),(110,16,12),(118,17,13),(126,20,14),(137,23,15),(144,23,13),(149,18,11),(153,9,9)],40,y=-1,pleat=.033)
for s in (-1,1):
 path=[(11*s,3,151),(11*s,-8,148),(9*s,-14,143),(3*s,-16.7,135),(-4*s,-16.7,126),(-11*s,-13,114)]
 tube(0,spine,path,3.6,10,ratio=.39)
 tube(15,spine,[(x+2*s,y-1,z) for x,y,z in path],.48)
crest(8,-16,132,4,'spine_04')
part='03 Haori'
def skirt(p):
 f=max(0,min(1,(99-p.z)/44))
 s='thigh_l' if p.x>0 else 'thigh_r'
 return blend('pelvis',s,f*min(.88,abs(p.x)/11))
rows=[]
for j,(z,r,d,g) in enumerate([(41,39,24,.57),(45,38,24,.56),(54,36,23,.52),(63,33,22,.48),(75,29,20,.41),(86,25,18,.33),(96,21,16,.25),(106,18,14,.18)]):
 row=[]
 for i in range(81):
  a=g+(2*pi-2*g)*i/80
  f=1+(.067-.005*j)*(sin(12*a+j*.14)+.47*cos(19*a))
  row.append(V((r*sin(a)*f,-d*cos(a)*f+(106-z)*.05,z+(106-z)*(.06*cos(a)+.018*sin(9*a)))))
 rows.append(row)
for row in rows:
 row[40].x=.12
mesh([r[:41] for r in rows],12,skirt,False,False)
for row in rows:row[40]=V((-.12,row[40].y,row[40].z))
mesh([r[40:] for r in rows],12,skirt,False,False)
for i in [0,-1]:tube(15,skirt,[r[i] for r in rows],.64)
for half in (rows[0][:41],rows[0][40:]):tube(3,skirt,half,.68,6,ref=(0,0,1))
part='04 Obi'
trim(3,spine,106,0,-1,20,15.5,13)
for z in (101,105,109,112):
 trim(4 if z!=112 else 10,spine,z,0,-1,20.8,16.3,3.4,40)
for i in range(2):
 tube(13,spine,[(21*sin(a),-1-16.7*cos(a),105+1.2*sin(20*a+pi*i)) for a in [j*2*pi/128 for j in range(129)]],1.04,6,ref=(0,0,1))
for s in [-1,1]:
 oval(4,spine,(3+s*3,-19,105),(4,2.6,3.1))
 tube(13,spine,[(3+s*6,-18,108),(3+s*3,-21,106),(3+s,-21,102)],1.15)
 def tail(p,a,j):
  p.x=2*(3+s*(7-j*.72))-p.x;p.y=-44+2*j*.67-p.y
  p.z+=max(0,1-j)*sin(a*3)*1.8
  p.y+=.5*sin(p.x*1.5)
  return p
 lathe(13,skirt,[(z,4-j*.29,1,3+s*(7-j*.72),-22+j*.67) for j,z in enumerate([59+s*4,65+s*4,73,80,89,97,104])],20,warp=tail)
trim(4,spine,105,3,-21,2.3,2,8,12)
crest(13,-15,101,3.8,'pelvis')
part='05 Sode'
for s,side in [(1,'_l'),(-1,'_r')]:
 u='upperarm'+side;l='lowerarm'+side;h='hand'+side
 a,b,c=map(pos,[u,l,h])
 def arm(p):
  f=(p-a).dot(b-a)/(b-a).length_squared
  return blend(u,l,(f-.82)/.39)
 def axial(m,w,a,b,levels,n=20):
  tube(m,w,[a.lerp(b,t) for t,r in levels],[r for t,r in levels],n)
 axial(0,arm,a,b,[(-.24,4),(0,8),(.5,9),(.8,9),(1,8),(1.12,7)])
 axial(1,l,b,c,[(-.14,7),(0,8.4),(.14,9),(.19,7.6),(.29,6.9)])
 # flared, folded sleeve
 axis=(a-b).normalized(); v=V((0,-1,0)); v=(v-axis*v.dot(axis)).normalized();q=axis.cross(v)
 rows=[]
 for j,(t,r) in enumerate([(1,16),(.96,16),(.81,14),(.56,12),(.42,12),(.14,12),(0,11),(-.19,9),(-.29,5)]):
  row=[]
  for i in range(40):
   f=2*pi*i/40
   vec=v*cos(f)+q*sin(f)
   p=a.lerp(b,t)+vec*r*(1+.05*sin(7*f+j*.3))
   p.z-=max(0,-vec.z)*t*10
   row.append(p)
  rows.append(row)
 mesh(rows,12,u,True,False)
 tube(3,u,rows[0]+[rows[0][0]],.6,6,ref=axis)
 axial(3,l,b,c,[(.17,7.3),(.28,7.7),(.8,5.4),(1,4.5)])
 for i in range(4):
  t=.25+i*.155;r=7.9-i*.55
  axial(6,l,b,c,[(t,r),(t+.03,r+.15),(t+.15,r-.46)],16)
 for t,r in [(.21,8.1),(.84,6)]:
  axial(15,l,b,c,[(t-.05,r),(t+.055,r)],16)
  for k in [-.04,.04]:axial(5,l,b,c,[(t+k-.01,r+.18),(t+k+.01,r+.18)],16)
  oval(11,l,b.lerp(c,t)+V((s*.76,-.15,.61))*r,(1,1,1),10,5)
 fingers=[]
 for digit in ['index','middle','ring','pinky','thumb']:
  names=[digit+'_0'+str(i)+side for i in range(1,4)]
  ps=list(map(pos,names)); fingers.append(ps[0])
  end=ps[2]+(ps[2]-ps[1])*.8
  for j in range(3):
   p=ps[j];e=(ps+[end])[j+1]
   axial(7 if j==0 else 8,names[j],p,e,[(-.15,1.19 if not j else .96),(.56,1.12 if not j else .93),(1.13,.86 if j<2 else .61)],8)
 center=sum(fingers[:4],V())/4
 tube(7,h,[c.lerp(center,t) for t in [-.13,.28,.8,1.1]],[4.25,5.1,5.1,4.7],16,ref=(s,-.6,.5),ratio=.66)
part='06 Cuello'
lathe(7,'neck_01',[(147,9,9),(164,7,7)])
for j in range(4):
 lathe([0,1,0,7][j], 'neck_01' if j>1 else 'spine_05',[(144+j*3,12-j,12-j),(149+j*3,16-j,16-j),(152+j*3,15-j,15-j)],32,pleat=.028,warp=lambda p,a,k:V((p.x,p.y,p.z-6*cos(a)+2*sin(a+j*2))))
# folded hood
lathe(0,'spine_05',[(123,2,1,0,16),(130,10,4,0,15),(142,17,6,0,12),(151,13,6,0,9)],28,pleat=.05)
tube(1,'spine_05',[(-14,8,149),(-13,16,143),(0,21,133),(13,16,143),(14,8,149)],2)
crest(0,19,142,4.6,'spine_05',1)
part='07 Rostro'
H='head'
lathe(7,H,[(155,5,7),(160,9,10),(168,10,11),(174,9,10),(177,6,7),(178,3,4)],32)
oval(8,H,(0,-5,167),(9.2,8.5,10),32,16)
for s in [-1,1]:
 def eye(p,a,j):p.z+=(p.x*s-4)*.18;p.y+=(p.x*s-4)*.46;return p
 for m,y,z,r,d in [(7,-12.9,167,3.6,1.02),(14,-13.13,167,2.53,.51),(7,-13.2,167,1.19,.95),(5,-13.35,167,.66,.63)]:
  lathe(m,H,[(z+sin(t)*d,r*cos(t),.44*cos(t)) for t in [-1.5,-.8,0,.8,1.5]],16,4*s,y,warp=eye)
 tube(7,H,[(1*s,-13.6,168),(4*s,-13.1,169),(8*s,-10.4,170)],[.42,.87,.33])
 tube(7,H,[(7*s,-9,175),(9*s,-9,168),(8*s,-10,161)],[2.4,1.5,.16])
def mask(p,a,j):
 p.y-=max(0,cos(a))**12*2
 p.z+=max(0,cos(a))**9*j*.55
 return p
lathe(0,H,[(155,6,7),(157,8,10),(160,9.4,12),(163,10,12.4),(164,10,12.3)],32,y=-1,warp=mask)
for s in [-1,1]:
 tube(6,H,[(0,-15.5,163),(4*s,-13.3,161),(8*s,-9,164)],.48)
part='08 Kasa'
# Banda interior. El ala queda hueca, sin el disco que cortaba la frente.
lathe(7,H,[(172,10.3,12),(174,10.6,12.2),(177,9,10),(179,7,8)],48,caps=False)
def hat(p,a,j):
 p.y-=2
 p.z+=p.y*.047+1.8*max(0,1-(p.x*p.x+(p.y+2)**2)**.5/36)
 return p
lathe(10,H,[(171.7,35.8,35.8),(172,36,36),(176,23,23),(183,6,6),(187,1,1)],96,warp=hat,caps='top')
lathe(9,H,[(172,36,36),(173,34,34),(177.5,22,22),(184,6,6),(187.5,.9,.9)],96,warp=hat,caps='top')
oval(5,H,(0,-2,188.9),(1.55,1.55,.72),24,10)
for j in range(48):
 a=pi*j/24
 tube(10 if j%3 else 11,H,[hat(V((r*sin(a),-r*cos(a),z)),a,0) for r,z in [(36,172.1),(34,173.1),(22,177.6),(6,184.1),(1,187.6)]],.155 if j%3 else .24,5,ref=(0,0,1))
for r,z,d,m in [(36,172,.52,10),(35.7,172.44,.23,11),(32,174,.18,10),(22,177.6,.18,10),(12,181.7,.21,10),(6,184.2,.42,5)]:
 tube(m,H,[hat(V((r*sin(a),-r*cos(a),z)),a,0) for a in [j*pi/48 for j in range(97)]],d,6,ref=(0,0,1))
me=bpy.data.meshes.new('Ronin')
me.from_pydata(verts,[],faces)
layer=me.uv_layers.new()
layer.data.foreach_set('uv',[f for p in uv for f in p])
bm=bmesh.new();bm.from_mesh(me)
bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
bm.to_mesh(me);bm.free()
assert not me.validate()
for p in me.polygons:p.use_smooth=len(p.vertices)==4
ob=bpy.data.objects.new('SKM_Filo_Cuerpo',me);sc.collection.objects.link(ob)
ob.parent=A
for i,d in enumerate(weights):
 for b,w in d.items():
  assert b in B,b
  (ob.vertex_groups.get(b) or ob.vertex_groups.new(name=b)).add([i],w,'REPLACE')
ob.modifiers.new('Filo','ARMATURE').object=A
mat=bpy.data.materials.new('M_Ronin');mat.use_nodes=True
me.materials.append(mat)
nt=mat.node_tree;bs=nt.nodes.get('Principled BSDF')
def node(t,x,y):
 o=nt.nodes.new('ShaderNode'+t);o.location=(x,y);return o
def link(a,b):nt.links.new(a,b)
def tex(name,y):
 o=node('TexImage',-880,y);o.image=bpy.data.images.load(str(D/('T_Ronin_'+name+'.png')))
 if name!='Color':o.image.colorspace_settings.name='Non-Color'
 o.image.pack()
 return o.outputs[0]
link(tex('Color',400),bs.inputs[0])
sep=node('SeparateColor',-490,30);link(tex('ORM',40),sep.inputs[0])
link(sep.outputs[1],bs.inputs['Roughness']);link(sep.outputs[2],bs.inputs['Metallic'])
nor=node('NormalMap',-490,-310);link(tex('Normal',-310),nor.inputs['Color']);link(nor.outputs[0],bs.inputs['Normal'])
bpy.ops.object.select_all(action='DESELECT')
for o in (ob,A):o.select_set(True)
bpy.context.view_layer.objects.active=A
print('GEOMETRY',len(B),len(verts),len(faces),len(me.loop_triangles),ob.dimensions,flush=True)
bpy.ops.export_scene.fbx(filepath=str(D/'SKM_Filo_Cuerpo.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,use_tspace=False)
for name,ids in parts.items():ob.vertex_groups.new(name=name).add(ids,1,'REPLACE')
A.hide_set(True)
sc.world=bpy.data.worlds.new('Estudio')
sc.world.color=(.24,.26,.33)
sc.render.engine='CYCLES';sc.cycles.samples=12;sc.cycles.use_denoising=True
sc.render.resolution_x=960;sc.render.resolution_y=1200;sc.render.resolution_percentage=100
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
def aim(o,p):o.rotation_euler=(V(p)-o.location).to_track_quat('-Z','Y').to_euler()
for loc,pow,col in [((-180,-250,330),2200000,(1,.79,.58)),((170,-240,200),1250000,(.63,.75,1)),((60,155,260),3300000,(1,.66,.39))]:
 bpy.ops.object.light_add(type='AREA',location=loc)
 o=bpy.context.object;o.data.energy=pow;o.data.color=col;o.data.shape='DISK';o.data.size=180;aim(o,(0,0,100));o.hide_set(True)
bpy.ops.mesh.primitive_plane_add(size=50000,location=(0,0,-.2))
o=bpy.context.object;o.name='Estudio';m=bpy.data.materials.new('Fondo');m.use_nodes=True;m.node_tree.nodes.get("Principled BSDF").inputs[0].default_value=(.012,.016,.022,1);m.diffuse_color=(.015,.018,.026,1);o.data.materials.append(m);o.hide_set(True)
bpy.ops.object.camera_add(location=(185,-490,137))
cam=bpy.context.object;sc.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=213;aim(cam,(0,0,94));cam.hide_set(True)
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   sp=area.spaces.active;sp.region_3d.view_location=(0,0,94);sp.region_3d.view_distance=295;sp.region_3d.view_rotation=cam.rotation_euler.to_quaternion();sp.shading.color_type='TEXTURE';sp.overlay.show_overlays=False
bpy.context.view_layer.objects.active=ob;ob.select_set(True)
sc.render.filepath='//Ronin.png'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Ronin.blend'))
bpy.ops.render.render(write_still=True)

