"""Modelo maestro de fauna. Blender 5.3, unidades en cm."""
from pathlib import Path
import math,sys,os,json
import bpy as b
from mathutils import Vector as V
from math import sin,cos,pi,tau
root,D=map(Path,sys.argv[sys.argv.index('--')+1:][:2])
D.mkdir(parents=True,exist_ok=True)
if any(D.iterdir()) and '--reemplazar' not in sys.argv:raise FileExistsError('Directorio ocupado. Utiliza uno nuevo o autoriza --reemplazar.')
src=(root/'Arte/V0/sheet.py').read_text(encoding='utf-8-sig')
import numpy as np
exec(src[src.index('b.ops.wm.read_factory'):src.index('for k,p in maps.items():p')])
# 0 óxido, 1 metal, 2 placa, 3 paño, 4 roca, 5 veta, 6 cuero, 7 núcleo.
palette=['9F583D','CC995A','41495B','953849','394357','7237CC','171729','C58BFF','E8CF99','835468','FFC438','FF4814','48FFF5','9ECADB','333057','E9F7FF']
for i,h in enumerate(palette):
 l=slice(i//4*n,i//4*n+n);d=slice(i%4*n,i%4*n+n)
 col=np.array(list(bytes.fromhex(h)))/255
 k=i%8;pat=patterns[k]*.58+.07*f
 maps['Color'][l,d,:3]=np.clip((1+pat[:,:,None])*col,0,1)
 maps['ORM'][l,d,1]=np.clip(([.57,.42,.27,.46,.5,.25,.36,.27,.52,.32,.32,.28,.29,.21,.32,.23][i])-.2*pat,.12,1)
 maps['ORM'][l,d,2]=[.5,.7,.64,0,.2,.1,.21,.1,0,.24,.04,.14,.24,.36,.32,.18][i]
 maps['Luz'][l,d,:3]=col*(.95 if i in (7,10,11,12) else .42*vein[:,:,None] if i in (5,13) else 0.)
 if i>=8:maps['Normal'][l,d]=maps['Normal'][l.start-1024:l.stop-1024,d]
# Pigmentación orgánica. Las celdas 3 y 9 corresponden a membrana y piel.
for idx in (3,9,4,14,8):
 l=slice(idx//4*n,idx//4*n+n);d=slice(idx%4*n,idx%4*n+n)
 cells=noise(27,21)+.26*g+.42*warp
 furrow=np.exp(-9*abs(cells))
 ridges=np.sin(76*y+warp*3+f+g*.2)
 specks=np.clip((noise(67,70)+.22*g-1.1)*2,0,1)
 height=.16*f+.048*z+.17*rock-.46*furrow+.2*ridges
 base=np.array({3:[.83,.17,.044],9:[.37,.205,.236],4:[.26,.27,.34],14:[.16,.13,.23],8:[.81,.66,.44]}[idx])
 tone=1+.26*f+.12*warp+.09*g-.39*furrow-.42*specks+.1*ridges
 maps['Color'][l,d,:3]=np.clip(tone[:,:,None]*base,0,1)
 maps['ORM'][l,d,:3]=np.stack([np.ones_like(f),np.clip(.38+.093*f+.09*furrow,.21,.65),np.zeros_like(f)],2)
 gy,gx=np.gradient(height)
 norm=np.stack([-gx,-gy,np.ones_like(gx)],2)
 maps['Normal'][l,d,:3]=norm/np.linalg.norm(norm,axis=2,keepdims=True)*.5+.5
 if idx==3:maps['Luz'][l,d,:3]=np.clip((.43+.42*f-.41*furrow)[:,:,None]*np.array([.85,.093,.007]),0,1)
exec(src[src.index("mat=b.data.materials.new('M_Muestrario')"):src.index('def shade')].replace('T_V0_', 'T_Fauna_').replace('M_Muestrario','M_Fauna').replace('1.6','2.8'))
verts=[];faces=[];uv=[];group=[];smooth=[];creatures=[]
def ring(path,rr,k,N=10,flat=1,axis=None,soft=True,tw=0):
 if soft:N=round(N*1.4)
 P=list(map(V,path));start=len(verts);L=len(P);last=None
 for j,(p,r) in enumerate(zip(P,rr)):
  tangent=(P[min(j+1,L-1)]-P[max(j-1,0)]).normalized()
  side=V(axis) if axis else (last if last is not None else tangent.orthogonal())
  X=(side-tangent*side.dot(tangent)).normalized();Y=tangent.cross(X);last=X
  for i in range(N):
   a=i*tau/N+j*tw
   verts.append(p+X*(r*cos(a))+Y*(flat*r*sin(a)));group.append(bone)
 def face(ids,st):
  faces.append(ids);smooth.append(soft and len(ids)==4)
  uv.extend([((k%4+.04+.92*u)/4,(k//4+.04+.92*v)/4) for u,v in st])
 for j in range(L-1):
  for i in range(N):
   a=start+j*N+i;q=start+j*N+(i+1)%N
   face([a,q,q+N,a+N],[(i/N,j/(L-1)),((i+1)/N,j/(L-1)),((i+1)/N,(j+1)/(L-1)),(i/N,(j+1)/(L-1))])
 for offset,order in [(start,list(range(N))[::-1]),(start+N*(L-1),range(N))]:
  face([offset+i for i in order],[(.5+.46*cos(i*tau/N),.5+.46*sin(i*tau/N)) for i in order])
def oval(p,r,k,N=16,L=10,skew=0):
 a=np.linspace(-1.51,1.51,round(L*1.3))
 ring([(p[0],p[1]+skew*sin(z),p[2]+r[2]*sin(z)) for z in a],[r[0]*cos(z) for z in a],k,N,r[1]/r[0],(1,0,0))
def pipe(A,B,r,k,N=10):
 A=V(A);B=V(B)
 ring([A,A.lerp(B,.1),A.lerp(B,.9),B],[.87*r,r,r,.87*r],k,N)
def spike(A,B,r,k,N=6):
 A=V(A);B=V(B)
 ring([A,A.lerp(B,.17),A.lerp(B,.74),B],[r*.77,r,r*.68,.12],k,N,soft=False,tw=.048)
def finish(name,x):
 global verts,faces,uv,group,smooth
 mesh=b.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
 mesh.uv_layers.new().data.foreach_set('uv',[a for p in uv for a in p]);mesh.polygons.foreach_set('use_smooth',smooth);mesh.materials.append(mat)
 ob=b.data.objects.new(name,mesh);s.collection.objects.link(ob)
 for g in sorted(set(group)):ob.vertex_groups.new(name=g).add([i for i,v in enumerate(group) if v==g],1,'REPLACE')
 ob.location.x=x;creatures.append(ob)
 print(name,len(mesh.loop_triangles),min(p[2] for p in verts),max(p[2] for p in verts),flush=True)
 verts=[];faces=[];uv=[];group=[];smooth=[]
# Cazador de placas superpuestas, seis extremidades y boca en herradura
bone='Torax'
oval((0,3,77),(40,61,30),6,24,16)
for j in range(5):
 y=5+13*j;u=1-.106*j
 oval((0,y,88-j*2),(46*u,21,25*u),[14,4][j%2],20,10,5)
 for side in [-1,1]:
  spike((side*26*u,y,96),(side*(48*u+2),y+24,106-j*3),8*u,8)
  spike((side*12*u,y,102-j*2),(side*19*u,y+22,130-j*4),7,5)
for side in [-1,1]:
 for j in [-1,0,1]:
  a=(side*31,9-j*33,77);h=(side*(95-16*abs(j)),10-68*j,100-7*abs(j));q=(side*(98-20*abs(j)),9-79*j,1)
  bone='Muslo%d_%d'%(side,j)
  ring([a,V(a).lerp(V(h),.18),V(a).lerp(V(h),.69),h],[12,16,11,9],2,12)
  oval(h,(12,13,13),4,12,8)
  spike(h,(h[0]+side*14,h[1]+7,h[2]+22),7,8)
  bone='Tibia%d_%d'%(side,j)
  mid=V(h).lerp(V(q),.49)+V((side*6,0,0))
  ring([h,V(h).lerp(mid,.34),mid,V(q).lerp(mid,.37),q],[8,11,7,4,.65],14,12)
  pipe(V(h).lerp(mid,.16),V(h).lerp(mid,.24),11.25,9)
  spike(mid,V(q)+V((side*4,0,12)),6,8)
bone='Testa'
oval((0,-42,84),(42,33,34),4,24,14,4)
oval((0,-68,78),(35,14,25),6,24,12)
for side in [-1,1]:
 ring([(side*4,-73,102),(side*22,-71,106),(side*34,-58,107),(side*43,-21,120)],[4,11,13,1],9,12,.86)
 for j in range(3):
  p=(side*(13+j*9),-75+j*3,99+j*1.8)
  oval(p,(7-j,4,5-j),6,12,7);oval((p[0],p[1]-2.8,p[2]),(5-j,3,3.6-j*.6),10,12,7)
 for j in range(5):
  x=side*(4+6*j)
  spike((x,-80+j,92),(x*.89,-83+j,79+j),3.7,8,8)
bone='Mandibula'
ring([(0,-80,59),(0,-77,63),(0,-70,65),(0,-53,63),(0,-38,66)],[19,27,34,32,23],9,18,.33,(1,0,0))
for side in (-1,1):
 ring([(side*29,-47,69),(side*41,-65,65),(side*43,-89,61),(side*31,-105,72),(side*16,-105,93)],[11,12,9,6,.22],8,12)
 for j in range(4):spike((side*(4+7*j),-80+j,64),(side*(5+6*j),-86+j,74+j),3,8)
finish('Acechador',-282)
# Fundidor: branquias térmicas, mandíbula bífida y caparazón de muda.
bone='Caldera'
def tendon(path,r,c,N=8,flat=1,axis=None):
 # Catmull-Rom, radios continuos
 P=[V((*a,h)) for a,h in zip(path,r)]
 q=[P[0]]+P+[P[-1]];samples=[]
 for j in range(len(P)-1):
  a,b0,c0,d=q[j:j+4]
  for t in [0,.5]:
   samples.append(.5*(2*b0+(-a+c0)*t+(2*a-5*b0+4*c0-d)*t*t+(-a+3*b0-3*c0+d)*t**3))
 samples.append(P[-1])
 ring([p.xyz for p in samples],[max(.15,p.w) for p in samples],c,N,flat,axis)
def shell(A,B,C,r,c,axis=(1,0,0),flat=.4,N=9):
 a,b0,d=map(V,(A,B,C))
 tendon([a,a.lerp(b0,.62),b0,b0.lerp(d,.58),d],[.3*r,r,.92*r,.55*r,.28],c,N,flat,axis)
# Cuerpo continuo, centro de gravedad desplazado hacia el pecho
tendon([(0,-40,53),(0,-27,61),(0,-1,67),(1,21,72),(2,42,70),(0,57,60),(0,63,53)],[8,30,42,43,34,17,2],9,20,.9,(1,0,0))
for side in [-1,1]:
 for j in [-1,1]:
  bone='Piston%d_%d'%(side,j)
  front=j<0
  def point(x,y,z):return (side*x,j*y,z)
  a=point(25,16,64);k=point(60 if front else 52,24,69 if front else 61)
  h=point(64 if front else 57,43,34)
  foot=point(53 if front else 46,53,9)
  tendon([a,point(43,19,70),k,h,foot,point(abs(foot[0])-6,60,6)],[12,18,14,10,8,2],9,8,.85)
  shell(point(25,13,75),point(48,21,87 if front else 79),point(75,24,63),18 if front else 15,4,(0,1,0),.56)
  shell(point(49,25,73),point(68,35,54),point(57,55,12),13,14,(0,1,0),.76)
  tendon([point(61,29,68),point(71,38,55),point(68,47,36),point(57,54,14)],[2,3,1.6,.2],8,5)
  for g0 in range(3):
   u=41-7*g0;v=abs(foot[0])
   shell(point(v+7,37+g0*5,u+9),point(v+12-g0*3,44+g0*4,u),point(v+13-g0*3,54+g0*4,u-13),8-g0,4,(1,0,0),.61,7)
  for i in [-1,1]:
   x=abs(foot[0])+i*5
   tendon([foot,point(x,55,10),point(x+i*2,63,5),point(x-4+i*3,69,1)],[4,5,3.6,.22],8,6)
  tendon([point(36,30,68),point(50,35,65),point(57,44,37)],[1.2,2,.18],3,5)
 bone='Caldera'
 for j in range(4):
  y=16+j*9
  shell((side*6,y,98-j*4),(side*25,y+9,96-j*7),(side*(42-j*4),y+21,70-j*7),13,4,(0,1,0),.64)
 # Costillas superpuestas con hendiduras para las branquias
 for j in range(5):
  y=-22+j*15;z=90+13*sin(j*.8)-j*1.3
  w=43-1.3*(j-2)**2
  shell((side*3,y-7,z-5),(side*26,y,z-1),(side*(w+3),y+15,49+j),14-j*.6,4 if j%2 else 14,(0,1,0),.51)
  tendon([(side*9,y-11,z-2),(side*28,y-10,z),(side*w,y-3,76),(side*(w+2),y+9,59)],[.7,1.6,1.25,.12],0,5)
  tendon([(side*15,y-9,z-6),(side*33,y-9,z-9),(side*(w-1),y-7,72)],[.3,2,.3],11,5)
 for j in range(3):
  y=3+14*j
  shell((side*7,y,82),(side*(12+j),y+7,105-j*3),(side*(17+6*j),y+28,124+side*6-j*6),8,5,(1,0,0),.73,7)
# Bolsa gular luminosa, pliegues y costillas curvas en lugar de una rejilla
bone='Fuelle'
tendon([(0,-24,79),(0,-34,66),(0,-38,50),(0,-34,34),(0,-27,25)],[11,24,26,18,3],3,16,.82,(1,0,0))
for side in [-1,1]:
 for j in range(4):
  z=66-j*9;w=23-abs(j-1)*2
  tendon([(side*w,-33,z+7),(side*(w-5),-49,z+3),(side*10,-55,z-2),(side*(1+j%2*3),-57+j,z-6)],[1,4,3,.16],11,7)
  tendon([(side*(w+4),-29,z+9),(side*(w-2),-49,z+6),(side*11,-57,z),(side*4,-58+j,z-5)],[3,5,2.8,.2],9,7)
 shell((side*27,-16,65),(side*28,-45,37),(side*5,-58,21),9,14,(0,0,1),.75)
bone='Visor'
tendon([(0,2,83),(0,-19,89),(0,-40,86),(0,-55,79),(0,-61,73)],[22,31,28,17,2],6,13,.59,(1,0,0))
for side in (-1,1):
 tendon([(side*5,-60,83),(side*16,-56,84),(side*25,-50,87),(side*30,-38,85)],[4,7,6,2],6,9)
 tendon([(side*4,-63,86),(side*17,-58,90),(side*29,-49,91),(side*33,-30,85)],[.5,2,2.1,.2],4,7)
 # Placas supraorbitales, ojos secundarios y mandíbulas queratinosas
 shell((side*2,-58,83),(side*19,-32,102),(side*36,18,115),15,4,(1,0,0),.51)
 shell((side*9,-56,78),(side*29,-37,89),(side*54,-8,99),9,14,(0,0,1),.62)
 for j in range(3):
  oval((side*(11+6*j),-60+j*3,82+j*2),(4.6-j*.95,3.9-j*.7,3.6-.75*j),11,7,5)
 tendon([(side*19,-33,78),(side*31,-45,75),(side*32,-58,60),(side*24,-69,49),(side*12,-72,48)],[8,9,6,3,.16],8,10,.68)
 tendon([(side*29,-24,75),(side*36,-38,68),(side*37,-51,58),(side*42,-55,42)],[4,4,2,.13],3,6)
 for j in range(3):
  tendon([(side*(11+j*6),-48+j*3,93),(side*(16+j*7),-32+j*4,104-j*2),(side*(23+j*6),-11+j*6,110-j*3)],[.2,1.5,.17],0,5)
shell((0,-9,101),(0,-43,100),(0,-69,65),12,14,(1,0,0),.64,10)
finish('Fundidor',-75)
# Alas lanceoladas con nervaduras, péndulo y dos antenas plumosas
bone='Torax'
oval((0,1,118),(16,16,29),14,22,14)
for j in range(6):
 u=1-.118*j
 oval((0,4+2*j,103-9*j),(12*u,16*u,12*u),[13,14][j%2],16,9)
spike((0,14,64),(0,20,43),6,7)
for side in [-1,1]:
 bone='Ala%d'%side
 for i in range(9):
  t=i/8
  p=V((side*11,6,120-12*t));q=V((side*(56+24*sin(t*pi)-23*t),28+7*cos(tau*t),176-113*t+8*sin(t*5)))
  w=q-p;axis=V((-w.z*side,0,w.x*side)).normalized()
  ring([p,p+w*.34,p+w*.68,p+w*.90,q],[2,7.6,10.8,6,.18],(13,14,13,5,13,14,5,13,14)[i],8,.24,axis,False)
  ring([p,p+w*.52+V((0,-2.6,0)),q],[1.8,1.1,.16],12 if i in (0,4,8) else 15,6)
  for j in [.64,.82]:
   a=p+w*j+V((0,-2,0))
   spike(a,a+axis*5+w*.08,1.2,12,5)
 ring([(side*14,6,118),(side*27,8,95),(side*43,19,77),(side*36,24,44),(side*26,21,28)],[3,5,4,2,.12],13,9)
 bone='Torax'
 for j in (0,1):
  a=(side*10,0,118-j*14);q=(side*(29-j*5),-19,109-j*16)
  ring([a,q,(side*(34-j*7),-26,91-j*15),(side*(25-j*7),-29,82-j*14)],[2.9,3,1.5,.12],13,9)
bone='Testa'
oval((0,-9,142),(19,17,16),6,20,12)
for side in [-1,1]:
 oval((side*9,-21,143),(7.8,5,9),12,16,10)
 oval((side*10,-25,144),(2,2,6.5),6,12,7)
 for j in range(6):
  a=j*pi/5
  spike((side*5,-8,128),(side*(12+14*sin(a)),-8+18*cos(a),114+8*sin(a)),6,15,7)
 ring([(side*7,-9,152),(side*13,-8,167),(side*25,-5,176),(side*36,-6,179)],[2.2,2,1.5,.1],2,10)
 for j in range(7):
  a=V((side*(13+j*3),-8,166+1.7*j))
  spike(a,a+V((side*3,-1,10-j*.9)),1.45,12,5)
spike((0,-21,140),(0,-25,119),5,8)
for side in (-1,1):
 for j in range(7):
  t=j/6
  oval((side*(17+21*t),8+8*t,121+19*t),(2.8,3.1,4.2),13,10,7,1)
bone='Torax'
for i in range(5):
 oval((0,16,132-i*9),(12-i,4,6),[13,14][i%2],10,6)
 spike((0,20,135-i*9),(0,25,127-i*9),3,12)
finish('Polilla',119)
# Bastidores originales de las criaturas. Las piezas de articulación se solapan.
def esqueleto(ob,items):
 data=b.data.armatures.new('Rig_'+ob.name);A=b.data.objects.new(data.name,data);s.collection.objects.link(A)
 A.location=ob.location.copy()
 b.ops.object.select_all(action='DESELECT');A.select_set(True);b.context.view_layer.objects.active=A
 b.ops.object.mode_set(mode='EDIT')
 for name,P,Q,parent in [('Raiz',(0,0,0),(0,0,14),None)]+items:
  e=data.edit_bones.new(name);e.head=P;e.tail=Q
  if parent:e.parent=data.edit_bones[parent]
 b.ops.object.mode_set(mode='OBJECT')
 ob.parent=A;ob.location=(0,0,0);ob.modifiers.new('Piel','ARMATURE').object=A
 A.hide_set(True);return A
rigs=[]
parts=[('Torax',(0,35,77),(0,-34,84),'Raiz'),('Testa',(0,-34,84),(0,-69,94),'Torax'),('Mandibula',(0,-45,70),(0,-87,60),'Testa')]
for side in (-1,1):
 for j in (-1,0,1):
  a=(side*31,9-j*33,77);h=(side*(95-16*abs(j)),10-68*j,100-7*abs(j));q=(side*(98-20*abs(j)),9-79*j,1)
  g='Muslo%d_%d'%(side,j)
  parts.extend([(g,a,h,'Torax'),('Tibia%d_%d'%(side,j),h,q,g)])
rigs.append(esqueleto(creatures[0],parts))
parts=[('Caldera',(0,0,41),(0,0,82),'Raiz'),('Fuelle',(0,0,58),(0,-46,58),'Caldera'),('Visor',(0,0,90),(0,-30,98),'Caldera')]
for side in (-1,1):
 for j in (-1,1):parts.append(('Piston%d_%d'%(side,j),(side*30,j*20,54),(side*60,j*42,9),'Caldera'))
rigs.append(esqueleto(creatures[1],parts))
parts=[('Torax',(0,8,76),(0,0,123),'Raiz'),('Testa',(0,0,123),(0,-12,150),'Torax')]
for side in (-1,1):parts.append(('Ala%d'%side,(side*10,6,117),(side*72,18,143),'Torax'))
rigs.append(esqueleto(creatures[2],parts))
# Estudio de objetos a escala real, agrupados por efecto.
effects=[]
bone='Objeto'
def item(name,x,z):
 finish(name,x)
 ob=creatures.pop()
 ob.location.z=z;ob.hide_render=True;effects.append(ob)
oval((0,0,0),(10,10,10),11,10,6)
for j in range(7):
 a=j*tau/7
 p=V((8*cos(a),8*sin(a),0))
 ring([p+V((0,0,-8)),p*1.28,p+V((0,0,7))],[2.8,4,2.6],4,6,.61,soft=False)
item('Escoria',-44,18)
for j in range(6):
 a=tau*j/6
 spike((0,0,-6),(cos(a)*8,sin(a)*8,7),3,13,5)
spike((0,0,-12),(0,0,13),5,12)
item('Aguja',-8,18)
for j in range(5):
 a=tau*j/5+pi*.5
 spike((0,0,0),(cos(a)*8,0,sin(a)*8),2.3,7)
oval((0,0,0),(3,2,3),8,8,5)
item('Aturdimiento',26,18)
for j,k in enumerate([10,11,12]):
 if j==0:
  ring([(0,0,z) for z in (-4,-3,-1,1,4,6)],[1.7,3.3,3.7,2.9,1.1,.18],k,9)
  oval((2,-2,1),(.76,.4,1.3),15,7,5)
 if j==1:
  for side in (-1,1):spike((side*2,0,-3),(side*5,0,6),1.4,k)
  spike((0,0,-4),(1,0,3),2,1)
 if j==2:
  for side in (-1,1):spike((side*2,0,-3),(side*5,0,4),2,13)
  spike((0,0,-5),(-1,0,6),2.5,12)
 item(['Savia','Chispas','Polvo'][j],45+j*15,18)

# Referencia original de Filo
b.ops.import_scene.fbx(filepath=str(root/'Arte/Ronin/SKM_Filo_Cuerpo.fbx'))
ref=list(b.context.selected_objects);arm=next(o for o in ref if o.type=='ARMATURE')
filo=max((o for o in ref if o.type=='MESH'),key=lambda o:len(o.data.vertices))
arm.location.x=292
m=b.data.materials.new('Ronin');m.use_nodes=True
tex=m.node_tree.nodes.new('ShaderNodeTexImage');tex.image=b.data.images.load(str(root/'Arte/Ronin/T_Ronin_Color.png'))
m.node_tree.links.new(tex.outputs[0],m.node_tree.nodes.get('Principled BSDF').inputs[0])
filo.data.materials.clear();filo.data.materials.append(m)
print('Filo',filo.dimensions)
b.ops.mesh.primitive_plane_add(size=20000,location=(0,0,-.2))
m=b.data.materials.new('Fondo');m.use_nodes=True;m.node_tree.nodes.get('Principled BSDF').inputs[0].default_value=(.012,.016,.022,1)
b.context.object.data.materials.append(m)
for o in list(s.objects):
 if o.type=='LIGHT':
  o.location.x*=1.4;o.location.y*=1.45;o.data.energy*=1.48
try:
 pref=b.context.preferences.addons['cycles'].preferences
 pref.compute_device_type='OPTIX';pref.get_devices()
 for q in pref.devices:q.use=q.type=='OPTIX'
 if any(q.use for q in pref.devices):s.cycles.device='GPU'
except Exception:pass
cam.data.clip_end=9000;cam.data.ortho_scale=826;s.render.resolution_x=2210;s.render.resolution_y=810;s.cycles.samples=8;s.cycles.max_bounces=4
cam.location=(0,-1100,300);aim(cam,(0,0,90))
s.render.filepath='//Frente.png'
b.ops.file.pack_all();b.ops.wm.save_as_mainfile(filepath=str(D/'Fauna.blend'),compress=True)
render('Frente')
for ob in [creatures[0],creatures[2],filo]:ob.hide_render=True
cam.location=(430,-690,201);aim(cam,(-75,0,63));cam.data.ortho_scale=228;s.render.resolution_x=1200;s.render.resolution_y=920
render('Fundidor')
for ob in [creatures[0],creatures[2],filo]:ob.hide_render=False
cam.location=(0,-1100,300);aim(cam,(0,0,90));cam.data.ortho_scale=826;s.render.resolution_x=2210;s.render.resolution_y=810
s.render.image_settings.color_mode='BW';render('Valores');s.render.image_settings.color_mode='RGBA'
for name,angle in [('Perfil',-pi/2),('Espalda',pi)]:
 for ob in rigs+[arm]:ob.rotation_euler.z=angle
 render(name)

for ob in creatures+[filo]:ob.hide_render=True
for ob in effects:ob.hide_render=False
cam.location=(12,-350,88);aim(cam,(12,0,15));cam.data.ortho_scale=161
s.render.resolution_x=1300;s.render.resolution_y=480
render('Efectos')
