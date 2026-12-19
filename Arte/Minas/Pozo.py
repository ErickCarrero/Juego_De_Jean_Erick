# Cámara de extracción de Veta-9. Se ejecuta en el contexto de Minas.py.
random.seed(923)
rng=np.random.default_rng(908)
CX=8450
R=4500
atlas=np.empty((2048,2048,3))
emission=np.zeros_like(atlas)
palette=['233e53','385568','172b39','b95422','71392a','424e59','6e7b83','da8b2b',
         'ffdb86','df8121','68ffec','199b9f','2a7389','405664','264559','174452']
v,u=np.indices((256,256))
for k,hue in enumerate(palette):
    base=np.array(list(bytes.fromhex(hue)))
    coarse=up(rng.normal(size=(6,10)),256)
    flake=up(rng.normal(size=(43,37)),256)
    pigment=np.floor(coarse*2)*4+flake*4+up(rng.normal(size=(178,130)),256)*2
    if k in (0,1,14,15): pigment*=.49
    if k in (3,4,5,6,7,9):
        edge=np.minimum.reduce([u,v,255-u,255-v])
        pigment+=np.where(edge<13,19,0)-np.where(edge<9,48,0)
        pigment-=np.where((coarse*.55+flake+.09*np.maximum(0,19-edge))>1.9,64,0)
    for level in range(4):
        y0=(k//8+2*level)*256
        x0=k%8*256
        tile=np.s_[y0:y0+256,x0:x0+256]
        tint=[[.46,.58,.71],[.73,.81,.9],[1,1,1],[1.20,1.13,1.07]][level]
        rgb=(base+pigment[:,:,None])*tint
        if k==9: rgb[((u+v)//55)%2==0]*=.24
        if k in (8,10): emission[tile]=base
        if k==11: emission[tile]=rgb*.29
        atlas[tile]=rgb
guardar_png(atlas,'T_Pozo',False)
guardar_png(emission,'T_Faros',False)

def face(pts,c):
    original(pts,c)
    a,b,d=[M@V(p) for p in pts[:3]]
    n=(b-a).cross(d-a).normalized()
    diffuse=n.dot(V((-.57,-.3,.76)))
    level=min(3,max(0,int(1.73+diffuse*1.65+U(-.24,.24))))
    if c in (8,10): level=3
    if a.z < -U(4700,7350) and c in (0,1,2,14,15):
        c=12
    if a.z < -6000 and c in (3,4,5,6): c=15
    for j in range(-len(pts),0):
        s,t=uvs[j]
        uvs[j]=((c%8+(4*s)%1)/8,1-(2*level+c//8+(4*(1-t))%1)/8)

def polar(a,r,z):
    return V((CX-r*cos(a),-r*sin(a),z))

def beam(p,q,w,h,c):
    p,q=V(p),V(q)
    delta=q-p
    with con(T((p+q)/2,yaw=math.degrees(math.atan2(delta.y,delta.x)),
               pitch=math.degrees(math.atan2(delta.z,math.hypot(delta.x,delta.y))))):
        box((0,0,0),(delta.length+3,w,h),c)

def lamp(p,h=145):
    with con(T(p)):
        box((0,0,h/2),(23,23,h),2)
        box((0,0,h),(46,46,85),8)
        for z in (h-47,h+47): box((0,0,z),(64,64,11),4)
        for x in (-23,23):
            for y in (-23,23): box((x,y,h),(5,5,89),2)

# Estratos verticales. Se dejan dos pasos abiertos a los túneles.
salas={5:8,8:10,10:7}
count=96
levels=[-11600,-8550,-6700,-5200,-4000,-3350,-1900,-350,1370,3100,5700,8050]
wall=[[polar(i*2*pi/count,U(5520,6130),z+U(-110,110)) for i in range(count)] for z in levels]
for ring in wall:
    for p in ring:
        if p.z>1000: p.x=max(p.x,3570)
for i in range(count):
    puerta=next((k for k in salas if abs(i-4*k)<=1),None)
    entrance=min(i,count-1-i)<3
    exit_side=45<=i<51
    for j,(a,b) in enumerate(zip(wall,wall[1:])):
        if (entrance and j==7) or (exit_side and j==5): continue
        if puerta:
            suelo=-300*(puerta-1)
            if levels[j]<suelo+700 and levels[j+1]>suelo-160: continue
        nxt=(i+1)%count
        face([a[i],a[nxt],b[nxt],b[i]],random.choice([0,0,1,14,15]))
    if any(abs(i-4*k-.5)<2.6 for k in salas): continue
    if entrance or exit_side or i<5 or i>=count-5: continue
    p=polar(i*2*pi/count,5790,0)
    for j in range(3):
        lo=-10500+5100*j+U(-400,300)
        r=U(214,495)
        with con(T((p.x,p.y,lo),yaw=i*360/count)):
            lathe((0,0,0),[(r*.6,0),(r,720),(r*.9,3600),(r*.66,U(5100,6300))],
                  random.choice([0,1,14,15]),6,.13)
# Bóveda abovedada contenida dentro de la montaña.
loft([[polar(i*pi/32,r,z) for i in range(64)] for r,z in
      [(6400,5700),(4740,7150),(1100,7870)]],2,False)
disc((CX,0,7870),1130,100,2,32)
for i in range(18):
    x,y=U(4050,4480),-7550+900*i
    h=U(6800,9630)
    with con(T((x,y,1750),yaw=U(-15,15))):
        loft([[(r*cos(a),r*sin(a),z+U(-290,290)) for a in [j*pi/4 for j in range(8)]]
              for r,z in [(1060,0),(1160,h*.34),(910,h*.68),(610,h-1750)]],14)
disc((CX,0,-10700),7100,130,11,48)

# Portal y tramo de enlace en cada extremo.
for start,end,z in [(2200,3580,0),(13320,14700,-3000)]:
    mid=(start+end)/2
    box((mid,0,z-49),(end-start+20,1960,98),5)
    box((mid,0,z+1060),(end-start+20,2010,112),2)
    for side in (-1,1):
        box((mid,side*943,z+480),(end-start,100,1090),0)
        for x in range(start+70,end,395):
            box((x,side*839,z+430),(100,96,905),4)
            beam((x,side*824,z+734),(x,side*549,z+979),110,90,3)
            box((x,side*780,z+355),(38,24,244),8)
    for x in range(start+70,end,395):
        box((x,0,z+968),(114,1190,96),4)
        box((x,0,z+914),(68,358,14),8)
    apron=3950 if z==0 else 12950
    box((apron,0,z-65),(1340,2050,130),4)
    for j in range(-2,3):
        box((apron,j*398,z-8),(1334,395,20),5)
    lip=apron+(636 if z==0 else -636)
    box((lip,0,z+4),(60,2010,6),9)
    for x in [apron-510,apron,apron+510]: lamp((x,958,z))
    box((apron,955,z+77),(1300,20,22),3)
    box((apron,955,z+129),(1300,20,16),3)
    for y in (-870,-285,285,870):
        foot=start if z==0 else end
        beam((lip,y,z-142),(foot,y,z-1090),73,102,4)
        beam((lip,y,z-142),(foot,y,z-142),73,92,5)
    for y in (-921,921):
        box((mid,y,z+1160),(1810,180,320),4)
    box((mid,0,z+1160),(1810,1720,270),2)
    for y in range(-800,801,400):
        box((mid,y,z+1150),(1840,59,335),5)

# Pasarela continua. Cada tramo alterna una meseta con una rampa.
def deck(a,b,z1,z2,r,width,detail):
    def pt(t,offset,h):
        return polar(a,r+offset,z1+h).lerp(polar(b,r+offset,z2+h),t)
    w=width/2
    loft([[pt(t,s,h) for t,s in [(0,w),(1,w),(1,-w),(0,-w)]] for h in (-83,0)],5)
    for s in [-w,w]:
        beam(pt(0,s,-52),pt(1,s,-52),24,71,4)
        beam(pt(0,s*.91,3),pt(1,s*.91,3),32,5,7)
        # Sin baranda transversal en los dos accesos a la explanada.
        tramo=round(a*12/pi)
        if detail and b-a<.08 and tramo in (salas if s>0 else (3,7)): continue
        if detail and a>=pi/12-.0001 and b<=11*pi/12+.0001:
            for t in (0,.5):
                beam(pt(t,s,0),pt(t,s,112),11,11,3)
            for h in (60,112): beam(pt(0,s,h),pt(1,s,h),9,11,7)
    if detail:
        for t in (.03,.49):
            beam(pt(t,-w,1),pt(t,w,1),12,4,2)
    beam(pt(0,-w,-90),pt(0,1840,-90),57,58,4)
    beam(pt(0,-w,-102),pt(0,1830,-771),45,46,2)
    if not detail and round(a*12/pi) in ((3,7,16) if z1>0 else (2,7,21)): return
    if not detail:
        for t in (0,.33,.66):
            beam(pt(t,-w,0),pt(t,-w,90),14,14,4)
        beam(pt(0,-w,90),pt(1,-w,90),10,10,3)
        beam(pt(0,-w,-285),pt(1,-w,-285),23,25,2)
        for t in (0,.25,.5,.75):
            beam(pt(t,-w,-65),pt(t+.25,-w,-285),20,20,4)
    if detail and a<pi/12: return
    if detail: lamp(pt(0,-w,0))
    else: lamp(pt(.5,-w,0),100)

for i in range(12):
    a=i*pi/12
    z=-300*max(0,i-1)
    deck(a,a+pi/40,z,z,R,818,True)
    deck(a+pi/40,a+pi/12,z,z-(300 if 0<i<11 else 0),R,818,True)
    if i==2:
        with con(T(polar(a+.035,R+610,z),math.degrees(a+.035))):
            box((0,0,-60),(895,920,117),5)
            box((-260,0,304),(158,856,617),4)
            box((-173,0,221),(31,495,445),2)
            box((-147,0,502),(56,565,33),8)
            for s in (-1,1):
                box((-127,s*293,240),(89,76,500),3)
                box((-118,s*294,485),(99,87,83),7)
            for z0 in (100,195,290,385):
                box((-150,0,z0),(18,473,18),5)

# Galerías abandonadas en las paredes inferiores y puentes en altura.
for turn in range(3):
    for i in range(24):
        a=i*pi/12
        z=-3980-turn*1880
        def step(angle): return z+300*sin(angle*3+turn)
        # Sector 16: un solo tablero inclinado siguiendo los raíles de extremo a extremo.
        if i==16 and turn!=1:
            deck(a,a+pi/12,step(a),step(a+pi/12),4580-110*turn,412,False)
            continue
        if i in (3,4) and turn!=1:
            # Dos plataformas de mantenimiento por vano. Saltos cortos en ambos sentidos.
            for fraccion in (.25,.75):
                ang=a+fraccion*pi/12
                with con(T(polar(ang,4580-110*turn,step(ang)),math.degrees(ang))):
                    box((0,0,-42),(412,366,84),4)
                    box((0,0,0),(405,345,8),5)
                    for s in (-1,1):
                        box((0,156*s,5),(404,32,6),9)
                        box((192*s,0,6),(18,200,7),10)
            continue
        deck(a,a+pi/12,step(a),step(a+pi/12),4580-110*turn,485,False)
        if i%4==2:
            with con(T(polar(a,5010,step(a)),math.degrees(a))):
                box((-140,0,-67),(960,814,119),5)
                box((-169,0,215),(235,684,430),4)
                box((-40,0,186),(55,453,371),2)
                box((-10,0,372),(55,463,32),8)
                for s in (-1,1): box((-27,s*281,196),(110,70,388),3)
for z in (1740,3620):
    for i in range(3,19):
        a=i*pi/12
        deck(a,a+pi/12,z,z,4860,388,False)
    for i in range(0,9):
        x=10600
        y=-4500+i*1000
        box((x,y+500,z-90),(291,1000,180),2)
        beam((x-150,y,z-70),(x-150,y+1000,z-498),44,55,4)
        box((x,y,z-290),(334,92,510),4)
        # Luces en el borde. Reservar el desembarco del centro de operaciones.
        if i and not (i==3 and z==3620):lamp((x-132,y,z),110)
        for k in range(5):
            a=y+k*200
            if abs(a+100)>4190:continue
            for lado in [-1,1]:
                if lado==-1 and z==3620 and -1500<=a<-900:continue
                box((x+lado*137,a+100,z+89),(9,203,12),7)
                box((x+lado*137,a,z+44),(11,11,91),2)
                box((x+lado*116,a+100,z+1),(12,200,2),3)

# Broca suspendida. Hélice continua de acero y dientes intercambiables.
with con(T((8860,1230,-1290),pitch=-13,roll=-11)):
    for r,z,h,c in [(950,15,190,5),(1000,175,196,3),(930,365,235,2),
                    (970,520,86,5),(910,780,440,4),(947,1050,98,7),
                    (917,1380,582,3),(948,1700,106,5),(792,2040,655,4),
                    (825,2400,166,2),(715,2890,860,3),(697,3480,340,5)]:
        disc((0,0,z),r,h,c,20)
    for i in range(16):
        with con(T(yaw=i*22.5)):
            box((952,0,353),(62,118,232),5)
            box((926,0,777),(78,87,426),2)
            box((932,0,1370),(38,294,246),9 if i%2 else 4)
            box((789,0,2070),(113,122,625),5)
            box((712,0,2900),(28,167,563),2)
            if i%2==0:
                box((986,0,195),(42,163,47),8)
                box((944,0,1590),(45,178,24),8)
            if i%4==0:
                box((962,0,1310),(190,286,650),4)
                rod((1052,-172,1460),(1052,172,1460),140,5,12)
                rod((1052,-193,1460),(1052,193,1460),78,2,12)
                for side in (-1,1):
                    rod((1060,side*92,1480),(1880,side*139,8410),31,2)

exec(compile((D/'Operaciones.py').read_text(encoding='utf-8-sig'),'Operaciones.py','exec'))
for x,y,z in [(3460,-816,0),(3710,-799,0),(3480,652,0),(12800,806,-3000)]:
    with con(T((x,y,z),U(-13,13))):
        box((0,0,103),(210,191,205),4)
        for h in (14,188): box((0,0,h),(226,206,24),5)
        for s in (-1,1): box((s*79,0,106),(15,211,190),7)
for p in [(3550,-536,0),(4490,-792,0),(3800,590,0),(13460,-734,-3000)]:
    for i in range(13):
        h=U(24,106)
        a=(p[0]+U(-104,108),p[1]+U(-95,94),p[2])
        lathe(a,[(7,0),(4,h)],12,6)
        lathe(a,[(h*.38,h),(h*.32,h*1.12),(4,h*1.19)],10,7)
exec(compile((D/'Galerias.py').read_text(encoding='utf-8-sig'),'Galerias.py','exec'))
# Nido de contención cerrado. El siguiente nivel no está abierto.
with con(T((8425,855,-4080))):
    lathe((0,0,0),[(58,-550),(618,-133),(718,-89),(751,-33),(740,0),(0,0)],2,32)
    for i in range(16):
        with con(T(yaw=i*22.5)):
            box((702,0,3),(55,255,31),5)
            box((704,0,21),(21,170,7),8)
            if i%4==0:
                rod((647,0,-80),(1810,0,-1710),23,4)
                rod((1810,0,-1710),(3330,0,-2020),18,5)
save('Pozo')
with con(T()):
    def radius(z): return 48+(z+1970)*.42
    lathe((0,0,0),[(43,-1970),(848,-62),(885,110)],2,16)
    for i in range(84):
        pair=[]
        for j in (i,i+1):
            z=-1960+j*22
            a=j*pi/11
            r=radius(z)
            edge=min(182,r*.39)
            pair.append([(d*cos(a),d*sin(a),z+h) for d,h in
                         [(r-60,-85),(r+edge,-161),(r+edge,35),(r-16,126)]])
        loft(pair,6 if i%4 else 5,False)
        if i%3==0:
            with con(T((r*cos(a),r*sin(a),z),yaw=math.degrees(a),pitch=-17)):
                box((edge,0,-42),(edge,93,173),4)

    for i in range(12):
        with con(T(yaw=30*i)):
            box((831,0,-98),(69,137,89),7)
            box((867,0,-98),(7,83,48),8)
save('Broca')
# Roseta de cuarzo. Cada prisma se reutiliza con su propio giro y escala.
n=7
def gema(j,r,h,t=0):
    a=(j+t)*2*pi/n
    return (r*cos(a),r*sin(a),h)
for j in range(n):
    p,q=j,j+1
    a,b=gema(p,139,0),gema(q,139,0)
    c,e=gema(p,164,591,.19),gema(q,164,591,.19)
    f,g=gema(p,114,742,.46),gema(q,114,742,.46)
    face([a,b,c],12 if j%2 else 15)
    face([b,e,c],11 if j%3 else 10)
    face([c,e,f],10 if j%3==0 else 11)
    face([e,g,f],12)
    face([f,g,(29,-8,913)],10 if j%2 else 11)
    rod(c,f,3,10,4)
    if j%2:rod(a,c,2,8,4)
save('Prisma',False)
for part in ('Broca','Prisma'):
    ob=sc.objects['SM_M_'+part]
    ob.hide_set(True)
    ob.hide_render=True


# Niebla luminosa acumulada en capas bajo la última pasarela.
mist=field(8,8)*.15+field(23,23)*.09+field(63,63)*.05
opacity=np.clip(.47+mist,0,1)
guardar_png(opacity[:,:,None]*[30,211,187],'T_Vapor',False)
for i in range(9):
    z=-3750-721*i
    with con(T((CX,0,z),yaw=i*37)):
        original([(-6250,-6250,0),(6250,-6250,0),(6250,6250,0),(-6250,6250,0)],0)
        uvs[-4:]=[(0,1),(1,1),(1,0),(0,0)]
save('Vapor',False)

# Vista de trabajo de Blender, después de exportar los FBX en sus pivotes.
for part in ('Cueva','Industria','Gruta','Brillo'):
    sc.objects['SM_M_'+part].location=(12500,0,-3000)
sc.objects['SM_M_Vapor'].hide_set(True)
sc.objects['SM_M_Vapor'].hide_render=True
sc.objects['SM_M_Losa'].hide_set(True)
preview=bpy.data.materials.new('M_Pozo')
preview.use_nodes=True
shader=preview.node_tree.nodes['Principled BSDF']
for tex,socket in [('T_Pozo','Base Color'),('T_Faros','Emission Color')]:
    source=preview.node_tree.nodes.new('ShaderNodeTexImage')
    source.image=bpy.data.images[tex]
    preview.node_tree.links.new(source.outputs[0],shader.inputs[socket])
shader.inputs['Emission Strength'].default_value=5
for piece in ('Pozo','Broca','Prisma'):sc.objects['SM_M_'+piece].data.materials[0]=preview
