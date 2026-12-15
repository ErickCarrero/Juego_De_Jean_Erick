import bpy, sys, os
from mathutils import Vector
out = sys.argv[sys.argv.index("--") + 1]
scn = bpy.context.scene
bpy.data.objects["Filo"].rotation_euler = (0, 0, 0)
cam = scn.camera; cam.data.lens = 120
scn.render.resolution_x = 700; scn.render.resolution_y = 700; scn.cycles.samples = 48
for n, t, loc in (("manoR", (-0.34, -0.04, 0.85), (-1.2, -1.6, 1.1)), ("manoL", (0.33, -0.02, 0.86), (1.4, -1.5, 1.0))):
    cam.location = loc
    cam.rotation_euler = (Vector(t) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    scn.render.filepath = os.path.join(out, f"zoom_{n}.png")
    bpy.ops.render.render(write_still=True)
