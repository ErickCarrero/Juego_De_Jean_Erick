"""Superficie repetible 4K para paño, cuero y acero. R cuero G paño B arañazos."""
from PIL import Image,ImageFilter
import numpy as np
from pathlib import Path
D=Path(__file__).parent
N=4096
rng=np.random.default_rng(8876)
def noise(n):
 a=rng.integers(0,256,(n,n),dtype='uint8')
 p=4
 m=Image.fromarray(np.pad(a,p,mode='wrap')).resize((N+8*N//n,)*2,Image.Resampling.BICUBIC)
 d=p*N//n
 return (np.asarray(m,dtype='f')[d:d+N,d:d+N]-127)/127
x=np.arange(N,dtype='f')*np.pi/8
y=x[:,None]
thread=np.sin(x+y)*np.sin(x-y)+.25*np.sin(x*2+y)
dust=noise(16)*.27+noise(64)*.25+noise(256)*.18+noise(1024)*.17+noise(4096)*.13
pores=abs(noise(512))**.47
cloth=np.sin(x*2+np.sin(y*.5)*.42)*np.cos(y*2)+thread*.42
scratches=Image.new('L',(N,N))
from PIL import ImageDraw
d=ImageDraw.Draw(scratches)
for i in range(8000):
 u,v=rng.integers(0,N,2);l=rng.exponential(47)
 t=rng.normal(.8,.54)
 d.line([u,v,u+l*np.cos(t),v+l*np.sin(t)],int(rng.integers(32,226)),int(rng.integers(1,4)))
def save(n,*a):
 Image.fromarray(np.clip(np.stack(a,-1),0,255).astype('uint8')).save(D/(n+'.png'),compress_level=3)
save('Fibra',90+76*pores+dust*75,126+cloth*23+dust*101,102+np.asarray(scratches,dtype='f')*.65+dust*100)
def normal(n,h):
 dx=np.roll(h,1,axis=1)-np.roll(h,-1,axis=1)
 dy=np.roll(h,-1,axis=0)-np.roll(h,1,axis=0)
 z=127/np.sqrt(dx*dx+dy*dy+1)
 save(n,128+dx*z,128+dy*z,128+z)
normal('Trama',cloth*.27+dust*.32)
normal('Piel',pores*.78+dust*.65-np.array(scratches,dtype='f')*.001)
