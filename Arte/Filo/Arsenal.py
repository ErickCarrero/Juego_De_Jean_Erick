"""Blender 5.3 - equipo persistente, con el esqueleto compartido de ambos héroes."""
from pathlib import Path
D=Path(__file__).resolve().parent
src_veta=(D/'Veta.py').read_text(encoding='utf-8-sig')
exec(src_veta[:src_veta.index('for h in [')])

# Perfiles de sección elíptica en metros con pesos rígidos por hueso.
def forjar(nombre,perfiles):
    bm=bmesh.new()
    pesos=[]
    for bone,a,b,perfil,aspecto in perfiles:
        a,b=Vector(a),Vector(b)
        d=b-a
        rot=Vector((0,0,1)).rotation_difference(d.normalized())
        last=[]
        for t,r,mat in perfil:
            ring=[]
            for i in range(16):
                ang=i*math.pi/8
                ring.append(bm.verts.new(a+t*d+rot@Vector((r*math.cos(ang),aspecto*r*math.sin(ang),0))))
                pesos.append({bone:1.})
            if last:
                for i in range(16):
                    bm.faces.new((last[i-1],last[i],ring[i],ring[i-1])).material_index=mat
            last=ring
    obj=pieza(nombre,bm,pesos)
    for slot in ['Canto','Incrustacion']:obj.data.materials.append(bpy.data.materials.new(slot))
    obj.parent=A
    obj.modifiers.new('Armature','ARMATURE').object=A
    nuevas.append(obj)
grebas=[]
guantes=[]
yelmo=[]
torax=[]
for lado,s in [('l',1),('r',-1)]:
    pierna='calf_'+lado
    grebas.append((pierna,hueso('foot_'+lado)[0],hueso(pierna)[0],
        [(.01,.074,0),(.09,.082,1),(.26,.086,0),(.30,.089,2),(.46,.097,0),(.53,.099,1),(.57,.093,0)],1.04))
    bone='lowerarm_'+lado
    a=hueso(bone)[0]
    b=hueso('hand_'+lado)[0]
    guantes.append((bone,b,a,[(.06,.05,0),(.13,.054,1),(.28,.058,0),(.32,.059,2),(.56,.065,0),(.62,.068,1)],1))
    guantes.append(('hand_'+lado,b,b+(b-a)*.23,[(0,.045,0),(.28,.049,1),(.55,.049,0),(.67,.05,2),(1,.044,0)],1))
    # Protectores laterales y aletas bajo el ala del sombrero.
    yelmo.append(('head',(s*.116,-.013,1.55),(s*.124,0,1.705),
        [(0,.033,0),(.12,.037,1),(.45,.031,0),(.52,.035,2),(.9,.032,0),(1,.032,1)],2.12))
    yelmo.append(('head',(s*.132,.01,1.583),(s*.22,.105,1.709),
        [(0,.041,0),(.25,.04,1),(.63,.022,0),(1,.002,2)],.55))
    for i in range(3):
        torax.append(('spine_03',(s*(.08+.027*i),.145,1.24+.052*i),(s*(.165+.03*i),.254,1.28+.074*i),
            [(0,.041,0),(.38,.038,0),(.53,.03,2),(1,.002,1)],.78))
yelmo.append(('head',(0,0,1.552),(0,0,1.614),[(0,.134,0),(.13,.141,1),(.66,.146,0),(.76,.15,2),(1,.148,1)],1.18))
forjar('SKM_Veta_Grebas',grebas)
forjar('SKM_Veta_Guantes',guantes)
forjar('SKM_Veta_Centinela',yelmo)
for i in range(4):
    z=1.13+i*.077
    torax.append(('spine_03',(0,0,z),(0,0,z+.086),[(0,.211,0),(.1,.219,1),(.27,.217,0),(.34,.216,2),(1,.20,0)],.89))
forjar('SKM_Veta_Nahra',torax)
hoja=copiar(arma,'SKM_Veta_Colmillo')
for v in hoja.data.vertices:
    d=v.co-agarre
    a=d.dot(eje)
    if a>.22:
        v.co=agarre+eje*(.22+(a-.22)*1.13)+(d-a*eje)*(1.28+.68*math.sin(4*a))
hoja.parent=A
nuevas.append(hoja)
exec(src[src.index('# ---------------------------------------------------------------- exportar como'):])
