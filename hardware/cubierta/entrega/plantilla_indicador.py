#!/usr/bin/env python3
"""Plantilla 1:1 (A4, PDF) para perforar la tapa de la caja IP65 donde va el indicador de carga.

Tapa vista desde arriba con el USB-C y el switch a la derecha. Módulo de 44 × 9 mm con el extremo de los
pads hacia el USB-C, centrado a lo largo y a 12 mm del borde largo sin LiPo. Dos versiones en la hoja:
LiPo en el lado lejano (indicador en el cercano) y LiPo en el lado cercano (indicador en el lejano).
Uso: python3 hardware/cubierta/entrega/plantilla_indicador.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
DPI = 300
MM = DPI / 25.4

TAPA = (83, 58)                    # mm, por fuera
TORNILLOS = (72.5, 46.5)           # entre centros
MOD_LARGO, MOD_ANCHO = 44, 9
PADS_X = TAPA[0] / 2 - MOD_LARGO / 2          # extremo de los pads, desde el borde derecho
BOTON = PADS_X + 11                            # medidas del módulo desde el extremo de los pads
LEDS = [PADS_X + 28 + i * 4.5 for i in range(4)]   # 28 y 41,5 medidos; paso promedio 4,5
DESDE_BORDE = 12                               # centro de la fila, desde el borde largo libre
BROCA_BOTON = 3.5
RANURA_ANCHO = 4.5

F = lambda s, b=False: ImageFont.truetype(
    "/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf" % ("-Bold" if b else ""), int(s * MM))


def tapa(d, ox, oy, indicador_cerca):
    """Dibuja una tapa con su esquina superior izquierda en (ox, oy) mm."""
    def P(x_der, y_arriba):        # x desde el borde derecho, y desde el borde lejano (arriba)
        return ((ox + TAPA[0] - x_der) * MM, (oy + y_arriba) * MM)
    d.rounded_rectangle([P(TAPA[0], 0), P(0, TAPA[1])], radius=4 * MM, outline="black", width=4)
    for sx in (-1, 1):
        for sy in (-1, 1):
            cx, cy = TAPA[0] / 2 + sx * TORNILLOS[0] / 2, TAPA[1] / 2 + sy * TORNILLOS[1] / 2
            d.ellipse([P(cx + 3, cy - 3), P(cx - 3, cy + 3)], outline=(90, 90, 90), width=3)
    y = TAPA[1] - DESDE_BORDE if indicador_cerca else DESDE_BORDE
    # módulo por dentro (punteado)
    x0, x1 = PADS_X, PADS_X + MOD_LARGO
    for k in range(0, int(MOD_LARGO), 2):
        d.line([P(x0 + k, y - MOD_ANCHO / 2), P(x0 + k + 1, y - MOD_ANCHO / 2)], fill=(120, 120, 120), width=2)
        d.line([P(x0 + k, y + MOD_ANCHO / 2), P(x0 + k + 1, y + MOD_ANCHO / 2)], fill=(120, 120, 120), width=2)
    # ranura de los LEDs y agujero del botón
    r0, r1 = LEDS[0] - RANURA_ANCHO / 2, LEDS[-1] + RANURA_ANCHO / 2
    d.rounded_rectangle([P(r1, y - RANURA_ANCHO / 2), P(r0, y + RANURA_ANCHO / 2)],
                        radius=RANURA_ANCHO / 2 * MM, outline=(200, 30, 30), width=3)
    d.ellipse([P(BOTON + BROCA_BOTON / 2, y - BROCA_BOTON / 2), P(BOTON - BROCA_BOTON / 2, y + BROCA_BOTON / 2)],
              outline=(200, 30, 30), width=3)
    for x in LEDS + [BOTON]:       # cruces en cada centro, para el punzón
        cx, cy = P(x, y)
        d.line([(cx - 1.2 * MM, cy), (cx + 1.2 * MM, cy)], fill="black", width=2)
        d.line([(cx, cy - 1.2 * MM), (cx, cy + 1.2 * MM)], fill="black", width=2)
    # rótulos fuera de la tapa
    d.text(P(-3, TAPA[1] / 2), "USB-C\n+ switch", fill=(200, 30, 30), font=F(2.6, True), anchor="lm")
    d.text(P(TAPA[0] / 2, -3), "lado lejano", fill="black", font=F(2.4), anchor="mm")
    d.text(P(TAPA[0] / 2, TAPA[1] + 3.5), "lado cercano a ti", fill="black", font=F(2.4), anchor="mm")
    d.text(P(BOTON, y + (6 if indicador_cerca else -6)), "botón Ø3,5", fill=(200, 30, 30), font=F(2.2), anchor="mm")
    d.text(P((r0 + r1) / 2, y + (6 if indicador_cerca else -6)), "ranura LEDs 4,5 × 18", fill=(200, 30, 30),
           font=F(2.2), anchor="mm")


def main():
    im = Image.new("RGB", (int(210 * MM), int(297 * MM)), "white")
    d = ImageDraw.Draw(im)
    d.text((15 * MM, 12 * MM), "Plantilla indicador de carga, escala 1:1", fill="black", font=F(5, True))
    d.text((15 * MM, 21 * MM),
           "Imprimir al 100 % (sin \"ajustar a la página\") y comprobar que la barra mide 50 mm.\n"
           "Recortar la tapa que corresponde, calzar los círculos de las esquinas sobre los tornillos,\n"
           "pegar con cinta y marcar cada cruz con un punzón. Rojo: lo que se perfora.\n"
           "Punteado: el módulo por dentro, con el extremo de los pads (+ −) hacia el USB-C.",
           fill="black", font=F(3), spacing=int(1.2 * MM))
    d.line([(15 * MM, 47 * MM), (65 * MM, 47 * MM)], fill="black", width=6)
    for x in (15, 65):
        d.line([(x * MM, 45 * MM), (x * MM, 49 * MM)], fill="black", width=6)
    d.text((70 * MM, 47 * MM), "50 mm", fill="black", font=F(3.2, True), anchor="lm")
    d.text((15 * MM, 60 * MM), "A) LiPo en el lado lejano: indicador en el lado cercano", fill="black", font=F(3.6, True))
    tapa(d, 40, 72, indicador_cerca=True)
    d.text((15 * MM, 172 * MM), "B) LiPo en el lado cercano: indicador en el lado lejano", fill="black", font=F(3.6, True))
    tapa(d, 40, 184, indicador_cerca=False)
    salida = os.path.join(AQUI, "plantilla-indicador.pdf")
    im.save(salida, resolution=DPI)
    print("escrito:", salida)
    print(f"botón a {BOTON} mm del borde derecho; LEDs a {LEDS}; fila a {DESDE_BORDE} mm del borde libre")


if __name__ == "__main__":
    main()
