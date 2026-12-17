// Cubierta impresa (PLA negro) sobre la caja IP65 CP-180352 del control.
// Diseño: docs/superpowers/specs/2026-11-24-cubierta-estetica-design.md (forma, aberturas, indicador)
// y 2026-11-20-cubierta-ip65-design.md (piezas, tapones y sujeción, que no cambian).
//
// Ejes del conjunto: x a lo largo (x = 0 en la cara exterior de la pared del USB-C, la caja llega
// a x = 83); y a lo ancho, centrado (+y = izquierda mirando esa pared desde afuera con la tapa
// arriba, o sea el lado cercano mirando desde arriba con el USB-C a la derecha); z = 0 en el fondo
// exterior de la IP65, junta en z = base_alto.
//
// Uso: openscad -D 'pieza="funda"' -D 'sujecion="pegada"' -o funda.stl cubierta.scad
//   pieza: funda | tapa | frente | anillo | tapones (solo con tornillos) | conjunto
//   sujecion: tornillos | pegada

pieza = "conjunto";
sujecion = "tornillos";   // "tornillos": las cabezas aprietan las piezas; "pegada": van pegadas a la caja

// Caja IP65 (medida)
caja_largo = 83;
caja_ancho = 58;
base_alto  = 20.5;   // del fondo a la junta
tapa_alto  = 13.5;   // 02-12: caja cerrada 34 mm (antes se suponía 13)

// Cubierta
holgura      = 0.3;  // por lado; se ajusta con el anillo de prueba
pared        = 2.4;  // pared del USB-C (6 pasadas de 0,4): fija la hondura de las aberturas
pared_lados  = 4.4;  // costados largos: con 4,4 caben esquinas de r 9 con 1,7 mm de PLA
pared_pulgar = 5.5;  // extremo opuesto al USB-C, donde va el pulgar
piso         = 2.4;  // piso de la funda
techo        = 2.4;  // techo de la cubierta de la tapa
radio_int    = 2;    // menor que el de la caja, para no tocar sus esquinas
radio_ext    = 9;
margen_junta = 0.5;  // cada pieza termina antes de la junta (0,8 hasta el prototipo del 02-12)

// Cuenca del pulgar en el extremo opuesto al USB-C, toda en la funda
pulgar       = true;
pulgar_ancho = 28;
pulgar_alto  = 14;
pulgar_z     = 10;
pulgar_hondo = 1.8;

// Biseles a 45°
bisel_arriba   = 2.4;   // bajo los dedos; con más, el rebaje de los tornillos llega al bisel
bisel_abajo    = 0.8;   // deja 0,4 mm de cara bajo la abertura del USB-C
bisel_junta    = 0.6;   // con el margen de la junta forman una ranura en V
bisel_abertura = 0.4;

// Frente (pared x = 0). Posiciones medidas en la caja con el prototipo (02-12, regla y foto; antes eran de una
// foto). Si otra caja las tiene corridas, se ve con la pieza "frente" y se cambian aquí.
usb_y          = 0.2;    // centro del USB-C
usb_z          = 6.0;
usb_ancho      = 16;     // goma de 13 × 8 con el USB-C corrido ±1 a lo ancho y ±0,4 en alto
usb_alto       = 9.6;
usb_radio      = 3;
switch_y       = 1.2;    // centro de la perilla (~4 mm de ancho, 7 de recorrido, ~3,7 de alto)
switch_z       = 15.6;
switch_ancho   = 13.6;
switch_alto    = 5.2;
switch_radio   = 1.0;
m2_y           = 1.2;    // entre las 2 cabezas M2 del switch (16 mm entre centros, Ø 3,8), a la altura de la perilla
m2_z           = 15.6;
bolsillo_ancho = 22.4;   // las esconde por dentro de la pared, corridas hasta ±1
bolsillo_alto  = 6.4;
bolsillo_hondo = 2;      // desde la cara de la caja: cabezas de hasta 1,6 mm

// Tornillos de los separadores, en el fondo
fondo_tornillo_x   = 38;   // desde la pared del USB-C
fondo_tornillo_sep = 37;   // entre centros, a lo ancho
fondo_agujero_d    = 9;    // cabezas de Ø 6

// Tornillos de las esquinas: los de la tapa y los de abajo van en los mismos postes. Con tornillos,
// sus cabezas aprietan la cubierta y la funda mediante tapones que llenan los rebajes de la caja.
tapa_tornillo_sep_x = 72.5;   // entre centros
tapa_tornillo_sep_y = 46.5;
tapa_agujero_d      = 8;      // pegada: paso del destornillador a los tornillos de la tapa
tornillo_agujero_d  = 3.8;    // rosca de ~3–3,5 mm
cabeza_d            = 7.4;    // rebaje de la cabeza (Ø 6)
bajo_cabeza         = 1.2;    // PLA bajo la cabeza, como en la cubierta delgada: sirven los mismos tornillos
tapon_d             = 5.6;    // menor que la cabeza (Ø 6), que entra en el rebaje
tapon_tapa_alto     = 1.8;    // rebaje de la tapa ~2 mm
tapon_fondo_alto    = 2.3;    // rebaje del fondo ~2,5 mm

// Indicador de carga, en el lado lejano (opción B de entrega/plantilla-indicador.pdf, ya perforada)
indicador     = true;
indicador_y   = -17;   // 12 mm del borde largo
boton_x       = 30.5;
boton_d       = 7.2;   // abajo, contra la tapa: botón de Ø 2,5 corrido hasta ±1,5
boton_boca    = 12;    // en la cara: cuenca cónica para que baje la yema del dedo (02-12; antes Ø 6 recto)
leds_x0       = 47.5;  // primer y último LED
leds_x1       = 61;
leds_ancho    = 6;     // LEDs de Ø 3,5 corridos hasta ±1
bateria       = true;  // ícono de batería grabado alrededor de los LEDs
bateria_sep   = 1.4;
bateria_linea = 0.8;
grabado_hondo = 0.6;

// Rayo grabado en el techo
rayo        = true;
rayo_x      = 41.5;
rayo_y      = 8.5;
rayo_escala = 1.6;   // 10 × 16 → 16 × 25,6 mm
rayo_hondo  = 0.8;

frente_largo = 10;    // pieza de prueba: pared del USB-C, esquinas y tapones delanteros
anillo_alto  = 5;
placa_alto   = 1.2;   // marco de la placa de tapones

color_pieza = [0.26, 0.26, 0.28];   // PLA negro, aclarado para que se lean los relieves en las vistas
vista = false;   // probar.py lo activa en las imágenes: marca el fondo de los grabados (no va en las STL)
$fn = 64;

tornillos = sujecion == "tornillos";
z_techo = base_alto + tapa_alto;   // techo de la tapa de la caja
x_ext0 = -(holgura + pared);                       // contorno exterior, en el marco del conjunto
x_ext1 = caja_largo + holgura + pared_pulgar;
y_ext  = caja_ancho / 2 + holgura + pared_lados;

module rect_redondeado(largo, ancho, r) {
    offset(r = r) square([largo - 2 * r, ancho - 2 * r], center = true);
}

// Contornos en el marco del conjunto: el exterior no es simétrico en x (pared del pulgar más gruesa)
module contorno_ext() {
    translate([(x_ext0 + x_ext1) / 2, 0]) rect_redondeado(x_ext1 - x_ext0, 2 * y_ext, radio_ext);
}

module contorno_int() {
    translate([caja_largo / 2, 0]) rect_redondeado(caja_largo + 2 * holgura, caja_ancho + 2 * holgura, radio_int);
}

// Contorno exterior macizo de z0 a z1, con biseles b0 abajo y b1 arriba
module exterior(z0, z1, b0, b1) {
    hull() {
        translate([0, 0, z0]) linear_extrude(0.01) offset(r = -b0) contorno_ext();
        translate([0, 0, z0 + b0]) linear_extrude(z1 - z0 - b0 - b1) contorno_ext();
        translate([0, 0, z1 - 0.01]) linear_extrude(0.01) offset(r = -b1) contorno_ext();
    }
}

module en_esquinas() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([caja_largo / 2 + sx * tapa_tornillo_sep_x / 2, sy * tapa_tornillo_sep_y / 2, 0]) children();
}

// Forma 2D en (y, z) sobre la pared x = 0, extruida desde x = 0 hacia afuera (−x)
module en_frente() multmatrix([[0, 0, -1, 0], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]]) children();

// Abertura pasante en la pared x = 0, con bisel en la cara exterior
module abertura(y, z, ancho, alto, r) {
    e = holgura + pared;
    en_frente() translate([y, z, 0]) {
        linear_extrude(e + 1) rect_redondeado(ancho, alto, r);
        hull() {
            translate([0, 0, e - bisel_abertura]) linear_extrude(0.01) rect_redondeado(ancho, alto, r);
            translate([0, 0, e]) linear_extrude(1) offset(r = bisel_abertura) rect_redondeado(ancho, alto, r);
        }
    }
}

// Agujero redondo que baja desde la cara z = zc, de hondura h, con bisel en la boca
module agujero_arriba(d, zc, h) {
    translate([0, 0, zc - h]) cylinder(d = d, h = h + 1);
    translate([0, 0, zc - bisel_abertura]) cylinder(d1 = d, d2 = d + 2 * (bisel_abertura + 1), h = bisel_abertura + 1);
}

// Lo mismo, subiendo desde la cara z = zc
module agujero_abajo(d, zc, h) mirror([0, 0, 1]) agujero_arriba(d, -zc, h);

// Corte de una forma 2D convexa desde la cara z = zc hacia abajo, con bisel en la boca
module corte_arriba(zc, h) {
    translate([0, 0, zc - h]) linear_extrude(h + 1) children();
    hull() {
        translate([0, 0, zc - bisel_abertura]) linear_extrude(0.01) children();
        translate([0, 0, zc]) linear_extrude(1) offset(r = bisel_abertura) children();
    }
}

// Tapón que llena el rebaje de una cabeza, desde z = 0 hacia arriba, con el agujero del tornillo
module tapon(alto) {
    difference() {
        cylinder(d = tapon_d, h = alto);
        translate([0, 0, -1]) cylinder(d = tornillo_agujero_d, h = alto + 2);
    }
}

module ranura_leds() {
    hull() for (x = [leds_x0, leds_x1]) translate([x, indicador_y]) circle(d = leds_ancho);
}

// Contorno de batería alrededor de la ranura, con el borne en el extremo lejano del USB-C
module icono_bateria() {
    largo = leds_x1 - leds_x0 + leds_ancho + 2 * bateria_sep;
    ancho = leds_ancho + 2 * bateria_sep;
    translate([(leds_x0 + leds_x1) / 2, indicador_y]) {
        difference() {
            rect_redondeado(largo + 2 * bateria_linea, ancho + 2 * bateria_linea, 1.6);
            rect_redondeado(largo, ancho, 0.8);
        }
        translate([largo / 2 + bateria_linea - 0.01, -2]) square([1.4, 4]);
    }
}

// Rayo de 10 × 16 unidades: derecho mirando desde arriba con el USB-C a la derecha (u → −x, v → −y)
module rayo_2d() {
    translate([rayo_x, rayo_y]) scale(rayo_escala) rotate(180) translate([-5, -8])
        polygon([[4, 16], [9.5, 16], [6, 9.5], [9, 9.5], [2, 0], [4, 7], [1, 7]]);
}

// Cuenca del pulgar: elipsoide que entra pulgar_hondo en la cara x = x_ext1 y deja una boca de
// pulgar_ancho × pulgar_alto. Con a = 6 el borde de arriba queda a ~32° de la vertical (sin soportes).
module cuenca_pulgar() {
    a = 6;
    k = sqrt(1 - pow((a - pulgar_hondo) / a, 2));
    translate([x_ext1 + a - pulgar_hondo, 0, pulgar_z])
        scale([a, pulgar_ancho / 2 / k, pulgar_alto / 2 / k]) sphere(r = 1, $fn = 96);
}

// Funda de la base, abierta arriba; el piso va de z = −piso a 0
module funda_base() {
    alto = base_alto - margen_junta;
    difference() {
        union() {
            difference() {
                exterior(-piso, alto, bisel_abajo, bisel_junta);
                linear_extrude(alto + 1) contorno_int();
            }
            if (tornillos) en_esquinas() tapon(tapon_fondo_alto);
        }
        if (tornillos) en_esquinas() {
            translate([0, 0, -piso - 1]) cylinder(d = tornillo_agujero_d, h = piso + 2);
            agujero_abajo(cabeza_d, -piso, piso - bajo_cabeza);
        }
        for (s = [-1, 1])
            translate([fondo_tornillo_x, s * fondo_tornillo_sep / 2, 0]) agujero_abajo(fondo_agujero_d, -piso, piso + 1);
        abertura(usb_y, usb_z, usb_ancho, usb_alto, usb_radio);
        abertura(switch_y, switch_z, switch_ancho, switch_alto, switch_radio);
        en_frente() translate([m2_y, m2_z, -0.01])
            linear_extrude(bolsillo_hondo + 0.01) rect_redondeado(bolsillo_ancho, bolsillo_alto, 1.5);
        if (pulgar) cuenca_pulgar();
    }
}

// Cubierta de la tapa, en su lugar sobre la caja; techo de z = z_techo hacia arriba
module cubierta_tapa() {
    z0 = base_alto + margen_junta;
    cara = z_techo + techo;
    difference() {
        union() {
            difference() {
                exterior(z0, cara, bisel_junta, bisel_arriba);
                translate([0, 0, z0 - 1]) linear_extrude(z_techo - z0 + 1) contorno_int();
            }
            if (tornillos) en_esquinas() translate([0, 0, z_techo - tapon_tapa_alto]) tapon(tapon_tapa_alto);
        }
        en_esquinas() {
            if (tornillos) {
                translate([0, 0, z_techo - 1]) cylinder(d = tornillo_agujero_d, h = techo + 2);
                agujero_arriba(cabeza_d, cara, techo - bajo_cabeza);
            } else agujero_arriba(tapa_agujero_d, cara, techo + 1);
        }
        if (indicador) {
            translate([boton_x, indicador_y, cara - techo - 1]) cylinder(d = boton_d, h = techo + 2);
            // cono de boton_d (abajo) a boton_boca (en la cara), prolongado 1 mm sobre la cara
            translate([boton_x, indicador_y, cara - techo])
                cylinder(d1 = boton_d, d2 = boton_boca + (boton_boca - boton_d) / techo, h = techo + 1);
            corte_arriba(cara, techo + 1) ranura_leds();
            if (bateria) translate([0, 0, cara - grabado_hondo]) linear_extrude(1) icono_bateria();
        }
        if (rayo) translate([0, 0, cara - rayo_hondo]) linear_extrude(1) rayo_2d();
    }
}

// Pieza de prueba: el frente de la funda, para ver en cada caja el USB-C, el switch y las cabezas M2
module frente_prueba() {
    intersection() {
        funda_base();
        translate([-10, -40, -piso - 1]) cube([10 + frente_largo, 80, base_alto + piso + 2]);
    }
}

// Tramo de la pared de la funda, para probar el ajuste en la base y en la tapa
module anillo_prueba() {
    linear_extrude(anillo_alto) difference() {
        contorno_ext();
        contorno_int();
    }
}

// Placa de prueba de los tapones: se prueba en la tapa y en el fondo antes de imprimir las piezas
module placa_tapones() {
    difference() {
        union() {
            linear_extrude(placa_alto) difference() {
                contorno_ext();
                translate([caja_largo / 2, 0]) rect_redondeado(caja_largo - 20, caja_ancho - 20, 3);
            }
            en_esquinas() translate([0, 0, placa_alto]) tapon(min(tapon_tapa_alto, tapon_fondo_alto));
        }
        en_esquinas() translate([0, 0, -1]) cylinder(d = tornillo_agujero_d, h = placa_alto + 2);
    }
}

// Caja IP65 de referencia (vista y pruebas). Radio de 3 mm (no medido, la foto da ~3,5): mayor que
// radio_int a propósito.
module caja_ref(z0, z1) {
    translate([caja_largo / 2, 0, z0]) linear_extrude(z1 - z0) rect_redondeado(caja_largo, caja_ancho, 3);
}

// Caja con el USB-C, la ranura y las cabezas M2 donde las muestra la foto (solo para mirar)
module caja_vista() {
    color("white", 0.5) caja_ref(0, base_alto + tapa_alto);
    color("black") {
        translate([-0.2, usb_y - 4.95, usb_z - 2.5]) cube([0.3, 9.9, 5]);              // USB-C
        translate([-0.2, switch_y - 5.5, switch_z - 1.85]) cube([0.3, 11, 3.7]);      // recorrido de la perilla
        for (y = [m2_y - 8, m2_y + 8])
            translate([0, y, m2_z]) rotate([0, -90, 0]) cylinder(d = 3.8, h = 1.5);   // cabezas M2
        for (s = [-1, 1])
            translate([fondo_tornillo_x, s * fondo_tornillo_sep / 2, -2]) cylinder(d = 6, h = 2);
    }
}

// Color y render() solo cambian la vista previa: así las vistas salen negras y sin caras de corte
module mostrar() color(color_pieza) render() children();

// Fondo de los grabados, más claro: impreso sale liso y el techo sale con la textura de la cama
module fondo_grabados() {
    cara = z_techo + techo;
    color([0.5, 0.5, 0.53]) {
        if (rayo) translate([0, 0, cara - rayo_hondo + 0.02]) linear_extrude(0.02) rayo_2d();
        if (indicador && bateria) translate([0, 0, cara - grabado_hondo + 0.02]) linear_extrude(0.02) icono_bateria();
    }
}

// Cada pieza en su orientación de impresión, apoyada en z = 0
if (pieza == "funda") mostrar() translate([0, 0, piso]) funda_base();
if (pieza == "tapa") translate([0, 0, z_techo + techo]) rotate([180, 0, 0]) {
    mostrar() cubierta_tapa();
    if (vista) fondo_grabados();
}
if (pieza == "frente") mostrar() translate([0, 0, piso]) frente_prueba();
if (pieza == "anillo") mostrar() anillo_prueba();
if (pieza == "tapones") mostrar() placa_tapones();
if (pieza == "conjunto") {
    caja_vista();
    mostrar() { funda_base(); cubierta_tapa(); }
    if (vista) fondo_grabados();
}
