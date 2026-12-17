#!/usr/bin/env python3
"""Arma los paquetes para enviar: entrega/cubierta-con-tornillos.zip, entrega/cubierta-pegada.zip,
entrega/cubierta-control.zip (los dos juntos) y entrega/cubierta-prototipo.zip.

Cada versión lleva sus STL, las vistas, INSTRUCCIONES.pdf (convertido desde fuente/*.html con LibreOffice) y
plantilla-indicador.pdf (generada con plantilla_indicador.py). El prototipo lleva la funda y la tapa con
tornillos, algunas vistas y PROTOTIPO.pdf (perfil borrador y qué revisar).
Correr después de `python3 hardware/cubierta/probar.py --exportar`.
Uso: python3 hardware/cubierta/entrega/armar.py
"""
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

AQUI = os.path.dirname(os.path.abspath(__file__))
CUBIERTA = os.path.dirname(AQUI)
PAQUETES = {"con-tornillos": "tornillos", "pegada": "pegada"}   # nombre del paquete → versión del modelo
PROTOTIPO_PIEZAS = ["funda", "tapa"]
PROTOTIPO_VISTAS = ["conjunto", "pulgar", "arriba", "frente"]


def a_pdf(fuente, version, tmp, nombre_pdf):
    """Convierte fuente/<fuente>.html (con las vistas de `version` al lado) en tmp/<nombre_pdf>. Devuelve la ruta o None."""
    for f in glob.glob(os.path.join(CUBIERTA, "vistas", version, "*.png")) + \
             glob.glob(os.path.join(AQUI, "fuente", "*.png")):
        shutil.copy(f, tmp)
    html = os.path.join(tmp, nombre_pdf + ".html")
    shutil.copy(os.path.join(AQUI, "fuente", fuente + ".html"), html)
    r = subprocess.run(["soffice", "--headless", "--infilter=HTML (StarWriter)",
                        "--convert-to", "pdf:writer_pdf_Export", "--outdir", tmp, html],
                       capture_output=True, text=True)
    pdf = os.path.join(tmp, nombre_pdf + ".pdf")
    if r.returncode != 0 or not os.path.exists(pdf):
        print(f"ERROR: no se generó el PDF de {fuente}\n{r.stderr}")
        return None
    return pdf


def armar(nombre, version):
    with tempfile.TemporaryDirectory() as tmp:
        pdf = a_pdf(nombre, version, tmp, "INSTRUCCIONES")
        if pdf is None:
            return False
        shutil.copy(pdf, os.path.join(AQUI, f"instrucciones-{nombre}.pdf"))
        destino = os.path.join(AQUI, f"cubierta-{nombre}.zip")
        with zipfile.ZipFile(destino, "w", zipfile.ZIP_DEFLATED) as z:
            z.write(pdf, f"cubierta-{nombre}/INSTRUCCIONES.pdf")
            z.write(os.path.join(AQUI, "plantilla-indicador.pdf"), f"cubierta-{nombre}/plantilla-indicador.pdf")
            for stl in sorted(glob.glob(os.path.join(CUBIERTA, "stl", version, "*.stl"))):
                z.write(stl, f"cubierta-{nombre}/{os.path.basename(stl)}")
            for png in sorted(glob.glob(os.path.join(CUBIERTA, "vistas", version, "*.png"))):
                z.write(png, f"cubierta-{nombre}/vistas/{os.path.basename(png)}")
        print(f"escrito: entrega/cubierta-{nombre}.zip y entrega/instrucciones-{nombre}.pdf")
        return True


def juntar():
    """cubierta-control.zip: los dos paquetes en un solo archivo, para enviar a revisar."""
    destino = os.path.join(AQUI, "cubierta-control.zip")
    with zipfile.ZipFile(destino, "w", zipfile.ZIP_DEFLATED) as z:
        for nombre in PAQUETES:
            with zipfile.ZipFile(os.path.join(AQUI, f"cubierta-{nombre}.zip")) as origen:
                for item in origen.infolist():
                    z.writestr(item, origen.read(item))
    print("escrito: entrega/cubierta-control.zip (las dos versiones)")


def armar_prototipo():
    """cubierta-prototipo.zip: las piezas con tornillos, para imprimirlas en modo borrador y revisar medidas."""
    with tempfile.TemporaryDirectory() as tmp:
        pdf = a_pdf("prototipo", "tornillos", tmp, "PROTOTIPO")
        if pdf is None:
            return False
        shutil.copy(pdf, os.path.join(AQUI, "prototipo.pdf"))
        with zipfile.ZipFile(os.path.join(AQUI, "cubierta-prototipo.zip"), "w", zipfile.ZIP_DEFLATED) as z:
            z.write(pdf, "cubierta-prototipo/PROTOTIPO.pdf")
            for pieza in PROTOTIPO_PIEZAS:
                z.write(os.path.join(CUBIERTA, "stl", "tornillos", pieza + ".stl"), f"cubierta-prototipo/{pieza}.stl")
            for vista in PROTOTIPO_VISTAS:
                z.write(os.path.join(CUBIERTA, "vistas", "tornillos", vista + ".png"),
                        f"cubierta-prototipo/vistas/{vista}.png")
    print("escrito: entrega/cubierta-prototipo.zip y entrega/prototipo.pdf")
    return True


if __name__ == "__main__":
    ok = all([armar(n, v) for n, v in PAQUETES.items()])
    if ok:
        juntar()
        ok = armar_prototipo()
    sys.exit(0 if ok else 1)
