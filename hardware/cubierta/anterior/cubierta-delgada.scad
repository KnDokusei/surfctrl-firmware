// Cubierta impresa (PLA) sobre la caja IP65 CP-180352 del control.
// Diseño: docs/superpowers/specs/2026-11-20-cubierta-ip65-design.md
//
// Ejes del conjunto: x a lo largo (x = 0 en la cara exterior de la pared del USB-C, la caja llega
// a x = 83); y a lo ancho, centrado (+y = izquierda mirando esa pared desde afuera con la tapa
// arriba); z = 0 en el fondo exterior de la IP65, junta en z = base_alto.
//
// Uso: openscad -D 'pieza="funda"' -D 'sujecion="pegada"' -o funda.stl cubierta.scad
//   pieza: funda | tapa | anillo | tapones (solo con tornillos) | conjunto
//   sujecion: tornillos | pegada

pieza = "conjunto";
sujecion = "tornillos";   // "tornillos": las cabezas aprietan las piezas; "pegada": van pegadas a la caja

// Caja IP65 (medida)
caja_largo = 83;
caja_ancho = 58;
base_alto  = 20.5;   // del fondo a la junta
tapa_alto  = 13;

// Cubierta
holgura      = 0.3;  // por lado; se ajusta con el anillo de prueba
pared        = 1.2;  // 3 pasadas de 0,4
piso         = 1.2;  // piso de la funda y techo de la cubierta
radio_int    = 2;    // menor que el de la caja, para no tocar sus esquinas
margen_junta = 0.8;  // cada pieza termina antes de la junta

// Ventana del USB-C y del switch, en la pared x = 0, a todo el alto
ventana_ancho    = 30;
ventana_centro_y = 1.5;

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
tapon_d             = 5.6;    // menor que la cabeza (Ø 6), que entra en el rebaje
tapon_tapa_alto     = 1.8;    // rebaje de la tapa ~2 mm
tapon_fondo_alto    = 2.3;    // rebaje del fondo ~2,5 mm

// Ventana del indicador de carga (módulo de 44 × 9 mm, LEDs hacia el USB-C). La tapa se perfora
// siguiendo esta ventana: se marca su contorno y se apoya el módulo dentro.
indicador       = true;
indicador_x     = 41.5;  // centro
indicador_y     = 17;
indicador_largo = 47;
indicador_ancho = 12;
indicador_radio = 2;

anillo_alto = 5;

$fn = 64;

module rect_redondeado(largo, ancho, r) {
    offset(r = r) square([largo - 2 * r, ancho - 2 * r], center = true);
}

module contorno_ext() {
    rect_redondeado(caja_largo + 2 * (holgura + pared), caja_ancho + 2 * (holgura + pared), radio_int + pared);
}

module contorno_int() {
    rect_redondeado(caja_largo + 2 * holgura, caja_ancho + 2 * holgura, radio_int);
}

module en_esquinas() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([caja_largo / 2 + sx * tapa_tornillo_sep_x / 2, sy * tapa_tornillo_sep_y / 2, 0]) children();
}

// Tapón que llena el rebaje de una cabeza, desde z = 0 hacia arriba, con el agujero del tornillo
module tapon(alto) {
    difference() {
        cylinder(d = tapon_d, h = alto);
        translate([0, 0, -1]) cylinder(d = tornillo_agujero_d, h = alto + 2);
    }
}

// Funda de la base, abierta arriba; el piso va de z = −piso a 0
module funda_base() {
    alto = base_alto - margen_junta;
    difference() {
        union() {
            difference() {
                translate([caja_largo / 2, 0, -piso]) linear_extrude(alto + piso) contorno_ext();
                translate([caja_largo / 2, 0, 0]) linear_extrude(alto + 1) contorno_int();
            }
            if (sujecion == "tornillos") en_esquinas() tapon(tapon_fondo_alto);
        }
        if (sujecion == "tornillos")
            en_esquinas() translate([0, 0, -piso - 1]) cylinder(d = tornillo_agujero_d, h = piso + 2);
        for (s = [-1, 1])
            translate([fondo_tornillo_x, s * fondo_tornillo_sep / 2, -piso - 1])
                cylinder(d = fondo_agujero_d, h = piso + 2);
        // ventana abierta arriba y abajo: corta la pared y el borde del piso (x ≤ 0)
        translate([-10, ventana_centro_y - ventana_ancho / 2, -piso - 1])
            cube([10, ventana_ancho, base_alto + piso + 2]);
    }
}

// Cubierta de la tapa, en su lugar sobre la caja; techo de z = base_alto + tapa_alto hacia arriba
module cubierta_tapa() {
    z0 = base_alto + margen_junta;
    techo = base_alto + tapa_alto;
    difference() {
        union() {
            difference() {
                translate([caja_largo / 2, 0, z0]) linear_extrude(techo + piso - z0) contorno_ext();
                translate([caja_largo / 2, 0, z0 - 1]) linear_extrude(techo - z0 + 1) contorno_int();
            }
            if (sujecion == "tornillos") en_esquinas() translate([0, 0, techo - tapon_tapa_alto]) tapon(tapon_tapa_alto);
        }
        en_esquinas() translate([0, 0, techo - 1])
            cylinder(d = sujecion == "tornillos" ? tornillo_agujero_d : tapa_agujero_d, h = piso + 2);
        if (indicador)
            translate([indicador_x, indicador_y, techo - 1]) linear_extrude(piso + 2)
                rect_redondeado(indicador_largo, indicador_ancho, indicador_radio);
    }
}

// Tramo de la pared de la funda, para probar el ajuste en la base y en la tapa
module anillo_prueba() {
    translate([caja_largo / 2, 0, 0]) linear_extrude(anillo_alto) difference() {
        contorno_ext();
        contorno_int();
    }
}

// Placa de prueba de los tapones: se prueba en la tapa y en el fondo antes de imprimir las piezas
module placa_tapones() {
    difference() {
        union() {
            translate([caja_largo / 2, 0, 0]) linear_extrude(piso) difference() {
                contorno_ext();
                rect_redondeado(caja_largo - 20, caja_ancho - 20, 3);
            }
            en_esquinas() translate([0, 0, piso]) tapon(min(tapon_tapa_alto, tapon_fondo_alto));
        }
        en_esquinas() translate([0, 0, -1]) cylinder(d = tornillo_agujero_d, h = piso + 2);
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
        translate([-0.2, 2.6 - 4.95, 1.5]) cube([0.3, 9.9, 5]);        // USB-C
        translate([-0.2, 1.9 - 5.2, 10.7]) cube([0.3, 10.4, 6.7]);     // ranura del switch
        for (y = [2.6 - 7.9, 2.6 + 7.9])
            translate([0, y, 13.4]) rotate([0, -90, 0]) cylinder(d = 3.8, h = 1.5);   // cabezas M2
        for (s = [-1, 1])
            translate([fondo_tornillo_x, s * fondo_tornillo_sep / 2, -2]) cylinder(d = 6, h = 2);
    }
}

// Cada pieza en su orientación de impresión, apoyada en z = 0
if (pieza == "funda") translate([0, 0, piso]) funda_base();
if (pieza == "tapa") translate([0, 0, base_alto + tapa_alto + piso]) rotate([180, 0, 0]) cubierta_tapa();
if (pieza == "anillo") anillo_prueba();
if (pieza == "tapones") placa_tapones();
if (pieza == "conjunto") {
    caja_vista();
    color("SteelBlue") { funda_base(); cubierta_tapa(); }
}
