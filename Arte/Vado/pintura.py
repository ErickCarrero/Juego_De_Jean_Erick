"""Pintura de Vado: colores por material, reparto de UV y horneado de las tres texturas.

Los canales son los de Filo y Archer (Tools/MaterialFilo.py):
  T_Vado_Color    color pintado, sin luz
  T_Vado_Mascara  R brochazo que quiebra la sombra, G deja borde de luz, B laton con brillo por bandas
  T_Vado_Luz      R partes encendidas (aguja, marcas del visor, luces del Aro)
"""
import math
import bpy, bmesh
import numpy as np
from mathutils import Vector as V

import os
LADO = int(os.environ.get("VADO_LADO", 4096))
# honda, media, base, clara
PALETA = dict(
    tela=('66504a', 'c4ae88', 'd9c6a0', 'f3e6c4'), oxido=('5a2420', 'a84a2c', 'c4572f', 'e88a4c'), metal=('1f2a3d', '5f7690', '7289a0', 'b7cbd6'),
    oscuro=('14151f', '343849', '40465a', '6b7488'), laton=('4b2c1c', 'b87e38', 'cf9040', 'ffd584'), lona=('0d3440', '1b8380', '1f9490', '6ad8c4'),
    goma=('17131a', '3a303f', '463c48', '6d6270'), filo=('5b6f80', 'c4d6de', 'dcebec', 'ffffff'))
LUCES = dict(teal='4fe6d4', hueso='fff3d0', ambar='ffb347', cristal='131b2e', niebla='ec9c5c')
BRILLA = dict(teal=.9, ambar=1.)
DESGASTE = dict(metal=(.635, 'a3552f'), laton=(.69, '5c6a58'), oxido=(.64, '6d7c8a'), tela=(.70, '9a7654'))
PASES = ('Color', 'Mascara', 'Luz')


def lineal(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c) + (1,)


def material(n):
    """Material de horneado: un emisor por pase. `pase` decide cual llega a la salida."""
    m = bpy.data.materials.get('H_' + n)
    if m:
        return m
    m = bpy.data.materials.new('H_' + n)
    m.use_nodes = True
    t = m.node_tree
    t.nodes.clear()
    N, L = t.nodes.new, t.links.new

    def emisor(pase, color=None, sale=None):
        e = N('ShaderNodeEmission')
        e.name = pase
        if sale is not None:
            L(sale, e.inputs[0])
        else:
            e.inputs[0].default_value = color

    def cuenta(op, a, b=None, c=None):
        q = N('ShaderNodeMath')
        q.operation = op
        for i, x in enumerate((a, b, c)):
            if isinstance(x, (int, float)):
                q.inputs[i].default_value = x
            elif x is not None:
                L(x, q.inputs[i])
        return q.outputs[0]

    def mezcla(f, a, b):
        q = N('ShaderNodeMix')
        q.data_type = 'RGBA'
        L(f, q.inputs[0])
        for x, i in ((a, 6), (b, 7)):
            if isinstance(x, str):
                q.inputs[i].default_value = lineal(x)
            else:
                L(x, q.inputs[i])
        return q.outputs[2]

    def ruido(coord, escala, detalle, torcido=0., aspero=.5):
        q = N('ShaderNodeTexNoise')
        for k, v in (('Scale', escala), ('Detail', detalle), ('Distortion', torcido), ('Roughness', aspero)):
            q.inputs[k].default_value = v
        L(coord, q.inputs['Vector'])
        return q.outputs[0]
    N('ShaderNodeOutputMaterial').name = 'Salida'
    N('ShaderNodeTexImage').name = 'Destino'
    if n in LUCES:
        emisor('Color', lineal(LUCES[n]))
        emisor('Mascara', (.5, 0, 0, 1))
        emisor('Luz', (BRILLA.get(n, .6 if n == 'hueso' else 0), 0, 0, 1))
        return m
    p = PALETA[n]
    tc = N('ShaderNodeTexCoord').outputs['Object']
    mp = N('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = (1, 1, .32)
    L(tc, mp.inputs[0])
    brocha = ruido(mp.outputs[0], 17, 3, 1.2)
    geo = N('ShaderNodeNewGeometry')
    sep = N('ShaderNodeSeparateXYZ')
    L(geo.outputs['Normal'], sep.inputs[0])
    # mas claro donde la forma mira hacia arriba
    tono = cuenta('MULTIPLY_ADD', sep.outputs['Z'], .10, brocha)
    col = mezcla(cuenta('GREATER_THAN', tono, .36), p[1], p[2])
    col = mezcla(cuenta('GREATER_THAN', tono, .80), col, p[3])
    if n in DESGASTE:
        corte, h = DESGASTE[n]
        col = mezcla(cuenta('MULTIPLY', cuenta('GREATER_THAN', ruido(tc, 9, 6, 0, .7), corte), .8), col, h)
    if n not in ('tela', 'lona'):                                              # canto gastado
        bi = N('ShaderNodeBevel')
        bi.samples = 6
        bi.inputs['Radius'].default_value = .006
        d = N('ShaderNodeVectorMath')
        d.operation = 'DOT_PRODUCT'
        L(bi.outputs[0], d.inputs[0])
        L(geo.outputs['Normal'], d.inputs[1])
        col = mezcla(cuenta('LESS_THAN', cuenta('MULTIPLY_ADD', brocha, .05, d.outputs['Value']), .975), col, p[3])
    ao = N('ShaderNodeAmbientOcclusion')
    ao.samples = 8
    ao.inputs['Distance'].default_value = .022
    col = mezcla(cuenta('LESS_THAN', cuenta('MULTIPLY_ADD', brocha, .25, ao.outputs['AO']), .62), col, p[0])
    emisor('Color', sale=col)
    cc = N('ShaderNodeCombineColor')
    L(cuenta('MULTIPLY_ADD', brocha, 1.5, -.25), cc.inputs[0])
    cc.inputs[1].default_value, cc.inputs[2].default_value = 1, float(n in ('laton', 'filo'))
    emisor('Mascara', sale=cc.outputs[0])
    emisor('Luz', (0, 0, 0, 1))
    return m


def numero(obj, F, alto):
    """El 07 del peto."""
    c = bpy.data.curves.new('n', 'FONT')
    c.body, c.size, c.extrude, c.align_x, c.align_y, c.resolution_u, c.offset = '07', alto, .002, 'CENTER', 'CENTER', 3, .0022
    o = bpy.data.objects.new('n', c)
    bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(o)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bm.to_mesh(me)
    bm.free()
    obj([F @ v.co for v in me.vertices], [tuple(p.vertices) for p in me.polygons], 'hueso', 0)


def reunir(piezas, carpeta):
    """Aplica biseles, reparte las UV, hornea y devuelve [(grupo, datos de la pieza)]."""
    sc = bpy.context.scene
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    sal, vs, fs, mats, nom = [], [], [], [], {}
    for o, m, ac, linea, opaco in piezas:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
        co = np.empty(len(me.vertices) * 3, np.float32)
        me.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        # normal por area: los planos quedan planos y solo gira el bisel
        no = np.zeros_like(co)
        for p in me.polygons:
            for i in p.vertices:
                no[i] += np.array(p.normal) * p.area
        no /= np.linalg.norm(no, axis=1, keepdims=True) + 1e-12
        caras = [tuple(p.vertices) for p in me.polygons]
        d = dict(v=co, n=[tuple(map(float, x)) for x in no], f=caras, linea=linea, opaco=opaco, peso=ac['peso'], morfo=ac['morfo'])
        g = ac['grupo']
        sal.append((g, d))
        if g in ('Niebla', 'Aro'):
            d['uv'] = [(.0, .0)] * sum(map(len, caras))
            continue
        lejos = {'AroMitad': 3., 'Aguja': 5.}.get(g, 0.)                       # separados para que no se hagan sombra
        ini = len(vs)
        vs += [(x + lejos, y, z) for x, y, z in co]
        fs += [tuple(ini + i for i in f) for f in caras]
        idx = [nom.setdefault(q.name, len(nom)) for q in me.materials]
        mats += [idx[p.material_index] for p in me.polygons]
        d['desde'] = True
    me = bpy.data.meshes.new('Horneado')
    me.from_pydata(vs, [], fs)
    for q in nom:
        me.materials.append(bpy.data.materials[q])
    me.polygons.foreach_set('material_index', mats)
    me.shade_smooth()
    ob = bpy.data.objects.new('Horneado', me)
    for o, *_ in piezas:
        bpy.data.objects.remove(o)
    sc.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.0012, area_weight=.4)
    bpy.ops.object.mode_set(mode='OBJECT')
    hornear(ob, carpeta)
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv, k = uv.reshape(-1, 2), 0
    for g, d in sal:
        if d.pop('desde', None):
            n = sum(map(len, d['f']))
            d['uv'] = [tuple(map(float, x)) for x in uv[k:k + n]]
            k += n
    assert k == len(uv)
    # el Aro cerrado son dos mitades: comparte la pintura de una
    una = [d for g, d in sal if g == 'AroMitad']
    for i, d in enumerate([d for g, d in sal if g == 'Aro']):
        assert d['f'] == una[i % len(una)]['f']
        d['uv'] = una[i % len(una)]['uv']
    bpy.data.objects.remove(ob)
    return sal


def hornear(ob, carpeta):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 6
    sc.cycles.use_denoising = False
    sc.render.bake.margin = 10
    sc.render.bake.target = 'IMAGE_TEXTURES'
    for pase in PASES:
        im = bpy.data.images.new('T_Vado_' + pase, LADO, LADO, alpha=False)
        im.colorspace_settings.name = 'sRGB' if pase == 'Color' else 'Non-Color'
        for m in ob.data.materials:
            t = m.node_tree
            t.nodes['Destino'].image = im
            t.nodes.active = t.nodes['Destino']
            t.links.new(t.nodes[pase].outputs[0], t.nodes['Salida'].inputs[0])
        sc.cycles.samples = 6 if pase == 'Color' else 1
        bpy.ops.object.bake(type='EMIT')
        im.filepath_raw = str(carpeta / ('T_Vado_%s.png' % pase))
        im.file_format = 'PNG'
        im.save()
        print('HORNEADO', pase, flush=True)


# ------------------------------------------------------------------------------------------------ vista en Blender
def acabado():
    """Imita en Blender M_VadoAnime, M_VadoLinea y M_VadoNiebla. Solo sirve para mirar el modelo aqui."""
    for n in ('Vado', 'Linea', 'Niebla'):
        m = bpy.data.materials[n]
        m.use_nodes = True
        t = m.node_tree
        t.nodes.clear()
        N, L = t.nodes.new, t.links.new

        def cuenta(op, a, b=None, c=None):
            q = N('ShaderNodeMath')
            q.operation = op
            for i, x in enumerate((a, b, c)):
                if isinstance(x, (int, float)):
                    q.inputs[i].default_value = x
                elif x is not None:
                    L(x, q.inputs[i])
            return q.outputs[0]

        def punto(a, b):
            q = N('ShaderNodeVectorMath')
            q.operation = 'DOT_PRODUCT'
            for i, x in enumerate((a, b)):
                if isinstance(x, tuple):
                    q.inputs[i].default_value = V(x).normalized()
                else:
                    L(x, q.inputs[i])
            return q.outputs['Value']

        def tinte(f, a, b):
            q = N('ShaderNodeMix')
            q.data_type, q.blend_type = 'RGBA', 'MULTIPLY'
            L(f, q.inputs[0])
            L(a, q.inputs[6])
            q.inputs[7].default_value = b + (1,)
            return q.outputs[2]
        geo, sal, emi, tr, mx = N('ShaderNodeNewGeometry'), N('ShaderNodeOutputMaterial'), N('ShaderNodeEmission'), N('ShaderNodeBsdfTransparent'), N('ShaderNodeMixShader')
        vc = N('ShaderNodeVertexColor')
        vc.layer_name = 'AO'
        sp = N('ShaderNodeSeparateColor')
        L(vc.outputs[0], sp.inputs[0])
        L(tr.outputs[0], mx.inputs[1])
        L(emi.outputs[0], mx.inputs[2])
        L(mx.outputs[0], sal.inputs[0])
        luz = punto(geo.outputs['Normal'], (-.55, -.62, .72))
        if n == 'Niebla':
            co = N('ShaderNodeTexCoord')
            ru = N('ShaderNodeTexNoise')
            ru.inputs['Scale'].default_value = .14
            L(co.outputs['Object'], ru.inputs['Vector'])
            ra = N('ShaderNodeValToRGB')
            ra.color_ramp.interpolation = 'CONSTANT'
            e = ra.color_ramp.elements
            for i, (p, h) in enumerate(((0, '8f4426'), (.34, 'c96c3a'), (.60, 'ec9c5c'), (.90, 'ffd9a0'))):
                q = e[i] if i < 2 else e.new(p)
                q.position, q.color = p, lineal(h)
            L(cuenta('MULTIPLY_ADD', cuenta('MULTIPLY_ADD', ru.outputs[0], .5, luz), .5, .37), ra.inputs[0])
            L(ra.outputs[0], emi.inputs[0])
            k = cuenta('ADD', cuenta('MULTIPLY_ADD', ru.outputs[0], .55, -.27), cuenta('ABSOLUTE', punto(geo.outputs['Normal'], geo.outputs['Incoming'])))
            mr = N('ShaderNodeMapRange')
            mr.interpolation_type = 'SMOOTHSTEP'
            mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = .18, .80
            L(k, mr.inputs['Value'])
            L(cuenta('MULTIPLY', cuenta('MULTIPLY', mr.outputs[0], sp.outputs[0]), cuenta('SUBTRACT', 1, geo.outputs['Backfacing'])), mx.inputs[0])
            continue
        im = N('ShaderNodeTexImage')
        im.image = bpy.data.images['T_Vado_Color']
        if n == 'Linea':
            neg = tinte(cuenta('ADD', 1, 0), im.outputs[0], (.10, .075, .13))
            L(neg, emi.inputs[0])
            L(cuenta('SUBTRACT', 1, geo.outputs['Backfacing']), mx.inputs[0])
            m.use_backface_culling = True
            continue
        ms, lu = N('ShaderNodeTexImage'), N('ShaderNodeTexImage')
        ms.image, lu.image = bpy.data.images['T_Vado_Mascara'], bpy.data.images['T_Vado_Luz']
        s1, s2 = N('ShaderNodeSeparateColor'), N('ShaderNodeSeparateColor')
        L(ms.outputs[0], s1.inputs[0])
        L(lu.outputs[0], s2.inputs[0])
        s = cuenta('MULTIPLY_ADD', luz, .5, .5)
        s = cuenta('ADD', s, cuenta('MULTIPLY_ADD', s1.outputs[0], .45, -.225))
        s = cuenta('ADD', s, cuenta('MULTIPLY_ADD', cuenta('MINIMUM', 1, cuenta('MULTIPLY', sp.outputs[0], 1.25)), .42, -.357))
        s = cuenta('ADD', s, s2.outputs[0])
        c = tinte(cuenta('LESS_THAN', s, .93), im.outputs[0], (.52, .46, .53))
        c = tinte(cuenta('LESS_THAN', s, .74), c, (.32, .29, .42))
        L(c, emi.inputs[0])
        mx.inputs[0].default_value = 1


def linea_vista(objs, grosor=.75):
    """En el juego el contorno lo separa el material; aqui se mueve la segunda piel."""
    for o in objs:
        me = o.data
        if 'Linea' not in me.materials:
            continue
        k = me.materials.find('Linea')
        idx = np.array(sorted({i for p in me.polygons if p.material_index == k for i in p.vertices}))
        ng = o.vertex_groups.new(name='Tinta')
        for i in idx:
            ng.add([int(i)], me.color_attributes['AO'].data[int(i)].color[1], 'REPLACE')
        q = o.modifiers.new('Tinta', 'DISPLACE')
        q.strength, q.mid_level, q.vertex_group, q.direction = grosor, 0, 'Tinta', 'CUSTOM_NORMAL'


def estudio(carpeta, A, ob, sueltas, visor, enganche):
    from mathutils import Matrix
    acabado()
    ad = Matrix.Diagonal((100, 100, 100, 1))
    aguja, aro = sueltas['Aguja'], sueltas['Aro']
    for o, f in ((aguja, visor @ Matrix.Rotation(math.radians(-25), 4, 'Z')), (aro, Matrix.Translation(V(enganche) + V((0, .065, -.05))) @ Matrix.Rotation(math.pi / 2, 4, 'X'))):
        w = f.copy()
        w.translation *= 100
        c = o.constraints.new('CHILD_OF')
        c.target, c.subtarget = A, 'head' if o is aguja else 'spine_04'
        c.inverse_matrix = A.data.bones[c.subtarget].matrix_local.inverted()
        o.matrix_world = w
    sueltas['AroMitad'].location = (130, 0, 60)
    sueltas['Portal'].location = (130, 0, 60)
    for k in ('AroMitad', 'Portal'):
        sueltas[k].hide_render = True
        sueltas[k].hide_set(True)
    linea_vista([ob, aro, sueltas['AroMitad']])
    for n in list(bpy.data.materials):
        if n.name.startswith('H_') or n.name == 'Horno':
            bpy.data.materials.remove(n)
    sc = bpy.context.scene
    sc.view_settings.view_transform = 'Standard'
    bpy.ops.file.pack_all()
    bpy.ops.outliner.orphans_purge(do_recursive=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(carpeta / 'Vado.blend'))
