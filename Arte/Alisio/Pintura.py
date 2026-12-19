"""Pintura procedural de las placas de vuelo de Alisio, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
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
 im=bpy.data.images.new('T_AL_'+tag,N,H,alpha=False)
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
def carenado():
 grid(2048,256)
 out=[[] for _ in range(5)]
 for k,(tinta,r,m) in enumerate([((24,59,80),143,78),((184,184,156),147,44),((210,83,25),133,54),((80,114,126),108,178),((10,24,37),75,81),((202,143,64),121,185),((60,203,215),77,12),((244,143,53),94,25)]):
  a=campo(29,5);b=campo(83,8);c=campo(132,41);d=campo(393,91);e=campo(1777,212)
  sal=sat((a+.43*b+.23*c+.11*d-.58)*3.4)
  chip=sat((c+.51*d+.25*e-.5)*7)*sat((sal+.58*b-.41)*3)
  pincel=campo(44,159)
  edge=sat((.096-np.minimum(y,1-y)+c*.013+d*.01)*27)
  wear=sat((edge+.55*c+.34*d-.7)*6)
  scratches=sat((campo(41,203,x,y+.018*np.sin(x*31))+.29*c+.13*e-1.03)*11)

  tone=9*a+5*b+4*c+3*d+2*e+1.5*pincel+16*scratches+11*edge-19*sal-13*sat((y-.78)*5)
  paint=np.maximum(0.,np.array(tinta)+tone[:,:,None])
  desc=sat(wear+.65*chip) if k<6 else 0*chip
  color=paint*(1-desc[:,:,None])+rgb(136+18*b,145+15*b,142+17*b)*desc[:,:,None]
  altura=.21*c+.08*d+.06*e-.48*desc+.38*edge-.26*scratches+.16*pincel
  luz=color*([.16,.115,.10,.09,.06,.108,1.14,1.19][k])
  if k==0 or k==1 or k==2:
   # Lavados alrededor de las juntas y remaches embutidos en el esmalte.
   perfil=np.hypot(((x*12)%1-.5)*.66,np.minimum(y,1-y)-.126)
   marca=sat((.024-perfil)*210)
   color*=1-.38*marca[:,:,None]
   altura+=2.2*marca
  if k==4:
   costura=sat(1-abs(np.sin((x*68+y*3)*np.pi))*3)*sat(1-abs(np.sin((x*68-y*3)*np.pi))*2.8)
   altura-=costura*.43
   color*=1-.42*costura[:,:,None]
  for dest,val in zip(out,(color,altura,r+13*a+7*c-34*desc,luz,m+(194-m)*desc)):dest.append(val)
 grid(2048)
 mapas('Carenado',*[np.concatenate(q) for q in out])

carenado()
def cielo():
 # Plasma interestelar con nubes de polvo en coordenadas periódicas de longitud.
 grid(2048)
 a=campo(4,6);b=campo(14,18);c=campo(27,36);d=campo(87,115)
 u=x+.039*a+.015*b+.007*c
 v=y+.034*b+.012*c+.004*d
 gas=campo(13,18,u,v)+.49*campo(32,54,u,v)+.29*campo(123,213,u,v)+.14*campo(362,650,u,v)
 lat=y-.46-.15*np.sin(2*np.pi*x+.18)-.043*a
 fil=sat(.44+.34*gas+.17*d)
 banda=np.exp(-(lat/.114)**2)
 faja=np.exp(-abs(lat+.029+.047*gas)*33)
 niebla=(.47*banda*(.26+fil)+.97*faja)*(.31+fil)
 frio=.5+.45*np.cos(x*4*np.pi+.3)
 halo=sat(np.sin(np.pi*y)*2)
 h=(.44+.35*a+.16*b)*halo
 col=rgb(5+11*h,8+16*h,21+36*h)
 col+=rgb(58-49*frio,25+65*frio,84+32*frio)*(niebla*halo)[:,:,None]
 col+=rgb(19,15,35)*(halo*sat(gas+.33)*.38)[:,:,None]
 col+=rgb(112,51,26)*(halo*np.exp(-abs(lat-.12+.019*gas)*32)*fil**2)[:,:,None]
 for k in range(5200):
  i,j=rng.integers(9,2039),rng.integers(104,1944)
  if rng.random()>np.sin(np.pi*j/N):continue
  dist=np.arange(-6,7)
  r2=dist[:,None]**2+dist**2
  scale=rng.random()**9
  tint=np.array([155,219,252] if k%7 else [255,188,103])
  col[j-6:j+7,i-6:i+7]+=tint*((.46+.54*scale)*np.exp(-r2/(.59+1.63*scale))+.13*scale*np.exp(-r2/22))[:,:,None]
 guardar('Profundo_Luz',col*.90)
def plasma():
 grid(512)
 # La base brillante cae en bandas, la punta se deshace en hebras.
 n=campo(37,4)+.44*campo(74,7)
 d=(1-y)**1.21
 f=1+.28*np.sin(27*y+.5*n)+.46*n
 q=d*sat(.85*f)*sat(1.3-y+.46*n)
 guardar('Plasma_Luz',rgb(101*q**1.8+31*d,194*q+58*d,224*np.sqrt(q)+69*d))
cielo();plasma()

def plataforma():
 grid(2048)
 u=x*2-1;v=y*2-1;r=np.hypot(u,v)
 arco=np.arctan2(v,u)/np.pi
 a=campo(6);b=campo(53,39);c=campo(318,318);d=campo(1230)
 def ranura(t,z=.0024):return sat((z-abs(t))*1260)
 grieta=ranura(r-.986)+ranura(r-.894)+ranura(r-.62)+ranura(r-.732)+ranura(r-.306)
 corte=ranura(np.sin(arco*24*np.pi),.087)*(r>.735)
 junta=ranura(np.sin(arco*8*np.pi),.045)*((r>.309)&(r<.733))
 surcos=ranura(abs(np.sin(arco*100*np.pi)),.31)*((r>.908)&(r<.932))
 chapa=sat(grieta+corte+junta+surcos)
 polvo=sat(.46+.37*a+.34*b+.16*c)
 q=8*a+9*b+6*c+5*d-41*chapa-20*((r>.735)&(r<.899))
 base=rgb(76+q,96+q,105+q)
 marca=ranura(r-.969,.008)+ranura(r-.749,.003)+ranura(r-.887,.004)
 t=abs(u)+abs(v)
 marca+=((r>.771)&(r<.865)&((arco*24+.97*r)%1>.62))
 marca+=((abs(u)<.65)&(abs(abs(v)-.48)<.012))
 cal=(((r>.772)&(r<.86)&(abs(u)<.062))|((abs(u)<.07)&(r>.45)&(r<.61)))
 marca=sat(marca)*(1-.83*chapa)*sat(.89+.32*b+.67*d)
 col=base*(1-marca[:,:,None])+rgb(209+q,128+q,38+q)*marca[:,:,None]
 col[cal]=[200,210,180]
 for a,b in [(.49,.226),(-.49,.285)]:
  dist=np.hypot(u-a,abs(v)-b)
  col*=1-.8*np.exp(-dist**2/.016)[:,:,None]*(.47+polvo[:,:,None]*.84)
 focos=((r>.926)&(r<.951)&(abs(np.sin(arco*8*np.pi))<.48))
 col[focos]=[73,214,208]
 luz=col*(.069+.98*focos)[:,:,None]
 mapas('Darsena',col,-chapa*3+.18*c+.25*d+marca*.4,142+19*c+24*polvo,luz,45-12*polvo)
plataforma()

def parabrisas():
 grid(1024)
 # El arco apantallado refleja la franja de iluminación del interior.
 luz=sat((.63-y)*1.9)
 horizonte=np.exp(-abs(y-.39+.034*np.cos(4*np.pi*x))*39)
 reflejo=sat((np.cos((x+.072*y)*18*np.pi)-.91)*18)*sat((.68-y)*2)
 bisel=sat(1-abs(x-.5)*2.3)
 c=rgb(9+23*luz,22+52*luz,33+63*luz)
 c+=rgb(39,81,97)*(horizonte*.54+.27*reflejo)[:,:,None]*bisel[:,:,None]
 c*=1-.27*sat((abs(x-.5)-.4)*21)[:,:,None]
 mapas('Visor',c,.003*campo(132),30+5*luz,c*.64,96+25*luz)
parabrisas()
