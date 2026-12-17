import bpy as b, sys, os, math, json
from math import sin,cos,pi,sqrt
from mathutils import Vector as V,Quaternion as Q,Matrix
from pathlib import Path
D=Path(__file__).resolve().parent
stage=int(sys.argv[-1])
b.ops.wm.read_factory_settings(use_empty=True)
sc=b.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
sc.render.fps=60
sc.render.engine='CYCLES'
sc.cycles.samples=4
sc.cycles.use_denoising=True
sc.world=b.data.worlds.new('Estudio')
sc.world.color=(.19,.23,.30)
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
def aim(o,p):o.rotation_euler=(V(p)-o.location).to_track_quat('-Z','Y').to_euler()
for loc,e,c in [((-520,-300,200),2150000,(1,.9,.8)),((520,-300,220),2150000,(1,.9,.8)),((-200,-350,390),4700000,(1,.87,.7)),((300,-180,180),2200000,(.58,.74,1)),((0,180,290),3900000,(1,.74,.47))]:
 b.ops.object.light_add(type='AREA',location=loc)
 o=b.context.object;o.data.energy=e;o.data.color=c;o.data.size=300;aim(o,(0,0,104))
b.ops.object.camera_add(location=(0,-710,135))
cam=sc.camera=b.context.object;cam.data.type='ORTHO'
M=[]
for name,h,metal,rough in [('Indigo','383741',0,.83),('Tinta','211f25',0,.68),('Hierro','373238',.64,.53),('Oro','a47a52',.69,.44),('Lacre','8a2926',.23,.45),('Marfil','aa8973',.12,.51),('Acero','b4d1e1',.94,.23),('Cuero','532d25',0,.64),('Piel','b5744c',0,.57),('Ojo','ffac33',.1,.3)]:
 m=b.data.materials.new(name);M.append(m);m.use_nodes=True
 nt=m.node_tree;L=nt.links.new
 def N(t,x,y):
  a=nt.nodes.new('ShaderNode'+t);a.location=x,y;return a
 bs=nt.nodes.get('Principled BSDF')
 col=tuple((v/255)**2.2 for v in bytes.fromhex(h))+(1,)
 m.diffuse_color=col;bs.inputs['Metallic'].default_value=metal
 tex=N('TexCoord',-1160,100)
 noise=N('TexNoise',-900,80);noise.inputs['Scale'].default_value=45;noise.inputs['Detail'].default_value=5
 L(tex.outputs['Generated'],noise.inputs[0])
 ramp=N('ValToRGB',-620,180)
 for i,f in enumerate([.45,1.45]):
  el=ramp.color_ramp.elements[i];el.position=.22+i*.58;el.color=tuple(x*f for x in col[:3])+(1,)
 L(noise.outputs[0],ramp.inputs[0])
 attr=N('Attribute',-650,450);attr.attribute_name='Borde'
 mix=N('MixRGB',-305,310);mix.inputs[2].default_value=(.49,.42,.31,1) if metal else tuple(x*1.65 for x in col[:3])+(1,)
 L(attr.outputs['Fac'],mix.inputs[0]);L(ramp.outputs[0],mix.inputs[1]);L(mix.outputs[0],bs.inputs['Base Color'])
 rr=N('MapRange',-340,15);rr.inputs[3].default_value=rough-.16;rr.inputs[4].default_value=rough+.16;L(noise.outputs[0],rr.inputs[0]);L(rr.outputs[0],bs.inputs['Roughness'])
 fine=N('TexNoise',-900,-340);fine.inputs['Scale'].default_value=320;L(tex.outputs['Generated'],fine.inputs[0])
 height=fine.outputs[0]
 if name in ('Indigo','Tinta','Lacre'):
  for i in range(2):
   wave=N('TexWave',-1380,-380-i*400);wave.bands_direction='XZ'[i];wave.inputs['Scale'].default_value=155
   L(tex.outputs['Generated'],wave.inputs[0]);mul=N('Math',-660+i*180,-340);mul.operation='MULTIPLY';L(height,mul.inputs[0]);L(wave.outputs[0],mul.inputs[1]);height=mul.outputs[0]
 bump=N('Bump',-230,-270);bump.inputs['Strength'].default_value=.24;bump.inputs['Distance'].default_value=.035
 L(height,bump.inputs['Height']);L(bump.outputs[0],bs.inputs['Normal'])
 if name=='Ojo':bs.inputs['Emission Color'].default_value=col;bs.inputs['Emission Strength'].default_value=1.4
parts={};objs=[];weights={}
def grid(rows,m,w,cap=True,loop=True):
 v,f,idx,ws,wear=parts.setdefault(part,([],[],[],[],[]));n=len(rows[0]);start=len(v)
 for j,row in enumerate(rows):
  for p in row:
   p=V(p);v.append(p);ws.append(w(p) if callable(w) else w)
   wear.append((.045+.29*(.5+.5*sin(p.x*4+p.y*8+p.z*3))) if j in (0,len(rows)-1) and m in (2,3,4,6,7) else 0.)
  if j:
   for i in range(n if loop else n-1):
    a=start+(j-1)*n+i;c=start+(j-1)*n+(i+1)%n
    f.append((a,c,c+n,a+n));idx.append(m)
 if cap:
  f.extend([tuple(reversed(range(start,start+n))),tuple(range(len(v)-n,len(v)))]);idx.extend([m,m])
def ring(m,w,levels,x=0,y=0,n=16,fold=0):
 rows=[]
 for z,r,d,*xy in levels:
  a,c=xy or [x,y]
  rows.append([(a+r*sin(t)*(1+fold*cos(8*t)),c-d*cos(t)*(1+fold*cos(8*t)),z) for t in [2*pi*i/n for i in range(n)]])
 grid(rows,m,w)
def pipe(m,w,points,r,n=10,aspect=1):
 rows=[];ps=list(map(V,points))
 for i,p in enumerate(ps):
  t=(ps[min(i+1,len(ps)-1)]-ps[max(0,i-1)]).normalized()
  u=t.cross(V((0,1,0)) if abs(t.y)<.95 else V((0,0,1))).normalized();v=t.cross(u);R=r[i] if isinstance(r,list) else r
  rows.append([p+R*(u*cos(j*2*pi/n)+aspect*v*sin(j*2*pi/n)) for j in range(n)])
 grid(rows,m,w)
def ell(m,w,p,r,n=12,k=6):
 x,y,z=p;a,c,d=r
 ring(m,w,[(z+d*sin(t),a*cos(t),c*cos(t)) for t in [-1.51+3.02*i/k for i in range(k+1)]],x,y,n)
def blend(a,c,t):
 t=max(0,min(1,t));return {a:1-t,c:t}
def torso(p):return blend('pelvis','spine_01',(p.z-94)/15) if p.z<110 else blend('spine_01','spine_03',(p.z-110)/26)
sides=[(1,'_l'),(-1,'_r')]
part='Cuerpo'
ring(0,torso,[(87,14,10),(94,17,12),(100,16,12),(107,15,11),(114,15,11),(124,18,12),(137,22,14),(145,23,12),(151,16,9),(155,7,7)],n=24)
ring(8,'neck_01',[(148,7,6),(165,6,6)])
ell(8,'head',(0,-1,171),(10,11,13),20,10)
for s,l in sides:
 th='thigh'+l;ca='calf'+l;ft='foot'+l;up='upperarm'+l;lo='lowerarm'+l;ha='hand'+l
 def leg(p):return blend(ca,th,(p.z-45)/13) if p.z<82 else blend(th,'pelvis',(p.z-82)/16)
 part='Hakama'
 ring(0,leg,[(32,7,8),(36,9,9),(41,12,13),(46,11,11),(50,10,11),(54,11,12),(59,13,14),(73,14,15),(86,13,14),(94,11,12)],s*11,0,32,.075)
 part='Tabi'
 ring(1,ft,[(0,6,13),(1.8,6.7,14),(4,6.5,14),(7,6.4,12),(11,5.9,7,s*11,0),(15,5.4,6,s*11,0)],s*11,-6)
 ring(7,ca,[(7,5,6),(12,6,7),(22,7,8),(32,8,9),(35,10,10)],11*s)
 for z in (13,26,32):ring(1,ca,[(z,6+z*.08,7+z*.08),(z+2,6+z*.08,7+z*.08)],11*s)
 part='Haori'
 ell(0,up,(s*19,0,144),(10,11,10))
 def arm(p):
  along=(abs(p.x)+163-p.z)*.5
  return blend(up,lo,(along-32)/14) if along>26 else blend('spine_03',up,(along-13)/11)
 pipe(0,arm,[(s*x,0,163-x) for x in (15,20,26,32,36,39,42,45,49,54,57)],[8,11,11,10,11,12,11,9,7,5,4],16)
 pipe(1,ha,[(s*54,0,109),(s*58,-1,105),(s*61,-2,102)],[4,5,4],12)
 for i in range(4):
  y=-5+i*2.35
  pipe(7,ha,[(s*60,y,103),(s*63,y,99),(s*62,y,96),(s*59,y,96)],[1.25,1.2,1,.7],7)
 pipe(7,ha,[(s*57,-4,104),(s*58,-6,100),(s*60,-5,98)],[1.8,1.6,1.1],8)
part='Obi'
ring(7,'pelvis',[(93,19,15),(104,18,14)],n=28)
part='Cuello'
ring(1,'spine_03',[(144,13,12),(150,14,12),(155,11,10),(158,10,9)],n=24)
def build():
 for name,(v,f,idx,ws,wear) in parts.items():
  me=b.data.meshes.new(name);me.from_pydata(v,[],f);assert not me.validate(),name
  ob=b.data.objects.new(name,me);sc.collection.objects.link(ob);objs.append(ob);weights[ob]=ws
  for m in M:me.materials.append(m)
  for p,i in zip(me.polygons,idx):p.material_index=i;p.use_smooth=len(p.vertices)==4 and i not in (2,3,6)
  me.attributes.new('Borde','FLOAT','POINT').data.foreach_set('value',wear)
 print('TRIS',sum(len(p.vertices)-2 for o in objs for p in o.data.polygons),flush=True)
def render(name,width,height,scale,z=97):
 sc.render.resolution_x=width;sc.render.resolution_y=height;sc.render.resolution_percentage=100
 cam.data.ortho_scale=scale;aim(cam,(0,0,z))
 sc.render.filepath=str(D/(name+'.png'));b.ops.render.render(write_still=True)
def check(j):
 if stage!=j:return
 build()
 for ob in objs:
  for i,a in enumerate([0,90,180,38]):
   t=ob if not i else ob.copy()
   if i:sc.collection.objects.link(t)
   t.location.x=(i-1.5)*168;t.rotation_euler.z=a*pi/180
 render('Bloque'+str(j),1120,392,680)
 sys.exit(0)
check(1)

def badge(x,y,z,r,w):
 ell(3,w,(x,y,z),(r,.8,r),16,5)
 ell(1,w,(x,y-.58,z),(r*.84,.53,r*.84),16,4)
 for i in range(4):
  a=pi*i/2;pipe(3,w,[(x+r*t*sin(a),y-1.14,z+r*t*cos(a)) for t in (.02,.44,.75)],[.08,.21*r,.04],4)
for s,l in sides:
 part='Faldones'
 def falda(p):return blend('pelvis','cloth'+l,(96-p.z)/26)
 def hem(t,u):
  a=.19+t*(pi-.194)
  r=19+23*u+.95*cos(24*t)*u;d=17+15*u+1.45*cos(32*t)*u
  return V((s*r*sin(a),-d*cos(a),97-u*(55+5*cos(a*2)+2*sin(19*t))))
 grid([[hem(i/32,u) for i in range(33)] for u in (0,.04,.08,.12,.16,.2,.245,.29,.335,.38,.47,.61,.8,.94,1)],0,falda,False,False)
 for j in range(5):
  path=[]
  for i in range(15):
   p=hem(.026+j*.19+i*.012,.92-.106*sin(i*pi/14)**4-.026*cos(i*pi/3.5))
   path.append((p.x*1.008,p.y*1.01,p.z))
  pipe(5,falda,path,[.12+.79*sin(i*pi/14) for i in range(15)],5)
 pipe(5,falda,[hem(.0,i/12) for i in range(13)],.38,5)
 part='Sode'
 up='upperarm'+l;lo='lowerarm'+l
 def sleeve(m,w,x1,x2,r1,r2):
  pipe(m,w,[(s*x,0,163-x) for x in (x1,x2)],[r1,r2],16)
 sleeve(0,up,17,34,11.5,16.5)
 sleeve(5,up,33,34,16.6,16.8)
 for i in range(3):
  x=17+i*3.7
  sleeve(2,'sode'+l,x,x+4,12+i,14+i)
  sleeve(3,'sode'+l,x+3.6,x+4.2,14+i,14.1+i)
 for i in range(3):ell(3,'sode'+l,(s*(20+4*i),-14-i,143-i*4),(1,1,1),8,4)
 part='Kote'
 sleeve(2,lo,43,56,9.7,5.6)
 for x,r in [(43,10),(49,8.6),(55,6.7)]:sleeve(3,lo,x,x+1.1,r,r-.3)
 part='Tabi'
 for z,r in [(12,7.3),(27,8.7),(33,10.5)]:
  ring(3,'calf'+l,[(z,r,r+1),(z+1.5,r,r+1)],11*s,n=12)
 pipe(5,'foot'+l,[(s*4,-8,3),(s*6,-9,8),(s*10,-10,11),(s*14,-10,11),(s*18,-9,8),(s*18,-8,3)],1.1,7)
 part='Do'
 pipe(7,torso,[(s*16,-8,148),(s*10,-13,139),(0,-14,126),(-s*12,-10,106)],2.65,8)
 pipe(3,torso,[(s*15,-10,148),(s*9,-15,139),(0,-16,126),(-s*12,-12,106)],.49,6)
 part='Obi'
 pipe(4,lambda p:blend('pelvis','cloth'+l,(96-p.z)/26),[(2*s,-19,99),(6*s,-23,92),(6.5*s,-25,86),(7*s,-26,81),(8*s,-29,74),(9*s,-33,64+s*4)],[2.3,3.3,3.4,3.5,3.7,4],8,.37)
for i in range(3):
 z=103+i*5
 ring(2,torso,[(z,19,14),(z+6,18,13)],n=24)
 ring(3,torso,[(z,19.3,14.4),(z+1,19.3,14.4)],n=24)
badge(0,-16,127,5.3,'spine_03')
part='Obi'
for j in range(3):
 pipe(4,'pelvis',[(20*sin(i*pi/18),-16*cos(i*pi/18),95+3*j+1.5*sin(i*pi/9+j)) for i in range(37)],1.7,7)
ell(4,'pelvis',(0,-18,98),(5,4,4))
badge(13,-14,98,3.6,'pelvis')
part='Capucha'
ring(1,'spine_03',[(125,3,2,0,14),(138,15,7,0,12),(148,18,7,0,9),(154,11,6,0,8)],n=20)
for s,l in sides:
 pipe(0,'spine_03',[(0,17,126),(s*12,19,139),(s*17,12,148),(s*13,0,152),(s*6,-11,149),(0,-14,141)],2.9,10)
check(2)

part='Menpo'
H='head'
ring(1,H,[(154,7,7),(158,10,10),(163,10,12),(167,10.5,12.5),(169,10,12)],y=-1,n=24)
ring(1,H,[(156,8,7),(164,10,10),(173,11,11),(181,8,8)],y=2,n=20)
for s,l in sides:
 ell(8,H,(s*9.7,0,169),(1.6,2,3.1))
 pipe(1,H,[(s*1,-12,171),(s*5,-11,171.8),(s*8,-9,172.6)],[.5,1.25,.75],8)
 pipe(1,H,[(s*1,-12,173),(s*6,-10.6,174.7),(s*9,-7,174)],[.5,1.1,.1],7)
 ell(9,H,(s*4.1,-12.65,171.5),(.71,.44,.56),8,4)
 pipe(2,H,[(0,-14,159),(s*5,-12.8,161),(s*10,-7,165),(s*10,-4,170)],[.6,1,1,.4],6)
 pipe(1,H,[(s*9,-5,177),(s*10,-7,169),(s*8,-8,160)],[3,1.7,.21],8)
pipe(1,H,[(0,-13,162),(0,-13,168),(0,-11.8,169)],[2,2.3,.5],6)
part='Kasa'
def hat(a,r):
 return V((r*sin(a),-2-r*cos(a),194-.45*r-.0008*r*r-1.4*cos(a)*r/38))
for m,d in [(5,0),(7,-.82)]:
 grid([[hat(i*pi/32,r)+V((0,0,d)) for i in range(64)] for r in (39,36,29,21,13,6,1)],m,H,False)
for j in range(40):
 pipe(7 if j%4 else 3,H,[hat(j*pi/20,r) for r in (38.9,25,12,1)],.17 if j%4 else .28,5)
for r in (39,35,21,8):
 pipe(7,H,[hat(j*pi/32,r) for j in range(65)],.64 if r==39 else .21,5)
ell(3,H,(0,-2,193.4),(2,2,1.4))
check(3)
part='Saya'
def saya(t):return V((26+9*t,-14+80*t,100-35*t+4*t*t))
pipe(1,'saya',[saya(j/12) for j in range(13)],2.65,12,.8)
for a in (0,.08,.18,.96):pipe(3,'saya',[saya(a),saya(a+.032)],2.85,12,.82)
pipe(7,'saya',[(18,-4,99),(26,-5,98),(27,1,95),(19,4,100)],2,8)
part='Katana'
grip=V((-60,-2,100))
def k(t):return grip+V((0,-t,.00064*max(t-7,0)**2))
pipe(1,'katana',[k(-19),k(7)],1.64,12)
for i in range(10):pipe(3,'katana',[k(-19+2.5*i),k(-18.45+2.5*i)],1.72,8)
for t,r in [(-19,2),(6,5.7),(7.2,2.1)]:pipe(3,'katana',[k(t),k(t+1.1)],r,14)
grid([[k(t)+V((x*scale,0,z*scale)) for x,z in [(-.42,.6),(0,-1.86),(.42,.6),(.31,1.6),(-.31,1.6)]] for t,scale in [(8,1),(26,1),(42,.94),(60,.87),(77,.82),(84,.78),(89,.06)]],6,'katana')
pipe(2,'katana',[k(t)+V((0,0,1.44)) for t in (8,26,42,60,77,84)],.32,5)
check(4)
build()
arm=b.data.armatures.new('Isamu')
A=b.data.objects.new('Armature',arm);sc.collection.objects.link(A)
b.context.view_layer.objects.active=A;A.select_set(True);b.ops.object.mode_set(mode='EDIT')
def bone(n,p,q,parent=''):
 h=arm.edit_bones.new(n);h.head=p;h.tail=q
 if parent:h.parent=arm.edit_bones[parent]
bone('root',(0,0,0),(0,8,0))
for n,z,z2,par in [('pelvis',96,105,'root'),('spine_01',105,118,'pelvis'),('spine_02',118,132,'spine_01'),('spine_03',132,149,'spine_02'),('neck_01',149,160,'spine_03'),('head',160,184,'neck_01')]:bone(n,(0,0,z),(0,0,z2),par)
for s,l in sides:
 def pt(x,z,y=0):return (x*s,y,z)
 for n,p,q,par in [('thigh',pt(11,96),pt(11,50,-2),'pelvis'),('calf',pt(11,50,-2),pt(11,10),'thigh'+l),('foot',pt(11,10),pt(11,4,-14),'calf'+l),('ball',pt(11,4,-14),pt(11,4,-19),'foot'+l),('clavicle',pt(3,145),pt(18,145),'spine_03'),('upperarm',pt(18,145),pt(39,124),'clavicle'+l),('lowerarm',pt(39,124),pt(56,107),'upperarm'+l),('hand',pt(56,107),pt(60,100,-2),'lowerarm'+l),('sode',pt(18,145),pt(30,133),'upperarm'+l),('cloth',pt(11,96),pt(20,45),'pelvis')]:bone(n+l,p,q,par)
bone('saya',saya(0),saya(1),'pelvis')
bone('katana',grip,k(85),'hand_r')
b.ops.object.mode_set(mode='OBJECT')
arm.display_type='OCTAHEDRAL'
for ob in objs:
 groups={}
 for i,w in enumerate(weights[ob]):
  if isinstance(w,str):w={w:1.}
  assert abs(sum(w.values())-1)<.0001
  for n,x in w.items():
   assert n in arm.bones
   if n not in groups:groups[n]=ob.vertex_groups.new(name=n)
   if x>0:groups[n].add([i],x,'REPLACE')
 ob.parent=A;ob.modifiers.new('Deform','ARMATURE').object=A
 # UV por cara para el material de transferencia. Los nodos usan coordenadas generadas.
 uv=ob.data.uv_layers.new(name='Material')
 for p in ob.data.polygons:
  for j,i in enumerate(p.loop_indices):
   t=2*pi*j/len(p.vertices);uv.data[i].uv=((p.material_index%4+.5+.46*cos(t))/4,(p.material_index//4+.5+.46*sin(t))/3)
def export(name,things,anim=False):
 b.ops.object.select_all(action='DESELECT')
 for o in things:o.select_set(True)
 b.context.view_layer.objects.active=A
 b.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,add_leaf_bones=False,bake_anim=anim,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_step=1,bake_anim_simplify_factor=0,mesh_smooth_type='FACE',use_mesh_modifiers=True)
if stage==6:
 import numpy as np
 rng=np.random.default_rng(93)
 color=np.ones((1024,1024,4),np.float32);orm=color.copy()
 yy,xx=np.mgrid[:256,:256];edge=np.maximum(0,1-(128-np.maximum(abs(xx-128),abs(yy-128)))/15)
 for i,m in enumerate(M):
  cell=np.s_[256*(i//4):256*(i//4+1),256*(i%4):256*(i%4+1)]
  bs=m.node_tree.nodes.get('Principled BSDF')
  metal=bs.inputs['Metallic'].default_value
  rough=next(n for n in m.node_tree.nodes if n.type=='MAP_RANGE').inputs[3].default_value+.16
  grain=rng.normal(0,.013,(256,256))+.018*np.sin(xx*.081+np.cos(.172*yy))
  if i in (0,1,4,5):grain+=.032*np.sin(xx*1.6)*np.cos(yy*1.6)
  wear=edge*np.maximum(0,rng.normal(.14,.065,(256,256))) if i in (2,3,6,7) else edge*.004
  color[cell][:,:,:3]=np.array(m.diffuse_color[:3])*((1+grain)*(1-wear))[:,:,None]+wear[:,:,None]*.44
  orm[cell][:,:,1]=rough+grain*.4-wear*.28;orm[cell][:,:,2]=metal
 for name,arr in [('Color',color),('ORM',orm)]:
  img=b.data.images.new('T_Isamu_'+name,1024,1024)
  if name=='ORM':img.colorspace_settings.name='Non-Color'
  img.pixels.foreach_set(np.clip(arr,0,1).astype('float32').ravel());img.filepath_raw=str(D/('T_Isamu_'+name+'.png'));img.file_format='PNG';img.save()
 b.ops.object.select_all(action='DESELECT')
 for ob in objs:
  c=ob.copy();c.data=ob.data.copy();sc.collection.objects.link(c);c.select_set(True)
 b.context.view_layer.objects.active=c;b.ops.object.join();c.name='SK_Isamu';c.data.materials.clear();c.data.materials.append(M[0])
 export('SK_Isamu',[A,c]);b.data.objects.remove(c,do_unlink=True)
PB=A.pose.bones;R={h.name:h.matrix_local.copy() for h in arm.bones}
def rot(axis,deg):return Q(V(axis),math.radians(deg))
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
def limb(n1,n2,end,pole):
 a=world[n1].translation;d=end-a
 u=d.normalized();L=PB[n1].bone.length;M=PB[n2].bone.length
 dist=max(abs(L-M)+.1,min(d.length,L+M-.03))
 proj=(dist*dist+L*L-M*M)/(2*dist)
 bend=(pole-u*pole.dot(u)).normalized()
 mid=a+proj*u+sqrt(max(0,L*L-proj*proj))*bend
 for name,tip in [(n1,mid),(n2,a+dist*u)]:
  mat=world[name];vec=(tip-mat.translation).normalized()
  old=mat.to_quaternion()@V(Y)
  orient(name,old.rotation_difference(vec)@mat.to_quaternion())
def update(n):
 h=PB[n];p=h.parent
 world[n]=(world[p.name]@R[p.name].inverted() if p else Matrix.Identity(4))@R[n]@h.matrix_basis
 for child in h.children:update(child.name)
def orient(n,q):
 h=PB[n];old=world[n].to_quaternion()
 h.rotation_quaternion=(h.rotation_quaternion@old.inverted()@q).normalized()
 update(n)
def absolute(n,q):orient(n,q@R[n].to_quaternion())
# lateral, adelante, altura y dirección del filo
ready=(-14,39,112, .22,1,.32)
data={
'Guardia':(120,[(0,ready),(60,(-13,40,114,.2,1,.38)),(120,ready)]),
'Caminar':(64,[]),'Correr':(40,[]),'Sprint':(32,[]),
'Esquiva':(39,[(0,ready),(8,(-34,21,94,-.6,.4,-.5)),(17,(-43,-14,87,-.28,-1,-.29)),(26,(-37,14,91,-.8,.43,-.35)),(39,ready)]),
'Horizontal':(47,[(0,ready),(10,(-51,2,139,-.8,-.6,.36)),(14,(-48,31,133,-1,.1,.22)),(18,(-10,53,128,.1,1,0)),(23,(27,34,121,1,.18,-.13)),(31,(22,29,113,.9,-.2,-.44)),(47,ready)]),
'Ascendente':(49,[(0,ready),(11,(21,29,91,.8,.1,-.69)),(16,(13,42,104,.5,.76,-.44)),(21,(-21,54,135,-.43,.82,.51)),(27,(-47,24,155,-.9,.2,.74)),(34,(-46,24,148,-.72,.48,.48)),(49,ready)]),
'Estocada':(54,[(0,ready),(15,(-37,8,118,.25,1,.14)),(19,(-26,31,120,.17,1,.12)),(24,(-8,72,122,.06,1,.03)),(30,(-8,69,120,.08,1,.05)),(41,(-26,24,110,.44,1,.17)),(54,ready)]),
'Desvio':(32,[(0,ready),(7,(-30,34,136,.48,.31,.86)),(11,(-34,39,137,.95,.18,.38)),(15,(-38,31,133,.9,.1,.51)),(32,ready)]),
'Impacto':(37,[(0,ready),(6,(-41,24,125,-.9,.5,.2)),(13,(-46,12,105,-.72,.58,-.42)),(37,ready)])}
def smooth(t):
 t=max(0,min(1,t));return t*t*(3-2*t)
def pulse(f,a,c,d):return smooth((f-a)/(c-a))*(1-smooth((f-c)/(d-c)))
def sample(keys,f):
 for (a,p),(z,q) in zip(keys,keys[1:]):
  if f<=z:return [x+(y-x)*smooth((f-a)/(z-a)) for x,y in zip(p,q)]
 return keys[-1][1]
def pose(name,f,dur,keys):
 global world
 world={}
 for h in PB:h.matrix_basis=Matrix.Identity(4)
 update('root')
 t=2*pi*f/dur;walk=name in ('Caminar','Correr','Sprint')
 speed={'Caminar':1,'Correr':2,'Sprint':3}.get(name,0)
 attack=name in ('Horizontal','Ascendente','Estocada')
 peak={'Estocada':25,'Ascendente':20,'Horizontal':21,'Esquiva':17,'Impacto':8,'Desvio':10}.get(name,60)
 push=pulse(f,0,peak,dur) if not walk else 0
 wind=pulse(f,0,11,20) if attack else 0
 dash=name=='Esquiva'
 lean=7+speed**2*2.7+push*({'Esquiva':30,'Impacto':-26,'Estocada':20}.get(name,6))-wind*5
 turn=6+({'Horizontal':32,'Ascendente':-25,'Estocada':14,'Desvio':-18,'Impacto':-22}.get(name,0))*push-42*wind*(1 if name=='Horizontal' else -1 if name=='Ascendente' else .3)
 if walk:turn+=6*sin(t)
 drop=7+((5+speed*2)*cos(t)**2+speed if walk else (1.4*cos(t)-1.4 if name=='Guardia' else 0))+push*(23 if dash else 11 if attack else 4)
 front=(12*push-5*wind if attack else 6*push if dash else 0)
 pelvis=V((2*sin(t) if walk or name=='Guardia' else -3*push,-front,96-drop))
 PB['pelvis'].location=R['pelvis'].to_quaternion().inverted()@(pelvis-V((0,0,96)));update('pelvis')
 for n,k1 in [('pelvis',.17),('spine_01',.4),('spine_02',.68),('spine_03',1),('neck_01',.62),('head',.23)]:
  absolute(n,rot(Z,turn*k1)@rot(X,lean*k1))
 for s,l in sides:
  phase=t+(pi if s<0 else 0)
  stride=(19+speed*8)*cos(phase) if walk else -s*(10+(push*18 if (attack or dash) and s<0 else 0))
  lift=max(0,sin(phase))**1.6*(6+speed*6) if walk else (11*pulse(f,6,13,peak)+9*pulse(f,peak+3,(peak+dur)/2,dur-2) if s<0 and (attack or dash) else 0)
  ankle=V((s*(13+3*push),-stride,10+lift))
  limb('thigh'+l,'calf'+l,ankle,V((s*.27,-1,0)))
  absolute('foot'+l,rot(Z,10*s)@rot(X,lift*1.2))
  knee=world['calf'+l].translation-world['thigh'+l].translation
  tilt=math.degrees(math.atan2(knee.y,-knee.z))
  absolute('cloth'+l,rot(X,tilt*.81+7-speed)@rot(Y,-s*(3+push))@rot(Z,2*sin(t-.4)))
  if s>0:
   target=V((28,-16-front,103-drop+2*sin(t)))
   if attack or dash:target+=V((12,24,4))*push
   handQ=rot(Y,-23)@rot(X,-22)
  else:
   x,y,z,dx,dy,dz=sample(keys,f) if keys else (-37-3*speed,18-9*speed+9*sin(t),99-2*speed+3*cos(t),-.68,-.25*speed,-.55)
   if walk:dy=-.6-.16*speed;dz=-.46
   target=V((x,-y,z-drop+7))
   handQ=V((0,-1,0)).rotation_difference(V((dx,-dy,dz)).normalized())
  wrist=target-handQ@(R['hand'+l].translation-V((56*s,0,107))+V((4*s,-2,-7)))
  limb('upperarm'+l,'lowerarm'+l,wrist,V((.52*s,.46,-1)))
  absolute('hand'+l,handQ)
  absolute('sode'+l,rot(Y,s*(14+4*sin(t-.3)))@rot(Z,turn*.57))
 absolute('saya',rot(X,3*sin(t-.3)+4*speed)@rot(Z,-4))
world={}
def animate(name):
 dur,keys=data[name];sc.frame_start=1;sc.frame_end=dur+1
 A.animation_data_create();act=b.data.actions.new(name);act.use_fake_user=True;A.animation_data.action=act
 prev={}
 for f in list(range(0,dur,2))+[dur]:
  pose(name,f,dur,keys)
  for h in PB:
   q=h.rotation_quaternion
   if h.name in prev and prev[h.name].dot(q)<0:q.negate()
   prev[h.name]=q.copy()
   h.keyframe_insert('rotation_quaternion',frame=f+1,group=h.name)
   if h.name=='pelvis':h.keyframe_insert('location',frame=f+1,group=h.name)
 for fc in act.layers[0].strips[0].channelbag(act.slots[0]).fcurves:
  for kf in fc.keyframe_points:
   kf.interpolation='BEZIER';kf.handle_left_type=kf.handle_right_type='AUTO_CLAMPED'
  fc.update()
 sc.frame_set(1)
 return act
def strip(name):
 dur=data[name][0];copies=[]
 for i,f in enumerate([0,round(dur*.23),round(dur*.43),round(dur*.63),round(dur*.84)]):
  sc.frame_set(f+1);dg=b.context.evaluated_depsgraph_get()
  for o in objs:
   me=b.data.meshes.new_from_object(o.evaluated_get(dg))
   ob=b.data.objects.new('Vista',me);sc.collection.objects.link(ob);copies.append(ob)
   ob.location.x=(i-2)*232;ob.rotation_euler.z=-.85 if name not in ('Sprint','Correr','Caminar') else .92
 for o in objs:o.hide_render=True
 render(name,1300,300,1170,110)
 for o in objs:o.hide_render=False
 for ob in copies:
  me=ob.data;b.data.objects.remove(ob,do_unlink=True);b.data.meshes.remove(me)
actions={}
for name in data:
 actions[name]=animate(name)
 strip(name)
 if stage==6:export('AN_'+name,[A],True)
A.animation_data.action=actions['Guardia'];sc.frame_end=121;sc.frame_set(1)
cam.data.ortho_scale=238;aim(cam,(0,0,97))
sc.render.resolution_x=1024;sc.render.resolution_y=1200
for o in sc.objects:
 if o.type!='MESH':o.hide_set(True)
for screen in b.data.screens:
 for a in screen.areas:
  if a.type=='VIEW_3D':
   sp=a.spaces.active;sp.region_3d.view_location=(0,0,95);sp.region_3d.view_distance=305;sp.region_3d.view_rotation=cam.rotation_euler.to_quaternion();sp.shading.color_type='MATERIAL';sp.overlay.show_overlays=False
if stage==6:
 cam.location=(225,-625,108);sc.cycles.samples=22
 render('Isamu',900,1050,243,95)
 b.context.preferences.filepaths.save_version=0
 for o in objs:o.select_set(False)
 A.hide_set(False);A.select_set(True);b.context.view_layer.objects.active=A
 b.ops.wm.save_as_mainfile(filepath=str(D/'Isamu.blend'))






