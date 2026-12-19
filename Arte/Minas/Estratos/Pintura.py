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
 im=bpy.data.images.new('T_E9_'+tag,N,H,alpha=False)
 im.colorspace_settings.name='Non-Color' if datos else 'sRGB'
 buf=np.ones((H,N,4),'f');buf[:,:,:3]=sat(a/255)
 im.pixels.foreach_set(buf.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save();im.pack()
def mapas(tag,col,h,r,glow=None):
 guardar(tag+'_Color',col)
 dy,dx=np.gradient(h)
 guardar(tag+'_Normal',127.5+127.5*rgb(-dx,-dy,1)/np.sqrt(1+dx*dx+dy*dy)[:,:,None],True)
 guardar(tag+'_ORM',rgb(255.,r,0.),True)
 if glow is not None:guardar(tag+'_Luz',glow)
def piedra():
 grid(2048,1024)
 a=campo(12,6);b=campo(37,22);c=campo(125,68);d=campo(470,239);e=campo(995,516)
 f=campo(25,13,x+.013*b+.004*c,y+.027*a+.006*d)
 quebrado=sat(1-np.abs(f+.18*b+.08*c)*32)
 canal=sat((a+.34*b+.14*c-.12)*4)
 posa=sat((campo(17,12)+.23*b+.12*c+.085*d-.45)*9)
 mica=sat((e+.41*d-.93)*7)
 g=76+13*a+9*b+6*c+5*d+3*e+30*mica-18*quebrado-16*posa
 # Anillo concéntrico y cicatrices radiales bajo la matriarca.
 X=x*11500-1400-7540;Y=y*4900-2450
 rad=np.sqrt(X*X+Y*Y)+11*b+3*d
 an=np.arctan2(Y,X)
 hilos=sat(1-np.abs(np.sin(rad*.019+1.45*np.sin(14*an)+.2*a))*6)
 radios=sat(1-np.abs(np.sin(7*an+.016*b))*35)
 red=np.maximum(hilos,radios)*sat((1550-rad)/240)*sat((rad-185)/200)*sat(.67+b+.25*c)
 borde=sat((np.abs(Y)-1300+111*a)/440)
 borde=np.maximum(borde,sat((1040-np.abs(Y)+100*b)/235)*sat((x*11500-2250)/560)*sat((6840-x*11500)/590))
 g=(g+red*69)*(1-.34*borde)*.89
 mapas('Piso',rgb(g*.77+12*canal,g*.94+6*canal,g+11-8*canal),3*b+1.1*c+.41*d+.14*e-1.1*quebrado+.6*red,220-61*posa+14*b)
 grid(1024)
 # Detalle repetible en escala de pasos. Valor medio cercano a 0.5 lineal.
 gr=campo(28,25)*13+campo(96,100)*18+campo(355,318)*18+campo(870)*12
 gr+=sat((campo(159,181)+campo(412,410)*.3-.84)*8)*33
 guardar('Polvo',rgb(182+gr,182+gr,182+gr))
 a=campo(6,5);b=campo(16,13);c=campo(61,47);d=campo(137,174);e=campo(507)
 z=y+.08*a+.014*b+.003*c
 v=campo(7,29,x,z)
 franjas=np.sin(z*2*np.pi*17+2.4*b)
 g=69+17*a+10*b+10*v+4*franjas+6*c+4*d+4*e-17*sat((franjas-.86)*9)
 oxido=sat((v+.31*d-.36)*2)
 mapas('Risco',rgb(.74*g+19*oxido,.91*g+7*oxido,g+11),4*v+1.2*franjas+2*c+.53*d+.21*e,172+38*b)
def jardin():
 grid(1024)
 c=campo(100,32);d=campo(360,183);f=campo(32,14)
 # Bandas de tejido. v crece de la raíz a la punta.
 col=np.zeros((H,N,3),'f');em=col.copy()
 for i,(base,top,lit) in enumerate([
 ((31,46,66),(145,108,96),(0,0,0)),((34,25,55),(162,119,224),(77,30,143)),
 ((65,44,53),(222,191,138),(0,0,0)),((15,43,55),(72,201,181),(10,127,109)),
 ((42,36,55),(200,213,206),(14,21,26)),((37,42,59),(104,118,142),(0,0,0)),
 ((28,33,53),(250,152,82),(153,60,16)),((10,50,64),(162,246,219),(34,169,135))]):
  t=sat(y*8-i)
  w=sat(t+.13*f+.07*c)
  g=1+.054*np.sin(x*2*np.pi*22+2*f)+.07*c+.052*d
  if i in [3,7]:g+=.4*sat((d+.51*c-.68)*5)
  sl=slice(i*128,(i+1)*128)
  col[sl]=((1-w[sl,:,None])*np.array(base)+w[sl,:,None]*np.array(top))*g[sl,:,None]
  em[sl]=w[sl,:,None]**2*np.array(lit)*g[sl,:,None]
 mapas('Colonia',col,.42*c+.12*d,142+37*f,em)
def seda():
 grid(1024)
 X=(x-.5)*2;Y=(y-.5)*2
 a=np.arctan2(Y,X)
 r=np.hypot(X,Y)
 rad=a*8+.11*np.sin(5*a)+.041*np.sin(11*a)+.14*r
 forma=r*(1+.04*np.abs(np.sin(rad)))+.011*np.sin(4*a)+.008*np.sin(7*a)
 spoke=sat(1-np.abs(np.sin(rad))*r*56)
 anillos=sat(1-np.abs(np.sin(forma*54))*7)
 rotos=sat(1+3*campo(7,8))
 gotas=sat((campo(270)+.32*campo(110)-.63)*7)
 silk=(.88*spoke+.67*anillos*rotos+.033*rotos)*sat((.999-r)*18)*sat((r-.04)*12)
 silk*=.63+.35*campo(11)+.93*gotas
 guardar('Hilo',rgb(163*silk,214*silk,220*silk))
rng=np.random.default_rng(9008)
piedra();jardin();seda()
