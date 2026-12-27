"""Blender background script. Each tile is painted in sRGB, then packed for texture painting."""
from pathlib import Path
import sys, math
import bpy
import numpy as np

root=Path(__file__).resolve().parent
dest=root.parents[1]/'Content/Slate/Catalogo.png'
blend=root/'Catalogo.blend'
if (dest.exists() or blend.exists()) and '--replace' not in sys.argv:
    raise RuntimeError('Back up manual paint before regenerating with --replace')
N=256
y,x=(np.indices((N,N))+.5)*64/N
atlas=np.zeros((5*N,8*N,4),np.float32)
ink='10152d'
white='fff5cd'
gold='ffb943'
steel='8fa9cf'
aqua='4af6eb'
violet='c175ff'
fire='ff6248'
lime='9ce555'
def rgb(c):
    return np.array(bytes2list(c))/255
def bytes2list(c):
    return list(bytes.fromhex(c))
def paint(mask,c,edge=0):
    a=mask|edge if isinstance(edge,np.ndarray) else mask
    if not a.any():return
    u,v=x[a],y[a]
    t=(u+v-u.min()-v.min())/max(1,np.ptp(u)+np.ptp(v))
    f=np.select([t<.14,t<.47,t<.72],[1.32,1.01,.80],.56)
    tile[a,:3]=np.clip(rgb(c)*f[:,None]+(t<.09)[:,None]*.17,0,1)
    tile[a,3]=1
    if isinstance(edge,np.ndarray):tile[edge,:3]=rgb(ink)
def oval(c,a,b,w,h=None,e=1):
    h=h or w
    r=((x-a)/w)**2+((y-b)/h)**2
    paint(r<=1,c,(r<=1)&(r>max(0,1-e/min(w,h))**2))
def stroke(a,b,d,f,w):
    u,v=d-a,f-b
    t=np.clip(((x-a)*u+(y-b)*v)/max(1,u*u+v*v),0,1)
    return (x-a-t*u)**2+(y-b-t*v)**2<=w*w
def bar(c,a,b,d,f,w=2,e=1):
    paint(stroke(a,b,d,f,w+e),ink)
    paint(stroke(a,b,d,f,w),c)
def p(c,*coords,e=1):
    z=list(zip(*[iter(coords)]*2))
    m=x<0
    edge=x<0
    for (a,b),(d,f) in zip(z,z[1:]+z[:1]):
        if f!=b:m^=((b>y)!=(f>y))&(x<(d-a)*(y-b)/(f-b)+a)
        if e:edge|=stroke(a,b,d,f,e)
    paint(m,c,edge)
def shine(a,b,s=4):
    p(white,a,b-s,a+1,b-1,a+s,b,a+1,b+1,a,b+s,a-1,b+1,a-s,b,a-1,b-1,e=0)
def gem(c,a,b,s):
    p(c,a,b-s,a+s*.7,b-1,a,b+s,a-s*.7,b-1)
    p(white,a,b-s+2,a-1,b,a-s*.7+2,b-1,e=0)
def cage(c):
    for a in (14,26,38,50):bar(steel,a,20,a,45,1)
    bar(gold,14,18,50,18,3)
    bar(gold,14,47,50,47,3)
    oval(c,32,34,10)
    oval(white,29,32,3)
def icon(i):
    if i in (0,5):
        c=lime if i==0 else steel
        p(c,12,10,38,14,34,34,52,41,55,51,15,51,11,42,16,34)
        bar(gold,13,12,37,16,3)
        bar(white,16,50,53,50,2)
        for j in range(3):bar(white,24,21+j*6,34,23+j*6,1)
        if not i:
            for j in range(3):bar(aqua,6,23+j*7,13,23+j*7,1,0)
        else:gem(gold,19,35,8)
    elif i in (1,19):
        c=aqua if i==1 else violet
        p(white,28,26,39,26,34,42,44,50,30,54,22,47)
        oval('9f477e',32,30,23,7)
        p(c,8,31,11,21,23,11,37,8,49,15,56,29,45,33,29,28)
        for a,b,r in [(21,21,4),(35,14,3),(43,24,5)]:oval(white,a,b,r,e=0)
        if i==1:
            bar(lime,44,41,44,55,2)
            bar(lime,37,48,51,48,2)
        else:shine(12,40)
    elif i==2:
        p('e68b50',7,38,37,15,56,24,55,34,25,54,7,47)
        p('ffe4aa',7,38,37,15,56,24,25,45)
        bar(white,23,33,39,21,1,0)
        shine(48,14,7)
    elif i==3:
        p(aqua,17,14,47,14,42,25,35,32,44,39,47,50,17,50,21,39,29,32,19,25)
        p(gold,22,21,42,21,32,30,e=0)
        p(gold,19,48,32,39,45,48,e=0)
        for b in (12,51):bar(gold,14,b,50,b,3)
        bar(white,32,30,32,42,1,0)
    elif i==4:
        for j in range(4):
            b=17+9*j
            if j:bar('42849b',16,b-5,47,b,2.5)
            bar(aqua,16,b+4,47,b-4,3)
        shine(42,10)

    elif i in (6,9,12):
        c={6:steel,9:gold,12:fire}[i]
        bar('cd6856',11,53,25,39,3)
        if i==6:p(c,18,39,54,6,49,20,26,46)
        elif i==9:p(c,17,38,26,26,25,34,55,6,45,29,26,46)
        else:p(c,17,38,25,23,38,25,55,8,48,26,34,41,25,46)
        bar(white,26,38,45,19,1,0)
        bar(gold,12,32,31,51,2)
        gem(violet,22,41,5)
    elif i==7:
        for j in (2,1,0):
            b=j*9
            p('83afdb',8,32+b,14,17+b,30,11+b,47,16+b,55,33+b,35,38+b)
            bar(gold,12,31+b,35,36+b,1)
        gem(fire,32,23,8)
    elif i in (8,13):
        c='56a5ce' if i==8 else 'bb5187'
        p(c,8,19,19,9,32,19,45,9,56,19,45,31,44,49,32,55,19,49,17,31)
        for b in (23,32,41):
            for a in (-1,1):bar(gold,32+a*13,b,32,b+6,1.6)
        if i==13:
            for a in (-1,1):p(fire,32+a*9,19,32+a*20,6,32+a*16,28)
        gem(aqua if i==8 else fire,32,28,9)
    elif i==10:
        p('ca5b39',16,24,42,16,50,36,43,50,25,54,10,41,7,26,14,22)
        for j in range(4):bar(gold,18+8*j,15-2*j,21+8*j,28-2*j,3.5)
        bar(steel,23,53,47,45,4)
        gem(fire,33,34,10)
    elif i==11:
        p(steel,12,42,11,25,21,12,39,10,52,24,50,46,32,56)
        for a in (-1,1):
            p(gold,32,27,32+a*19,20,32+a*26,9,32+a*22,31,32,36)
            bar(aqua,32+a*4,39,32+a*14,36,1.6)
        gem(gold,32,23,9)
    elif i==14:
        for a in (-1,1):
            for b in (14,26,38):bar(violet,32+a*8,b+9,32+a*22,b-2,2)
        p('ff437e',8,24,18,12,32,18,45,12,56,24,49,39,32,56,15,40)
        gem(violet,32,31,13)
        shine(20,22)
    elif i in (15,21):
        c='7ae69c' if i==15 else 'da7ad2'
        oval(c,32,35,19,22)
        oval(c,32,25,14,16,e=0)
        for a,b,s in [(23,28,4),(35,19,3),(39,39,6),(26,45,3)]:oval('47305e',a,b,s)
        if i==21:
            for a in (-1,1):bar(fire,32+a*14,26,32+a*22,14,2)
        shine(20,19)
    elif i==16:
        p(fire,9,39,18,18,20,29,34,5,42,31,49,19,54,42,42,55,22,56)
        p(gold,17,44,31,23,36,37,43,32,47,46,37,54,23,52)
        gem(white,32,43,9)
    elif i==17:
        for a,b,c in [(14,25,aqua),(49,17,'7784ff'),(29,6,violet)]:
            p(c,a,b,a+9,b+12,37,54,24,53,a-6,b+15)
            p('eed6ff',a,b+3,a+2,b+16,29,49,a-4,b+14,e=0)
        shine(45,12,7)
    elif i==18:
        for a,b in ((29,30),(42,42)):
            for j in range(8):
                u,v=math.cos(j*.7854),math.sin(j*.7854)
                bar(gold,a+u*12,b+v*12,a+u*16,b+v*16,3)
            oval(steel,a,b,14)
            oval(ink,a,b,6)
    elif i==20:
        bar(lime,31,25,44,10,4)
        oval('c9ff76',29,37,18,17)
        oval('647537',27,40,11,8)
        oval(white,20,30,4,e=0)
        shine(46,17)
    elif i in (22,23,24,30):
        c={22:lime,23:fire,24:violet,30:gold}[i]
        if i==24:
            for a in (-1,1):p(violet,32,33,32+a*23,22,32+a*18,43)
        cage(c)
        if i==23:bar(fire,29,29,34,23,2)
        if i==22:bar(lime,36,32,41,27,2)
        if i==30:gem(gold,32,33,11)

    elif i in (25,26,27):
        c=[lime,gold,violet][i-25]
        bar(c,11,52,42,21,4)
        for j in range(1+i-25):bar(c,12+j*6,50-j*6,19+j*6,56-j*6,2)
        oval(c,43,20,13)
        oval(ink,43,20,6)
        if i==27:gem(white,43,20,6)
        shine(34,12)
    elif i==28:
        bar(steel,14,49,39,24,8)
        bar(gold,28,15,49,36,6)
        oval(aqua,43,20,13)
        oval(white,42,18,7)
    elif i==29:
        oval(steel,32,32,24)
        oval('207288',32,32,19)
        oval('216894',32,32,12)
        bar(aqua,32,32,45,18,1)
        for a,b in [(23,25),(37,42),(44,24)]:oval(lime,a,b,3)
    elif i==31:
        p('ed9352',11,25,51,25,51,52,11,52)
        p(ink,20,33,32,33,32,52,20,52)
        p(aqua,36,33,46,33,46,43,36,43)
        for j in range(5):
            a=7+j*10
            p(fire if not j%2 else white,a+4-j*2,12,a+12-j*2,12,a+10,28,a,28)
    elif i==32:
        for a in (-1,1):
            p(steel,32,17,32+a*24,37,32+a*24,48,32,40)
            bar(fire,32+a*8,39,32+a*10,54,3)
        p(white,32,5,42,28,38,47,26,47,22,28)
        gem(aqua,32,25,10)
    elif i<36:
        c=[aqua,gold,fire][i-33]
        bar(c,33,25,45,7,2)
        p(c,13,19,51,19,45,54,19,54)
        bar(white,13,19,51,19,3)
        gem(white,32,36,10)
        bar(white,22,25,24,40,1,0)
    elif i==36:
        for a in (21,31,41):bar(aqua,a,18,a+3,9,1,0)
        p(steel,7,29,57,29,48,45,40,52,23,52,13,45)
        oval('79eccc',32,29,25,7)
        bar(lime,29,26,41,31,2)
    elif i==37:
        oval(steel,32,36,27,16)
        oval(white,32,33,22,15)
        oval(gold,32,32,12,9)
        shine(27,28,3)
    elif i==38:
        bar(white,36,32,51,47,4)
        for a,b in [(47,52),(55,45)]:oval(white,a,b,5)
        oval('dc6441',26,27,20,17)
        for j in range(3):bar(gold,14+8*j,29,22+8*j,19,1)
        shine(20,15)
    else:gem(aqua,32,32,23)

for i in range(40):
    tile=atlas[i//8*N:(i//8+1)*N,i%8*N:(i%8+1)*N]
    icon(i)
bpy.ops.wm.read_factory_settings(use_empty=True)
buf=atlas.reshape(640,2,1024,2,4).mean(axis=(1,3))
buf[:,:,:3]/=np.maximum(.001,buf[:,:,3:])
s=buf[:,:,:3]
s[:]=np.where(s<=.04045,s/12.92,((s+.055)/1.055)**2.4)
im=bpy.data.images.new('T_Catalogo',1024,640,alpha=True)
im.pixels.foreach_set(buf[::-1].copy().ravel())
im.filepath_raw=str(dest)
im.file_format='PNG'
im.save()
im.pack()
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.type='IMAGE_EDITOR'
        area.spaces.active.image=im
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(blend))
print('CATALOGO_ARTE_OK')
