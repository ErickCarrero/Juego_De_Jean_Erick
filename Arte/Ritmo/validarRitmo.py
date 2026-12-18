"""Verificar los FBX finales tras un viaje de ida y vuelta por Blender."""
from pathlib import Path
import bpy as b,sys,math
base=Path(sys.argv[-1])
tot=0
for f in sorted(base.glob('*/*.fbx')):
 if f.parent.name=='Aura':continue  # Malla estática sin esqueleto
 b.ops.wm.read_factory_settings(use_empty=True)
 s=b.context.scene
 s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01;s.render.fps=60
 b.ops.import_scene.fbx(filepath=str(f),anim_offset=0)
 arm,=[o for o in s.objects if o.type=='ARMATURE']
 act=arm.animation_data.action
 i,j=map(round,act.frame_range)
 assert j>i and s.render.fps==60,(f,s.render.fps)
 poses=[]
 for k in range(i,j+1):
  s.frame_set(k)
  pts={p.name:p.matrix.copy() for p in arm.pose.bones}
  if k in (i,j):poses.append(pts)
  assert all(math.isfinite(m.translation.length) and m.translation.length<1500 for m in pts.values()),(f,k)
  if f.parent.name!='Fauna':
   assert len(pts)==106 and 5<(pts['head'].translation-pts['pelvis'].translation).length<110,(f,k,len(pts))
 if f.stem.split('_')[-1] in ('Marcha','Reposo','Aturdido','Caminar','Correr','CarreraKatana','SprintNinja','Idle','EnArmas','Guardia','CirculoCarga','SaltoBucle','Caer','Baile','Avion','Sentarse'):
  a,z=poses
  err,bone=max(((a[n].translation-z[n].translation).length,n) for n in a)
  assert err<.05,(f,err,bone)
  print('BUCLE',f.stem,round(err,3),bone)
 print('VALIDO',f.stem,j-i)
 tot+=1
print('VALIDAR_RITMO_OK',tot)
