"""Genera acciones editables de fauna a 60 fps desde Fauna.blend."""
import bpy as b,sys
from pathlib import Path
from math import sin,cos,tau,pi
from mathutils import Matrix as M,Vector as V
out=Path(sys.argv[sys.argv.index('--')+1])
out.mkdir(exist_ok=False)
s=b.context.scene
s.render.fps=60
s.frame_start=1
for o in s.objects:
 if o.type=='ARMATURE':o.name='Estudio_'+o.name
for name in ('Acechador','Fundidor','Polilla'):
 a=b.data.objects[name].find_armature()
 a.hide_set(False)
 pos=a.location.copy()
 a.location=(0,0,0)
 a.name='Armature'
 b.ops.object.select_all(action='DESELECT')
 a.select_set(True)
 b.context.view_layer.objects.active=a
 for kind,N in zip(('Reposo','Marcha','Carga','Ataque','Golpe','Aturdido','Muerte'),(120,48,30,24,18,60,60)):
  a.animation_data_clear()
  key='AN_'+name+'_'+kind
  s.frame_end=N+1
  for i in range(N+1):
   t=i/N
   w=t*tau
   run=kind=='Marcha'
   dead=kind=='Muerte'
   stun=kind=='Aturdido'
   charge=(.5-.5*cos(t*pi)) if kind=='Carga' else max(0,1-t*5) if kind=='Ataque' else 0
   strike=sin(pi*min(1,t*1.7))**2 if kind=='Ataque' else 0
   hit=sin(pi*t)*(1-t)*2 if kind=='Golpe' else 0
   fall=1-(1-t)**4 if dead else 0
   breath=sin(w) if kind=='Reposo' else 0
   for p in a.pose.bones:
    n=p.name
    if n=='Raiz':continue
    x=y=z=rx=ry=rz=0
    scale=(1,1,1)
    if n in ('Torax','Caldera'):
     z=1.4*breath+(2*sin(2*w) if run else 0)-6*charge-6*hit
     y=9*charge-15*strike+7*hit
     ry=.14*sin(2*w) if stun else -.12*hit
     rx=.12*charge-.16*strike
     if name=='Polilla':
      z+=3*breath+2*sin(w)*(run or stun)-23*fall
      ry+=1.6*fall
     elif name=='Acechador':z-=42*fall
     else:
      z-=21*fall
      scale=(1+.13*charge+.025*breath,1+.08*charge,1+.07*charge)
    elif n=='Mandibula':rx=.06+.055*breath+.57*charge-.05*strike+.25*fall
    elif n in ('Testa','Visor'):rx=-.08*breath-.22*charge+.3*hit+.32*fall;rz=.22*sin(w)*stun
    elif n=='Fuelle':y=-7*charge+6*strike;scale=(1+.16*charge,1+.17*charge,1+.15*charge)
    elif n.startswith('Ala'):
     side=int(n[3:])
     rz=side*((.68 if run else .45)*sin(w*(max(1,round(N/16))))*(1-fall)+1.19*fall+.39*charge)
     ry=side*(.43*stun+.6*fall-.16*strike)
    else:
     side,j=map(int,n[5 if n.startswith(('Muslo','Tibia')) else 6:].split('_'))
     phase=w+pi*((side<0)+(j==0 if name=='Acechador' else j<0))
     step=max(0,sin(phase))*run
     if n.startswith('Tibia'):ry=side*(.35*step+.72*fall)
     else:
      ry=-side*(.2*step+.35*fall)
      rz=side*.31*cos(phase)*run
      z=6*step+4*charge+5*hit
      y=-4*charge
      if n.startswith('Piston') and dead:
       x=side*22*fall;y=j*24*fall;rz+=side*1.2*fall
    r=p.bone.matrix_local.to_3x3()
    p.location=r.inverted()@V((x,y,z))
    p.rotation_mode='QUATERNION'
    p.rotation_quaternion=(r.inverted()@M.Rotation(rx,3,'X')@M.Rotation(ry,3,'Y')@M.Rotation(rz,3,'Z')@r).to_quaternion()
    p.scale=scale
    for ch in ('location','rotation_quaternion','scale'):p.keyframe_insert(ch,frame=i+1)
  act=a.animation_data.action
  act.name=key;act.use_fake_user=True
  s.frame_set(1)
  b.ops.export_scene.fbx(filepath=str(out/(key+'.fbx')),object_types={'ARMATURE'},use_selection=True,add_leaf_bones=False,bake_anim=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0)
  a.animation_data_clear()
  for p in a.pose.bones:p.matrix_basis=M.Identity(4)
 a.location=pos;a.name='Rig_'+name;a.hide_set(True)
s.frame_end=121;s.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=str(out/'Acciones.blend'),compress=True)
print('ACCIONES_OK',len(list(out.glob('*.fbx'))))
