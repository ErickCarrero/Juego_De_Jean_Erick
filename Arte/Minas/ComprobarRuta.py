"""blender -b Arte/Minas/Minas.blend --python-exit-code 1 -P Arte/Minas/ComprobarRuta.py"""
import bpy
from mathutils.bvhtree import BVHTree
from mathutils import Vector

from math import asin,pi,cos,sin
for key in ('Cueva','Gruta','Industria'):
    bpy.context.scene.objects['SM_M_'+key].location=(12500,0,-3000)
bpy.context.view_layer.update()
graph = bpy.context.evaluated_depsgraph_get()
for key in ('Cueva','Gruta','Industria'):
    obj=bpy.context.scene.objects['SM_M_'+key]
    obj.data.transform(obj.matrix_world)
    obj.location=(0,0,0)
bpy.context.view_layer.update()
trees = [BVHTree.FromObject(o, graph) for o in bpy.context.scene.objects
         if o.type == "MESH" and o.name in ("SM_M_Explanada","SM_M_Colonia","SM_M_Cueva","SM_M_Industria","SM_M_Gruta","SM_M_Pozo")]

def camino(offset):
    for x in range(-4290,3950,20):
        yield x,offset,0
    for i in range(12):
        for j in range(64):
            a=(i+j/64)*pi/12
            r=4500-offset
            yield 8450-r*cos(a),-r*sin(a),-300*min(10,max(0,i-1+max(0,j/64-.3)/.7))
    for x in range(12950,16050,20):
        yield x,offset,-3000+min(0,(14700-x)*.5)
    for x in range(16050,22500,20):
        yield x,offset,-3700

# Tres líneas longitudinales a intervalos de 20 cm. Una prolongación accidental
# de la explanada puede crear un escalón al volver por la pendiente de la gruta.
for offset in (-120, 0, 120):
    previous = None
    for x,y,z in camino(offset):
        hits = [t.ray_cast(Vector((x, -y, z+245)), Vector((0, 0, -1)), 325)[0] for t in trees]
        heights = [p.z for p in hits if p is not None]
        assert heights, ("Sin piso", x, y)
        surface = max(heights)
        assert abs(surface-z) < 42, ("Altura", x, y, z, surface)
        assert previous is None or abs(previous-surface) < 42, ("Escalón", x, y, previous, surface)
        previous = surface
    print("RUTA_OK", offset)

# Comprobar suelo y holgura de los ramales con la geometría de todas las zonas.
def comprobar(nombre,puntos):
    errores=[]
    for x,y,z in puntos:
        p=Vector((x,-y,z))
        pisadas=[t.ray_cast(p+Vector((0,0,220)),Vector((0,0,-1)),300)[0] for t in trees]
        piso=max((v.z for v in pisadas if v is not None),default=-99999)
        if abs(piso-z)>36 or any(t.find_nearest(p+Vector((0,0,h)),44)[0] is not None
                                 for t in trees for h in (69,116,161)):
            errores.append(tuple(round(v) for v in (x,y,z,piso)))
    print(nombre,len(errores),errores[:2],errores[-1:])
    return len(errores)

def sala(k):
    a=k*pi/12+.035
    def punto(x,y,h):
        if k==10 and x>=1200: x,y,h=660+.45*x,.8*y,.8*h
        return 8450-(5270+x)*cos(a)+y*sin(a),-(5270+x)*sin(a)-y*cos(a),-300*(k-1)+h
    s=-1 if k==8 else 1
    for x in range(-770,1500,20): yield punto(x,0,0)
    for y in range(0,750,20): yield punto(1500,y*s,0)
    for x in range(1500,3760,20): yield punto(x,748*s,max(0,min(550,(x-1710)*546/1610)))
    for y in range(750,-751,-20): yield punto(3750,y*s,550)
    for j in range(4): yield punto(1810+420*j,-748*s,(j+1)*110)

def anillos(ruta):
    for i,(t,z,r) in enumerate(ruta):
        a=t*pi/12
        for d in range(2760,r,20): yield 8450-d*cos(a),-d*sin(a),z
        if not i: continue
        u,h,_=ruta[i-1]
        for j in range(201):
            b=(u+(t-u)*j/200)*pi/12
            for d in (3290,3390,3490):
                if i==2: d-=630
                margen=asin(231/d)*12/pi
                yield 8450-d*cos(b),-d*sin(b),h+(z-h)*max(0,min(1,(abs(t-u)*j/200-margen)/(abs(t-u)-2*margen)))

errores=sum(comprobar('Sala '+str(k),sala(k)) for k in (5,8,10))
def nivel(i,n):
    return -3980-n*1880+150*(sin(i*pi/4+n)+sin((i+1)*pi/4+n))
errores+=comprobar('Arriba',anillos([(3.15,-600,4500),(7.5,1740,4818),(3.5,3620,4818)]))
errores+=comprobar('Abajo',anillos([(7.15,-1800,4500),(2.5,nivel(2,0),4540),(7.5,nivel(7,1),4430),(2.5,nivel(2,2),4320)]))
for n in (0,2):
    def plataformas():
        for i in (3,4,16):
            for f in (.25,.75):
                a=(i+f)*pi/12
                r=4580-110*n
                yield 8450-r*cos(a),-r*sin(a),-3980-1880*n+300*sin(3*a+n)
    errores+=comprobar('Plataformas '+str(n),plataformas())
assert not errores, errores
