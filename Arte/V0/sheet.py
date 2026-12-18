"""Blender 5.3. Ejecutar en una carpeta de salida nueva para proteger los retoques."""
import bpy as b, numpy as np, sys, math
from pathlib import Path
from mathutils import Vector as V
D=Path(sys.argv[sys.argv.index('--')+1]).resolve()
D.mkdir(parents=True,exist_ok=True)
if any(D.iterdir()):raise FileExistsError('La salida debe estar vacía. Se conservan las ediciones.')
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
def aim(o,v):o.rotation_euler=(V(v)-o.location).to_track_quat('-Z','Y').to_euler()
s.world=b.data.worlds.new('Estudio Ronin');s.world.color=(.24,.26,.33)
s.render.engine='CYCLES';s.cycles.samples=16;s.cycles.use_denoising=True
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
s.render.resolution_x=1500;s.render.resolution_y=990;s.render.resolution_percentage=100
for loc,pow,col in [((-180,-250,330),2200000,(1,.79,.58)),((170,-240,200),1250000,(.63,.75,1)),((60,155,260),3300000,(1,.66,.39))]:
 b.ops.object.light_add(type='AREA',location=loc)
 o=b.context.object;o.data.energy=pow;o.data.color=col;o.data.shape='DISK';o.data.size=180;aim(o,(0,0,100))
b.ops.object.camera_add(location=(0,-520,180))
cam=b.context.object;s.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=330;aim(cam,(0,0,100))
def render(n):
 s.render.filepath=str(D/(n+'.png'));b.ops.render.render(write_still=True)
# Pintura de los cuatro mapas en el búfer de imágenes lineales de Blender.
n=512;rng=np.random.default_rng(9003)
y,x=np.mgrid[0:n,0:n]/n
def noise(sx,sy):
 v=rng.normal(0,1,(sy,sx))
 i=(x*sx).astype(int);j=(y*sy).astype(int);a=x*sx-i;c=y*sy-j
 return sum(v[(j+q)%sy,(i+p)%sx]*(a if p else 1-a)*(c if q else 1-c) for p in (0,1) for q in (0,1))
f=noise(12,12);g=noise(110,110);z=noise(490,490);warp=noise(5,5)
grain=np.sin(6.283*(y*18+warp*.48+.16*f))+noise(5,128)*.7
wear=np.maximum(noise(8,70)-1.2,0)+np.maximum(g-1.5,0)*.4
seam=(np.abs(np.sin(3*math.pi*y))<.035)
rock=noise(20,18)+.6*noise(48,48)+.38*g+.2*z
vein=np.clip(1-np.abs(f+.26*g)*5,0,1)
names=['Cedro','Latón','Grafito','Paño','Basalto','Veta','Obsidiana','Luz']
colors=['A35E36','CF944D','424E61','913045','41566E','7640AC','272136','BB86FA']
patterns=[grain*.135+.08*f-.48*seam,.075*grain+.33*wear,.067*f+.05*g+.52*wear,.08*(np.sin(x*840)+np.sin(y*840))+.07*f,.17*rock+.12*warp,.17*rock+.8*vein,.09*f+.19*wear,.13*f]
r=[.59,.36,.43,.82,.86,.29,.32,.29];m=[0,.86,.62,0,0,.13,.67,.08]
maps={k:np.ones((2048,2048,4),np.float32) for k in ('Color','Normal','ORM','Luz')}
for i,pat in enumerate(patterns):
 a=slice(i//4*n,i//4*n+n);d=slice(i%4*n,i%4*n+n)
 col=np.array(list(bytes.fromhex(colors[i])))/255
 maps['Color'][a,d,:3]=np.clip((1+pat[:,:,None])*col,0,1)
 maps['ORM'][a,d,1]=np.clip(r[i]-.19*pat,.13,1)
 maps['ORM'][a,d,2]=m[i]
 maps['Luz'][a,d,:3]=col*(.75 if i==7 else (.88*vein[:,:,None] if i==5 else 0))
 dy,dx=np.gradient(pat)
 norm=np.stack([-dx,-dy,np.full_like(dx,.63)],2)
 maps['Normal'][a,d,:3]=.5+.5*norm/np.linalg.norm(norm,axis=2)[:,:,None]
for k,p in maps.items():p[1024:]=p[:1024]
mat=b.data.materials.new('M_Muestrario');mat.use_nodes=True
nt=mat.node_tree;link=nt.links.new;bs=nt.nodes.get('Principled BSDF')
def node(k,x,y):
 o=nt.nodes.new('ShaderNode'+k);o.location=(x,y);return o
for j,(k,p) in enumerate(maps.items()):
 im=b.data.images.new('T_V0_'+k,2048,2048,alpha=False)
 im.colorspace_settings.name='Non-Color'
 im.pixels.foreach_set(p.ravel());im.filepath_raw=str(D/(im.name+'.png'));im.file_format='PNG';im.save()
 if k in ['Color','Luz']:im.colorspace_settings.name='sRGB'
 t=node('TexImage',-830,480-j*330);t.image=im
 if k=='ORM':
  q=node('SeparateColor',-480,-120);link(t.outputs[0],q.inputs[0]);link(q.outputs[1],bs.inputs['Roughness']);link(q.outputs[2],bs.inputs['Metallic'])
 elif k=='Normal':
  q=node('NormalMap',-480,130);link(t.outputs[0],q.inputs['Color']);link(q.outputs[0],bs.inputs['Normal'])
 else:link(t.outputs[0],bs.inputs['Base Color' if k=='Color' else 'Emission Color'])
bs.inputs['Emission Strength'].default_value=1.6
def shade(o,i):
 o.data.materials.append(mat)
 for p in o.data.uv_layers.active.data:p.uv=(p.uv*.94+V((i%4+.03,i//4+.03)))*.25
def hard(o,w):
 mod=o.modifiers.new('Bisel','BEVEL');mod.width=w;mod.segments=2
 o.modifiers.new('Normales ponderadas','WEIGHTED_NORMAL').keep_sharp=True
def plain(n,c):
 ma=b.data.materials.new(n);ma.use_nodes=True;ma.node_tree.nodes.get('Principled BSDF').inputs[0].default_value=(*c,1);return ma
ink=plain('Tinta',(.72,.64,.5));slate=plain('Pizarra',(.011,.016,.026))
def box(p,d,i=None):
 b.ops.mesh.primitive_cube_add(size=1,location=p);o=b.context.object;o.dimensions=d;b.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if i is None:o.data.materials.append(slate)
 else:shade(o,i)
 hard(o,1.1);return o
def title(txt,x,z,size):
 b.ops.object.text_add(location=(x,-15,z),rotation=(1.421,0,0));o=b.context.object;o.data.body=txt;o.data.align_x='CENTER';o.data.size=size;o.data.materials.append(ink)
box((0,23,100),(380,4,260))
title('BIOPROSPECTORES     /     MATERIALES     +     01',0,187,6)
for i in range(6):
 X=(i%3-1)*99;Z=145-93*(i//3)
 box((X,11,Z),(88,6,66))
 ball=box((X+17,3,Z),(43,9,51),i);ball.rotation_euler.z=.15
 if i<4:
  b.ops.mesh.primitive_uv_sphere_add(segments=64,ring_count=32,radius=26,location=(X-12,-12,Z));o=b.context.object;b.ops.object.shade_smooth()
 else:
  b.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=28,location=(X-12,-12,Z));o=b.context.object
  for v in o.data.vertices:v.co*=rng.uniform(.91,1.08)
  hard(o,.65)
 shade(o,i);o.name=names[i]
 title('%02d   %s    /    #%s'%(i+1,names[i].upper(),colors[i]),X,Z-34,4.45)
b.ops.file.pack_all();b.ops.wm.save_as_mainfile(filepath=str(D/'Muestrario.blend'),compress=True);render('Muestrario')
