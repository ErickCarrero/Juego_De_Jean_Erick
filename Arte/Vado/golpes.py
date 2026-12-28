"""Posturas de combate de Vado y piezas de sus habilidades (lamina 2). Se corre despues de vado.py.

    python Arte/Vado/golpes.py [clip ...]        (necesita Vado.blend; o blender -b -P)

Cada clip es una lista de momentos con la postura en centimetros y grados: el frente es -Y, la izquierda del personaje +X.
Escribe Vado_Quieto (ciclo, con el Aro en la espalda), los golpes y SM_VadoPuno(Izq).fbx (el antebrazo que sale por el aro) y SM_VadoBruma.fbx.
"""
import math, random, sys
from pathlib import Path
import bpy, bmesh
from mathutils import Matrix, Vector as V, noise
AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI))
sys.dont_write_bytecode = True
import postura as P
R = P.R

# mueve/giro: cadera. torso: (inclina al frente, giro a su izquierda, ladeo). mira: igual, para el casco.
# pies: (x, y, giro, alzado). manos: (punto, codo, dedos, dorso, cierre).
BASE = dict(mueve=(0, 0, -3.5), giro=0, torso=(3, 0, 0), mira=(0, 0, 0),
            pie_l=(20.5, -3, 16, 0), pie_r=(-20.5, 2, -16, 0),
            mano_l=((42, -7, 94), (.45, 1, 0), (-.05, -.30, -.95), (.97, -.15, 0), 22),
            mano_r=((-42, -7, 94), (-.45, 1, 0), (.05, -.30, -.95), (-.97, -.15, 0), 22))
# Guardia de boxeo: la pierna izquierda delante.
GUARDIA = dict(BASE, mueve=(0, -1, -8), giro=-12, torso=(8, -10, 0), mira=(0, 18, 0),
               pie_l=(17, -24, 2, 0), pie_r=(-20, 25, -42, 0),
               mano_l=((25, -34, 128), (.75, .3, -1), (-.1, -.75, .65), (.75, -.4, .4), 68),
               mano_r=((-27, -20, 128), (-.8, .4, -1), (.1, -.75, .65), (-.75, -.4, .4), 68))
ARMA_R = dict(GUARDIA, giro=-26, torso=(5, -24, 0), mira=(0, 46, 0), mueve=(-2, 5, -9),
              mano_r=((-36, 14, 130), (-.6, 1, -.35), (0, -1, 0), (-.3, 0, 1), 72))
PUNO_R = dict(GUARDIA, giro=20, torso=(9, 24, 0), mira=(0, -38, 0), mueve=(1, -15, -12),
              pie_r=(-19, 22, -30, 3),
              mano_r=((-14, -68, 139), (-1, .1, -.5), (.02, -1, 0), (-.15, 0, 1), 72),
              mano_l=((29, 2, 104), (.7, 1, -.2), (-.1, -.9, .1), (.95, 0, .2), 60))
ARMA_L = dict(GUARDIA, giro=16, torso=(7, 22, 0), mira=(0, -34, 0), mueve=(1, -4, -9),
              mano_l=((35, 5, 130), (.6, 1, -.35), (0, -1, 0), (.3, 0, 1), 72))
PUNO_L = dict(GUARDIA, giro=-24, torso=(9, -22, 0), mira=(0, 40, 0), mueve=(-1, -15, -11),
              mano_l=((13, -68, 137), (1, .1, -.5), (-.02, -1, 0), (.15, 0, 1), 72))
ABRE = dict(BASE, mueve=(0, 2, -4), torso=(-5, 0, 0), mira=(-4, 0, 0),
            mano_l=((66, -24, 146), (.4, .5, -1), (.25, -.12, .96), (-.1, 1, .1), 14),
            mano_r=((-66, -24, 146), (-.4, .5, -1), (-.25, -.12, .96), (.1, 1, .1), 14))
JUNTA = dict(GUARDIA, giro=0, torso=(13, 0, 0), mira=(2, 0, 0), mueve=(0, -9, -12),
             mano_l=((8, -55, 132), (1, .2, -.4), (-.12, -.95, .25), (.97, -.1, 0), 12),
             mano_r=((-8, -55, 132), (-1, .2, -.4), (.12, -.95, .25), (-.97, -.1, 0), 12))
ESCUDO = dict(GUARDIA, giro=-8, torso=(6, -8, 0), mira=(-3, 14, 0), mueve=(0, -2, -10),
              mano_l=((27, -47, 122), (.9, .5, -.8), (-.35, -.80, .48), (.55, .1, .8), 42),
              mano_r=((-27, -47, 122), (-.9, .5, -.8), (.35, -.80, .48), (-.55, .1, .8), 42))
ALTO = dict(BASE, mueve=(0, 0, -4), giro=6, torso=(-4, 6, -3), mira=(-3, -8, 0),
            pie_l=(20, -10, 14, 0), pie_r=(-21, 8, -20, 0),
            mano_r=((-37, -14, 181), (-1, .1, 0), (.12, -.1, .99), (-.6, .75, 0), 74),
            mano_l=((34, -58, 134), (.8, .3, -.7), (.05, -1, .02), (.2, 0, 1), 10))
BAJA = dict(GUARDIA, giro=14, torso=(20, 14, 0), mira=(-14, -20, 0), mueve=(0, -10, -16),
            mano_r=((-15, -56, 104), (-1, .1, -.1), (.05, -.85, -.5), (-.1, -.4, .9), 74),
            mano_l=((40, 4, 104), (.8, 1, 0), (.1, -.6, -.75), (.95, 0, .1), 40))
CAE = dict(BASE, mueve=(0, 0, 0), giro=-12, torso=(17, -14, 0), mira=(18, 20, 0),
           pie_l=(17, -20, 8, 34), pie_r=(-19, 26, -10, 20),
           mano_r=((-39, 14, 171), (-1, .6, 0), (.2, -.2, .95), (-.7, .6, 0), 74),
           mano_l=((41, -40, 118), (.9, .5, -.3), (.1, -.85, -.5), (.4, -.2, .85), 12))
HINCA = dict(BASE, mueve=(0, -4, -45), giro=8, torso=(33, 10, 0), mira=(-24, -14, 0),
             pie_l=(24, -30, 14, 0), pie_r=(-21, 32, -18, 6),
             mano_r=((-14, -52, 14), (-1, .35, .2), (.05, -.42, -.9), (-.15, -.9, .4), 74),
             mano_l=((58, 6, 92), (.6, 1, .3), (.6, -.1, -.75), (.75, 0, .65), 14))
HUYE = dict(BASE, mueve=(0, -14, -22), torso=(30, 0, 0), mira=(-14, 0, 0),
            pie_l=(17, -30, 6, 4), pie_r=(-17, 32, -8, 10),
            mano_l=((40, 22, 112), (.8, .8, 0), (.2, .5, -.85), (.95, 0, .2), 16),
            mano_r=((-40, 22, 112), (-.8, .8, 0), (-.2, .5, -.85), (-.95, 0, .2), 16))

# nombre: [(segundo, postura), ...]. El juego mezcla la entrada y la salida.
CLIPS = {
    'Vado_Golpe': [(0, GUARDIA), (.09, ARMA_R), (.16, PUNO_R), (.27, PUNO_R), (.52, GUARDIA)],
    'Vado_GolpeIzq': [(0, GUARDIA), (.08, ARMA_L), (.15, PUNO_L), (.25, PUNO_L), (.48, GUARDIA)],
    'Vado_Cierre': [(0, GUARDIA), (.15, ABRE), (.24, ABRE), (.33, JUNTA), (.50, JUNTA), (.72, GUARDIA)],
    'Vado_Escudo': [(0, GUARDIA), (.10, ESCUDO), (2.2, ESCUDO)],
    'Vado_Abre': [(0, BASE), (.16, JUNTA), (.32, ABRE), (.78, ABRE), (1.05, BASE)],
    'Vado_Encrucijada': [(0, BASE), (.18, ALTO), (.46, ALTO), (.56, BAJA), (.80, BAJA), (1.05, BASE)],
    'Vado_Caida': [(0, BASE), (.12, CAE), (1.6, CAE)],
    'Vado_Impacto': [(0, CAE), (.06, HINCA), (.26, HINCA), (.62, BASE)],
    'Vado_Niebla': [(0, BASE), (.08, HUYE), (.30, HUYE), (.45, BASE)],
}


def lerp(a, b, t):
    if isinstance(a, dict):
        return {k: lerp(a[k], b[k], t) for k in a}
    if isinstance(a, tuple):
        return tuple(lerp(x, y, t) for x, y in zip(a, b))
    return a + (b - a) * t


def en(claves, t):
    for (t0, a), (t1, b) in zip(claves, claves[1:]):
        if t <= t1:
            x = (t - t0) / (t1 - t0)
            # los golpes aceleran; el resto entra y sale suave
            return lerp(a, b, x ** 1.7 if b in (PUNO_R, PUNO_L, JUNTA, BAJA, HINCA) and a is not b else x * x * (3 - 2 * x))
    return claves[-1][1]


def pose(A, k):
    padres = {b.name: b.parent.name if b.parent else None for b in A.data.bones}
    m = {b.name: b.matrix_local.copy() for b in A.data.bones}
    pies = {l: m['foot_' + l].copy() for l in 'lr'}
    rot = lambda b, eje, g: P.gira(m, padres, b, Matrix.Rotation(math.radians(g), 3, eje))
    P.lleva(m, padres, 'pelvis', Matrix.Translation(k['mueve']))
    rot('pelvis', 'Z', k['giro'])
    for l, s in (('l', 1), ('r', -1)):
        x, y, yaw, alza = k['pie_' + l]
        P.miembro(m, padres, 'thigh_' + l, 'calf_' + l, 'foot_' + l, V((x, y + 1, 8.2 + alza)), V((s * .25 + math.sin(math.radians(yaw)) * .6, -1, 0)))
        quiere = Matrix.Rotation(math.radians(yaw - s * 6.5), 3, 'Z') @ Matrix.Rotation(math.radians(min(alza, 25)), 3, 'X') @ pies[l].to_3x3()
        P.gira(m, padres, 'foot_' + l, quiere @ m['foot_' + l].to_3x3().inverted())
    f, g, l = k['torso']
    for b in ('spine_01', 'spine_02', 'spine_04'):
        rot(b, 'Z', g / 3), rot(b, 'X', f / 3), rot(b, 'Y', l / 3)
    f, g, l = k['mira']
    for b in ('neck_01', 'head'):
        rot(b, 'Z', g / 2), rot(b, 'X', f / 2), rot(b, 'Y', l / 2)
    falta = 0
    for l in 'lr':
        punto, codo, dedos, dorso, cierra = k['mano_' + l]
        S = m['upperarm_' + l].translation
        largo = sum((m[a + l].translation - m[b + l].translation).length for a, b in (('lowerarm_', 'upperarm_'), ('hand_', 'lowerarm_')))
        meta = V(punto)
        if (meta - S).length > largo * .985:                                    # brazo estirado: no se despega del hombro
            meta = S + (meta - S).normalized() * largo * .985
        falta = max(falta, (meta - V(punto)).length)
        P.miembro(m, padres, 'upperarm_' + l, 'lowerarm_' + l, 'hand_' + l, meta, V(codo))
        d = V(dedos).normalized()
        P.mano(m, padres, l, d, R.orto(V(dorso), d), cierra)
    return m, padres, falta


def exporta(A, nombre, n):
    sc = bpy.context.scene
    sc.render.fps, sc.frame_start, sc.frame_end = 60, 0, n
    bpy.ops.object.select_all(action='DESELECT')
    A.select_set(True)
    bpy.context.view_layer.objects.active = A
    bpy.ops.export_scene.fbx(filepath=str(AQUI / (nombre + '.fbx')), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_bones=True,
                             bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)


def suelta(o, nombre):
    o.name = nombre
    bpy.ops.object.select_all(action='DESELECT')
    o.hide_set(False)
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(AQUI / (nombre + '.fbx')), use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=False, bake_anim=False, colors_type='LINEAR', prioritize_active_color=True)
    print(nombre, len(o.data.polygons), [round(x, 1) for x in o.dimensions])


def puno(A, l, nombre):
    """Antebrazo y puno. El origen queda en el codo y el puno mira a +X. El izquierdo es de niebla."""
    m, padres, _ = pose(A, PUNO_R if l == 'r' else PUNO_L)
    for b in A.pose.bones:
        b.matrix = m[b.name]
        bpy.context.view_layer.update()
    cuerpo = bpy.data.objects['SKM_Vado']
    cuerpo.hide_set(False)
    ev = cuerpo.evaluated_get(bpy.context.evaluated_depsgraph_get())
    me = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=bpy.context.evaluated_depsgraph_get())
    grupos = {g.index for g in cuerpo.vertex_groups if g.name.endswith('_' + l) and g.name.startswith(('lowerarm', 'hand', 'index', 'middle', 'ring', 'pinky', 'thumb'))}
    codo, mano = m['lowerarm_' + l].translation, m['hand_' + l].translation
    x = (mano - codo).normalized()
    z = R.orto(V((0, 0, 1)), x)
    giro = Matrix((x, z.cross(x), z)).to_4x4()
    peso = [sum(g.weight for g in v.groups if g.group in grupos) for v in me.vertices]
    fuera = {v.index for v in me.vertices if peso[v.index] < .5}
    me.transform(giro @ Matrix.Translation(-codo) @ cuerpo.matrix_world)
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if any(v.index in fuera for v in f.verts)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(me)
    bm.free()
    for i in range(len(me.materials) - 1, -1, -1):
        if not any(p.material_index == i for p in me.polygons):
            me.materials.pop(index=i)
    o = bpy.data.objects.new(nombre, me)
    bpy.context.scene.collection.objects.link(o)
    suelta(o, nombre)


def bruma():
    """Jirones cobrizos agarrados al borde del aro, como en la lamina. Radio de medio metro, eje Z."""
    random.seed(7)
    bm = bmesh.new()
    for i in range(20):
        a = i / 20 * math.tau + random.uniform(-.09, .09)
        r, largo = random.uniform(3.2, 6.2), random.uniform(1., 2.3)
        F = Matrix.Rotation(a, 4, 'Z') @ Matrix.Translation((50 + random.uniform(-6, 3), 0, random.uniform(-2.5, 2.5))) @ Matrix.Rotation(random.uniform(-.5, .5), 4, 'Z')
        q = bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1)['verts']
        for v in q:
            p = v.co * r * (1 + .42 * noise.noise(v.co * 1.5 + V((i * 7, 0, 0))) + .16 * noise.noise(v.co * 3.6 + V((0, i * 5, 0))))
            v.co = F @ V((p.x * .8, p.y * largo, p.z * .85))
    me = bpy.data.meshes.new('SM_VadoBruma')
    bm.to_mesh(me)
    bm.free()
    me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    c = me.color_attributes.new('AO', 'BYTE_COLOR', 'CORNER')
    for x in c.data:
        x.color = (.95, 0, 0, 1)
    me.color_attributes.active_color = c
    me.uv_layers.new(name='UVMap')
    me.materials.append(next(s for s in bpy.data.materials if 'Niebla' in s.name))
    o = bpy.data.objects.new('SM_VadoBruma', me)
    bpy.context.scene.collection.objects.link(o)
    suelta(o, 'SM_VadoBruma')


if __name__ == '__main__':
    pide = [a for a in (sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]) if a.startswith(('Vado_', 'piezas'))]
    bpy.ops.wm.open_mainfile(filepath=str(AQUI / 'Vado.blend'))
    A = bpy.data.objects['Armature']
    A.hide_set(False)
    R0 = {b.name: b.matrix_local.copy() for b in A.data.bones}
    for l, s in (('l', 1), ('r', -1)):
        local = R0['hand_' + l].to_3x3().inverted() @ V((s, 0, 0))
        P.R0_dorso[l] = lambda k, l=l, v=local: k['hand_' + l].to_3x3() @ v
    if not pide or 'piezas' in pide:
        bruma()
        puno(A, 'r', 'SM_VadoPuno')
        puno(A, 'l', 'SM_VadoPunoIzq')
    if not pide or 'Vado_Quieto' in pide:
        base, padres, _ = pose(A, BASE)
        N, falta = R.animar([base] * 241, padres, True, 6, P.perfil)
        cierre = max((N[0][b].translation - N[-1][b].translation).length for b in N[0])
        assert falta < .5 and cierre < .1, (falta, cierre)
        R.escribir(A, 'Vado_Quieto', N, R0, padres)
        exporta(A, 'Vado_Quieto', 240)
    for nombre, claves in CLIPS.items():
        if pide and nombre not in pide:
            continue
        n = round(claves[-1][0] * 60)
        N, corto = [], 0
        for i in range(n + 1):
            m, padres, f = pose(A, en(claves, i / 60))
            N.append(m)
            corto = max(corto, f)
        bajo = min(m[b].translation.z - R0[b].translation.z for m in N for b in ('ball_l', 'ball_r'))
        print('%s %.2f s, brazo corto %.1f cm, suelo %.1f' % (nombre, n / 60, corto, bajo))
        R.escribir(A, nombre, N, R0, padres)
        exporta(A, nombre, n)
    print('VADO_GOLPES_OK')
