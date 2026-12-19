# Estación de izado y centro de operaciones. La plataforma móvil y el cristal
# se montan en PlanetaMinas para conservar su base física y la transparencia.
# El nivel 0 se engancha al frente de la explanada, sin cortar las barandas.
estado=random.getstate()
def pasillo(p,q,ancho=414):
    a,b=V(p),V(q)
    d=b-a
    with con(T((a+b)/2,math.degrees(math.atan2(d.y,d.x)))):
        l=d.length
        box((0,0,-43),(l,ancho,86),5)
        n=math.ceil(l/320)
        for s in [-1,1]:
            y=s*(ancho/2-12)
            box((0,y,-56),(l,30,106),4)
            box((0,y*.91,2),(l,20,4),7)
            for h in [51,106]:box((0,y,h),(l,11,11),3 if h==106 else 6)
            for i in range(n+1):
                x=l*(i/n-.5)
                box((x,y,50),(16,16,118),2)
                if i%2==0:box((x,y,114),(19,20,19),8)
                if i<n:
                    beam((x,y,-86),(x+l/n,y,-228),23,24,4)
                    box((x+l*.5/n,y,-228),(l/n,26,22),2)
        for i in range(n):
            x=l*((i+.5)/n-.5)
            box((x,0,1),(5,ancho-74,2),2)
            box((x,0,-104),(41,ancho,40),3)
def esquina(x,y,z,sx,sy):
    box((x,y,z-43),(414,414,86),5)
    for dx,dy in [(sx*197,0),(0,sy*197)]:
        for h in [51,106]:
            box((x+dx,y+dy,z+h),(13 if dx else 410,410 if dx else 13,12),7)
    lamp((x+sx*194,y+sy*194,z),115)
pasillo((4600,560,0),(5063,560,0))
esquina(5270,560,0,1,-1)
pasillo((5270,767,0),(5270,1643,0))
esquina(5270,1850,0,-1,1)
pasillo((5477,1850,0),(5850,1850,0))
pasillo((6150,1550,3620),(6150,-1043,3620))
esquina(6150,-1250,3620,-1,-1)
pasillo((6357,-1250,3620),(7010,-1250,3620))
pasillo((9650,-1250,3620),(10460,-1250,3620))
# Torres y poleas del montacargas. Hueco libre de 6 x 6 m.
for dx in [-334,334]:
    for dy in [-334,334]:
        x,y=6150+dx,1850+dy
        box((x,y,1940),(53,53,5320),4)
        box((x,y,1950),(32,67,5310),6)
        for z in range(-630,4600,375):
            box((x,y,z),(75,77,42),3)
            box((x,y,z+28),(58,63,11),8)
        rod((6150+dx*.87,1850+dy*.87,-710),(6150+dx*.87,1850+dy*.87,4590),6,2)
    for z in range(-550,4290,435):
        beam((6150+dx,2184,z),(6150-dx,2184,z+435),35,35,4)
        if dx>0:beam((6484,1516,z),(6484,2184,z+435),35,35,4)
box((6150,1850,4620),(797,796,114),3)
for x in [5870,6430]:
    rod((x-50,1850,4620),(x+50,1850,4620),212,2,16)
    for s in [-1,1]:rod((x+s*51,1850,4620),(x+s*68,1850,4620),226,7,16)
for x,y,z in [(5720,2010,0),(6315,1410,3620)]:
    box((x,y,z+56),(48,52,112),3)
    box((x,y,z+118),(63,66,32),2)
    box((x,y,z+138),(49,52,9),10)
# Los tres andenes del sector 21 comparten el vano oeste de la cabina.
for dx in (-334,334):
    for dy in (-334,334):
        x,y=6150+dx,1850+dy
        box((x,y,-4350),(53,53,7260),4)
        rod((6150+dx*.87,1850+dy*.87,-7990),(6150+dx*.87,1850+dy*.87,-710),6,2)
        for z in range(-7880,-720,375):
            box((x,y,z),(75,77,42),3)
            box((x,y,z+28),(58,63,11),8)
    for z in range(-7945,-550,435):
        beam((6150+dx,2184,z),(6150-dx,2184,z+435),35,35,4)
        if dx>0:beam((6484,1516,z),(6484,2184,z+435),35,35,4)
for n in range(3):
    z=-3980-1880*n+150*(sin(21*pi/4+n)+sin(22*pi/4+n))
    x,y,_=polar(21.5*pi/12,(4580-110*n)*cos(pi/24)-197,z)
    box((5635,1850,z-40),(430,414,80),5)
    for s in (-1,1):
        for h in (55,106):box((5635,1850+s*195,z+h),(418,12,13),7)
        box((5770,1850+s*195,z+52),(16,16,109),3)
    # Adaptador trapezoidal desde el andén al borde de la galería.
    a=V((x,y,z)); b=V((5420,1850,z))
    v=V((.60876,.79335,0))*177
    w=V((0,195,0))
    loft([[p+V((0,0,d)) for p in (a-v,b-w,b+w,a+v)] for d in (-66,0)],5)
    for s in (-1,1):
        for h in (2,54,108):
            d=V((0,0,h))
            beam(a+s*v+d,b+s*w+d,15,12,7)
        for t in (0,.5,1):
            p=(a+s*v).lerp(b+s*w,t)
            box(p+V((0,0,54)),(14,14,110),3)
            box(p+V((0,0,115)),(18,18,18),10)
    box((5670,2010,z+56),(48,52,112),3)
    box((5670,2010,z+118),(63,66,32),2)
    disc((5670,2010,z+138),23,10,10,16)
# Cabina panorámica. Borde inferior a 24 cm del suelo.
with con(T((8330,-1250,3620))):
    box((0,0,-53),(2640,1680,106),5)
    box((0,150,642),(2800,2090,91),2)
    box((0,-828,298),(2640,48,603),2)
    for s in [-1,1]:
        for y in [-536,536]:box((1300*s,y,301),(40,600,602),4)
        box((1300*s,0,540),(40,489,117),3)
        for y in [-256,256]:box((1274*s,y,243),(24,25,478),8)
        # Costados triangulares cerrados hasta la viga del vidrio.
        loft([[(x,835,0),(x,835,600),(x,1150,600)] for x in [s*1280,s*1320]],5)
    for i in range(-3,4):
        x=i*430
        beam((x,818,0),(x,1130,601),31,44,2)
        box((x,0,580),(56,1660,56),4)
        beam((x,-798,420),(x,-485,580),42,48,3)
        box((x,-160,546),(28,442,12),8)
        box((x,0,1),(5,1600,2),2)
        beam((x,-815,-622),(x,810,-95),53,61,4)
        if abs(i)==2:
            box((x,-697,167),(345,155,334),5)
            for j in range(5):
                box((x,-610,44+j*59),(321,21,49),2)
                for m in range(6):box((x-137+21*m,-597,45+j*59),(11,6,10),10 if m==j else 6)
                box((x+95,-597,45+j*59),(91,6,12),3)
    box((0,821,12),(2640,48,24),7)
    box((0,1121,574),(2640,62,38),3)
    for s in [-1,1]:
        with con(T((s*819,547,0),s*9)):
            box((0,0,46),(552,116,92),2)
            box((0,-8,98),(578,151,16),7)
            for i in [-1,0,1]:
                x=i*181
                box((x,39,160),(173,34,123),5)
                box((x,20,160),(155,6,98),2)
                for j in range(11):
                    h=U(8,76)
                    box((x-61+12*j,15,120+h/2),(7,6,h),10 if j%3 else 8)
                for j in range(6):
                    box((x-63+j*24,-35,110),(17,29,8),8 if j==1 else 5)
            for x in [-151,151]:
                disc((x,-198,14),65,23,2)
                rod((x,-198,21),(x,-198,56),15,6)
                box((x,-198,63),(118,106,24),4)
                box((x,-243,116),(116,26,101),3)
random.setstate(estado)

# Cerrar las rendijas laterales por donde se podía saltar tras el portal.
for s in (-1,1):
    box((2160,s*3210,776),(230,2240,1660),2)
    for y in range(2200,4410,360):
        box((2025,s*y,720),(94,116,1650),4)
        for h in (159,396):box((1971,s*y,h),(19,132,32),7)
    for h in (97,640,940):
        box((2022,s*3230,h),(63,2110,62),5)
    # Sellar el hueco tras las paredes del túnel de acceso a la gruta.
    box((16180,s*2320,-3240),(92,2090,2700),0)

# Consola de resonancia. Pantalla y pulsador independientes en ejecución.
with con(T((8330,-1250,3620))):
    box((0,-672,329),(704,101,399),2)
    for s in (-1,1):
        box((0,-616,329+s*187),(664,14,12),6)
        with con(T((s*462,-549,0))):
            lathe((0,0,0),[(119,0),(126,32),(96,64),(67,101),(0,101)],5,8)
            for j in range(7):
                h=134+46*j
                with con(T((0,0,h),yaw=j*13)):
                    lathe((0,0,0),[(89,-16),(106,-6),(103,11),(78,17)],2,6)
                    for k in range(3):
                        with con(T(yaw=120*k)):
                            box((87,0,2),(15,69,9),10)
            rod((0,0,76),(0,0,534),37,11,10)
            for k in range(3):
                with con(T(yaw=k*120)):
                    rod((127,0,39),(127,0,507),11,6)
                    rod((127,0,507),(0,0,563),10,10)
        box((s*333,-602,329),(14,15,360),10)
        beam((s*107,-505,57),(s*236,-487,112),76,52,6)
        for k in range(5):
            box((s*(93+33*k),-467,118),(22,43,9),8 if k==4 else 11)
    lathe((0,-467,0),[(131,0),(139,21),(101,39),(84,90),(113,105),(113,117),(0,117)],2,10)
    disc((0,-467,118),59,12,7,16)
    for j in range(13):
        with con(T((0,-467,126),j*360/13)):
            box((81,0,0),(34,9,7),10)
    # Copiloto mecánico de tres ojos con casco demasiado grande.
    with con(T((272,-491,145))):
        rod((0,0,-145),(0,0,-28),13,5)
        lathe((0,0,0),[(21,-46),(51,-26),(54,27),(38,44),(0,44)],6,12)
        box((0,43,3),(79,21,41),2)
        for i in (-1,0,1):box((i*25,55,5),(12,6,19 if i else 7),10)
        lathe((0,0,0),[(76,26),(76,32),(57,39),(47,65),(28,75),(0,76)],7,12)
        box((0,55,50),(28,17,15),8)
