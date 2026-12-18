"""Validación de la escena de lanzamiento y de su atlas. Ejecutar sobre Humo.blend."""
import bpy,math
s=bpy.context.scene
o=s.objects['SM_Humo']
a=o.parent
assert a.type=='ARMATURE' and len(a.data.bones)==106 and o.parent_bone=='ik_hand_gun'
assert s.unit_settings.scale_length>0.0099 and s.unit_settings.scale_length<0.0101
assert s.render.fps==60 and s.frame_end==38
m=o.data
m.calc_loop_triangles()
assert 100<=len(m.loop_triangles)<=800
assert all(p.normal.length>.99 and p.area>0 for p in m.polygons)
assert all(0<=x<=1 for q in m.uv_layers.active.data for x in q.uv)
assert 9.9<o.dimensions.z<10.8
maps=[i for i in bpy.data.images if i.name.startswith('T_V0_')]
assert len(maps)==4 and all(i.size[:]==(2048,2048) and i.packed_file for i in maps)
# El frasco es una pieza rígida. Comprobar los pesos del traje de referencia.
s.frame_set(10)
armor=next(x for x in s.objects if x.type=='MESH' and x.data.materials and x.data.materials[0] and x.data.materials[0].name=='Archer')
assert all(abs(sum(g.weight for g in v.groups)-1)<.002 for v in armor.data.vertices)
assert (o.matrix_world.translation-a.pose.bones['middle_01_r'].head).length<6
s.frame_set(27)
assert o.hide_render and 0<o.matrix_world.translation.z<8
print('V0_OK',len(m.loop_triangles),'triángulos',len(maps),'mapas',len(a.data.bones),'huesos')
