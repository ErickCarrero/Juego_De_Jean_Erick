"""Blender -b -P Arte/Filo/Veta.py. Exporta solo las piezas nuevas."""
from pathlib import Path
import sys
D=Path(__file__).resolve().parent
sys.argv=['blender','--',str(D/'SKM_Filo.fbx'),str(D/'Equipo')]
src=(D/'equipo.py').read_text(encoding='utf-8-sig')
exec(src[:src.index('# ---------------------------------------------------------------- PRUEBA: casco')])
nuevas=[]
def placas(nombre,grupos):
    bm=bmesh.new()
    pesos=[]
    for hueso_id,centro,ancho,radio,alto,giro in grupos:
        for k in range(4):
            z=alto*(.42-k*.255)
            for borde in (False,True):
                vs=[]
                for j in range(2):
                    for i in range(25):
                        a=i*math.pi/12
                        f=1+.028*j-.034*k+(.04 if borde else 0)
                        v=Vector((ancho*f*math.cos(a),radio*f*math.sin(a),z-alto*((.25+.032*j) if borde else .278*j)))
                        vs.append(bm.verts.new(centro+Matrix.Rotation(giro,3,'Y')@v))
                        pesos.append({hueso_id:1.})
                for i in range(24):
                    face=bm.faces.new([vs[i],vs[i+25],vs[i+26],vs[i+1]])
                    face.material_index=1 if borde else (2 if i%6==0 else 0)
    o=pieza(nombre,bm,pesos)
    for i in range(2): o.data.materials.append(bpy.data.materials.new('Banda'+str(i)))
    o.parent=A
    o.modifiers.new('Armature','ARMATURE').object=A
    nuevas.append(o)
for h in ['spine_03','spine_05','upperarm_l','upperarm_r']:
    print('HUESO',h,hueso(h)[0])
placas('SKM_Veta_Sode',[('upperarm_'+s,hueso('upperarm_'+s)[0]+Vector((sign*.048,0,.005)),.124,.137,.211,-sign*.38) for s,sign in [('l',1),('r',-1)]])
placas('SKM_Veta_Coraza',[('spine_03',Vector((0,-.004,1.28)),.214,.179,.271,0)])
hoja=copiar(arma,'SKM_Veta_Aguijon')
for v in hoja.data.vertices:
    d=v.co-agarre
    a=d.dot(eje)
    if a>.22:
        v.co=agarre+eje*(.22+(a-.22)*1.13)+(d-a*eje)*1.45
hoja.parent=A
nuevas.append(hoja)
exec(src[src.index('# ---------------------------------------------------------------- exportar como'):])
