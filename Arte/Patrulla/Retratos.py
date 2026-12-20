"""Blender 5.3. Dos cámaras de retrato sobre las escenas originales. No guarda los .blend."""
from pathlib import Path
import math
import sys
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[2]
dest = root / "Saved" / "ReferenciasPatrulla"
dest.mkdir(parents=True, exist_ok=True)


def retrato(archer):
    modelo = 'Archer' if archer else 'Ronin'
    archivo = dest / ('Patrulla_Archer.png' if archer else 'Patrulla_Filo.png')
    if archivo.exists() and '--reemplazar' not in sys.argv:
        raise FileExistsError(f'Guarda tus retoques antes de usar --reemplazar para {archivo}')
    bpy.ops.wm.open_mainfile(filepath=str(root / 'Arte' / modelo / (modelo + '.blend')))
    s = bpy.context.scene
    cam = s.camera
    u = .01 if archer else 1.
    foco = u * Vector((0, 0, 158))
    cam.location = foco + Vector((-172, -389, 8 if archer else -36)) * u
    cam.rotation_euler = (foco - cam.location).to_track_quat('-Z', 'Y').to_euler()
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = (57 if archer else 60) * u
    cam.data.clip_end = 1200 * u
    q = cam.rotation_euler.to_quaternion()
    for o in s.objects:
        if o.type == 'MESH' and max(o.dimensions) > 800*u:
            o.hide_render = True

    def fondo(nombre, xy, z, color):
        distancia = cam.data.ortho_scale
        co = [foco + q @ (Vector((x, y, z))*distancia) for x,y in xy]
        mesh = bpy.data.meshes.new(nombre)
        mesh.from_pydata(co, [], [tuple(range(len(co)))])
        o = bpy.data.objects.new(nombre, mesh)
        s.collection.objects.link(o)
        o.visible_shadow = o.visible_diffuse = o.visible_glossy = False
        mat = bpy.data.materials.new(nombre)
        mat.use_nodes = True
        nodos = mat.node_tree
        em = nodos.nodes.new('ShaderNodeEmission')
        em.inputs[0].default_value = (*color, 1)
        nodos.links.new(em.outputs[0], nodos.nodes.get('Material Output').inputs[0])
        mesh.materials.append(mat)

    fondo('Tinta', [(-1,-1),(1,-1),(1,1),(-1,1)], -2.1,
          (.071,.018,.18) if archer else (.14,.042,.022))
    disco = [(.048+.47*math.cos(i*math.tau/96), .03+.47*math.sin(i*math.tau/96)) for i in range(96)]
    fondo('Aureola', disco, -2, (.45,.13,1.3) if archer else (1.45,.47,.068))
    fondo('Contraluz', [(-1,-1), (1,-1), (1,.57),(-1,-.69)], -1.9,
          (.23,.065,.58) if archer else (.73,.175,.036))

    def luz(area, pos, color, potencia, ancho):
        data = bpy.data.lights.new(area,'AREA')
        data.color = color
        data.energy = potencia * u**2
        data.shape = 'DISK'
        data.size = ancho * u
        o = bpy.data.objects.new(area, data)
        o.location = foco + Vector(pos)*u
        o.rotation_euler = (foco-o.location).to_track_quat('-Z','Y').to_euler()
        s.collection.objects.link(o)

    luz('Recorte', (54,34,18), (.57,.28,1) if archer else (1,.49,.1), 840000, 33)
    luz('Luz de ojos', (9,-64,-11), (.66,.76,1) if archer else (1,.72,.43), 102000, 42)
    luz('Reflejo', (-54,18,33), (.41,.82,1), 480000, 29)
    s.render.engine = 'CYCLES'
    s.cycles.device = 'CPU'
    s.cycles.samples = 12
    s.cycles.max_bounces = 3
    s.cycles.use_denoising = True
    s.render.resolution_percentage = 100
    s.render.resolution_x = s.render.resolution_y = 384
    s.render.filepath = str(archivo)
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGB'
    s.render.image_settings.color_depth = '8'
    bpy.ops.render.render(write_still=True)
    print('RETRATO_OK', archivo)


for es_archer in (False, True):
    retrato(es_archer)
