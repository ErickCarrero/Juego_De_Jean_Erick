# Horneado de oclusión solar para la explanada. Coordenada Y invertida en Blender.
from mathutils.bvhtree import BVHTree
tree=BVHTree.FromObject(sc.objects['SM_M_Colonia'],bpy.context.evaluated_depsgraph_get())
sun=V((.56,.84,1)).normalized()
res=768
mask=np.empty((res,res))
for j in range(res):
    for i in range(res):
        p=V((-9600+(i+.5)*11800/res,4800-(j+.5)*9600/res,12))
        hit=tree.ray_cast(p,sun,7800)[3]
        mask[j,i]=0 if hit is None else 1
mask=(mask*4+np.roll(mask,1,0)+np.roll(mask,-1,0)+np.roll(mask,1,1)+np.roll(mask,-1,1))/8
shadow=up(mask,2048)
def field(a,b):
    return up(rng.normal(size=(a,b)),2048)
macro=field(14,12)
slabs=field(48,29)
dust=field(173,137)
stone=field(580,470)
y,x=np.ogrid[-4800:4800:2048j,-9600:2200:2048j]
t=(x+9360)/11600
dist=abs(y-(650+1700*(1-t*t*(3-2*t))+280*np.sin(2*pi*t)))
pigment=macro*11+np.floor(slabs*1.45)*6+np.floor(dust*1.5)*3+stone*5
pigment-=28*(stone+dust*.5>1.7)
pigment-=48*np.clip(1-(dist+14*dust)/215,0,1)
pigment-=25*(abs(dist-140+slabs*9)<8)
shade=np.maximum(shadow,np.clip((abs(y)-2900+macro*210)/1050,0,1))
rgb=(np.array([205,139,87])+pigment[:,:,None])*(1-shade[:,:,None]*[.62,.49,.23])
guardar_png(rgb,'T_Explanada',False)

# Haces aditivos con bordes difuminados, franjas de polvo y caída al tocar suelo.
v,u=np.ogrid[0:1:2048j,-1:1:2048j]
profile=np.exp(-u*u*2)*np.clip(1-u*u,0,1)**2
fringe=up(rng.normal(size=(2,41)),2048)
stripes=np.maximum(0,.76+.125*fringe+.05*field(6,95))
beam=profile*stripes*np.sin(v*pi)**.64*(1-v*.85)
guardar_png(beam[:,:,None]*[255,191,104],'T_Rayos',False)
for i,(x,y,z,w) in enumerate([(-3020,1180,5500,1250),(-2170,700,5200,580),
                              (-1570,390,5400,270),(-3530,-2350,5150,960),
                              (335,1360,4900,870),(-5850,-970,4850,400)]):
    a=V((x,y,45))
    b=a+V((.10,-1.11,1))*(z*1.43)
    side=V((.62,.78,0))*w*1.55
    original([a-side,a+side,b+side*.78,b-side*.78],0)
    uvs[-4:]=[(0,1),(1,1),(1,0),(0,0)]
save('Rayos',False)
