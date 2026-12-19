"""Dos escalas de estela, bóveda de salto y disco de contacto."""
grupo='Cielo'
# Se cierra alrededor del volumen de viaje. No cruza la pared de protección opaca.
rows=[]
for j in range(41):
 a=(j/40-.5)*pi*.99994
 rows.append([V((12640*cos(a)*cos(tau*i/84),7120*cos(a)*sin(tau*i/84),7120*sin(a))) for i in range(84)])
surf(rows,None,True,True)
grupo='Jet'
# En Unreal el eje +Z de la instancia apunta hacia la salida de gases.
for r,l,desfase in [(46,79,.8),(32,103,2.1),(20,123,4.1)]:
 rows=[]
 for j in range(16):
  t=j/15;row=[]
  for i in range(24):
   a=tau*i/24
   h=r*(1-.96*t)**.72*(1+.078*sin(27*t+desfase)+.09*t*sin(7*a+4*t+desfase))
   row.append(V((h*cos(a),h*sin(a),-50+l*t*(1+.082*t*sin(7*a+desfase)))))
  rows.append(row)
 surf(rows,None,True,True)
grupo='Traza'
surf([[V((50-100*t,1.65*r*sin(tau*j/6),1.65*r*cos(tau*j/6))) for j in range(6)] for t,r in [(0,4),(.06,45),(.15,37),(.46,24),(1,1.2)]])
grupo='Darsena'
# Insertar solo en el interior del anillo original, sobre la losa de la colonia.
for i in range(96):
 t=i*tau/96;u=(i+1)*tau/96
 abc=[(0,0),(cos(u),sin(u)),(cos(t),sin(t))]
 cara([V((x*1154,y*1154,13.21)) for x,y in abc],[(.5+.499*x,.5-.499*y) for x,y in abc],grupo)
