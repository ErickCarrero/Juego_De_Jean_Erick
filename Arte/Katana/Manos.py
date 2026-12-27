"""Agarre de la katana: mano derecha e izquierda cierran de verdad el mango y los codos se eligen para no quebrar la muneca."""
import bpy, math, numpy as np
from mathutils import Matrix, Vector, Quaternion
V = Vector
# Katana en la pose de reposo (Arte/Ronin/ronin.py)
K0 = V((-45.95, -14.36, 105.97)); KE = V((-.3949, -.7145, -.5776)).normalized()
KU = V((.9187, -.3071, -.2482)); KU = (KU - KE * KU.dot(KE)).normalized(); KW = KE.cross(KU)
def marco(o, d, u):
    m = Matrix((d, u, d.cross(u))).transposed().to_4x4(); m.translation = o; return m
KVIEJA = marco(K0 + KE * 25., KE, KU)              # origen en la guarda
# Agarre en el espacio de hand_r: los dedos salen por -x, el indice por +z y la palma mira a -y.
INCL = 35.                                         # grados que la hoja se adelanta hacia los dedos
PALMA = V((-7.2, -3.9, -.3)); GUARDA = 7.0; SEPARA = 11.5
def agarre(incl=INCL, s=1.):
    a = math.radians(incl)
    d = V((-math.sin(a), 0, math.cos(a))); u = V((-math.cos(a), 0, -math.sin(a)))
    return marco(PALMA + d * GUARDA, d, u)
def rest(A, b): return A.data.bones[b].matrix_local
def cambio(A):
    """Lleva la malla de la katana, en reposo, al agarre nuevo."""
    r = rest(A, 'hand_r'); return r @ agarre() @ KVIEJA.inverted()
GUARDIA = Matrix(((-0.5614, 0.6511, -0.5108, -26.7547), (0.8234, 0.3779, -0.4234, -30.2622), (-0.0826, -0.6583, -0.7483, 8.6492), (0, 0, 0, 1)))  # hand_r vista desde spine_05 en la guardia
RO_GUARDIA = 312
def suave(x): x = max(0., min(1., x)); return x * x * (3 - 2 * x)
def orto(v, e):
    w = v - e * v.dot(e); return w.normalized() if w.length > 1e-6 else V((0, 0, 1))
def base(u, b): return Matrix((u, b, u.cross(b))).transposed()
ESPEJO = Matrix.Diagonal((-1, 1, 1)).to_3x3()
def flexion(R, dirf, s):
    """Angulos de la muneca: flexion, desvio lateral, en grados. s=1 derecha, -1 izquierda."""
    f = R.transposed() @ dirf * s                  # en la izquierda los ejes locales salen invertidos
    return math.degrees(math.atan2(f.y, -f.x)), math.degrees(math.asin(max(-1, min(1, f.z))))
def coste_muneca(fl, dv):
    c = (fl / 45.) ** 2 + (dv / 28.) ** 2
    return c + 6 * max(0, abs(fl) / 60. - 1) ** 2 * 10 + 60 * max(0, abs(dv) / 38. - 1) ** 2
def viterbi(U, X, ciclo, k):
    """U: lista de costes por cuadro, X: lista de estados (n,d) con angulos en grados. k: peso del cambio."""
    N = len(U); orden = list(range(N))
    if ciclo: orden = list(range(N - 1)) * 3
    ac = U[orden[0]].copy(); atras = []
    for a, b in zip(orden, orden[1:]):
        D = np.abs(X[a][:, None, :] - X[b][None, :, :]); D = np.minimum(D, 360 - D)
        T = ac[:, None] + k * (D ** 2).sum(-1)
        j = T.argmin(0); atras.append(j); ac = T[j, np.arange(len(j))] + U[b]
    cam = [int(ac.argmin())]
    for j in reversed(atras): cam.append(int(j[cam[-1]]))
    cam.reverse()
    if ciclo: cam = cam[N - 1:2 * (N - 1)]; cam.append(cam[0])
    return cam
def desenvolver(xs):
    ys = [xs[0]]
    for x in xs[1:]: ys.append(ys[-1] + (x - ys[-1] + 180) % 360 - 180)
    return ys
def filtra(xs, sg, ciclo):
    n = len(xs); r = math.ceil(sg * 3); w = [math.exp(-.5 * (k / sg) ** 2) for k in range(-r, r + 1)]; s = sum(w)
    vuelta = xs[-1] - xs[0]
    def en(i):
        if ciclo: q, m = divmod(i, n - 1); return xs[m] + q * vuelta
        if i < 0: return 2 * xs[0] - xs[min(-i, n - 1)]
        if i >= n: return 2 * xs[-1] - xs[max(2 * (n - 1) - i, 0)]
        return xs[i]
    return [sum(en(i + k - r) * p for k, p in enumerate(w)) / s for i in range(n)]
def holgura(H, ro, ca, cb):
    """Gira espada y mano juntas alrededor de la palma: ro sobre la hoja, ca y cb inclinan la hoja (grados)."""
    W = H @ agarre(); d, u, n = (V((W[0][k], W[1][k], W[2][k])) for k in range(3))
    c = H @ PALMA
    q = Quaternion(d, math.radians(ro)) @ Quaternion(n, math.radians(ca)) @ Quaternion(u, math.radians(cb))
    return Matrix.Translation(c) @ q.to_matrix().to_4x4() @ Matrix.Translation(-c) @ H
def en_mango(A, H, roll, incl):
    """hand_l sobre el mango de la espada que lleva hand_r = H."""
    W = H @ agarre()                               # guarda, x = hoja
    g = agarre(incl)                               # agarre reflejado
    d = V((g[0][0], g[1][0], g[2][0])); u = V((g[0][1], g[1][1], g[2][1])); p = PALMA
    # mano izquierda: mismos ejes locales cambiados de signo, asi que la palma mira a +y y el indice a -z
    gl = marco(-p, -d, -u)                         # centro de la palma en el mango
    q = marco(V((-(GUARDA + SEPARA), 0, 0)), V((1, 0, 0)), V((0, math.cos(roll), math.sin(roll))))
    return W @ q @ gl.inverted()
def resolver(A, ini, fin, ciclo, una=False, sin_izq=False, libres=False, fijos=None, informe=None):
    paso = 12 if fin - ini > 100 else 2
    scn = bpy.context.scene; PB = A.pose.bones; N = fin - ini + 1
    O = []
    for f in range(ini, fin + 1):
        scn.frame_set(f); O.append({b: PB[b].matrix.copy() for b in ('spine_05', 'spine_02', 'pelvis', 'clavicle_r', 'clavicle_l', 'upperarm_r', 'upperarm_l', 'lowerarm_r', 'lowerarm_l', 'hand_r', 'hand_l')})
    H = []
    L0 = O and None
    G = KVIEJA; r = rest(A, 'hand_r')
    aj = (r.inverted() @ G) @ agarre().inverted()
    sal = [dict() for _ in O]; res = {}
    for o in O: H.append(o['hand_r'] @ aj if not libres else o['hand_r'].copy())
    LREL = Matrix(((-.971, .15, .184, 9.051), (.15, -.211, .966, -.542), (.184, .966, .183, -1.64), (0, 0, 0, 1)))
    pesos = []
    for o, h in zip(O, H):
        rel = o['hand_r'].inverted() @ o['hand_l']
        w = 1 - suave(((rel.translation - LREL.translation).length - 1.) / 10.)
        W = h @ agarre(); p = W.inverted() @ (o['hand_l'] @ -PALMA)
        ax = max(-17.5, min(-8., p.x)); w2 = 1 - suave(((p - V((ax, 0, 0))).length - 5) / 8.)
        pesos.append(0. if (sin_izq or libres) else max(w, w2))
    res['dos'] = pesos
    res['guardia'] = guard = []
    for o in O:
        rel = o['spine_05'].inverted() @ o['hand_r']; dq = rel.to_quaternion().rotation_difference(GUARDIA.to_quaternion()).angle; dq = min(dq, math.tau - dq)
        guard.append((rel.translation - GUARDIA.translation).length < 2. and math.degrees(dq) < 5)
    for l, s in (('r', 1), ('l', -1)):
        S0, E0, H0 = (rest(A, b + l).translation for b in ('upperarm_', 'lowerarm_', 'hand_'))
        L1, L2 = (E0 - S0).length, (H0 - E0).length
        bis = orto(E0 - (S0 + H0) / 2, (H0 - S0).normalized()); u1, u2 = (E0 - S0).normalized(), (H0 - E0).normalized()
        B1, B2 = base(u1, orto(bis, u1)), base(u2, orto(bis, u2))
        Rrep = rest(A, 'hand_' + l).to_3x3(); Lrep = rest(A, 'lowerarm_' + l).to_3x3()
        TH = np.arange(0, 360, 12.) if l == 'r' else np.arange(0, 360, 6.)
        idx = sorted(set(list(range(0, N, paso)) + [N - 1]))
        U, X, D = [], [], []; previo = None; marcos = []
        for i in idx:
            o = O[i]; Q = (o['spine_05'] @ rest(A, 'spine_05').inverted()).to_quaternion()
            Sh = o['upperarm_' + l].translation
            w = pesos[i]
            fila = []
            if l == 'r':
                cand = [(0., 0., H[i])] if libres else [(ro, (ca, cb), holgura(H[i], ro, ca, cb)) for ro in range(-100, 101, 25) for ca in (-30, -15, 0, 15, 30) for cb in (-30, -15, 0, 15, 30) if abs(ca) + abs(cb) < 45]
            elif w < .02: cand = [(0., 0., o['hand_l'])]
            else:
                cand = []
                for ro in range(0, 360, 12):
                    for inc in (22, 35, 48):
                        m = en_mango(A, H[i], math.radians(ro), inc)
                        if w < .98:
                            q = o['hand_l'].to_quaternion().slerp(m.to_quaternion(), w).to_matrix().to_4x4()
                            q.translation = o['hand_l'].translation.lerp(m.translation, w); m = q
                        cand.append((ro, inc, m))
            pecho = o['spine_05'].translation; vient = o['spine_02'].translation
            for ro, inc, m in cand:
                v = m.translation - Sh; largo = v.length; eje = v / largo
                dist = min(max(largo, abs(L1 - L2) + 2), (L1 + L2) * .985)
                a = (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist); h = math.sqrt(max(0, L1 * L1 - a * a))
                nat = orto(Q @ V((-s * .55, .35, -1.)), eje); otro = eje.cross(nat)
                R = m.to_3x3(); fuera = max(0, largo - dist)
                for th in TH:
                    t = math.radians(th); dob = nat * math.cos(t) + otro * math.sin(t)
                    E = Sh + eje * a + dob * h; Hn = Sh + eje * dist; fd = (Hn - E).normalized()
                    fl, dv = flexion(R, fd, s)
                    # torsion respecto a la bisagra
                    F = base(fd, orto(dob, fd)) @ B2.transposed() @ Lrep
                    qr = (F.transposed() @ R).to_quaternion(); qb = (Lrep.transposed() @ Rrep).to_quaternion()
                    dq = qr @ qb.inverted(); axl = F.transposed() @ fd
                    tw = math.degrees(2 * math.atan2(V((dq.x, dq.y, dq.z)).dot(axl), dq.w)); tw = (tw + 180) % 360 - 180
                    atn = abs((th + 180) % 360 - 180)
                    libre = libres or (l == 'l' and w < .02)
                    k = 1. if not libre else (.25 if l=='l' or libres else 1.)
                    c = k * coste_muneca(fl, dv) + k * ((tw / 80.) ** 2 + 20 * max(0, abs(tw) / 110. - 1) ** 2) + (atn / 60.) ** 2 * (1. if not libre else 3.) + 8 * max(0, atn / 100. - 1) + .05 * fuera ** 2
                    if l == 'r' and not libres: c += (ro / 32.) ** 2 + (inc[0] / 11.) ** 2 + (inc[1] / 11.) ** 2
                    if guard[i] and w > .9:
                        g = lambda x, y: abs((x - y + 180) % 360 - 180)
                        c += (g(th, 0) / 6.) ** 2 + ((g(ro, 0) / 6.) ** 2 + (inc[0] / 5.) ** 2 + (inc[1] / 5.) ** 2 if l == 'r' else ((g(ro, RO_GUARDIA) / 6.) ** 2 if RO_GUARDIA is not None else 0) + ((inc - 35) / 5.) ** 2)
                    # codo y antebrazo fuera del torso
                    for p, rad in ((E, 19.), ((E + Hn) / 2, 17.), (E.lerp(Hn, .8), 16.)):
                        ab = pecho - vient; q = max(-.4, min(1., (p - vient).dot(ab) / ab.length_squared)); dd = (p - vient - ab * q).length
                        c += .06 * max(0, rad - dd) ** 2
                    if l == 'l':
                        Er, Hr = res['r_pts'][i]
                        dmin = min((E.lerp(Hn, x) - Er.lerp(Hr, y)).length for x in (.3, .6, .85) for y in (.2, .5, .75, .92))
                        c += .10 * max(0, 9.5 - dmin) ** 2
                    fila.append((c, th, ro, inc, tw, fl, dv))
            fila.sort(key=lambda x: x[0]); fila = fila[:420]
            U.append(np.array([x[0] for x in fila])); X.append(np.array([[x[1], x[2]] + ([x[3] * .5, 0] if l == 'l' or libres else [x[3][0], x[3][1]]) for x in fila])); D.append(fila)
        cam = viterbi(U, X, ciclo, .0022 / paso * 1.4)
        el = [D[i][c] for i, c in enumerate(cam)]
        def llena(v): return filtra([float(x) for x in np.interp(range(N), idx, v)], 2.2 if paso == 2 else 8., ciclo)
        th = llena(desenvolver([e[1] for e in el])); ro = llena(desenvolver([e[2] for e in el]))
        if l == 'l' or libres: inc = llena([e[3] for e in el])
        else:
            ca, cb = llena([e[3][0] for e in el]), llena([e[3][1] for e in el])
            for i in range(N): H[i] = holgura(H[i], ro[i], ca[i], cb[i])
        if l == 'r' and not libres:
            # Ultimo recurso en los pasos muy rapidos: la espada acompana a la muneca en vez de quebrarla.
            for vuelta_ in range(3):
                cor = []
                for i, o in enumerate(O):
                    Q = (o['spine_05'] @ rest(A, 'spine_05').inverted()).to_quaternion(); Sh = o['upperarm_r'].translation
                    v = H[i].translation - Sh; eje = v.normalized(); dist = min(max(v.length, abs(L1 - L2) + 2), (L1 + L2) * .985)
                    a = (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist); h = math.sqrt(max(0, L1 * L1 - a * a)); nat = orto(Q @ V((-s * .55, .35, -1.)), eje); t = math.radians(th[i])
                    fd = (eje * (dist - a) - (nat * math.cos(t) + eje.cross(nat) * math.sin(t)) * h).normalized()
                    f = H[i].to_3x3() @ V((-1, 0, 0)); ang = f.angle(fd); lim = math.radians(50)
                    q = f.rotation_difference(fd); cor.append(q.axis * max(0, ang - lim) if ang > lim else V((0, 0, 0)))
                sg = 1.5; ks = range(-4, 5)
                for i in range(N):
                    med = V((0, 0, 0)); sw = 0
                    for k in ks:
                        j = (i + k) % (N - 1) if ciclo else max(0, min(N - 1, i + k)); p = math.exp(-.5 * (k / sg) ** 2); med += cor[j] * p; sw += p
                    e = med / sw * 1.5
                    if e.length > 1e-4: p = H[i].translation.copy(); H[i] = Matrix.Translation(p) @ Quaternion(e.normalized(), e.length).to_matrix().to_4x4() @ Matrix.Translation(-p) @ H[i]
        pts = []; tors = []; maxf = [0, 0, 0]
        for i, o in enumerate(O):
            Q = (o['spine_05'] @ rest(A, 'spine_05').inverted()).to_quaternion(); Sh = o['upperarm_' + l].translation; w = pesos[i]
            if l == 'r': m = H[i]
            else:
                m = o['hand_l'].copy()
                if w >= .02:
                    g = en_mango(A, H[i], math.radians(ro[i]), inc[i])
                    q = m.to_quaternion().slerp(g.to_quaternion(), w).to_matrix().to_4x4(); q.translation = m.translation.lerp(g.translation, w); m = q
            v = m.translation - Sh; largo = v.length; eje = v / largo; dist = min(max(largo, abs(L1 - L2) + 2), (L1 + L2) * .985)
            a = (L1 * L1 - L2 * L2 + dist * dist) / (2 * dist); h = math.sqrt(max(0, L1 * L1 - a * a))
            nat = orto(Q @ V((-s * .55, .35, -1.)), eje); t = math.radians(th[i]); dob = nat * math.cos(t) + eje.cross(nat) * math.sin(t)
            E = Sh + eje * a + dob * h; Hn = Sh + eje * dist; v1, v2 = (E - Sh).normalized(), (Hn - E).normalized()
            R = m.to_3x3()
            if libres or (l == 'l' and w < .98):  # mano suelta: la muneca no pasa de 32 grados
                kk = 1. if libres else 1 - w
                f = R @ V((-s, 0, 0)); ang = f.angle(v2, 0.)
                lim = math.radians(32)
                if ang > lim: R = (Quaternion().slerp(f.rotation_difference(v2), (1 - lim / ang) * kk)).to_matrix() @ R
            Rl = base(v2, orto(dob, v2)) @ B2.transposed() @ Lrep
            dq = (Rl.transposed() @ R).to_quaternion() @ (Lrep.transposed() @ Rrep).to_quaternion().inverted(); axl = Rl.transposed() @ v2
            tors.append((math.degrees(2 * math.atan2(V((dq.x, dq.y, dq.z)).dot(axl), dq.w)) + 180) % 360 - 180)
            sal[i]['upperarm_' + l] = Matrix.Translation(Sh) @ (base(v1, orto(dob, v1)) @ B1.transposed() @ rest(A, 'upperarm_' + l).to_3x3()).to_4x4()
            sal[i]['lowerarm_' + l] = (E, Rl, v2); m2 = R.to_4x4(); m2.translation = Hn; sal[i]['hand_' + l] = m2; pts.append((E, Hn))
            fl, dv = flexion(R, v2, s); res.setdefault('tabla_' + l, []).append((i, round(fl), round(dv), round(th[i]), round(ro[i]), round(ca[i]) if l == 'r' and not libres else 0, round(cb[i]) if l == 'r' and not libres else 0)); maxf = [max(maxf[0], abs(fl)), max(maxf[1], abs(dv)), max(maxf[2], (largo - dist))]
        tors = desenvolver(tors); vv = 360 * round(sum(tors) / len(tors) / 360); tors = [x - vv for x in tors]
        for i in range(N):
            E, Rl, v2 = sal[i]['lowerarm_' + l]
            m = (Matrix.Rotation(math.radians(tors[i] * .62), 3, v2) @ Rl).to_4x4(); m.translation = E; sal[i]['lowerarm_' + l] = m
        if l == 'r':                               # si el brazo no llega, la espada va con la mano y la izquierda la sigue
            for i, (E, Hn) in enumerate(pts): H[i] = H[i].copy(); H[i].translation = Hn
        res[l + '_pts'] = pts; res[l + '_th'] = (round(th[0]) % 360, round(ro[0]) % 360); res[l] = dict(flex=round(maxf[0]), desv=round(maxf[1]), corto=round(maxf[2], 1), tors=(round(min(tors)), round(max(tors))), codo=(round(min(th)), round(max(th))), dcodo=round(max(abs(a - b) for a, b in zip(th, th[1:]))))
    return O, sal, res
RADIO = 2.45                                      # eje del mango a centro del dedo
_DEDOS = {}
def cerrar(A):
    """Cierra cada falange de la derecha hasta tocar el mango. La izquierda usa los mismos giros."""
    if _DEDOS: return _DEDOS
    BR = A.data.bones; r = rest(A, 'hand_r'); W = r @ agarre(); o = W.translation; d = V((W[0][0], W[1][0], W[2][0]))
    lejos = lambda p: ((p - o) - d * (p - o).dot(d)).length
    eje = (BR['index_01_r'].head_local - BR['pinky_01_r'].head_local).normalized()
    for dedo in ('index', 'middle', 'ring', 'pinky', 'thumb'):
        ns = ['%s_0%d_r' % (dedo, k) for k in (1, 2, 3)]; P = [BR[n].head_local.copy() for n in ns]; P.append(P[2] + (P[2] - P[1]) * .85)
        acum = Quaternion()
        for k, tope in enumerate((78, 100, 70) if dedo != 'thumb' else (45, 50, 50)):
            if dedo == 'thumb':
                # el pulgar cruza por delante, hacia el lado de los dedos y la guarda
                base_ = o - d * (3.2 if k else 4.2); obj = base_ + (r.to_3x3() @ V((-.35, -1, 0))).normalized() * RADIO
                e = (P[3] - P[k]).cross(obj - P[k]); e = e.normalized() if e.length > 1e-4 else eje
                tope = min(tope, math.degrees((P[3] - P[k]).angle(obj - P[k])))
            else: e = eje
            mejor = 0
            for g in range(1, int(tope) + 1):
                q = Quaternion(e, math.radians(g)); q1 = P[k] + q @ (P[k + 1] - P[k])
                if min(lejos(P[k].lerp(q1, x)) for x in (.55, .8, 1.)) < RADIO: break
                mejor = g
            q = Quaternion(e, math.radians(mejor))
            for j in range(k + 1, 4): P[j] = P[k] + q @ (P[j] - P[k])
            # giro local: deshacer lo que ya giro el padre
            glob = q @ acum; m = BR[ns[k]].matrix_local.to_quaternion()
            _DEDOS[(dedo, k + 1)] = m.inverted() @ (acum.inverted() @ glob) @ m
            acum = glob
        print('DEDO', dedo, [round(lejos(p), 1) for p in P], flush=True)
    return _DEDOS
def dedos(A, f, l, w):
    for (d, k), q in cerrar(A).items():
        p = A.pose.bones['%s_0%d_%s' % (d, k, l)]
        p.rotation_mode = 'QUATERNION'; q0 = p.rotation_quaternion.copy()
        if q0.dot(q) < 0: q = -q
        p.rotation_quaternion = q0.slerp(q, w); p.keyframe_insert('rotation_quaternion', frame=f)
def escribir(A, ini, sal, pesos, libres=False):
    PB = A.pose.bones; ult = {}
    for b in ('hand_r', 'hand_l'):
        for c in PB[b].constraints: c.mute = True
    for i, m in enumerate(sal):
        bpy.context.scene.frame_set(ini + i)
        for l in 'rl':
            for b in ('upperarm_', 'lowerarm_', 'hand_'):
                b += l; p = A.data.bones[b].parent.name; pm = m.get(p, PB[p].matrix)
                loc = (pm @ rest(A, p).inverted() @ rest(A, b)).inverted() @ m[b]; q = loc.to_quaternion()
                if b in ult and q.dot(ult[b]) < 0: q.negate()
                ult[b] = q.copy(); PB[b].rotation_mode = 'QUATERNION'; PB[b].rotation_quaternion = q; PB[b].location = (0, 0, 0)
                PB[b].keyframe_insert('rotation_quaternion', frame=ini + i); PB[b].keyframe_insert('location', frame=ini + i)
            if not libres: dedos(A, ini + i, l, 1. if l == 'r' else pesos[i])
def repartir(val, sigma, tope=14., vueltas=5):
    """Reparte en mas cuadros los giros que superan `tope` grados por cuadro. Los extremos no cambian."""
    N = len(val)
    for k in val[0]:
        q = [v[k].copy() for v in val]
        for i in range(1, N):
            if q[i].dot(q[i - 1]) < 0: q[i].negate()
        for _ in range(vueltas):
            vel = [0.] + [math.degrees(2 * math.acos(min(1., abs(q[i].dot(q[i - 1]))))) for i in range(1, N)]
            if max(vel) <= tope: break
            w = [max([suave((vel[j] - tope * .6) / (tope * .4)) * math.exp(-.5 * ((i - j) / (sigma * 1.6)) ** 2) for j in range(N)]) for i in range(N)]
            nue = []
            for i in range(N):
                s = min(sigma, min(i, N - 1 - i) / 2.); a = [0.] * 4
                if s < .1 or w[i] < .01: nue.append(q[i]); continue
                for d in range(-math.ceil(s * 3), math.ceil(s * 3) + 1):
                    j = max(0, min(N - 1, i + d)); p = math.exp(-.5 * (d / s) ** 2); a = [x + p * y for x, y in zip(a, q[j])]
                nue.append(q[i].slerp(Quaternion(a).normalized(), w[i]))
            q = nue
        for v, x in zip(val, q): v[k] = x
    return val
def recolocar(A, antes, val):
    """Tras repartir los giros, la mano vuelve a su recorrido original y el codo conserva su plano suavizado."""
    rel = lambda p, b: rest(A, p).inverted() @ rest(A, b)
    for l in 'rl':
        cu, ul, lh = rel('clavicle_' + l, 'upperarm_' + l), rel('upperarm_' + l, 'lowerarm_' + l), rel('lowerarm_' + l, 'hand_' + l)
        def fk(v):
            u = cu @ v['upperarm_' + l].to_matrix().to_4x4(); a = u @ ul @ v['lowerarm_' + l].to_matrix().to_4x4()
            return u, a, a @ lh @ v[l].to_matrix().to_4x4()
        for v0, v in zip(antes, val):
            meta = fk(v0)[2].translation; u, a, h = fk(v)
            if (h.translation - meta).length < .05: continue
            S, E, H = u.translation, a.translation, h.translation; L1, L2 = (E - S).length, (H - E).length
            eje = meta - S; D = min(eje.length, (L1 + L2) * .999); eje.normalize(); x = (L1 * L1 - L2 * L2 + D * D) / (2 * D)
            giro = (H - S).normalized().rotation_difference(eje); dob = orto(giro @ (E - S), eje)
            E2 = S + eje * x + dob * math.sqrt(max(0, L1 * L1 - x * x)); H2 = S + eje * D
            ru = ((giro @ (E - S)).rotation_difference(E2 - S) @ giro).to_matrix() @ u.to_3x3(); u2 = ru.to_4x4(); u2.translation = S
            ra = ((giro @ (H - E)).rotation_difference(H2 - E2) @ giro).to_matrix() @ a.to_3x3(); a2 = ra.to_4x4(); a2.translation = E2
            h2 = h.copy(); h2.translation = H2
            v['upperarm_' + l] = (cu.inverted() @ u2).to_quaternion(); v['lowerarm_' + l] = ((u2 @ ul).inverted() @ a2).to_quaternion(); v[l] = ((a2 @ lh).inverted() @ h2).to_quaternion()
    return val
def abrir(A, ini, fin, l, w=.8):
    """Mano abierta para saludar o extender los brazos. Entra y sale con el gesto."""
    for f in range(ini, fin + 1):
        bpy.context.scene.frame_set(f); u = w * suave((f - ini) / 14.) * suave((fin - f) / 14.)
        for d in ('index', 'middle', 'ring', 'pinky', 'thumb'):
            for k in (1, 2, 3):
                p = A.pose.bones['%s_0%d_%s' % (d, k, l)]; p.rotation_mode = 'QUATERNION'; p.rotation_quaternion = p.rotation_quaternion.slerp(Quaternion(), u); p.keyframe_insert('rotation_quaternion', frame=f)
def soltar(A, ini, fin, tope=32, sigma=0., fijar=True):
    """Manos sin arma: la muneca no se dobla mas de 32 grados. Brazos y codos no cambian."""
    PB = A.pose.bones; scn = bpy.context.scene; lim = math.radians(tope); peor = 0; val = []
    for f in range(ini, fin + 1):
        scn.frame_set(f); fila = {}
        for l, s in (('r', 1), ('l', -1)):
            h = PB['hand_' + l].matrix.copy(); fa = PB['lowerarm_' + l].matrix.copy()
            v = (h.translation - fa.translation).normalized(); R = h.to_3x3(); d = R @ V((-s, 0, 0)); ang = d.angle(v, 0.); peor = max(peor, ang)
            if ang > lim: R = Quaternion().slerp(d.rotation_difference(v), 1 - lim / ang).to_matrix() @ R
            m = R.to_4x4(); m.translation = h.translation
            fila[l] = ((fa @ rest(A, 'lowerarm_' + l).inverted() @ rest(A, 'hand_' + l)).inverted() @ m).to_quaternion()
            for b in ('upperarm_', 'lowerarm_'):
                p = A.data.bones[b + l].parent.name
                fila[b + l] = ((PB[p].matrix @ rest(A, p).inverted() @ rest(A, b + l)).inverted() @ PB[b + l].matrix).to_quaternion()
        val.append(fila)
    if sigma:
        antes = [{k: q.copy() for k, q in v.items()} for v in val]; val = repartir(val, sigma)
        if fijar: val = recolocar(A, antes, val)
    ult = {}
    for l in 'rl':
        for c in PB['hand_' + l].constraints: c.mute = True
    for i, fila in enumerate(val):
        for k, q in fila.items():
            b = 'hand_' + k if k in 'rl' else k
            if b in ult and q.dot(ult[b]) < 0: q.negate()
            ult[b] = q; PB[b].rotation_mode = 'QUATERNION'; PB[b].rotation_quaternion = q; PB[b].location = (0, 0, 0)
            PB[b].keyframe_insert('rotation_quaternion', frame=ini + i); PB[b].keyframe_insert('location', frame=ini + i)
    return round(math.degrees(peor))
