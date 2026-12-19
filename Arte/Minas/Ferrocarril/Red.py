"""Vía en centímetros: el mismo eje alimenta la malla y el guiado del vagón."""
from mathutils.bvhtree import BVHTree
with bpy.data.libraries.load(str(base/'Minas.blend')) as (src0,out):
 out.objects=['SM_M_'+k for k in ('Pozo','Explanada','Cueva','Gruta','Colonia')]
pisos=[]
for o in out.objects:
 m=o.data
 delta=V((12500,0,-3000)) if o.name in ('SM_M_Cueva','SM_M_Gruta') else V((0,0,0))
 pisos.append(BVHTree.FromPolygons([v.co+delta for v in m.vertices],[list(f.vertices) for f in m.polygons]))
def apoyo(p):
 # Buscar sólo el nivel de la vía. Ignorar el techo y los objetos elevados.
 x,y,z=p
 h=z
 for tree in pisos:
  pt,n,_,_=tree.ray_cast(V((x,-y,z+58)),V((0,0,-1)),116)
  if pt and abs(n.z)>.69:h=max(h,pt.z)
 return h
def bez(a,b,c,d,n=10):
 return [V(a)*(1-t)**3+V(b)*3*t*(1-t)**2+V(c)*3*t*t*(1-t)+V(d)*t**3 for t in (i/n for i in range(n+1))]
red=[];agujas=[]
def rama(p,idx=-1,modo=0,span=140):
 p=list(map(V,p))
 red.append((idx,modo,p,span))
def cambio(palanca,recto,curvo):
 i=len(agujas)
 assert (V(recto[0])-V(curvo[0])).length<.1
 agujas.append(V(palanca))
 rama(recto,i,0);rama(curvo,i,1)
# Un solo acceso por la vía original de Colonia.
rama(bez((-160,568.406,3),(180,568,3),(240,479,1),(630,410,1)))
rama(bez((630,410,1),(1090,329,1),(1250,0,1),(1830,0,1))+[(2890,0,1)])
cambio((2860,184,0),[(2890,0,1),(3910,0,1)],bez((2890,0,1),(3460,0,1),(3938,-360,1),(4025,-824,1)))
rama([(3910,0,1),(10800,0,1)])
# Mesetas de las galerías y desvíos con tangente de entrada compartida.
p=[V((4025,-824,1))]
for i in range(1,12):
 z=-300*max(0,i-1)
 a=polar(i,4500,z);b=polar(i+.30,4500,z)
 if i in (3,7):
  p.append(a);rama(p)
  u=(b-a).normalized()
  # Abertura en la baranda interior. Curva tangente al eje del puente.
  cambio(polar(i,4710,z),[a,b],bez(a,a+u*182,polar(i+.15,4360,z),polar(i+.15,4100,z)))
  p=[b]
 elif i in (5,8,10):
  p.append(a);rama(p)
  u=(b-a).normalized()
  destino=gal(i,-340,48,0)
  cambio(a+u*56+(polar(i,4300,z)-a),[a,b],bez(a,a+u*183,gal(i,-565,0,0),destino))
  rama([destino,gal(i,0,116,0),gal(i,300,158,0),gal(i,1100,158,0)])
  p=[b]
 else:p.extend([a,b])
p.extend(bez(p[-1],(12950,-330,-3000),(13090,0,-3000),(13300,0,-3000))[1:])
rama(p)
cambio((13295,-186,-3000),[(13300,0,-3000),(13895,0,-3000)],bez((13300,0,-3000),(13585,0,-3000),(13590,366,-3000),(13895,366,-3000)))
rama([(13895,0,-3000),(14670,0,-3000)])
rama([(13895,366,-3000),(14440,366,-3000)])
# Las pasarelas son cuerdas, no circunferencias. Partir cada anillo
# en su meseta y formar la curva en la propia unión de las dos losas.
def bajo(i,n):
 return -3980-n*1880+150*(sin(i*pi/4+n)+sin((i+1)*pi/4+n))
puentes=[]
for line in [[(3.15,-600,4100),(7.5,1740,4860),(3.5,3620,4860)],[(7.15,-1800,4100),(2.5,bajo(2,0),4580),(7.5,bajo(7,1),4470),(2.5,bajo(2,2),4360)]]:
 for idx,(u,z,rad) in enumerate(line):
  entrada=polar(u,rad,z)
  if idx:
   nivel=idx-1
   def punto(i):
    return polar(i,rad,z if z>0 else -3980-nivel*1880+300*sin(i*pi/4+nivel))
   k=int(u)
   a,b=punto(k),punto(k+1)
   centro=a.lerp(b,.5)
   entrada=polar(u,rad*cos(pi/24)-305,z)
   # Entrando desde el radio se elige el sentido de la vuelta.
   izq,der=centro.lerp(a,.53),centro.lerp(b,.53)
   cambio(entrada+polar(u+.21,rad-330,z)-polar(u,rad-330,z),
    bez(entrada,entrada.lerp(centro,.58),centro.lerp(izq,.42),izq),
    bez(entrada,entrada.lerp(centro,.58),centro.lerp(der,.42),der))
   if z>0:
    rama([izq]+[punto(j) for j in range(k,2,-1)])
    rama([der]+[punto(j) for j in range(k+1,20)])
   elif nivel==1:
    rama([der]+[punto(j) for j in range(k+1,k+25)]+[izq])
   else:
    rama([der,b])
    rama([izq]+[punto(j) for j in range(k,-20,-1)])
    puentes.append((punto(16),punto(17)))
  # Dos curvas enfrentadas sobre cada descanso. La aguja permite
  # quedarse en el anillo o continuar por la rampa siguiente.
  if idx==0:
   rama([entrada,polar(u,3690,z)])
  if idx:
   t,h,_=line[idx-1]
   radius=2760 if idx==2 else 3390
   m=math.asin(231/radius)*12/pi*(1 if u>t else -1)
   tramo=[polar(t+m+(u-t-2*m)*j/20,radius,h+(z-h)*j/20) for j in range(21)]
   def codo(i,altura,fin,r):
    c=polar(i,radius,altura)
    origen=polar(i,r,altura)
    return bez(origen,origen.lerp(c,.6),c.lerp(fin,.45),fin)
   rama(tramo)
   if idx==1:rama(codo(t,h,tramo[0],3690))
   elif idx==2:
    rama(codo(t,h,tramo[0],3060))
   else:
    cambio(polar(t+.22,3140,h),[polar(t,3060,h),polar(t,3690,h)],codo(t,h,tramo[0],3060))
   if idx==len(line)-1:
    rama(codo(u,z,tramo[-1],radius+300))
    rama([polar(u,radius+300,z),entrada])
   elif idx==1:
    curva=codo(u,z,tramo[-1],3060)[::-1]
    # Mando en el borde de llegada, antes de entrar en la aguja.
    mando=tramo[-1].lerp(tramo[-2],.65)
    mando+=(mando-V((8450,0,mando.z))).normalized()*148
    cambio(mando,codo(u,z,tramo[-1],3690)[::-1],curva)
    rama([polar(u,3690,z),entrada])
   else:
    rama(codo(u,z,tramo[-1],3060))
    rama([polar(u,3690,z),entrada])
def inicio(i):
 t=i/29
 return V((-9360+400*i,650+1700*(1-t*t*(3-2*t))+280*sin(2*pi*t),3))
corte=inicio(2).lerp(inicio(3),30/400)
rama([corte,inicio(1),inicio(0),(-12350,2350,3)])
# Durante el trazado se comparten las secciones de ambos lados del empalme.
direcciones={}
def clave(v):return tuple(round(x,1) for x in v)
for _,_,p,_ in red:
 for i in (0,-1):
  d=p[1]-p[0] if i==0 else p[-1]-p[-2]
  d.z=0;d.normalize()
  lista=direcciones.setdefault(clave(p[i]),[])
  if lista and d.dot(lista[0])<0:d=-d
  lista.append(d)
def via(p,span,riel=True,baseVia=True):
 path=[]
 for a,b in zip(p,p[1:]):
  n=max(1,round((b-a).length/70))
  path.extend(a.lerp(b,j/n) for j in range(n))
 path.append(p[-1])
 secciones=[]
 for i,a in enumerate(path):
  lados=direcciones.get(clave(a))
  if lados:d=sum(lados,V((0,0,0))).normalized()
  else:
   d=(a-path[i-1]).normalized()+(path[i+1]-a).normalized()
   d.z=0;d.normalize()
  l=V((-d.y,d.x,0))
  par=[]
  for s in (-1,1):
   pt=a+l*s*span*.5
   # La rampa tiene distinta cota en cada carril. Muestrear sus dos bordes.
   pt.z=max(apoyo(pt+l*k) for k in (-7,0,7))+5
   par.append(pt)
  secciones.append((par,l,d))
 # Levantar ambos extremos si el cambio de rasante cae entre dos traviesas.
 for (a,_,_),(b,_,_) in zip(secciones,secciones[1:]):
  for u,v in zip(a,b):
   margen=0
   for j in range(1,10):
    q=u.lerp(v,j/10)
    margen=max(margen,apoyo(q)-q.z)
   if margen>0:u.z+=margen;v.z+=margen
 prev=None
 for i,(par,l,d) in enumerate(secciones):
  a=path[i]
  if prev:
   for u,v in zip(prev,par) if riel else []:
    for j in range(1,10):
     puntoVia=u.lerp(v,j/10)
     assert apoyo(puntoVia+V((0,0,9)))<=puntoVia.z+11,('Carril bajo el suelo',puntoVia)
    for z,w,h,c in [(4,13,6,4),(9,8,5,5)]:
     up=V((0,0,z))
     beam(u+up,v+up,w,h,c)
   mid=(prev[0]+prev[1]+par[0]+par[1])*.25
   if riel and not baseVia and (a-path[i-1]).length>38:
    # Doble reflector de la vía activa, empotrado entre las mordazas.
    for lado in (-1,1):
     pie=mid+l*(lado*31)
     with con(T(pie,deg(math.atan2(d.y,d.x)))):
      box((0,0,4),(32,43,6),4)
      box((0,0,8),(29,40,4),0)
      box((0,0,12),(24,34,6),10)
      box((0,0,16),(10,23,3),14)
   if baseVia and (a-path[i-1]).length>38:
    beam((prev[0]+par[0])*.5-l*24,(prev[1]+par[1])*.5+l*24,22,7,6)
    for s in ((-1,1) if i%3==0 else ()):
     with con(T((prev[s==1]+par[s==1])*.5+V((0,0,4)),deg(math.atan2(d.y,d.x)))):
      box((0,0,0),(18,27,5),5)
   if riel and not baseVia:
    for u,v in zip(prev,par):
     # Inserto de luz sobre la cara superior del riel activo.
     up=V((0,0,12.5))
     beam(u+up,v+up,7,2,10)
  prev=par
for idx,modo,p,span in red:
 via(p,span,idx<0,True)
save('Carriles',False)
for idx,modo,p,span in red:
 if idx>=0:
  via(p,span,True,False)
  save('Aguja%d%d'%(idx,modo),False)
# Bancada, perno, brazo con empuñadura y dos testigos de dirección.
box((0,0,6),(64,54,12),5)
box((0,0,29),(41,37,38),8)
box((0,0,47),(51,48,9),4)
for s in (-1,1):
 box((0,s*20,56),(23,8,22),5)
 for x in (-23,23):disc((x,s*16,12),4,5,4,8)
 box((s*18,0,32),(8,39,6),9)
rod((0,-28,58),(0,28,58),8,4,12)
for s in (-1,1):
 box((0,s*21,30),(39,8,27),0)
 box((0,s*26,30),(30,4,21),4)
 box((0,s*29,30),(21,3,12),10)
 for x in (-16,16):rod((x,s*26,31),(x,s*30,31),2,5,8)
 box((s*23,0,42),(6,40,7),9)
save('BancaVia',False)
rod((0,0,0),(0,0,72),4,5,12)
rod((0,0,44),(0,0,65),6,14,12)
rod((0,-24,72),(0,24,72),8,3,12)
for s in (-1,1):rod((0,s*20,72),(0,s*25,72),9,4,10)
for s in (-1,1):
 rod((0,s*18,72),(0,s*22,72),10,10,10)
box((0,0,38),(12,12,18),4)
for s in (-1,1):box((s*6,0,38),(2,9,12),10)
save('MandoVia',False)
def cpp(v):return 'FVector('+','.join('%.3f'%x for x in v)+')'
txt=['// Generado en Blender por Red.py. Coordenadas locales en cm.']
for p in agujas:txt.append('Palancas.Add('+cpp(p)+');')
for i,m,p,_ in red+ [(-1,0,[corte]+[inicio(i) for i in range(3,24)],140)]:
 txt.append('Linea(%d,%d,{%s});'%(i,m,','.join(map(cpp,p))))
(D/'RedVeta.inl').write_text('\n'.join(txt)+'\n',encoding='utf8')
print('RED_OK',len(agujas),len(red))
