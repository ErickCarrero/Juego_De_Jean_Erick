"""Hombros, cuello y codos de Filo.

El IK de Blender dejaba saltar el codo al otro lado del brazo entre dos cuadros y no movia ni el cuello ni las
claviculas. Aqui se vuelven a resolver los brazos sobre el clip ya hecho: las manos, la espada y la mirada no cambian.

Solo, sobre un .blend con los clips marcados en la linea de tiempo (nombre y cuadro inicial):
blender -b --python-exit-code 1 -P Arte/Katana/Brazos.py -- origen.blend carpeta_salida [--blend nombre.blend] [clip ...]
"""
import bpy, math
from mathutils import Matrix, Vector, Quaternion

LADOS = {'r': 1, 'l': -1}
CUELLO = (('neck_01', .28), ('neck_02', .30))   # parte del giro de la cabeza que hace cada vertebra
HOMBRO, HOMBRO_MAX = .16, 15.                    # parte del giro del brazo que sigue la clavicula, y tope en grados
HUESOS = ['neck_01', 'neck_02', 'head'] + [b + l for l in 'rl' for b in ('clavicle_', 'upperarm_', 'lowerarm_', 'hand_')]

def _orto(v, eje):
    w = v - eje * v.dot(eje)
    return w.normalized() if w.length > 1e-5 else None

def _base(u, b):
    return Matrix((u, b, u.cross(b))).transposed()

def _suaviza(vals, sigma, ciclo):
    r = max(1, math.ceil(sigma * 3)); n = len(vals)
    pesos = [math.exp(-.5 * (k / sigma) ** 2) for k in range(-r, r + 1)]
    def en(i):
        if ciclo: return vals[i % (n - 1)]
        # Reflejo impar: el primer y el ultimo cuadro conservan su valor.
        if i < 0: return vals[0] * 2 - vals[min(-i, n - 1)]
        if i >= n: return vals[-1] * 2 - vals[max(2 * (n - 1) - i, 0)]
        return vals[i]
    s = sum(pesos)
    return [sum((en(i + k - r) * p for k, p in enumerate(pesos)), vals[0] * 0) / s for i in range(n)]

def corregir(A, ini, fin, ciclo):
    """Devuelve (error maximo de mano en cm, giro maximo del codo por cuadro en grados)."""
    scn = bpy.context.scene; PB, BR = A.pose.bones, A.data.bones
    rest = lambda b: BR[b].matrix_local
    N = fin - ini + 1
    lee = HUESOS + ['spine_05']
    O = []
    for f in range(ini, fin + 1):
        scn.frame_set(f)
        O.append({b: PB[b].matrix.copy() for b in lee})
    nuevo = [dict(spine_05=o['spine_05']) for o in O]

    # Cuello: reparte el giro de la cabeza; la cabeza conserva su orientacion.
    for o, m in zip(O, nuevo):
        pecho = o['spine_05'] @ rest('spine_05').inverted()
        giro = (pecho.to_quaternion().inverted() @ (o['head'] @ rest('head').inverted()).to_quaternion())
        if giro.w < 0: giro.negate()
        padre, acum = 'spine_05', 0.
        for b, parte in CUELLO:
            acum += parte
            lugar = (m[padre] @ rest(padre).inverted() @ rest(b)).translation
            R = (pecho.to_quaternion() @ Quaternion().slerp(giro, acum)).to_matrix() @ rest(b).to_3x3()
            m[b] = Matrix.Translation(lugar) @ R.to_4x4(); padre = b
        lugar = (m[padre] @ rest(padre).inverted() @ rest('head')).translation
        m['head'] = Matrix.Translation(lugar) @ o['head'].to_quaternion().to_matrix().to_4x4()

    peor_mano = peor_giro = 0.
    for l, s in LADOS.items():
        C, U, F, H = (b + l for b in ('clavicle_', 'upperarm_', 'lowerarm_', 'hand_'))
        S0, E0, H0 = (rest(b).translation for b in (U, F, H))
        L1, L2 = (E0 - S0).length, (H0 - E0).length
        u1, u2 = (E0 - S0).normalized(), (H0 - E0).normalized()
        # El eje de la bisagra sale del pliegue del codo en reposo.
        bis = _orto(E0 - (S0 + H0) / 2, (H0 - S0).normalized())
        B1, B2 = _base(u1, _orto(bis, u1)), _base(u2, _orto(bis, u2))
        d0 = (H0 - S0).normalized()
        # Clavicula: sigue a la mano vista desde el pecho, que es continua aunque el codo salte.
        ejes = []
        for o in O:
            q = (o['spine_05'] @ rest('spine_05').inverted()).to_quaternion()
            S = o[U].translation
            v = d0.rotation_difference(q.inverted() @ (o[H].translation - S).normalized())
            a = v.angle; ejes.append(v.axis * (math.radians(HOMBRO_MAX) * math.tanh(a * HOMBRO / math.radians(HOMBRO_MAX))))
        ejes = _suaviza(ejes, 2.0, ciclo)
        hombros, direc = [], []
        for o, m, e in zip(O, nuevo, ejes):
            T = o['spine_05'] @ rest('spine_05').inverted()
            c0 = rest(C).translation
            R = Quaternion(e.normalized(), e.length).to_matrix().to_4x4() if e.length > 1e-6 else Matrix()
            m[C] = T @ Matrix.Translation(c0) @ R @ Matrix.Translation(-c0) @ rest(C)
            hombros.append((m[C] @ rest(C).inverted() @ S0.to_4d()).to_3d())
        # Codo: angulo alrededor de la linea hombro-mano, medido desde una direccion natural (abajo, afuera y atras).
        ang = []; marcos = []; previo = None
        for o, S in zip(O, hombros):
            q = (o['spine_05'] @ rest('spine_05').inverted()).to_quaternion()
            eje = (o[H].translation - S).normalized()
            natural = _orto(q @ Vector((-s * .55, .35, -1.)), eje)
            if previo:   # referencia sin giro propio de un cuadro a otro
                ref = _orto(previo[0].rotation_difference(eje) @ previo[1], eje)
            else: ref = natural
            otro = eje.cross(ref)
            medir = lambda v: math.atan2(v.dot(otro), v.dot(ref))
            an = medir(natural)
            real = _orto(o[F].translation - o[U].translation, (o[H].translation - o[U].translation).normalized())
            dif = (medir(real) - an + math.pi) % math.tau - math.pi if real else 0.
            t = an + math.radians(45) * math.sin(dif)
            if ang: t = ang[-1] + (t - ang[-1] + math.pi) % math.tau - math.pi
            ang.append(t); marcos.append((eje, ref, otro)); previo = (eje, ref)
        if ciclo:
            # La referencia puede volver girada al cerrar el ciclo: ese resto se reparte.
            e0, r0, o0 = marcos[0]; e1, r1, o1 = marcos[-1]
            resto = math.atan2(r1.dot(o0), r1.dot(r0))
            lineal = [resto * i / (N - 1) for i in range(N)]
            total = [a + b for a, b in zip(ang, lineal)]
            vuelta = round((total[-1] - total[0]) / math.tau)
            assert vuelta == 0, 'el codo da una vuelta entera'
            ang = [a - b for a, b in zip(_suaviza(total, 1.6, True), lineal)]
        else: ang = _suaviza(ang, 1.6, False)
        pecho_prev = None
        for i, (o, m, S) in enumerate(zip(O, nuevo, hombros)):
            eje, ref, otro = marcos[i]
            dob = ref * math.cos(ang[i]) + otro * math.sin(ang[i])
            meta = o[H].translation; largo = (meta - S).length
            dist = min(max(largo, abs(L1 - L2) + .5), (L1 + L2) * .998)
            peor_mano = max(peor_mano, abs(largo - dist))
            a = (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist); h = math.sqrt(max(L1 * L1 - a * a, 0))
            E = S + eje * a + dob * h; Hn = S + eje * dist
            v1, v2 = (E - S).normalized(), (Hn - E).normalized()
            m[U] = Matrix.Translation(S) @ (_base(v1, _orto(dob, v1)) @ B1.transposed() @ rest(U).to_3x3()).to_4x4()
            m[F] = Matrix.Translation(E) @ (_base(v2, _orto(dob, v2)) @ B2.transposed() @ rest(F).to_3x3()).to_4x4()
            m[H] = Matrix.Translation(Hn) @ o[H].to_quaternion().to_matrix().to_4x4()
            rel = (o['spine_05'].to_quaternion().inverted() @ dob)
            if pecho_prev: peor_giro = max(peor_giro, math.degrees(rel.angle(pecho_prev)))
            pecho_prev = rel
    # Escribir solo el giro local de cada hueso.
    ult = {}
    for i, m in enumerate(nuevo):
        for b in HUESOS:
            p = BR[b].parent.name
            base = (m[p] @ rest(p).inverted() @ rest(b)).inverted() @ m[b]
            q = base.to_quaternion()
            if b in ult and q.dot(ult[b]) < 0: q.negate()
            ult[b] = q.copy()
            PB[b].rotation_mode = 'QUATERNION'; PB[b].rotation_quaternion = q; PB[b].location = (0, 0, 0)
            PB[b].keyframe_insert('rotation_quaternion', frame=ini + i); PB[b].keyframe_insert('location', frame=ini + i)
    return round(peor_mano, 2), round(peor_giro, 1)

def soltar_ik(A):
    """Los brazos quedan horneados: el IK se apaga, no se borra."""
    for b in ('hand_r', 'hand_l'):
        for c in A.pose.bones[b].constraints: c.mute = True

def corregir_todo(A, clips):
    """clips: {nombre: (inicio, fin, ciclo)}. Lee todos con el IK y despues lo apaga."""
    malla = [(o, m) for o in bpy.context.scene.objects if o.type == 'MESH' for m in o.modifiers]
    for _, m in malla: m.show_viewport = False
    for n, (i, f, c) in clips.items():
        print('BRAZOS', n, 'mano_cm %s codo_grados_cuadro %s' % corregir(A, i, f, c))
    soltar_ik(A)
    for _, m in malla: m.show_viewport = True

if __name__ == '__main__':
    import sys
    from pathlib import Path
    args = sys.argv[sys.argv.index('--') + 1:]
    blend = args[args.index('--blend') + 1] if '--blend' in args else None
    pos = [a for a in args if a not in ('--blend', blend)]
    salida = Path(pos[1]).resolve(); salida.mkdir(parents=True, exist_ok=True); pedidos = pos[2:]
    bpy.ops.wm.open_mainfile(filepath=str(Path(pos[0]).resolve()))
    scn = bpy.context.scene; A = next(o for o in scn.objects if o.type == 'ARMATURE')
    marcas = sorted((m.frame, m.name) for m in scn.timeline_markers)
    CICLOS = {'Idle', 'Caminar', 'Correr', 'SprintNinja', 'EnArmas', 'Guardia', 'CirculoCarga', 'SaltoBucle', 'Caer', 'SprintKatana', 'EnGuardia', 'GuardiaAlta', 'CarreraKatana'}
    import json
    largos = json.loads((Path(__file__).resolve().parent / 'Largos.json').read_text())
    clips = {n: (f, f + largos[n], n.split('_')[-1] in CICLOS) for f, n in marcas if n in largos and (not pedidos or n in pedidos)}
    corregir_todo(A, clips)
    bpy.ops.object.select_all(action='DESELECT'); A.select_set(True); bpy.context.view_layer.objects.active = A
    for n, (i, f, c) in clips.items():
        scn.frame_start, scn.frame_end = i, f
        bpy.ops.export_scene.fbx(filepath=str(salida / (n + '.fbx')), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False,
                                 bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
                                 bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
    if blend: bpy.ops.wm.save_as_mainfile(filepath=str(salida / blend), compress=True)
    print('BRAZOS_OK', len(clips))
