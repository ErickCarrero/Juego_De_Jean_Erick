"""Brasa, el tanque: malla de juego, esqueleto, atlas y FBX.

    python Arte/Brasa/brasa.py            (Python 3.13 con bpy 5.3, numpy)
    blender -b --factory-startup --python-exit-code 1 -P Arte/Brasa/brasa.py

Parte de los 106 huesos de Filo: mismos nombres y mismas rotaciones de reposo, con otras medidas. Asi las animaciones
de Filo sirven girando los huesos y sin mover su largo. Deja SKM_Brasa.fbx, SKM_Brasa_Puerta.fbx, SM_Brasa_Puerta.fbx,
T_Brasa_*.png y Brasa.blend en esta carpeta.
"""
import sys, os, time
from pathlib import Path
D=Path(__file__).resolve().parent
sys.path.insert(0,str(D)); sys.dont_write_bytecode=True
import warnings; warnings.simplefilter('ignore')
import numpy as np, bpy, bmesh
import piezas as K, cuerpo as C
from piezas import *
ARG=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
LADO=int(next((a.split('=')[1] for a in ARG if a.startswith('lado=')),4096))
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; sc.unit_settings.system='METRIC'; sc.unit_settings.scale_length=.01

# ------------------------------------------------------------------------------------------------ esqueleto
bpy.ops.import_scene.fbx(filepath=str(D.parent/'Ronin/SKM_Filo_Cuerpo.fbx'),use_anim=False)
A=next(o for o in sc.objects if o.type=='ARMATURE')
for o in list(sc.objects):
    if o!=A: bpy.data.objects.remove(o,do_unlink=True)
A.scale=(1,1,1); A.name='Armature'; A.data.display_type='STICK'
MEDIDAS={'pelvis':(1,1,107/95.9),'neck_01':(1,1,1.2),'neck_02':(1,1,.7),'head':(1,1,.7)}
for n in ('spine_01','spine_02','spine_03','spine_04','spine_05'): MEDIDAS[n]=(1,1,1.25)
for s in 'lr':
    MEDIDAS.update({'clavicle_'+s:(1.25,1,1.25),'upperarm_'+s:(2.46,.6,.3),'lowerarm_'+s:(1.295,)*3,'hand_'+s:(1.33,)*3,'thigh_'+s:(1.7,1,1),'calf_'+s:(1.10,)*3,'foot_'+s:(.985,)*3,'ball_'+s:(1.5,1.5,1.9)})
    for q in ('01','02'): MEDIDAS.update({'upperarm_twist_%s_%s'%(q,s):(1.295,)*3,'lowerarm_twist_%s_%s'%(q,s):(1.33,)*3,'thigh_twist_%s_%s'%(q,s):(1.10,)*3,'calf_twist_%s_%s'%(q,s):(.985,)*3})
    for d in ('index','middle','ring','pinky'):
        for q in ('metacarpal','01','02','03'): MEDIDAS['%s_%s_%s'%(d,q,s)]=(1.3,)*3
    for q in ('01','02','03'): MEDIDAS['thumb_%s_%s'%(q,s)]=(1.3,)*3
VIEJO={b.name:b.head_local.copy() for b in A.data.bones}; PADRE={b.name:b.parent.name if b.parent else None for b in A.data.bones}
NUEVO={}
def cabeza(n):
    if n not in NUEVO:
        p=PADRE[n]
        NUEVO[n]=VIEJO[n].copy() if p is None else cabeza(p)+V([a*b for a,b in zip(VIEJO[n]-VIEJO[p],MEDIDAS.get(n,(1,1,1)))])
    return NUEVO[n]
for n in VIEJO: cabeza(n)
for a,b in (('ik_foot_l','foot_l'),('ik_foot_r','foot_r'),('ik_hand_gun','hand_r'),('ik_hand_l','hand_l'),('ik_hand_r','hand_r')): NUEVO[a]=NUEVO[b].copy()
bpy.context.view_layer.objects.active=A; A.select_set(True); bpy.ops.object.mode_set(mode='EDIT')
for e in A.data.edit_bones: e.use_connect=False
for e in A.data.edit_bones:
    d=NUEVO[e.name]-VIEJO[e.name]; h,t=e.head.copy(),e.tail.copy(); e.head=h+d; e.tail=t+d
bpy.ops.object.mode_set(mode='OBJECT')
B=A.data.bones; pos=lambda n:B[n].head_local.copy()
for n in ('head','upperarm_r','lowerarm_r','hand_r','thigh_l','calf_l','foot_l'): print('HUESO',n,[round(x,1) for x in pos(n)])

# ------------------------------------------------------------------------------------------------ pesos
def mezcla(a,b,f):
    if f<=0: return {a:1.} if isinstance(a,str) else a
    if f>=1: return {b:1.} if isinstance(b,str) else b
    a={a:1.} if isinstance(a,str) else a; b={b:1.} if isinstance(b,str) else b
    o={k:v*(1-f) for k,v in a.items()}
    for k,v in b.items(): o[k]=o.get(k,0)+v*f
    return o
def columna(p):
    for h,t,a,b in ((106,118,'pelvis','spine_02'),(118,130,'spine_02','spine_04'),(130,146,'spine_04','spine_05')):
        if p.z<t: return mezcla(a,b,sm((p.z-h)/(t-h)))
    return 'spine_05'
TELAS=('Apron','Tabard','TabT','Tail','Tail2')
def cadera(p,n):
    if n in TELAS:
        f=sat((100-p.z)/42); return mezcla('pelvis',mezcla('thigh_r','thigh_l',sat(.5+p.x/16)),f*.62*(1 if p.y<0 else .6))
    if n.startswith('Tas'): return mezcla('pelvis','thigh_l' if p.x>0 else 'thigh_r',.62*sm((106-p.z)/20)+.05)
    return 'pelvis'
def pecho(p,n):
    if n in ('Core','Lame','LameT'): return columna(p)
    if n=='Collar': return mezcla('spine_05','neck_01',.6*sm((p.z-176)/12))
    return 'spine_05'
def rodilla(a,b,eje,centro):
    return lambda p,n:mezcla(a,b,sm(.5+(p-centro).dot(eje)/11))

# ------------------------------------------------------------------------------------------------ piezas
random.seed(5); M=C.mats(); I=Matrix.Identity(4)
use(I,cadera); C.hips(M)
use(I,pecho); C.torso(M)
use(I,'head'); C.head(M)
for s,l in ((1,'_l'),(-1,'_r')):
    f=V((s*.12,-1,0)); a,b,c=map(pos,('thigh'+l,'calf'+l,'foot'+l))
    use(frame(a,b-a,f),'thigh'+l); C.thigh(M,(b-a).length,s)
    use(frame(b,c-b,f),'calf'+l); K.orb('Codo',(0,1,0),(12.5,12.5,12.5),M['und'],20); C.shin(M,(c-b).length,s)
    d=pos('ball'+l)-c; use(Matrix.Translation(V((c.x,c.y,15.5)))@Matrix.Rotation(math.atan2(d.x,-d.y),4,'Z'),'foot'+l); C.foot(M)
    # chorro de la suela para el salto: apagado en reposo, lo abre la morph 'Chorro'
    pie=K.T.copy(); use(pie@frame((0,-7,-15),(0,.12,-1),(0,-1,0)),'foot'+l); q=len(K.SALIDA); C.flame((0,0,0),78,15,M,60+s,(0,.10),7)
    for x in K.SALIDA[q:]: x['chorro']=True
    a,b,c=map(pos,('upperarm'+l,'lowerarm'+l,'hand'+l))
    def hombro(p,n,l=l): return mezcla('clavicle'+l,'upperarm'+l,.5)
    use(Matrix.Translation(a+V((0,-1,0)))@Matrix.Rotation(math.radians(s*6),4,'Y'),hombro); C.pauldron(M,s,28.5 if s<0 else 25.5)
    dedo=(pos('middle_01'+l)-c).normalized(); ancho=pos('index_01'+l)-pos('pinky_01'+l); dorso=dedo.cross(ancho).normalized()
    if dorso.x*s<0: dorso=-dorso
    bk=(dorso+V((s*.25,0,.35))).normalized()
    use(frame(a,b-a,bk),'upperarm'+l); C.upper(M,(b-a).length)
    fr=frame(b,c-b,bk); use(fr,'lowerarm'+l); K.orb('Codo',(0,0,0),(11,11,11),M['und'],20); C.fore(M,(c-b).length,1.16 if s<0 else .95,s<0)
    if s>0: ANTE=fr
    hd=frame(c,dedo*.7+(c-b).normalized()*.3,dorso); pul=(hd.inverted()@pos('thumb_02'+l)).x
    use(hd,'hand'+l); C.fist(M,12.6 if s<0 else 9.6,1 if pul>0 else -1)
CUERPO=K.SALIDA
K.SALIDA=[]; use(I,'lowerarm_l'); C.shield(M); PUERTA=K.SALIDA
L_=(pos('hand_l')-pos('lowerarm_l')).length
# la puerta va por fuera del antebrazo, con el pestillo hacia la mano
PONE=ANTE@Matrix.Translation(V((0,-20.5,L_*.52)))

# ------------------------------------------------------------------------------------------------ atlas: cada pieza es un rectangulo
def reparte(ps,lado=4096,mar=5):
    def prueba(e):
        x=y=alto=0; o=[]
        for i,(w,h) in orden:
            g=h>w; a,b=(h,w) if g else (w,h); a=max(6,min(lado-2*mar,a*e)); b=max(4,b*e)
            if x+a+2*mar>lado: x=0; y+=alto; alto=0
            if y+b+2*mar>lado: return None
            o.append((i,x+mar,y+mar,a,b,g)); x+=a+2*mar; alto=max(alto,b+2*mar)
        return o
    # los cantos y tubos finos van a media resolucion a lo largo: dejan sitio a la ceramica
    talla=lambda s:tuple(q*.4 if q>6*min(s) and min(s)<9 else q for q in s)
    orden=sorted(((i,talla(p['size'])) for i,p in enumerate(ps)),key=lambda q:-min(q[1]))
    lo,hi=1.,40.
    for _ in range(24):
        m=(lo+hi)/2
        if prueba(m): lo=m
        else: hi=m
    for i,x,y,a,b,g in prueba(lo): ps[i]['sitio']=(x/lado,y/lado,a/lado,b/lado,g)
    print('ATLAS %.1f px/cm, %d piezas'%(lo,len(ps)))
TODO=CUERPO+PUERTA; reparte(TODO)
def objeto(p):
    me=bpy.data.meshes.new(p['n']); me.from_pydata(p['v'],[],p['f'])
    x,y,a,b,g=p['sitio']; at=[(x+(v if g else u)*a,y+(u if g else v)*b) for u,v in p['nrm']]
    for nm,src in (('atlas',at),('uv',p['uv']),('nrm',p['nrm'])):
        me.uv_layers.new(name=nm).data.foreach_set('uv',[c for f in p['f'] for i in f for c in src[i]])
    me.attributes.new('rest','FLOAT_VECTOR','POINT').data.foreach_set('vector',[c for q in p['rest'] for c in q])
    fu=me.attributes.new('fuego','FLOAT_VECTOR','POINT')
    if p['fuego']: fu.data.foreach_set('vector',list(p['fuego'])*len(p['v']))
    me.attributes.new('chorro','FLOAT','POINT').data.foreach_set('value',[1. if p.get('chorro') else 0.]*len(p['v']))
    me.attributes.new('tela','FLOAT','POINT').data.foreach_set('value',[1. if p['n'] in TELAS else 0.]*len(p['v']))
    me.attributes.new('linea','FLOAT','POINT').data.foreach_set('value',[0. if p['fuego'] or p['mat'] is M['fire'] or p['mat'] is M['eye'] or min(p['size'])<6.5 else 1.]*len(p['v']))
    me.materials.append(p['mat']); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons))
    ob=bpy.data.objects.new(p['n'],me); sc.collection.objects.link(ob)
    gr={}
    for i,w in enumerate(p['w']):
        for k,q in w.items(): gr.setdefault((k,round(q,3)),[]).append(i)
    for (k,q),l in gr.items(): (ob.vertex_groups.get(k) or ob.vertex_groups.new(name=k)).add(l,q,'REPLACE')
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.002)
    bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.0005)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(me); bm.free(); return ob
def junta_malla(ps,nombre):
    obs=[objeto(p) for p in ps]
    for o,p in zip(obs,ps):
        if p['th']:
            m=o.modifiers.new('g','SOLIDIFY'); m.thickness=p['th']; m.offset=0 if p['n'] in TELAS else -1; m.use_rim_only=p['n'] not in TELAS   # las chapas solo llevan canto: el material es de dos caras
            bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.modifier_apply(modifier='g'); o.select_set(False)
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]; bpy.ops.object.join(); o=obs[0]; o.name=o.data.name=nombre
    o.data.uv_layers['atlas'].active=True; o.data.uv_layers['atlas'].active_render=True
    print('GEOMETRIA',nombre,len(o.data.vertices),'vertices',sum(len(q.vertices)-2 for q in o.data.polygons),'triangulos',flush=True); return o
cu=junta_malla(CUERPO,'SKM_Brasa'); pu=junta_malla(PUERTA,'SKM_Brasa_Puerta')

# ------------------------------------------------------------------------------------------------ horneado
def hornea():
    sc.render.engine='CYCLES'; sc.cycles.samples=1; sc.cycles.use_denoising=False
    sc.render.bake.margin=4; sc.render.bake.margin_type='EXTEND'; sc.view_settings.view_transform='Standard'
    for k in ('Color','Mascara','Calor'):
        t=time.time(); im=bpy.data.images.new('T_Brasa_'+k,LADO,LADO,alpha=False,float_buffer=False); im.colorspace_settings.name='sRGB' if k=='Color' else 'Non-Color'
        im.generated_color=(.02,.02,.02,1) if k=='Color' else (.5,1,0,1) if k=='Mascara' else (0,0,0,1)
        for g,s,d in K.PASES.values():
            for l in list(s.inputs[0].links): g.nt.links.remove(l)
            g.l(d[k],s.inputs[0]); q=g.nt.nodes.get('destino') or g.nt.nodes.new('ShaderNodeTexImage'); q.name='destino'; q.image=im; g.nt.nodes.active=q
        for n,o in enumerate((cu,pu)):
            bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
            bpy.ops.object.bake(type='EMIT',use_clear=False)
        im.filepath_raw=str(D/('T_Brasa_%s.png'%k)); im.file_format='PNG'; im.save(); print('HORNO',k,round(time.time()-t),flush=True)
if 'sinhorno' not in ARG: hornea()

# ------------------------------------------------------------------------------------------------ acabado de la malla
def suaviza(l,e,n=2):
    for _ in range(n):
        s,c=np.zeros_like(l),np.zeros_like(l)
        for a,b in ((0,1),(1,0)): np.add.at(s,e[:,a],l[e[:,b]]); np.add.at(c,e[:,a],1)
        l=.5*l+.5*s/np.maximum(c,1)
    return l
def oclusion(o):
    sc.render.engine='CYCLES'; sc.cycles.samples=32; sc.render.bake.target='VERTEX_COLORS'
    if not sc.world: sc.world=bpy.data.worlds.new('Horno')
    sc.world.light_settings.distance=26; me=o.data
    ao=me.color_attributes.new('hAO','FLOAT_COLOR','POINT'); me.color_attributes.active_color=ao
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; bpy.ops.object.bake(type='AO')
    l=np.empty(len(me.vertices)*4,np.float32); ao.data.foreach_get('color',l); l=l.reshape(-1,4)[:,0]
    e=np.empty(len(me.edges)*2,np.int64); me.edges.foreach_get('vertices',e); me.color_attributes.remove(ao); sc.render.bake.target='IMAGE_TEXTURES'
    return np.clip(suaviza(l,e.reshape(-1,2)),0,1)**.8
def acaba(o,morphs):
    """Ranuras Brasa, Fuego y Linea; oclusion y grosor en el color de vertice; segunda piel volteada para la tinta."""
    ao=oclusion(o); me=o.data; nv=len(me.vertices)
    g=lambda n,k,w:(lambda a:(me.attributes[n].data.foreach_get(k,a),a.reshape(-1,w) if w>1 else a)[1])(np.empty(nv*w,np.float32))
    li=g('linea','value',1); te=g('tela','value',1); fu=g('fuego','vector',3); co=np.empty(nv*3,np.float32); me.vertices.foreach_get('co',co); co=co.reshape(-1,3)
    ll=np.abs(fu).sum(1)>.01; ch=(g('chorro','value',1)>.5)[:,None]; abre=np.where(ch,(co-fu)*.998,0); co=co-abre
    caras=[tuple(p.vertices) for p in me.polygons]
    uv=np.empty(len(me.loops)*2,np.float32); me.uv_layers['atlas'].data.foreach_get('uv',uv); uv=uv.reshape(-1,2); ini=[p.loop_start for p in me.polygons]
    no=np.empty(len(me.loops)*3,np.float32); me.set_sharp_from_angle(angle=math.radians(52)); me.corner_normals.foreach_get('vector',no); no=no.reshape(-1,3)
    vn=np.empty(nv*3,np.float32); me.vertices.foreach_get('normal',vn); vn=vn.reshape(-1,3)
    ps=[[(q.group,q.weight) for q in v.groups] for v in me.vertices]; gn=[q.name for q in o.vertex_groups]
    llev=[k for k,c in enumerate(caras) if li[c[0]]>.5]; usa=sorted({i for k in llev for i in caras[k]}); mp={i:nv+j for j,i in enumerate(usa)}
    n2=bpy.data.meshes.new(o.name); n2.from_pydata([*map(tuple,co)]+[tuple(co[i]) for i in usa],[],caras+[tuple(mp[i] for i in reversed(caras[k])) for k in llev])
    n2.uv_layers.new(name='UVMap').data.foreach_set('uv',np.concatenate([uv]+[uv[ini[k]:ini[k]+len(caras[k])][::-1] for k in llev]).ravel())
    ran=['Brasa','Linea']+(['Fuego'] if ll.any() else [])
    for m in ran: n2.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
    n2.polygons.foreach_set('material_index',np.array([2 if ll[c[0]] else 0 for c in caras]+[1]*len(llev),np.int32)); n2.polygons.foreach_set('use_smooth',np.ones(len(n2.polygons),bool))
    c=np.ones((len(n2.vertices),4),np.float32); c[:,0]=np.concatenate([ao,ao[usa]]); c[:,1]=np.concatenate([li,li[usa]]); c[:,2]=0
    ca=n2.color_attributes.new('AO','FLOAT_COLOR','POINT'); ca.data.foreach_set('color',c.ravel()); n2.color_attributes.active_color=ca
    old=o.data; o2=bpy.data.objects.new(o.name+'_',n2); sc.collection.objects.link(o2); name=o.name; bpy.data.objects.remove(o); o2.name=n2.name=name; o=o2
    n2.normals_split_custom_set(np.concatenate([no]+[np.array([vn[i] for i in reversed(caras[k])]) for k in llev]).tolist())
    gr={}
    for i,w in enumerate(ps):
        w=sorted(w,key=lambda q:-q[1])[:4]; t=sum(q[1] for q in w)
        for k,q in w:
            assert gn[k] in B,gn[k]
            gr.setdefault((gn[k],round(q/t,3)),[]).extend([i]+([mp[i]] if i in mp else []))
    for (k,q),l in gr.items(): (o.vertex_groups.get(k) or o.vertex_groups.new(name=k)).add(l,q,'REPLACE')
    if morphs:
        o.shape_key_add(name='Basis'); base=np.concatenate([co,co[usa]]); d={}
        d['Chorro']=abre; d['Apagar']=np.where(ll[:,None]&~ch,(fu-co)*.97,0)   # valores negativos las agrandan; las llamas se encogen hasta su boca
        x,y,z=co.T; at=(y>0); g=te*np.clip((100-z)/70,0,1)**1.4; al=1+.25*np.sin(x*.30)
        d['Caida']=np.stack([-x*.03*g,-np.sign(y)*1.5*g,-.8*g],1); d['Vuelo']=np.stack([0*g,np.where(at,30*al,5)*g,np.where(at,15,1)*g*g],1)
        d['Sesgo']=np.stack([13*g,0*g,.06*x*g],1); d['Onda']=np.stack([2*g*np.sin(z*.1),3.4*g*np.sin(z*.11+x*.09),1.6*g*np.sin(x*.12)],1)
        for k,q in d.items():
            s=o.shape_key_add(name=k,from_mix=False); s.value=0; s.data.foreach_set('co',(base+np.concatenate([q,q[usa]])).astype(np.float32).ravel())
    print('FINAL',o.name,sum(len(q)-2 for q in caras),'triangulos',sum(len(caras[k])-2 for k in llev),'de linea',[round(q,1) for q in o.dimensions],flush=True); return o
cu=acaba(cu,True); pu=acaba(pu,False)
sm_=pu.copy(); sm_.data=pu.data.copy(); sm_.name='SM_Brasa_Puerta'; sm_.vertex_groups.clear(); sc.collection.objects.link(sm_)
pu.data.transform(PONE)
for o in (cu,pu): o.parent=A; o.modifiers.new('Brasa','ARMATURE').object=A
def exporta(obs,f):
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.export_scene.fbx(filepath=str(D/f),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,use_tspace=False,colors_type='LINEAR',prioritize_active_color=True)
exporta([A,cu],'SKM_Brasa.fbx'); exporta([A,pu],'SKM_Brasa_Puerta.fbx'); exporta([sm_],'SM_Brasa_Puerta.fbx')
bpy.data.objects.remove(sm_)
for m,nom in ((bpy.data.materials[n],n) for n in ('Brasa','Linea','Fuego')):
    m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); im=nt.nodes.new('ShaderNodeTexImage'); im.image=bpy.data.images.load(str(D/'T_Brasa_Color.png'),check_existing=True)
    e=nt.nodes.new('ShaderNodeEmission'); s=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(im.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],s.inputs[0]); e.inputs[1].default_value=.16 if nom=='Linea' else 1; m.use_backface_culling=nom=='Linea'
for m in list(bpy.data.materials):
    if m.users==0: bpy.data.materials.remove(m)
bpy.data.orphans_purge(do_recursive=True)
sc.view_settings.view_transform='Standard'; sc.render.engine='BLENDER_EEVEE'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Brasa.blend'),compress=True,relative_remap=True)
print('BRASA_OK')
