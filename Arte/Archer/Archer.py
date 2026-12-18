"""Archer, malla de revisión para Blender 5.3. Parámetros -- cuerpo.fbx alto muestras vistas."""
import bpy,math,random,sys,os
from pathlib import Path
from math import sin,cos,pi,exp,sqrt,tau
from mathutils import Vector as V
D=Path(__file__).resolve().parent
arg=sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
bpy.ops.import_scene.fbx(filepath=str(Path(arg[0]).resolve()))
A=next(o for o in S.objects if o.type=='ARMATURE')
bpy.context.view_layer.objects.active=A
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
for o in list(S.objects):
 if o!=A:bpy.data.objects.remove(o,do_unlink=True)
A.name='Archer | Mannequin'; A.hide_render=True;A.show_in_front=False
bpy.data.orphans_purge(do_recursive=True)
random.seed(552)
U=random.uniform
def joint(n): return A.data.bones[n].head_local*100
def mix(a,b,t): return a+(b-a)*t
def sat(t):return min(1,max(0,t))
def sm(t):return sat(t)**2*(3-2*sat(t))
def loop(a):return abs((a+pi)%tau-pi)
def interp(l,t):
 u=sat(t)*(len(l)-1);i=min(len(l)-2,int(u));v=u-i
 def f(k):return l[min(len(l)-1,max(0,i+k))]
 return f(0)+.5*v*((f(1)-f(-1))+v*((2*f(-1)-5*f(0)+4*f(1)-f(2))+v*(3*(f(0)-f(1))+f(2)-f(-1))))
def rgb(h):return tuple((q/255)**2.2 for q in bytes.fromhex(h))+(1,)
tex={}
for name in ['Fibra','Trama','Piel']:
 im=bpy.data.images.load(str(D/(name+'.png')));im.colorspace_settings.name='Non-Color';tex[name]=im
def material(n,h,k=1,r=.74,m=0,g=0):
 mat=bpy.data.materials.new(n);mat.diffuse_color=rgb(h);mat.use_nodes=True
 nt=mat.node_tree;link=nt.links.new;bs=nt.nodes.get('Principled BSDF')
 bs.inputs['Base Color'].default_value=rgb(h);bs.inputs['Metallic'].default_value=m;bs.inputs['Roughness'].default_value=r
 if g:
  bs.inputs['Emission Color'].default_value=rgb(h);bs.inputs['Emission Strength'].default_value=g
 elif k>=0:
  def node(n,x,y):
   q=nt.nodes.new('ShaderNode'+n);q.location=x,y;return q
  t=node('TexImage',-1080,230);t.image=tex['Fibra']
  sep=node('SeparateColor',-760,230);link(t.outputs[0],sep.inputs[0])
  v=sep.outputs[k];a=node('ValToRGB',-530,360)
  for e,p,f in zip(a.color_ramp.elements,[.18,.79],[.21,2.1 if k!=2 else 3.6]):
   e.position=p;e.color=tuple(z*f for z in rgb(h)[:3])+(1,)
  link(v,a.inputs[0]);link(a.outputs[0],bs.inputs['Base Color'])
  rr=node('MapRange',-480,60);rr.inputs[3].default_value=min(1,r+.24);rr.inputs[4].default_value=max(.1,r-.22)
  link(v,rr.inputs[0]);link(rr.outputs[0],bs.inputs['Roughness'])
  bm=node('NormalMap',-437,-308);t=node('TexImage',-807,-301);t.image=tex['Trama' if k==1 else 'Piel']
  bm.inputs[0].default_value=[.48,.42,.15][k];link(t.outputs[0],bm.inputs['Color']);link(bm.outputs[0],bs.inputs['Normal'])
  if k==1:bs.inputs['Sheen Weight'].default_value=.035
 return mat
cloth=material('Lana de medianoche','1B192B')
hem=material('Orillo ciruela','342748')
silk=material('Faja de seda','54306B',1,.5)
under=material('Forro índigo','131321')
hide=material('Cuero ahumado','271E24',0,.49)
glove=material('Guantes','171520',0,.53)
steel=material('Hierro pavonado','353745',2,.34,.78)
edge=material('Filo bruñido','777687',2,.29,.84)
dark=material('Obsidiana','201D31',2,.28,.59)
tin=material('Plata antigua','9B9098',2,.4,.71)
void=material('Interior de la capucha','03020A',-1,1)
void.node_tree.nodes.get('Principled BSDF').inputs['Specular IOR Level'].default_value=.015
fire=material('Iris espectral','B559FF',-1,.3,.2,4)
pulse=material('Núcleo','E5BDFF',-1,.26,.12,7)
gem=material('Amatista','6335B2',2,.2,.42,.48)
def collection(n):
 global col
 col=bpy.data.collections.new(n);S.collection.children.link(col)
collection('01   /   Jubón y equipo')
bone='pelvis'
def mesh(n,pts,faces,uv,mat,b=None,smooth=True,th=0,be=0,wave=None):
 data=bpy.data.meshes.new(n);data.from_pydata([V(p)*.01 for p in pts],[],faces);data.update()
 ob=bpy.data.objects.new(n,data);col.objects.link(ob);data.materials.append(mat)
 lay=data.uv_layers.new()
 lay.data.foreach_set('uv',[x for poly in faces for i in poly for x in uv[i]])
 if smooth:data.polygons.foreach_set('use_smooth',[True]*len(faces))
 groups={}
 for i,p in enumerate(pts):
  wt=(b or bone);wt=wt(i,p) if callable(wt) else wt
  if type(wt)==str:wt={wt:1}
  for name,val in wt.items():
   assert name in A.data.bones,name
   if name not in groups:groups[name]=ob.vertex_groups.new(name=name)
   if val>0:groups[name].add([i],val,'REPLACE')
 if not wave and len(pts)>22:
  import bmesh
  bm=bmesh.new();bm.from_mesh(data)
  bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00001)
  bm.to_mesh(data);bm.free()
 if wave:
  ob.shape_key_add(name='Reposo')
  key=ob.shape_key_add(name='Corriente')
  for i,p in enumerate(pts):key.data[i].co+=wave(i,p)*.01
  for frame,value in [(1,0),(48,1),(97,0)]:
   key.value=value;key.keyframe_insert(data_path='value',frame=frame)
 if th:
  mod=ob.modifiers.new('Costura','SOLIDIFY');mod.thickness=th*.01;mod.offset=0
 if be:
  mod=ob.modifiers.new('Cantos','BEVEL');mod.width=be*.01;mod.segments=2
 ob.modifiers.new('Deformación','ARMATURE').object=A
 return ob
def grid(n,fun,nx,ny,mat,scale=(1,1),closed=False,cap=False,cut=None,**kw):
 pts=[];uv=[];fs=[]
 for j in range(ny+1):
  for i in range(nx+1):
   u=i/nx;t=j/ny;pts.append(V(fun(u,t)));uv.append((scale[0]*u,scale[1]*t))
   if i and j and not(cut and cut(i,j)):
    k=len(pts)-1;fs.append((k-nx-2,k-nx-1,k,k-1))
 if cap:fs.extend([tuple(reversed(range(nx+1))),tuple(range(ny*(nx+1),(ny+1)*(nx+1)))])
 return mesh(n,pts,fs,uv,mat,**kw)
def rings(n,rows,mat,fold=None,nn=40,steps=20,**kw):
 rows=[V(a) for a in rows]
 def pt(u,t):
  x,y,z,w,d=interp(rows,t)
  a=tau*u
  f=fold(a,t) if fold else 0
  return (x+(w+f)*sin(a),y-(d+f)*cos(a),z)
 return grid(n,pt,nn,steps,mat,(1.28,.7),cap=True,**kw)
def tube(n,ps,rs,mat,nn=9,steps=0,flat=1,ref=None,**kw):
 ps=[V(p) for p in ps];steps=steps or len(ps)-1
 if type(rs) in (float,int):rs=[rs,rs]
 xyz=[];p0=None
 for i in range(steps+1):
  t=i/steps;o=interp(ps,t);a=(interp(ps,t+.0001)-interp(ps,t-.0001)).normalized()
  v=V(ref) if ref else p0 if p0!=None else a.orthogonal()
  w=a.cross(v).normalized();v=w.cross(a).normalized();p0=v
  r=max(.023,interp(rs,t));xyz.append((o,v*r,w*r*flat))
 def pt(u,t):
  o,x,y=xyz[round(t*steps)];return o+x*cos(u*tau)+y*sin(u*tau)
 return grid(n,pt,nn,steps,mat,(max(rs)*.07,.43),cap=True,**kw)
def orb(n,p,r,mat,nn=14,**kw):
 if type(r) in (float,int):r=[r]*3
 def pt(u,t):
  a=tau*u;b=(t-.5)*3.138
  return V(p)+V((r[0]*cos(b)*sin(a),-r[1]*cos(b)*cos(a),r[2]*sin(b)))
 return grid(n,pt,nn,nn//2,mat,(.47,.3),cap=True,**kw)
def path(n,fn,r,mat,k=28,**kw):return tube(n,[fn(i/k) for i in range(k+1)],r,mat,7,**kw)
def torso(i,p):
 for low,high,b,c in [(87,104,'pelvis','spine_01'),(104,113,'spine_01','spine_02'),(113,123,'spine_02','spine_03'),(123,134,'spine_03','spine_04'),(134,145,'spine_04','spine_05')]:
  if p[2]<high:
   t=sm((p[2]-low)/(high-low));return {b:1-t,c:t}
 return 'spine_05'
rings('Jubón',[(0,0,85,16,10),(0,0,96,17,12),(0,1,108,14,10.7),(0,1,120,16.6,12),(0,-.8,133,21,14),(0,0,140,21.5,13.3),(0,1,145,19,10),(0,0,151,7,8),(0,0,163,7,7)],under,lambda a,t:.52*sin(a*9+14*t)+.4*cos(t*62+4*sin(a*2)),56,58,b=torso)
for i in range(5):
 z=106+i*6.57
 def chest(u,t):
  a=(u-.5)*3.0;w=16+i*1.47+t*1.4
  return V((w*sin(a),-.9-(12.5+i*.69+1.23*(1-t))*cos(a),z+8*t+5*abs(sin(a))**1.3+1.26*cos(a*3)))
 grid('Coraza flexible',chest,40,5,hide if i<3 else steel,th=.46,b=torso)
 path('Costilla',lambda u:chest(u,0),.24,edge if i in (2,4) else glove,b=torso)
 for t in [.185,.815]:orb('Remache',chest(t,.16),.49,tin,8,b=torso)
for j in range(5):
 def wrap(u,t):
  a=u*tau;d=19-j*.45+.84*sin(t*pi)+.58*sin(3*a+2*j)
  return V((d*sin(a),-.74*d*cos(a),92+j*2.4+5*t+2*sin(a+j*.6)+.7*sin(5*a)))
 grid('Seda cruzada',wrap,64,6,silk if j in (0,3) else hem,th=.24,b=torso)
def belt(u,t):
 a=u*tau;return V((20.5*sin(a),-16.27*cos(a),95-3.9*sin(a)+6.4*t))
grid('Cinturón',belt,64,4,hide,th=.67)
for j in [0,1]:path('Bies',lambda u:belt(u,j),.33,glove,64)
for i in range(29):orb('Tachuela',belt(i/29,.5),.42,tin,8)
def brooch(p,r,b):
 p=V(p)
 path('Anilla',lambda u:p+V((r*cos(tau*u),0,r*sin(tau*u))),r*.135,edge,36,b=b)
 for s in [-1,1]:
  tube('Garra',[p+V((0,-.64,r)),p+V((s*r*.61,-.92,0)),p+V((0,-.72,-r*1.17))],[.11,r*.21,.09],tin,7,b=b)
 orb('Ópalo',p+V((0,-.88,0)),(r*.41,.94,r*.79),gem,7,b=b,smooth=False)
brooch((2,-17.24,97),4.4,bone)
for i in range(2):
 strap=[(17,-6,99),(10,-14,114),(-1,-17,128),(-12,-16.4,139),(-19,-6,147)]
 tube('Bandolera',[(x+i*2.4,y-.47*i,z) for x,y,z in strap],2.4,hide,10,30,.28,(1,0,-1),b=torso)
brooch((-9,-18,139),3.64,'spine_04')
collection('02   /   Velo')
bone='head'
orb('Sombra',(0,-1,166),(10.6,12.4,14.1),void,44)
# Superficie continua desde la nuca hacia la boca del capuchón.
def hood(u,t):
 a=(u-.5)*tau
 h=cos(a);w=sin(a);top=max(h,0)**5
 edgeY=-12.6-9*top+2*sin(a*3)+2*w-4*max(-h,0)
 y=mix(29,edgeY,t)
 radius=sm(t*2.05)**.54
 crease=(.86*sin(8*a+4*t)+.68*sin(15*a-2*t)+.35*cos(20*a+t*4))*radius
 x=(14.6+3.8*max(0,-h)+.7*sin(5*t)+crease)*w*radius-5*(1-t)**3
 z=160+8*sin(pi*t)+radius*((16.9+crease)*h+1.6*sin(3*a)-6.6*top*t**5)-4*(1-t)**2+12*(1-t)**4
 return V((x,y,z))
grid('Capucha de viaje',hood,92,42,cloth,(1.16,.57),th=.59)
for j,t in enumerate([.935,.965,.998]):
 path('Ribete',lambda u:hood(u,t),[.2,.19,.53][j],[hem,steel,glove][j],92)
for s in [-1,1]:
 path('Pinza',lambda t:hood(.5+s*(.12+.08*(1-t)),t),.23,hem,42)
 for i in range(13):
  u=.5+s*(.065+i*.014)
  tube('Puntada',[hood(u,.98),hood(u+.006*s,.98)],.106,edge,5)
 tube('Ojo',[(s*1.8,-13.15,165.4),(s*4,-12.97,165.97),(s*6.74,-11.4,167.55)],[.07,.64,.025],fire,9,9)
 orb('Pupila',(s*3.8,-13.42,165.92),(.33,.21,.43),pulse,10)
for j in range(3):
 def mask(u,t):
  a=(u-.5)*2.5
  return (11*sin(a),-1-(12.9+.4*j)*cos(a),154+j*3+4*t+1.35*cos(a*4))
 grid('Máscara',mask,36,4,glove if j<2 else dark,th=.32)
bone='spine_05'
for j in range(6):
 def collar(u,t):
  a=u*tau
  r=23.7-1.59*j+2*sin(t*pi)+1.18*sin(3*a+j*2+t*.5)+.4*sin(a*13+t*3)
  return V((r*sin(a),-r*.82*cos(a),134+j*3.6+7*t+3*sin(a*2+j*.88)-5*max(0,cos(a))**4+sin(a*4-2*t)))
 grid('Cuello vuelto',collar,76,9,[under,cloth,hem,cloth,under,cloth][j],th=.42)
 path('Orillo',lambda u:collar(u,1),.36,hem if j==3 else glove,76)
for j in range(3):
 def cowl(u,t):
  x=(u-.5)*40
  return V((x,-22.1+8.1*(2*u-1)**2+.48*sin(7*u+j+t*3)-1.35*sin(t*pi)-j*.46,124+j*4.45+7*t+10*(abs(x)/21)**1.6+j*x*.056+2*sin(5*u+j*.45)))
 grid('Gola de sombra',cowl,48,9,[under,cloth,cloth][j],th=.55)
 path('Galón',lambda u:cowl(u,.02),.18,hem,46)
brooch((14,-20.1,141),3.74,bone)
for j in range(3):
 path('Cadena',lambda t:V((-13+27*t,-20-5.92*sin(t*pi),137-13*sin(t*pi)-j*1.43)),.175,edge,36,b=torso)
collection('03   /   Manto rasgado')
def coat(i,p):
 t=sm((p[2]-94)/52)
 return {'pelvis':1-t,'spine_05':t}
def waft(i,p):
 t=sat((141-p[2])/120)
 return V((11*sin(t*6+p[0]*.045),9*cos(t*6+p[0]*.12),3*sin(p[0]*.08)))*t*t
# Capas abiertas, festones quebrados y jirones con volumen.
for j in range(3):
 def fall(u,t):
  a=(u-.5)*2;v=abs(a);wind=t*t
  torn=sin(17*a+1.2*j)*5+3.1*cos(27*a-1.3)+2*sin(59*a)+2.1*sin(86*a)
  torn+=sum(16*exp(-((a-q)/.032)**2) for q in [-.85,-.32,.11,.46,.84])
  fl=sin(15*a+2*t)*3.6+1.44*sin(31*a-3*t)+.68*sin(53*a+t*6)
  if j==0:
   angle=a*2.38
   x=(18+17*t+2.36*sin(10*a+2*t))*sin(angle)
   y=(15+19*t)*cos(angle)+1.3+fl*(t+.17)
   z=95-t*(69-14*v+8*a)+(t**8)*torn
  else:
   h=108 if j==1 else 58
   x=a*(25+11*t+13*wind)+wind*(18+6*sin(6*t))+.43*fl
   y=16+7*t+35*wind-(15+9*t)*v**2+fl*(.6+t)+3*sin(6*t+4*a)+j*1.9
   z=146-5*v-t*(h-25*v*v+12*sin(3*a+j))+(t**7)*torn
   if j==2:y+=2+2*t
   axis=(z-92)/59
   distance=abs(x-(14-37*axis))
   y-=max(0,y-(39-24*axis))*sm((z-78)/10)*sm((19-distance)/10)*sm((163-z)/10)
  return V((x,y,z))
 def rip(i,k):
  return k>35+int(3*cos(i)) and (i in [12,13,44,78,97,121] or (i in (27,70,110) and k>42)) or (i-104)**2+4*(k-38)**2<6
 grid(['Faldón','Manto','Sobrecapa'][j],fall,132,50,[under,cloth,cloth][j],(1.61,1.8),cut=rip,th=.21,b=coat,wave=waft)
 for u in (0,1):path('Borde',lambda t:fall(u,t),.34,hem,50,b=coat,wave=waft)
 if j==2:
  for k in range(13):
   x=(k-6)*.133
   def feather(u,t):
    q=.5+.5*(x+.057*(u-.5)*sin(pi*t)**.55)
    return fall(q,.06+t*(.66-.21*abs(x)))+V((0,.7,0))
   grid('Pliegue de sombra',feather,5,17,under if k%2 else hem,th=.1,b=coat,wave=waft)
for j in range(11):
 s=1 if j%2 else -1;r=U(1,4);end=U(30,92);phi=U(0,6)
 def strip(u,t):
  x=s*(16+9*t+24*t*t+7*sin(t*5+phi))
  y=14+29*t+22*t*t+7*sin(7*t+phi)
  z=135-t*(135-end)+4*cos(7*t+phi)
  w=(u-.5)*r*(1.1-t**5)
  return (x+w*cos(4*t+phi),y+w*sin(4*t+phi),z+w)
 grid('Jirón',strip,3,32,hem if j in (4,8) else under,th=.148,b=coat,wave=waft)
# Dos cintas al viento, deshiladas, desde el nudo del cuello.
for j in range(2):
 def ribbon(u,t):
  a=(u-.5)*(1.13-t**4)*(6-j)
  return (-9-59*t+7*sin(t*5),12+48*t+4*sin(9*t)+a*cos(t*7),150-20*t-j*10+9*sin(t*6.4)+a*sin(t*7))
 grid('Cinta del cuello',ribbon,6,54,hem if j else cloth,th=.18,wave=lambda i,p:V((0,6,8))*sat((-p[0]-12)/48)**2)
collection('04   /   Extremidades')
def jointweight(a,b,t):
 return {a:1-t,b:t}
for s,suf in [(1,'_l'),(-1,'_r')]:
 thigh,shin,foot,upper,lower,hand=[n+suf for n in ['thigh','calf','foot','upperarm','lowerarm','hand']]
 bone=thigh
 x=joint(thigh);y=joint(shin);z=joint(foot)
 def sleeve(name,x,y,rad,mat,k,weight):
  d=y-x;e=d.normalized();a=e.orthogonal().normalized();c=e.cross(a)
  def pt(u,t):
   h=tau*u
   f=.53*sin(8*h+3*t)+.29*sin(13*h+2*cos(t*11))+.52*sin(t*43+cos(3*h)*2)+.31*sin(t*68+h*3)
   return x+d*t+(a*cos(h)+c*sin(h))*(interp(rad,t)+k*f)
  grid(name,pt,44,38,mat,(.82,.81),cap=True,b=weight)
 sleeve('Calzas',x+V((0,0,5)),y-V((0,0,4)),[8.4,10,9,8.1,7.6,6],under,.52,lambda i,p:jointweight(thigh,shin,.67*sm((57-p.z)/10)))
 bone=shin
 sleeve('Bota',y+V((0,0,5)),z,[6.4,8.32,8.68,7.36,6.1,5.6],hide,.29,lambda i,p:jointweight(shin,foot,.55*sm((14-p.z)/7)))
 for t in [.2,.32,.76,.84]:
  q=y.lerp(z,t)
  tube('Correa',[q,q.lerp(z,.055)],[9.2-3*t,9.37-3*t],glove,24)
 def greave(u,t):
  a=(u-.5)*2.4
  return (s*(12+2*t)+(8.7-2*t)*sin(a),-2.68+2.4*t-(9.75-1.8*t)*cos(a)-1.2*exp(-18*a*a),45-28*t-3*abs(sin(a)))
 grid('Greba',greave,20,10,steel,th=.48)
 path('Nervio',lambda t:greave(.5,t),[.6,.28,.08],edge,17)
 orb('Rodillera',y+V((0,-5,1)),(7,5,8),dark,14,smooth=False)
 for j in range(2):
  path('Escama',lambda u:y+V((6*(2*u-1),-10+3*(2*u-1)**2,1+4*j-3*sin(pi*u))),.43,edge,17)
 bone=foot
 def shoe(u,t):
  a=u*tau;h=cos(a);heel=sm((t-.46)/.54)
  return (14*s+(7+.84*h-t*t)*sin(a)+s*max(h,0)*1.9,-5+4*heel-(14.5+1.6*h-9.3*heel)*h,1+14*t-(5*max(h,0))*sin(t*pi*.84))
 grid('Botín',shoe,38,16,glove,cap=True)
 rings('Suela',[(14.6*s,-6.2,.36,7,14.7),(14.6*s,-6.2,1.13,7.6,15.5),(14.6*s,-6.2,3,7.6,15.3),(14.6*s,-6.2,3.6,7,14.7)],under,steps=5)
 for j in range(3):
  def instep(u,t):
   a=(u-.5)*2.75
   return (14*s+6.7*sin(a)+1.1,-4-4*j-2.2*t+2*sin(a)**2,3.5+(7.99-j*1.79)*cos(a))
  grid('Empeine',instep,25,4,hide,th=.41)
  path('Costura',lambda u:instep(u,.08),.124,edge,21)
 orb('Puntera',(14.6*s,-14.1,4.1),(7.16,7.46,3.33),steel,20)
 for j in range(2):
  pt=y.lerp(z,.24+.24*j)
  grid('Cincha',lambda u,t:pt+V(((9.25-j*.9)*sin(tau*u),-(9.52-j*.78)*cos(tau*u),2.4*sin(tau*u)+2*t)),40,3,glove,th=.37)
  orb('Traba',pt+V((s*(8.18-.79*j),-4.25,2*s+1)),(1.3,1.55,1.43),edge,8)
 bone=upper
 p=joint(upper);q=joint(lower);h=joint(hand)
 sleeve('Manga',p.lerp(q,-.18),p.lerp(q,1.13),[6.7,8.7,7.3,8,7.3,5.8],cloth,1.03,lambda i,x:jointweight(upper,lower,.56*sm((126-x.z)/9)))
 # Placas solapadas con pico de cuervo.
 for j in range(3 if s>0 else 2):
  def pad(u,t):
   a=(u-.5)*3.89
   d=7+10*t+.5*sin(3*a)
   return V((s*(16+j*3.07+d*cos(a)),-1+(d+.72)*sin(a),152-j*5.5-t*t*(10+3*cos(a*4))+1.5*cos(a)))
  grid('Hombrera',pad,37,12,steel if j==0 else dark,th=.74)
  path('Filo laminado',lambda u:pad(u,1),.45,edge,42)
  for a in [.23,.77]:orb('Clavo',pad(a,.89),.66,tin,8)
 for j in range(5 if s>0 else 3):
  base=V((s*(21+j),-10+j*4,144-j*.8))
  tip=base+V((s*(12+j),13+j*3,5+j*2))
  tube('Pluma de hierro',[base,base.lerp(tip,.48)+V((s*3,0,2)),tip],[1.8,3.45,.04],dark,6,8,.32,(0,1,0),smooth=False)
 bone=lower
 sleeve('Guantelete',p.lerp(q,1),h,[6.4,7.3,6.14,4.73,4.2],glove,.19,lambda i,x:jointweight(lower,hand,.47*sm((108-x.z)/5)))
 for j in range(4):
  t=.11+j*.16
  tube('Láminas', [q.lerp(h,t),q.lerp(h,t+.155),q.lerp(h,t+.18)],[8.72-j*.75,8.33-j*.75,7.94-j*.75],steel if j%2==0 else dark,16)
  tube('Ribete',[q.lerp(h,t),q.lerp(h,t+.014)],8.79-j*.75,edge,16)
 for t in [.81,.94]:tube('Muñequera',[q.lerp(h,t),q.lerp(h,t+.06)],5,hide,20)
 bone=hand
 mid=joint('middle_01'+suf)
 tube('Palma',[h,h.lerp(mid,.54),mid],[3.7,5.12,4.85],glove,16,8,.63,(0,1,0))
 for i,digit in enumerate(['index','middle','ring','pinky','thumb']):
  names=[digit+'_%02d'%k+suf for k in range(1,4)]
  v=list(map(joint,names));v.append(v[2]+(v[2]-v[1]).normalized()*2.23)
  if s==1:
   origin=h.lerp(mid,.73)+V((-2.6,-2.3,-1.6))
   def pal(x,y,z):return origin+V((x+.22*z,y+.19*z,z-.22*x))
   height=3.53-2.3*i
   v=[pal(3.2,-2.3,height),pal(.1,-3.42,height),pal(-2.65,-2,height),pal(-3,1,height)] if i!=4 else [pal(-1,4.7,3),pal(-3.06,2.9,3.4),pal(-3.8,.2,3.95),pal(-3.1,-2,3.61)]
  else:
   v[2]+=V((.81,1,.32));v[3]+=V((1.88,2.65,1.15))
  tube('Metacarpo',[h,v[0]],[3.4,1.59],glove,10,b=hand)
  for k,b in enumerate(names):
   bone=b;r=(1.36-.11*k)*(.84 if i==3 else 1.08 if i==4 else 1)
   orb('Nudillo',v[k],r,glove,10)
   if i<4 and k==0:orb('Acero',v[k]+V((.75*s,-.62,.11)),1,steel,8,smooth=False)
   tube('Falange',[v[k],v[k+1]],[r,r*.88],glove,10)
   if k==2:orb('Yema',v[k+1],r*.88,glove,10)
   if k==0:tube('Sortija',[v[k].lerp(v[k+1],.23),v[k].lerp(v[k+1],.48)],r+.068,gem if i in [0,1] else edge,12)
 for j in [-1,0,1]:
  bone=lower
  tube('Incrustación',[q.lerp(h,t)+V((s*(7.7-3*t),j*1.17,1.2)) for t in (.21,.33,.56,.72,.88)],[.08,.32,.14],fire if j==0 else edge,6,12)
collection('04b  /   Correaje')
bone='pelvis'
for s in (-1,1):
 for j in range(2):
  def lap(u,t):
   a=-.47+j*.17+t*.54
   x=s*(5+12*t+7*u+2*sin(5*t))
   return V((x,-16.5+7*t*t+2*sin(u*4)-j*1.35,93-t*(34-8*j-11*u)+.63*sin(17*t)))
  grid('Aleta',lap,10,32,under if j else hem,th=.36,b=coat)
  path('Pespunte',lambda t:lap(.02,t),.14,edge,27,b=coat)
 for t in (.21,.37):
  p=joint('thigh'+('_l' if s>0 else '_r')).lerp(joint('calf'+('_l' if s>0 else '_r')),t)
  tube('Talabarte',[p,p+V((0,0,-2.75))],10.55,hide,24,b='thigh'+('_l' if s>0 else '_r'))
for j in range(3):
 def hanging(u,t):
  x=-9+j*4.1+u*4-4*t*t+j*3*t
  return (x,-16.75+sin(u*4+t*6)+1.45*sin(4*t),93-t*(44-9*j+7*sin(u*3)))
 grid('Faja',hanging,6,23,silk if j==0 else hem,th=.21,b=coat,wave=waft)
# Vaina dorsal y guía de flechas.
collection('04c  /   Carcaj')
bone='spine_04'
P=V((14,48,92));Q=V((-23,24,151));E=(Q-P).normalized();X=E.cross(V((0,1,0))).normalized();Y=E.cross(X).normalized()
tube('Cuero del carcaj',[P,P.lerp(Q,.68),Q],[5.45,6.26,7.24],hide,32,20)
for t in [.03,.14,.55,.78,.93,.99]:
 p=P.lerp(Q,t);r=5.44+t*1.86
 if t in (.14,.78):tube('Anclaje',[p,p+V((0,-18,0))],2.4,hide,10,flat=.6)
 tube('Abrazadera',[p-E*1.46,p+E*1.46],r+.39,glove,32)
 tube('Canto',[p-E*.39,p+E*.39],r+.52,edge,32)
for sign in (-1,1):
 def inlay(t):
  a=sign*(.05+.49*sin(pi*t)**2)
  u=.16+.368*t
  return P.lerp(Q,u)+(X*sin(a)-Y*cos(a))*(5.52+1.26*u)
 path('Taracea',inlay,.18,edge,29)
path('Aguja',lambda t:P.lerp(Q,.23+.22*t)-Y*5.92,[.05,.81,.05],gem,15)
for j in range(7):
 a=j*2.4;v=X*cos(a)+Y*sin(a);m=Q+v*(4.5 if j<5 else 2.15)
 z=(E+v*.119).normalized();end=m+z*(18+(j*7)%11)
 tube('Astil',[m-E*3,end],.44,steel,9)
 tube('Culatín',[end-z*1.44,end],.55,tin,9)
 for k in range(3):
  d=X*sin(a+k*tau/3)+Y*cos(a+k*tau/3)
  def vane(u,t):return end-z*(2.1+u*10+t*1.8)+d*t*(2.3-.9*u)
  grid('Pluma de flecha',vane,7,2,hem if k else edge,th=.106)
  tube('Seda de amarre',[end-z*12,end-z*12.9],.57,gem,7)
bone='pelvis'
def band(p,r,b,mat):
 rings('Cartuchera',[(p[0],p[1],p[2]+h,r[0]*f,r[1]*f) for h,f in [(-5,.78),(-4,1),(3,1),(5,.86)]],mat,nn=12,steps=9,b=b)
for i in range(2):
 x=-11-5.6*i;y=-13.1+3.3*i;z=91+i
 band((x,y,z),(4.09,3.51),bone,hide)
 rings('Solapa',[(x,y-1.5,z+q,w,2.8) for q,w in [(-1,1.4),(1,3.77),(4,3.75),(5,3.45)]],glove,nn=12,steps=7)
 orb('Cierre',(x,y-4.18,z+1),.57,tin,9)
collection('05   /   Arco de espina')
bone='hand_l'
grip=joint(bone).lerp(joint('middle_01_l'),.73)+V((-2.6,-2.3,-1.6))
def bow(x,y,z):
 return grip+V((x+.22*z,y+.19*z,z-.22*x))
tube('Empuñadura',[bow(0,0,-14),bow(0,0,14)],2.15,hide,18)
for j in range(13):
 tube('Vuelta',[bow(0,0,j*1.6-10.4),bow(0,0,j*1.6-9.2)],2.27,glove,12)
ends=[]
for s in [-1,1]:
 def limb(t):
  return bow(0,interp([0,-4,-8,-6,-2,9,21,24,21,14],t),s*(10+74*t))
 ends.append(limb(1))
 path('Pala recurvada',limb,[2.6,4.6,3.7,2.2,1.86,1.41,.1],dark,49,flat=.66,ref=(0,1,0),smooth=False)
 for i in [-1,1]:
  path('Alma',lambda t:limb(t)+V((i*(1-t)*2.22,-1.05,0)),[.38,.73,.32,.12,.05],fire,43)
 for j in range(5):
  t=.036+j*.111;p=limb(t)
  q=limb(t+.18)+V((2,-10+1.3*j,4*s))
  tube('Barba de obsidiana',[p,limb(t+.093)+V((2,-5,0)),q],[2.8-j*.31,2.79-j*.32,.04],steel,6,11,.46,(0,1,0),smooth=False)
  tube('Fisura',[p+V((2,0,0)),p.lerp(q,.4)+V((3,-2,0)),q],[.08,.49,.03],gem,6,9)
 for j in [0,1]:
  tube('Virola',[bow(0,-j,s*(10+j*3)),bow(0,-j,s*(11+j*3))],3.35,edge,12)
 orb('Engarce',limb(.22)+V((2.6,-3,0)),(2,2,4),gem,6,smooth=False)
tube('Cuerda',ends,.118,fire,5)
for s in [-1,1]:
 for j in range(3):
  path('Energía',lambda t:bow(2*sin(12*t+2*j)+j*.58, -8+6*cos(t*5+1.5*j)+t*16,s*(12+t*47)),[.012,.079,.13,.032],fire,33)
collection('06   /   Cuchillo')
bone='pelvis'
tube('Vaina',[(-17,1,96),(-23,-1,80),(-24,-4,64)],[3.33,2.72,.85],glove,8,9,.56,(0,1,0))
tube('Puño',[(-17,1,96),(-13,4,114)],1.78,hide,12)
tube('Guarda',[(-18,-6,96),(-17,1,96),(-17,9,96)],[.54,1.7,.45],steel,8,9)
for i in range(6):
 p=V((-17,1,96)).lerp(V((-13,4,114)),i*.164)
 tube('Hilo',[p,p+V((.2,.15,.82))],1.9,edge,10)
S.frame_start=1;S.frame_end=96;S.frame_set(1)
collection('07   /   Estudio')
S.world=bpy.data.worlds.new('Crepúsculo');S.world.use_nodes=True
S.world.node_tree.nodes.get('Background').inputs[0].default_value=(.09,.09,.15,1)
S.world.node_tree.nodes.get('Background').inputs[1].default_value=.46
def aim(o,to):o.rotation_euler=(V(to)-o.location).to_track_quat('-Z','Y').to_euler()
def light(n,p,h,power,size,target=(0,0,1.13),kind='AREA'):
 d=bpy.data.lights.new(n,kind);o=bpy.data.objects.new(n,d);col.objects.link(o);o.location=p
 d.energy=power;d.color=h
 if kind=='AREA':d.shape='DISK';d.size=size;aim(o,target)
 else:d.shadow_soft_size=size
 return o
light('Luna',(-2.6,-3,3.66),(.94,.9,1),264,2.23)
light('Velo',(2.4,-1.25,1.75),(.69,.51,1),105,1.85)
light('Recorte',(-1.6,1.8,2.8),(.56,.32,1),308,1.44)
light('Cenital',(1.2,1.82,3.1),(.65,.83,1),185,1.3)
light('Rebote',(-1.2,-1.6,.26),(.58,.53,.88),40,1.35)
light('Arco',grip*.01+V((0,-.15,.14)),(.37,.04,1),12,.17,kind='POINT')
light('Mano',(-.52,-.32,1.1),(.45,.055,1),7,.14,kind='POINT')
floor=material('Basalto','323145',-1,.75)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,.001))
bpy.context.object.data.materials.append(floor)
cam=bpy.data.objects.new('Retrato',bpy.data.cameras.new('Retrato'));col.objects.link(cam)
S.camera=cam;cam.data.type='ORTHO'
def view(n):
 a,sz,z,x,el={'Portada':(-21,2.38,1.012,-.02,.49),'Perfil':(-90,2.31,1,0,.28),'Espalda':(164,2.42,1,.01,.47),'Frente':(0,2.33,1,.058,.34),'Rostro':(-19,1.06,1.505,.004,.16)}[n]
 a*=pi/180
 target=V((x,.055,z));cam.location=target+V((6*sin(a),-6*cos(a),el))
 aim(cam,target);cam.data.ortho_scale=sz
S.render.engine='CYCLES'
# Resplandor óptico muy localizado.
nodes=bpy.data.node_groups.new('Halo','CompositorNodeTree')
S.compositing_node_group=nodes
nodes.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
rl=nodes.nodes.new('CompositorNodeRLayers')
gl=nodes.nodes.new('CompositorNodeGlare');gl.inputs['Type'].default_value='Fog Glow';gl.inputs['Quality'].default_value='High'
gl.inputs['Threshold'].default_value=1.8
gl.inputs['Strength'].default_value=.49
out=nodes.nodes.new('NodeGroupOutput')
rl.location=(-430,0);gl.location=(-120,0);out.location=(240,0)
nodes.links.new(rl.outputs['Image'],gl.inputs['Image']);nodes.links.new(gl.outputs['Image'],out.inputs['Image']);S.cycles.use_denoising=True
try:
 pref=bpy.context.preferences.addons['cycles'].preferences
 pref.compute_device_type='OPTIX';pref.get_devices()
 for q in pref.devices:q.use=q.type=='OPTIX'
 if any(q.use for q in pref.devices):S.cycles.device='GPU'
except Exception as e:print(e)
S.cycles.samples=int(arg[2]);S.cycles.max_bounces=4
S.render.resolution_percentage=100;S.render.resolution_y=int(arg[1]);S.render.resolution_x=int(int(arg[1])*.88)
S.render.image_settings.file_format='PNG'
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast'
view('Portada')
A.hide_set(True)
bpy.ops.object.select_all(action='DESELECT')
for area in bpy.context.screen.areas:
 if area.type=='VIEW_3D':
  area.spaces.active.region_3d.view_perspective='CAMERA'
  area.spaces.active.overlay.show_overlays=False
  area.spaces.active.shading.color_type='MATERIAL'
bpy.ops.file.pack_all()
bpy.context.preferences.filepaths.save_version=0
S.render.filepath='//Archer.png'
print('ARCHER',len(S.objects),'PARTES',len(A.data.bones),'HUESOS',sum(len(o.data.polygons) for o in S.objects if o.type=='MESH'),'CARAS',flush=True)
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Archer.blend'),compress=True)
for n in arg[3:]:
 view(n);S.render.filepath=str(D/(n+'.png'))
 bpy.ops.render.render(write_still=True)
