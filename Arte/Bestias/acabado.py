"""De la escultura al juego: malla ligera, UV, horneado, pesos, clips y FBX.
blender -b -P acabado.py -- acechador [salida]   (salida por defecto: Arte/Bestias)"""
import sys; from pathlib import Path; AQUI=Path(__file__).parent; sys.path.insert(0,str(AQUI))
from taller import *; import importlib
a=sys.argv[sys.argv.index('--')+1:]; B=importlib.import_module(a[0]); OUT=Path(a[1]) if len(a)>1 else AQUI; N=B.NOMBRE
RES=2048; TRIS=getattr(B,'TRIS',15000)
s=limpia(); mats=B.materiales(); alta=B.esculpe().malla('alta',mats['piel'],B.detalle); pz=B.piezas(mats).malla('piezas')
baja=alta.copy(); baja.data=alta.data.copy(); baja.name='baja'; s.collection.objects.link(baja)
activa(baja); alta.data.calc_loop_triangles(); d=baja.modifiers.new('d','DECIMATE'); d.ratio=TRIS/len(alta.data.loop_triangles); d.use_symmetry=True; d.symmetry_axis='X'; bpy.ops.object.modifier_apply(modifier='d')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.mesh.dissolve_degenerate(threshold=.02); bpy.ops.object.mode_set(mode='OBJECT')
for n in [x.name for x in baja.data.attributes if x.data_type=='FLOAT' and x.domain=='POINT']: baja.data.attributes.remove(baja.data.attributes[n])
for o in (baja,pz):
    if not o.data.uv_layers: o.data.uv_layers.new(name='UV')
activa(baja,[pz]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(64),island_margin=.0025,area_weight=.3); bpy.ops.object.mode_set(mode='OBJECT')
log('uv')
bm=bpy.data.materials.new('horno'); bm.use_nodes=True; baja.data.materials.clear(); baja.data.materials.append(bm)
def nodo(nt,img):
    n=nt.nodes.get('IMG') or nt.nodes.new('ShaderNodeTexImage'); n.name='IMG'; n.image=img; nt.nodes.active=n
b=s.render.bake; b.margin=10; s.cycles.use_denoising=False; res={}
def hornea(clave,tipo,muestras):
    img=bpy.data.images.new(clave,RES,RES,float_buffer=True); img.colorspace_settings.name='Non-Color'; s.cycles.samples=muestras
    nodo(bm.node_tree,img)
    for m in Mat.todos: nodo(m.nt,img)
    # Cuerpo desde la escultura. Las piezas se hornean de sí mismas.
    pz.hide_render=clave!='ao'; b.use_selected_to_active=True; b.cage_extrusion=1.2; b.max_ray_distance=2.6; b.use_clear=True; activa(baja,[alta]); bpy.ops.object.bake(type=tipo)
    pz.hide_render=False; b.use_selected_to_active=False; b.use_clear=False
    if tipo=='AO': baja.hide_render=True
    activa(pz); bpy.ops.object.bake(type=tipo); baja.hide_render=False
    p=np.empty(RES*RES*4,F); img.pixels.foreach_get(p); res[clave]=p.reshape(RES,RES,4)[:,:,:3].copy(); bpy.data.images.remove(img); log('horneado',clave)
s.world=bpy.data.worlds.new('w'); s.world.light_settings.distance=26
for k in ('color','luz','orm'):
    for m in Mat.todos: m.modo(k)
    hornea(k,'EMIT',4)
for m in Mat.todos: m.modo('final')
hornea('normal','NORMAL',8); hornea('ao','AO',48)
ao=res['ao'][:,:,:1]; res['color']=res['color']*(.42+.58*np.clip(ao*1.15,0,1)); res['orm'][:,:,0]=np.clip(ao[:,:,0]*1.1,0,1)
tex={}
for k,srgb in (('color',1),('luz',1),('orm',0),('normal',0)):
    x=np.clip(res[k],0,1)
    if srgb: x=np.where(x<.0031308,x*12.92,1.055*np.power(np.maximum(x,1e-8),1/2.4)-.055)
    im=bpy.data.images.new(k+'_f',RES,RES,alpha=False); im.colorspace_settings.name='sRGB' if srgb else 'Non-Color'; q=np.ones((RES,RES,4),F); q[:,:,:3]=x; im.pixels.foreach_set(q.ravel())
    (OUT/'Texturas').mkdir(parents=True,exist_ok=True); im.filepath_raw=str(OUT/'Texturas'/f'T_{N}_{dict(color="Color",luz="Luz",orm="ORM",normal="Normal")[k]}.png'); im.file_format='PNG'; im.save(); tex[k]=im
# Material final, el mismo reparto que en Unreal.
fm=bpy.data.materials.new('M_'+N); fm.use_nodes=True; nt=fm.node_tree; P=nt.nodes['Principled BSDF']; P.inputs['Emission Strength'].default_value=3
def T(k): n=nt.nodes.new('ShaderNodeTexImage'); n.image=tex[k]; return n.outputs[0]
sp=nt.nodes.new('ShaderNodeSeparateColor'); nm=nt.nodes.new('ShaderNodeNormalMap')
for x,y in ((T('color'),P.inputs[0]),(T('luz'),P.inputs['Emission Color']),(T('orm'),sp.inputs[0]),(sp.outputs[1],P.inputs['Roughness']),(sp.outputs[2],P.inputs['Metallic']),(T('normal'),nm.inputs['Color']),(nm.outputs[0],P.inputs['Normal'])): nt.links.new(x,y)
# Esqueleto y pesos.
ad=bpy.data.armatures.new('Esqueleto'); ar=bpy.data.objects.new('Armature',ad); s.collection.objects.link(ar); activa(ar); bpy.ops.object.mode_set(mode='EDIT')
for n,(h,t,p) in B.HUESOS.items():
    e=ad.edit_bones.new(n); e.head=h; e.tail=t; e.parent=ad.edit_bones.get(p) if p else None; e.use_deform=n!='Raiz'
bpy.ops.object.mode_set(mode='OBJECT')
activa(ar,[baja]); bpy.ops.object.parent_set(type='ARMATURE_AUTO')
W=np.zeros((len(baja.data.vertices),len(B.HUESOS)),F); nom=list(B.HUESOS)
gi={g.index:nom.index(g.name) for g in baja.vertex_groups}
for v in baja.data.vertices:
    for g in v.groups: W[v.index,gi[g.group]]=g.weight
co=np.array([v.co for v in baja.data.vertices]); S=np.stack([np.array(B.HUESOS[n][:2],float) for n in nom])
D=[]
for h,t in S: ab=t-h; q=np.clip(((co-h)@ab)/(ab@ab),0,1); D.append(np.linalg.norm(co-h-q[:,None]*ab,axis=1))
D=np.stack(D,1); D[:,nom.index('Raiz')]=1e9; malos=W.sum(1)<.5; log('vértices sin calor:',int(malos.sum()))
E=1/np.maximum(D,1)**4; W[malos]=E[malos]
aj=getattr(B,'ajusta',None)
if aj: W=aj(co,W,nom)
k=np.sort(W,1)[:,-4:-3]; W[W<k]=0; W/=W.sum(1,keepdims=True)
baja.vertex_groups.clear()
for j,n in enumerate(nom):
    g=baja.vertex_groups.new(name=n)
    for i in np.nonzero(W[:,j]>.004)[0]: g.add([int(i)],float(W[i,j]),'REPLACE')
for o in (baja,pz): o.data.materials.clear(); o.data.materials.append(fm); o.data.polygons.foreach_set('material_index',[0]*len(o.data.polygons))
activa(baja,[pz]); bpy.ops.object.join(); baja.name='SKM_'+N; baja.data.name=baja.name
baja.data.calc_loop_triangles(); log('final',len(baja.data.loop_triangles),'triángulos')
bpy.data.objects.remove(alta)
for m in Mat.todos: bpy.data.materials.remove(m.m)
bpy.data.materials.remove(bm)
s.render.fps=30
(OUT/'FBX').mkdir(exist_ok=True); activa(baja,[ar]); bpy.ops.export_scene.fbx(filepath=str(OUT/'FBX'/f'SKM_{N}.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP',use_tspace=False)
for im in tex.values(): im.filepath='//Texturas/'+Path(im.filepath_raw).name
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/f'{N}.blend'),compress=True); log('ACABADO_OK',N)
