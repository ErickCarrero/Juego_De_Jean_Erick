# Ejecutado al final de Minas.py. Unidades en cm, X apunta al portal.
random.seed(91)
U = random.uniform
palette = ['504654','bf7950','222938','d67b26','8c4225','585462','703c29','bf5422',
           'ffc56c','e7ddce','71fff3','fff1cf','afc4da','8099b5','495976','f4ca8e']
# Cuatro valores por acabado, con pigmento quebrado y pinceladas en diagonal.
paint = np.zeros((2048,2048,3))
for i, col in enumerate(palette):
    base = np.array(list(bytes.fromhex(col)))
    grain = up(rng.normal(size=(11,5)),256)
    strokes = up(rng.normal(size=(52,25)),256)
    detail = up(rng.normal(size=(160,90)),256)
    pigment = grain*5 + np.floor(strokes*1.6)*2 + detail*2
    if i==1: pigment = np.floor(grain*2)*5+strokes*4+detail*2
    if i>=11: pigment = np.floor(grain*1.4)*3+strokes*1.4
    if i in (3,4,5,7,9):
        yy,xx=np.indices((256,256))
        edge=np.minimum.reduce([xx,yy,255-xx,255-yy])
        pigment -= 68*((strokes+detail*.35+grain*.5+np.maximum(0,23-edge)*.055)>2.2)
        pigment += 15*((edge>9)&(edge<14))
        pigment -= 35*(edge<10)
    for level in range(4):
        tile = i + 16*level
        y,x = divmod(tile,8)
        tint = [[.49,.56,.72],[.72,.74,.84],[.96,.94,.94],[1.18,1.08,.99]][level]
        paint[y*256:y*256+256,x*256:x*256+256] = (base+pigment[:,:,None])*tint
# Degradado cenital del cielo, con horizonte cálido.
paint[1792:,768:1024]=np.linspace([86,153,217],[255,223,188],256)[:,None,:]
guardar_png(paint,'T_Colonia',False)

original = face
def face(pts,c):
    original(pts,c)
    p,q,r = [M @ V(a) for a in pts[:3]]
    normal = (q-p).cross(r-p).normalized()
    light = normal.dot(V((.36,-.61,.71)))
    level = max(0,min(3,int(1.6+light*1.9+U(-.26,.26))))
    if c in (8,10,11): level=3
    if c==1: level=2
    if c==11:
        if len(pts)>4:
            v=.111 if p.z>0 else .014
            uvs[-len(pts):]=[(.4375+a[0]/600000,v+a[1]/10000000) for a in reversed(pts)]
            return
        uvs[-len(pts):]=[(.4375+a[0]/600000,.015+.099*max(0,a[2])/26000) for a in reversed(pts)]
        return
    tile = c+16*level
    for j in range(-len(pts),0):
        u,v=uvs[j]
        uvs[j]=((tile%8+u*4-c%4)/8,1-(tile//8+(1-v)*4-c//4)/8)

# Explanada con proyección continua del polvo y las sombras en coordenadas locales.
box((-3700,0,-146),(11800,9600,250),1)
base_faces=len(faces)
base_uvs=len(uvs)
for x in range(-9600,2200,400):
    for y in range(-4800,4800,400):
        def suelo(a,b):
            return (a,b,-3+ruido((a,b,0),500,12))
        end = min(x+400, XBajada)
        face([suelo(x,y),suelo(end,y),suelo(end,y+400),suelo(x,y+400)],1)
uvs[base_uvs:]=[((verts[j][0]+9600)/11800,(4800+verts[j][1])/9600)
                for f in faces[base_faces:] for j in f]
save('Explanada')

def cliff(x,y,r,h,c,z=-1400):
    with con(T((x,y,z),U(0,360))):
        rings=[]
        lean=U(-.4,.4)*r
        for t,w in [(0,1.1),(.52,1),(.91,.81),(1,.57)]:
            rings.append([(lean*t+r*w*U(.8,1.2)*cos(a),r*w*sin(a),
                           (h-z)*t+U(-.21,.21)*r) for a in [i*pi/4 for i in range(8)]])
        loft(rings,c)

for radius,c in [(20500,12),(13300,13),(8200,14)]:
    for i in range(32):
        a=2*pi*i/32
        x,y=-3500+radius*cos(a),radius*sin(a)
        # No atravesar la cueva jugable (X 2200..7500, Z hasta 1840).
        above = x>0 and x<24000 and abs(y)<9600 or (x>8500 and -14500<y<-9600)
        if above: x=22000+radius*.22
        cliff(x,y,radius*.18,U(.22,.51)*radius,c)
for x in range(-9900,2600,600):
    for s in [-1,1]:
        cliff(x,s*5060,860,U(510,3700) if s>0 else U(60,630),0)
for y in range(-4800,4900,600):
    cliff(-10000,y,930,U(2000,5100),0)
    if abs(y)>=3000:
        cliff(2580,y,880,U(2200,4100),14)
# Bóveda continua para evitar las esquinas del cielo cúbico.
sky=[[(26000*cos(t)*cos(i*pi/32),26000*cos(t)*sin(i*pi/32),26000*sin(t))
      for i in range(64)] for t in [j*pi/48 for j in range(-2,24)]]
loft(sky,11,False)
face(sky[-1],11)
for s in [-1,1]:
    # Cornisa lateral y borde de la playa de maniobras.
    for x in range(-9240,1900,680):
        box((x,s*4400,75),(685,110,175),0)
        box((x,s*4400,174),(655,125,25),3)
    for k in range(6):
        cliff(-8600+k*1580,s*5600,1450,U(2400,4300),0)

# Anillo de atraque con juntas, segmentos de pintura y luces empotradas.
with con(T((-6000,0,0))):
    lathe((0,0,0),[(1640,-15),(1620,8),(1540,12)],5,64)
    for i in range(64):
        with con(T(yaw=i*360/64)):
            for a,b,z,c in [(1160,1510,13,5),(1310,1390,14,3 if i%4 else 9)]:
                face([(r*cos(t),r*sin(t),z) for r,t in [(a,0),(b,0),(b,.097),(a,.097)]],c)
            if i%4==0: box((1530,0,14),(35,85,5),8)

# Portal octogonal, marcos sucesivos y galerías habitables.
for s in [-1,1]:
    box((2130,s*1600,690),(410,1300,1400),4)
    for x in (1700,1900,2110):
        box((x,s*997,384),(165,190,800),7)
        rod((x,s*996,760),(x,s*675,1120),122,7,8)
        box((x,0,1120),(165,1380,180),7)
        box((x,s*891,433),(48,19,480),8)
    for z in (310,505):
        with con(T((1605,s*1000,z),roll=23*s)):
            box((0,0,0),(12,197,62),9)
box((2150,0,1520),(550,4400,738),4)
box((2010,0,1920),(940,5100,120),5)
for x in (1700,2000):
    box((x,0,1022),(78,630,20),8)

def rail(x,y,z,length):
    for h in (50,100):
        box((x,y,z+h),(length,7,8),3)
    for i in range(0,length+1,150):
        box((x-length/2+i,y,z+50),(8,8,104),3)

def cabin(x,y,z,yaw):
    with con(T((x,y,z),yaw)):
        box((0,0,-51),(1090,870,105),2)
        rail(0,-410,0,1050)
        box((0,48,238),(980,571,475),9)
        box((0,48,106),(992,578,125),7)
        box((0,48,486),(1050,632,49),5)
        box((0,-248,304),(932,26,150),2)
        for i in range(-3,4):
            box((i*127,-265,306),(106,9,87),8 if i%3 else 5)
        for s in [-1,1]:
            box((s*478,48,249),(44,603,480),5)
            rod((s*412,-314,-90),(s*412,218,-570),39,4,4)
            box((s*423,231,-550),(70,75,1100),4)
        box((240,60,571),(320,310,150),5)
        rod((-333,60,500),(-333,60,904),8,2)
        disc((-333,60,903),18,19,8)

for i in range(6):
    x=-3910+i*1030
    cabin(x,3550,810+i*154,-43)
    if i>1: cabin(x,3860,1740+i*151,-34)
    cliff(x,3950,900,640+i*135,0)
for i in range(4):
    cabin(2290,-1380+i*1000,2020, -90)
    if i>0: cabin(2830,-1230+i*1000,2790,-90)
    for y in [-1750+i*1000,-1060+i*1000]:
        box((1630,y,1490),(90,90,940),5)
        rod((1610,y,1180),(1440,y,1850),28,7,4)
        box((1580,y,1450),(38,101,95),3)
for y in (-1570,1570):
    for z in (335,825):
        box((1918,y,z),(52,936,70),7)
    for j in range(6):
        box((1890,y-313+125*j,590),(53,58,359),4)
with con(T((1560,0,1980),90)):
    rail(0,0,0,4350)

# Excavadora de rueda de cangilones a la izquierda del acceso.
with con(T((540,-1740,0),-27)):
    for s in (-1,1):
        box((s*361,0,164),(292,1220,332),2)
        for k in range(-2,3):
            rod((s*505,230*k,160),(s*530,230*k,160),110,5,10)
    box((0,0,488),(1160,1210,336),7)
    box((0,0,725),(930,1020,140),4)
    cabin(0,0,836, -90)
    for s in [-1,1]:
        rod((s*320,-490,651),(s*320,0,1950),65,3,4)
        rod((s*320,490,651),(s*320,0,1950),65,3,4)
        rod((s*320,0,1950),(s*180,-1780,1210),11,2)
    box((0,0,1960),(800,180,150),7)
    with con(T((0,-2070,1540),roll=-18)):
        for s in [-1,1]:
            for z in [-140,140]: box((s*178,1060,z),(70,2120,65),7)
            for i in range(10):
                rod((s*178,i*210,-140),(s*178,(i+1)*210,140),22,3,4)
        box((0,1060,0),(310,2100,182),5)
        rod((-148,0,0),(148,0,0),551,4,24)
        rod((-164,0,0),(164,0,0),463,2,24)
        rod((-218,0,0),(218,0,0),159,3,12)
        for i in range(12):
            with con(T(roll=i*30)):
                box((0,302,0),(353,334,76),4)
                with con(T((0,574,0),roll=-25)):
                    box((0,0,0),(401,221,103),3)
                    box((0,90,69),(410,46,199),4)

# Viaducto y líneas combadas entre torres.
box((0,-7400,1410),(14500,385,163),14)
for x in range(-7000,7400,1400):
    base=400 if x==7000 else -575
    box((x,-7400,(1415+base)/2),(202,380,1415-base),14)
    rod((x,-7400,240),(x+760,-7400,1410),70,14,4)
prev=None
for x,y,z in [(-7900,-3230,1640),(-4480,-3450,1760),(-2140,-3150,1290),(615,-2220,1750)]:
    for s in [-1,1]:
        rod((x+s*195,y,0),(x+s*62,y,z),56,7,4)
    box((x,y,z),(396,148,132),4)
    if prev:
        for j in [0,1]:
            def wire(t):
                return prev.lerp(V((x,y,z)),t)+V((j*90,j*76,-(1400+j*535)*t*(1-t)))
            for i in range(16): rod(wire(i/16),wire((i+1)/16),9,2,5)
    prev=V((x,y,z))

def track(t):
    return (-9360+11600*t,650+1700*(1-t*t*(3-2*t))+280*sin(2*pi*t),3)
for i in range(29): tramo(track(i/29),track((i+1)/29))
for x,y in [(-4200,2580),(-3050,2270),(-2410,2040),(-800,1200)]:
    vagoneta((x,y,-14),-20)
for x,y in [(-3620,-730),(-1740,1820),(-2650,-1380),(-6650,1990),(-4890,1600)]:
    for j in range(13):
        roca((x+U(-200,200),y+U(-105,105),-4),U(20,96),random.choice([0,6,14]),.64,6,3)
for i in range(190):
    x=U(-9100,1400)
    y=random.choice([-1,1])*U(2670,4340)
    roca((x,y,0),U(21,198),random.choice([0,1,6,14]),U(.45,1.1),6,3)
for x,y in [(-5420,3100),(-3880,-2000),(1210,1630),(-7930,-1850)]:
    for i in range(9):
        h=U(24,88)
        p=(x+U(-105,105),y+U(-111,111),0)
        lathe(p,[(6,0),(4,h)],5,6)
        lathe(p,[(h*.44,h),(h*.28,h*1.13),(2,h*1.18)],10,8)
# Afloramientos de arenisca fracturada a los pies de los acantilados.
for s in (-1,1):
    for i in range(45):
        cliff(U(-9000,1000),s*U(3960,4450),U(125,440),U(200,1280),random.choice([0,14,6]),-185)
for i in range(260):
    x=U(-4150,1430)
    y=U(-2500,2400)
    if abs(y)>760 and abs(y-track((x+9360)/11600)[1])>160:
        roca((x,y,-2),U(8,43),random.choice([0,1,6]),.38,5,3)
# Techo parcial de la cantera. Dejar libre el corredor vertical de la nave.
for i in range(13):
    x=-8000+i*655
    cliff(x,-7070,2360,U(5600,7480),0)
    roca((x,-5150,U(4250,5000)),U(1340,1860),0,.56,8,4)
for i in range(8):
    roca((-4310+i*414,-3790,4930+i*84),1060,0,.53,7,4)
exec(compile((D/'Abandono.py').read_text(encoding='utf8'),'Abandono.py','exec'))
save('Colonia')
exec(compile((D/'LuzColonia.py').read_text(encoding='utf8'),'LuzColonia.py','exec'))
exec(compile((D/'Lanzadera.py').read_text(encoding='utf8'),'Lanzadera.py','exec'))

# Previsualización en Minas.blend. Unreal usa los materiales de ImportarMinas.py.
for texture, meshes in [('Colonia',['Colonia','Tren','Lanzadera']),
                        ('Explanada',['Explanada']),('Rayos',['Rayos'])]:
    preview=bpy.data.materials.new('M_'+texture)
    preview.use_nodes=True
    nodes=preview.node_tree.nodes
    links=preview.node_tree.links
    tex=nodes.new('ShaderNodeTexImage')
    tex.image=bpy.data.images['T_'+texture]
    links.new(tex.outputs[0],nodes['Principled BSDF'].inputs['Base Color'])
    for name in meshes:
        obj=sc.objects['SM_M_'+name]
        obj.data.materials[0]=preview
        if name in ('Lanzadera','Tren','Rayos'):
            obj.hide_set(True)
            obj.hide_render=True
