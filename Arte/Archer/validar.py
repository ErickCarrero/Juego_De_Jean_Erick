import bpy
s=bpy.context.scene
a=next(o for o in s.objects if o.type=='ARMATURE')
ims=[i for i in bpy.data.images if i.source=='FILE']
print([(i.name,i.size[:],bool(i.packed_file)) for i in ims])
assert len(ims)==3 and all(i.packed_file and i.size[0]==4096 for i in ims)
meshes=[o for o in s.objects if o.type=='MESH' and any(m.type=='ARMATURE' and m.object==a for m in o.modifiers)]
print(len(meshes),len(a.data.bones))
bad=[o.name for o in meshes if any(abs(sum(g.weight for g in v.groups)-1)>.001 for v in o.data.vertices)]
print('bad weights',len(bad),bad[:8])
assert not bad
def pts(name,f):
 s.frame_set(f)
 o=s.objects[name].evaluated_get(bpy.context.evaluated_depsgraph_get())
 return [o.matrix_world@v.co for v in o.data.vertices]
def delta(x,y):return max((i-j).length for i,j in zip(x,y))
x=pts('Manto',1)
d=delta(x,pts('Manto',48))
loop=delta(x,pts('Manto',97))
print('cape',d,loop)
assert d>.001 and loop<.0001
a.hide_set(False)
x=pts('Empuñadura',1)
b=a.pose.bones['hand_l']
b.rotation_mode='XYZ'
b.rotation_euler.y+=.3
bpy.context.view_layer.update()
d=delta(x,pts('Empuñadura',1))
print('bow',d)
assert d>.001
print('OK')
