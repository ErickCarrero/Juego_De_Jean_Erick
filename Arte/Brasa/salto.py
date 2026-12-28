"""Comprueba en numeros el salto de Brasa contra el de Filo (los mismos pasos que da Unreal: sin gravedad mientras se sostiene)."""
G=980.
def filo(dt=1/120):   # 780 y otro 780 en lo mas alto
    return 2*780**2/(2*G), 2*780/G
def brasa(tecla,v0=300.,sube=180.,maxi=1.15,minimo=.18,dt=1/60):
    t=z=0.; v=v0; tope=min(maxi,max(minimo,tecla))
    while v>0:
        if t<tope: v=v0+sube*t; z+=v*dt
        else: z+=v*dt-.5*G*dt*dt; v-=G*dt
        t+=dt
    return z,t
if __name__=='__main__':
    print('Filo, doble salto: %.0f cm en %.2f s'%filo())
    for fps in (30,60,144): print(fps,'fps:',*('sostener %.2f s = %.0f cm (%.2f s)'%((k,)+brasa(k,dt=1/fps)) for k in (0,.5,1.15)),sep='  ')
