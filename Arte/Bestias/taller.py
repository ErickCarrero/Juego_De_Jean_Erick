"""Taller de escultura para las bestias de Veta-9 (Blender 5.3).

Esculpe con campos de distancia (músculo sobre hueso, uniones suaves), pinta con materiales procedurales,
hornea a una malla ligera y arma el esqueleto. Centímetros, Z arriba, la bestia mira hacia -Y.
"""
import bpy, bmesh, math, sys, json, time
import numpy as np, openvdb
from mathutils import Vector as V, Matrix as M, Quaternion as Q, Euler
from pathlib import Path

F = np.float32
rng = np.random.default_rng(9)
T0 = time.time()
def log(*a): print(f'[{time.time()-T0:6.1f}s]', *a, flush=True)

def curva(pts, n=8):
    """Catmull-Rom sobre puntos (cualquier dimensión)."""
    P = np.array(pts, float)
    if len(P) == 2: return np.linspace(P[0], P[1], n+1)
    E = np.vstack([2*P[0]-P[1], P, 2*P[-1]-P[-2]])
    out = []
    for i in range(1, len(E)-2):
        a, b, c, d = E[i-1:i+3]
        for t in np.linspace(0, 1, n, endpoint=False):
            out.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return np.array(out+[P[-1]])

class Talla:
    def __init__(s, x, y, z, vox=.8, masas=()):
        s.v = vox
        s.o = np.array([0, y[0], z[0]], float)
        s.n = (int(x/vox)+2, int((y[1]-y[0])/vox)+2, int((z[1]-z[0])/vox)+2)
        s.d = np.full(s.n, 9., F)
        s.m = {k: np.zeros(s.n, F) for k in masas}
    def _caja(s, lo, hi):
        a = np.maximum(0, np.floor((np.array(lo)-s.o)/s.v).astype(int))
        b = np.minimum(s.n, np.ceil((np.array(hi)-s.o)/s.v).astype(int)+1)
        if (b <= a).any(): return None
        sl = tuple(slice(i, j) for i, j in zip(a, b))
        ax = [(np.arange(i, j)*s.v+o).astype(F) for i, j, o in zip(a, b, s.o)]
        return sl, ax[0][:, None, None], ax[1][None, :, None], ax[2][None, None, :]
    def _une(s, sl, d, k, masa, resta=False, peso=1.):
        A = s.d[sl]
        if resta:
            h = np.clip(.5-.5*(A+d)/k, 0, 1); R = A*(1-h)-d*h+k*h*(1-h)
        else:
            h = np.clip(.5+.5*(A-d)/k, 0, 1); R = A*(1-h)+d*h-k*h*(1-h)
        s.d[sl] = R
        for n, G in s.m.items():
            g = G[sl]
            if n == masa: G[sl] = g+(peso-g)*h
            elif masa is not None: G[sl] = g*(1-h)
    def _dos(s, f, lado):
        for e in ((1, -1) if lado else (1,)): f(e)
    def tubo(s, pts, rad, k=4, masa=None, n=6, resta=False, peso=1., aplana=None):
        """Tubo de radio variable. aplana=(eje, factor): estrecha la sección en ese eje del mundo."""
        P = curva(pts, n) if n else np.array(pts, float)
        r = np.array(rad if hasattr(rad, '__len__') else [rad]*len(pts), float)
        R = np.interp(np.linspace(0, len(r)-1, len(P)), np.arange(len(r)), r)
        lado = np.abs(P[:, 0]).max() > .01
        def uno(e):
            W = P*[e, 1, 1]
            m = R.max()+k+3*s.v
            if aplana: m *= max(1., aplana[1])
            c = s._caja(W.min(0)-m, W.max(0)+m)
            if not c: return
            sl, X, Y, Z = c
            D = None
            for a, b, ra, rb in zip(W[:-1], W[1:], R[:-1], R[1:]):
                ab = b-a; L = float(ab@ab)+1e-9
                q = [X-a[0], Y-a[1], Z-a[2]]
                t = np.clip((q[0]*ab[0]+q[1]*ab[1]+q[2]*ab[2])/L, 0, 1)
                g = [q[i]-ab[i]*t for i in range(3)]
                if aplana: g[aplana[0]] = g[aplana[0]]/aplana[1]
                dd = np.sqrt(g[0]**2+g[1]**2+g[2]**2)-(ra+(rb-ra)*t)
                D = dd if D is None else np.minimum(D, dd)
            s._une(sl, D.astype(F), k, masa, resta, peso)
        s._dos(uno, lado)
    def elip(s, c, r, giro=(0, 0, 0), k=4, masa=None, resta=False, peso=1., lado=None):
        c = np.array(c, float); r = np.array(r, float)
        lado = abs(c[0]) > .01 if lado is None else lado
        def uno(e):
            C = c*[e, 1, 1]; Mt = np.array(Euler([math.radians(a) for a in (giro[0], giro[1]*e, giro[2]*e)]).to_matrix())
            m = np.abs(Mt)@r+k+3*s.v
            b = s._caja(C-m, C+m)
            if not b: return
            sl, X, Y, Z = b
            q = [X-C[0], Y-C[1], Z-C[2]]
            l = [(q[0]*Mt[0, i]+q[1]*Mt[1, i]+q[2]*Mt[2, i]) for i in range(3)]
            k0 = np.sqrt(sum((l[i]/r[i])**2 for i in range(3)))+1e-6
            k1 = np.sqrt(sum((l[i]/r[i]**2)**2 for i in range(3)))+1e-6
            s._une(sl, (k0*(k0-1)/k1).astype(F), k, masa, resta, peso)
        s._dos(uno, lado)
    def losa(s, c, r, giro=(0, 0, 0), k=.7, masa=None, quilla=.42, semilla=0):
        """Placa de armadura tallada: contorno de seis lados, caras en bisel y quilla central."""
        c = np.array(c, float); r = np.array(r, float); z = np.random.default_rng(int(abs(c[1]*7+c[2]*3))+semilla)
        an = np.radians(np.arange(6)*60+30+z.uniform(-9, 9, 6)); ap = z.uniform(.86, 1.04, 6)
        def uno(e):
            C = c*[e, 1, 1]; Mt = np.array(Euler([math.radians(a) for a in (giro[0], giro[1]*e, giro[2]*e)]).to_matrix())
            m = np.abs(Mt)@(r*1.25)+k+3*s.v; b = s._caja(C-m, C+m)
            if not b: return
            sl, X, Y, Z = b; q = [X-C[0], Y-C[1], Z-C[2]]
            l = [(q[0]*Mt[0, i]+q[1]*Mt[1, i]+q[2]*Mt[2, i]) for i in range(3)]
            u, v, w = l[0]*e/r[0], l[1]/r[1], l[2]/r[2]; esc = min(r[0], r[1])
            D = None
            for a, p in zip(an, ap):
                n = math.cos(a)*u+math.sin(a)*v
                for d in ((n-p*.93)*esc, (n*.62+w*.62-p*.74)*(esc+r[2])*.5): D = d if D is None else np.maximum(D, d)
            D = np.maximum(D, (np.abs(u)*quilla+np.abs(v+.15)*.16+w-.8)*r[2]*.9); D = np.maximum(D, (-w-.75)*r[2])
            s._une(sl, D.astype(F), k, masa)
        s._dos(uno, abs(c[0]) > .01)
    def muestra(s, G, P):
        """Interpolación trilineal en puntos del mundo (espejo en X)."""
        q = (np.column_stack([np.abs(P[:, 0]), P[:, 1], P[:, 2]])-s.o)/s.v
        q = np.clip(q, 0, np.array(s.n)-1.001); i = q.astype(int); f = q-i
        out = 0
        for a in (0, 1):
            for b in (0, 1):
                for c in (0, 1):
                    w = (f[:, 0] if a else 1-f[:, 0])*(f[:, 1] if b else 1-f[:, 1])*(f[:, 2] if c else 1-f[:, 2])
                    out = out+w*G[i[:, 0]+a, i[:, 1]+b, i[:, 2]+c]
        return out
    def malla(s, nombre, mat, detalle=None):
        full = np.concatenate([s.d[:0:-1], s.d], 0)
        g = openvdb.FloatGrid(9.); g.copyFromArray(np.clip(full, -4, 4).astype(F)*1.)
        P, T, C = g.convertToPolygons(isovalue=0., adaptivity=0.)
        P = np.array(P, float)*s.v; P[:, 0] -= (s.n[0]-1)*s.v; P[:, 1] += s.o[1]; P[:, 2] += s.o[2]
        me = bpy.data.meshes.new(nombre)
        caras = [tuple(int(j) for j in q) for q in C]+[tuple(int(j) for j in t) for t in T]
        me.from_pydata(P.tolist(), [], caras); me.update()
        o = bpy.data.objects.new(nombre, me); bpy.context.scene.collection.objects.link(o)
        me.materials.append(mat)
        # Solo la pieza mayor: sin burbujas interiores.
        bm = bmesh.new(); bm.from_mesh(me); vis = set(); islas = []
        for v0 in bm.verts:
            if v0 in vis: continue
            pila = [v0]; isla = [v0]; vis.add(v0)
            while pila:
                for e in pila.pop().link_edges:
                    for w in e.verts:
                        if w not in vis: vis.add(w); isla.append(w); pila.append(w)
            islas.append(isla)
        islas.sort(key=len)
        for i in islas[:-1]: bmesh.ops.delete(bm, geom=i, context='VERTS')
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me); bm.free()
        P = np.empty(len(me.vertices)*3); me.vertices.foreach_get('co', P); P = P.reshape(-1, 3)
        masc = {k: np.clip(s.muestra(G, P), 0, 1) for k, G in s.m.items()}
        if detalle is not None:
            N = np.empty(len(me.vertices)*3); me.vertices.foreach_get('normal', N); N = N.reshape(-1, 3)
            P = P+N*detalle(P, N, masc)[:, None]
            me.vertices.foreach_set('co', P.ravel()); me.update()
        for k, w in masc.items():
            a = me.attributes.new(k, 'FLOAT', 'POINT'); a.data.foreach_set('value', w.astype(F))
        me.polygons.foreach_set('use_smooth', [True]*len(me.polygons))
        log(nombre, len(me.vertices), 'vértices;', len(islas)-1, 'islas fuera')
        return o

# ---------- ruido vectorizado ----------
def _h(i, j, k, s):
    n = (i*374761393+j*668265263+k*2147483647+s*1274126177) & 0xffffffff
    n = ((n ^ (n >> 13))*1274126177) & 0xffffffff
    return ((n ^ (n >> 16)) & 0xffff)/65535.
def ruido(P, esc, s=0, oct=3):
    out = 0; a = 1; tot = 0
    for o in range(oct):
        q = P/esc*(2**o)+31.7*o; i = np.floor(q).astype(np.int64); f = q-i; f = f*f*(3-2*f); r = 0
        for a0 in (0, 1):
            for b0 in (0, 1):
                for c0 in (0, 1):
                    r = r+_h(i[:, 0]+a0, i[:, 1]+b0, i[:, 2]+c0, s+o)*np.abs(1-a0-f[:, 0])*np.abs(1-b0-f[:, 1])*np.abs(1-c0-f[:, 2])
        out = out+a*(r*2-1); tot += a; a *= .5
    return out/tot
def celdas(P, esc, s=0):
    """Voronoi: distancia al borde aproximada (F2-F1) y azar por celda."""
    q = P/esc; i = np.floor(q).astype(np.int64)
    f1 = np.full(len(P), 9.); f2 = f1.copy(); idc = np.zeros(len(P))
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            for c in (-1, 0, 1):
                u = i+[a, b, c]
                d = sum((u[:, n]+.1+.8*_h(u[:, 0], u[:, 1], u[:, 2], s+n*7)-q[:, n])**2 for n in range(3))**.5
                m = d < f1
                f2 = np.where(m, f1, np.minimum(f2, d)); f1 = np.where(m, d, f1)
                idc = np.where(m, _h(u[:, 0], u[:, 1], u[:, 2], s+99), idc)
    return f2-f1, idc
def paso(a, b, x):
    t = np.clip((x-a)/(b-a), 0, 1); return t*t*(3-2*t)

# ---------- piezas sueltas: dientes, garras, púas, cristales, ojos ----------
class Piezas:
    def __init__(s): s.v = []; s.f = []; s.mat = []; s.hueso = []; s.liso = []; s.mats = []; s.t = []
    def _m(s, mat):
        if mat not in s.mats: s.mats.append(mat)
        return s.mats.index(mat)
    def _mete(s, vs, fs, mat, hueso, liso, t):
        b = len(s.v); s.v += [tuple(map(float, p)) for p in vs]; s.t += list(t)
        s.hueso += [hueso]*len(vs)
        for f in fs: s.f.append(tuple(b+i for i in f)); s.mat.append(s._m(mat)); s.liso.append(liso)
    def cuerno(s, pts, rad, mat, hueso, seg=8, n=5, ovalo=1., eje=None, espejo=False, tapa=False):
        """Punta orgánica curva: cierra en la base y termina en un vértice (o en un corte plano)."""
        for e in ((1, -1) if espejo else (1,)):
            P = curva(pts, n)*[e, 1, 1]; r = np.array(rad if hasattr(rad, '__len__') else [rad, rad*.75, 0], float)
            R = np.interp(np.linspace(0, len(r)-1, len(P)), np.arange(len(r)), r)
            vs = []; fs = []; tt = []
            u = np.array(eje if eje is not None else (0, 0, 1.), float)*[e, 1, 1]
            for i in range(len(P)-1):
                d = P[min(i+1, len(P)-1)]-P[max(i-1, 0)]; d /= np.linalg.norm(d)+1e-9
                a = np.cross(d, u); 
                if np.linalg.norm(a) < .05: a = np.cross(d, [1, .2, .1])
                a /= np.linalg.norm(a); b = np.cross(a, d)
                for j in range(seg):
                    w = 2*math.pi*j/seg
                    vs.append(P[i]+a*math.cos(w)*R[i]*ovalo+b*math.sin(w)*R[i]); tt.append(i/(len(P)-1))
            k = len(P)-1
            if tapa:
                for j in range(seg): vs.append(np.array(vs[(k-1)*seg+j])-P[k-1]+P[k]); tt.append(1.)
            vs.append(P[-1]); tt.append(1.); k += tapa
            for i in range(k-1):
                for j in range(seg): fs.append((i*seg+j, i*seg+(j+1) % seg, (i+1)*seg+(j+1) % seg, (i+1)*seg+j))
            for j in range(seg): fs.append(((k-1)*seg+j, (k-1)*seg+(j+1) % seg, len(vs)-1))
            fs.append(tuple(range(seg-1, -1, -1)))
            h = hueso if isinstance(hueso, str) or hueso is None else hueso[0 if e > 0 else 1]
            s._mete(vs, fs, mat, h, True, tt)
    def cristal(s, base, dir, largo, radio, mat, hueso, seg=6, punta=.32, semilla=0, espejo=False):
        """Prisma mineral irregular de caras planas."""
        z = np.random.default_rng(semilla+int(largo*10)); jit = z.uniform(.72, 1.25, seg); ang = np.sort(np.arange(seg)+z.uniform(-.25, .25, seg))*2*math.pi/seg
        off = z.uniform(-.35, .35, 2); alt = z.uniform(-.09, .09, seg)
        for e in ((1, -1) if espejo else (1,)):
            B = np.array(base, float)*[e, 1, 1]; d = np.array(dir, float)*[e, 1, 1]; d /= np.linalg.norm(d)
            a = np.cross(d, [0, 1, .13]); a /= np.linalg.norm(a); b = np.cross(d, a)
            vs = []; tt = []
            for t, r in ((0, .72), (.42, 1.), (1-punta, .86)):
                for j in range(seg):
                    tj = t+(alt[j] if t > .5 else 0)
                    vs.append(B+d*largo*tj+(a*math.cos(ang[j])+b*math.sin(ang[j]))*radio*r*jit[j]); tt.append(tj)
            vs.append(B+d*largo+(a*off[0]+b*off[1])*radio); tt.append(1.)
            fs = [(i*seg+j, i*seg+(j+1) % seg, (i+1)*seg+(j+1) % seg, (i+1)*seg+j) for i in (0, 1) for j in range(seg)]
            fs += [(2*seg+j, 2*seg+(j+1) % seg, 3*seg) for j in range(seg)]+[tuple(range(seg-1, -1, -1))]
            h = hueso if isinstance(hueso, str) or hueso is None else hueso[0 if e > 0 else 1]
            s._mete(vs, fs, mat, h, False, tt)
    def ojo(s, c, r, mat, hueso, esc=(1, 1, 1), espejo=True):
        for e in ((1, -1) if espejo else (1,)):
            C = np.array(c)*[e, 1, 1]; vs = [C+np.array([0, 0, r])*esc]; A, B = 12, 7
            for i in range(1, B):
                for j in range(A):
                    f = math.pi*i/B; w = 2*math.pi*j/A
                    vs.append(C+np.array([math.sin(f)*math.cos(w), math.sin(f)*math.sin(w), math.cos(f)])*r*esc)
            vs.append(C-np.array([0, 0, r])*esc)
            fs = [(0, 1+j, 1+(j+1) % A) for j in range(A)]
            for i in range(B-2):
                for j in range(A): a = 1+i*A; fs.append((a+j, a+A+j, a+A+(j+1) % A, a+(j+1) % A))
            a = 1+(B-2)*A; fs += [(a+j, len(vs)-1, a+(j+1) % A) for j in range(A)]
            s._mete(vs, fs, mat, hueso if isinstance(hueso, str) else hueso[0 if e > 0 else 1], True, [0]*len(vs))
    def lamina(s, G, mat, hueso_f, grosor=.5, espejo=True):
        """Membrana doble a partir de una rejilla G[i][j] de puntos. hueso_f(i,j,lado) da pesos {hueso: w}."""
        G = np.array(G, float); A, B = G.shape[:2]
        for e in ((1, -1) if espejo else (1,)):
            W = G*[e, 1, 1]
            du = np.gradient(W, axis=0); dv = np.gradient(W, axis=1); N = np.cross(du, dv); N /= np.linalg.norm(N, axis=2, keepdims=True)+1e-9
            bor = np.ones((A, B)); bor[-1] = .15; bor[:, 0] = .3; bor[:, -1] = .3
            vs = []; tt = []; hs = []
            for sg in (1, -1):
                for i in range(A):
                    for j in range(B): vs.append(W[i, j]+N[i, j]*grosor*.5*sg*bor[i, j]); tt.append(i/(A-1)); hs.append(hueso_f(i, j, e))
            fs = []; n = A*B
            for i in range(A-1):
                for j in range(B-1):
                    q = (i*B+j, i*B+j+1, (i+1)*B+j+1, (i+1)*B+j); q = q if e < 0 else q[::-1]
                    fs.append(q[::-1]); fs.append(tuple(n+k for k in q))
            borde = [(0, j) for j in range(B)]+[(i, B-1) for i in range(1, A)]+[(A-1, j) for j in range(B-2, -1, -1)]+[(i, 0) for i in range(A-2, 0, -1)]
            for (i, j), (k, l) in zip(borde, borde[1:]+borde[:1]): 
                q = (i*B+j, k*B+l, n+k*B+l, n+i*B+j); fs.append(q if e > 0 else q[::-1])
            b = len(s.v); s.v += [tuple(p) for p in vs]; s.t += tt; s.hueso += hs
            for f in fs: s.f.append(tuple(b+i for i in f)); s.mat.append(s._m(mat)); s.liso.append(True)
    def malla(s, nombre):
        me = bpy.data.meshes.new(nombre); me.from_pydata(s.v, [], s.f); me.update()
        o = bpy.data.objects.new(nombre, me); bpy.context.scene.collection.objects.link(o)
        for m in s.mats: me.materials.append(m)
        me.polygons.foreach_set('material_index', s.mat); me.polygons.foreach_set('use_smooth', s.liso)
        me.attributes.new('largo', 'FLOAT', 'POINT').data.foreach_set('value', s.t)
        bm = bmesh.new(); bm.from_mesh(me)
        # Normales hacia fuera por isla (las láminas ya vienen cerradas).
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
        for h in s.hueso:
            for k in ([h] if isinstance(h, str) else (h or {})):
                if k not in o.vertex_groups: o.vertex_groups.new(name=k)
        for i, h in enumerate(s.hueso):
            for k, w in ({h: 1.} if isinstance(h, str) else (h or {})).items(): o.vertex_groups[k].add([i], w, 'REPLACE')
        log(nombre, len(me.vertices), 'vértices')
        return o

# ---------- materiales procedurales ----------
def lin(h):
    h = h.lstrip('#'); c = [int(h[i:i+2], 16)/255 for i in (0, 2, 4)]
    return tuple(x/12.92 if x < .04045 else ((x+.055)/1.055)**2.4 for x in c)+(1.,)
class Mat:
    """Material con salidas color, rugosidad, metal, luz y altura; cada horneado conecta la que toca."""
    todos = []
    def __init__(s, nombre):
        s.m = bpy.data.materials.new(nombre); s.m.use_nodes = True; s.nt = s.m.node_tree; s.nt.nodes.clear()
        s.x = 0; s.out = s.n('ShaderNodeOutputMaterial'); s.em = s.n('ShaderNodeEmission'); s.p = s.n('ShaderNodeBsdfPrincipled')
        s.geo = s.n('ShaderNodeNewGeometry'); s.obj = s.n('ShaderNodeTexCoord').outputs['Object']; Mat.todos.append(s)
    def n(s, t, **k):
        o = s.nt.nodes.new(t); s.x += 40; o.location = (s.x, 0)
        for a, b in k.items(): setattr(o, a, b)
        return o
    def pon(s, sock, val):
        if isinstance(val, bpy.types.NodeSocket): s.nt.links.new(val, sock)
        elif isinstance(val, str): sock.default_value = lin(val)
        elif sock.type == 'RGBA' and not hasattr(val, '__len__'): sock.default_value = (val, val, val, 1)
        else: sock.default_value = val
    def op(s, o, a, b=0., c=0.):
        q = s.n('ShaderNodeMath', operation=o)
        for i, k in enumerate((a, b, c)): s.pon(q.inputs[i], k)
        return q.outputs[0]
    def mezcla(s, a, b, f, modo='MIX'):
        q = s.n('ShaderNodeMix', data_type='RGBA', blend_type=modo); q.clamp_factor = True
        s.pon(q.inputs['Factor'], f); s.pon(q.inputs[6], a); s.pon(q.inputs[7], b); return q.outputs[2]
    def rampa(s, x, a, b, c=0., d=1.):
        q = s.n('ShaderNodeMapRange', interpolation_type='SMOOTHSTEP')
        for i, k in enumerate((x, a, b, c, d)): s.pon(q.inputs[i], k)
        return q.outputs[0]
    def attr(s, n): return s.n('ShaderNodeAttribute', attribute_name=n).outputs['Fac']
    def coord(s, esc=(1, 1, 1), v=None):
        q = s.n('ShaderNodeVectorMath', operation='MULTIPLY'); s.pon(q.inputs[0], v or s.obj); q.inputs[1].default_value = esc; return q.outputs[0]
    def deforma(s, v, esc, f):
        q = s.n('ShaderNodeTexNoise'); s.pon(q.inputs['Vector'], v); q.inputs['Scale'].default_value = 1/esc
        a = s.n('ShaderNodeVectorMath', operation='MULTIPLY_ADD'); s.pon(a.inputs[0], q.outputs['Color']); a.inputs[1].default_value = (f,)*3; s.pon(a.inputs[2], v); return a.outputs[0]
    def ruido(s, cm, det=4, rug=.55, v=None, dist=0.):
        q = s.n('ShaderNodeTexNoise'); s.pon(q.inputs['Vector'], v or s.obj)
        for a, b in (('Scale', 1/cm), ('Detail', det), ('Roughness', rug), ('Distortion', dist)): q.inputs[a].default_value = b
        return q.outputs['Fac']
    def voro(s, cm, tipo='DISTANCE_TO_EDGE', v=None, sal=None):
        q = s.n('ShaderNodeTexVoronoi', feature=tipo); s.pon(q.inputs['Vector'], v or s.obj); q.inputs['Scale'].default_value = 1/cm
        return q.outputs[sal or ('Distance')]
    def z(s): 
        q = s.n('ShaderNodeSeparateXYZ'); s.nt.links.new(s.geo.outputs['Normal'], q.inputs[0]); return q.outputs[2]
    def canto(s): return s.geo.outputs['Pointiness']
    def cierra(s, color, rug, metal=0., luz=(0, 0, 0, 1), altura=None, fuerza=1.):
        s.sal = dict(color=color, rug=rug, metal=metal, luz=luz)
        for a, b in (('Base Color', color), ('Roughness', rug), ('Metallic', metal), ('Emission Color', luz)): s.pon(s.p.inputs[a], b)
        s.p.inputs['Emission Strength'].default_value = 2.
        if altura is not None:
            b = s.n('ShaderNodeBump'); b.inputs['Distance'].default_value = fuerza; s.pon(b.inputs['Height'], altura); s.nt.links.new(b.outputs[0], s.p.inputs['Normal'])
        s.modo('final'); return s.m
    def modo(s, k):
        if k == 'final': s.nt.links.new(s.p.outputs[0], s.out.inputs[0]); return
        if k == 'orm':
            c = s.n('ShaderNodeCombineColor'); c.inputs[0].default_value = 1; s.pon(c.inputs[1], s.sal['rug']); s.pon(c.inputs[2], s.sal['metal']); v = c.outputs[0]
        else: v = s.sal[k]
        for l in list(s.em.inputs[0].links): s.nt.links.remove(l)
        s.pon(s.em.inputs[0], v); s.nt.links.new(s.em.outputs[0], s.out.inputs[0])

def limpia():
    bpy.ops.wm.read_factory_settings(use_empty=True); Mat.todos.clear()
    s = bpy.context.scene; s.unit_settings.scale_length = .01; s.render.engine = 'CYCLES'
    p = bpy.context.preferences.addons['cycles'].preferences
    for t in ('OPTIX', 'CUDA'):
        try: p.compute_device_type = t; p.get_devices(); break
        except Exception: pass
    for d in p.devices: d.use = d.type != 'CPU'
    s.cycles.device = 'GPU'
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'
    return s
def activa(o, otros=()):
    bpy.ops.object.select_all(action='DESELECT')
    for x in otros: x.select_set(True)
    o.select_set(True); bpy.context.view_layer.objects.active = o

def estudio(objs, ruta, vistas=((35, 8), (90, 4), (150, 18)), dist=1., ancho=900, alto=700, muestras=48, centro=None, sombra=True):
    """Hoja de vistas: cada ángulo es (acimut desde el frente, altura en grados)."""
    s = bpy.context.scene
    P = np.vstack([np.array([o.matrix_world@V(c) for c in o.bound_box]) for o in objs]); lo, hi = P.min(0), P.max(0)
    C = V(centro) if centro else V((lo+hi)/2); R = float(np.linalg.norm(hi-lo))*.5*dist
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(cam); s.camera = cam; cam.data.lens = 55; cam.data.clip_end = 1e5
    ex = [cam]
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.012, .014, .022, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.
    def luz(az, el, e, tam, col):
        L = bpy.data.lights.new('l', 'AREA'); L.energy = e*(R/120)**2; L.size = tam; L.color = col; o = bpy.data.objects.new('l', L); s.collection.objects.link(o)
        a, b = math.radians(az), math.radians(el); d = V((math.sin(a)*math.cos(b), -math.cos(a)*math.cos(b), math.sin(b))); o.location = C+d*R*2.6; o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); ex.append(o); return o
    if sombra:
        bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, 0)); su = bpy.context.object; ex.append(su)
        m = bpy.data.materials.new('suelo'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs[0].default_value = (.05, .048, .055, 1); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .8; su.data.materials.append(m)
    s.cycles.samples = muestras; s.cycles.use_denoising = True; s.render.resolution_x, s.render.resolution_y = ancho, alto
    sal = []
    for i, v in enumerate(vistas):
        az, el = v[:2]; c = V(v[3]) if len(v) > 3 else C; z = v[2] if len(v) > 2 else 1.
        a, b = math.radians(az), math.radians(el); d = V((math.sin(a)*math.cos(b), -math.cos(a)*math.cos(b), math.sin(b)))
        cam.location = c+d*R*2.35*z; cam.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
        ls = [luz(az-48, 48, 3.4e6, 130, (1, .9, .78)), luz(az+65, 20, 1.1e6, 220, (.55, .7, 1)), luz(az+165, 38, 4.2e6, 110, (.62, .55, 1))]
        r = f'{ruta}_{i}.png'; s.render.filepath = r; bpy.ops.render.render(write_still=True); sal.append(r)
        for l in ls: bpy.data.objects.remove(l); ex.remove(l)
    for o in ex: bpy.data.objects.remove(o)
    pega(sal, f'{ruta}.png', 2 if len(sal) > 3 else None); log('render', ruta)
def pega(rutas, dst, cols=None):
    A = []
    for r in rutas:
        i = bpy.data.images.load(str(r)); w, h = i.size; a = np.empty(w*h*4, F); i.pixels.foreach_get(a); A.append(a.reshape(h, w, 4)); bpy.data.images.remove(i)
    cols = cols or len(A); filas = [np.hstack(A[i:i+cols]) for i in range(0, len(A), cols)]
    an = max(f.shape[1] for f in filas); filas = [np.pad(f, ((0, 0), (0, an-f.shape[1]), (0, 0))) for f in filas]
    X = np.vstack(filas[::-1]); i = bpy.data.images.new('hoja', X.shape[1], X.shape[0]); i.pixels.foreach_set(X.ravel()); i.filepath_raw = str(dst); i.file_format = 'PNG'; i.save(); bpy.data.images.remove(i)
    for r in rutas: Path(r).unlink()
