"""Pruebas de partida para JeanErickEditor Development. Python 3.9+, sin dependencias."""
import argparse
import os
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CASES = {
    "viaje": ("-SinMenu -FotosViaje -ViajePacifico", [
        r"FOTOS_VIAJE_FIN mundo=0", r"POZO rescate lado=-1 correcto=1",
        r"POZO rescate lado=1 correcto=1", r"FOTO_VIAJE 19_tienda"]),
    "f7": ("-PruebaInterfaz -PruebaDebugJE", [
        r"DEBUG_JE vida=1 recarga=1 marca=1", r"DEBUG_JE pacifico=1",
        r"LAB_UI speed=1 reset=1", r"LAB_JE stats=1", r"LAB_JE llaves=1",
        r"LAB_JE god=1", r"LAB_JE return=1 reset=1", r"DEBUG_JE cerrado=1",
        *[f"LAB_JE tipo={n} cantidad=1" for n in range(6)]]),
    "archer": ("-PruebaInterfaz -PruebaArcher -PruebaTempestad", [
        r"TEMPESTAD_FIN errores=0\b", *[f"TEMPESTAD {a} ok=1" for a in
        "polilla_en_altura polilla_cobertura salto_muro aturdir rayo_cadena fuego espalda sangrado doce_dagas lluvia lista".split()]]),
    "filo": ("-SinMenu -PruebaFilo", [
        r"\bPRUEBA_FIN\b", r"PRUEBA_SONIDO_PASO .*pie=izq", r"PRUEBA_SONIDO_PASO .*pie=der", r"mont=AM_Filo_Combo"]),
    "combate": ("-SinMenu -PruebaCombate", [
        r"COMBATE_PRUEBA_FIN", r"COMBATE_PRUEBA t=", r"COMBATE_INICIO"]),
    "rutas": ("-SinMenu -PruebaRutas", [r"RUTAS_FIN aprobadas=6/6"]),
}


def validate(name, path):
    if not path.is_file():
        return ["sin registro"]
    text = path.read_text(encoding="utf-8", errors="replace")
    failures = [p for p in CASES[name][1] if not re.search(p, text)]
    for error in (r": Error:", r"Fatal error:", r"Ensure condition failed", r"Assertion failed:", r"TEMPESTAD .* ok=0"):
        if re.search(error, text, re.I):
            failures.append(error)
    if name == "viaje":
        z = re.search(r"FOTOS_VIAJE plataforma z_jugador=(-?\d+)", text)
        if not z or int(z[1]) >= -400:
            failures.append("la plataforma no cedió")
    if name == "f7":
        flight = re.search(r"LAB_JE flight=1 dz=([-\d.]+) dx=([-\d.]+) cd=([\d.]+)", text)
        if not flight or min(float(flight[1]), float(flight[2])) <= 0 or float(flight[3]) != 0:
            failures.append("vuelo o recarga incorrectos")
    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--editor", type=Path, help="Ruta a UnrealEditor-Cmd.exe")
    parser.add_argument("--casos", nargs="+", choices=list(CASES), default=list(CASES))
    parser.add_argument("--revisar", type=Path, help="Validar una carpeta de registros existente sin ejecutar Unreal")
    args = parser.parse_args()
    if not args.revisar:
        engines = [Path.home(), Path(os.getenv("ProgramFiles", "C:/Program Files"))]
        candidates = [p / "Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" for p in engines]
        editor = args.editor or next((p for p in candidates if p.is_file()), None)
        if not editor or not editor.is_file():
            parser.error("Indica --editor con la ruta a UnrealEditor-Cmd.exe")
    out = args.revisar or ROOT / "Saved" / datetime.now().strftime("Pruebas_%Y%m%d_%H%M%S_%f")
    if not args.revisar:
        out.mkdir(parents=True, exist_ok=False)
    print(out, flush=True)
    failed = False
    for name in dict.fromkeys(args.casos):
        log = out / (name + ".log")
        problems = []
        if not args.revisar:
            cmd = [str(editor), str(ROOT / "JeanErick.uproject"), "/Game/ThirdPerson/Lvl_ThirdPerson",
                   "-game", "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False", *CASES[name][0].split(), "-dx11", "-RenderOffscreen", "-NoSound",
                   "-windowed", "-ResX=1280", "-ResY=720", "-unattended", "-NoSplash", "-nop4",
                   f"-UserDir={out / name}/", f"-abslog={log}"]
            try:
                proc = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.DEVNULL,
                                      stderr=subprocess.STDOUT, timeout=300, check=False)
                if proc.returncode:
                    problems.append(f"Unreal terminó con código {proc.returncode}")
            except subprocess.TimeoutExpired:
                problems.append("tiempo agotado (300 s)")
        problems.extend(validate(name, log))
        print(name, "FALLO " + ", ".join(problems) if problems else "OK", flush=True)
        failed |= bool(problems)
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
