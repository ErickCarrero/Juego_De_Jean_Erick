from PIL import Image, ImageDraw
import numpy as np, math
rng=np.random.default_rng(17)
N=512
Y,X=np.mgrid[:N,:N]
palette=['22212a','383743','37343e','241b1c','73181c','c18a50','312d30','17161c','ac7353','ac794d','69432c','dbba88','393641','73121a','e2cead','524046']
base=np.zeros((2048,2048,3),np.uint8)
orm=base.copy()
normal=base.copy()
for i,c in enumerate(palette):
    rgb=bytes.fromhex(c)
    noise=rng.normal(size=X.shape)
    grain=rng.normal(size=(1,N))
    weave=np.cos(X*1.56)*np.sin(Y*1.56)
    v=noise*.035+weave*.046+.04*np.sin(X*.06+Y*.012)*np.sin(Y*.08)
    if i in (9,10):
        v=noise*.05+.1*grain+.08*np.sin(X*.49)+.04*np.sin(Y*.65)+.06*np.sin(X*.15)
    if i in (5,6,11): v=noise*.05+.04*np.sin(X*.3+Y*.04)
    mask=Image.new('L',(N,N))
    d=ImageDraw.Draw(mask)
    if i==12:
        for x in range(0,560,128):
            for j in range(3):
                r=66-10*j
                d.arc((x-r,485-r,x+r,485+r),180,360,235,5)
            for s in [-1,1]:
                d.polygon([(x,424),(x+23*s,390),(x+17*s,415),(x+38*s,409),(x+20*s,430)],200)
            d.polygon([(x,412),(x-8,387),(x,363),(x+8,387)],255)
            for j in range(3):
                r=44-11*j
                d.arc((x+64-r,482-r,x+64+r,482+r),180,360,240,6)
        d.rectangle((0,480,511,487),235)
        d.line((0,493,511,493),170,3)
    if i==13:
        for x in [24,487]:d.line((x,0,x,511),140,6)
        d.ellipse((72,325,440,446),outline=205,width=5)
        for a in range(6):
            pts=[]
            for k,t in [(0,30),(-.41,99),(0,178),(.41,99)]:
                b=a*math.pi/3+k
                pts.append((256+t*math.sin(b),385+t*.33*math.cos(b)))
            d.polygon(pts,200)
    f=np.asarray(mask)[:,:,None]/255
    h=slice((i//4)*N,(i//4+1)*N),slice(i%4*N,(i%4+1)*N)
    base[h]=np.clip(((1-f)*list(rgb)+f*[200,160,112])*(1+v[:,:,None]),0,255)
    orm[h][...,0]=255
    orm[h][...,1]=np.clip(([208,195,201,143,178,88,98,155,152,182,163,96,190,190,147,150][i])+v*105,35,248)
    orm[h][...,2]=220 if i in (5,6,11) else 0
    dy,dx=np.gradient(v+f[:,:,0]*.25)
    norm=np.stack([-dx,dy,np.ones_like(v)],2)
    normal[h]=(norm/np.linalg.norm(norm,axis=2)[:,:,None]*.5+.5)*255
for name,img in zip(['Color','ORM','Normal'],[base,orm,normal]):
    Image.fromarray(img).save('T_Ronin_'+name+'.png')
