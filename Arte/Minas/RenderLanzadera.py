# blender -b Arte/Minas/Minas.blend -P Arte/Minas/RenderLanzadera.py
import bpy
from pathlib import Path
from mathutils import Vector

root=Path(__file__).resolve().parent
scene=bpy.context.scene
ship=scene.objects['SM_M_Lanzadera']
gear=scene.objects['SM_M_Tren']
for obj in list(scene.objects):
    if obj not in (ship,gear):
        bpy.data.objects.remove(obj,do_unlink=True)
ship.scale=(.01,)*3
ship.location.z=1.7
def material(name,color,metal):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    p=m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value=(*color,1)
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=.39
    return m

hull=material('Marfil y grafito',(.7,.7,.7),.28)
tree=hull.node_tree
sample=tree.nodes.new('ShaderNodeTexImage')
sample.image=bpy.data.images.load(str(root/'T_Colonia.png'))
sample.image.pack()
tree.links.new(sample.outputs[0],tree.nodes['Principled BSDF'].inputs['Base Color'])
for part in (ship,gear):
    part.hide_set(False)
    part.hide_render=False
    part.scale=ship.scale
    part.location.z=1.7
    part.data.materials[0]=hull
ground=material('Pista',(.18,.17,.175),.04)
bpy.ops.mesh.primitive_plane_add(size=1200)
bpy.context.object.data.materials.append(ground)
def aim(o):
    o.rotation_euler=(Vector((0,0,3.7))-o.location).to_track_quat('-Z','Y').to_euler()
for loc,power,size,color in [((6,-9,19),5900,11,(1,.79,.57)),((-12,9,14),9200,9,(.55,.78,1)),((15,9,7),2800,7,(1,.88,.74))]:
    bpy.ops.object.light_add(type='AREA',location=loc)
    lamp=bpy.context.object
    aim(lamp)
    lamp.data.energy=power
    lamp.data.size=size
    lamp.data.color=color
bpy.ops.object.camera_add(location=(27,-34,16))
scene.camera=bpy.context.object
aim(scene.camera)
scene.camera.data.lens=43
scene.world=bpy.data.worlds.new('Estudio')
scene.world.color=(.34,.43,.62)
scene.render.engine='CYCLES'
scene.cycles.samples=16
scene.cycles.use_denoising=True
scene.render.resolution_x=1440
scene.render.resolution_y=900
scene.render.resolution_percentage=100
scene.render.filepath=str(root/'Lanzadera.png')
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Lanzadera.blend'))
bpy.ops.render.render(write_still=True)
