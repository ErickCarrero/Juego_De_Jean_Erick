# Ejecutado por Pozo.py. X local hacia la excavación, medidas en cm.
def galeria(k,luz):
    a=k*pi/12+.035
    z=-300*(k-1)
    # Revestir los cortes irregulares de la roca hasta el marco del túnel.
    filas=[j for j in range(len(levels)-1) if levels[j]<z+700 and levels[j+1]>z-160]
    iz=4*k-1
    de=iz+3
    def marco(y,h):
        return polar(a,5270,z+h)+V((-sin(a)*y,cos(a)*y,0))
    for j in filas:
        for i,y in [(iz,328),(de,-328)]:
            def borde(n):
                return marco(y,595*(n-filas[0])/len(filas))
            face([wall[j][i],wall[j+1][i],borde(j+1),borde(j)],4)
    for j,h in [(filas[0],-138),(filas[-1]+1,595)]:
        for i in range(iz,de):
            face([wall[j][i],wall[j][i+1],marco(328-(i+1-iz)*656/3,h),marco(328-(i-iz)*656/3,h)],2)
    with con(T(polar(a,5270,z),math.degrees(a)+180)):
        box((394,0,-59),(1616,816,118),5)
        box((602,0,608),(1250,770,64),2)
        for s in (-1,1):
            box((603,351*s,287),(1240,60,584),0)
            box((600,265*s,1),(1200,22,4),7)
        for x in (0,390,780,1170):
            for s in (-1,1):
                box((x,s*307,280),(94,74,560),3)
                beam((x,s*310,390),(x,s*179,537),58,61,4)
                box((x-48,s*303,278),(14,24,210),luz)
            box((x,0,549),(112,690,92),4)
            box((x,0,498),(75,347,14),luz)
        box((-62,0,556),(24,620,37),9)
        # Junto a la gruta, acortar la nave para respetar la pared de basalto.
        ajuste=T((660,0,0)) @ Matrix.Diagonal((.45,.80,.80,1)) if k==10 else Matrix.Identity(4)
        with con(ajuste):
            # Nave de 30 x 23 m. Dos carriles laterales: rampa y carga escalonada.
            box((2700,0,-74),(3000,2300,148),2)
            for j in range(6):
                for i in range(4):
                    box((1450+j*500,(i-1.5)*572,0),(496,568,8),5)
            box((2700,0,1410),(3110,2380,80),0)
            box((4200,0,670),(100,2390,1400),14)
            for s in (-1,1):
                box((2700,1150*s,663),(3000,85,1410),0)
                box((1230,735*s,670),(64,810,1400),1)
                box((1230,0,981),(64,700,785),1)
                for h in (871,998):
                    rod((1270,995*s,h),(4130,995*s,h),55,4 if h==871 else 6)
                for x in range(1340,4150,685):
                    box((x,s*1060,690),(110,129,1380),4)
                    beam((x,s*1080,923),(x,s*640,1340),84,106,3)
                    box((x,s*978,658),(48,36,256),luz)
                    box((x,s*345,1310),(85,695,86),4)
                    box((x,s*365,1261),(48,410,15),luz)
            box((3740,0,504),(846,2210,92),5)
            for y in (-970,-480,480,970):
                box((3410,y,231),(87,81,462),3)
            for y in (-425,425):
                box((3320,y,530),(26,848,36),9)
            lado=-1 if k==8 else 1
            y=lado*748
            loft([[(x,y+d,h+dz) for x,d,h in [(1710,-225,4),(3320,-225,550),(3320,225,550),(1710,225,4)]]
                  for dz in (-58,0)],5)
            for d in (-206,206):
                beam((1710,y+d,7),(3320,y+d,553),21,5,7)
            for j in range(4):
                x=1810+j*420
                h=110*(j+1)
                box((x,-y,h/2),(290,375,h),4)
                box((x,-y,h-21),(303,391,42),9)
                box((x,-y,h-2),(222,318,8),10)
            # Estación de bombeo, separador de mineral y reactor de ventilación.
            if k==5:
                for dy in (-224,224):
                    for r,h,t,c in [(160,46,90,3),(135,282,397,6),(157,452,65,4),(105,510,46,8)]:
                        disc((2650,dy,h),r,t,c,12)
                    rod((2650,dy,520),(2650,dy,1350),59,2)
            elif k==8:
                for x in (2230,2870):
                    disc((x,0,52),270,98,4,8)
                    for j in range(8):
                        b=j*pi/4
                        lathe((x+136*cos(b),136*sin(b),99),[(61,0),(57,195),(5,U(268,485))],10 if j%3==0 else 12,5,.18)
            else:
                for r,x,c in [(380,4110,4),(337,4040,7),(315,3990,2),(97,3860,3)]:
                    rod((x,0,969),(x+81,0,969),r,c,24)
                for j in range(10):
                    with con(T((3950,0,969),roll=j*36)):
                        box((0,172,0),(40,230,60),6)
                        box((-22,273,0),(10,36,56),8)
            for s in (-1,1):
                lamp((3350,s*395,551),112)
                box((3830,s*966,722),(345,208,343),4)
                for h in (590,870): box((3830,s*966,h),(361,225,29),7)

for k,luz in salas.items(): galeria(k,luz)

# Ramales interiores en zigzag. Mesetas horizontales sobre los empalmes.
def bajo(i,n):
    return -3980-n*1880+150*(sin(i*pi/4+n)+sin((i+1)*pi/4+n))

def enlace(t,z,radio,luz):
    a=t*pi/12
    with con(T(polar(a,0,z),math.degrees(a)+180)):
        box(((radio+2450)/2,0,-45),(radio-2450,470,86),5)
        for s in (-1,1):
            box(((radio+3630)/2,s*195,-1),(radio-3630,27,6),luz)
        box((2480,0,23),(41,472,53),9)
        lamp((2490,0,50),128)

def tramo(t,h,u,z,luz,desvio):
    if t>u: t,h,u,z=u,z,t,h
    n=20
    def punto(j,r,d=0):
        margen=math.asin(231/(r-desvio))*12/pi
        a=(t+margen+(u-t-2*margen)*j/n)*pi/12
        return polar(a,r-desvio,h+(z-h)*j/n+d)
    for j in range(n):
        loft([[punto(i,r,d) for i,r in [(j,3620),(j+1,3620),(j+1,3160),(j,3160)]]
              for d in (-54,0)],5)
        for r in (3175,3605):
            beam(punto(j,r,2),punto(j+1,r,2),24,5,luz if j%4==0 else 7)
            beam(punto(j,r,-49),punto(j+1,r,-49),46,74,4)
            if j%4==0:
                beam(punto(j,r),punto(j,r,105),18,18,3)
                beam(punto(j,r,102),punto(j,r,125),25,25,luz)
        if j%4==0:
            beam(punto(j,3180,-80),punto(j,3620,-154),59,76,4)

for ruta,luz in [([(3.15,-600,4230),(7.5,1740,4800),(3.5,3620,4800)],8),
                 ([(7.15,-1800,4230),(2.5,bajo(2,0),4500),(7.5,bajo(7,1),4400),(2.5,bajo(2,2),4300)],10)]:
    for i,(t,h,r) in enumerate(ruta):
        enlace(t,h,r,luz)
        if i: tramo(*ruta[i-1][:2],t,h,luz,630 if i==2 else 0)
