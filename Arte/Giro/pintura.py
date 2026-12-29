"""Pintura de Giro: la de Vado con otros colores, luces de tambor y relampago.

  T_Giro_Color    color pintado, sin luz
  T_Giro_Mascara  R brochazo que quiebra la sombra, G deja borde de luz, B cobre con brillo por bandas
  T_Giro_Luz      R partes encendidas, G tambor (1 a 6, dividido entre 6), B dibujo del rayo en el parche
Un tambor se ve encendido si Carga (0 a 6) llega a su numero. Apagado: parche oscuro y rayo de cobre.
"""
from pathlib import Path
_s = (Path(__file__).resolve().parent.parent / 'Vado' / 'pintura.py').read_text(encoding='utf-8')


def _c(a, b):
    global _s
    assert a in _s, a
    _s = _s.replace(a, b)


_c('T_Vado_', 'T_Giro_')
_c('VADO_LADO', 'GIRO_LADO')
_c("('Vado', 'Linea', 'Niebla')", "('Giro', 'Linea', 'Niebla', 'Rayo')")
_c("('Niebla', 'Aro')", "('Niebla', 'Rayo')")
_c("{'AroMitad': 3., 'Aguja': 5.}", "{'Vara': 3., 'Tambor': 5.}")
_c("('tela', 'lona')", "('azul', 'cuerda')")
_c("('laton', 'filo')", "('cobre',)")
_c("(BRILLA.get(n, .6 if n == 'hueso' else 0), 0, 0, 1)", "LUZ.get(n, (0, 0, 0, 1))")
for _a, _b in (('8f4426', '27305c'), ('c96c3a', '4a5d9c'), ('ec9c5c', '86a3e0'), ('ffd9a0', 'e6f0ff')):
    _c("'%s'" % _a, "'%s'" % _b)
_c('.5, luz), .5, .37)', '.5, luz), .5, .28)')
_c('(.52, .46, .53)', '(.66, .50, .44)')                                         # sombra calida: la morada de Vado ensucia el amarillo
_c('(.32, .29, .42)', '(.38, .28, .32)')
_c("        if n == 'Niebla':\n            co =", """        if n == 'Rayo':
            r = N('ShaderNodeMix')
            r.data_type = 'RGBA'
            L(sp.outputs[0], r.inputs[0])
            r.inputs[6].default_value, r.inputs[7].default_value = lineal('3f9dff'), lineal('f4fcff')
            d, g = N('ShaderNodeValue'), N('ShaderNodeMix')
            d.name, d.outputs[0].default_value, g.data_type = 'Dorado', 0, 'RGBA'
            L(d.outputs[0], g.inputs[0])
            L(r.outputs[2], g.inputs[6])
            h = N('ShaderNodeMix')
            h.data_type = 'RGBA'
            L(sp.outputs[0], h.inputs[0])
            h.inputs[6].default_value, h.inputs[7].default_value = lineal('ffa61a'), lineal('fff6c8')
            L(h.outputs[2], g.inputs[7])
            L(g.outputs[2], emi.inputs[0])
            L(cuenta('MULTIPLY_ADD', sp.outputs[0], .50, .45), mx.inputs[0])
            continue
        if n == 'Niebla':
            co =""")
_c("        L(c, emi.inputs[0])\n        mx.inputs[0].default_value = 1", """        carga = N('ShaderNodeValue')
        carga.name, carga.outputs[0].default_value = 'Carga', 3
        apaga = cuenta('MULTIPLY', cuenta('GREATER_THAN', s2.outputs[1], .05), cuenta('LESS_THAN', cuenta('DIVIDE', carga.outputs[0], 6), cuenta('SUBTRACT', s2.outputs[1], .05)))
        dib, fin = N('ShaderNodeMix'), N('ShaderNodeMix')
        dib.data_type = fin.data_type = 'RGBA'
        L(s2.outputs[2], dib.inputs[0])
        dib.inputs[6].default_value, dib.inputs[7].default_value = lineal('1b2130'), lineal('a8532f')
        L(apaga, fin.inputs[0])
        L(c, fin.inputs[6])
        L(dib.outputs[2], fin.inputs[7])
        d, g = N('ShaderNodeValue'), N('ShaderNodeMix')
        d.name, d.outputs[0].default_value, g.data_type = 'Dorado', 0, 'RGBA'
        prende = cuenta('MULTIPLY', s2.outputs[0], cuenta('MULTIPLY', cuenta('SUBTRACT', 1, s2.outputs[2]), cuenta('SUBTRACT', 1, apaga)))
        L(cuenta('MULTIPLY', d.outputs[0], prende), g.inputs[0])
        L(fin.outputs[2], g.inputs[6])
        g.inputs[7].default_value = lineal('ffdf4d')
        L(g.outputs[2], emi.inputs[0])
        mx.inputs[0].default_value = 1""")
exec(compile(_s, 'vado/pintura', 'exec'))
PALETA = dict(
    amarillo=('8a5512', 'eeb01c', 'ffd12e', 'fff0a0'), grafito=('12151f', '2c3547', '3b465c', '71819b'), cobre=('4a1f18', 'b05a34', 'd17a45', 'ffc08a'),
    azul=('10173a', '263a80', '31499a', '6f8fe0'), cuerda=('6b5a4e', 'd2c09b', 'eadfc0', 'fffaf0'))
LUCES = dict(luz='a6ecff', oscuro='0d1420', niebla='86a3e0', rayo='f4fcff')
LUZ = dict(luz=(1, 0, 0, 1))
for _i in range(1, 7):
    LUCES['par%d' % _i], LUCES['mar%d' % _i] = 'a6ecff', '232a3a'
    LUZ['par%d' % _i], LUZ['mar%d' % _i] = (1, _i / 6, 0, 1), (1, _i / 6, 1, 1)
DESGASTE = dict(amarillo=(.67, '8c5a22'), cobre=(.68, '5c7f78'), grafito=(.68, '57627a'))


def estudio(carpeta, A, ob, sueltas, varas):
    """Deja Giro.blend listo para mirar: varas en las manos y materiales parecidos a los del juego."""
    acabado()
    vara = sueltas['Vara']
    piezas = [ob, vara]
    for i, (h, w) in enumerate(varas.items()):
        o = vara if not i else vara.copy()
        if i:
            bpy.context.scene.collection.objects.link(o)
            o.name = 'SM_GiroVara_izq'
            o.constraints.clear()
            piezas.append(o)
        w = w.copy()
        w.translation *= 100
        c = o.constraints.new('CHILD_OF')
        c.target, c.subtarget, c.inverse_matrix = A, h, A.data.bones[h].matrix_local.inverted()
        o.matrix_world = w
    sueltas['Tambor'].location = (130, 0, 60)
    sueltas['Tambor'].hide_render = True
    sueltas['Tambor'].hide_set(True)
    linea_vista(piezas + [sueltas['Tambor']])
    for n in list(bpy.data.materials):
        if n.name.startswith('H_') or n.name == 'Horno':
            bpy.data.materials.remove(n)
    bpy.context.scene.view_settings.view_transform = 'Standard'
    bpy.ops.file.pack_all()
    bpy.ops.outliner.orphans_purge(do_recursive=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(carpeta / 'Giro.blend'))
