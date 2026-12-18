"""Blender 5.3 -b -P Ferrocarril.py -- repositorio destino_nuevo"""
import sys
from pathlib import Path
repo,dst=sys.argv[-2:]
base=Path(repo)/'Arte/Minas'
src=(base/'Minas.py').read_text(encoding='utf-8-sig')
D=Path(dst)
D.mkdir(exist_ok=False,parents=True)
exec(src[src.index('import bpy'):src.index('D = Path')])
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
solo_gruta=solo_pozo=False
mat=bpy.data.materials.new('M_Minas')
mat.use_nodes=True
nt=mat.node_tree
for tex,socket in [('Color','Base Color'),('Luz','Emission Color')]:
 node=nt.nodes.new('ShaderNodeTexImage')
 node.image=bpy.data.images.load(str(base/('T_Minas_'+tex+'.png')))
 node.image.pack()
 nt.links.new(node.outputs[0],nt.nodes.get('Principled BSDF').inputs[socket])
exec(src[src.index('verts = [];'):src.index('XFondo, XBajada')])
random.seed(7301)
deg=math.degrees
def beam(a,b,w,h,c):
 a,b=V(a),V(b)
 d=b-a
 with con(T((a+b)/2,deg(math.atan2(d.y,d.x)),deg(math.atan2(d.z,math.hypot(d.x,d.y))))):
  box((0,0,0),(d.length+1,w,h),c)
def road(path,span=140):
 # Unir los dos perfiles en las curvas usando la bisectriz de cada junta.
 p=list(map(V,path))
 left=[]
 for i in range(len(p)):
  d=p[min(i+1,len(p)-1)]-p[max(0,i-1)]
  left.append(V((-d.y,d.x,0)).normalized()*span*.5)
 for i,(a,b) in enumerate(zip(p,p[1:])):
  d=b-a
  for side in (-1,1):
   u=a+left[i]*side;v=b+left[i+1]*side
   for z,w,h,c in [(5,13,6,4),(10,8,5,5)]:
    up=V((0,0,z))
    beam(u+up,v+up,w,h,c)
  count=max(1,round(d.length/96))
  for j in range(count):
   pos=a+d*((j+.5)/count)
   with con(T(pos,deg(math.atan2(d.y,d.x)),deg(math.atan2(d.z,math.hypot(d.x,d.y))))):
    box((0,0,2),(23,span+51,6),6 if j%5 else 0)
    for s in (-1,1): box((0,s*span*.5,5),(17,28,5),5)
def polar(i,r,z):
 a=i*pi/12
 return V((8450-r*cos(a),-r*sin(a),z))
def gal(k,x,y,h):
 a=k*pi/12+.035
 return polar(k+.035*12/pi,5270+x,h-300*(k-1))+V((-sin(a)*y,cos(a)*y,0))
# Eje libre de la rotura de cuarentena. Las dos ruedas cruzan a Y=±70.
road([(-160+1980*t,568.406*(1-t*t*(3-2*t)),3) for t in (i/13 for i in range(14))]+[(4050,0,3)])
# Apartadero de expediciones junto a la rampa.
road([(-4400,205,-2),(-3950,205,-2),(-3650,263,-2),(-3460,390,-2),(-3080,787,-2),(-2820,933,-2),(-2530,976,-2),(-2100,989,-2)],114)
# Línea muerta de carga sobre la sima, con un desvío hacia la bajada.
road([(4050,0,3),(10800,0,3)])
road([(3000,0,3),(3410,33,4),(3770,-394,4),(4000,-845,2),(4100,-1170,1)])
for i in range(12):
 z=-300*max(0,i-1)
 road([polar(i,4500,z),polar(i+.30,4500,z),polar(i+1,4500,z-300*(0<i<11))])
road([(12950,0,-2997),(14670,0,-2997)])
road([(12950,-1140,-2998),(12950,-650,-2996),(13130,-260,-2996),(13600,0,-2996)])
road([(13370,0,-2995),(13630,242,-2997),(13880,366,-2997),(14440,366,-2997)])
for k in (5,8,10):
 road([gal(k,-780,0,3),gal(k,-180,0,3),gal(k,300,158,3),gal(k,1100,158,3)])
for level in range(3):
 p=lambda i:polar(i,4580-110*level,-3980-level*1880+300*sin(i*pi/4+level))
 for i in range(24):
  if i not in (3,4,16) or level==1:road([p(i),p(i+1)],108)
for z in (1740,3620):
 road([polar(i,4860,z) for i in range(3,20)],108)
def bajo(i,n):
 return -3980-n*1880+150*(sin(i*pi/4+n)+sin((i+1)*pi/4+n))
for line in [[(3.15,-600,4230),(7.5,1740,4800),(3.5,3620,4800)],[(7.15,-1800,4230),(2.5,bajo(2,0),4500),(7.5,bajo(7,1),4400),(2.5,bajo(2,2),4300)]]:
 for idx,(u,z,rad) in enumerate(line):
  road([polar(u,2550,z),polar(u,rad,z)],108)
  if idx:
   t,h,_=line[idx-1]
   radius=2760 if idx==2 else 3390
   m=math.asin(231/radius)*12/pi*(1 if u>t else -1)
   road([polar(t+m+(u-t-2*m)*j/20,radius,h+(z-h)*j/20) for j in range(21)],108)
# Empalme con el corte de Boca.py en X=-8530, interpolado en el tercer tramo de Colonia.
def inicio(i):
 t=i/29
 return V((-9360+400*i,650+1700*(1-t*t*(3-2*t))+280*sin(2*pi*t),3))
corte=inicio(2).lerp(inicio(3),30/400)
road([corte,inicio(1),inicio(0),(-12350,2350,3)])
save('Carriles',False)
# Galería de entrada siguiendo el eje curvo de Colonia.track.
def track(x):
 if x<-8950:return 2350
 t=(x+9360)/11600
 return 650+1700*(1-t*t*(3-2*t))+280*sin(2*pi*t)
def arch(x,r):
 y=track(x)
 return [V((x,y-r,0))]+[V((x,y-r*cos(i*pi/10),303+r*.8*sin(i*pi/10))) for i in range(11)]+[V((x,y+r,0))]
def tunnel(x0,x1,center=False):
 global track
 old=track
 if center:track=lambda x:0
 n=round((x1-x0)/340)
 r=296 if center else 420
 for j in range(n+1):
  x=x0+(x1-x0)*j/n
  y=track(x)
  a=arch(x,r)
  for i,(p,q) in enumerate(zip(a,a[1:])):
   beam(p,q,34,30,4 if i%3 else 3)
   beam(p+V((19,0,0)),q+V((19,0,0)),8,36,5)
  for s in (-1,1):
   box((x,y+s*r,56),(67,65,128),5)
   box((x,y+s*r,110),(71,69,40),9)
   box((x,y+s*(r-19),237),(29,15,111),14 if j%3 else 10)
  if j==n:break
  xn=x0+(x1-x0)*(j+1)/n
  b=arch(xn,r+21)
  aa=arch(x,r+21)
  for i in range(12):
   if center and (i<3 or i>8):continue
   face([aa[i],aa[i+1],b[i+1],b[i]],0 if i%3 else 5)
   if center:face([aa[i],b[i],b[i+1],aa[i+1]],0 if i%3 else 5)
  for i in (1,4,8,11):rod(a[i],arch(xn,r)[i],10,7 if i==1 else 5)
 track=old
# El revestimiento entra en la montaña y apoya sobre un piso continuo.
tunnel(-12480,-8970)
box((-11025,2350,-55),(2890,940,110),0)
box((-12455,2350,336),(56,933,805),0)
for s in (-1,1):
 box((-10720,2350+s*437,131),(3490,34,368),0)
 box((-8960,2350+s*465,165),(120,128,360),4)
 box((-8890,2350+s*465,120),(21,136,109),9)
 box((-8890,2350+s*465,275),(24,38,117),14)
 box((-12240,2350+s*86,61),(53,46,122),5)
 beam((-12240,2350+s*86,106),(-12390,2350+s*86,8),29,30,4)
box((-12209,2350,109),(38,314,48),9)
for y in range(2020,2700,110):box((-12412,y,291),(26,37,603),5)
for z in (130,370,522):box((-12385,2350,z),(31,795,32),4)
for y in (2180,2520):box((-12360,y,380),(22,63,18),15)
# Dovelas de acero empotradas en el borde irregular del corte.
for j in range(12):
 rings=[]
 for x in (-9400,-8940):
  a=arch(x,430);b=arch(x,545)
  rings.append([a[j],b[j],b[j+1],a[j+1]])
 loft(rings,4 if j%2 else 5)
for x in (-10200,-11600):
 box((x,2350,601),(86,238,33),5)
 box((x,2350,577),(66,201,18),14)
# Viaducto de celosía, vía central y paso de servicio.
box((7730,0,-38),(6260,630,76),0)
for s in (-1,1):
 box((7730,s*304,-82),(6260,36,178),5)
 box((7730,s*291,2),(6260,18,5),9)
 for z in (46,97):rod((4610,s*296,z),(10850,s*296,z),6,3)
 for i in range(20):
  x=4610+312*i
  box((x,s*296,53),(15,17,114),4)
  beam((x,s*310,-165),(x+156,s*310,-352),22,23,4)
  beam((x+156,s*310,-352),(x+312,s*310,-165),22,23,4)
  if i%3==0:box((x,s*296,119),(24,26,42),14)
 box((7730,s*310,-353),(6250,34,36),5)
box((10815,0,58),(50,608,117),9)
tunnel(4830,7340,True)
save('Socavon')
# Tolva móvil en centímetros. Se reutilizan los ejes y ruedas animados de Forja.
box((0,0,39),(146,101,11),5)
box((0,0,47),(138,92,6),0)
for s in (-1,1):
 with con(T((0,s*51,64),roll=-s*10)):
  box((0,0,0),(145,5,40),8)
  box((0,s*3,4),(138,3,8),3)
  box((0,0,21),(153,8,6),5)
  for x in (-66,-27,27,66):
   box((x,s*4,0),(6,4,41),4)
   for z in (-12,13):rod((x,s*6,z),(x,s*9,z),2,5,6)
 with con(T((s*69,0,64),pitch=s*10)):
  box((0,0,0),(6,106,40),8)
  box((0,0,21),(8,119,6),5)
  box((s*4,0,0),(5,53,17),0)
  box((s*7,0,0),(3,44,6),14)
 rod((-67,41*s,72),(-91,41*s,92),4,5,8)
rod((-91,-46,92),(-91,46,92),5,4,12)
save('VagonExpedicion',False)
def wagon(p,yaw,mode):
 with con(T(p,yaw)):
  trim=8 if mode=='uso' else 4
  box((0,0,69),(208,126,19),0)
  box((0,0,83),(181,116,10),5)
  for s in (-1,1):
   rod((s*71,-89,42),(s*71,89,42),7,5)
   for t in (-1,1):
    with con(T((s*71,t*70,42),roll=90)):
     disc((0,0,0),30,16,0,16)
     disc((0,0,t*8),33,4,5,16)
     disc((0,0,-t*9),21,5,4,12)
     disc((0,0,-t*14),10,8,5,8)
   with con(T((0,s*65,128),roll=-s*13)):
    box((0,0,0),(213,7,98),trim)
    box((0,s*5,15),(204,4,17),9 if mode!='uso' else 10)
    box((0,s*3,48),(226,13,11),5)
    for x in (-97,-48,48,97):
     box((x,s*6,0),(9,9,98),5)
     for z in (-35,32):rod((x,s*9,z),(x,s*15,z),3,3,6)
   with con(T((s*99,0,128),pitch=s*12)):
    box((0,0,0),(8,133,97),trim)
    box((0,0,47),(11,159,11),5)
    box((s*7,0,0),(8,65,16),10 if mode=='uso' else 9)
   box((s*117,0,64),(34,23,16),5)
  if mode=='uso':
   for s in (-1,1):box((s*53,0,93),(85,111,7),6)
  if mode in ('mena','roca'):
   for x in range(-73,74,37):
    for y in (-35,0,35):
     roca((x,y,164+random.uniform(-7,6)),random.uniform(25,35),random.choice([0,1]),.92,6,4)
   if mode=='mena':
    for i in range(13):
     with con(T((random.uniform(-75,75),random.uniform(-39,39),166),random.randint(0,360),random.randint(-33,33))):
      lathe((0,0,0),[(13,0),(16,46),(1,random.randint(57,102))],11 if i%4 else 10,5,.17)
for x,mode in [(-11920,'roca'),(-11570,'vacio'),(-10450,'mena'),(-6230,'uso'),(-5160,'roca'),(-4840,'mena')]:
 wagon((x,track(x),2),deg(math.atan((track(x+10)-track(x-10))/20)),mode)
for x,mode in [(5300,'uso'),(7650,'vacio'),(9960,'mena'),(10310,'roca')]:
 wagon((x,0,3),0,mode)
for k,mode in [(5,'uso'),(8,'mena'),(10,'roca')]:
 wagon(gal(k,730,158,3),k*15+182,mode)
wagon((14100,366,-2997),0,'uso')
save('Tolvas')
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.ops.object.camera_add(location=(-6280,-track(-6680)+135,200))
cam=sc.camera=bpy.context.object
cam.data.clip_end=60000
cam.data.lens=24
sc.render.engine='BLENDER_WORKBENCH'
sc.display.shading.color_type='TEXTURE'
sc.display.shading.show_cavity=True
nt.nodes.active=next(n for n in nt.nodes if n.type=='TEX_IMAGE')
sc.render.resolution_x=860;sc.render.resolution_y=490
for ob in sc.objects:
 if ob.type=='MESH':ob.hide_render=ob.name=='SM_M_VagonExpedicion'
for name,eye,look in [('Vagon',(-220,-200,156),(0,0,58)),('Puente',(4390,140,182),(6620,0,105)),('Tunel',(-7990,-2130,224),(-9940,-2350,240))]:
 for ob in sc.objects:
  if ob.type=='MESH':ob.hide_render=(ob.name=='SM_M_VagonExpedicion')!=(name=='Vagon')
 cam.location=eye
 cam.rotation_euler=(V(look)-V(eye)).to_track_quat('-Z','Y').to_euler()
 sc.render.filepath=str(D/(name+'.png'))
 bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Ferrocarril.blend'),compress=True)
