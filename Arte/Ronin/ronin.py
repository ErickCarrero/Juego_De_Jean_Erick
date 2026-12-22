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
  uv.extend([((m%8+.02+.96*u)/8,1-(m//8+.98-.96*v)/4) for u,v in coords])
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
# --- telas sueltas: siguen las cadenas que simula ABP_Filo
tela={}   # vertice: (avance 0..1, tipo) para los morphs
def cadena(nombres,remate,antes='spine_05'):
 """Peso suave segun el avance por la cadena de huesos."""
 ps=[pos(b) for b in nombres]+[V(remate)]
 acum=[0]
 for a,b in zip(ps,ps[1:]):acum.append(acum[-1]+(b-a).length)
 def w(p):
  mejor=(1e9,0)
  for i,(a,b) in enumerate(zip(ps,ps[1:])):
   f=(p-a).dot(b-a)/(b-a).length_squared
   f=max(0 if i else -.5,f) if i==len(nombres)-1 else max(0 if i else -.5,min(1,f))
   d=(p-a.lerp(b,f)).length
   if d<mejor[0]:mejor=(d,acum[i]+f*(acum[i+1]-acum[i]))
  s=mejor[1]
  for i,b in enumerate(nombres):
   r=4.5
   if s<acum[i]+r:
    return blend(antes if i==0 else nombres[i-1],b,(s-acum[i]+r)/(2*r))
  return nombres[-1]
 return w
def curva(ps,n):
 """Catmull-Rom con n puntos."""
 ps=list(map(V,ps));q=[2*ps[0]-ps[1]]+ps+[2*ps[-1]-ps[-2]];o=[]
 for k in range(n):
  t=k/(n-1)*(len(ps)-1);i=min(int(t),len(ps)-2);t-=i;a,b,c,d=q[i:i+4]
  o.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t*t*t))
 return o
def cinta(m,w,centro,ancho,fuera,col=9,pliegue=.5,ondas=2.5,tipo=None,punta=0):
 """Banda de tela con pliegues. ancho y fuera admiten funcion del avance."""
 n=len(centro);filas=[]
 for j,p in enumerate(centro):
  t=j/(n-1);tg=(centro[min(j+1,n-1)]-centro[max(j-1,0)]).normalized()
  nm=V(fuera(t,p) if callable(fuera) else fuera);nm=(nm-tg*nm.dot(tg)).normalized();lado=tg.cross(nm)
  a=ancho(t) if callable(ancho) else ancho
  filas.append([p+lado*a*(k/(col-1)-.5)+nm*(pliegue*sin(ondas*2*pi*k/(col-1)+t*3.2)-abs(k/(col-1)-.5)**2*a*.35)+tg*punta*(1-abs(2*k/(col-1)-1))*(j==n-1) for k in range(col)])
 filas.reverse()
 ini=len(verts)
 mesh(filas,m,w,False,False)
 if tipo:
  for j in range(n):
   for k in range(col):tela[ini+j*col+k]=(1-j/(n-1),tipo)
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
def pecho(x,z,sale=0):
 """Punto del frente del torso con holgura."""
 T=[(100,18,13),(110,16,12),(118,17,13),(126,20,14),(137,23,15),(144,23,13),(149,18,11),(153,11,9)]
 z=max(100,min(152.9,z))
 for (a,r,d),(b,q,e) in zip(T,T[1:]):
  if z<=b:break
 f=(z-a)/(b-a);r+=(q-r)*f;d+=(e-d)*f
 return V((x,-1-(d+sale)*max(.05,1-(x/(r+sale))**2)**.5,z))
for m,sale,ancho,corre in [(18,1.0,5.4,-2.6),(4,1.9,3.2,-.4),(1,2.6,5.6,2.5),(12,3.4,.9,5.3)]:
 for s in (1,-1):
  # El lado izquierdo cierra encima del derecho.
  capa=sale+(.35 if s>0 else 0)
  k=[(11.5+corre*.35,149),(9.6+corre*.7,143),(5.6+corre,134),(.6+corre,124.5),(-4.6+corre,113.5),(-6.6+corre,108)]
  eje=[V(((9.5+corre*.3)*s,5.5,152.5)),V(((11+corre*.3)*s,-1,152))]+[pecho(x*s,z,capa) for x,z in k]
  cinta(5 if m==12 else m,spine,curva(eje,26),ancho,lambda t,p:(p.x*.045,-1,.25+max(0,.9-t*3)),7,.12,1)
crest(-13,-13.2,133,3.3,'spine_04')
crest(0,13.4,133,4.6,'spine_04',1)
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
tope_haori=len(verts)
part='04 Obi'
trim(3,spine,106,0,-1,20,15.5,13)
for z in (101,105,109,112):
 trim(4 if z!=112 else 15,spine,z,0,-1,20.8,16.3,3.4,40)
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
 ini=len(verts)
 lathe(13,skirt,[(z,4-j*.29,1,3+s*(7-j*.72),-22+j*.67) for j,z in enumerate([59+s*4,65+s*4,73,80,89,97,104])],20,warp=tail)
 for i in range(ini,len(verts)):tela[i]=(max(0,min(1,(104-verts[i][2])/45)),'obi')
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
 mesh(rows,12,u,True,'top')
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
def cuello(p,a,j):
 # Cae sobre el pecho y sube en la nuca.
 return V((p.x+.5*sin(3*a+j),p.y,p.z-4.6*max(0,cos(a))**2+2.2*max(0,-cos(a))+.9*sin(2*a+j*1.3)))
for z,r,b in [(146.2,16.6,'spine_05'),(150.6,14.6,'spine_05'),(154.6,12.2,'neck_01')]:
 lathe(4,b,[(z-2.6,r-2.4,r-3),(z-1.7,r+.6,r-.4),(z+.2,r+1.7,r+.6),(z+2.6,r+1.2,r),(z+4.2,r-1.2,r-2.2)],40,pleat=.03,warp=cuello,caps=False)
oval(4,'spine_05',(-4.6,15.2,147.5),(4.4,3.4,4.4),20,10)
frente=['bufanda_frente_0%d'%i for i in range(1,5)]
fin=(13.4,-17.4,92)
cinta(16,cadena(frente,fin),curva([(5.5,-10.5,148),pos(frente[0])+V((0,-3.6,1)),pos(frente[1])+V((0,-3.4,0)),pos(frente[2])+V((0,-3.8,0)),pos(frente[3])+V((0,-4.6,0)),V(fin)+V((0,-4.6,0))],30),lambda t:7+3.5*t,(.35,-1,.1),11,.55,2.2,'frente',2.4)
atras=['bufanda_atras_0%d'%i for i in range(1,4)]
fin=(-33,41,122)
for corre,largo,ancho,cual in [((0,0,0),1,13,'larga'),((7,1.8,-3.5),.74,10,'corta')]:
 d=V(corre)
 eje=[V((-4.4,15.4,148.5)),pos(atras[0])+V((-1.6,6.4,0))+d*.15,pos(atras[1])+V((-1,2.4,.6))+d*.5,pos(atras[2])+d,V((-33,40,121))+d*1.2,V((-38,46.5,110))+d*1.4,V((-41,51,97))+d*1.5,V((-42.5,54,83))+d*1.5]
 eje=curva(eje,44);eje=eje[:int(len(eje)*largo)]
 cinta(16,cadena(atras,fin),eje,lambda t:4.5+(ancho-4.5)*min(1,t*2.2),(-.62,.72,.55),13,.85,2.4,cual,3)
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
oval(17,H,(0,2.2,167.5),(9.6,9.6,9.4),28,14)
pelo=['pelo_centro_01','pelo_centro_02']
wp=cadena(pelo,(.4,18.6,122),H)
for i in range(9):
 a=2*pi*i/9;r=1.9 if i else 0
 ox,oy=r*cos(a),r*sin(a)*.8;lar=1-.13*((i*5)%4)/3
 eje=curva([(ox*.7,10.5+oy*.5,167),(ox*.9,14.2+oy,163),(ox*1.5+.3,16+oy*1.3,153),(ox*1.7,17.4+oy*1.5,141),(ox*1.2+.4*sin(i),18.4+oy,130),(ox*.5+.5*cos(i*2),18.2+oy*.4,121)],18)
 eje=eje[:int(18*lar)+1]
 tube(17,wp,eje,[(1.15+.9*sin(pi*min(1,.18+.8*j/len(eje))))*(1-(j/len(eje))**5)+.05 for j in range(len(eje))],8)
tube(4,wp,[(0,13,164.4),(0,14.8,161.6)],[3.1,3.0],14,ref=(1,0,0))
for s,l in [(1,'izq'),(-1,'der')]:
 b=['pelo_%s_0%d'%(l,i) for i in (1,2)];wl=cadena(b,(9.7*s,13.8,128),H)
 for k in range(3):
  eje=curva([pos(b[0])+V((-1.2*s,-3+k*1.6,3)),pos(b[0]).lerp(pos(b[1]),.45)+V((.4*s,-3.4+k*1.7,0)),pos(b[1])+V((-.4*s,-4.2+k*1.9,1+k*3))],12)
  tube(17,wl,eje,[1.05*(1-(j/11)**2.5)+.05 for j in range(12)],6,ratio=1.5)
oval(4,H,(1.4,12.2,168.2),(2.6,1.9,2.1),14,8)
for l,fin in [('a',(12.6,25.6,143)),('b',(7.3,24.6,136))]:
 b=['cinta_%s_01'%l,'cinta_%s_02'%l]
 cinta(4,cadena(b,fin,H),curva([(1.4,12.6,168.4),pos(b[0]),pos(b[1]),V(fin)],20),lambda t:2.2+1.6*t,(.25,1,.35),5,.22,1,'nudo',1.2)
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
for j in range(24):
 a=pi*j/12
 tube(10 if j%3 else 11,H,[hat(V((r*sin(a),-r*cos(a),z)),a,0) for r,z in [(36,172.1),(34,173.1),(22,177.6),(6,184.1),(1,187.6)]],.17 if j%3 else .3,5,ref=(0,0,1))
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
# Mismos morphs que el manto de Archer; UKitFilo::MoverManto los mueve con la velocidad.
def morphs(p,i):
 x,y,z=p
 if i in haori and z<101:
  f=min(1,(101-z)/58);g=f**1.45;at=max(0,min(1,(y+7)/22));a=math.atan2(x,-y)
  aleta=1+.32*sin(7*a)
  return {'Caida':V((-x*.13*g,-max(0,y)*.24*g,-1.2*g)),'Vuelo':V((x*.10*g*(1-at*.6),(38*at*aleta+2)*g,24*at*g*g*aleta)),'Sesgo':V((9*g,0,2.2*g*(1 if x>0 else -1)*g)),'Onda':V((x*.035*g,2.6*g*at*sin(5*a+z*.10),1.8*g*at*sin(6*a+1)))}
 if i in tela:
  t,k=tela[i];g=t*t
  if k in('larga','corta'):
   q=1 if k=='larga' else -.8
   return {'Caida':V((9*g,-13*g,-3*g)),'Vuelo':V((5*g,20*g,12*g)),'Sesgo':V((12*g,0,0)),'Onda':V((q*4*t*sin(7*t),2*t*cos(6*t),q*5.5*t*sin(6.5*t+.6)))}
  if k=='obi':return {'Caida':V(),'Vuelo':V((0,-1.5*g,1.5*g)),'Sesgo':V((5*g,0,0)),'Onda':V((1.6*g*sin(4*t),-1.2*g,0))}
  if k=='nudo':return {'Caida':V((0,-1*g,0)),'Vuelo':V((0,6*g,7*g)),'Sesgo':V((3*g,0,0)),'Onda':V((1.8*t*sin(8*t),0,1.5*t*cos(7*t)))}
  if k=='frente':return {'Caida':V(),'Vuelo':V((2*g,-.5*g,1*g)),'Sesgo':V((3*g,0,0)),'Onda':V((1.3*t*sin(6*t),-.8*g,0))}
 return None
haori=set(parts['03 Haori'])
ob.shape_key_add(name='Basis')
movidos={i:m for i,p in enumerate(verts) if (m:=morphs(p,i))}
for nombre in ('Caida','Vuelo','Sesgo','Onda'):
 k=ob.shape_key_add(name=nombre,from_mix=False);k.value=0
 for i,m in movidos.items():k.data[i].co=V(verts[i])+m[nombre]
# Oclusion por vertice: R luz ambiental, G aristas vivas, B altura.
sc.render.engine='CYCLES';sc.cycles.samples=96;sc.render.bake.target='VERTEX_COLORS'
sc.world=bpy.data.worlds.new('Horno');sc.world.light_settings.distance=26
ao=me.color_attributes.new('AO','FLOAT_COLOR','POINT');me.color_attributes.active_color=ao
horno=bpy.data.materials.new('Horno');horno.use_nodes=True;me.materials.append(horno)
bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
bpy.ops.object.bake(type='AO')
bm=bmesh.new();bm.from_mesh(me);bm.verts.ensure_lookup_table()
luz=[d.color[0] for d in ao.data];viva=[]
for v in bm.verts:
 c=[e.calc_face_angle_signed(0) for e in v.link_edges if len(e.link_faces)==2]
 viva.append(max(0,min(1,(max(c) if c else .5)/1.1)))
for _ in range(2):
 luz=[.5*luz[v.index]+.5*sum(luz[e.other_vert(v).index] for e in v.link_edges)/max(1,len(v.link_edges)) for v in bm.verts]
bm.free()
for i,p in enumerate(verts):ao.data[i].color=(max(0,min(1,luz[i]))**.8,viva[i],max(0,min(1,p[2]/190)),1)
print('AO',min(luz),sum(luz)/len(luz),max(luz),'aristas',sum(viva)/len(viva),flush=True)
me.materials.clear()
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
mez=node('Mix',-300,400);mez.data_type='RGBA';mez.blend_type='MULTIPLY';mez.inputs[0].default_value=.8
link(tex('Color',400),mez.inputs[6]);va=node('VertexColor',-880,700);va.layer_name='AO'
se=node('SeparateColor',-600,700);link(va.outputs[0],se.inputs[0]);link(se.outputs[0],mez.inputs[7]);link(mez.outputs[2],bs.inputs[0])
sep=node('SeparateColor',-490,30);link(tex('ORM',40),sep.inputs[0])
link(sep.outputs[1],bs.inputs['Roughness']);link(sep.outputs[2],bs.inputs['Metallic'])
nor=node('NormalMap',-490,-310);link(tex('Normal',-310),nor.inputs['Color']);link(nor.outputs[0],bs.inputs['Normal'])
bpy.ops.object.select_all(action='DESELECT')
for o in (ob,A):o.select_set(True)
bpy.context.view_layer.objects.active=A
print('GEOMETRY',len(B),len(verts),len(faces),len(me.loop_triangles),ob.dimensions,flush=True)
bpy.ops.export_scene.fbx(filepath=str(D/'SKM_Filo_Cuerpo.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,use_tspace=False,colors_type='LINEAR',prioritize_active_color=True)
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
for nombre,lugar in [('espalda',(-250,430,150)),('perfil',(-470,-120,130)),('busto',(120,-420,175))]:
 cam.location=lugar;foco=(0,0,94)
 if nombre=='busto':cam.data.ortho_scale=85;foco=(0,0,148)
 aim(cam,foco)
 for k in me.shape_keys.key_blocks[1:]:k.value=1 if (k.name=='Vuelo' and nombre=='perfil') else 0
 sc.render.filepath=os.environ.get('RONIN_VISTAS',str(D))+'/Ronin_'+nombre+'.png'
 if 'RONIN_VISTAS' in os.environ:bpy.ops.render.render(write_still=True)
