"""Vista de montaje sin las muestras vivas que coloca Unreal."""
import bpy
from mathutils import Vector
s=bpy.context.scene
s.render.engine='BLENDER_WORKBENCH'
s.display.shading.color_type='MATERIAL'
s.display.shading.show_cavity=True
s.display.shading.cavity_type='BOTH'
for m in bpy.data.materials:
    if m.node_tree:
        m.diffuse_color=m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value
bpy.ops.object.camera_add(location=(-120,2020,185))
c=s.camera=bpy.context.object
c.data.lens=19
c.data.clip_end=5000
c.rotation_euler=(Vector((-665,2070,168))-c.location).to_track_quat('-Z','Y').to_euler()
s.render.resolution_x,s.render.resolution_y,s.render.resolution_percentage=960,540,100
s.render.filepath='//Montaje.png'
bpy.ops.render.render(write_still=True)
