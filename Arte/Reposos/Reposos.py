"""Reposos con peso y respiracion, y saludo con todo el cuerpo.

blender -b --python-exit-code 1 -P Arte/Reposos/Reposos.py [-- carpeta_salida]

Sin carpeta, cada FBX va a su sitio (tabla CLIPS) y Reposos.blend queda junto a este script.

Toma los clips ya hechos (Arte/Ritmo y Arte/Katana) y les suma movimiento de cadera, columna, cuello y hombros.
Los pies no se mueven del piso y las manos acompanan al pecho, asi que el agarre de la katana se conserva.
"""
import bpy, math, sys
from pathlib import Path
from mathutils import Matrix, Vector, Quaternion

ARTE = Path(__file__).resolve().parent.parent
FRENTE, X, Z = Vector((0, -1, 0)), Vector((1, 0, 0)), Vector((0, 0, 1))
COLUMNA = ['spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05']
sin, cos, TAU = math.sin, math.cos, math.tau

def s01(x): x = max(0., min(1., x)); return x * x * (3 - 2 * x)
def pulso(t, a, b, e): return s01((t - a) / e) * (1 - s01((t - b + e) / e))
def rot(eje, grados): return Matrix.Rotation(math.radians(grados), 4, eje)

# Cada perfil recibe t (0 a 1) y devuelve centimetros (der, frente, alto) y grados.
# cadera/columna = (ladeo hacia la derecha, giro, inclinacion al frente); mira = (giro, inclinacion, ladeo) de cuello y cabeza.
def reposo_filo(t):
    w = t * TAU; r = (1 - cos(2 * w)) / 2; s = sin(w)
    return dict(mueve=(3.2 * s, .5 * sin(2 * w), -.9 * s * s), cadera=(-3. * s, 3. * s, 0), columna=(4. * s, -4.5 * s, -1.6 * r),
                mira=(15 * pulso(t, .10, .42, .10) - 12 * pulso(t, .56, .92, .10), 1.5 * r + 3 * pulso(t, .56, .92, .12), -2.5 * s), hombros=2.2 * r)
def guardia_filo(t):
    w = t * TAU; r = (1 - cos(2 * w)) / 2; s = sin(w)
    return dict(mueve=(1.5 * sin(2 * w), 2.2 * s, -1.3 * r), cadera=(-1.2 * sin(2 * w), 1.5 * s, 0), columna=(1.4 * sin(2 * w), -2.4 * s, -1.8 * r),
                mira=(2.0 * s, 1.6 * r, 0), hombros=2. * r)
def reposo_archer(t):
    # Carga el peso en una pierna, cambia a la otra y vigila a los dos lados.
    w = t * TAU; r = (1 - cos(2 * w)) / 2; s = cos(w); s = s * (1.5 - .5 * s * s)
    return dict(mueve=(3.6 * s, .6 * sin(w), -1.2 * s * s), cadera=(-4. * s, 5. * s, 0), columna=(5.5 * s, -7. * s, -1.6 * r - 2.),
                mira=(26 * pulso(t, .06, .40, .09) - 24 * pulso(t, .54, .90, .09), 1.2 * r - 2., -3. * s), hombros=2.2 * r)
def saludo(t):
    f = t * 136; e = s01(f / 18) * (1 - s01((f - 108) / 28)); a = TAU * (f - 14) / 28; v = e * sin(a)
    return dict(mueve=(3. * e + .8 * v, .6 * e, -1.0 * e - .5 * e * (1 - cos(2 * a)) / 2), cadera=(-3.5 * e - .8 * v, 4. * e, 0),
                columna=(6. * e + 2.2 * v, -5. * e, -3. * e), mira=(3. * e, -3. * e, 5. * e + 2. * v), hombros=0.)

# nombre: (blend, cuadro inicial, largo de la base, vueltas de la base, largo nuevo, ciclo, retraso de manos, perfil, carpeta del FBX)
CLIPS = {
    'Filo_Idle': ('Ritmo/Filo/Filo.blend', 1400, 120, 2, 360, True, 5, reposo_filo, 'Ritmo/Filo'),
    'Filo_EnGuardia': ('Katana/Katana.blend', 3400, 120, 2, 360, True, 3, guardia_filo, 'Katana'),
    'Siro_Reposo': ('Ritmo/Filo/Filo.blend', 1400, 120, 2, 420, True, 5, reposo_archer, 'Ritmo/Archer'),
    'Gesto_Saludo': ('Ritmo/Gestos/Gestos.blend', 0, 136, 1, 136, False, 0, saludo, 'Ritmo/Gestos'),
}

def leer(ruta, ini, base, vueltas, n):
    bpy.ops.wm.open_mainfile(filepath=str(ARTE / ruta))
    scn = bpy.context.scene; A = next(o for o in scn.objects if o.type == 'ARMATURE')
    for o in scn.objects:
        for m in o.modifiers: m.show_viewport = False
    out = []
    for i in range(n + 1):
        f = ini + (i * vueltas * base / n) % base if i < n else ini + (base if vueltas == 1 else 0)
        scn.frame_set(int(f), subframe=f - int(f))
        out.append({b.name: b.matrix.copy() for b in A.pose.bones})
    return out, {b.name: b.matrix_local.copy() for b in A.data.bones}, {b.name: b.parent.name if b.parent else None for b in A.data.bones}

def brazo_libre(m, R0):
    """Archer no lleva katana: el brazo derecho cuelga como el izquierdo, en espejo."""
    S = Matrix.Diagonal((-1, 1, 1))
    for b in [b for b in m if b.endswith('_r') and (b[:-2] + '_l') in m and b.startswith(('clavicle', 'upperarm', 'lowerarm', 'hand', 'index', 'middle', 'ring', 'pinky', 'thumb_'))]:
        l = b[:-2] + '_l'
        # El espejo se mide respecto al pecho para no copiar su giro al reves.
        T = m['spine_05'] @ R0['spine_05'].inverted(); L = T.inverted() @ m[l]
        D = L.to_3x3().normalized() @ R0[l].to_3x3().inverted()
        p = L.translation - R0[l].translation; p.x *= -1
        m[b] = T @ (Matrix.Translation(R0[b].translation + p) @ (S @ D @ S @ R0[b].to_3x3()).to_4x4())

def orto(v, eje): return (v - eje * v.dot(eje)).normalized()
def base(u, b): return Matrix((u, b, u.cross(b))).transposed()
def dos_huesos(viejo, nuevo, a, b, c, S, meta, giro, dob=None):
    """Resuelve a-b-c desde S hasta meta conservando el lado hacia donde dobla."""
    S0, E0, H0 = (viejo[x].translation for x in (a, b, c))
    L1, L2 = (E0 - S0).length, (H0 - E0).length; eje0 = (H0 - S0).normalized(); d0 = orto(E0 - S0, eje0)
    v = meta - S; dist = min(v.length, (L1 + L2) * .999); eje = v.normalized()
    d = orto(giro @ d0, eje); k = (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist)
    E = S + eje * k + d * math.sqrt(max(L1 * L1 - k * k, 0)); H = S + eje * dist
    for hueso, u0, u, p in ((a, (E0 - S0).normalized(), (E - S).normalized(), S), (b, (H0 - E0).normalized(), (H - E).normalized(), E)):
        G = base(u, orto(d, u)) @ base(u0, orto(d0, u0)).transposed()
        nuevo[hueso] = Matrix.Translation(p) @ (G @ viejo[hueso].to_3x3()).to_4x4()
    return H, (meta - H).length

def animar(muestras, padre, ciclo, retraso, perfil):
    n = len(muestras) - 1; perf = [perfil(i / n) for i in range(n + 1)]; cuerpo = []; falta = 0.
    def gira(M, R): p = M.translation; return Matrix.Translation(p) @ R @ Matrix.Translation(-p) @ M
    for m, p in zip(muestras, perf):
        N = {}; d, f, u = p['mueve']; lad, gir, inc = p['cadera']
        N['pelvis'] = Matrix.Translation(Vector((-d, -f, u))) @ gira(m['pelvis'], rot(Z, gir) @ rot(FRENTE, lad) @ rot(X, inc))
        ant = 'pelvis'
        for b in COLUMNA + ['neck_01', 'neck_02', 'head']:
            M = N[ant] @ m[ant].inverted() @ m[b]
            if b in COLUMNA: a, g, i = (x / 5 for x in p['columna'])
            else: g, i, a = (x * {'neck_01': .28, 'neck_02': .30, 'head': .42}[b] for x in p['mira'])
            N[b] = gira(M, rot(Z, g) @ rot(FRENTE, a) @ rot(X, i)); ant = b
        cuerpo.append(N)
    sigue = [N['spine_05'] @ m['spine_05'].inverted() for N, m in zip(cuerpo, muestras)]
    for i, (m, N, p) in enumerate(zip(muestras, cuerpo, perf)):
        j = (i - retraso) % n if ciclo else max(i - retraso, 0)
        for l, s in (('r', 1), ('l', -1)):
            q = N['pelvis'] @ m['pelvis'].inverted()
            H, e = dos_huesos(m, N, 'thigh_' + l, 'calf_' + l, 'foot_' + l, q @ m['thigh_' + l].translation, m['foot_' + l].translation, Quaternion().to_matrix())
            falta = max(falta, e); N['foot_' + l] = Matrix.Translation(H) @ m['foot_' + l].to_quaternion().to_matrix().to_4x4()
            C, U, F, M = (b + l for b in ('clavicle_', 'upperarm_', 'lowerarm_', 'hand_'))
            N[C] = gira(N['spine_05'] @ m['spine_05'].inverted() @ m[C], rot(FRENTE, -s * p['hombros']))
            S = (N[C] @ m[C].inverted() @ m[U]).translation; mano = sigue[j] @ m[M]
            H, e = dos_huesos(m, N, U, F, M, S, mano.translation, sigue[j].to_3x3())
            falta = max(falta, e); N[M] = Matrix.Translation(H) @ mano.to_quaternion().to_matrix().to_4x4()
        for b in m:   # el resto cuelga de su padre como en el clip original
            if b not in N: N[b] = (N[padre[b]] @ m[padre[b]].inverted() @ m[b]) if padre[b] else m[b].copy()
    return cuerpo, falta

def escribir(A, nombre, N, R0, padre):
    act = bpy.data.actions.new(nombre); act.use_fake_user = True
    A.animation_data_create(); A.animation_data.action = act; ult = {}
    for i, m in enumerate(N):
        for pb in A.pose.bones:
            b, p = pb.name, padre[pb.name]
            B = ((m[p] @ R0[p].inverted() @ R0[b]) if p else R0[b]).inverted() @ m[b]
            q = B.to_quaternion()
            if b in ult and q.dot(ult[b]) < 0: q.negate()
            ult[b] = q.copy(); pb.rotation_mode = 'QUATERNION'; pb.rotation_quaternion = q; pb.location = B.translation
            pb.keyframe_insert('rotation_quaternion', frame=i); pb.keyframe_insert('location', frame=i)

if __name__ == '__main__':
    salida = Path(sys.argv[sys.argv.index('--') + 1]).resolve() if '--' in sys.argv else None
    if salida: salida.mkdir(parents=True, exist_ok=True)
    hechos = {}
    for nombre, (ruta, ini, largo, vueltas, n, ciclo, retraso, perfil, _) in CLIPS.items():
        m, R0, padre = leer(ruta, ini, largo, vueltas, n)
        if nombre == 'Siro_Reposo':
            for x in m: brazo_libre(x, R0)
        N, falta = animar(m, padre, ciclo, retraso, perfil); hechos[nombre] = (N, R0, padre)
        pies = max((a['ball_' + l].translation - b['ball_' + l].translation).length for a, b in zip(N, m) for l in 'rl')
        cierre = max((N[0][b].translation - N[-1][b].translation).length for b in N[0])
        assert pies < .3 and falta < .3 and cierre < .1, (nombre, pies, falta, cierre)
        print('REPOSO', nombre, 'pies_cm %.2f alcance_cm %.2f cierre_cm %.3f' % (pies, falta, cierre))
    bpy.ops.wm.open_mainfile(filepath=str(ARTE / 'Ritmo/Filo/Filo.blend'))
    scn = bpy.context.scene; A = next(o for o in scn.objects if o.type == 'ARMATURE')
    scn.timeline_markers.clear(); A.animation_data_clear(); scn.render.fps = 60
    for pb in A.pose.bones:
        for c in list(pb.constraints): pb.constraints.remove(c)
    for o in [o for o in scn.objects if o.type == 'EMPTY']: bpy.data.objects.remove(o)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    bpy.ops.object.select_all(action='DESELECT'); A.select_set(True); bpy.context.view_layer.objects.active = A
    for nombre, (N, R0, padre) in hechos.items():
        escribir(A, nombre, N, R0, padre); scn.frame_start, scn.frame_end = 0, len(N) - 1
        bpy.ops.export_scene.fbx(filepath=str((salida or ARTE / CLIPS[nombre][-1]) / (nombre + '.fbx')), use_selection=True, object_types={'ARMATURE'}, add_leaf_bones=False,
                                 bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
                                 bake_anim_force_startend_keying=True, bake_anim_step=1., bake_anim_simplify_factor=0., use_armature_deform_only=False)
    bpy.ops.wm.save_as_mainfile(filepath=str((salida or ARTE / 'Reposos') / 'Reposos.blend'), compress=True)
    print('REPOSOS_OK', len(hechos))
