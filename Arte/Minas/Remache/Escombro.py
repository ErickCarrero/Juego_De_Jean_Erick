"""Dos cargas de desecho. La piedra se reparte dentro de la boca de la tolva."""
def roca(p,r,h,b):
 n=7
 ring=[]
 fase=U(0,tau)
 for j,z in enumerate([-.98,-.33,.42,.82,1]):
  f=(.48,1,.88,.48,.21)[j];fila=[]
  for i in range(n):
   a=i*tau/n+fase+j*.104
   q=r*f*U(.82,1.12)
   fila.append(matriz@(V(p)+V((q*cos(a),q*.91*sin(a),h*(z+U(-.08,.08))))))
  ring.append(fila)
 surf(ring,b,soft=False)
 cara(ring[-1][::-1],[tile(b,.5+.4*cos(i*tau/n),.5+.4*sin(i*tau/n)) for i in range(n)][::-1],grupo)
for grupo in ('Piedra','Veta'):
 bloque((0,0,132),(175,109,80),RO,15)
 for x in range(-72,73,36):
  for y in (-42,0,42):
   roca((x,y,165+U(-4,3)),U(25,31),U(25,41),RO)
 if grupo=='Veta':
  for i,(x,y,h) in enumerate([(-71,0,66),(-46,26,88),(-46,-23,47),(-18,-15,103),(9,33,67),(4,2,58),(38,-20,78),(67,10,46),(47,24,63)]):
   with local((x,y,169),yaw=U(0,360),roll=U(-19,19),pitch=U(-14,14)):
    r=U(9,15)
    torno((0,0,0),Z,[(0,r*.8),(h*.24,r),(h*.7,r*.9),(h*.87,r*.51),(h,r*.042)],MI,6,False)
    torno((0,0,0),Z,[(h*.63,r*.946),(h*.659,r*.937)],LU,6,False)
