"""Inventario de dependencias sin cargar ni guardar paquetes."""
import unreal as u, json
from pathlib import Path
r=u.AssetRegistryHelpers.get_asset_registry()
r.search_all_assets(True)
assets={str(a.package_name):str(a.asset_class_path.asset_name) for a in r.get_assets_by_path('/Game',recursive=True)}
opt=u.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
def deps(pkg):
 return sorted(str(d) for d in r.get_dependencies(pkg,opt) or [] if str(d)!=pkg and str(d).startswith(('/Game/','/Engine/')))
def walk(pkg,seen):
 if pkg in seen:return set()
 seen.add(pkg)
 result=set()
 for d in deps(pkg):
  k=assets.get(d,'')
  if k.startswith('Texture'):result.add(d)
  if k.startswith('Material'):result.update(walk(d,seen))
 return result
data={}
for p,k in sorted(assets.items()):
 if k not in ('StaticMesh','SkeletalMesh'):continue
 mats=[d for d in deps(p) if assets.get(d,'').startswith('Material') or d.startswith('/Engine/')]
 data[p]=[k,{m:sorted(walk(m,set())) for m in mats}]
Path(__file__).with_name('Registro.json').write_text(json.dumps(data,ensure_ascii=False,indent=1),encoding='utf8')
u.log('REGISTRO_OK '+str(len(data)))
