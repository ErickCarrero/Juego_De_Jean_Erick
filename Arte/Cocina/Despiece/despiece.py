"""Anexo oeste. Medidas en cm, espacio local del restaurante."""
from pathlib import Path
import sys

D0 = Path(__file__).resolve().parent
R = D0.parent.parent / 'Restaurante'
blend = D0 / 'Despiece.blend'
if blend.exists() and '--regenerar' not in sys.argv:
    raise RuntimeError('Guarda los cambios manuales aparte antes de usar --regenerar')
exec(compile((R/'taller.py').read_text(encoding='utf-8-sig'), 'taller', 'exec'))
src = (R/'edificio.py').read_text(encoding='utf-8-sig')
for old,new in [('SM_L_Edificio','SM_L_Anexo'),('(-260, -','(-1260, -'),
                ('(-250, -','(-1250, -'),('(-130, -2800)','(-1130, -2800)'),
                ('(-390, -1450)','(-1390, -1450)'),('-330 < x','-1330 < x')]:
    assert old in src
    src = src.replace(old,new)
exec(compile(src, 'edificio', 'exec'))
iniciar()
def finish(p):
    o=p.cerrar(ao=False)
    exportar(o,D0)
    print(o.name, sum(len(f.vertices)-2 for f in o.data.polygons))
    return o

finish(muros()).hide_render=True
p=Pieza('SM_L_Despiece')
box, cyl, ring = p.caja,p.cil,p.aro
steel,black,red,ice='Metal','Negro','NeonRojo','LuzFria'
# Local +X hacia la cocina
with p.en((-665,-2070,0)):
    box((0,0,-5),(1000,1240,12),black)
    box((0,0,520),(1000,1240,18),'Gris')
    for i in range(8):
        x=-437.5+i*125
        for j in range(10):
            box((x,-558+j*124,0),(124,123,4),'Gris',bisel=.8,seg=1)
        box((x,0,505),(12,1240,16),black)
    for s in (-1,1):
        box((s*146,0,2),(38,548,1),black,bisel=.2)
        for j in range(55):
            box((s*146,j*10-270,2.7),(35,5,.8),steel,bisel=.2,seg=1)
        for j in range(13):
            box((s*175,j*45-270,2.4),(7,29,.6),'Mostaza',bisel=.2,rot=(0,0,22))
        box((0,s*613,255),(1000,26,516),black)
        for i in range(10):
            for z,h,m in [(57,110,'Teal'),(220,211,'Crema'),(395,130,'Gris')]:
                box((i*100-450,s*598,z),(98,10,h),m)
        for z,m in [(115,steel),(331,black),(351,red),(456,steel)]:
            box((0,s*588,z),(1000,12,6),m)
        for i in range(3):
            p.tubo([(-450,s*(430-i*38),440), (365,s*(430-i*38),440),
                    (402,s*(430-i*38),400),(402,s*(430-i*38),12)],12-i*2,['Oxido',steel,'Teal'][i],codo=35)
        box((465,s*460,253),(62,312,508),'Gris',bisel=6)
        for j in range(3):
            box((498,s*457,j*122+79),(8,228,118),black,bisel=3)
            box((503,s*457,j*122+79),(4,210,100),'Teal')
            for k in range(4):
                box((506,s*457,j*122+58+12*k),(6,119,5),black)
        for j in range(8):
            box((505,s*(338+j*32),408),(4,15,48),'Mostaza',rot=(28,0,0))
        box((500,s*311,189),(5,9,364),red)
        box((456,s*305,194),(18,8,364),steel)
        # Riel de carga y ganchos
        box((0,s*252,398),(922,15,26),black)
        box((0,s*252,385),(922,27,6),steel)
        for i,x in enumerate([-355,-125,115,320]):
            cyl((x,s*252,454),5,112,steel)
            box((x,s*252,382),(38,34,15),'Mostaza')
            z=286-22*((i+s)%3)
            for j in range(int((370-z)/10)):
                ring((x,s*252,370-j*10),6,1.6,steel,eje='x' if j%2 else 'y',seg=12,lados=6)
            p.tubo([(x,s*252,z+17),(x,s*252,z-20),(x,s*252+12,z-32),
                    (x,s*252+26,z-24),(x,s*252+24,z-9)],3,steel,codo=10)
        p.cable((-402,s*252,391),(360,s*252,391),72,3,'Goma')
    box((467,0,450),(67,640,125),black)
    box((503,0,398),(6,608,6),red)
    box((-510,0,255),(26,1250,520),'Gris')
    for i in range(-4,5):
        box((-494,i*134,246),(12,131,488),'Teal',bisel=4)
        box((-483,i*134,410),(14,111,10),red)
    for z in (46,358,380):
        cyl((-464,0,z),9,1190,steel,eje='y')
    for i in range(-2,3):
        cyl((-450,i*38,222),11,440,'Oxido' if i else 'NeonCian')
        for z in (74,320):
            cyl((-450,i*38,z),15,13,black)
    # Mesa, mordazas, cuchilla y roseta quirúrgica
    box((0,0,15),(134,292,26),black,bisel=7)
    box((0,0,55),(112,252,66),'Teal',bisel=6)
    box((0,0,83),(135,284,7),red)
    box((0,0,94),(166,322,17),steel,bisel=6)
    box((0,0,102),(142,296,5),'Gris')
    for s in (-1,1):
        for j in range(-2,3):
            box((57*s,j*53,105),(17,6,2),black,bisel=.5)
        for j in (-96,96):
            box((s*76,j,108),(14,25,24),black)
            cyl((s*77,j,122),6,24,steel,eje='y')
            p.tubo([(s*76,j,119),(s*60,j,136),(s*47,j,136)],5,steel,codo=8)
        box((s*60,0,48),(9,207,27),black)
        box((s*65,0,48),(2,197,5),'NeonCian')
    with p.en((38,-59,105),(0,0,-22)):
        box((0,0,13),(3,39,23),steel)
        box((0,34,19),(6,32,7),'Goma')
        for j in (24,35,45): cyl((0,j,19),1,7,steel,eje='x',bisel=.2)
    p.tubo([(195,0,518),(195,0,432),(0,0,370),(0,0,312)],10,steel,codo=12)
    for x,z in [(195,432),(0,370)]:
        cyl((x,0,z),19,28,black,eje='y')
    cyl((0,0,315),89,32,black,r2=50,seg=48)
    ring((0,0,300),85,5,steel)
    ring((0,0,291),73,2,'NeonCian')
    for i in range(9):
        x,y0=51*cos(i*tau/9),51*sin(i*tau/9)
        cyl((x,y0,298),17,9,steel)
        cyl((x,y0,292),14,6,ice)
    # Banco de reactivos y panel de presión
    for s in (-1,1):
        box((0,s*535,55),(582,116,106),'Teal',bisel=5)
        box((0,s*535,111),(594,132,9),steel)
        for i in range(-3,4):
            x=i*81
            box((x,s*475,56),(77,8,88),'Gris')
            box((x,s*468,83),(43,7,6),black)
            h=29+12*(i%3)
            p.torno((x,s*514,116),[(0,0),(13,0),(13,h),(6,h+6),(6,h+17),(0,h+17)],'Teal' if i%2 else 'Rojo')
            cyl((x,s*514,116+h/2),13.4,14,'Crema')
            cyl((x,s*514,132+h),8,7,black)
            box((x,s*572,249),(75,31,96),black)
            cyl((x,s*553,262),25,11,steel,eje='y')
            cyl((x,s*546,262),21,5,'LuzCalida',eje='y')
            box((x,s*542,262),(3,4,33),'Rojo',rot=(0,i*28,0))
            box((x,s*553,225),(41,12,5),red if i%3 else 'NeonCian')
        box((0,s*531,320),(595,130,22),black)
        box((0,s*480,307),(535,10,6),ice)
finish(p)
bpy.ops.wm.save_as_mainfile(filepath=str(blend))
