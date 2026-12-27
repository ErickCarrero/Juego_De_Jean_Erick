"""Esculpe, hornea y exporta una araña por piezas.
blender -b -P forja.py -- huso prueba salida [vox]   vista rápida armada
blender -b -P forja.py -- huso                       texturas, FBX y .blend"""
import sys; from pathlib import Path; sys.path.insert(0,str(Path(__file__).parent))
from comun import *; import importlib
a=sys.argv[sys.argv.index('--')+1:]; B=importlib.import_module(a[0]); N=B.NOMBRE; PL=B.PLANO; PRUEBA=len(a)>1 and a[1]=='prueba'; RES=2048; SEP=460.
s=limpia(); mats=B.materiales(); hechas={}
for i,(n,f) in enumerate(B.PIEZAS.items()):
    t,P,tris=f(); M_={}
    def dt(p,no,m,n=n):
        r=B.detalle(n,p,no,m); d,at=r if isinstance(r,tuple) else (r,{}); M_.update(at); return d
    o=t.t.malla('alta_'+n,mats['piel'],dt); K=[k for k in ('seda','hueco','hebras','patina') ]
    for k in K:
        if k in M_: o.data.attributes.new(k,'FLOAT','POINT').data.foreach_set('value',np.asarray(M_[k],F))
    z=Pz(); P(z,mats); q=z.malla('pz_'+n) if z.v else None; hechas[n]=(o,q,tris)
MR=lambda:M(((0,-1/U,0,0),(1/U,0,0,0),(0,0,1/U,0),(0,0,0,1)))   # taller -> modelo
def patas(plano,quieta=True):
    """La pose de reposo del juego: mismas caderas, largos y FABRIK que AracnidoVeta.cpp."""
    l1,l2,l3=plano['largos']; x0,dx,cy,cz=plano['cadera']; sal=[]
    for sg in (1,-1):
        for i in range(4):
            C=V((x0+dx*i,sg*cy,cz+plano['alza'])); r=math.radians(39+34*i); fu=V((math.cos(r),sg*math.sin(r),0)); Pt=V((C.x,C.y,0))+fu*(plano['radio']+(4 if i%2 else -2)); up=V((0,0,1)); pl=(Pt-C); pl.z=0; al=pl.length; pl.normalize()
            inc=max(1,min(22,12*al/48)); n=[C,C+pl*22+up*20,Pt-pl*inc+up*math.sqrt(l3*l3-inc*inc),Pt]
            for _ in range(9):
                n[3]=Pt; n[2]=n[3]+(n[2]-n[3]).normalized()*l3; n[1]=n[2]+(n[1]-n[2]).normalized()*l2; n[0]=C; n[1]=C+(n[1]-C).normalized()*l1; n[2]=n[1]+(n[2]-n[1]).normalized()*l2; n[3]=n[2]+(n[3]-n[2]).normalized()*l3
            for j in range(3):
                x=(n[j+1]-n[j]).normalized(); y=up.cross(x).normalized(); z=x.cross(y); m=M((x,y,z)).transposed().to_4x4(); m.translation=n[j]; sal.append((i,j,m))
    return sal
def armar(malla):
    """Coloca copias de las piezas. malla(nombre)->[objetos en espacio taller]"""
    al=V((0,0,PL['alza'])); sal=[]
    def pon(n,m):
        for o in malla(n):
            c=bpy.data.objects.new(n,o.data); s.collection.objects.link(c); c.matrix_world=M.Scale(3,4)@m@MR()@o.matrix_world; sal.append(c)
    T_=lambda v,r=(0,0,0):M.Translation(V(v)+al)@Euler([math.radians(q) for q in r]).to_matrix().to_4x4()
    pon('Torax',T_((0,0,0))); pon('Abdomen',T_(PL['cintura']))
    bx,by,bz=PL['boca']; pon('ColmilloD',T_((bx,-by,bz))); pon('ColmilloI',T_((bx,by,bz))); px,py,pz_=PL['palpo']
    for e in (1,-1): pon('Palpo',T_((px,py*e,pz_),(0,0,18*e)))
    for i,j,m in patas(PL):
        n=f'Frente{j+1}' if i==0 and f'Frente{j+1}' in B.PIEZAS else f'Tramo{j+1}'; pon(n,m)
    return sal
if PRUEBA:
    ob=armar(lambda n:[o for o in hechas[n][:2] if o])
    for t in hechas.values():
        for o in t[:2]:
            if o: bpy.data.objects.remove(o)
    # Gira a la pose del estudio: el frente mira a -Y.
    R=M.Rotation(-math.pi/2,4,'Z')
    for o in ob: o.matrix_world=R@o.matrix_world
    s.view_settings.exposure=-1.3; bpy.context.view_layer.update(); estudio(ob,a[2],B.VISTAS,muestras=24,ancho=860,alto=640,dist=.8,centro=(0,30,95)); sys.exit()
# --- malla ligera, UV común y horneado con las piezas separadas en fila ---
alta=[];baja=[];pzs=[]
for i,(n,(o,q,tr)) in enumerate(hechas.items()):
    b_=o.copy(); b_.data=o.data.copy(); b_.name='baja_'+n; s.collection.objects.link(b_); activa(b_); b_.data.calc_loop_triangles(); d=b_.modifiers.new('d','DECIMATE'); d.ratio=min(1,tr/len(b_.data.loop_triangles)); d.use_symmetry=True; d.symmetry_axis='X'; bpy.ops.object.modifier_apply(modifier='d')
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.mesh.dissolve_degenerate(threshold=.02); bpy.ops.object.mode_set(mode='OBJECT')
    for k in [x.name for x in b_.data.attributes if x.data_type=='FLOAT' and x.domain=='POINT']: b_.data.attributes.remove(b_.data.attributes[k])
    for x in (o,b_,q):
        if not x: continue
        x.data.attributes.new('pieza','INT','FACE').data.foreach_set('value',[i]*len(x.data.polygons)); x.data.transform(M.Translation((0,i*SEP,0)))
    alta.append(o); baja.append(b_); 
    if q: pzs.append(q)
def une(l,n): activa(l[0],l); bpy.ops.object.join(); l[0].name=n; return l[0]
alta=une(alta,'alta'); baja=une(baja,'baja'); pz=une(pzs,'piezas')
for o in (baja,pz):
    if not o.data.uv_layers: o.data.uv_layers.new(name='UV')
activa(baja,[pz]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(64),island_margin=.002,area_weight=.3); bpy.ops.object.mode_set(mode='OBJECT'); log('uv')
bm=bpy.data.materials.new('horno'); bm.use_nodes=True; baja.data.materials.clear(); baja.data.materials.append(bm); baja.data.polygons.foreach_set('material_index',[0]*len(baja.data.polygons))
def nodo(nt,img): n=nt.nodes.get('IMG') or nt.nodes.new('ShaderNodeTexImage'); n.name='IMG'; n.image=img; nt.nodes.active=n
b=s.render.bake; b.margin=8; s.cycles.use_denoising=False; res={}
def hornea(clave,tipo,muestras):
    img=bpy.data.images.new(clave,RES,RES,float_buffer=True); img.colorspace_settings.name='Non-Color'; s.cycles.samples=muestras; nodo(bm.node_tree,img)
    for m in Mat.todos: nodo(m.nt,img)
    pz.hide_render=clave!='ao'; b.use_selected_to_active=True; b.cage_extrusion=1.4; b.max_ray_distance=3.; b.use_clear=True; activa(baja,[alta]); bpy.ops.object.bake(type=tipo)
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
ao=res['ao'][:,:,:1]; res['color']=res['color']*(.42+.58*np.clip(ao*1.15,0,1)); res['orm'][:,:,0]=np.clip(ao[:,:,0]*1.1,0,1); tex={}; (AQUI/'Texturas').mkdir(exist_ok=True); (AQUI/'FBX').mkdir(exist_ok=True)
for k,srgb in (('color',1),('luz',1),('orm',0),('normal',0)):
    x=np.clip(res[k],0,1)
    if srgb: x=np.where(x<.0031308,x*12.92,1.055*np.power(np.maximum(x,1e-8),1/2.4)-.055)
    im=bpy.data.images.new(k+'_f',RES,RES,alpha=False); im.colorspace_settings.name='sRGB' if srgb else 'Non-Color'; q=np.ones((RES,RES,4),F); q[:,:,:3]=x; im.pixels.foreach_set(q.ravel())
    im.filepath_raw=str(AQUI/'Texturas'/f'T_{N}_{dict(color="Color",luz="Luz",orm="ORM",normal="Normal")[k]}.png'); im.file_format='PNG'; im.save(); tex[k]=im
fm=bpy.data.materials.new('M_'+N); fm.use_nodes=True; nt=fm.node_tree; P=nt.nodes['Principled BSDF']; P.inputs['Emission Strength'].default_value=3
def T(k): n=nt.nodes.new('ShaderNodeTexImage'); n.image=tex[k]; return n.outputs[0]
sp=nt.nodes.new('ShaderNodeSeparateColor'); nm=nt.nodes.new('ShaderNodeNormalMap')
for x,y in ((T('color'),P.inputs[0]),(T('luz'),P.inputs['Emission Color']),(T('orm'),sp.inputs[0]),(sp.outputs[1],P.inputs['Roughness']),(sp.outputs[2],P.inputs['Metallic']),(T('normal'),nm.inputs['Color']),(nm.outputs[0],P.inputs['Normal'])): nt.links.new(x,y)
for o in (baja,pz): o.data.materials.clear(); o.data.materials.append(fm); o.data.polygons.foreach_set('material_index',[0]*len(o.data.polygons))
activa(baja,[pz]); bpy.ops.object.join(); bpy.data.objects.remove(alta)
for m in Mat.todos: bpy.data.materials.remove(m.m)
bpy.data.materials.remove(bm); fin={}
for i,n in enumerate(B.PIEZAS):
    o=baja.copy(); o.data=baja.data.copy(); s.collection.objects.link(o); m=bmesh.new(); m.from_mesh(o.data); L_=m.faces.layers.int['pieza']; bmesh.ops.delete(m,geom=[f for f in m.faces if f[L_]!=i],context='FACES'); m.to_mesh(o.data); m.free()
    o.data.attributes.remove(o.data.attributes['pieza']); o.data.transform(M.Translation((0,-i*SEP,0))); o.data.transform(MR()); o.name=o.data.name=f'SM_{N}_{n}'; fin[n]=o; o.data.calc_loop_triangles(); log(n,len(o.data.loop_triangles),'triángulos')
    activa(o); bpy.ops.export_scene.fbx(filepath=str(AQUI/'FBX'/(o.name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
bpy.data.objects.remove(baja)
cu=sum(len(o.data.loop_triangles)*(8 if n=='Tramo1' or n=='Tramo2' else 6 if n=='Tramo3' and 'Frente3' in fin else 8 if n=='Tramo3' else 2 if n in('Palpo','Frente3') else 1) for n,o in fin.items()); log('total armada',cu,'triángulos')
inv=MR().inverted()
class Q_: pass
for o in fin.values(): o.data.transform(inv)
v=armar(lambda n:[fin[n]])
for o in fin.values(): bpy.data.objects.remove(o)
for im in tex.values(): im.filepath='//Texturas/'+Path(im.filepath_raw).name
bpy.ops.wm.save_as_mainfile(filepath=str(AQUI/f'{N}.blend'),compress=True); log('FORJA_OK',N)
