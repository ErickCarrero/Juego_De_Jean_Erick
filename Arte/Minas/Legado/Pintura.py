"""Pintura procedural de la Sima, ejecutada dentro de Blender. PBR lineal salvo Color y Luz."""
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
 im=bpy.data.images.new('T_V9_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None,metal=0.):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,metal),True)
 if glow is not None:guardar(tag+'_Luz',glow)

rng=np.random.default_rng(6551)
def veta(tag,cielo):
 grid(1024)
 a=campo(5,6);b=campo(12,16);c=campo(58,57);d=campo(173,171);e=campo(615)
 f=y+.066*a+.014*b+.0031*c+.0012*d
 estrato=campo(5,28,x,f)
 veta=campo(8,75,x,f)
 fractura=sat(1-np.abs(campo(8,4,x+.025*a+.004*c,y)+.047*b+.009*d)*25)
 huella=sat((estrato+.39*veta+.3*c+.1*d-.46)*6)
 corte=sat((np.sin(6.283185*14*f+1.9*b)+.09*c-.87)*9)
 sal=sat((e+.36*d+.19*b-.82)*9)
 g=15*a+9*b+6*c+4*d+4*e+14*estrato+6*veta+14*sal-27*fractura-12*corte
 if cielo:
  col=rgb(148+g*.8+huella*27,91+g*.72+huella*28,66+g*.61+huella*28)
 else:
  col=rgb(41+.48*g+huella*14,62+.58*g+huella*14,78+.62*g+huella*12)
 mapas(tag,col,4.5*estrato+1.8*veta+1.3*c+.51*d+.21*e-2.1*fractura-1.3*corte,195+27*b-39*sal,col*(.48 if cielo else .64))
veta('Cantera',True)
veta('Estria',False)
def plaza():
 grid(2048)
 a=campo(13);b=campo(29);c=campo(147);d=campo(538);e=campo(1397)
 X=x*11800-9600;Y=(.5-y)*9600
 # Transformar el pigmento de la explanada sin perder la sombra pintada de las casetas.
 im=bpy.data.images.load(str(D.parent/'T_Explanada.png'))
 im.colorspace_settings.name='Non-Color'
 im.scale(N,H)
 raw=np.empty(N*H*4,'f');im.pixels.foreach_get(raw)
 fondo=raw.reshape(H,N,4)[:,:,:3]*255
 r=np.hypot(X+6000,Y)
 arena=sat((campo(23,21,x+.01*c,y)+.45*c+.12*d-.21)*5)
 seca=sat((e+.37*d-.88)*13)
 # Áreas compactadas, huellas de orugas, arenisca descubierta junto al atraque.
 surco=np.abs(np.abs(Y-420*np.sin(X/1690)-X*.105)-157)
 marca=sat((56-surco)/13)*sat((X+5030)/460)*sat((-X+940)/440)*sat(.68+.67*b+.24*d)
 diente=sat((np.cos(X*.162+surco*.037)-.02)*9)
 anillo=sat(1-np.abs(r-1720-6*c)/65)*sat(.51+b)
 junta=sat(1-np.abs(campo(36,29,x+.009*b+.002*c,y+.012*a+.0015*d))*16)*sat(a+.41)
 h=1.17*c+.47*d+.21*e+.48*arena-1.25*marca*diente-1.6*junta
 g=6*a+7*b+6*c+5*d+5*e-10*arena+24*seca-29*junta-28*anillo-26*marca*(.44+.56*diente)
 col=fondo*rgb(1.01,.91,.8)+g[:,:,None]
 mapas('Patio',col,h,201+14*b+21*arena-51*marca,col*.47)
plaza()
def chapa():
 grid(1024)
 a=campo(9,11);b=campo(33);c=campo(139);d=campo(404);e=campo(975)
 # Planchas de 2.4 m con registro de servicio, remaches y pintura desprendida.
 X=np.abs(x-.5);Y=np.abs(y-.5)
 k=np.maximum(np.maximum(X,Y),(.92*X+Y+.009)*.53)
 def linea(r,w):return sat(1-np.abs(k-r)/w)
 junta=linea(.499,.009)+.64*linea(.451,.005)
 pliegue=linea(.484,.008)+linea(.442,.005)
 radial=np.hypot(X-.402,Y-.402)
 tornillo=sat((.023-radial)*350)
 aro=sat(1-np.abs(radial-.024)*300)
 panel=sat((.405-X)*500)*sat((.302-Y)*500)
 rombos=sat((np.sin((x+y)*94.2478)*np.sin((x-y)*94.2478)-.38)*6)*panel
 ox=sat((.46*a+.46*b+.32*c+.25*d+.35*junta+.49*aro-.49)*10)
 trazo=sat(1-np.abs(Y-.357)*115)*sat((.32-X)*33)*sat(.7+b+.5*c)
 g=100+9*a+6*b+4*c+4*d+4*e-31*junta+18*pliegue-41*aro+28*tornillo+8*rombos-8*panel
 col=rgb(.81*g+47*ox+85*trazo,g-27*ox+34*trazo,1.09*g-55*ox-38*trazo)
 mapas('Cubierta',col,1.1*pliegue-3*junta+2*tornillo-2*aro+.47*rombos+.25*d+.13*e,139+56*ox+24*a,col*.59,142-98*ox)
chapa()
def taller():
 grid(2048)
 a=campo(22,27);b=campo(49,68);c=campo(151,132);d=campo(556,467);e=campo(1198,925)
 col=np.empty((N,N,3),'f');luz=col.copy()
 metal=np.zeros_like(x);t=y*8%1
 canto=sat((np.abs(t-.5)-.35)*14)
 g=1+.081*a+.075*b+.061*c+.064*d+.039*e+.22*canto
 desc=sat((.48*a+.58*b+.34*c+.36*d+.28*canto-.72)*12)
 for i,(base,brillo,m) in enumerate([
 ((32,39,48),(0,0,0),98),((152,72,39),(0,0,0),105),((216,131,38),(0,0,0),72),
 ((101,130,144),(0,0,0),162),((244,197,111),(251,161,47),0),((79,195,187),(53,214,204),0),
 ((154,113,230),(98,40,213),24),((234,214,167),(0,0,0),72)]):
  sl=slice(i*256,(i+1)*256)
  col[sl]=np.array(base)*g[sl,:,None]
  if m>32:col[sl]=col[sl]*(1-.78*desc[sl,:,None])+desc[sl,:,None]*np.array([65,44,35])
  luz[sl]=np.array(brillo)*(.63+.37*np.sin(np.pi*t[sl,:,None]))+.43*col[sl]
  metal[sl]=m*(1-.66*desc[sl])
 mapas('Maquina',col,.52*c+.34*d+.11*e-.91*desc+.56*canto,131+24*a+67*desc,luz,metal)
taller()
