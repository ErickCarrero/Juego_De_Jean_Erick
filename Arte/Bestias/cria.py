"""Cría de Iria: versión pequeña y voladora de la reina, cabezona, con tres astas, dos hojas y el vientre de brasa recogido."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *; import iria as R
NOMBRE='Cria'; TRIS=8000
HUESOS=dict(Raiz=((0,0,0),(0,0,12),None),Torax=((0,10,78),(0,-10,86),'Raiz'),Testa=((0,-12,90),(0,-34,88),'Torax'),
    Abd1=((0,10,76),(0,26,64),'Torax'),Abd2=((0,26,64),(0,26,42),'Abd1'),Aguijon=((0,26,42),(0,0,22),'Abd2'))
for S,e in (('D',1),('I',-1)):
    HUESOS.update({f'Mand{S}':((3.6*e,-31,82),(2*e,-38,71),'Testa'),f'Brazo{S}':((8*e,-7,82),(21*e,-9,72),'Torax'),f'Hoja{S}':((21*e,-9,72),(16*e,-38,46),f'Brazo{S}'),f'Pata{S}':((6*e,3,74),(14*e,8,54),'Torax'),f'Garra{S}':((14*e,8,54),(12*e,0,32),f'Pata{S}'),
        f'Ala{S}':((5*e,4,89),(39*e,10,107),'Torax'),f'Punta{S}':((39*e,10,107),(74*e,17,126),f'Ala{S}'),f'Vela{S}':((5*e,7,85),(30*e,13,80),'Torax'),f'Cinta{S}':((30*e,13,80),(56*e,19,75),f'Vela{S}')})
ABD=curva([(0,8,77),(0,22,68),(0,29,54),(0,24,40),(0,12,31)],6); RAB=lambda q: np.interp(q,[0,.2,.48,.75,1],[6,11,13.5,8.5,3])
def esculpe(vox=.4):
    t=Talla(30,(-46,46),(18,112),vox,('placa','hueso','saco','boca')); T,E=t.tubo,t.elip; pl,hu='placa','hueso'
    E((0,0,82),(10.5,13,10.5),(-16,0,0),3); E((0,3,88.5),(8.5,10,5.5),(-12,0,0),.8,pl); E((8.6,-3,86),(5,7,4.6),(-8,34,0),.7,pl); T([(0,-8,87),(0,-15,91)],[5,4.4],2)
    # Corazón asomado entre dos costillas.
    E((0,-10.5,79),(4.2,3.4,5),(-20,0,0),.9,'saco')
    for h in (83,77): T([(8.4,-7,h+1),(5.4,-12,h),(1.8,-14,h-2.6)],[1.5,1.4,.5],.5,hu)
    n=len(ABD)
    for i in range(n-1): q=i/(n-1); T([ABD[i],ABD[i+1]],[RAB(q),RAB((i+1)/(n-1))],1.2,'saco')
    for i in range(2,n-2,4):
        q=i/(n-1); r=RAB(q); d=ABD[i+1]-ABD[i-1]; d/=np.linalg.norm(d); a=math.degrees(math.atan2(d[2],d[1])); up=np.array((0,-d[2],d[1])); E(ABD[i]+up*r*.3,(r*1.06,4.8,r*.92),(a+12,0,0),.5,pl); E(ABD[i]+up*r*1.12+d*2,(1.8,4,1.5),(a+14,0,0),.6,hu)
    # Cabeza grande: la máscara de su madre, más redonda.
    E((0,-18,95),(10.6,11,10.4),(-14,0,0),2,pl); E((0,-25,94),(9.6,8.4,10.6),(-22,0,0),1.,hu); T([(0,-29,91),(0,-34.5,83),(0,-37,75.5)],[6.4,4,1.4],1.4,hu)
    T([(6.8,-24,100.5),(9.8,-28,94),(7,-32,86),(3,-35.5,79)],[2.1,2.2,1.6,.8],.8,hu); T([(8.6,-22,96),(12.5,-18,99.5),(16,-13,104)],[2,1.5,.5],.8,hu)
    E((5.6,-31.6,93),(3.5,3.9,5.),(-16,-28,-26),.6,'boca',resta=True); E((2.6,-36,81.6),(1,1.8,1.9),(-14,-20,-14),.4,'boca',resta=True); T([(0,-27,83),(0,-31,77)],[4,2.4],1.2,'boca')
    T([(8,-7,82),(15,-9,79),(21,-9,72)],[3.6,3.4,2.4],1.6); T([(11,-7.5,83),(17,-8.5,80),(21.6,-8.6,74)],[1.6,2,1.2],.6,pl); E((21,-9,72),(2.9,3,3),(0,0,0),.7,hu)
    T([(6,3,75),(12,8,67),(14,8,54)],[3.2,2.7,1.8],1.6); T([(14,8,55),(14,4,43),(12,0,32)],[1.9,1.7,.7],.8,pl); E((14.2,8.4,54.5),(2.1,2.2,2.2),(0,0,0),.6,hu)
    return t
def detalle(P,N,m): return .55*R.detalle(P*1.7,N,m)
def materiales(): return R.materiales(.55)
def piezas(m):
    p=Piezas(); HO=('HojaD','HojaI')
    R.ala(p,m['vitral'],(5,4,89),28,80,R.CUERDA(25),17,9,'Ala','Punta',.48,nervios=((0,.62),(3,.42)),mn=m['laca']); R.ala(p,m['vitral'],(5,7,85),-10,58,R.CUERDA(25),14,9,'Vela','Cinta',.5,atras=.22,nervios=((0,.55),(4,.36)),mn=m['laca'])
    # Tres astas: la corona todavía por crecer.
    p.cuerno([(0,-16,103),(0,-11,113),(0,-4,121),(0,-2,130)],[2.6,2.1,1.3,0],m['hueso'],'Testa',7,4); p.cuerno([(4.4,-16,102),(9.5,-11,109),(15,-6,114),(15.5,-2,123)],[2.2,1.8,1.1,0],m['hueso'],'Testa',7,4,espejo=True)
    p.cuerno([(21,-7,73),(22,-19,71),(21,-29,62),(18,-32,50),(14.5,-27,38)],[3.4,5,4.6,2.8,0],m['filo'],HO,8,5,.22,(0,-1,.35),True)
    for y,h,L in ((-19,74.5,6),(-26.5,69,6)): p.cuerno([(21.6,y+2,h-2),(21.8,y-L*.4,h+L*.4),(21.6,y-L*.7,h+L)],[1.5,1.1,0],m['hueso'],HO,5,3,.5,(0,-1,.35),True)
    p.cuerno([(3.8,-30,83),(6.2,-35,77),(4.2,-39,71),(1.2,-39.5,67)],[1.5,1.3,.8,0],m['filo'],('MandD','MandI'),7,4,espejo=True)
    p.ojo((5.4,-31,92.9),3.4,m['ojo'],'Testa',(.8,.95,1.35)); p.ojo((2.4,-35.4,81.6),.9,m['ojo'],'Testa',(.8,.9,1.5))
    p.cuerno([(0,14,33),(0,5,27),(0,-5,24),(0,-19,27)],[3.2,2.8,1.7,0],m['rubi'],'Aguijon',7,5); p.cuerno([(1.8,13,33),(4.6,5,28),(3.6,-3,27)],[1.4,1.1,0],m['hueso'],'Aguijon',5,3,espejo=True)
    for a in (-1,1): p.cuerno([(12,0.6,33.5),(12+a*2,-1.6,28),(12+a*2.4,-1.4,22)],[1.1,.8,0],m['filo'],('GarraD','GarraI'),5,3,espejo=True)
    return p
VISTAS=((30,4),(90,3),(152,14),(26,2,.4,(0,-24,90)))
