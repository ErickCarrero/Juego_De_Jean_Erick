# Rasterizador de sprites del HUD, coordenadas de diseño de 100 puntos
from PIL import Image,ImageDraw
from math import sin,cos,pi
from pathlib import Path
import random
folder=Path(__file__).parent
for i,name in enumerate('Corte Ruptura Guardia Rodar Paso Corona Picada Arco Daga'.split()):
 r=random.Random(i)
 a,b,c=['#15708b #51ffef #e0ffff','#ac321f #ff982e #fff9c2','#244ea1 #47baff #e9ffff','#19538a #86eaff #f5fdff','#482093 #bd70ff #fff6ff','#971547 #ff5061 #fff1bb','#18629c #3ae6ff #efffff','#007676 #3effeb #f8ffbf','#a61f26 #ff7833 #ffffc4'][i].split()
 if i in (0,1):continue
 a,b,c=('#331463','#c276ff','#f6eaff') if i%2 else ('#482188','#758dff','#edeaff')
 k='#0a081c'
 im=Image.new('RGB',(400,400),k);d=ImageDraw.Draw(im)
 def p(col,*xy):d.polygon([int(v*4) for v in xy],fill=col)
 def o(col,x,y,t):d.ellipse(((x-t)*4,(y-t)*4,(x+t)*4,(y+t)*4),fill=col)
 def l(col,w,*xy):d.line([int(v*4) for v in xy],fill=col,width=int(w*4),joint='curve')
 p(a,0,12,97,0,100,57,5,100,0,96)
 for j in range(16):
  x=r.randint(-55,120);y=r.randint(-10,110);p(k,x,y,x+58,y-33,x+8,y)
 for j in range(19):o(b,r.randint(3,97),r.randint(3,97),r.uniform(.48,1.65))
 def flare(x,y,t):
  p(c,x-t,y,x-2,y-2,x,y-t*1.3,x+2,y-2,x+t,y,x+2,y+2,x,y+t*1.3,x-2,y+2)
 def blade(x,y,t,h):
  def sh(color,*vs):
   out=[]
   for u,v in zip(vs[::2],vs[1::2]):out.extend([x+h*(u*cos(t)-v*sin(t)),y+h*(v*cos(t)+u*sin(t))])
   p(color,*out)
  sh(k,-22,-5,-4,-5,-4,-16,4,-16,5,-9,49,-9,68,0,49,9,5,9,4,16,-4,16,-4,5,-22,5)
  sh(b,-20,-2,0,-2,0,2,-20,2);sh(b,2,-6,49,-6,63,0,46,6,2,6);sh(c,2,-6,49,-6,63,0,2,0);sh(c,-2,-13,3,-11,3,11,-2,13)
 if i==0:
  for j in [0,15,30]:
   p(b,4,78+j,29,32+j,93,4+j,49,37+j,35,55+j);p(c,4,78+j,29,32+j,93,4+j,35,39+j)
  flare(73,42,11)
 if i in [1,8]:
  if i==8:blade(67,74,-2.36,1)
  else:p(b,8,88,7,44,28,67,54,41,44,74,85,68,43,88,55,99)
  blade(26,73,-.78,1.28 if i==1 else 1.04);flare(28,73,14)
 if i==2:
  p(k,10,21,50,5,90,21,83,66,50,97,17,66);p(b,16,25,50,11,84,25,78,62,50,89,22,62)
  p(a,23,30,50,17,77,30,71,59,50,80,29,59);p(c,50,13,51,85,27,60,20,28);flare(63,38,16)
 if i in [3,4]:
  if i==3:
   for j in range(3):d.arc((32+18*j,32+18*j,368-18*j,368-18*j),-110+j*90,130+j*90,fill=b,width=12)
  else:
   for j in [20,38,56]:p(b,0,j+27,61,j-3,53,j+7)
  o(k,66,29,13);o(c,66,29,9)
  l(k,13,28,52,44,33,63,43,74,57,91,40);l(b,7,28,52,44,33,63,43,74,57,91,40)
  l(c,9,13,84,37,66,58,45);l(b,8,43,60,62,68,47,88);p(c,31,67,47,39,65,37,54,58)
 if i==5:
  o(k,50,50,30);o(b,50,50,23);o(k,50,50,19)
  for j in range(6):
   t=j*pi/3;blade(50+30*cos(t),50+30*sin(t),t+1.16,.51)
  flare(50,50,15)
 if i==6:
  blade(50,23,pi/2,.98);p(b,1,58,37,76,62,76,99,54,80,79,96,92,9,92,20,80);flare(50,79,16)
 if i==7:
  l(c,2,10,19,21,79,80,89);l(k,13,7,16,37,13,66,34,87,63,83,93);l(b,7,7,16,37,13,66,34,87,63,83,93);l(c,4,13,87,84,16)
  p(c,60,20,93,7,80,40,78,22);p(b,8,91,10,74,33,61,26,84);flare(65,35,10)
 if i==4:
  for j in range(3):l(c,2,12,40+8*j,35,29+8*j)
 if i==5:
  p(k,0,58,100,35,100,100,0,100)
  for j in range(3):blade(22+27*j,49-10*j,1.8,.68)
 if i==6:
  for j in [-1,1]:blade(50+j*10,26,pi/2-j*.58,.88)
 im.resize((128,128),Image.Resampling.LANCZOS).save(folder/('T_Hab_U_'+name+'.png'))
