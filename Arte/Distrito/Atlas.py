import numpy as np
from PIL import Image, ImageDraw
from pathlib import Path
D=Path(__file__).parent
# cedro, laca, piedra, bronce, oro, jade, esmalte, lino, seda, cinabrio, noche, acero, luz miel, turquesa, coral, marfil
cols=['55271e','922c22','162537','955633','e4ad59','104450','298984','e5cf9a','761d32','ce4928','101725','718597','ffb952','58ffe1','ff5635','fff2bd']
rng=np.random.default_rng(419)
n=512
y,x=np.mgrid[0:n,0:n]/n
maps=[Image.new('RGB',(2048,2048)) for i in range(4)]
def rnd(a,b):
 return np.asarray(Image.fromarray(rng.random((a,b)).astype('f')).resize((n,n),Image.Resampling.BICUBIC))-.5
for i,h in enumerate(cols):
 rgb=np.array(bytes.fromhex(h).hex() and list(bytes.fromhex(h)))
 g=rnd(8,8)*.15+rnd(66,66)*.06+rnd(n,n)*.06
 if i in (0,1):
  z=y+np.sin(8*x)*.011+rnd(4,4)*.04
  g+=np.sin(z*310)*.055+np.cos(z*105)*.08+rnd(216,8)*.19
 if i in (3,4,11):g+=rnd(384,8)*.108+rnd(19,19)*.08
 if i in (7,8,9):
  g+=np.cos(y*770)*np.sin(x*770)*.095
  d=Image.new('L',(n,n));pen=ImageDraw.Draw(d)
  for row in range(0,n+65,32):
   for u in range(-48,n+65,96):
    a=u+48*((row//32)%2)
    for r in (21,33,45):pen.arc((a-r,row-r,a+r,row+r),200,340,fill=255,width=2)
  g+=np.asarray(d)/1220
 if i>=12:g+=np.sin(y*120)*.063
 h0=np.gradient(g)
 normal=np.stack([-h0[1]*.64,h0[0]*.64,np.ones_like(x)],-1)
 normal/=np.linalg.norm(normal,axis=2,keepdims=True)
 color=rgb*(1+g[:,:,None])
 orm=np.zeros_like(color);orm[:,:,0]=243;orm[:,:,1]=[155,107,172,112,82,139,103,196,193,164,135,100,132,123,121,140][i]+g*65;orm[:,:,2]=[0,10,48,193,209,62,62,0,0,0,99,181,0,0,0,0][i]
 for dest,arr in zip(maps,[color,orm,(normal+1)*127.5,color if i>=12 else color*0]):
  dest.paste(Image.fromarray(np.clip(arr,0,255).astype('uint8')),((i%4)*n,(i//4)*n))
for m,k in zip(maps,['Color','ORM','Normal','Luz']):m.save(D/('T_Distrito_'+k+'.png'))
