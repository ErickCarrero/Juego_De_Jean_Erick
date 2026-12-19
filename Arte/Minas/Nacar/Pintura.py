"""Pintura procedural de la Gruta, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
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
 im=bpy.data.images.new('T_NC_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,0.),True)
 if glow is not None:guardar(tag+'_Luz',glow)

rng=np.random.default_rng(50119)
def basalto(k,piso):
 grid(2048)
 a=campo(6,6 if piso else 11)
 b=campo(15,15 if piso else 38)
 c=campo(43,43 if piso else 104)
 d=campo(167,167 if piso else 267)
 e=campo(670,691)
 f=campo(14,11 if piso else 20,x+.032*a+.008*c+.003*d,y+.014*b+.009*c+.002*d)
 g=campo(24,19 if piso else 35,x+.012*b+.004*c,y+.015*a+.005*d)
 fisura=sat(1-np.abs(f+.16*g)*28)*sat(.42+1.6*b)
 fallas=sat((abs(g+.09*d)-.59)*4)*sat(.18+1.5*f)
 labio=sat(1-np.abs(f+.16*g-.066)*20)*sat(.42+1.6*b)
 moteado=sat((d+.64*e-.89)*6)
 estrato=np.sin(6.283*(x*2+21*y)+6*a+1.4*b+.68*c+.18*d)
 curso=campo(5,4,x+.035*a,y+.051*b+.018*c)
 nacar=sat((curso+.3*c+.12*d-.24)*2.4)
 luz=sat((nacar+.38*e-.94)*6)*sat(.28+g)
 v=9*a+8*b+5*c+3.2*d+2.4*e+17*moteado-21*fisura+8*labio+7*fallas
 if piso:
  base=72+v+5*g+2*estrato
  col=rgb(.97*base,base*1.11+11*nacar,base*1.31+12*nacar)
  em=rgb(6+v*.05,12+v*.10+5*nacar,21+v*.14+7*nacar)
 else:
  base=52+v+7*estrato-5*(estrato>.85)
  col=rgb(base*.72+16*nacar,base*1.07+26*nacar,base*1.51+12*nacar)
  em=rgb(8+v*.09,15+v*.2+8*nacar,28+v*.25+11*nacar)
 h=8*a+5*b+1.8*c+.8*d+.28*e+1.5*fallas-2.35*fisura+.38*moteado+estrato
 em+=rgb(4*luz,22*luz,28*luz)
 mapas(k,col,h*.61 if piso else h,146+17*b+12*c+18*fisura-42*nacar,em)
def atlas():
 grid(2048,256)
 colors=[];altura=[];rough=[];luz=[]
 for i in range(8):
  a=campo(17,4);b=campo(48,9);c=campo(136,21);d=campo(550,88);e=campo(1306,189)
  p=(8*a+6*b+4*c+3*d+2*e)
  falla=sat(1-np.abs(campo(55,6,x+.0017*b+.0008*d,y+.031*a+.012*c)+.16*c)*22)*sat(.4+b*1.8)
  veta=np.sin(x*464.96+2*a+1.7*b+.7*c+.2*d)
  t=(y-.055)/.89
  h=.91*c+.45*d+.18*e+.6*veta-1.9*falla
  if i in (0,1):
   sal=sat((a+.35*b+.23*c+.16*d-.38)*4.3)
   poro=sat((e+.55*d-.91)*9)
   s=178+p+5*veta-54*falla+23*sal-21*poro
   s*=.71 if i else 1.
   col=rgb(s*1.10,s*.93,s*.77+19*sal)
   em=rgb(s*.19,s*.174,s*.166+9*sal)
   h+=.42*veta-poro
   r=161+19*a+17*b-21*sal
  if i in (2,3,7):
   radial=np.sin(x*188.496+1.1*a+.5*b+.2*c)
   if i==2:
    mote=sat((campo(58,12)+.22*a+.06*d-.59)*9)
    edge=np.exp(-np.abs(t-.04)*10)
    cerco=sat(1-abs(campo(26,6)+.17*c)*12)*sat(b+.08)
    s=56+p+6*veta+36*edge
    col=rgb(.93*s+38*mote,s*.83+54*edge,s*1.55+75*mote)
    em=rgb(18+39*mote+52*edge,18+76*mote+134*edge+72*cerco,48+104*mote+152*edge+65*cerco)
    h+=1.7*mote
   else:
    brillo=142+53*radial+16*veta+p+43*sat((t-.7)*4)
    em=rgb(.35*brillo,1.18*brillo,brillo*1.1) if i==3 else rgb(.87*brillo,.59*brillo,brillo*1.3)
    col=em*.75
    h+=2.4*radial
   r=91+17*c
  if i==4:
   s=75+p+13*veta-27*falla
   col=rgb(.7*s,s*1.1,1.2*s)
   em=rgb(s*.12,s*.41,s*.62)
   r=136+13*b+21*veta
  if i==5:
   s=178+p+35*veta+38*y
   em=rgb(.39*s,1.07*s,1.03*s)
   col=em*.67;r=74+23*a
  if i==6:
   s=21+p*.51
   col=rgb(s*.63,s*.73,s*1.51)
   em=rgb(.2*s,.43*s,.84*s)
   r=110+11*b
  colors.append(col);altura.append(h);luz.append(em);rough.append(r)
 grid(2048)
 mapas('Fosil',*[np.concatenate(f) for f in (colors,altura,rough,luz)])
basalto('Risco',False)
basalto('Laja',True)
atlas()

def marfil():
 grid(2048)
 a=campo(6);b=campo(19);c=campo(43);d=campo(140);e=campo(674)
 f=campo(14,18,x+.026*b+.006*c+.003*d,y+.013*a+.006*c)
 sal=sat((a+.47*b+.22*c+.13*d-.3)*3.1)
 falla=sat(1-np.abs(f+.07*d)*58)*sat(.22+b*1.6)
 poro=sat((d+.62*e-.87)*5)
 s=161+13*a+9*b+6*c+4*d+3*e+18*sal-63*falla-28*poro
 mapas('Marfil',rgb(s*1.09,s*.91+8*sal,s*.71+28*sal),5*a+3*b+1.8*c+.69*d+.21*e-2*falla-1.1*poro,153+12*a+16*c-37*sal,rgb(.32*s,.27*s,.25*s+18*sal))
marfil()

def velo():
 grid(2048,256)
 u=2*x-1;v=(y-.5)/.445
 d=u*u+v*v
 burbuja=np.exp(-d*47)+.33*np.exp(-d*7)
 a=campo(16,7);b=campo(54,27)
 nube=np.exp(-d*4.8)*(.88+.13*a+.06*b)
 recorte=sat((.97-d)*9)
 grumo=nube*(.72+.42*a+.19*b)
 rayos=np.exp(-(u-.28*v)**2*5-v*v*3)*(.64+.26*campo(17,1,x-.14*y)+.14*a)
 tintas=[([39,143,147],nube),([110,62,182],nube),([179,255,232],burbuja),([109,204,212],grumo),([51,119,157],rayos)]
 grid(2048)
 guardar('Velo_Luz',np.concatenate([(recorte*mask)[:,:,None]*c for c,mask in tintas]+[np.zeros((768,2048,3),'f')]))
velo()
