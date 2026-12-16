from pathlib import Path
import bpy,math
from mathutils import Vector
D=Path(__file__).parent
bpy.ops.wm.open_mainfile(filepath=str(D/'Distrito.blend'))
scene=bpy.context.scene
def group(n):
 g=bpy.data.collections.new(n);scene.collection.children.link(g);return g
lib=group('00 · Biblioteca de mallas')
shop=group('01 · Puerto Madera')
space=group('02 · Módulos de la nave')
dojo=group('03 · Sala de entrenamiento')
for o in list(scene.objects):
 lib.objects.link(o)
 scene.collection.objects.unlink(o);o.location=(0,0,0);o.select_set(False)
lib.hide_render=True;lib.hide_viewport=True
def put(name,x=0,y=0,z=0,a=0,s=(1,1,1),g=shop):
 o=bpy.data.objects['SM_D_'+name].copy();g.objects.link(o)
 o.location=(x,-y,z);o.rotation_euler.z=-math.radians(a);o.scale=s if isinstance(s,tuple) else (s,)*3
put('Artesonado');put('Parquet');put('Mostrador',2150);put('Mostrador',0,1100,0,90,(1,.615,1))
put('Santuario',2060);put('Sol',2324,0,307);put('Sol',0,1278,234,90,.53);put('Tablon',0,-1301)
put('Abrigo',0,1230,50,-90,(.6,.6,1));put('Tocado',0,1230,128,-90,(.75,.75,.65))
for y in [-3940,-3400,-2860]:
 put('Caparazon',530,y,71,180,(1.6,1.4,1.3),dojo)
 put('Mascara',475,y,119,180,.85,dojo)
 for s in (-1,1):
  put('Cuerno',475,y+s*28,164,180,(.2,.2,.5),dojo)
put('Puerta',2359,-1100);put('Puerta',-2359,1140,0,180)
for i in range(10):put('Portico',-2180+i*481)
for s in [-1,1]:
 put('Celosia',2334,s*729,289,-90,(.88,1,1.4))
 put('Celosia',-2334,s*655,289,90,(1.62,1,1.4))
 for x in [-2110,-418,414,1910]:put('Jardin',x,s*1180,2)
 put('Jardin',2140,s*378,2,0,.82)
 for j in range(9):
  f=.82 if j%2 else 1.1
  put('Farol',-1940+j*481,s*412,565-157*f,0,f);put('Farol',-1940+j*481,s*828,431,0,.76)
 for a,b,n in [(-2050,-423,5),(423,1900 if s<0 else 1400,5 if s<0 else 3)]:
  for j in range(n):put('Botica',a+(b-a)*(j+.5)/n,s*1271,0,0 if s>0 else 180,((b-a)/(n*314),1,1))
for i in range(6):
 x=-325+450*(i//3);y=(i%3-1)*450
 put('Vitrina',x,y);put(['Huevo','Cristal','Hongo','Carga'][i%4],x,y,130)
for p in [(2150,1100,2),(2040,1100,2),(2150,990,2),(2095,1045,82)]:put('Arcon',*p)
put('Terminal',640,3600,80,g=space);put('Proyector',-150,3600,0,g=space)
for i in range(6):put('Dique',388+82*i,3212,114,g=space)
for i in range(4):put('Cuaderna',-600+i*300,3600,0,g=space)
put('Tatami',0,-3400,g=dojo);put('Sol',1348,-3400,351,g=dojo)
for x in [-1100,-400,300,1000]:put('Portico',x,-3400,0,0,(1,.91,1.17),dojo)
for s in (-1,1):
 for x in [-650,150,950]:put('Farol',x,-3400+s*420,480,0,1.18,dojo)
 for x in [-1020,-510,0,510,1020]:put('Celosia',x,-3400+s*1144,344,0 if s>0 else 180,(1.13,1,1.19),dojo)
cam=bpy.data.cameras.new('Entrada');cam.lens=23;cam.clip_end=15000
o=bpy.data.objects.new('Vista de entrada',cam);scene.collection.objects.link(o)
o.location=(-1130,110,185);o.rotation_euler=(Vector((1650,0,225))-o.location).to_track_quat('-Z','Y').to_euler();scene.camera=o
for area in bpy.context.screen.areas:
 if area.type=='VIEW_3D':
  sp=area.spaces.active;sp.region_3d.view_perspective='CAMERA';sp.clip_end=18000
  sp.shading.color_type='TEXTURE';sp.shading.light='STUDIO';sp.shading.show_cavity=True;sp.overlay.show_overlays=False
scene.render.resolution_x=1600;scene.render.resolution_y=900
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'PuertoMadera.blend'))
