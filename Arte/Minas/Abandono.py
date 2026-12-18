# Patrimonio industrial de Veta-9. Se ejecuta con el atlas de Colonia.
# El eje de circulación y el espacio de apertura de cofres quedan despejados.
estado=random.getstate()
random.seed(417)
def cable(a,b,sag,r=3):
    p=V(a)
    for i in range(1,13):
        t=i/12
        q=V(a).lerp(V(b),t)-V((0,0,4*sag*t*(1-t)))
        rod(p,q,r,2,6)
        p=q

def tambor(x,y,z,r,w):
    rod((x,y-w/2,z),(x,y+w/2,z),r*.76,4,16)
    for s in (-1,1):
        a=y+s*w/2
        rod((x,a-4,z),(x,a+4,z),r,5,16)
        rod((x,a-9,z),(x,a+9,z),r*.27,3,10)
        for j in range(6):
            t=j*pi/3
            rod((x,a+5*s,z),(x+r*.91*cos(t),a+5*s,z+r*.91*sin(t)),3,2,5)
    for j in range(8):
        a=y-w*.4+w*j*.1
        rod((x,a-3,z),(x,a+3,z),r*.82,2,14)

def derrumbe(x,y,z,yaw):
    with con(T((x,y,z),yaw)):
        for s in (-1,1):
            box((s*241,0,199),(46,55,441),6)
            for h in (93,337):box((s*241,0,h),(54,66,27),4)
            rod((s*235,-19,242),(s*132,-19,399),24,6,4)
        box((0,0,421),(620,68,57),6)
        for j in range(6):
            with con(T((U(-27,27),-32,j*52+35),0,U(-14,14))):
                box((0,0,0),(498,17,37),6 if j%2 else 4)
                for s in (-1,1):rod((s*217,-9,0),(s*217,-14,0),7,5)
        for j in range(27):
            roca((U(-244,244),U(-145,95),U(-10,63)),U(34,99),random.choice([0,1,2]),.82,7,4)
        with con(T((34,-79,257),0,-12)):
            box((0,0,0),(230,9,77),3)
            for i in range(7):
                with con(T((i*30-90,-6,0),0,25)):box((0,0,0),(14,4,72),2)
        cable((-220,-45,445),(260,-40,448),106)
        rod((35,-43,340),(35,-43,301),4,2)
        box((35,-43,289),(35,30,25),8)
        for j in range(4):
            with con(T((U(-115,115),U(-196,-123),21+j*8),U(-60,60),U(-9,9))):
                box((0,0,0),(U(140,237),23,15),6)

def malacate(x,y,z,yaw):
    with con(T((x,y,z),yaw)):
        for s in [-1,1]:
            box((0,s*105,20),(450,45,56),4)
            for j in (-1,1):
                rod((j*185,s*105,33),(0,s*105,612),19,5,4)
                for h in (73,292,490):
                    box((j*182*(1-h/612),s*105,h),(54,52,37),3)
            for j in range(3):
                rod(((-1)**j*(181-j*48),s*105,51+j*150),((-1)**(j+1)*(133-j*48),s*105,201+j*150),9,4,5)
        tambor(0,0,588,83,194)
        tambor(-95,0,116,95,183)
        for s in [-1,1]:
            rod((-182,s*59,125),(-64,s*59,621),5,2)
            box((0,s*109,625),(214,34,36),3)
        cable((64,-38,620),(138,12,192),48,5)
        for i in range(7):box((135,12,187-i*12),(23 if i%2 else 9,9 if i%2 else 23,16),5)
        for i in range(7):
            a=i*pi/7
            rod((155-21*cos(a),12,106-22*sin(a)),(155-21*cos(a+pi/7),12,106-22*sin(a+pi/7)),6,4)
        for j in range(3):
            with con(T((284+j*53,20,0),0,0,0,.82)):
                lathe((0,0,0),[(30,0),(32,7),(30,13),(30,89),(32,94),(32,99),(0,99)],4,12)
                for h in (19,71):lathe((0,0,h),[(31,0),(31,9)],3,12)

# Proyectar en las mallas ya trianguladas, en coordenadas de la colonia.
# La gruta se coloca en Unreal a (12500,0,-3000); Blender invierte Y.
from mathutils.bvhtree import BVHTree
def base_terreno(nombre):
    mesh=sc.objects['SM_M_'+nombre].data
    return BVHTree.FromPolygons([v.co for v in mesh.vertices],[tuple(p.vertices) for p in mesh.polygons])
suelos=[base_terreno(n) for n in ('Explanada','Gruta')]
def apoyar(x,y,z):
    fondo=int(x>12500)
    loc,_,_,_=suelos[fondo].ray_cast((x-12500*fondo,-y,z+3000*fondo+70),(0,0,-1),175)
    return loc.z-3000*fondo if loc else z
def sentar(inicio,x,y,z):
    # Evitar que una roca aislada estire las piezas pequeñas.
    plano=apoyar(x,y,z)
    for i in range(inicio,len(verts)):
        a,b,c=verts[i]
        desnivel=max(-14,min(14,apoyar(a,-b,z)-plano))
        verts[i]=(a,b,c+plano-z+desnivel*max(0,1-max(0,c-z-10)/110))
    print('APOYO',x,y,round(plano-z,2))


for p in [(-3540,1120,0,9),(-1080,-1190,0,163),(17650,-1350,-3700,175),(20260,1380,-3700,0)]:
    inicio=len(verts)
    malacate(*p)
    sentar(inicio,*p[:3])
for p in [(-2250,-1570,0,180),(-460,2040,0,0),(18240,1530,-3700,0),(19610,-1530,-3700,180),(21950,993,-3700,0)]:
    inicio=len(verts)
    derrumbe(*p)
    sentar(inicio,*p[:3])
# Batería de tubos rotos y cabrestantes desmantelados.
for x,y,z in [(-4300,-920,0),(-2700,1250,0),(16820,990,-3700),(21380,-892,-3700)]:
    inicio=len(verts)
    for s in (-1,1):box((x+s*139,y,z+13),(42,188,32),6)
    for j in range(5):
        a=y+(j%3-1)*53+(26 if j>=3 else 0)
        h=z+(103 if j>=3 else 54)
        l=U(160,239)
        rod((x-l,a,h),(x+l,a,h),26,4,10)
        for s in [-1,1]:
            rod((x+l*s,a,h),(x+(l+3)*s,a,h),20,2,10)
            rod((x+142*s,a,h),(x+152*s,a,h),28,5,10)
    tambor(x-326,y,z+81,81,120)
    sentar(inicio,x,y,z)
random.setstate(estado)
# Último turno. Trajes de presión de tres dedos y cresta bifurcada.
def oval(p,r,c):
    x,y,z=p
    a,b,h=r
    loft([[(x+a*cos(t)*cos(j*pi/6),y+b*cos(t)*sin(j*pi/6),z+h*sin(t)) for j in range(12)]
          for t in [-1.53,-.93,-.42,.1,.65,1.17,1.53]],c)

def turno(x,y,z,ang,caido,tono):
    with con(T((x,y,z),ang)):
        # Banco de rescate con dos cartuchos de oxígeno.
        if not caido:
            box((-38,0,46),(35,103,92),5)
            for h in (8,79):box((-38,0,h),(39,109,9),4)
            for a in (-31,31):
                rod((-38,a,93),(-38,a,117),15,3,10)
                rod((-38,a,116),(-38,a,126),7,2,8)
        with con(T((0,0,18 if caido else 17),0,88 if caido else 11)):
            oval((0,0,8),(15,22,15),2)
            oval((0,0,36),(17,26,28),tono)
            for h in (20,26,32):oval((2,0,h),(17,24,4),5)
            oval((1,0,49),(18,29,9),tono)
            box((18,0,45),(5,19,13),2)
            for i in (-5,0,5):box((21,i,45),(2,2,7),8)
            rod((0,0,53),(4,0,67),12,2)
            with con(T((5,0,74),-19,-32,24)):
                oval((0,0,0),(17,19,22),14)
                for s in [-1,1]:
                    oval((12,s*9,2),(6,7,9),2)
                    rod((0,s*12,11),(-14,s*21,26),5,13)
                    rod((-14,s*21,26),(-26,s*22,30),2,14)
                    rod((12,s*7,-6),(18,s*3,-16),3,13)
                oval((15,0,-10),(6,8,5),5)
            for s in (-1,1):
                elbow=(6,s*(51 if caido else 35),23)
                hand=(4 if caido else 32,s*(74 if caido else 36),12 if caido else -6)
                oval((0,s*27,46),(14,12,13),tono)
                rod((0,s*27,43),elbow,9,2)
                oval(elbow,(9,10,10),5)
                rod(elbow,hand,8,tono)
                oval(hand,(7,7,7),2)
                for j in [-1,0,1]:
                    rod(hand,V(hand)+V((j*6,s*13,-4) if caido else (12,j*5,-2)),2,14,6)
        for s in [-1,1]:
            knee=(47,s*21,16 if caido or s==1 else 38)
            foot=(91 if caido or s==1 else 76,s*(35 if s==1 else 16),10)
            rod((0,s*13,21),knee,12,2)
            oval(knee,(13,12,13),tono)
            rod(knee,foot,10,5)
            oval(foot,(15,12,10),2)
            rod(foot,V(foot)+V((7,s*4,16)),9,2)
        # Casco desprendido, pico partido y testigos de sondeo
        oval((51,66,17),(20,21,18),tono)
        oval((61,69,16),(13,20,13),2)
        box((54,66,35),(14,17,6),5)
        box((61,66,36),(3,11,4),11)
        rod((-22,-69,5),(42,-97,5),4,6)
        rod((34,-116,6),(50,-78,6),6,5)
        for i in range(3):
            rod((118,10+i*10,5),(149+i*6,10+i*10,5),4,13,7)
for u in [(-3370,795,0,-67,False,3),(-1980,-661,0,15,True,7),
          (-680,650,0,-80,True,12),(17850,-811,-3700,68,False,7),
          (19220,215,-3700,158,True,3),(21670,-616,-3700,35,False,12),
          (21950,564,-3700,54,True,7)]:
    inicio=len(verts)
    turno(*u)
    sentar(inicio,*u[:3])
