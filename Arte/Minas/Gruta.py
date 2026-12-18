# Gruta del leviatán. Ejecutar desde Minas.py. Coordenadas relativas al suelo de la gruta.
oldface=face
oldrng=rng
rng=np.random.default_rng(812)
random.seed(812)
U=random.uniform
colors=['111c35','252e50','454568','656579','bbaa9b','877b76','829043','182745',
        '65ffd5','bc7cfa','9563eb','81c9f3','42bdbd','325481','743c38','c4fff8']
emission={8:.73,9:.72,10:.77,11:.45,12:.55,15:1.2}
albedo=np.zeros((2048,2048,3))
lightmap=np.zeros_like(albedo)
yy,xx=np.indices((256,256))
for k,hue in enumerate(colors):
    base=np.array(list(bytes.fromhex(hue)))
    large=up(rng.normal(size=(10,7)),256)
    small=up(rng.normal(size=(41,24)),256)
    grain=up(rng.normal(size=(136,90)),256)
    tone=np.floor(large*1.7)*4+small*3+grain*1.9
    tile=base+tone[:,:,None]
    if k in (0,1,2,7):
        strata=yy+.24*xx+large*6+small*2
        vein=np.abs(np.sin(strata*.044))<.08
        tile+=(large*6+grain*2+np.sin(strata*.09)*3)[:,:,None]
        tile[vein & (small>.1)]*=[1.14,1.19,1.18]
    if k in (4,5):
        cracks=np.abs(xx-120-yy*.32-large*4-small*2)<1.8
        tile[cracks & (yy<105)]*=.45
        moss=large+.48*small+.16*grain+np.maximum(0,46-xx)/30>1.8
        tile[moss]=[107,113,60]+tone[moss,None]
    if k in (8,9,10,12):
        tile*=np.clip(.91+.16*large+.12*np.cos((xx+7*small)/11),.6,1.2)[:,:,None]
    for level in range(4):
        x0=k%8*256
        y0=(k//8+level*2)*256
        region=np.s_[y0:y0+256,x0:x0+256]
        rgb=tile*[[.4,.5,.68],[.65,.71,.87],[.89,.88,1],[1.12,1.07,1.08]][level]
        albedo[region]=rgb
        if k in emission: lightmap[region]=rgb*emission[k]
guardar_png(albedo,'T_Gruta',False)
guardar_png(lightmap,'T_Esporas',False)

def face(pts,c):
    oldface(pts,c)
    a,b,d=[M@V(p) for p in pts[:3]]
    n=(b-a).cross(d-a).normalized()
    level=max(0,min(3,int(1.62+n.dot(V((-.38,.53,.76)))*1.64+U(-.18,.18))))
    if c in (8,9,10,12,15): level=2
    for j in range(-len(pts),0):
        s,t=uvs[j]
        uvs[j]=((c%8+(4*s)%1)/8,1-(2*level+c//8+(4*(1-t))%1)/8)

def ledge(x,y,z,rx,ry,h,c=1):
    ring=[(rx*cos(i*pi/5)*U(.91,1.08),ry*sin(i*pi/5)*U(.91,1.08)) for i in range(10)]
    loft([[(x+a*f,y+b*f,t) for a,b in ring] for f,t in
          [(1.12,z-h),(1,z-min(38,h*.48)),(.92,z)]],c)

def fossil(points,radii,material=4,segments=10):
    # Secciones elípticas perpendiculares al eje curvo.
    rings=[]
    for j,p in enumerate(points):
        tangent=(points[min(j+1,len(points)-1)]-points[max(j-1,0)]).normalized()
        u=tangent.cross(V((1,0,0))).normalized()
        v=tangent.cross(u).normalized()
        ring=[]
        for i in range(segments):
            a=i*2*pi/segments
            ring.append(p+(u*cos(a)+v*.74*sin(a))*radii[j]*U(.94,1.06))
        rings.append(ring)
    loft(rings,material)
    for j in range(1,len(rings)-2):
        if random.random()<.45:
            for i in (3,4,5):
                p=rings[j][i]
                roca(p,radii[j]*U(.12,.33),6,.48,5,3)

def rib(x,y,h,reach,thick):
    pts=[]; sizes=[]
    for i in range(22):
        t=i/21
        a=t*1.84
        pts.append(V((x+550*t+80*sin(4*t),y+reach*(1-cos(a))*.8,-97+h*sin(a))))
        sizes.append(thick*(1-.84*t)*(1+.28*math.exp(-t*20)))
    fossil(pts,sizes)
    for j in [5,13,18]:
        fossil([pts[j-1],pts[j],pts[j+1]],[sizes[j]*1.02,sizes[j]*1.11,sizes[j]*.91],5)

def mushroom(p,h,c):
    x,y,z=p
    r=h*U(.35,.53)
    bend=U(-.17,.17)*h
    rings=[]
    n=14 if h>300 else 8
    for t,w in [(0,.16),(.14,.10),(.54,.058),(.79,.095),(.9,.19)]:
        rings.append([(x+bend*sin(t*pi*.62)+w*h*cos(a),y+w*h*sin(a),z+h*t)
                      for a in [i*2*pi/n for i in range(n)]])
    loft(rings,3 if h>200 else 13)
    x+=bend
    with con(T((x,y,z+h*.84),yaw=U(0,360),roll=U(-9,9))):
        lathe((0,0,0),[(.22*r,-.12*r),(.58*r,.08*r),(.99*r,.16*r),(r,.21*r)],c,n,.025)
        lathe((0,0,0),[(r,.20*r),(.83*r,.38*r),(.57*r,.51*r),(.21*r,.59*r),(r*.025,r*.6)],7 if c==8 else 2,n,.025)
        if h>280:
            for i in range(n*2):
                with con(T(yaw=i*180/n)):
                    rod((r*.19,0,-.14*r),(r*.93,0,.14*r),.008*r,13,4)
                    if i%3==0:
                        dx=U(.5,.91)*r
                        dz=U(-.77,-.08)*r
                        rod((dx,0,.17*r),(dx,0,dz),max(1.5,r*.003),c,5)
                        lathe((dx,0,dz),[(1,-14),(7,0),(1,21)],15,6)
            for i in range(9):
                a=U(0,pi*2)
                lathe((r*.4*cos(a),r*.4*sin(a),r*.49),[(r*.046,0),(r*.012,r*.039)],c,6)

def cluster(p,h):
    for j in range(7):
        l=U(.43,1.24)*h
        with con(T((p[0]+U(-.24,.24)*h,p[1]+U(-.27,.27)*h,p[2]-15),yaw=U(0,360),pitch=U(-27,27))):
            lathe((0,0,0),[(l*.115,0),(l*.13,l*.68),(l*.075,l*.87),(l*.005,l)],10,5,.08)
            rod((l*.13,0,l*.69),(.005*l,0,l),2,9,4)

with con(T((0,0,ZGruta))):
    # El lecho poco profundo es transitable. La orilla comparte vértices entre tramos.
    box((8010,0,-142),(8640,8560,220),0)
    banks=[330,290,110,40,-52,180,369,452,544,698,489,424,476,530,697,630,540,798,843,915,990,950,950]
    heights=[0,0,-4,-15,-7,10,14,24,8,22,33,24,16,17,32,12,0,0,0,0,0,0,0]
    geo=random.Random(539)
    rows=[]
    for j in range(len(banks)):
        row=[]
        for i,t in enumerate((0,.26,.54,.78,1)):
            x=3690+380*j+(geo.uniform(-122,122) if 0<j<22 else 0)
            y=-1280+(1280+banks[j])*t
            z=heights[j]+geo.uniform(-6,4)
            row.append((x,y,z))
        rows.append(row)
    for j in range(22):
        x=3690+380*j
        z=heights[j]
        edge=banks[j]
        a,b=rows[j:j+2]
        bank_color=random.choice([1,2,2,2])
        for i in range(4):
            face([a[i],b[i],b[i+1],a[i+1]],2)
        for p,q in [(a[-1],b[-1]),(b[0],a[0])]:
            # La orilla norte antes caía a plomo de +33 a -32 cm.
            # Compartir vértices con el lecho, incluso en las caras de retorno.
            dy=212 if p[1]>-1200 else -174
            face([p,q,(q[0],q[1]+dy,-36),(p[0],p[1]+dy,-36)],bank_color)
        ledge(x,-820,z-5,520,U(470,820),160,2)
        if j>5 and j<17:
            ledge(x+94,edge-58,z-11,314,U(132,270),92,2)
        if j>4:
            ledge(x,-738,z+U(2,18),U(273,610),U(224,412),123,2)
    state=random.getstate()
    for row in (rows[0],rows[-1]):
        for p,q in zip(row,row[1:]):
            face([p,q,(*q[:2],-58),(*p[:2],-58)],1)
    random.setstate(state)
    for side in [-1,1]:
        box((8090,side*4140,1600),(8890,300,5110),0)
        box((3650,side*3070,1250),(275,2140,3650),1)
        for j in range(24):
            x=3800+j*370
            r=U(421,865)
            lathe((x,side*3740,-300),[(r,0),(r*.89,1360),(r*1.15,2690),(r*.66,4510)],random.choice([0,1,7]),7,.23)
            ledge(x,side*2810,U(310,690),566,890,906,1)
            if side<0: ledge(x,side*1940,U(80,255),536,640,480,1)
            for k in range(2):
                y=U(720,3620)*side
                lathe((x,y,3950),[(U(9,57),-U(410,1530)),(U(155,370),-230),(477,170)],0,7,.14)
    box((8000,0,4040),(9000,8500,340),0)
    box((12060,0,1700),(380,8560,4430),7)
    box((3610,0,3190),(240,8500,1670),0)
    for j in range(19):
        x=U(11470,11960)
        lathe((x,U(-3900,3900),-70),[(457,0),(365,U(1440,2400)),(489,4400)],random.choice([0,1,7]),7,.24)
    for j in range(8):
        x=5880+j*694
        rib(x,-1370-47*j,2210-j*157,2620-j*137,204-j*16)
    # Cráneo en tres cuartos. La órbita queda abierta entre las dos arcadas.
    with con(T((9390,2460,806),yaw=55,pitch=12)):
        ledge(0,0,-355,1480,873,910,1)
        for side in (-1,1):
            with con(T((0,side*461,0),yaw=90)):
                arch=[V((0,552*cos(a),338+426*sin(a))) for a in [k*pi/10 for k in range(11)]]
                fossil(arch,[167,159,112,109,113,128,128,145,155,218,241])
                fossil([V((0,-569,341)),V((0,-216,99)),V((0,202,86)),V((0,591,237))],[175,111,86,144])
            fossil([V((-1170,side*147,-22)),V((-825,side*269,166)),V((-473,side*451,282))],[84,161,189])
            for j in range(6):
                x=-1110+j*184
                lathe((x,side*(162+j*52),j*31),[(4,-U(149,305)),(51,0),(62,85)],4,6)
        roca((679,0,370),525,5,.85,10,6)
        roca((-738,0,256),417,4,.46,9,5)
        roca((0,0,727),492,5,.21,10,5)
        for j in range(6):
            roca((860+167*j,0,268),225-j*13,5,1.25,8,4)
        for j in range(6):
            lathe((350+126*j,0,560),[(96,0),(65,222),(6,U(314,470))],4,7)
    # Terrazas y borde de las caídas de agua.
    for j in range(4):
        ledge(6350+704*j,2010,92+j*118,715,816,630,1)
    for x,y,z,h,c in [(5190,-1120,85,862,8),(6010,1730,125,880,9),
                       (6630,-1510,276,785,8),(8260,-1780,292,932,9),
                       (5660,1550,0,427,8),(7250,2180,210,615,8),
                       (7160,-2280,312,1270,8),(8070,2490,454,740,8),
                       (9310,-2410,335,1060,9),(10870,2960,455,1410,9),
                       (5780,-2410,426,741,8),(8920,3270,530,1100,8)]:
        mushroom((x,y,z-90),h,c)
    # Nido y repisa al fondo, a la altura de las losas móviles.
    ledge(11040,0,520,469,722,598,1)
    lathe((10900,-1030,0),[(330,-70),(287,76),(202,48)],5,12,.12)
    for j in range(8):
        lathe((10900+151*cos(j*.785),-1030+151*sin(j*.785),45),[(32,0),(42,45),(24,93),(5,109)],9,7)
    with con(T((7060,1370,25),yaw=24,roll=-9)):
        ledge(0,0,16,397,270,119,2)
        for s in (-1,1):
            box((0,s*68,20),(578,9,11),14)
            box((0,s*85,157),(295,12,117),14)
            box((0,s*85,215),(311,19,11),5)
            box((s*140,0,159),(16,176,121),14)
            for y in (-68,68):
                rod((s*86,y-14,67),(s*86,y+14,67),41,7,10)
        box((0,0,99),(294,182,17),14)
    # Bloques fracturados con estratos inclinados y derrubios al pie del paredón.
    state=random.getstate()
    for side in (-1,1):
        for j in range(19):
            x=4200+j*410
            y=side*U(2870,3350)
            r=U(230,550)
            z=U(470,910)
            lean=U(-.32,.32)
            for k in range(random.randint(2,6)):
                h=U(138,543)
                with con(T((x,y,z),yaw=U(-32,32),pitch=lean*23)):
                    lathe((0,0,0),[(r*.9,-90),(r,h*.6),(r*.74,h)],random.choice([0,1,7]),7,.21)
                z+=h*.78
                x+=lean*h
                r*=U(.76,1.08)
    random.setstate(state)
save('Gruta')

with con(T((0,0,ZGruta))):
    for j in range(41):
        x=U(4540,11100)
        y=U(-1350,-950) if j%2 else U(1350,1880)
        z=-23 if y<0 or x<5680 else min(430,int((x-5630)/704)*118+46)
        ledge(x,y,z,199,150,z+98,2)
        cluster((x,y,z),U(92,233))
        for i in range(4):
            mushroom((x+U(-135,135),y+U(-118,118),z-22),U(59,201),random.choice([8,8,9]))
    for x,y in [(4970,-845),(5320,921),(6370,-1320),(6830,770),(7560,-972),(8470,890)]:
        ledge(x,y,13,162,180,116,1)
        cluster((x,y,10),161)
        for j in range(7):
            mushroom((x+U(-112,110),y+U(-110,110),0),U(42,141),8)
    for i in range(225):
        x=U(4250,11400)
        y=U(-3280,3280)
        z=U(130,3030)
        r=U(1,6)
        lathe((x,y,z),[(1,-r),(r,0),(1,r)],15,4)
    # Guijarros sin colisión junto al cauce y en la base de las costillas.
    for j in range(1,17):
        for side in (-1,1):
            x,y,z=rows[j][-1]
            if side<0: y=U(-1070,-780)
            for k in range(9):
                size=U(14,84)*(1-k*.085)
                roca((x+U(-145,145),y+U(-82,78),z-size*.17),size,random.choice([1,2,7]),U(.33,.82),7,4)
    for j in range(3):
        x=5860+j*704
        z=92+j*118
        for i in range(20):
            y=1500+22*i
            lower=-12 if j==0 else z-118
            edge=x+U(-71,28)
            roca((edge-137,y,lower+9),U(12,28),8,.43,5,3)
    for x,y,r in [(5120,405,87),(5480,714,114),(5990,523,65),(6220,1080,92),(4720,176,56)]:
        roca((x,y,-31),r,1,.42,8,4)
        for j in range(18):
            a=2*pi*j/20
            b=a+.282
            rod((x+cos(a)*r*1.4,y+sin(a)*r*1.4,-16),(x+cos(b)*r*1.4,y+sin(b)*r*1.4,-16),U(.9,2.6),8,4)
    for j in range(141):
        x=U(4650,9820)
        y=U(-1180,-814)
        roca((x,y,5),U(18,48),6,.32,5,3)
save('Brillo',False)

# Agua con vetas de luz y reflejos estilizados.
def ripples(rows,cols): return up(rng.normal(size=(rows,cols)),2048)
# Ondas cortas y curvas para que los reflejos no formen rayas al girar la cámara.
wave=ripples(65,108)*.19+ripples(32,51)*.29+ripples(14,20)*.31
warp=ripples(22,32)*.72+wave
phase=np.arange(2048)[None,:]*(2*pi*67/2048)+warp*2.6
bright=np.clip((np.cos(phase)-.72)*3.6,0,1)*np.clip(wave+.15,0,1)
water=np.array([15,93,111])+wave[:,:,None]*[26,60,60]+bright[:,:,None]*[61,78,72]
water+=np.clip(ripples(6,12),0,1)[:,:,None]*[73,9,68]
guardar_png(water,'T_Agua',False)
for j in range(4):
    x=5770+j*704
    z=ZGruta+99+j*118
    oldface([(x,1490,z),(x+798,1490,z),(x+798,2420,z),(x,2420,z)],0)
    uvs[-4:]=[(0,.5),(.54,.5),(.54,0),(0,0)]
    if j<3:
        # Lámina curva con espuma al pie. UV continuas desde el borde hasta el remanso.
        lower=ZGruta-18 if j==0 else z-118
        curve=[(x,z,0),(x-42,z-18,-.022),(x-73,lower+19,-.062),(x-119,lower-4,-.08)]
        for (a,h,s),(b,l,t) in zip(curve,curve[1:]):
            oldface([(b,1490,l),(a,1490,h),(a,1950,h),(b,1950,l)],0)
            uvs[-4:]=[(t,.38),(s,.38),(s,0),(t,0)]
oldface([(3790,-2330,-720),(11600,-2330,-720),(11600,3470,-720),(3790,3470,-720)],0)
uvs[-4:]=[(0,2.4),(3.2,2.4),(3.2,0),(0,0)]
save('Agua',False)

v,u=np.ogrid[0:1:2048j,-1:1:2048j]
shafts=np.exp(-u*u*4)*np.clip(.64+.18*ripples(2,39),0,1)*np.sin(pi*v)**.6*(1-v*.84)
guardar_png(shafts[:,:,None]*[66,179,255],'T_LuzGruta',False)
for x,y,w in [(6840,-100,940),(7320,681,376),(8010,-464,605),(9350,640,1430),(10200,-746,760)]:
    a=V((x,y,-680))
    b=a+V((1260,1020,4290))
    side=V((0,w,0))
    oldface([a-side,a+side,b+side*.71,b-side*.71],0)
    uvs[-4:]=[(0,1),(1,1),(1,0),(0,0)]
save('LuzGruta',False)
for name in ('Agua','LuzGruta'):
    sc.objects['SM_M_'+name].location=(12500,0,-3000)
sc.objects['SM_M_LuzGruta'].hide_set(True)
for key,objects in [('Gruta',['Gruta','Brillo']),('Agua',['Agua'])]:
    m=bpy.data.materials.new('M_'+key)
    m.use_nodes=True
    shader=m.node_tree.nodes['Principled BSDF']
    for tex,socket in [('T_'+key,'Base Color'),('T_Esporas','Emission Color')]:
        if key=='Agua' and tex=='T_Esporas': continue
        sample=m.node_tree.nodes.new('ShaderNodeTexImage')
        sample.image=bpy.data.images[tex]
        m.node_tree.links.new(sample.outputs[0],shader.inputs[socket])
    shader.inputs['Emission Strength'].default_value=2.2
    for obj in objects: sc.objects['SM_M_'+obj].data.materials[0]=m
face=oldface
rng=oldrng
