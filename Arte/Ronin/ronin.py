import bpy,bmesh,math,os,random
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
def celda(m,u,v):
 """Lugar en el atlas: 0 a 31 son celdas chicas y 100 a 107 lienzos grandes. v sube con las filas."""
 if m>=100:
  k=m-100;return ((k%4+.006+.988*u)/4,1-(4+k//4*2+2*(.994-.988*v))/8)
 return ((m%8+.02+.96*u)/8,1-(m//8+.98-.96*v)/8)
def azar(*k):return random.Random(repr(k)).random()
def ruido1(x,s=0):
 i=math.floor(x);f=x-i;f=f*f*(3-2*f)
 return azar(i,s)*(1-f)+azar(i+1,s)*f
def roto(u,s,n=9):
 """Borde rasgado: picos desiguales de 0 a 1 a lo ancho de la tela."""
 x=u*n;i=math.floor(x+.35*(ruido1(u*31,s)-.5));f=x-math.floor(x)
 pico=abs(2*f-1)**1.3
 return pico*(.35+.65*azar(i if f<.5 else i+1,s,'p'))+.22*ruido1(u*n*3.7,s+5)
def mesh(rows,m,w,loop=True,caps=True,proy=None):
 n=len(rows[0]); L=len(rows); start=len(verts)
 def face(idx,coords):
  faces.append(tuple(start+i for i in idx))
  uv.extend([celda(m,*(proy(V(verts[start+i])) if proy else q)) for i,q in zip(idx,coords)])
 for j,row in enumerate(rows):
  for i,p in enumerate(row):
   verts.append(tuple(p)); k=w(p) if callable(w) else w
   weights.append({k:1} if isinstance(k,str) else k)
  if j:
   N=n if loop else n-1
   for i in range(N):
    a=(j-1)*n+i;b=(j-1)*n+(i+1)%n
    u=i/N;v=(j-1)/(L-1);t=(j)/(L-1)
    face([a,b,b+n,a+n],[(u,v),((i+1)/N,v),((i+1)/N,t),(u,t)])
 if caps:
  for j in ([L-1] if caps=='top' else [0,L-1]):
   ids=list(range(n))
   if not j:ids.reverse()
   face([n*j+i for i in ids],[(.5+.25*cos(2*pi*i/n),.5+.25*sin(2*pi*i/n)) for i in ids])
 parts.setdefault(part,[]).extend(range(start,len(verts)))
def lathe(m,w,levels,n=24,x=0,y=0,pleat=0,warp=None,caps=True,proy=None):
 rows=[]
 for j,l in enumerate(levels):
  z,r,d,*q=l;row=[]
  for i in range(n):
   a=2*pi*i/n; f=1+pleat*(sin(8*a+z*.09)+.48*cos(13*a-z*.1))
   p=V(((q[0] if q else x)+r*sin(a)*f,(q[1] if len(q)>1 else y)-d*cos(a)*f,z))
   row.append(warp(p,a,j) if warp else p)
  rows.append(row)
 mesh(rows,m,w,caps=caps,proy=proy)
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
def crest(c,normal,r,w,giro=0):
 """Emblema de seis petalos: disco oscuro, aro y flor de oro en relieve."""
 c=V(c);n=V(normal).normalized();a=n.cross(V((0,0,1))).normalized();b=a.cross(n);ini=len(verts)
 def disco(m,z0,z1,q,k=32):
  mesh([[c+n*z+(a*cos(2*pi*i/k)+b*sin(2*pi*i/k))*q*f for i in range(k)] for z,f in [(z0,1.02),(z1-.06*r,1),(z1,.95)]],m,w)
 disco(5,-.9,.24*r,r);disco(1,.1,.28*r,r*.86)
 tube(11,w,[c+n*.27*r+(a*cos(2*pi*i/32)+b*sin(2*pi*i/32))*r*.9 for i in range(33)],.075*r,6,ref=n)
 for i in range(6):
  t=giro+pi*i/3;d=a*sin(t)+b*cos(t);l=n.cross(d)
  mesh([[c+d*r*q+l*r*an*x+n*r*(.29+.10*(1-abs(x))*bool(an>.03)) for x in (-1,-.5,0,.5,1)] for q,an in [(.13,.02),(.26,.12),(.44,.175),(.60,.13),(.76,.01)]],11,w,False,False)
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
def cinta(m,w,centro,ancho,fuera,col=9,pliegue=.5,ondas=2.5,tipo=None,punta=0,rasga=0):
 """Banda de tela con pliegues. ancho y fuera admiten funcion del avance."""
 n=len(centro);filas=[]
 for j,p in enumerate(centro):
  t=j/(n-1);tg=(centro[min(j+1,n-1)]-centro[max(j-1,0)]).normalized()
  nm=V(fuera(t,p) if callable(fuera) else fuera);nm=(nm-tg*nm.dot(tg)).normalized();lado=tg.cross(nm)
  a=ancho(t) if callable(ancho) else ancho
  filas.append([p+lado*a*(k/(col-1)-.5)+nm*(pliegue*sin(ondas*2*pi*k/(col-1)+t*3.2)-abs(k/(col-1)-.5)**2*a*.35)+tg*punta*(1-abs(2*k/(col-1)-1))*(j==n-1)-tg*(rasga*roto(k/(col-1),ancho(1) if callable(ancho) else 1,3.3)*max(0,(t-.72)/.28) if rasga else 0) for k in range(col)])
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
 lathe(0,leg,[(24,6,6,14*s,1),(28,7,7,14*s,1),(31,11,11,14*s,0),(35,13,13,14*s,0),(39,12,12,14*s,-1),(44,13,14,14*s,-1),(50,12,14,13*s,-2),(56,13,14,13*s,-2),(67,13,15,12*s,-2),(84,11.7,14,11*s,-2),(97,10,12,10*s,-2)],48,pleat=.095)
 lathe(23,cal,[(6,5,6),(13,5.6,6),(22,7,7),(29,7.5,8),(31,7,7)],20,14*s,1)
 for z,r in [(12,6.2),(16,6.6),(21,7.1),(26,7.7),(29,8)]:
  if z in (12,26):trim(5,cal,z,14*s,1,r,r+.5,2.1,24)
  else:trim(7,cal,z,14*s,1,r,r+.5,3.4,24)
 def shoe(p,a,j):
  p.x-=s*p.y*.11
  return p
 for m,ls in [(3,[(0,6.2,13),(1,6.9,13.6),(3,7,13.6)]),(10,[(2.7,7.1,13.7),(3.5,7.1,13.7)]),(7,[(3.4,6.8,13.3),(5.3,6.7,13),(7,6.1,11.8,14*s,-5),(9,5.7,9,14*s,-2),(14,5.1,5.6,14*s,1)])]:
  lathe(m,ft,ls,28,14*s,-6,warp=shoe)
 for e in (-1,1):
  tube(15,ft,[(14*s+e*6.5,-6,3),(14*s+e*5,-9,7.8),(15*s,-13,8),(16*s,-17,5)],1.0)
part='02 Kosode'
lathe(1,spine,[(88,18,13),(100,18,13),(110,16,12),(118,17,13),(126,20,14),(137,23,15),(144,23,13),(149,18,11),(153,9,9)],48,y=-1,pleat=.033)
def pecho(x,z,sale=0):
 """Punto del frente del torso con holgura."""
 T=[(100,18,13),(110,16,12),(118,17,13),(126,20,14),(137,23,15),(144,23,13),(149,18,11),(153,11,9)]
 z=max(100,min(152.9,z))
 for (a,r,d),(b,q,e) in zip(T,T[1:]):
  if z<=b:break
 f=(z-a)/(b-a);r+=(q-r)*f;d+=(e-d)*f
 return V((x,-1-(d+sale)*max(.05,1-(x/(r+sale))**2)**.5,z))
for m,sale,ancho,corre in [(18,1.0,5.4,-2.6),(15,1.9,3.2,-.4),(1,2.6,6.2,2.5),(5,3.5,.6,5.6)]:
 for s in (1,-1):
  # El lado izquierdo cierra encima del derecho.
  capa=sale+(.35 if s>0 else 0)
  k=[(11.5+corre*.35,149),(9.6+corre*.7,143),(5.6+corre,134),(.6+corre,124.5),(-4.6+corre,113.5),(-6.6+corre,108)]
  eje=[V(((9.5+corre*.3)*s,5.5,152.5)),V(((11+corre*.3)*s,-1,152))]+[pecho(x*s,z,capa) for x,z in k]
  cinta(m,spine,curva(eje,26),ancho,lambda t,p:(p.x*.045,-1,.25+max(0,.9-t*3)),7,.16,1)
part='03 Haori'
def skirt(p):
 f=max(0,min(1,(99-p.z)/44))
 s='thigh_l' if p.x>0 else 'thigh_r'
 return blend('pelvis',s,f*min(.88,abs(p.x)/11))
PERFIL=[(41,39,24,.57),(45,38,24,.56),(54,36,23,.52),(63,33,22,.48),(75,29,20,.41),(86,25,18,.33),(96,21,16,.25),(106,18,14,.18)]
def perfil(z):
 z=max(41,min(106,z))
 for a,b in zip(PERFIL,PERFIL[1:]):
  if z<=b[0]:break
 f=(z-a[0])/(b[0]-a[0]);return [a[k]+(b[k]-a[k])*f for k in (1,2,3)]
def falda(m,bajo,rasgo,sale,filas,semilla,n=160,abre=0,picos=9):
 """Falda abierta al frente. El bajo sube a picos; la caida sigue el mismo perfil que el morph Vuelo."""
 rows=[]
 for j in range(filas):
  t=j/(filas-1);row=[]
  for i in range(n+1):
   u=i/n
   zb=bajo(u)+rasgo*roto(u,semilla,picos)
   z=zb+(106-zb)*t**.92
   r,d,g=perfil(z);g+=abre
   a=g+(2*pi-2*g)*u;k=(106-z)/65
   f=1+(.03+.045*k)*(sin(12*a+z*.02)+.47*cos(19*a+.4))+.014*k*sin(31*a)
   r+=sale;d+=sale
   row.append(V((r*sin(a)*f,-d*cos(a)*f+(106-z)*.05,z+(106-z)*(.06*cos(a)+.018*sin(9*a)))))
  rows.append(row)
 h=n//2
 for row in rows:row[h].x=0
 mesh([r[:h+1] for r in rows],m,skirt,False,False)
 for row in rows:row[h]=V((0,row[h].y,row[h].z))
 mesh([r[h:] for r in rows],m,skirt,False,False)
 for i in (0,-1):tube(15,skirt,[r[i] for r in rows],.36,6)
falda(100,lambda u:39.5,9,0,12,3)
falda(101,lambda u:66+7*cos(2*pi*u*1.5+.6),11,1.7,8,8,132,.34,7)
tope_haori=len(verts)
part='04 Obi'
def ceñir(p,a,j):
 p.z+=1.5*sin(a+.8)
 return p
lathe(26,spine,[(97.5,19,14.6),(98.6,21,16.4),(101,21.7,17),(103,20.9,16.3),(104.4,21.6,17),(107,21.9,17.2),(108.6,20.7,16.3),(110.2,21,16.4),(112.4,20.6,16),(113.8,18.4,14)],64,y=-1,pleat=.012,warp=ceñir,caps=False)
for f,z in ((.2,101.5),(1.9,107.5)):
 tube(26,spine,[(21.6*sin(a),-1-17*cos(a),z+2.2*sin(a+f)) for a in [j*2*pi/64 for j in range(65)]],1.25,8,ref=(0,0,1))
# Nudo en la cadera derecha (la katana envainada va a la izquierda) y puntas largas al viento.
nudo=V((-14.5,-15.2,104.3))
def lazo(ps,r,ratio=.62):
 eje=curva([nudo+V(p) for p in ps],22);tube(26,'pelvis',eje,[r*(.72+.28*sin(pi*k/21)) for k in range(22)],12,ref=(-.6,-.75,.1),ratio=ratio)
lazo([(6.5,-.2,2.6),(2.6,-2.2,3.2),(-1.6,-3.4,.6),(-2.6,-2.0,-3.0),(-.8,.6,-4.6)],2.7)
lazo([(-6.0,3.4,3.4),(-3.4,-.6,3.8),(.6,-3.6,1.2),(2.4,-2.6,-2.6),(1.2,.2,-4.8)],2.6)
lazo([(-4.4,1.2,-1.2),(-1.4,-3.8,-.6),(2.0,-4.2,.8),(4.6,-1.2,1.0)],2.0,.8)
def punta_obi(largo):
 def w(p):
  f=max(0,min(1,(100-p.z)/50))
  return blend('pelvis','thigh_r',f*.55)
 return w
for ps,an,cual in [([(-16,-13.5,103),(-22,-14,97),(-27,-13,84),(-30.5,-10,69),(-36,-6,55),(-42,-3,42)],(6,16.5),'obi'),([(-15,-14.5,102),(-17.5,-18,93),(-18.5,-21.5,80),(-21,-23.5,66),(-22,-24,52)],(5.5,14),'obi'),([(-18,-11,104),(-25,-7,98),(-32,0,89),(-38,6,80),(-45,10,74)],(5,12),'obi')]:
 cinta(105,punta_obi(1),curva(ps,34),lambda t,an=an:an[0]+(an[1]-an[0])*min(1,t*1.8),(-.75,-.7,.12),17,.75,1.9,cual,4,rasga=7)
part='05 Sode'
for s,side in [(1,'_l'),(-1,'_r')]:
 u='upperarm'+side;l='lowerarm'+side;h='hand'+side
 a,b,c=map(pos,[u,l,h])
 def arm(p):
  f=(p-a).dot(b-a)/(b-a).length_squared
  if f<-.12:return blend('spine_05','clavicle'+side,(f+.62)/.5)
  if f<.10:return blend('clavicle'+side,u,(f+.12)/.22)
  return blend(u,l,(f-.82)/.39)
 def axial(m,w,a,b,levels,n=20):
  tube(m,w,[a.lerp(b,t) for t,r in levels],[r for t,r in levels],n)
 axial(1,arm,a,b,[(-.24,4),(0,8),(.5,8.6),(.8,8.6),(1,8),(1.12,7)])
 axis=(a-b).normalized(); v=V((0,-1,0)); v=(v-axis*v.dot(axis)).normalized();q=axis.cross(v)
 def manto(m,niveles,rasgo,semilla,peso,gota,n=72,picos=7,pliegue=.05):
  """Manga abierta en capas: cae por fuera y termina en picos."""
  rows=[]
  for j,(t,r) in enumerate(niveles):
   row=[];pie=max(0,1-j/2.4)
   for i in range(n):
    f=2*pi*i/n;vec=v*cos(f)+q*sin(f)
    g=vec.z*-1
    tt=t-pie*rasgo*roto(i/n,semilla,picos)+pie*gota*max(0,.35+.65*(-cos(f)*.75+g*.5))
    p=a.lerp(b,tt)+vec*r*(1+pliegue*(sin(7*f+j*.3)+.6*sin(12*f+1))*(1-.55*j/len(niveles)))
    p.z-=max(0,-vec.z)*max(0,tt)*9
    row.append(p)
   rows.append(row)
  mesh(rows,m,peso,True,'top' if m!=21 else False)
  return rows
 manto(21,[(1.36,11.6),(1.28,11.6),(1.14,11),(1.0,9.8),(.86,8.6)],.13,21,arm,.02,picos=6,pliegue=.065)
 manto(21,[(1.18,14.2),(1.10,14.0),(.98,13.2),(.82,12),(.62,10.5)],.13,24,arm,.04,picos=7,pliegue=.06)
 manto(101,[(1.04,17.4),(.97,17.0),(.84,15.2),(.68,13.6),(.52,12.9),(.34,12.7),(.16,12.5),(0,11.6),(-.17,9.6),(-.31,6.2)],.20,31+s,arm,.30,96)
 crest(a.lerp(b,.30)+(V((s*.86,.10,.50)).normalized())*12.7,(s*.86,.10,.50),5.4,u)
 # antebrazo vendado y dos aros de oro junto a la muneca
 axial(23,l,b,c,[(-.02,8.0),(.10,8.1),(.3,7.7),(.55,6.6),(.8,5.5),(1,4.7)],24)
 for t,r in [(.70,6.55),(.87,5.75)]:
  axial(5,l,b,c,[(t-.042,r-.35),(t-.034,r+.25),(t+.0,r+.05),(t+.034,r+.2),(t+.042,r-.4)],28)
  axial(11,l,b,c,[(t-.040,r+.12),(t-.032,r+.42),(t-.022,r+.12)],28);axial(11,l,b,c,[(t+.022,r+.10),(t+.032,r+.38),(t+.040,r+.05)],28)
 fingers=[]
 for digit in ['index','middle','ring','pinky','thumb']:
  names=[digit+'_0'+str(i)+side for i in range(1,4)]
  ps=list(map(pos,names)); fingers.append(ps[0])
  end=ps[2]+(ps[2]-ps[1])*.8
  for j in range(3):
   p=ps[j];e=(ps+[end])[j+1]
   axial(25 if j==0 else 8,names[j],p,e,[(-.15,1.25 if not j else 1.0),(.56,1.18 if not j else .97),(1.13,.9 if j<2 else .62)],10)
 center=sum(fingers[:4],V())/4
 tube(25,h,[c.lerp(center,t) for t in [-.13,.28,.8,1.1]],[4.25,5.1,5.1,4.7],20,ref=(s,-.6,.5),ratio=.66)
part='06 Cuello'
lathe(24,'neck_01',[(147,9,9),(164,7,7)])
def cuello(p,a,j):
 # Cae sobre el pecho y sube en la nuca.
 return V((p.x+.9*sin(3*a+j),p.y,p.z-5.2*max(0,cos(a))**2+2.6*max(0,-cos(a))+1.2*sin(2*a+j*1.3)+.5*sin(5*a+j)))
def hombro(p):
 """Peso del embozo y la capa: la parte de afuera acompana a la clavicula."""
 f=max(0,min(1,(abs(p.x)-11)/13))*.75
 b=spine(p)
 k='clavicle_l' if p.x>0 else 'clavicle_r'
 if isinstance(b,str):return blend(b,k,f)
 return {**{x:w*(1-f) for x,w in b.items()},**({k:f} if f>0 else {})}
for z,r,b in [(143.6,20.2,hombro),(148.4,17.2,'spine_05'),(152.8,14.4,'spine_05'),(156.4,12.0,'neck_01')]:
 lathe(20,b,[(z-3.4,r-2.6,r-4.4),(z-2.3,r+.5,r-1.6),(z-.4,r+1.9,r-.2),(z+1.2,r+1.2,r-.8),(z+2.6,r+1.5,r-.6),(z+4.6,r-1.4,r-3.2)],56,pleat=.035,warp=cuello,caps=False)
# Capa de la espalda: de los hombros a la cintura, con una punta larga y el bajo rasgado.
capa_v={}
def espalda(m,bajo,rasgo,sale,filas,semilla,giro,n=96):
 rows=[];ini=len(verts)
 for j in range(filas):
  t=j/(filas-1);row=[]
  for i in range(n+1):
   u=i/n;e=2*u-1
   zb=bajo(e)+rasgo*roto(u,semilla,8)
   z=zb+(150.5-1.5*e*e-zb)*t**.9
   c=(150.5-z)/60
   a=pi+e*giro*(1-.10*c)
   r=(11.5+15.0*min(1,(1-t)*3.2)**.62)+2.5*c;d=9.5+8.0*min(1,(1-t)*3)**.7+3.5*c
   f=1+(.02+.055*c)*(sin(13*a+c)+.5*cos(21*a))
   row.append(V((r*sin(a)*f*1.0,-(d+sale)*cos(a)*f+.5,z)))
  rows.append(row)
 def w(p):return hombro(p) if p.z>112 else spine(p)
 mesh(rows,m,w,False,False)
 for j in range(filas):
  for i in range(n+1):capa_v[ini+j*(n+1)+i]=(1-j/(filas-1),1 if m==102 else .38)
espalda(102,lambda e:90-15*math.exp(-((e-.45)/.42)**2)+9*abs(e)**3,8,0,13,51,1.42)
espalda(101,lambda e:121-7*math.exp(-((e+.35)/.4)**2)+6*abs(e)**3,7,1.9,9,57,1.50)
crest((0,18.7,134.5),(0,1,.06),5.2,'spine_04')
atras=['bufanda_atras_0%d'%i for i in range(1,4)]
fin=(-33,41,122)
# Girones de la capa que vuelan con la fisica.
for corre,largo,ancho,cual in [((0,0,0),1,12,'larga'),((7,1.8,-3.5),.74,9,'corta')]:
 d=V(corre)
 eje=[V((-4.4,13.4,147.5)),pos(atras[0])+V((-1.6,6.4,0))+d*.15,pos(atras[1])+V((-1,3.4,.6))+d*.5,pos(atras[2])+d,V((-33,40,121))+d*1.2,V((-38,46.5,110))+d*1.4,V((-41,51,97))+d*1.5,V((-42.5,54,83))+d*1.5]
 eje=curva(eje,44);eje=eje[:int(len(eje)*largo)]
 cinta(22,cadena(atras,fin),eje,lambda t:4.5+(ancho-4.5)*min(1,t*2.2),(-.62,.72,.55),17,.85,2.4,cual,2,rasga=9)
part='07 Rostro'
H='head'
def cara(p):return (max(0,min(1,(p.x+10)/20)),max(0,min(1,(p.z-156)/22)))
def craneo(p,a,j):
 k=max(0,cos(a))
 z=p.z
 p.x*=1-.10*max(0,(163-z)/8)*k                       # menton fino
 p.y-=.9*k**14*math.exp(-((z-163.8)/2.0)**2)           # nariz
 p.y+=.55*math.exp(-((abs(p.x)-4)/2.4)**2-((z-166.8)/1.5)**2)*(k>.2) # cuencas
 return p
lathe(17,H,[(158,6.5,7),(162,8.6,9),(168,9.6,10),(174,8.8,9.6),(177,6,7),(178,3,4)],32,y=1.6)
lathe(104,H,[(166.5+10.5*sin(t),9.0*cos(t)**.8,8.8*cos(t)**.8) for t in [-1.35+2.7*j/22 for j in range(23)]],64,y=-4.6,warp=craneo,proy=cara)
for s in (1,-1):oval(8,H,(9.2*s,-1.6,166.2),(1.1,1.7,2.5),12,8)
def mask(p,a,j):
 k=max(0,cos(a))
 p.y-=k**10*(3.0 if j>1 else 1.6)
 p.z+=k**7*j*.24-(1-k)*.25*j
 return p
lathe(24,H,[(154.5,6,7.2),(157,8,9.8),(159.2,9.2,11.4),(161,9.55,11.0),(162.6,9.75,11.0),(163.6,9.8,10.7),(163.9,9.3,10.2)],48,y=-1.2,warp=mask,caps=False)
tube(7,H,[mask(V((9.95*sin(a),-1.2-10.7*cos(a),163.7)),a,5) for a in [-1.75+3.5*j/36 for j in range(37)]],.26,6,ref=(0,0,1))
# Pelo corto y revuelto: mechones planos que asoman bajo el ala.
oval(17,H,(0,2.0,168.6),(10.0,9.8,9.2),32,16)
pelo=['pelo_centro_01','pelo_centro_02']
wn=cadena(pelo,(.4,18.6,122),H)
wl={s:cadena(['pelo_%s_0%d'%(l,i) for i in (1,2)],(9.7*s,13.8,128),H) for s,l in [(1,'izq'),(-1,'der')]}
def mecha(ps,ancho,w,plano=.42,fuera=None):
 eje=curva(ps,11);n=len(eje)
 rows=[]
 for i,p in enumerate(eje):
  t=i/(n-1);tg=(eje[min(i+1,n-1)]-eje[max(i-1,0)]).normalized()
  nm=V(fuera) if fuera else V((p.x,p.y-1.5,0));nm=(nm-tg*nm.dot(tg)).normalized();l=tg.cross(nm)
  r=ancho*(.62+.55*sin(pi*min(1,.12+t*.75)))*(1-t**2.6)+.02
  # seccion en cuna: arista viva al frente
  rows.append([p+l*r*x+nm*r*plano*y for x,y in [(-1,0),(-.45,.75),(0,1.15),(.5,.7),(1,0),(0,-.45)]])
 mesh(rows,17,w)
rr=random.Random(11)
def anillo(g,z,extra=0):
 """g=0 al frente, crece hacia la izquierda."""
 return V(((10.0+extra)*sin(g),1.0-(14.7+extra*1.05)*cos(g) if cos(g)>0 else 1.0-(9.6+extra)*cos(g),z))
# flequillo: (angulo, largo, deriva lateral, ancho)
for g,z1,der,an in [(-.95,160.5,-.14,1.9),(-.78,163.0,-.06,1.7),(-.50,169.6,-.14,1.6),(-.30,169.9,.10,1.6),(-.07,165.4,.09,1.8),(.15,169.6,-.10,1.5),(.34,170.0,.12,1.6),(.55,169.3,.14,1.6),(.80,161.5,.10,1.9),(1.0,159.0,-.10,1.9)]:
 mecha([anillo(g*.72,175.5,-1.6),anillo(g*.9,172.2,.7),anillo(g+der*.4,(172+z1)/2,1.0),anillo(g+der,z1,1.2)],an,H)
for s in (1,-1):
 for k in range(9):
  g=s*(1.12+k*.15+rr.uniform(-.04,.04));z1=156.0-k*.4+rr.uniform(-4.4,4.4)
  sale=rr.uniform(2.6,8.0)
  mecha([anillo(g*.95,175,-1.2),anillo(g,169.5,.9),anillo(g+s*rr.uniform(-.06,.10),(168+z1)/2,1.4),anillo(g+s*rr.uniform(-.34,.38),z1,sale)],rr.uniform(1.9,2.9),wl[s] if k in(3,5,7) else H)
for k in range(13):
 g=pi+(k-6)*.155+rr.uniform(-.05,.05);z1=153.5+rr.uniform(-6.0,6.0);sale=rr.uniform(4.0,10.0)
 mecha([anillo(g,176,-1.6),anillo(g,169.5,.9),anillo(g+rr.uniform(-.07,.07),161,1.9),anillo(g+rr.uniform(-.34,.34),z1,sale)],rr.uniform(2.2,3.2),wn if k%2 else H)
for l,fin in [('a',(12.6,25.6,143)),('b',(7.3,24.6,136))]:
 b=['cinta_%s_01'%l,'cinta_%s_02'%l]
 cinta(4,cadena(b,fin,H),curva([(1.4,12.6,166.4),pos(b[0]),pos(b[1]),V(fin)],20),lambda t:1.8+1.3*t,(.25,1,.35),5,.22,1,'nudo',1.2)
part='08 Kasa'
# Banda interior. El ala queda hueca, sin el disco que cortaba la frente.
lathe(7,H,[(177,9.2,10.6),(178.5,9.4,10.8),(180.5,8.6,9.8),(182.5,7,8)],48,caps=False)
def hat(p,a,j):
 p.y-=2
 p.z+=p.y*.047+1.8*max(0,1-(p.x*p.x+(p.y+2)**2)**.5/36)
 return p
def paja(p):
 x,y=p.x,p.y+2
 return (.5+.49*x/36.6,.5+.49*y/36.6)
KASA=[(172,36.4),(173.2,34),(177.4,23.5),(182.3,12),(185.6,5.4),(188.2,.9)]
def alero(r):
 for (z,a),(q,b) in zip(KASA,KASA[1:]):
  if r>=b:return z+(q-z)*(a-r)/(a-b)
 return KASA[-1][0]
def sube(p,a,j):
 p=hat(p,a,j);p.z+=3.1-.030*p.y
 return p
lathe(103,H,[(171.4,36.2,36.2),(171.6,35.6,35.6),(175.6,23,23),(182.4,6,6),(186.4,1,1)],96,warp=sube,caps='top',proy=paja)
lathe(103,H,[(z,r,r) for z,r in KASA],96,warp=sube,caps='top',proy=paja)
oval(10,H,(0,-2,190.4),(1.7,1.7,1.0),24,10)
for j in range(24):
 a=pi*j/12
 tube(10,H,[sube(V((r*sin(a),-r*cos(a),alero(r)+.12)),a,0) for r in (36.4,30,23.5,17,12,8,5.4,1.2)],.34 if j%2 else .46,6,ref=(0,0,1))
for k,d in [(1,.42),(2,.34),(3,.42),(4,.34),(5,.42),(6,.36),(7,.62)]:
 r=36.3*k/7
 tube(10,H,[sube(V((r*sin(a),-r*cos(a),alero(r)+.20)),a,0) for a in [j*pi/48 for j in range(97)]],d,6,ref=(0,0,1))
tube(10,H,[sube(V((36.2*sin(a),-36.2*cos(a),171.2)),a,0) for a in [j*pi/48 for j in range(97)]],.5,6,ref=(0,0,1))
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
  return {'Caida':V((-x*.055*g,-max(0,y)*.13*g,-1.2*g)),'Vuelo':V((x*.10*g*(1-at*.6),(38*at*aleta+2)*g,24*at*g*g*aleta)),'Sesgo':V((9*g,0,2.2*g*(1 if x>0 else -1)*g)),'Onda':V((x*.035*g,2.6*g*at*sin(5*a+z*.10),1.8*g*at*sin(6*a+1)))}
 if i in tela:
  t,k=tela[i];g=t*t
  if k in('larga','corta'):
   q=1 if k=='larga' else -.8
   return {'Caida':V((9*g,-13*g,-3*g)),'Vuelo':V((5*g,20*g,12*g)),'Sesgo':V((12*g,0,0)),'Onda':V((q*4*t*sin(7*t),2*t*cos(6*t),q*5.5*t*sin(6.5*t+.6)))}
  if k=='obi':return {'Caida':V((5*g,2*g,-2*g)),'Vuelo':V((-3*g,46*g,20*g)),'Sesgo':V((9*g,0,0)),'Onda':V((3.2*t*sin(6*t),2.4*t*cos(5*t),2.6*t*sin(6*t+.8)))}
  if k=='nudo':return {'Caida':V((0,-1*g,0)),'Vuelo':V((0,6*g,7*g)),'Sesgo':V((3*g,0,0)),'Onda':V((1.8*t*sin(8*t),0,1.5*t*cos(7*t)))}
  if k=='frente':return {'Caida':V(),'Vuelo':V((2*g,-.5*g,1*g)),'Sesgo':V((3*g,0,0)),'Onda':V((1.3*t*sin(6*t),-.8*g,0))}
 if i in capa_v:
  t,q=capa_v[i];g=t*t
  return {'Caida':V((-x*.05*g,-1.0*g,0)),'Vuelo':V((x*.10*g*q,(21*q+1)*g*(1+.18*sin(x*.33)),4*q*g*t)),'Sesgo':V((7*g*q,0,0)),'Onda':V((0,(1+1.4*q)*g*sin(x*.22+z*.09),1.6*g*sin(x*.28+1)))}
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
# --- katana: mismo eje, largo y punta que la anterior (el juego mide la hoja desde la malla)
cuerpo_partes=parts;verts=[];faces=[];uv=[];weights=[];parts={};part='Katana';M='hand_r'
K0=V((-45.95,-14.36,105.97));KE=V((-.3949,-.7145,-.5776)).normalized();KU=V((.9187,-.3071,-.2482));KW=V((0,-.6286,.7777))
def k(t,u,w):return K0+KE*t+KU*u+KW*w
def tramo(t,tabla):
 for (a,x),(b,y) in zip(tabla,tabla[1:]):
  if t<=b:break
 return x+(y-x)*max(0,min(1,(t-a)/(b-a)))
def eje_mango(t):return .8*t/25.5,-1.5+.3*t/25.5
def aro(m,ls,n=32,forma=None):
 """ls: (t, radio u, radio w)."""
 rows=[]
 for t,ru,rw in ls:
  cu,cw=eje_mango(t);rows.append([k(t,cu+ru*cos(2*pi*i/n)*(forma(i/n) if forma else 1),cw+rw*sin(2*pi*i/n)*(forma(i/n) if forma else 1)) for i in range(n)])
 mesh(rows,m,M)
aro(29,[(1.4,1.95,1.45),(6,1.85,1.38),(12,1.75,1.30),(18,1.85,1.38),(24,2.05,1.55)],24)
aro(5,[(-1.0,1.3,.9),(-.7,2.1,1.55),(.6,2.35,1.8),(2.0,2.3,1.75),(2.3,2.0,1.5)],24);aro(11,[(1.7,2.42,1.86),(2.0,2.56,2.0),(2.3,2.42,1.86)],24)
aro(5,[(22.6,2.1,1.6),(22.9,2.45,1.95),(24.6,2.5,2.0),(25,2.4,1.9)],24)
flor=lambda u:1+.035*cos(12*pi*u)
aro(5,[(24.9,3.0,3.0),(25.0,5.0,5.0),(25.4,5.5,5.5),(26.2,5.5,5.5),(26.6,5.0,5.0),(26.7,3,3)],48,flor)
for t in (25.1,26.5):aro(11,[(t-.22,5.15,5.15),(t,5.62,5.62),(t+.22,5.15,5.15)],48,flor)
for lado,t in ((-1,24.95),(1,26.72)):
 for i in range(6):
  a=pi*i/3;q=[]
  for r,an in [(2.7,.1),(3.4,.55),(4.1,.75),(4.8,.1)]:
   q.append([k(t+lado*(.05+.2*(x==0)),.8+r*cos(a)-x*an*sin(a),-1.2+r*sin(a)+x*an*cos(a)) for x in (-1,0,1)])
  mesh(q,11,M,False,False)
FILO=[(27,3.1),(51,3.15),(59,3.0),(69,2.7),(80,2.2),(92,1.4),(99,.75),(103,.25),(107.2,-.45)]
LOMO=[(27,-1.45),(38,-1.28),(48,-1.13),(67,-1.4),(83,-1.8),(92,-2.05),(100,-2.0),(107.2,-.55)]
ts=[27+72*j/30 for j in range(31)]+[100.5,102,103.5,105,106.3,107.2]
def seccion(t,sg):
 a,b=tramo(t,LOMO),tramo(t,FILO);w0=-1.05+(t-27)*.0187;g=.62*min(1,(107.6-t)/9)**.6
 return [k(t,a+(b-a)*f,w0+sg*g*h) for f,h in [(0,.55),(.03,.72),(.42,1),(.72,.62),(1,0)]]
for sg in (1,-1):
 ini=len(verts);rows=[seccion(t,sg) for t in ts];L=len(rows)
 for j,row in enumerate(rows):
  for p in row:verts.append(tuple(p));weights.append({M:1})
  if j:
   for i in range(4):
    a=ini+(j-1)*5+i;F=[0,.03,.42,.72,1]
    faces.append((a,a+1,a+6,a+5));uv.extend([celda(28,F[x],(ts[y]-27)/80.2) for x,y in ((i,j-1),(i+1,j-1),(i+1,j),(i,j))])
mesh([[k(ts[j],tramo(ts[j],LOMO),-1.05+(ts[j]-27)*.0187+sg*.62*.55*min(1,(107.6-ts[j])/9)**.6) for sg in (1,-1)] for j in range(len(ts))],28,M,False,False,proy=lambda p:(.03,.5))
mesh([[k(t,.85+(2.75 if abs(cos(q))>.1 else 0)*cos(q)*1.0,-1.0+1.05*sin(q)) for q in [2*pi*i/20 for i in range(20)]] for t in (26.6,30.6)],5,M)
mk=bpy.data.meshes.new('Katana');mk.from_pydata(verts,[],faces);ly=mk.uv_layers.new();ly.data.foreach_set('uv',[f for p in uv for f in p])
bm=bmesh.new();bm.from_mesh(mk);bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.002);bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:]);bm.to_mesh(mk);bm.free();mk.validate()
for p in mk.polygons:p.use_smooth=len(p.vertices)==4
ko=mk.color_attributes.new('AO','FLOAT_COLOR','POINT');mk.color_attributes.active_color=ko
for d in ko.data:d.color=(.95,.35,.7,1)
arma=bpy.data.objects.new('SKM_Arma_Katana',mk);sc.collection.objects.link(arma);arma.parent=A
arma.vertex_groups.new(name=M).add(list(range(len(mk.vertices))),1,'REPLACE');arma.modifiers.new('Filo','ARMATURE').object=A;mk.materials.append(mat)
bpy.ops.object.select_all(action='DESELECT')
for o in (arma,A):o.select_set(True)
bpy.context.view_layer.objects.active=A
bpy.ops.export_scene.fbx(filepath=str(D/'SKM_Arma_Katana.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,use_tspace=False,colors_type='LINEAR',prioritize_active_color=True)
print('KATANA',len(mk.vertices),max((v.co-pos(M)).length for v in mk.vertices),flush=True)
arma.select_set(False);parts=cuerpo_partes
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
for nombre,lugar in [('espalda',(-250,430,150)),('perfil',(-470,-120,130)),('busto',(120,-420,155)),('mano',(-330,-300,150))]:
 cam.location=lugar;foco=(0,0,94)
 if nombre=='busto':cam.data.ortho_scale=85;foco=(0,0,148)
 if nombre=='mano':cam.data.ortho_scale=110;foco=(-55,-40,88)
 aim(cam,foco)
 for k in me.shape_keys.key_blocks[1:]:k.value=1 if (k.name=='Vuelo' and nombre=='perfil') else 0
 sc.render.filepath=os.environ.get('RONIN_VISTAS',str(D))+'/Ronin_'+nombre+'.png'
 if 'RONIN_VISTAS' in os.environ:bpy.ops.render.render(write_still=True)
