"""Partes de Brasa: casco, torso, brazos, piernas, telas, llamas y la puerta del horno."""
import piezas as K
from piezas import *
def mats():
    M={}
    M['cer']=paint('Ceramic','E2D5B8','A9937F','FAF2DE','FFFAEC',crack=1,stroke=(.12,.03),amt=(.37,.66))
    M['cerd']=paint('CeramicWarm','CDBB98','8F7866','EBDFC2','FFF3D4',crack=1,stroke=(.12,.03),amt=(.41,.68))
    M['iron']=paint('Iron','33313C','1D1B25','514D5C','8B8494',metal=.5,amt=(.42,.62),edgeamt=(.54,.59))
    M['iron2']=paint('IronDark','211F29','131219','35323E','5D5768',metal=.4,amt=(.42,.64),edgeamt=(.55,.6))
    M['cop']=paint('Copper','B8672F','74341D','E79E4E','FFD27E',metal=1,amt=(.42,.58),stroke=(.5,.12))
    M['pet']=paint('Petrol','1D4F54','102F37','2F7472','5CA79A',amt=(.44,.63),stroke=(.42,.035),burn=1)
    M['pet2']=paint('PetrolPlain','1D4F54','102F37','2F7472','5CA79A',amt=(.44,.63),stroke=(.42,.035))
    M['lea']=paint('Leather','4B2F26','2C1A18','6E4836','A2714D',amt=(.42,.62))
    M['und']=paint('Under','28222B','171319','3B323D',None,amt=(.44,.64))
    M['fire']=glow('Fuego fijo',(1,.10,.01),(1,.50,.06),.8)
    M['eye']=glow('Ojos',(1,.50,.18),(1,.66,.30),1.)
    M['fl0']=glow('Llama fuera',(.80,.09,.008),(1,.26,.03),.6,.05)
    M['fl1']=glow('Llama dentro',(1,.46,.08),(1,.72,.28),1.,.05)
    return M
def edgepath(n,f,t,r,mat,k=64): path(n,lambda u:f(u,t),r,mat,k)
def plate(n,f,nx,ny,mat,trim,th=1.3,r=.75,sides=True):
    grid(n,f,nx,ny,mat,th=th,be=.35)
    for t in (0,1): path(n+'T',lambda u:f(u,t),r,trim,nx)
    if sides:
        for u in (0,1): path(n+'T',lambda t:f(u,t),r,trim,ny)
def T_mundo(p): return tuple(K.T@V(p))
def flame(p,h,w,M,seed=0,lean=(0,0),n=7):
    r=random.Random(seed); K.FUEGO=T_mundo(p)
    for i in range(n):
        a=i/n*tau+r.random();d=w*.55*(1 if i else 0);H=h*(1 if i==0 else r.uniform(.45,.85));ph=r.uniform(0,6)
        b=V(p)+V((d*cos(a),d*sin(a),-w*.3))
        def f(t,k=1): return b+V((lean[0]*t*t*H+w*.35*sin(4.5*t+ph)*t,lean[1]*t*t*H+w*.35*cos(4*t+ph)*t,H*t))
        tube('Fl',[f(t/6) for t in range(7)],[w*.30,w*.52,w*.40,w*.2,.05],M['fl0'],12,20)
        tube('Fi',[f(t/6*.62)+V((0,-w*.42,0)) for t in range(7)],[w*.12,w*.30,w*.2,w*.1,.05],M['fl1'],10,16)
    K.FUEGO=None
def torso(M):
    fold=lambda a,t:.5*sin(a*9+8*t)
    lathe('Core',[(17,14,96),(24,18,104),(24,18,116),(30,21,132),(40,25,150),(43,26,164),(37,22,175),(17,15,183),(12,12,192)],M['und'],64,60,fold)
    # belly lames
    for j in range(5):
        z=113+j*6.2;w=27+j*2.6
        def lam(u,t):
            a=(u-.5)*3.7
            return V((w*sin(a)*(1+.03*t),-(w*.76+1.9*(1-t))*cos(a)*1.0,z+8.6*t+2.2*abs(sin(a))-2.2*cos(a)**6))
        grid('Lame',lam,48,6,M['iron'] if j%2 else M['iron2'],th=1.1,be=.3); path('LameT',lambda u:lam(u,0),.55,M['cop'],48)
    # breastplate: barrel, split around the hearth
    def bp(u,t,o=0):
        a=(u-.5)*3.35; z=mix(138,176,t); w=interp([37,43.5,46,43,33],t); d=interp([26,33,34.5,29,19],t)
        n=abs(cos(a))**.8*(1 if cos(a)>0 else -1)
        z+= -5.5*cos(a)**8*(1-t)**2 + 4.5*abs(sin(a))*(1-t) - 6*(t**3)*cos(a)**6
        return V(((w+o)*sin(a),-(d+o)*n+2,z))
    plate('Breast',bp,80,30,M['cer'],M['cop'],1.6,1.0)
    for s in (-1,1):   # raised pectoral shells
        def pec(u,t):
            a=s*(.36+u*.95); tt=.30+.60*t+.05*sin(u*pi)-.10*u*(1-t)
            p=bp(.5+a/3.35,tt,1.0+2.6*sin(pi*sat(u))**.6*sin(pi*t)**.6);return p
        plate('Pec',pec,30,20,M['cer'],M['cop'],1.3,.6)
    # back plate + boiler
    def bk(u,t):
        a=(u-.5)*2.9+pi;w=interp([33,40,43,38,28],t);d=interp([22,26,28,25,17],t);return V((w*sin(a),-d*cos(a)+1,mix(134,177,t)))
    plate('Back',bk,48,20,M['cerd'],M['cop'],1.4,.8)
    def sp(t): return V((0,27.5+3*sin(pi*t),mix(128,176,t)))
    for i in range(8):
        orb('Spine',sp(i/7)+V((0,1.2,0)),(4.2,2.8,2.7),M['iron'],12)
    # hearth in the chest
    c=V((0,-34.5,157)); tilt=.10
    def ring(R,y): return lambda u:c+V((R*sin(u*tau),y-R*cos(u*tau)*tilt,R*cos(u*tau)))
    path('HR',ring(14.2,1.6),2.9,M['iron'],64,14); path('HR2',ring(14.4,-.9),1.25,M['cop'],64,10); path('HR3',ring(10.9,-.4),1.0,M['cop'],64,10)
    grid('Hearth',lambda u,t:c+V((11*t*sin(u*tau),1.6-2.2*(1-t*t),11*t*cos(u*tau))),40,10,M['fire'])
    for i in range(-2,3):
        h=sqrt(max(0,10.6**2-(i*4)**2)); tube('Bar',[c+V((i*4,-.6,-h)),c+V((i*4,-2.0,0)),c+V((i*4,-.6,h))],[.85,1.0,.85],M['iron2'],10)
    for i in range(12):
        a=i/12*tau; orb('Riv',c+V((14.3*sin(a),-1.2-14.3*cos(a)*tilt,14.3*cos(a))),1.15,M['cop'],10)
    # collar cloth
    for j in range(4):
        def co(u,t):
            a=u*tau;r=25-2.3*j+2.2*sin(t*pi)+.9*sin(3*a+j*2)+.55*sin(11*a+t*3+j)
            return V((r*sin(a)*1.08,-r*.88*cos(a)-1,174+j*2.8+7*t+2*sin(a*2+j)-6.5*max(0,cos(a))**3))
        grid('Collar',co,90,9,M['pet2'],th=.7)
    # exhausts
    for s in (-1,1):
        ps=[(s*15,24,140),(s*18,33,152),(s*20,35,172),(s*24,37,194),(s*27.5,39,206)]
        tube('Stack',ps,[6.4,7,7,7.4,8.4],M['iron'],24,40)
        for t in (.30,.52,.74):
            tube('StB',[interp([V(p) for p in ps],t),interp([V(p) for p in ps],t+.045)],8.3,M['cop'],24)
        e=V(ps[-1]); ax=(e-V(ps[-2])).normalized(); x=ax.orthogonal().normalized();y=ax.cross(x)
        path('StL',lambda u:e+(x*cos(u*tau)+y*sin(u*tau))*8.3,1.5,M['cop'],36,10)
        grid('StF',lambda u,t:e-ax*.6+(x*cos(u*tau)+y*sin(u*tau))*7.6*t,24,4,M['fire'])
        flame(e,44*(1.0 if s>0 else .85),7.5,M,3+s,(s*.12,.35))
def head(M):
    # crucible helm
    def helm(u,t):
        a=(u-.5)*tau  # 0 = front
        q=interp([V(p) for p in [(6.2,6.6,213.5),(10.6,11.4,211),(13.6,14.8,204),(14.4,16.2,195),(14.6,16.8,187),(17.5,20.5,181)]],t)
        ridge=1.0*exp(-(sin(a)/.13)**2)*(1 if t<.85 else .4)
        z=q[2]+(20.5*sm((t-.30)/.70)*sm((cos(a)-.22)/.45))
        return V(((q[0]+ridge*.3)*sin(a),-(q[1]+ridge)*cos(a)-1,z))
    grid('Helm',helm,72,40,M['cer'],th=1.0,be=.25); path('HelmT',lambda u:helm(u,1),.85,M['cop'],72)
    for s in (-1,1): 
        for uu in (.17,.31): path('HRib',lambda t:helm(.5+s*uu,.04+t*.9)+V((0,0,0)),[.7,.9,.75],M['cop'],30)
    c=V((0,-1,213.6)); path('Crown',lambda u:c+V((6.6*sin(u*tau),-7*cos(u*tau),0)),1.5,M['cop'],40,10)
    grid('CrF',lambda u,t:c+V((6*t*sin(u*tau),-6.2*t*cos(u*tau),-.8)),24,4,M['fire'])
    # face
    def face(u,t):
        a=(u-.5)*2.5;z=mix(203,180.5,t);r=interp([14.6,14.4,13.6,12.6,10.4],t);b=exp(-(a/.20)**2)*interp([.2,1.6,2.8,.8,1.4],t)
        socket=1.7*exp(-((t-.23)/.10)**2)*(sm((abs(a)-.08)/.12)*sm((1.0-abs(a))/.25))
        return V((r*sin(a)*.98,-(r+1.6+b-socket)*cos(a)-1.6,z))
    grid('Face',face,60,40,M['iron2'],th=.8)
    for s in (-1,1):
        def eye(t): 
            a=s*(.20+.62*t);uu=.5+a/2.5;return face(uu,.255-.055*t-.02*sin(pi*t))+V((0,-1.0,0))
        path('Eye',eye,[.25,1.05,1.1,.12],M['eye'],20,10)
        def brow(t):
            a=s*(.06+.95*t);return face(.5+a/2.5,.135-.075*t+.05*(1-t)**3)+V((0,-1.5,0))
        path('Brow',brow,[1.6,2.0,1.6,.5],M['cop'],24,12)
        # forged moustache with a proud curl
        m=[(s*.6,-19.0,190.4),(s*4.2,-19.6,189.6),(s*8.8,-17.8,187.2),(s*13.4,-14.6,187.6),(s*16.4,-12.6,191.2),(s*15.6,-13.2,194.4),(s*13.2,-14.4,193.8),(s*13.3,-14.6,192.0)]
        tube('Must',m,[1.5,2.5,2.35,1.8,1.25,.85,.55,.2],M['cop'],14,56)
        tube('Must2',[V(p)+V((0,-1.0,1.5-.15*i)) for i,p in enumerate(m[:5])],[.35,.85,.7,.45,.1],M['cop'],10,30)
    for i in range(-3,4):   # mouth grate
        a=i*.17; p0=face(.5+a/2.5,.70)+V((0,-.55,0)); p1=face(.5+a/2.5,.93)+V((0,-.55,0)); tube('Mth',[p0,p0.lerp(p1,.5)+V((0,-.4,0)),p1],[.34,.5,.34],M['fire'],8)
    path('Jaw',lambda u:face(u,1)+V((0,-.2,0)),1.1,M['cop'],40,10)
    flame((0,-1,213),42,8.6,M,11,(0,.42),8)
def hips(M,sway=(0,0)):
    lathe('Belt',[(25.5,20,99),(27.6,21.8,101),(27.6,21.8,109),(25.5,20,111)],M['lea'],64,18)
    for z in (100.5,109.6): lathe('BeltT',[(28,22.2,z-.6),(28.6,22.8,z),(28,22.2,z+.6)],M['cop'],64,6)
    c=V((0,-23.4,105)); path('Bk',lambda u:c+V((8.2*sin(u*tau),0,7*cos(u*tau))),1.6,M['cop'],40,10); orb('Bk2',c,(6.4,1.8,5.4),M['iron'],20)
    for i in (-1,0,1): tube('Bk3',[c+V((i*2.8,-1.9,-3)),c+V((i*2.8,-1.9,3))],.7,M['fire'],8)
    def cloth(x0,w0,w1,z1,y0,yk,seed,side=1,back=False):
        r=random.Random(seed);p1,p2,p3=[r.uniform(0,6) for _ in range(3)];cuts=[r.uniform(-.9,.9) for _ in range(5)]
        def f(u,t):
            a=(u-.5)*2;w=mix(w0,w1,t)
            torn=sum(6.5*exp(-((a-q)/.07)**2) for q in cuts)+1.6*sin(19*a+p1)
            fl=(.35+t)*(1.5*sin(6.5*a+p1+1.2*t)+.7*sin(13*a+p2-2*t))
            x=x0+a*w+sway[0]*t*t+2.0*sin(4*t+p3)*t
            y=y0*(1-.24*(x/26)**2 if not back else 1-.24*(x/26)**2)+(yk*t+fl)+sway[1]*t*t
            return V((x,y,101-t*(101-z1)+t**6*torn))
        return f
    # leather smith's apron under petrol cloth
    f=cloth(0,15,17,52,-22,-5,4); grid('Apron',f,40,30,M['lea'],th=.8); 
    f=cloth(0,9.5,12.5,34,-24.2,-7.5,7); grid('Tabard',f,46,46,M['pet'],th=.7)
    for u in (0,1): path('TabT',lambda t:f(u,t),.42,M['cop'],40)
    for s in (-1,1):
        f=cloth(s*13,10,17,24,21,16,20+s,back=True); grid('Tail',f,50,50,M['pet'],th=.7)
        f=cloth(s*21,7,10,40,14,10,30+s,back=True); grid('Tail2',f,36,40,M['pet'],th=.7)
        for j in range(3):  # hip tassets
            def tas(u,t):
                a=s*(1.42+(u-.5)*(1.75-.1*j));R=28.5+5*(9.5*j+13.5*t)/13.5-1.7*j
                return V((R*sin(a),-R*.80*cos(a),103-j*9.5-13.5*t-2.6*sin(pi*u)*t+1.5*abs(cos(3*pi*u))*t))
            plate('Tas',tas,34,8,M['cer'] if j%2==0 else M['cerd'],M['cop'],1.2,.6)
def thigh(M,L,s):
    lathe('Th',[(13,13,-6),(15.5,15.5,5),(15,15.5,L*.5),(12.5,13,L*.85),(11.5,12,L+4)],M['und'],40,40,lambda a,t:.55*sin(8*a+5*t)+.45*sin(40*t+3*sin(a)))
    def cu(u,t): a=(u-.5)*3.0;r=interp([17.6,18.2,16.6],t);return V((r*sin(a),-r*cos(a)-1,mix(4,L*.80,t)+3*cos(a)*(t*2-1)))
    plate('Cuisse',cu,36,14,M['cerd'],M['cop'],1.2,.6)
def shin(M,L,s):
    lathe('Sh',[(11.5,12,-5),(12.5,13.5,8),(12.5,13.5,L*.4),(10,10.5,L*.8),(10,10.5,L+3)],M['lea'],36,30)
    def gr(u,t): a=(u-.5)*3.9;r=interp([16.8,17.4,16.2,15.0,16.8],t);k=2.6*exp(-(sin(a)/.16)**2)*(cos(a)>0);return V((r*sin(a),-(r+k)*cos(a)-1.2,mix(3,L*.98,t)-4.5*max(0,cos(a))*(1-t)**2))
    plate('Greave',gr,48,24,M['cer'],M['cop'],1.4,.75)
    for z in (.40,.66): lathe('GrB',[(17.4,18.6,L*z-1,-1.2),(18.2,19.4,L*z,-1.2),(17.4,18.6,L*z+1,-1.2)],M['cop'],40,6)
    def kn(u,t):
        a=u*tau;b=t*1.42;return V((12.5*sin(b)*sin(a),-9-11.5*cos(b),-1.5+13.5*sin(b)*cos(a)))
    grid('Knee',kn,36,14,M['cer'],th=1.2); path('KnT',lambda u:kn(u,1),1.0,M['cop'],40,10); orb('KnS',(0,-20.8,-1.5),(3.2,1.9,3.2),M['cop'],14)
def foot(M):
    # local: origin ankle, z up, -y forward
    def sh(u,t):
        a=u*tau;h=cos(a);hl=t
        w=interp([12.8,13.6,13.4,11.4,10.6],t);f=interp([26,26.5,23,15.5,12.5],t);b=interp([13.5,14,13.6,12.6,12],t)
        r=(f if h>0 else b);e=abs(h)**.82*(1 if h>0 else -1);return V((w*(1+.10*max(0,h))*(abs(sin(a))**.82*(1 if sin(a)>0 else -1)),-r*e,mix(-13,6,t)-(6.5*max(0,h)**2)*t**1.2))
    grid('Boot',sh,48,20,M['iron2'],cap=True)
    def so(u,t):
        a=u*tau;h=cos(a);e=lambda x:abs(x)**.82*(1 if x>0 else -1);g=1+.05*sin(pi*t);return V((14.6*(1+.10*max(0,h))*e(sin(a))*g,-(27.6 if h>0 else 15)*e(h)*g,mix(-15.6,-11.4,t)))
    grid('Sole',so,48,6,M['lea'],cap=True)
    for j in range(3):
        def pl(u,t):
            a=(u-.5)*2.7;y=-24.5+j*7.2+8*t;hgt=interp([4.5,8.5,11.5,13,15],(j*7.2+8*t)/22.5);w=14.4+.6*j;return V((w*sin(a),y-2.5*cos(a)+2.4*sin(a)**2,-12.6+hgt*max(0,cos(a))**.75+1.4))
        plate('Sab',pl,30,6,M['cer'] if j!=1 else M['cerd'],M['cop'],1.0,.5,False)
def upper(M,L):
    lathe('Up',[(11,11,-4),(13.5,13.5,8),(13,13,L*.5),(11,11,L*.9),(10.5,10.5,L+3)],M['und'],36,36,lambda a,t:.55*sin(7*a+5*t)+.55*sin(36*t+3*sin(a)))
    for z in (L*.62,L*.84): lathe('UpB',[(13.6,13.6,z-2.4),(14.8,14.8,z),(13.6,13.6,z+2.4)],M['iron'],36,8)
def pauldron(M,s,R,top=False):
    # local frame: origin shoulder, x outward*s, z up
    ax=V((s*.42,-.05,.9)).normalized();x=V((0,-1,0));x=(x-ax*x.dot(ax)).normalized();y=ax.cross(x)
    def shell(a0,a1,r,sc):
        def f(u,t):
            a=u*tau;b=mix(a0,a1,t)-sc*t*(.5+.5*cos(5*a))*.13
            k=1+.035*sin(5*a+.6)*t
            d=(x*cos(a)+y*sin(a))*sin(b)+ax*cos(b);return V((d.x*r*k*1.02,d.y*r*k*1.12,d.z*r*.93-1))
        return f
    for j,(a0,a1,r,m) in enumerate([(1.25,1.95,R*.86,'iron'),(.88,1.62,R*.93,'cerd'),(.0001,1.20,R,'cer')]):
        f=shell(a0,a1,r,1);grid('Pau%d'%j,f,72,26,M[m],th=1.7,be=.4);path('PauT',lambda u:f(u,1),1.0,M['cop'],90,10)
    f=shell(.001,1.20,R+.9,1)
    for h in (-.42,0,.42):   # three iron ribs over the crown of the shoulder
        def rib(t):
            b=(t-.5)*1.9; d=ax*cos(b)*cos(h)+x*sin(b)*cos(h)+y*sin(h); return V((d.x*(R+1)*1.02,d.y*(R+1)*1.12,d.z*(R+1)*.93-1))
        path('PauR',rib,[.5,2.0,2.5,2.0,.5],M['iron'],36,10)
    for i in range(10): orb('PauS',f(i/10+.05,.86),1.35,M['cop'],10)
def fist(M,R,s):
    """origin wrist, z to the knuckles, -y back of the hand, thumb on side s"""
    def pm(u,t):
        a=u*tau;w=interp([.62,.95,1.12,1.10],t);d=interp([.55,.72,.80,.72],t);e=lambda q:abs(q)**.75*(1 if q>0 else -1);return V((R*w*e(sin(a)),-R*d*e(cos(a)),R*mix(-.15,1.25,t)))
    grid('Palm',pm,36,16,M['iron2'],cap=True)
    for i in range(4):
        x=(i-1.5)*.55*R;k=[.94,1.05,1.0,.86][i]
        P=[(x,-.42*R,1.05*R),(x*1.02,-.30*R,(1.35+.22*k)*R),(x*1.02,.32*R,(1.45+.25*k)*R),(x,.98*R*k,1.42*R),(x*.98,1.02*R*k,.92*R),(x*.96,.72*R,.62*R)]
        tube('Fin',P,[.29*R,.335*R,.33*R,.30*R,.27*R,.22*R],M['iron'],16,40)
        for (t,w) in ((.27,.40),(.55,.375)): 
            PV=[V(p) for p in P];tube('FinP',[interp(PV,t-.075),interp(PV,t),interp(PV,t+.075)],[w*R*.93,w*R,w*R*.93],M['iron2' if t<.4 else 'cop'],16,8)
        orb('Knu',(x,-.52*R,1.36*R),(.27*R,.27*R,.27*R),M['cop'],14)
    tube('Thu',[(s*1.0*R,.10*R,.35*R),(s*1.25*R,.62*R,.75*R),(s*.95*R,1.18*R,1.12*R),(s*.25*R,1.34*R,1.18*R)],[.33*R,.36*R,.32*R,.24*R],M['iron'],16,30)
    def bh(u,t): a=(u-.5)*2.3;return V((1.22*R*sin(a),-R*(.60+.34*cos(a)+.10*sin(pi*t)),R*(mix(.0,1.12,t)+.12*cos(a)*(t*2-1))))
    plate('Hnd',bh,24,12,M['cer'],M['cop'],1.1,.06*R)
def fore(M,L,k,right):
    lathe('Fo',[(10,10,-4),(11.5*k,11.5*k,6),(10*k,10*k,L*.6),(8*k,8*k,L+2)],M['und'],32,24)
    def gl(u,t): a=(u-.5)*tau;r=interp([15.5,17,15.6,13.2,12.6,14.2],t)*k;return V((r*sin(a),-r*cos(a),mix(-3 if not right else -7,L*.96,t)-(7 if right else 4)*max(0,cos(a))*(1-t)**2))
    grid('Gau',gl,56,36,M['cer'],th=1.5,be=.4)
    for t in (0,1): path('GauT',lambda u:gl(u,t),1.05,M['cop'],56,10)
    for t in (.34,.68):
        path('GauB',lambda u:gl(u,t)*1.0+V((gl(u,t).x*.05,gl(u,t).y*.05,0)),1.15,M['iron'],56,10)
    if right:   # three exhaust slots down the outside of the gauntlet
        for j in range(3):
            for sd in (-.55,0,.55):
                p=gl(.5+sd/tau,.42+j*.085);q=gl(.5+(sd+.36)/tau,.42+j*.085);n=V((p.x+q.x,p.y+q.y,0)).normalized()
                tube('Slot',[p+n*1.0,(p+q)/2+n*1.7,q+n*1.0],[.55,1.0,.55],M['fire'],10)
def shield(M,R=50):
    """furnace door. local: centre, -y outwards"""
    dome=lambda r:-(7.5*(1-(r/R)**2))
    path('SRim',lambda u:V((R*sin(u*tau),0,R*cos(u*tau))),3.6,M['iron'],96,14)
    path('SRim2',lambda u:V(((R-3.9)*sin(u*tau),-3.0,(R-3.9)*cos(u*tau))),1.1,M['cop'],96,10)
    grid('SBack',lambda u,t:V((R*t*sin(u*tau),dome(R*t)+3.5,R*t*cos(u*tau))),64,10,M['iron2'])
    n=8
    for i in range(n):
        a0=i/n*tau+.055;a1=(i+1)/n*tau-.055
        def ti(u,t):
            r=mix(20.5,R-5.0,t);pad=.0;aa=mix(a0,a1,u);k=1.3/r;aa=mix(a0+k,a1-k,u)
            return V((r*sin(aa),dome(r)-1.4-1.1*(sin(pi*u)*sin(pi*t))**.5,r*cos(aa)))
        grid('Tile',ti,22,18,M['cer'] if i%2 else M['cerd'],th=2.0,be=.6)
    path('SIn',lambda u:V((18.2*sin(u*tau),dome(18)-2.6,18.2*cos(u*tau))),2.7,M['iron'],64,12); path('SIn2',lambda u:V((15*sin(u*tau),dome(15)-3.4,15*cos(u*tau))),1.2,M['cop'],64,10)
    grid('SGl',lambda u,t:V((14.4*t*sin(u*tau),dome(14)-2.4*(1-t*t),14.4*t*cos(u*tau))),40,8,M['fire'])
    for i in range(4):
        a=i*pi/4+.39; d=V((sin(a),0,cos(a)))*14.6;tube('SBar',[d+V((0,dome(14)-1.5,0)),V((0,dome(0)-4.6,0)),-d+V((0,dome(14)-1.5,0))],[1.1,1.35,1.1],M['iron'],10)
    orb('SHub',(0,dome(0)-5,0),(4.6,2.8,4.6),M['cop'],20)
    for i in range(16):
        a=(i+.5)/16*tau; orb('SRv',(R*sin(a),-3.0,R*cos(a)),1.7,M['cop'],10)
    for z in (-19,19):   # hinges on one side, latch on the other
        tube('Hin',[(R-14,dome(R-14)-3.8,z*.92),(R-4,-3.6,z),(R+5,0,z)],[2.4,3.4,3.0],M['iron'],14,14,.7); tube('HinP',[(R+5,0,z-6),(R+5,0,z+6)],3.6,M['cop'],16)
    tube('Lat',[(-R+13,dome(R-13)-4,0),(-R+2,-5.4,0),(-R-7,-3,0)],[2.2,3.0,3.8],M['iron'],14,14); orb('LatK',(-R-8,-3,0),4.6,M['cop'],16)
