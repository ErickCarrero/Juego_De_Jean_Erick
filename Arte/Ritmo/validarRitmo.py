"""Verificar los FBX finales tras un viaje de ida y vuelta por Blender."""
from pathlib import Path
import bpy as b,sys,math
base=Path(sys.argv[-1])
tot=0
uniones={}
for f in sorted(base.glob('*/*.fbx')):
 if f.parent.name=='Aura':continue  # Malla estática de Cénit
 b.ops.wm.read_factory_settings(use_empty=True)
 s=b.context.scene
 s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01;s.render.fps=60
 b.ops.import_scene.fbx(filepath=str(f),anim_offset=0)
 arm,=[o for o in s.objects if o.type=='ARMATURE']
 # Al coincidir los extremos en reposo, Blender conecta Caldera a Raiz
 # y descarta su pista de traslación. FBX y Unreal permiten esa traslación.
 if 'Caldera' in arm.data.bones and arm.data.bones['Caldera'].use_connect:
  b.context.view_layer.objects.active=arm
  b.ops.object.mode_set(mode='EDIT')
  arm.data.edit_bones['Caldera'].use_connect=False
  b.ops.object.mode_set(mode='OBJECT')
 act=arm.animation_data.action
 i,j=map(round,act.frame_range)
 assert j>i and s.render.fps==60,(f,s.render.fps)
 poses=[]
 mano=[]
 for k in range(i,j+1):
  s.frame_set(k)
  pts={p.name:p.matrix.copy() for p in arm.pose.bones}
  if f.stem in ('Filo_Corte1','Filo_Corte2','Filo_Corte3'):
   mano.append(pts['hand_r'].translation.copy())
  if k in (i,j):poses.append(pts)
  assert all(math.isfinite(m.translation.length) and m.translation.length<1500 for m in pts.values()),(f,k)
  if f.parent.name!='Fauna':
   assert len(pts)==106 and 5<(pts['head'].translation-pts['pelvis'].translation).length<110,(f,k,len(pts))
 if f.stem.split('_')[-1] in ('Marcha','Reposo','Aturdido','Caminar','Correr','CarreraKatana','SprintNinja','Idle','EnArmas','Guardia','CirculoCarga','SaltoBucle','Caer','Baile','Avion','Sentarse'):
  a,z=poses
  err,bone=max(((a[n].translation-z[n].translation).length,n) for n in a)
  assert err<.05,(f,err,bone)
  print('BUCLE',f.stem,round(err,3),bone)
 if mano:
  h={'Filo_Corte1':14,'Filo_Corte2':16,'Filo_Corte3':20}[f.stem]
  assert len(mano)==(61 if h==20 else 45)
  print('MANO_CM_POR_CUADRO',f.stem,[round((mano[k]-mano[k-1]).length,2) for k in range(h-3,h+5)])
 if f.parent.name=='Fauna' and f.stem.endswith(('_Carga','_Ataque')):
  nombre,parte=f.stem.rsplit('_',1)
  uniones.setdefault(nombre,{})[parte]=poses[-1 if parte=='Carga' else 0]
 print('VALIDO',f.stem,j-i)
 tot+=1
for nombre,par in uniones.items():
 a,z=par['Carga'],par['Ataque']
 assert a.keys()==z.keys()
 err=max(abs(a[n][i][j]-z[n][i][j]) for n in a for i in range(3) for j in range(4))
 assert err<.001,(nombre,err)
 print('CONTACTO_CONTINUO',nombre,err)
print('VALIDAR_RITMO_OK',tot)
