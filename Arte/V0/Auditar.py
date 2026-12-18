"""Desde la raíz del proyecto. Registro.json procede del comando de lectura Registro.py."""
import re,json,csv,collections
from pathlib import Path
D=Path(__file__).resolve().parent
R=D.parents[1]
source=R/'Source'
lines={f.relative_to(source).as_posix():f.read_text(encoding='utf-8-sig',errors='replace').splitlines() for f in sorted(source.rglob('*')) if f.is_file() and f.suffix in ('.h','.cpp','.inl','.cs','.hpp','.c')}
zones={'ArteOrbital':'Marcos y órbitas de Puerto Madera','ClienteNave':'Mercado · clientes','KitFilo':'Combate · efectos del kit','MonstruoPrueba':'Sala y Veta-9 · fauna','MuestraVendible':'Mercado y colonia · muestras','NaveExterior':'Viaje · lanzadera','NaveBase':'Cabina · bahías, terminal y casco','PlanetaMinas':'Veta-9 · colonia y gruta','NaveTiendaBlockout':'Puerto Madera · recinto y tienda','SalaEntrenamiento':'Sala · tatami, postes y dianas','SangreJE':'Combate · gotas y charcos','ViajeNave':'Viaje · túnel de salto','Sondeo':'Pozo y mineral','EquipoJE':'Equipo de personaje','Forja':'Puerto Madera y ventanales','AracnidoVeta':'Sima'}
def region(f):return zones.get(Path(f).stem,Path(f).stem)
def write(name,header,rows):
 with (D/(name+'.csv')).open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f,lineterminator='\n');w.writerow(header);w.writerows(rows)
sites=[];calls=[];places=[];indirect=[]
for f,ls in lines.items():
 name=Path(f).stem
 for n,l in enumerate(ls,1):
  if 'BasicShapes' in l:
   part=l.split('BasicShapes/')[-1].split('"')[0]
   desc={'ArteOrbital':'Lotes de molduras visibles sin colisión','ClienteNave':'Cuerpo, cabeza y ojos. Forja añade abrigo y tocado','KitFilo':'Niebla de combate' if 'Sphere' in l else ('Círculo de filos' if n<500 else 'PRUEBA / PROVISIONAL · suelo o muro de ensayo. Excluir'),'MonstruoPrueba':'Base del constructor. El aspecto final depende de Vestir y del tipo. Revisar ojos, aturdimiento y dardos','MuestraVendible':'Núcleo oculto cuando hay Vista' if n<175 else 'Detalle auxiliar para jaulas y muestras sin modelo','NaveExterior':'Lotes de reserva ocultos salvo toberas, llamas y piezas móviles','NaveBase':'Componentes por acabado. Consola antigua oculta con kit de puente','PlanetaMinas':'Lotes de reserva ocultos con SM_M_Cueva. Comprobar usos directos fuera de Lotes','NaveTiendaBlockout':('Estructura o Decor. Existe cubo biselado y sustitución por Forja' if n<200 else 'Base de muestras con Vista' if n<2800 else 'Papel de farol' if 'Cylinder' in part else 'Jaula de captura'),'SalaEntrenamiento':'Estructura y decoración. Ver también montajes de Forja','SangreJE':'Material básico' if 'Material' in part else 'Salpicadura o gota visible','ViajeNave':'Fondo y líneas de salto'}[name]
   sites.append(['Source/'+f,n,part,region(f),desc,l.strip()])
  if l.strip().startswith('//'):continue
  if name in zones and re.search(r'\b(?:Poner|Crear|Caja|AgregarCaja|CajaMinas|Lote|Losa|Detalle|Pieza|FLote|Orbita|Trazo|SetStaticMesh|PiezaBotin|MallaMinas|Cilindro|Esfera|Bloque|Barra|Placa|Tramo|AddInstance|Vestir|HacerBiselable|SetMaterial|SetMaterialByName|Tubo|Cil|LoteMinas|Configurar)\s*\(|\bDecor\w+"|MI_Nave_|BasicShapes|SetHiddenInGame|SetVisibility\(false',l):
   status='Verificar montaje y sustituciones'
   if name=='PlanetaMinas':
    if 432<=n<=995:status='Lotes de reserva ocultos con SM_M_Cueva'
    elif 1487<=n<=1649:status='Encuentro montado tras la carga del pozo'
   if name=='KitFilo' and 'BasicShapes' in l and n>500:status='PRUEBA / PROVISIONAL · excluir'
   if name=='MuestraVendible' and n==159:status='Núcleo de colisión oculto'
   if name=='NaveTiendaBlockout' and 'Decor' in l:status='Consultar filtro de Forja en líneas 2834–2837'
   if name=='NaveExterior':status='Carcasa de reserva salvo toberas y llamas. Consultar línea 314'
   indirect.append(['Source/'+f,n,region(f),status,l.strip()])
  if re.search(r'\b(?:SetStaticMesh|SetSkeletalMeshAsset|SetMaterial|SetMaterialByName|SetOverlayMaterial|Buscar|Movil|Pieza|AgregarCaja|Caja|CajaMinas|Lote|MallaMinas|Orbita|Trazo|AddInstance|AddInstances|Cilindro|SetSkeletalMesh|Vestir|Poner|CrearLote)\s*\(|\bDecor\w+"|MI_Nave_|/Game/[^"]*(?:SM_|SKM_)',l):
   calls.append(['Source/'+f,n,region(f),l.strip()])
  if name in ['NaveBase','SalaEntrenamiento','NaveTiendaBlockout','PlanetaMinas'] and re.search(r'\b(Caja|AgregarCaja|CajaMinas)\s*\(',l) and not re.search(r'\bvoid\b',l):
   places.append(['Source/'+f,n,region(f),l.strip()])
write('BasicShapes',['Archivo','Línea','Referencia','Lugar','Uso y visibilidad','Código'],sites)
write('Montajes',['Archivo','Línea','Lugar','Condición','Código'],indirect)
write('Colocaciones',['Archivo','Línea','Lugar','Código'],places)
write('Llamadas',['Archivo','Línea','Lugar o módulo','Código'],calls)
print(len(sites),len(calls),collections.Counter(i[0] for i in places))
reg=json.loads((D/'Registro.json').read_text(encoding='utf8'))
rows=[];review=[]
for path,(kind,mats) in reg.items():
 obj=path.split('/')[-1]
 key=re.sub('^(SM_D_|SM_M_|SM_Bio_)','',obj)
 refs=[('Source/'+f,n,region(f)) for f,ls in lines.items() for n,l in enumerate(ls,1) if obj in l or (key!=obj and '"'+key+'"' in l and (not obj.startswith('SM_Bio_') or Path(f).stem in ['PlanetaMinas','MonstruoPrueba']))]
 if obj.startswith('SM_Bio_') and refs:
  refs.extend((p,n,z) for p,n,z,l in calls if 'SM_Bio_%s' in l and (('MonstruoPrueba' in p)==(key in ['Corona','Yelmo','Esquirla'])))
 if obj.startswith('SKM_Veta'):refs.extend(('Source/'+p,n,region(p)) for p,ls in lines.items() if 'EquipoJE' in p for n,l in enumerate(ls,1) if obj in l)
 if obj=='SM_Bio_Trampa':refs=[]
 refs=list(dict.fromkeys(refs))
 state='Con textura de proyecto' if mats and all(mats.values()) else 'Mixta' if any(mats.values()) else 'Sin textura de proyecto detectada'
 if not refs:state+=' · sin llamada directa localizada'
 row=[path,kind,state,' | '.join(dict.fromkeys(z for _,_,z in refs)) or 'Recurso sin ubicación C++ confirmada',' | '.join(p+'#L'+str(n) for p,n,_ in refs) or 'Content/'+path[6:]+'.uasset',' | '.join(m.split('/')[-1]+' ('+str(len(t))+')' for m,t in mats.items()),' | '.join(sorted({t for ts in mats.values() for t in ts}))]
 rows.append(row)
 if not mats or not all(mats.values()):review.append(row)
for name,data in [('Mallas',rows),('Revisar',review)]:write(name,['Paquete','Clase','Estado en disco','Lugar','Referencias','Materiales y nº de texturas','Texturas'],data)
print(len(rows),len(review),[i[0] for i in review if 'sin llamada' in i[2]])
