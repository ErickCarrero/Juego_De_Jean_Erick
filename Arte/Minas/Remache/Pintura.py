"""Pintura procedural del acero de Remache, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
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
 im=bpy.data.images.new('T_RM_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None,metal=0.):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,metal),True)
 if glow is not None:guardar(tag+'_Luz',glow)

rng=np.random.default_rng(93127)
grid(512)
atlas=[[] for _ in range(5)]
# Cuadrantes de esmalte, aislamiento, metales y muestras de Nadir.
for k,(tinta,r,m) in enumerate([
 ((18,85,115),144,51),((200,193,152),155,46),((232,91,23),143,42),((103,128,140),103,191),
 ((19,29,39),183,58),((211,141,66),110,178),((42,203,211),86,64),((255,163,69),90,42),
 ((131,55,27),184,88),((61,39,34),177,10),((35,57,69),114,144),((229,156,43),146,71),
 ((62,59,81),197,12),((131,72,197),81,32),((158,211,192),135,105),((195,137,62),143,52)]):
 a=campo(6);b=campo(18);c=campo(52);d=campo(147);e=campo(499)
 drip=campo(101,7);dry=campo(168,19)
 borde=sat((.105-np.minimum.reduce([x,1-x,y,1-y])+.02*c)*24)
 sales=sat((a+.55*b+.27*c+.15*drip-.64)*4.4)
 golpe=sat((.45*b+.7*c+.55*d+.26*e+.75*borde-.88)*5)
 raja=sat((campo(18,338,x,y+.07*np.sin(x*6.28))+.23*d+.13*e-1.005)*13)
 polvo=sat((.11+.21*drip+.08*d-y)*4.7)
 pigmento=15*a+7*b+7*c+5*d+1.8*e+4*dry+15*raja+15*borde-21*sales-7*drip-14*polvo
 col=np.maximum(0.,np.array(tinta)+pigmento[:,:,None])
 h=.16*c+.1*d+.06*e+.17*borde-.22*raja+.11*dry
 if k in (0,1,2,3,5,8,10,11,14,15):
  oxide=sat((sales+.4*drip+.3*borde+.33*d-.98)*4)*(1 if k in (8,2) else .58)
  col=col*(1-oxide[:,:,None])+rgb(131+a*12,64+9*b,30+8*c)*oxide[:,:,None]
  h-=.41*oxide
 if k==9:
  h+=.43*campo(252,42)
  puntos=sat(1-abs(np.sin(80*x))*.79)*sat(1-abs(y-.14)*80)
  col+=112*puntos[:,:,None]
 if k==4:
  acanalado=sat(.35+np.cos(y*18*np.pi)*2.8)*.4
  h+=acanalado;col*=1-.79*acanalado[:,:,None]
 if k==11:
  stripe=sat(.5+17*np.cos(7*np.pi*x+3*np.pi*y))
  col=col*(1-stripe[:,:,None])+rgb(18+6*a,35+6*b,47+7*b)*stripe[:,:,None]
 if k==12:
  h+=1.85*b+.84*c
  col+=sat(1-abs(a+.19*b+.08*c)*39)[:,:,None]*[35,21,47]
 if k==13:
  filo=sat(1-abs(a+.2*b)*25)
  col+=rgb(42*y+72*filo,101*y+130*filo,27*y+27*filo);h+=.8*filo
 if k in (14,15):
  # Plantilla de pintura abierta, sigla del planeta y franjas laterales.
  def caja(px,py,w,h):return np.maximum(abs(x-px)-w,abs(y-py)-h)
  aros=np.hypot((x-.615)*1.35,y-.61)
  marca=(abs(aros-.166)<.048)| (caja(.736,.435,.037,.185)<0) | (caja(.61,.265,.123,.047)<0)
  # N de Nadir: dos montantes y la diagonal.
  marca|=(caja(.185,.5265,.03,.2925)<0)|(caja(.417,.5265,.03,.2925)<0)
  marca|=(abs((y-.5265)+2.52*(x-.301))<.115)&(caja(.301,.5265,.146,.2925)<0)
  marca|= (caja(.098,.5,.014,.28)<0)|(caja(.904,.5,.014,.28)<0)
  tinta=sat(marca.astype(float)-.8*golpe-.4*sales)
  col=rgb(17+9*a,36+13*b,48+11*d)*(1-tinta[:,:,None])+col*tinta[:,:,None]
  h+=.44*tinta
 desgaste=golpe if k in (0,1,2,3,5,8,10,11) else 0*c
 col=col*(1-desgaste[:,:,None])+rgb(158+18*b,164+14*c,154+8*e)*desgaste[:,:,None]
 h-=.51*desgaste
 luz=col*([.12,.082,.12,.08,.044,.085,1.43,1.34,.086,.05,.073,.10,.08,.36,.21,.149][k])
 for out,v in zip(atlas,[col,h,r+16*a+11*b-28*desgaste,luz,m+(193-m)*desgaste]):out.append(v)
grid(2048)
mapas('Patina',*[np.concatenate([np.concatenate(row[i:i+4],axis=1) for i in range(0,16,4)],axis=0) for row in atlas])
