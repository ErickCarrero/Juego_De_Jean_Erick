import bpy,sys
from pathlib import Path
p=Path(sys.argv[-1])
with bpy.data.libraries.load(str(p/'Ferrocarril.blend')) as (a,b):
 b.objects=['SM_M_Socavon','SM_M_Tolvas']
for ob in b.objects:bpy.context.scene.collection.objects.link(ob)
s=(Path(bpy.data.filepath).parent/'ComprobarRuta.py').read_text(encoding='utf-8-sig')
exec(s.replace('"SM_M_Explanada",','"SM_M_Socavon","SM_M_Tolvas","SM_M_Explanada",'))
assert not comprobar('Paso central',[(x,-167,0) for x in range(4700,10700,15)])
