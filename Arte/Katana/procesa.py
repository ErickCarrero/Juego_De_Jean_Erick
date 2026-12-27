# procesa.py entrada.blend salida_dir clip...   -> salida_dir/<clip>.fbx y <clip>.json (giros horneados)
import bpy,sys,os,json,time
a=sys.argv[sys.argv.index('--')+1:]; AQ=os.path.dirname(os.path.abspath(sys.argv[sys.argv.index('-P')+1])); sys.path.insert(0,AQ)
import Manos
L=json.load(open(AQ+'/Largos.json')); L.update(Filo_BrazoKatana=2,Filo_Vaina=20,Siro_Tensar=110,Siro_Soltar=16,Siro_Daga=38,Siro_Cenit=36,Siro_Repliegue=28,Siro_Cielo=46,AN_Humo=38,Gesto_Sentarse=208,Gesto_Baile=256,Gesto_Duda=138,Gesto_Avion=156,Gesto_Saludo=136,Siro_Reposo=420)
INI=dict(Siro_Tensar=0,Siro_Soltar=200,Siro_Daga=400,Siro_Cenit=600,Siro_Repliegue=700,Siro_Cielo=800,Gesto_Sentarse=180,Gesto_Baile=440,Gesto_Duda=740,Gesto_Avion=940)
TOPE=dict(Gesto_Saludo=12,Gesto_Avion=10,Gesto_Baile=22)
CIC={'Idle','Caminar','Correr','SprintNinja','EnArmas','Guardia','CirculoCarga','SaltoBucle','Caer','SprintKatana','EnGuardia','GuardiaAlta','CarreraKatana'}
ARMA={'Ataque1','Ataque2','Ataque3','Desvio','DashFrente','DashAtras','DashIzq','DashDer','HeridaFrente','HeridaIzq','HeridaDer','HeridaAtras','SprintKatana','EnGuardia','GuardiaAlta','Paso','CirculoCarga','CirculoFinal','Guardia','Corte1','Corte2','Corte3','CorteFuerte','EnArmas','CarreraKatana','BrazoKatana'}
os.makedirs(a[1],exist_ok=True); bpy.ops.wm.open_mainfile(filepath=a[0]); s=bpy.context.scene; A=bpy.data.objects['Armature']
for o in s.objects:
    if o.type=='MESH':
        for m in o.modifiers: m.show_viewport=False
ini={m.name:m.frame for m in s.timeline_markers}
for n in a[2:]:
    c=n.split('_',1)[1]; i=ini.get(n,INI.get(n,0)); f=i+L[n]; t=time.time()
    if n in bpy.data.actions: A.animation_data.action=bpy.data.actions[n]
    if c in ARMA:
        O,sal,res=Manos.resolver(A,i,f,c in CIC); Manos.escribir(A,i,sal,res['dos']); inf={k:res[k] for k in 'rl'}; inf['th0']=(res['r_th'],res['l_th']); inf['dos']=(round(min(res['dos']),1),round(max(res['dos']),1))
        if os.environ.get('TABLA'): print('SOL tabla',res['tabla_r'],[round(x[4]) for x in []])
    elif c=='Daga':
        O,sal,res=Manos.resolver(A,i,f,False,sin_izq=True); Manos.escribir(A,i,sal,[0]*(f-i+1)); inf={k:res[k] for k in 'rl'}
    else:
        nuevo=not n.startswith('Filo_'); inf={'doblaba':Manos.soltar(A,i,f,TOPE.get(n,32),(3. if nuevo else 0.) if n!='Siro_Soltar' else 2.,n!='Siro_Repliegue')}
        if n=='Gesto_Saludo': Manos.abrir(A,i,f,'l')
        if n=='Gesto_Avion': Manos.abrir(A,i,f,'l');Manos.abrir(A,i,f,'r')
    H=[b.name for b in A.pose.bones if any(b.name.startswith(x) for x in('upperarm_r','upperarm_l','lowerarm_r','lowerarm_l','hand_','index','middle','ring','pinky','thumb')) and 'twist' not in b.name]
    d=[]
    for fr in range(i,f+1): s.frame_set(fr); d.append({b:list(A.pose.bones[b].rotation_quaternion) for b in H})
    json.dump(d,open(a[1]+'/'+n+'.json','w'))
    print('SOL',n,inf,'%.0fs'%(time.time()-t),flush=True)
