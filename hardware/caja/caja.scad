// Caja impresa (PLA) del tercer control: la forma de los controles con la cubierta de hardware/cubierta/, más una textura de agarre.
// Diseño: docs/superpowers/specs/2026-12-03-caja-tercer-control-design.md
//
// Reusa la forma exterior, los ejes y las aberturas de cubierta.scad: x = 0 donde la cubierta tiene la cara de la
// IP65 del lado del USB-C, +y = lado cercano mirando desde arriba con el USB-C a la derecha, z = 0 en el piso interior.
//
// Uso: openscad -D 'parte="prueba_switch"' -o prueba_switch.stl caja.scad
//   parte: base | tapa | conjunto | prueba_switch | prueba_cuna | prueba_encaje_base | prueba_encaje_tapa

include <../cubierta/cubierta.scad>
pieza = "ninguna";   // apaga el selector de la cubierta
parte = "conjunto";

// TP4056 (≈ 28 × 17,3, típico; sin medir): borde delantero contra la pared, USB-C en (usb_y; usb_z)
tp_largo     = 28;
tp_ancho     = 17.3;
tp_placa     = 1.2;
tp_usb_z     = 2.6;    // centro del USB-C sobre la cara de abajo de la placa
tp_holgura   = 0.15;   // por lado
tp_riel      = 1.2;    // rieles bajo los bordes largos, lejos de los pads de las puntas
tp_riel_hueco = 4;
tp_guia      = 1.2;    // guías a los costados y topes atrás
tp_tope      = 1.5;

// Switch: la pared del frente sube a sw_pared alrededor del switch; M2 × 8 desde afuera y tuerca por dentro
sw_pared        = 4;
sw_placa_ancho  = 24;
sw_placa_alto   = 9;
sw_ranura_ancho = 13;     // perilla ~4 + 7 de recorrido, corrida hasta ±0,5 (casi la ventana de afuera)
sw_ranura_alto  = 5.2;    // perilla ~3,7 ± 0,4
sw_tornillo_sep = 16;
sw_m2_d         = 2.6;    // pasante y en gota: horizontal sale más chico al imprimirlo (03-12: un Ø 1,6 no dejaba entrar el M2)
sw_rebaje_ancho = 22.4;   // rebaje del frente con la ventana y las 2 cabezas (Ø 3,8) al ras
sw_rebaje_alto  = 6.4;
sw_rebaje_hondo = 1.6;    // cabezas de hasta 1,6 mm

// Cierre por encaje: repisa por dentro de la base, reborde que sube dentro de la tapa con una cuenta al centro de cada
// costado largo (las esquinas no flexionan) y canaleta en la tapa
repisa_ancho    = 1.8;    // apoya el reborde de 1,4 + 0,3 de juego
repisa_alto     = 3.5;
reborde_juego   = 0.3;
// 09-12, reforzado (con 0,3 de apriete y cara a 45° la tapa se soltaba tras varias aperturas): apriete 0,6, cara que
// retiene a 30° de la horizontal, reborde de 1,4 × 10 (~1,3 % de deformación en la raíz) y cuenta de 50 mm
reborde_espesor = 1.4;
reborde_alto    = 10;
encaje_apriete  = 0.6;    // la cuenta sale juego + apriete; se afina con prueba_encaje de a 0,1
cuenta_largo    = 50;
cuenta_z0       = 28.3;   // la cara que retiene cruza aquí la cara del reborde; arriba, 2,2 mm de rampa de entrada
cuenta_cara     = 30;     // ángulo de la cara que retiene, desde la horizontal (45 = la de antes)
muesca_largo    = 12;     // para abrir con una moneda
muesca_hondo    = 1;
muesca_z0       = 19;

// Perma-Proto quarter (43,5 × 51 medida, lado largo a lo ancho como en los otros controles): cuna que la ubica por el
// borde (la separación de sus agujeros no es confiable) y 2 trabas a presión al medio de los costados largos
pp_x          = 38.5;    // centro, como en la IP65
pp_largo      = 43.5;    // en x
pp_ancho      = 51;      // en y
pp_espesor    = 1.6;
pp_z          = 11;      // cara de abajo: 4,4 mm sobre lo más alto del TP4056, para sus cables
pp_juego      = 0.3;     // por lado, con el borde
esq_espesor   = 1.6;     // escuadras de las esquinas
esq_brazo     = 5;
esq_apoyo     = 3;       // apoyo bajo la esquina
esq_sobre     = 1;       // sobre la cara de arriba de la placa
traba_espesor = 1.2;     // poste que se abre al bajar la placa (~0,9 % de deformación en la raíz)
traba_ancho   = 6;
traba_diente  = 0.8;     // desde el borde del bolsillo: 0,5 sobre la placa
traba_z       = pp_z + pp_espesor;   // cara de abajo del diente; se sube o baja para afinar el apriete

// Tapa: el exterior de la cubierta sin los agujeros de las esquinas, el indicador bajo un bloque y la LiPo al techo
ind_bloque     = 2.5;    // chip de 1,5 y botón a 6 mm de la placa: la punta queda en 38,5 − bloque = 0,4 bajo la cara
ind_x0         = 18.5;   // módulo de 44 × 9 (pads a 11 mm antes del botón) + 1 por lado
ind_x1         = 64.5;
ind_ancho      = 11;
ind_boton_d    = 3.5;    // como la tapa IP65 perforada con la plantilla
ind_leds_x0    = 45.3;
ind_leds_x1    = 63.3;
ind_leds_ancho = 4.5;
lipo           = [43, 25, 8];
lipo_x         = 41.5;
lipo_y         = 13.5;   // y 1–26: ≥ 2 mm del reborde flexionado y lejos del indicador
lipo_juego     = 0.5;
lipo_marco     = 1.5;    // escuadras en las esquinas (abiertas al medio de cada lado, para los cables)
lipo_brazo     = 6;


// Textura de agarre (03-12, "más vistoso"): ranuras en V inclinadas en los costados largos, de la base a la tapa
// pasando por la junta, fuera de las esquinas redondeadas y de los biseles
textura        = true;
textura_paso   = 3.5;    // entre ranuras, perpendicular a ellas
textura_hondo  = 0.6;    // V de 90°: boca de 1,2
textura_angulo = 30;     // desde la vertical
textura_largo  = 62;     // franja centrada en el exterior: x 12–74
textura_z0     = -1.0;   // sobre el bisel de abajo
textura_z1     = 33.5;   // bajo el bisel de arriba
textura_zc     = 16;     // altura donde una ranura cae en el centro de la franja

tp_x0 = -holgura;                          // borde delantero de la placa del TP4056
tp_z0 = usb_z - tp_usb_z;                  // cara de abajo de la placa
sw_x1 = -(holgura + pared) + sw_pared;     // cara interior de la placa del switch

// Repisa por dentro, cerca de la junta (con bisel abajo para imprimir sin soporte), y reborde sobre la junta
module repisa_y_reborde() {
    z1 = base_alto - repisa_alto;
    difference() {
        translate([0, 0, z1 - repisa_ancho]) linear_extrude(repisa_alto + repisa_ancho) contorno_int();
        hull() {
            translate([0, 0, z1 - repisa_ancho - 0.01]) linear_extrude(0.01) contorno_int();
            translate([0, 0, z1]) linear_extrude(repisa_alto + 1) offset(r = -repisa_ancho) contorno_int();
        }
    }
    translate([0, 0, base_alto - 0.01]) linear_extrude(reborde_alto + 0.01) difference() {
        offset(r = -reborde_juego) contorno_int();
        offset(r = -(reborde_juego + reborde_espesor)) contorno_int();
    }
}

// Perfil de la cuenta en (u, z), u hacia afuera desde la cara del reborde: cara de abajo (la que retiene) a cuenta_cara
// de la horizontal por (0, cuenta_z0) y rampa hasta el borde de arriba; con extra > 0 sale agrandada (la canaleta)
module perfil_cuenta(extra, alto = true) {
    p = reborde_juego + encaje_apriete;
    t = tan(cuenta_cara);
    z1 = base_alto + reborde_alto;
    offset(delta = extra) polygon(alto ? [[-0.5, cuenta_z0 - 0.5 * t], [p, cuenta_z0 + p * t], [0, z1], [-0.5, z1]]
                                       : [[-0.5, cuenta_z0 - 0.5 * t], [0, cuenta_z0], [0, z1], [-0.5, z1]]);
}

// Cuentas en los 2 costados largos, centradas en el reborde, con las puntas en rampa a 45° en planta
module cuentas(extra = 0) {
    p = reborde_juego + encaje_apriete;
    y0 = caja_ancho / 2 + holgura - reborde_juego;   // cara exterior del reborde
    x0 = caja_largo / 2 - cuenta_largo / 2;
    x1 = caja_largo / 2 + cuenta_largo / 2;
    // perfil (u, z) en x = x: u → +y desde y0
    module tajada(x, alto) translate([x, y0, 0]) rotate([90, 0, 90]) linear_extrude(0.01) perfil_cuenta(extra, alto);
    for (sy = [-1, 1]) mirror([0, sy < 0 ? 1 : 0, 0]) hull() {
        tajada(x0 + p, true);
        tajada(x1 - p, true);
        tajada(x0 - extra, false);
        tajada(x1 + extra, false);
    }
}

// Muesca al centro de cada costado largo, en el borde de la base bajo la junta
module muescas() {
    xc = (x_ext0 + x_ext1) / 2;
    for (sy = [-1, 1]) translate([xc - muesca_largo / 2, sy > 0 ? y_ext - muesca_hondo : -y_ext - 1, muesca_z0])
        cube([muesca_largo, muesca_hondo + 1, base_alto - muesca_z0 + 1]);
}

// Pared del frente de sw_pared alrededor del switch, con bisel abajo
module placa_switch() {
    x0 = -holgura;
    hull() {
        translate([x0, switch_y - sw_placa_ancho / 2, switch_z - sw_placa_alto / 2]) cube([sw_x1 - x0, sw_placa_ancho, sw_placa_alto]);
        translate([x0, switch_y - sw_placa_ancho / 2, switch_z - sw_placa_alto / 2 - (sw_x1 - x0)]) cube([0.01, sw_placa_ancho, 0.01]);
    }
}

// Círculo con punta a 45° hacia +z (en el plano (y, z) de en_frente()): se imprime de pie sin colgar el techo
module gota(d) {
    hull() {
        circle(d = d, $fn = 24);
        translate([0, d / 2 * sqrt(2)]) square(0.01, center = true);
    }
}

module huecos_switch() {
    e = holgura + pared;
    // ranura de la perilla a través de la placa (la ventana estética la corta abertura())
    en_frente() translate([switch_y, switch_z, -sw_x1 - 1]) linear_extrude(sw_x1 + e + 2)
        rect_redondeado(sw_ranura_ancho, sw_ranura_alto, 1);
    for (s = [-1, 1])
        en_frente() translate([switch_y + s * sw_tornillo_sep / 2, switch_z, -sw_x1 - 1]) linear_extrude(sw_x1 + e + 2)
            gota(sw_m2_d);
    // rebaje del frente, con bisel en la boca como las aberturas
    en_frente() translate([switch_y, switch_z, 0]) {
        translate([0, 0, e - sw_rebaje_hondo]) linear_extrude(sw_rebaje_hondo + 1)
            rect_redondeado(sw_rebaje_ancho, sw_rebaje_alto, 1.5);
        hull() {
            translate([0, 0, e - bisel_abertura]) linear_extrude(0.01) rect_redondeado(sw_rebaje_ancho, sw_rebaje_alto, 1.5);
            translate([0, 0, e]) linear_extrude(1) offset(r = bisel_abertura) rect_redondeado(sw_rebaje_ancho, sw_rebaje_alto, 1.5);
        }
    }
}

// Cuna del TP4056: rieles bajo los bordes largos, guías a los costados y topes en las esquinas de atrás
module cuna_tp4056() {
    a = tp_ancho / 2;
    for (s = [-1, 1]) {
        // riel
        translate([tp_x0 + tp_riel_hueco, usb_y + s * (a - tp_riel / 2) - tp_riel / 2, 0])
            cube([tp_largo - 2 * tp_riel_hueco, tp_riel, tp_z0]);
        // guía
        translate([tp_x0 + tp_riel_hueco, usb_y + s * (a + tp_holgura + tp_guia / 2) - tp_guia / 2, 0])
            cube([tp_largo - 2 * tp_riel_hueco, tp_guia, tp_z0 + tp_placa + 0.6]);
        // tope atrás, en la esquina
        translate([tp_x0 + tp_largo + tp_holgura, usb_y + s * (a - 1) - (s > 0 ? 0 : tp_guia + 2), 0])
            cube([tp_tope, tp_guia + 2, tp_z0 + tp_placa + 0.6]);
    }
}

// Cuna de la Perma-Proto: escuadras con apoyo en las esquinas y 2 trabas con diente al medio de los costados largos
module cuna_perma() {
    bx = (pp_largo + 2 * pp_juego) / 2;   // medio bolsillo
    by = (pp_ancho + 2 * pp_juego) / 2;
    alto = traba_z + esq_sobre;
    for (sx = [-1, 1], sy = [-1, 1]) translate([pp_x + sx * bx, sy * by, 0]) mirror([sx < 0 ? 1 : 0, 0, 0]) mirror([0, sy < 0 ? 1 : 0, 0]) {
        // escuadra por fuera del bolsillo, brazos hacia adentro desde la esquina
        translate([0, esq_espesor - esq_brazo, 0]) cube([esq_espesor, esq_brazo, alto]);
        translate([esq_espesor - esq_brazo, 0, 0]) cube([esq_brazo, esq_espesor, alto]);
        translate([-esq_apoyo, -esq_apoyo, 0]) cube([esq_apoyo + 0.01, esq_apoyo + 0.01, pp_z]);
    }
    for (sy = [-1, 1]) translate([pp_x, sy * by, 0]) mirror([0, sy < 0 ? 1 : 0, 0]) {
        translate([-traba_ancho / 2, 0, 0]) cube([traba_ancho, traba_espesor, traba_z + 1.5]);
        // diente: cara de abajo plana en traba_z, punta de 0,2 y rampa a 45° hasta el poste
        translate([traba_ancho / 2, 0, 0]) rotate([0, -90, 0]) linear_extrude(traba_ancho)
            polygon([[traba_z, 0.01], [traba_z, -traba_diente], [traba_z + 0.2, -traba_diente], [traba_z + 0.2 + traba_diente, 0.01]]);
    }
}

// Base: de z = −piso a la junta, abierta arriba
module caja_base() {
    difference() {
        union() {
            difference() {
                exterior(-piso, base_alto, bisel_abajo, bisel_junta);
                linear_extrude(base_alto + 1) contorno_int();
            }
            repisa_y_reborde();
            placa_switch();
            cuna_tp4056();
            cuentas();
            cuna_perma();
        }
        abertura(usb_y, usb_z, usb_ancho, usb_alto, usb_radio);
        abertura(switch_y, switch_z, switch_ancho, switch_alto, switch_radio);
        huecos_switch();
        muescas();
        if (pulgar) cuenca_pulgar();
        if (textura) textura_agarre();
    }
}

// Piezas de prueba, en el marco del conjunto
module prueba_switch() intersection() {   // frente: USB-C, switch, rebaje y cabezas M2
    caja_base();
    translate([-10, -40, -piso - 1]) cube([10 + 12, 80, 40]);
}
module prueba_cuna() intersection() {     // piso con la cuna de la Perma-Proto, sin paredes
    caja_base();
    translate([13, -(caja_ancho / 2 + holgura), -piso - 1]) cube([64 - 13, caja_ancho + 2 * holgura, piso + 1 + 14]);
}
module prueba_encaje_base() intersection() {   // anillo de la base sobre las trabas: repisa, reborde y cuentas
    caja_base();
    translate([-10, -40, 15]) cube([110, 80, 20]);
}
module prueba_encaje_tapa() intersection() {   // anillo de la tapa con la canaleta, bajo el bloque del indicador
    caja_tapa();
    translate([-10, -40, base_alto - 1]) cube([110, 80, 31 - base_alto + 1]);
}

// Ranuras de la textura de agarre en los 2 costados largos (se restan de la base y de la tapa)
module textura_agarre() {
    xc = (x_ext0 + x_ext1) / 2;
    s = textura_paso / cos(textura_angulo);   // paso a lo largo de x
    n = ceil((textura_largo / 2 + (textura_z1 - textura_z0) * tan(textura_angulo)) / s);
    h = textura_hondo;
    for (sy = [-1, 1]) mirror([0, sy < 0 ? 1 : 0, 0]) intersection() {
        translate([xc - textura_largo / 2, y_ext - h - 0.1, textura_z0]) cube([textura_largo, h + 2, textura_z1 - textura_z0]);
        for (k = [-n : n]) translate([xc + k * s, y_ext, textura_zc]) rotate([0, textura_angulo, 0])
            linear_extrude(2 * (textura_z1 - textura_z0), center = true) polygon([[-h - 1, 1], [h + 1, 1], [0, -h]]);
    }
}

// Escuadras que ubican la LiPo bajo el techo, una por esquina
module escuadras_lipo() {
    bx = lipo[0] / 2 + lipo_juego;
    by = lipo[1] / 2 + lipo_juego;
    for (sx = [-1, 1], sy = [-1, 1])
        translate([lipo_x + sx * bx, lipo_y + sy * by, z_techo - lipo_marco]) mirror([sx < 0 ? 1 : 0, 0, 0]) mirror([0, sy < 0 ? 1 : 0, 0]) {
            translate([0, 1 - lipo_brazo, 0]) cube([1, lipo_brazo, lipo_marco + 0.01]);
            translate([1 - lipo_brazo, 0, 0]) cube([lipo_brazo, 1, lipo_marco + 0.01]);
        }
}

// Tapa en su lugar sobre la base: de la junta a la cara de arriba, hueca hasta z_techo, con la canaleta del encaje
module caja_tapa() {
    cara = z_techo + techo;
    difference() {
        union() {
            difference() {
                exterior(base_alto, cara, bisel_junta, bisel_arriba);
                translate([0, 0, base_alto - 1]) linear_extrude(z_techo - base_alto + 1) contorno_int();
            }
            translate([ind_x0, indicador_y - ind_ancho / 2, z_techo - ind_bloque]) cube([ind_x1 - ind_x0, ind_ancho, ind_bloque + 0.01]);
            escuadras_lipo();
        }
        // botón: agujero en el bloque y, en el techo, la cuenca cónica de la cubierta
        translate([boton_x, indicador_y, z_techo - ind_bloque - 1]) cylinder(d = ind_boton_d, h = ind_bloque + 1.02);
        translate([boton_x, indicador_y, z_techo])
            cylinder(d1 = boton_d, d2 = boton_boca + (boton_boca - boton_d) / techo, h = techo + 1);
        // LEDs: ranura de la plantilla en el bloque y la de la cubierta en el techo
        translate([0, 0, z_techo - ind_bloque - 1]) linear_extrude(ind_bloque + 1.02) hull()
            for (x = [ind_leds_x0 + ind_leds_ancho / 2, ind_leds_x1 - ind_leds_ancho / 2]) translate([x, indicador_y]) circle(d = ind_leds_ancho);
        corte_arriba(cara, techo + 0.01) ranura_leds();
        if (bateria) translate([0, 0, cara - grabado_hondo]) linear_extrude(1) icono_bateria();
        if (rayo) translate([0, 0, cara - rayo_hondo]) linear_extrude(1) rayo_2d();
        cuentas(0.1);
        if (textura) textura_agarre();
    }
}

// Cada pieza en su orientación de impresión, apoyada en z = 0
if (parte == "base") mostrar() translate([0, 0, piso]) caja_base();
if (parte == "prueba_switch") mostrar() translate([0, 0, piso]) prueba_switch();
if (parte == "prueba_cuna") mostrar() translate([0, 0, piso]) prueba_cuna();
if (parte == "prueba_encaje_base") mostrar() translate([0, 0, -15]) prueba_encaje_base();
if (parte == "prueba_encaje_tapa") mostrar() translate([0, 0, 31]) rotate([180, 0, 0]) prueba_encaje_tapa();   // boca abajo, como la tapa
if (parte == "tapa") mostrar() translate([0, 0, z_techo + techo]) rotate([180, 0, 0]) caja_tapa();
if (parte == "conjunto") mostrar() { caja_base(); caja_tapa(); }
