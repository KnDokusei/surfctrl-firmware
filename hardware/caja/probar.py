#!/usr/bin/env python3
"""Pruebas de la caja del tercer control con OpenSCAD (mismo método que hardware/cubierta/probar.py).

Vacías: la intersección de pruebas.scad no debe tener geometría (no hay choque).
Llenas: debe haber material en cada sonda.
Envolvente: largo × ancho × alto de cada STL en su orientación de impresión, y z mínimo 0.

Uso: python3 hardware/caja/probar.py [--exportar]
  --exportar: si pasan todas, escribe stl/*.stl y vistas/*.png
"""
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
MODELO = os.path.join(AQUI, "caja.scad")
PRUEBAS = os.path.join(AQUI, "pruebas.scad")
VACIO = "Current top level object is empty."
TOL = 0.02

VACIAS = ["choque_tp4056", "libre_enchufe", "libre_perilla", "libre_m2", "gota_m2", "libre_cabezas", "libre_perma", "libre_traba", "sin_cuenta_esquina", "muesca", "libre_lipo_reborde",
          "choque_encaje", "libre_lipo", "boton_punta", "libre_leds", "bloque_abajo", "ranura_textura", "libre_bajo_perma"]
LLENAS = {"material_base": 10, "material_cuna": 10, "material_tapa": 2, "apriete_encaje": 1, "material_textura": 4,
          "cara_cuenta": 1}   # prueba → sondas
# Envolventes fijas a propósito: largo 91,5 y ancho 67,4 de la cubierta; base de 2,4 + 20,5 + reborde de 10; tapa de la
# junta a la cara (36,4 − 20,5). Reborde de 10 desde el 09-12 (antes 8). Piezas de prueba: frente hasta x = 12 desde la cara (−2,7); piso entre x = 13 y 64 por
# dentro (58,6) hasta z = 14; anillos de la base desde z = 15 y de la tapa hasta z = 31.
ENVOLVENTES = {
    "base": (91.5, 67.4, 32.9),
    "tapa": (91.5, 67.4, 15.9),
    "prueba_switch": (14.7, 67.4, 32.9),
    "prueba_cuna": (51.0, 58.6, 16.4),
    "prueba_encaje_base": (91.5, 67.4, 15.5),
    "prueba_encaje_tapa": (91.5, 67.4, 10.5),
}

VISTAS = {   # nombre → (parte, cámara)
    "base": ("base", "50,0,140"),
    "tapa": ("tapa", "50,0,140"),
    "conjunto": ("conjunto", "62,0,215"),
    "conjunto_costado": ("conjunto", "78,0,0"),
    "conjunto_frente": ("conjunto", "78,0,270"),
    "prueba_switch_frente": ("prueba_switch", "80,0,270"),
    "prueba_cuna": ("prueba_cuna", "45,0,120"),
    "prueba_encaje_base": ("prueba_encaje_base", "50,0,140"),
    "prueba_encaje_tapa": ("prueba_encaje_tapa", "50,0,140"),
}


def correr(archivo, defs, salida):
    args = ["openscad", "-o", salida]
    for k, v in defs.items():
        args += ["-D", f'{k}="{v}"' if isinstance(v, str) else f"{k}={v}"]
    r = subprocess.run(args + [archivo], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def caja_envolvente(stl):
    pts = []
    with open(stl) as f:
        for linea in f:
            p = linea.split()
            if p and p[0] == "vertex":
                pts.append(tuple(float(x) for x in p[1:4]))
    return tuple(max(q[i] for q in pts) - min(q[i] for q in pts) for i in range(3)), min(q[2] for q in pts)


def main():
    trabajos = [("vacia", n, None, PRUEBAS, {"parte": "ninguna", "prueba": n}) for n in VACIAS]
    trabajos += [("llena", n, k, PRUEBAS, {"parte": "ninguna", "prueba": n, "sonda": k})
                 for n, sondas in LLENAS.items() for k in range(sondas)]
    trabajos += [("envolvente", n, None, MODELO, {"parte": n}) for n in ENVOLVENTES]
    with tempfile.TemporaryDirectory() as tmp:
        def ejecutar(i):
            salida = os.path.join(tmp, f"{i}.stl")
            cod, log = correr(trabajos[i][3], trabajos[i][4], salida)
            return cod, log, salida
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
            res = list(ex.map(ejecutar, range(len(trabajos))))
        fallas = 0
        sin_material = {}
        for (tipo, nombre, k, _, _), (cod, log, salida) in zip(trabajos, res):
            if tipo == "llena":
                faltan = sin_material.setdefault(nombre, [])
                if cod != 0 or not os.path.exists(salida):
                    faltan.append(k)
                continue
            if tipo == "vacia":
                ok, msg = cod != 0 and VACIO in log, f"{nombre} sin choque"
            else:
                esperado = ENVOLVENTES[nombre]
                if cod == 0 and os.path.exists(salida):
                    medido, zmin = caja_envolvente(salida)
                    ok = all(abs(m - e) <= TOL for m, e in zip(medido, esperado)) and abs(zmin) <= TOL
                    txt = " × ".join(f"{m:.2f}" for m in medido) + f", z mín {zmin:.2f}"
                else:
                    ok, txt = False, "sin geometría"
                msg = f"envolvente {nombre}: {txt} (esperado {' × '.join(f'{e:.2f}' for e in esperado)})"
            fallas += not ok
            print(f"{'ok   ' if ok else 'FALLA'}: {msg}")
        for nombre, faltan in sin_material.items():
            fallas += bool(faltan)
            print(f"{'FALLA' if faltan else 'ok   '}: {nombre} con material"
                  + (f" (sin material en la sonda {', '.join(map(str, faltan))})" if faltan else ""))
    total = len(VACIAS) + len(LLENAS) + len(ENVOLVENTES)
    print(f"\n{total - fallas}/{total} pasan")
    if fallas:
        return 1
    return exportar() if "--exportar" in sys.argv else 0


def exportar():
    os.makedirs(os.path.join(AQUI, "stl"), exist_ok=True)
    os.makedirs(os.path.join(AQUI, "vistas"), exist_ok=True)
    trabajos = [(f"stl/{p}.stl", ["openscad", "-o", os.path.join(AQUI, "stl", p + ".stl"), "-D", f'parte="{p}"', MODELO])
                for p in ENVOLVENTES]
    trabajos += [(f"vistas/{n}.png", ["openscad", MODELO, "-o", os.path.join(AQUI, "vistas", n + ".png"),
                                      "-D", f'parte="{p}"', "--autocenter", "--viewall", "--imgsize=1200,900",
                                      "--colorscheme=Tomorrow", f"--camera=0,0,0,{c},0"])
                 for n, (p, c) in VISTAS.items()]
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        codigos = list(ex.map(lambda t: subprocess.run(t[1], capture_output=True).returncode, trabajos))
    for (rel, _), cod in zip(trabajos, codigos):
        print(f"{'escrito' if cod == 0 else 'ERROR  '}: {rel}")
    return 1 if any(codigos) else 0


if __name__ == "__main__":
    sys.exit(main())
