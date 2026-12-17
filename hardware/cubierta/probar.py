#!/usr/bin/env python3
"""Pruebas del modelo de la cubierta con OpenSCAD, para las dos versiones de sujeción.

Vacías: la intersección de pruebas.scad no debe tener geometría (no hay choque); en las "macizo_*", la
diferencia entre una zona y la pieza (la zona es toda pieza).
Llenas: debe haber material donde va pared, piso, techo o tapón.
Envolvente: largo × ancho × alto de cada STL, en su orientación de impresión.

Uso: python3 hardware/cubierta/probar.py [--exportar]
  --exportar: si pasan todas, escribe stl/<versión>/*.stl y vistas/<versión>/*.png
"""
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
MODELO = os.path.join(AQUI, "cubierta.scad")
PRUEBAS = os.path.join(AQUI, "pruebas.scad")
VACIO = "Current top level object is empty."
TOL = 0.02

COMUNES_VACIAS = ["choque_funda", "junta_funda", "libre_funda", "macizo_barra", "macizo_sobre_switch",
                  "libre_pulgar", "choque_tapa", "junta_tapa", "choque_anillo", "libre_indicador",
                  "libre_dedo_boton"]
COMUNES_LLENAS = {"material_funda": 8, "material_tapa": 5, "material_tapa_impresion": 1}  # prueba → sondas
VERSIONES = {
    "tornillos": {
        "vacias": COMUNES_VACIAS + ["libre_funda_esquinas", "libre_funda_cabezas", "libre_tapa_vastago",
                                    "libre_tapa_cabezas", "choque_tapones", "libre_tapones"],
        "llenas": {**COMUNES_LLENAS, "material_funda_tapon": 1, "material_funda_bajo_cabeza": 1,
                   "material_tapa_tapon": 1, "material_tapa_bajo_cabeza": 1, "material_tapones": 2},
        "piezas": ["funda", "tapa", "frente", "anillo", "tapones"],
    },
    "pegada": {
        "vacias": COMUNES_VACIAS + ["libre_tapa_destornillador"],
        "llenas": {**COMUNES_LLENAS, "material_funda_esquina": 1},
        "piezas": ["funda", "tapa", "frente", "anillo"],
    },
}
# Medidas de la caja según el spec, fijas a propósito para detectar un error de tipeo en cubierta.scad.
# Si se vuelve a medir la caja, cambiar aquí y allá.
CAJA_LARGO, CAJA_ANCHO, BASE_ALTO, TAPA_ALTO = 83, 58, 20.5, 13.5   # 02-12: caja cerrada 34 mm

# Vistas: nombre → (pieza, cámara). Van en vista previa: cada pieza sale en gris oscuro gracias a
# color() render() del modelo, y vista=true marca el fondo de los grabados.
VISTAS = {
    "conjunto": ("conjunto", "62,0,300"),
    "frente": ("conjunto", "80,0,270"),        # pared del USB-C, de frente
    "pulgar": ("conjunto", "65,0,120"),        # extremo del pulgar, con su cuenca
    "arriba": ("conjunto", "0,0,180"),         # desde arriba, con el USB-C a la derecha
    "funda": ("funda", "60,0,300"),
    "tapa": ("tapa", "235,0,25"),
    "tapa_adentro": ("tapa", "55,0,25"),
    "prueba_frente": ("frente", "55,0,235"),
}


def _valor(v):
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, str):
        return f'"{v}"'
    return str(v)


def correr(archivo, defs, salida):
    """Exporta `archivo` con las variables `defs` a `salida`. Devuelve (código, salida de OpenSCAD)."""
    args = ["openscad", "-o", salida]
    for k, v in defs.items():
        args += ["-D", f"{k}={_valor(v)}"]
    r = subprocess.run(args + [archivo], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def parametros(scad):
    """Valores numéricos de nivel superior (`nombre = valor;`) de un .scad."""
    with open(scad) as f:
        return {m[1]: float(m[2]) for m in re.finditer(r"^(\w+)\s*=\s*(-?[\d.]+)\s*;", f.read(), re.M)}


def envolvente_esperada(p):
    """Largo, ancho y alto de cada pieza según la holgura, las paredes (frente, costados, pulgar), el piso, el
    techo, el margen y las piezas de prueba."""
    plano = (CAJA_LARGO + 2 * p["holgura"] + p["pared"] + p["pared_pulgar"], CAJA_ANCHO + 2 * (p["holgura"] + p["pared_lados"]))
    alto_funda = BASE_ALTO - p["margen_junta"] + p["piso"]
    return {"funda": plano + (alto_funda,),
            "tapa": plano + (TAPA_ALTO - p["margen_junta"] + p["techo"],),
            "frente": (p["holgura"] + p["pared"] + p["frente_largo"], plano[1], alto_funda),
            "anillo": plano + (p["anillo_alto"],),
            "tapones": plano + (p["placa_alto"] + min(p["tapon_tapa_alto"], p["tapon_fondo_alto"]),)}


def caja_envolvente(stl):
    """(largo, ancho, alto) y z mínimo de los vértices de un STL ASCII."""
    pts = []
    with open(stl) as f:
        for linea in f:
            p = linea.split()
            if p and p[0] == "vertex":
                pts.append(tuple(float(x) for x in p[1:4]))
    medidas = tuple(max(q[i] for q in pts) - min(q[i] for q in pts) for i in range(3))
    return medidas, min(q[2] for q in pts)


def main():
    esperado_por_pieza = envolvente_esperada(parametros(MODELO))
    with tempfile.TemporaryDirectory() as tmp:
        # Cada trabajo: (versión, tipo, nombre, sonda, archivo, defs, salida); se corren en paralelo.
        trabajos = []
        for version, cfg in VERSIONES.items():
            base = {"pieza": "ninguna", "sujecion": version}
            for nombre in cfg["vacias"]:
                trabajos.append((version, "vacia", nombre, None, PRUEBAS, {**base, "prueba": nombre}))
            for nombre, sondas in cfg["llenas"].items():
                for k in range(sondas):
                    trabajos.append((version, "llena", nombre, k, PRUEBAS, {**base, "prueba": nombre, "sonda": k}))
            for pieza in cfg["piezas"]:
                trabajos.append((version, "envolvente", pieza, None, MODELO, {"pieza": pieza, "sujecion": version}))

        def ejecutar(i):
            salida = os.path.join(tmp, f"{i}.stl")
            cod, log = correr(trabajos[i][4], trabajos[i][5], salida)
            return cod, log, salida

        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
            resultados = list(ex.map(ejecutar, range(len(trabajos))))

        fallas = total = 0
        sin_material = {}
        for (version, tipo, nombre, k, _, _), (cod, log, salida) in zip(trabajos, resultados):
            if tipo == "llena":
                faltan = sin_material.setdefault((version, nombre), [])
                if cod != 0 or not os.path.exists(salida):
                    faltan.append(k)
                continue
            if tipo == "vacia":
                ok, msg = cod != 0 and VACIO in log, f"{nombre} sin choque"
            else:
                esperado = esperado_por_pieza[nombre]
                if cod == 0 and os.path.exists(salida):
                    medido, z_min = caja_envolvente(salida)
                    ok = all(abs(m - e) <= TOL for m, e in zip(medido, esperado)) and abs(z_min) <= TOL
                    txt = " × ".join(f"{m:.2f}" for m in medido) + f", z mín {z_min:.2f}"
                else:
                    ok, txt = False, "sin geometría"
                msg = f"envolvente {nombre}: {txt} (esperado {' × '.join(f'{e:.2f}' for e in esperado)}, z mín 0)"
            total += 1
            fallas += not ok
            print(f"[{version:9s}] {'ok   ' if ok else 'FALLA'}: {msg}")
        for (version, nombre), faltan in sin_material.items():
            total += 1
            fallas += bool(faltan)
            falta = f" (sin material en la sonda {', '.join(map(str, faltan))})" if faltan else ""
            print(f"[{version:9s}] {'FALLA' if faltan else 'ok   '}: {nombre} con material{falta}")

    print(f"\n{total - fallas}/{total} pasan")
    if fallas:
        return 1
    if "--exportar" in sys.argv:
        return exportar()
    return 0


def exportar():
    """Escribe las STL y las vistas PNG de cada versión. Devuelve 0 si se escribió todo."""
    trabajos = []
    for version, cfg in VERSIONES.items():
        for carpeta in ("stl", "vistas"):
            os.makedirs(os.path.join(AQUI, carpeta, version), exist_ok=True)
        for pieza in cfg["piezas"]:
            rel = f"stl/{version}/{pieza}.stl"
            trabajos.append((rel, ["openscad", "-o", os.path.join(AQUI, rel), "-D", f'pieza="{pieza}"',
                                   "-D", f'sujecion="{version}"', MODELO]))
        for nombre, (pieza, camara) in VISTAS.items():
            rel = f"vistas/{version}/{nombre}.png"
            trabajos.append((rel, ["openscad", MODELO, "-o", os.path.join(AQUI, rel), "-D", f'pieza="{pieza}"',
                                   "-D", f'sujecion="{version}"', "-D", "vista=true", "--autocenter", "--viewall",
                                   "--imgsize=1200,900", "--colorscheme=Tomorrow", f"--camera=0,0,0,{camara},0"]))
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        codigos = list(ex.map(lambda t: subprocess.run(t[1], capture_output=True).returncode, trabajos))
    for (rel, _), cod in zip(trabajos, codigos):
        print(f"{'escrito' if cod == 0 else 'ERROR  '}: {rel}")
    return 1 if any(codigos) else 0


if __name__ == "__main__":
    sys.exit(main())
