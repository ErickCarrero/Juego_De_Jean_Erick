"""Pintura procedural del observatorio, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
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
 im=bpy.data.images.new('T_FO_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None,metal=0.):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,metal),True)
 if glow is not None:guardar(tag+'_Luz',glow)

rng=np.random.default_rng(58701)
def astillero():
 grid(2048,256)
 out=[[] for _ in range(5)]
 for k,(tinta,r,m) in enumerate([((27,48,67),143,78),((186,182,158),147,44),((193,91,34),133,54),((89,118,132),108,178),((18,28,38),181,8),((168,106,52),121,185),((62,178,184),77,12),((225,138,47),94,25)]):
  a=campo(29,5);b=campo(83,8);c=campo(132,41);d=campo(393,91);e=campo(1777,212)
  sal=sat((a+.43*b+.23*c+.11*d-.58)*3.4)
  chip=sat((c+.51*d+.25*e-.5)*7)*sat((sal+.58*b-.41)*3)
  pincel=campo(44,159)
  edge=sat((.096-np.minimum(y,1-y)+c*.013+d*.01)*27)
  wear=sat((edge+.55*c+.34*d-.7)*6)
  scratches=sat((campo(41,203,x,y+.018*np.sin(x*31))+.29*c+.13*e-1.03)*11)

  tone=7*a+4*b+4*c+3*d+3*e+3*pincel+25*scratches+16*edge-24*sal
  paint=np.maximum(0.,np.array(tinta)+tone[:,:,None])
  desc=sat(wear+.85*chip) if k<6 else 0*chip
  color=paint*(1-desc[:,:,None])+rgb(136+18*b,145+15*b,142+17*b)*desc[:,:,None]
  altura=.41*c+.13*d+.097*e-.81*desc+.38*edge-.26*scratches+.16*pincel
  luz=color*([.08,.073,.07,.047,.09,.025,1.08,1.17][k])
  if k==4:
   costura=sat(1-abs(np.sin((x*68+y*3)*np.pi))*3)*sat(1-abs(np.sin((x*68-y*3)*np.pi))*2.8)
   altura-=costura*.43
   color*=1-.42*costura[:,:,None]
  for dest,val in zip(out,(color,altura,r+13*a+7*c-34*desc,luz,m+(194-m)*desc)):dest.append(val)
 grid(2048)
 mapas('Astillero',*[np.concatenate(q) for q in out])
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
  if k<8:
   rect(.5,.914,.855,.023,gris);rect(.175,.915,.205,.027,agua)
   for i in range(5):rect(.76+i*.037,.92,.020,.036,gold if i==k%5 else hueso)
   for i in range(27):
    rect(.102+.03*i,.095,.009,.037 if i%4==0 else .014,gris)
   if k in (0,4):
    # Eco de barrido con sombras de cavidades y dos coronas de marcas.
    r=np.hypot(x-.41,y-.51);ang=np.arctan2(y-.51,x-.41)
    pintar((r<.339)*np.exp(-np.mod(ang+.6*k,6.283)*2.4),agua)
    for a in [.11,.21,.30,.335]:arco(.41,.51,a,.004,agua)
    pintar((np.abs(r-.301)<.026)*(np.cos(ang*24)>.84),hueso)
    cruz(.41,.51,.344,gris)
    for i in range(8):
     a,b=rng.uniform(.22,.6),rng.uniform(.31,.73)
     punto(a,b,.019,gold);arco(a,b,.032,.003,agua)
    for j in range(16):rect(.85,.25+.034*j,.086 if j%4 else .12,.016,gold if j>11 else agua)
   elif k in (1,3):
    # Isohipsas de una veta y perfil de la broca.
    f=campo(6,5)*.42+campo(14,12)*.06+.52*np.sin(6*x-5*y)
    dentro=(abs(y-.51)<.335)&(abs(x-.5)<.421)
    pintar(dentro&(np.sin(f*22)>.82),agua if k==1 else azul)
    pintar(dentro&(f>.65),gold,.67)
    for i in range(3):
     a,b=rng.uniform(.2,.8),rng.uniform(.28,.68)
     cruz(a,b,.041,hueso);arco(a,b,.069,.005,gold)
   elif k in (2,5):
    for j in range(5):
     f=.28+.098*j+.07*np.sin(11*x+j*.5)+.04*np.cos(22*x+2*j)+.11*x
     pintar((abs(y-f)<.012)&(abs(x-.5)<.39),agua if j%2 else azul)
    pintar((abs(x-.47)<np.minimum(.083,(y-.22)*.34))&(y<.83),gold)
    rect(.47,.809,.28,.092,hueso)
    cruz(.47,.204,.062,gold)
   else:
    for j in range(3):
     h=.246+j*.24
     f=h+.054*np.sin(19*x+j*2)+.096*np.sin(61*x+k)*np.exp(-32*(x-.5)**2)
     pintar((abs(y-f)<.012)&(abs(x-.5)<.4),[agua,hueso,gold][j])
  if k==8:
   r=np.hypot(x-.5,y-.5)
   arco(.5,.5,.41,.012,gris)
   arco(.5,.5,.36,.026,gold,1.*(y>.43))
   for j in range(3):
    pintar((abs(y-.18-.115*j-.64*abs(x-.5))<.028)&(abs(x-.5)<.254),hueso if j else gold)
   rect(.5,.645,.072,.225,agua)
  if k==9:
   pintar(((x*6-y)%1<.5)&(abs(y-.5)<.405),gold)
  if k==10:
   for v in [-1,1]:
    pintar((abs(y-.5-v*.23)<.045)&(abs(x-.5)<.35),agua)
   arco(.5,.5,.32,.036,hueso)
  if k==11:
   r=np.hypot(x-.5,y-.5);a=np.arctan2(y-.5,x-.5)
   arco(.5,.5,.414,.012,hueso)
   pintar((abs(r-.319)<.062)&(np.sin(a*32)>.03),agua)
   pintar((abs(y-x*.72-.141)<.022)&(x>.415)&(r<.345),gold)
   punto(.5,.5,.059,hueso)
  if k>12:
   # Placas antideslizantes con troquelado, uniones y polvo junto a los pernos.
   t[:]=[32,51,67]
   for j in range(6):
    px=.17+.132*j
    rect(px,.5,.035,.63,(21,34,45));rect(px-.016,.5,.008,.59,(71,92,99))
   for j in [-1,1]:
    rect(.5,.5+j*.406,.75,.018,gris)
    for i in [-1,1]:
     punto(.5+i*.389,.5+j*.34,.024,(9,16,20))
     punto(.5+i*.389,.5+j*.34,.015,(106,125,130))
   if k==13:
    for j in [-1,1]:
     pintar((abs(y-.44-.12*j-.84*abs(x-.5))<.021)&(abs(x-.5)<.124),gold,.69)
   t*=1+(.09*campo(6)+.07*campo(73,149)+.035*campo(222))[:,:,None]
  if k==12:
   for j in range(14):rect(.5,.11+.06*j,.83,.036,gris)
   for j in range(4):rect(.20+.18*j,.5,.023,.92,(12,21,29))
  t*=1.+(.034*campo(385,318)+.06*np.sin(y*530))[:,:,None]
  gy,gx=divmod(k,4)
  idx=np.s_[gy*512:gy*512+512,gx*512:gx*512+512]
  img[idx]=t
  glow[idx]=t*(.89 if k<8 else .65 if k in [10,11] else .085)
 grid(2048)
 mapas('Lectura',img,np.zeros_like(x),155+64*(y>=.5)+7*campo(13),glow)
astillero()
lectura()
