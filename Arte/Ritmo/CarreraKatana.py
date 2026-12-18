"""blender -b --python-exit-code 1 -P Arte/Ritmo/CarreraKatana.py -- Arte/Ritmo/Filo"""
from pathlib import Path
import sys
from math import sin, cos, tau

base=Path(__file__).resolve().parent
src=base.parent/'Filo'/'anim.py'
sys.argv=['blender','--',sys.argv[-1],'combate','carrera_katana']
# Reutilizar el rig, los controles y el exportador de Filo sin escribir otros clips.
txt=src.read_text(encoding='utf-8-sig')
setup,export=txt.split('# ---------------------------------------------------------------- vistas previas')
agarre=(base/'Agarre.py').read_text(encoding='utf-8-sig')
__file__=str(src)
exec(compile(setup,str(src),'exec'))
scn.render.fps=60
poses=[]
for i in range(29):
    a=tau*i/28
    apoyo=cos(2*a-.85)
    paso=cos(a)
    eco=cos(a-.52)
    # Mano derecha fuera del faldón. La punta sigue el peso del brazo
    # con retraso, mientras el izquierdo compensa la pierna adelantada.
    p=dict(IDLE, cadera=(.012*sin(a),.04,-.135-.021*apoyo),
           giro=5*paso,torso=16-9*paso,inclina=28-2*apoyo,
           cadera_inc=13,ladea=2*sin(a-.3),cabeza_alza=20,cabeza=-11+4*paso,
           mano=(.42+.018*sin(a),-.295-.042*paso,1.075+.032*eco-.017*apoyo),
           hoja=(-.94,-.68+.065*eco,-.31+.09*sin(a-.65)),
           filo=(.04,.08,-1),codo=(.23,-.42,.08),
           codoL=(.025,-.38,-.35),
           manoL=(-.37-.032*sin(a),.22+.255*paso,1.065+.145*paso-.02*apoyo),
           giroL=(17+24*paso,0),
           pieR=interp_ciclo(NINJA_PIERNA,14,i/2),
           pieL=espejo(interp_ciclo(NINJA_PIERNA,14,i/2+7)))
    poses.append((i,p))
animacion('Filo_CarreraKatana',0,poses,loop=True)
exec(agarre[:agarre.index('out=Path')])
for i in range(29):
    cerrar(i,.94+.03*cos(tau*i/28))
costura_ciclica(0,28)
scn.frame_set(0)
exec(export[export.index('for nombre, (ini, fin, loop) in ANIMS.items():',export.index('# ---------------------------------------------------------------- exportar')):])
bpy.ops.wm.save_as_mainfile(filepath=str(Path(OUT)/'Filo_CarreraKatana.blend'),compress=True)
