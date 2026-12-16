# Casco modular en centímetros, relativo al componente Cuerpo de ANaveExterior.
def section(x,w,lo,hi):
    h=hi-lo
    return [V((x,w*y,lo+h*z)) for y,z in
            [(-.68,0),(.68,0),(1,.32),(1,.59),(.63,1),(-.63,1),(-1,.59),(-1,.32)]]

def armor(stations,colors,gap=.013):
    sections=[section(*p) for p in stations]
    loft(sections,2)
    for a,b in zip(sections,sections[1:]):
        for i,c in enumerate(colors):
            if c is None: continue
            panel=[a[i-1],a[i],b[i],b[i-1]]
            center=sum(panel,V())/4
            edge=[p.lerp(center,gap) for p in panel]
            n=(edge[1]-edge[0]).cross(edge[2]-edge[0]).normalized()
            loft([edge,[p+n*6 for p in edge]],c)

armor([(-1050,445,0,532),(-876,515,0,585),(-337,529,0,613),
       (140,512,0,588),(575,460,0,511)],
      [9,2,5,9,9,9,9,9])
# Cabina acristalada, morro biselado y bandas laterales.
armor([(575,460,0,511),(697,453,12,482),(1050,335,62,277),(1210,258,110,204)],
      [9,5,9,9,2,2,2,9])
rod((689,0,486),(1054,0,281),12,5,6)
box((1216,0,160),(17,334,33),2)
for s in [-1,1]:
    box((1226,s*110,157),(8,86,17),10)
    with con(T((0,s*513,0),-s*2)):
        box((-85,0,239),(887,40,120),2)
        box((-85,s*23,216),(880,7,14),7)
        for i in range(6):
            box((-436+i*130,s*24,264),(79,9,21),10)
    # Alas barridas y doble carenado de motor.
    loft([[(-997,s*356,z),(-887,s*886,z-55),(-406,s*879,z-52),(216,s*354,z)]
          for z in (224,310)],9)
    with con(T((0,s*720,0))):
        armor([(-1090,171,114,420),(-990,195,95,449),(-870,204,86,463),
               (-512,188,100,449),(-279,152,157,377),(-135,81,198,316)],
              [9,2,5,9,9,9,9,9])
        rod((-1129,0,270),(-1080,0,270),143,2,12)
        rod((-1131,0,270),(-1125,0,270),114,10,12)
        box((-740,s*201,258),(438,15,88),2)
        for j in range(5):
            box((-885+j*74,s*210,259),(28,9,59),10)
        for j in range(7):
            box((-861+j*43,0,462),(23,121,11),5)
        box((-431,s*176,258),(65,25,71),7)
        with con(T((-760,0,473),pitch=-18)):
            box((0,0,0),(315,34,68),9)
            box((-135,0,43),(45,24,25),10)
    # Escotilla de popa alrededor de la bisagra y tren de aterrizaje original.
    box((-1063,s*222,238),(38,50,477),5)
    box((-1086,s*221,253),(12,17,312),10)
    box((-1065,s*313,213),(41,117,186),2)
    for z in (167,215,263):
        box((-1089,s*310,z),(10,75,18),10)
    for x in (-750,-215,250):
        for j in range(4):
            px=x+34*j
            roof=float(np.interp(px,[-876,-337,140,575],[585,613,588,511]))
            box((px,s*161,roof+4),(21,83,26),2)
box((-1055,0,246),(14,389,482),2)
for s in (-1,1):
    box((-1069,s*84,190),(16,160,310),5)
    box((-1080,s*82,210),(12,121,28),10)
    for k in range(4):
        box((-1080,s*82,64+k*22),(12,115,9),2)
box((-1074,0,483),(44,394,32),10)
box((-1067,0,35),(22,358,15),3)
save('Lanzadera',False)
for x,y in [(700,380),(-650,420)]:
    for s in [-1,1]:
        with con(T((x,y*s,0),yaw=0 if x>0 else 180)):
            box((0,0,-158),(182,115,23),2)
            box((0,0,-140),(125,86,17),5)
            rod((0,0,-135),(-113,0,52),33,5,8)
            rod((-33,0,-91),(-107,0,47),41,9,8)
            rod((0,0,-124),(84,0,66),14,2)
            rod((0,-44,-122),(0,44,-122),27,3)
            box((0,0,-74),(55,55,69),2)
save('Tren',False)
