"""Lista los textos en español del código que no tienen inglés.
Uso: python Tools/RevisarIngles.py   (sin argumentos; no necesita Unreal)
Un texto cuenta como traducido si está en TextosEN.inl, si va en JE_FORMATO o si va en una elección EN?…:… .
Lo que queda en la lista hay que mirarlo a mano: también salen nombres internos."""
import re, sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent / "Source" / "JeanErick"
LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
REGISTRO = re.compile(r'\b(UE_LOG|UE_LOGFMT|check|checkf|ensure\w*|ConstructorHelpers|LoadObject|LoadClass|FParse|ProcessEvent)\b')
EN = re.compile(r'\bEN\b|Ingles\(\)|bIngles|JE_FORMATO|\bIngles\b')
ESP = re.compile(r'[áéíóúñ¡¿ÁÉÍÓÚÑ]|[a-zA-Z]{3,}')

def claves():
    t = (RAIZ / "TextosEN.inl").read_text(encoding="utf-8")
    return {m[0] for m in re.findall(r'\{TEXT\("((?:[^"\\]|\\.)*)"\),\s*TEXT\("((?:[^"\\]|\\.)*)"\)\}', t)}

def limpiar(t):
    """Quita comentarios sin tocar las cadenas ni los saltos de línea."""
    def f(m):
        s = m.group(0)
        return s if s[0] == '"' else re.sub(r'[^\n]', ' ', s)
    return re.sub(r'"(?:[^"\\\n]|\\.)*"|//[^\n]*|/\*.*?\*/', f, t, flags=re.S)

def sentencia(t, a, b):
    i = max(t.rfind(c, 0, a) for c in ';{}')
    j = t.find(';', b)
    return t[i + 1:j if j > 0 else len(t)]

def main():
    ya = claves(); vistos = {}; total = 0
    for f in sorted(RAIZ.rglob("*")):
        if f.suffix not in (".cpp", ".h", ".inl") or "Variant_" in str(f) or f.name == "TextosEN.inl" or f.name.startswith("Prueba"):
            continue
        t = limpiar(f.read_text(encoding="utf-8", errors="replace"))
        for m in LIT.finditer(t):
            s = m.group(1)
            if s in ya or not ESP.search(re.sub(r'%[-+0-9.*]*l*[a-zA-Z]|\\n', '', s)):
                continue
            linea = t.count("\n", 0, m.start()) + 1
            if t[t.rfind("\n", 0, m.start()) + 1:m.start()].lstrip().startswith("#"):
                continue
            st = sentencia(t, m.start(), m.end())
            if REGISTRO.search(st) or EN.search(st):
                continue
            if s.startswith(("/", "-", "?")) or re.fullmatch(r'[\w./%:]*[_/][\w./%:]*', s):
                continue
            vistos.setdefault(s, []).append(f"{f.name}:{linea}"); total += 1
    simple = "--todo" not in sys.argv
    for s, d in vistos.items():
        # Una sola palabra sin acentos suele ser un nombre interno (hueso, parámetro, recurso).
        if simple and re.fullmatch(r'[A-Za-z0-9_=.]+', s) and not s.isupper():
            continue
        print(f"{d[0]}{'+' + str(len(d) - 1) if len(d) > 1 else ''}\t{s}")
main()
