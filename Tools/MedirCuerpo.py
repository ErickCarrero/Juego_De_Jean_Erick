"""Lee los CSV de -PruebaCuerpo y saca cifras por tramo. Uso: python Tools/MedirCuerpo.py antes.csv [despues.csv]"""
import csv, math, sys

def leer(ruta):
    filas = []
    for f in csv.DictReader(open(ruta, encoding="utf-8-sig")):
        filas.append({k: (v if k in ("tramo", "estado", "montaje") else float(v)) for k, v in f.items() if v is not None})
    return filas

def v(f, h, e="w"): return [f[f"{h}_{e}{c}"] for c in "xyz"]
def q(f, h): return [f[f"{h}_q{c}"] for c in "xyzw"]
def ang(a, b): return math.degrees(2 * math.acos(min(1, abs(sum(x * y for x, y in zip(a, b))))))
def pct(l, p): l = sorted(l); return l[min(len(l) - 1, int(p * len(l)))] if l else float("nan")

def linea(f, a, b):
    """Rumbo (grados) de la linea entre los dos lados del cuerpo, visto desde arriba, respecto al actor."""
    p, r = v(f, a, "a"), v(f, b, "a")
    return math.degrees(math.atan2(p[0] - r[0], r[1] - p[1]))

def corr(a, b):
    ma, mb = sum(a) / len(a), sum(b) / len(b)
    d = math.sqrt(sum((x - ma) ** 2 for x in a) * sum((y - mb) ** 2 for y in b))
    return sum((x - ma) * (y - mb) for x, y in zip(a, b)) / d if d else 0

def medir(fs):
    r = {}
    for t in dict.fromkeys(f["tramo"] for f in fs):
        g = [f for f in fs if f["tramo"] == t]
        if t in ("nada", "prepara") or len(g) < 5: continue
        m = r[t] = {}
        # Resbalon: cuanto se mueve por cuadro la bola del pie que esta apoyada (menos de 3,5 cm del suelo en los dos cuadros).
        res, salto = [], []
        for a, b in zip(g, g[1:]):
            for l in "lr":
                if a["suelo"] and b["suelo"] and max(a[f"sep_{l}"], b[f"sep_{l}"]) < 3.5 and min(a[f"sep_{l}"], b[f"sep_{l}"]) > -50:
                    res.append(math.dist(v(a, f"ball_{l}")[:2], v(b, f"ball_{l}")[:2]) * 60)
            salto.append(max(ang(q(a, h), q(b, h)) for h in ("pelvis", "spine_03", "upperarm_l", "upperarm_r", "thigh_l", "thigh_r")))
        m["resbala_cm_s"] = pct(res, .5)
        m["hunde_cm"] = -min(min(f["sep_l"], f["sep_r"]) for f in g if f["suelo"]) if any(f["suelo"] for f in g) else 0
        m["salto_max_grados"] = max(salto)
        c, h = [linea(f, "thigh_l", "thigh_r") for f in g], [linea(f, "upperarm_l", "upperarm_r") for f in g]
        m["cadera_grados"], m["hombros_grados"] = pct(c, .95) - pct(c, .05), pct(h, .95) - pct(h, .05)
        m["cadera_hombros_corr"] = corr(c, h)
        lado = [math.degrees(math.atan2(v(f, "spine_05", "a")[1] - v(f, "pelvis", "a")[1], v(f, "spine_05", "a")[2] - v(f, "pelvis", "a")[2])) for f in g]
        fr = [math.degrees(math.atan2(v(f, "spine_05", "a")[0] - v(f, "pelvis", "a")[0], v(f, "spine_05", "a")[2] - v(f, "pelvis", "a")[2])) for f in g]
        m["lado_min"], m["lado_max"], m["frente_med"] = min(lado), max(lado), pct(fr, .5)
        alto = [f["pelvis_wz"] - f["piso"] for f in g]
        m["cadera_z_min"], m["cadera_z_max"] = min(alto), max(alto)
        m["vel"] = pct([f["vel"] for f in g], .5)
        i = next((i for i in range(1, len(g)) if g[i]["suelo"] and not g[i - 1]["suelo"]), None)
        if i:
            z = [f["pelvis_wz"] - f["piso"] for f in g[i:]]
            fin = z[-1]; j = z.index(min(z))
            m["aterriza_hunde"], m["aterriza_cuadros_fondo"] = fin - z[j], j
            m["aterriza_cuadros_listo"] = next((k for k in range(j, len(z)) if fin - z[k] < 1.5), -1)
    return r

if __name__ == "__main__":
    todo = [leer(a) for a in sys.argv[1:3]]
    ms = [medir(t) for t in todo]
    for t in ms[0]:
        print(t)
        for k, x in ms[0][t].items():
            print(f"  {k:24}{x:9.2f}" + (f"{ms[1][t].get(k, float('nan')):9.2f}" if len(ms) > 1 and t in ms[1] else ""))
    if len(todo) > 1:
        # La mano del arma manda el contacto: la capa no debe moverla durante el ataque.
        for t in ("combo", "combo_mov"):
            a, b = ([f for f in d if f["tramo"] == t] for d in todo)
            d = [math.dist(v(x, "hand_r", "a"), v(y, "hand_r", "a")) for x, y in zip(a, b) if x["ranura"] > .9 and y["ranura"] > .9 and x["montaje"] == y["montaje"]]
            if d: print(f"{t}: mano derecha con el ataque puesto, diferencia mediana {pct(d, .5):.2f} cm, maxima {max(d):.2f} cm")
