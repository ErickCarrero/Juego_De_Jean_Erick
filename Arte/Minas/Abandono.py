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

for p in [(-3540,1120,0,9),(-1080,-1190,0,163),(17650,-1350,-3700,175),(20260,1380,-3700,0)]:
    malacate(*p)
for p in [(-2250,-1570,0,180),(-460,2040,0,0),(18240,1530,-3700,0),(19610,-1530,-3700,180),(21950,993,-3700,0)]:
    derrumbe(*p)
# Batería de tubos rotos y cabrestantes desmantelados.
for x,y,z in [(-4300,-920,0),(-2700,1250,0),(16820,990,-3700),(21380,-892,-3700)]:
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
random.setstate(estado)
