"""Pintura procedural del puente Brújula, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
import numpy as np
def grid(n,h=None):
 global x,y,N,H
 N,H=n,h or n
 y,x=np.mgrid[:H,:N].astype('f')
 y/=H;x/=N
def sat(a):return np.clip(a,0,1)
def campo(n,m=None,u=None,v=None):
 m=m or n
 a=rng.uniform(-1,1,(m,n)).astype('f')
 X=(x if u is None else u)*n;Y=(y if v is None else v)*m
 i=np.floor(X).astype('i');j=np.floor(Y).astype('i')
 f=X-i.astype('f');g=Y-j.astype('f')
 f=f*f*(3-2*f);g=g*g*(3-2*g)
 def fila(k):return a[k%m,i%n]*(1-f)+a[k%m,(i+1)%n]*f
 return fila(j)*(1-g)+fila(j+1)*g
def rgb(r,g,b):return np.stack(np.broadcast_arrays(r,g,b),-1)
def guardar(tag,a,datos=False):
 im=bpy.data.images.new('T_BJ_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None,metal=0.):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,metal),True)
 if glow is not None:guardar(tag+'_Luz',glow)

rng=np.random.default_rng(390188)
def calafate():
 grid(2048,256)
 out=[[] for _ in range(5)]
 for k,(tinta,r,m) in enumerate([((32,52,75),143,78),((195,198,187),147,44),((211,92,33),133,54),((80,114,126),108,178),((18,28,38),181,8),((202,143,64),121,185),((60,203,215),77,12),((244,143,53),94,25)]):
  a=campo(29,5);b=campo(83,8);c=campo(132,41);d=campo(393,91);e=campo(1777,212)
  sal=sat((a+.43*b+.23*c+.11*d-.58)*3.4)
  chip=sat((c+.51*d+.25*e-.5)*7)*sat((sal+.58*b-.41)*3)
  pincel=campo(44,159)
  edge=sat((.096-np.minimum(y,1-y)+c*.013+d*.01)*27)
  wear=sat((edge+.55*c+.34*d-.7)*6)
  scratches=sat((campo(41,203,x,y+.018*np.sin(x*31))+.29*c+.13*e-1.03)*11)

  tone=4*a+2*b+3*c+2*d+2*e+1.5*pincel+16*scratches+11*edge-12*sal
  paint=np.maximum(0.,np.array(tinta)+tone[:,:,None])
  desc=sat(wear+.31*chip) if k<6 else 0*chip
  color=paint*(1-desc[:,:,None])+rgb(136+18*b,145+15*b,142+17*b)*desc[:,:,None]
  altura=.21*c+.08*d+.06*e-.48*desc+.38*edge-.26*scratches+.16*pincel
  luz=color*([.16,.115,.10,.09,.06,.108,1.14,1.19][k])
  if k==4:
   costura=sat(1-abs(np.sin((x*68+y*3)*np.pi))*3)*sat(1-abs(np.sin((x*68-y*3)*np.pi))*2.8)
   altura-=costura*.43
   color*=1-.42*costura[:,:,None]
  for dest,val in zip(out,(color,altura,r+13*a+7*c-34*desc,luz,m+(194-m)*desc)):dest.append(val)
 grid(2048)
 mapas('Calafate',*[np.concatenate(q) for q in out])

def cubierta():
 # Placas cerámicas de 3,44 m, pátina direccional, juntas y veta de mármol.
 grid(2048)
 a=campo(5);b=campo(12);c=campo(37);t=campo(511,90);n=campo(1843)
 u=(x*2)%1;v=(y*2)%1
 du=np.minimum(u,1-u);dv=np.minimum(v,1-v)
 d=np.minimum(np.minimum(du,dv),.707*(du+dv-.039))
 borde=sat((.012-d)*230)
 filo=sat(1-abs(.018-d)*345)
 roca=campo(4,6,x+.054*b+.013*c,y+.032*a+.006*c)
 vena=np.exp(-abs(roca+.19)*29)*sat(.6+.45*b)
 pulso=campo(41,417,x,y+.12*a)
 corte=sat((pulso+.16*n-.944)*8)
 l=6*a+6*b+4*c+3*t+3*n-13*vena+22*filo+18*corte
 marca=((x<.5)^(y<.5))*7.
 base=rgb(133+l+marca,157+l+marca,169+l+marca)
 metal=rgb(36+l*.7,56+l*.7,67+l*.7)
 col=base*(1-borde[:,:,None])+metal*borde[:,:,None]
 tornillo=np.hypot(du-.077,dv-.077)
 perfil=sat((.014-tornillo)*344)
 col=col*(1-.56*perfil[:,:,None])
 surco=sat((.004-abs(du-.044))*414)*sat((dv-.094)*89)
 col*=1-.22*surco[:,:,None]
 altura=.01*n+.16*t+.21*c-.11*vena-.18*corte-2.2*borde-1.3*perfil-.57*surco
 mapas('Ceramica',col,altura,131+11*b+19*corte-28*borde+6*pulso,col*.078,48+99*borde)
def lectura():
 grid(512)
 img=np.zeros((2048,2048,3),'f');glow=np.zeros_like(img)
 agua=(54,226,207);gris=(82,132,150);gold=(255,172,66);hueso=(222,236,210);azul=(76,153,230)
 def pintar(d,color,v=1.):
  q=sat(d*v)
  t[:]=t*(1-q[:,:,None])+np.array(color)*q[:,:,None]
 def rect(a,b,w,h,c):
  pintar((abs(x-a)<w/2)&(abs(y-b)<h/2),c)
 def cruz(a,b,r,c):
  rect(a,b,r*2,.007,c);rect(a,b,.007,r*2,c)
 def punto(a,b,r,c):pintar((x-a)**2+(y-b)**2<r*r,c)
 def arco(a,b,r,ancho,c,v=1.):
  d=np.hypot(x-a,y-b)
  pintar((abs(d-r)<ancho)*v,c)
 for k in range(16):
  t=np.zeros((512,512,3),'f')
  t[:]=[9,22,35]
  rejilla=((x*20)%1<.033)|((y*16)%1<.045)
  pintar(rejilla,(28,56,72))
  if k<4:
   # Carta de ruta, instrumentos de rumbo, horizonte artificial y calendario orbital.
   for i in range(46):
    a,b=rng.uniform(.07,.93,2)
    punto(a,b,rng.uniform(.0015,.0051),gris)
   rect(.5,.934,.82,.017,gris);rect(.23,.934,.235,.017,agua)
   if k==0:
    for i in range(4):
     a=(x-.48);b=(y-.48)
     pintar(abs(np.hypot(a*.93+b*.4,(-a*.4+b*.93)*1.85)-(.1+i*.096))<.004,gris)
    punto(.48,.48,.061,gold);arco(.48,.48,.09,.005,gold)
    for a,b in [(.30,.46),(.75,.71),(.79,.48)]:punto(a,b,.021,agua);arco(a,b,.041,.003,hueso)
   if k==1:
    for i in range(4):
     v=.24+.128*i+.07*np.sin(x*(8+i*5)+i)+.04*campo(8,4)
     pintar((abs(y-v)<.009)&(x>.09)&(x<.91),agua if i%2 else gold)
   if k==2:
    for j in range(13):
     rect(.125+.063*j,.771,.012,.109 if j%3==0 else .052,hueso)
    for j in range(4):
     rect(.5,.246+.131*j,.74-.15*j,.014,agua)
     rect(.5,.246+.131*j,.11,.022,gold)
    arco(.5,.49,.242,.005,hueso)
   if k==3:
    for j in range(14):
     rect(.264,.207+.042*j,.3,.019,agua if j%3 else gold)
    for r in [.13,.212]:arco(.68,.51,r,.004,agua)
    cruz(.68,.51,.18,hueso)
    punto(.7,.49,.046,gold)
   for i in range(6):rect(.81-.048*i,.087,.029,.027,hueso if i<2 else gris)
  if k in (4,5,6,7):
   # Instrumentos de presión y estrella de cuatro puntas.
   a=np.arctan2(y-.5,x-.5)
   r=np.hypot(x-.5,y-.5)
   arco(.5,.5,.414,.015,gris)
   pintar((abs(r-.332)<.042)&(np.cos(a*40)>.69),hueso)
   if k==4:
    pintar((r<(.077+.218*(np.cos(a*2)**12))),gold)
    arco(.5,.5,.218,.009,agua)
    punto(.5,.5,.042,hueso)
   else:
    pintar((abs(r-.398)<.025)&(a<1.25)&(a>-.56),gold)
    pintar((r<.31)&(abs(np.sin(a-.76*k))<.115),agua)
    punto(.5,.5,.082,hueso)
  if 8<=k<=11:
   # Seis testigos de ocupación por panel. No imprimir letras ni avisos.
   for i in range(10):rect(.5,.19+.068*i,.739 if i%4 else .595,.029,(48,75,91))
   for j in range(3):rect(.273+.225*j,.23,.14,.077,agua if j==k%3 else gris)
   rect(.5,.742,.61,.041,gold)
  if k>=12:
   # Rejilla de climatización.
   for j in range(17):
    rect(.5,.107+.049*j,.885,.022,(55,77,91))
    rect(.5,.112+.049*j,.876,.012,(26,45,63))
   for i in range(4):rect(.14+i*.24,.5,.013,.91,(9,17,23))
  t*=1+(.037*campo(454,381)+.055*np.sin(y*568))[:,:,None]
  cy,cx=divmod(k,4)
  idx=np.s_[cy*512:cy*512+512,cx*512:cx*512+512]
  img[idx]=t;glow[idx]=t*(.83 if k<8 else .47 if k<12 else .08)
 grid(2048)
 mapas('Bitacora',img,np.zeros_like(x),161+57*(y>=.75)+9*campo(8),glow)
calafate()
lectura()
cubierta()