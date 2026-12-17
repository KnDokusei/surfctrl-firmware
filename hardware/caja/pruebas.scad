// Geometría de prueba para probar.py (caja del tercer control). Igual que en la cubierta: las "vacías" deben dar
// "Current top level object is empty." y las "llenas" deben exportar algo. Las piezas de afuera (TP4056, enchufe,
// perilla, tuerca, Perma-Proto) van con medidas literales, no con los parámetros que vigilan.
// Uso: openscad -D 'parte="ninguna"' -D 'prueba="choque_tp4056"' -o x.stl pruebas.scad

include <caja.scad>

prueba = "ninguna";

// TP4056 de 28 × 17,3 con placa de 1,2: borde delantero contra la pared (x = −0,3), USB-C centrado en (0,2; 6,0),
// 2,6 mm sobre la cara de abajo de la placa, sobresale 0,8 hacia adelante; componentes de hasta 2 mm sobre la placa
module tp4056_ref() {
    translate([-0.3 + 0.05, 0.2 - 17.3 / 2 + 0.05, 3.4 + 0.05]) cube([28 - 0.1, 17.3 - 0.1, 1.2 - 0.1]);   // placa
    translate([1, 0.2 - 8, 4.6]) cube([26, 16, 2]);                                                      // componentes
    translate([-1.1, 0.2 - 4.5, 6.0 - 1.6]) cube([7.5, 9, 3.2]);                                         // USB-C
}
if (prueba == "choque_tp4056") intersection() { caja_base(); tp4056_ref(); }

// Delante del frente (x < −1,15, delante del USB-C), en (y, z)
module adelante(largo) multmatrix([[0, 0, -1, -1.15], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]]) linear_extrude(largo) children();
// Goma del enchufe de 13 × 8 (r 2) corrida ±1 a lo ancho y ±0,4 en alto
if (prueba == "libre_enchufe")
    intersection() { caja_base(); adelante(15) hull() for (dy = [-1, 1], dz = [-0.4, 0.4]) translate([0.2 + dy, 6.0 + dz]) offset(r = 2) square([9, 4], center = true); }

// Perilla: ~4 mm + 7 de recorrido = 11 de ancho (±0,5) y 3,7 de alto (±0,4), desde afuera hasta la cara interior
// de la placa del switch (x = 1,25)
if (prueba == "libre_perilla")
    intersection() { caja_base(); translate([-15, 1.2 - 6, 15.6 - 2.25]) cube([15 + 1.25, 12, 4.5]); }
// M2 × 8 desde afuera: pasa un Ø 2,2 (el agujero sale más chico al imprimirlo) de lado a lado de la pared
if (prueba == "libre_m2")
    intersection() { caja_base(); for (s = [-1, 1]) translate([1.35, 1.2 + s * 8, 15.6]) rotate([0, -90, 0]) cylinder(d = 2.2, h = 4.35, $fn = 24); }
// Punta de la gota sobre el círculo de radio 1,3 (llega a 1,84 sobre el centro): el techo no queda colgando
if (prueba == "gota_m2")
    intersection() { caja_base(); translate([0, 1.2 + 8 - 0.05, 15.6 + 1.4]) cube(0.1); }
// Cabezas de Ø 3,8 que sobresalen 1,6: caben en el rebaje del frente (de la cara x = −2,7 a −1,15: 0,05 para no tocar el fondo coplanar)
if (prueba == "libre_cabezas")
    intersection() { caja_base(); for (s = [-1, 1]) translate([-1.15, 1.2 + s * 8, 15.6]) rotate([0, -90, 0]) cylinder(d = 3.8, h = 1.55, $fn = 24); }
sonda = 0;
sondas_base = [
    [-0.5, 1.2 + 10.3, 15.6],             // pared bajo el rebaje, al lado de un agujero M2
    [-0.5, 1.2 - 10.3, 15.6],             // y del otro
    [-2.6, 13.0, 15.6],                   // cara del frente, fuera del rebaje
    [0.5, 1.2 + 10, 15.6],                // placa del switch, al lado de la oreja (pared de 4 mm)
    [41.5, -0.5, -2.0],                   // piso
    [41.5, 29.25, 28.8],                  // cuenta del encaje en cada costado largo (cara del reborde en ±29,0)
    [41.5, -29.65, 28.8],
    [41.5, 27.7, 30.0],                   // reborde de 1,4 (y 27,6–29,0), junto a su borde de arriba (z = 30,5)
    [41.5, -28.1, 30.0],
    [-0.3 + 10, 0.2 + 8.65 - 0.6, 3.0],   // riel bajo el borde del TP4056 (cara de abajo de la placa en z = 3,4)
];
if (prueba == "material_base") intersection() { caja_base(); translate(sondas_base[sonda]) cube(0.4); }

// Sin cuenta cerca de las esquinas, que no flexionan: fuera del reborde en x = 8 y 75 (la cuenta va de 16,5 a 66,5)
if (prueba == "sin_cuenta_esquina")
    intersection() { caja_base(); for (x = [8, 75], y = [29.1, -29.5]) translate([x, y, 28.8]) cube(0.4); }
// Cara que retiene a 30° de la horizontal (09-12; antes 45°): a 0,65–0,85 mm de la cara del reborde ya hay cuenta en
// z 28,72–28,92 (con 45° la cara pasaría por z 28,95 y esto saldría vacío)
if (prueba == "cara_cuenta")
    intersection() { caja_base(); for (y = [29.65, -29.85]) translate([41.5, y, 28.72]) cube(0.2); }
// Muesca para abrir con una moneda al centro de cada costado largo, bajo la junta
if (prueba == "muesca")
    intersection() { caja_base(); for (y = [33.1, -33.5]) translate([41.5, y, 20.0]) cube(0.4); }

// Perma-Proto en su cuna, 0,3 más grande que la medida (43,5 × 51), con cara de abajo en z = 11 y componentes de
// hasta 10 mm sobre ella; los dientes de las trabas van sobre la placa (z ≥ 12,6)
if (prueba == "libre_perma")
    intersection() {
        caja_base();
        translate([38.5, 0, 0]) {
            translate([-43.8 / 2, -51.3 / 2, 11.05]) cube([43.8, 51.3, 1.5]);
            translate([-41 / 2, -48 / 2, 12.6]) cube([41, 48, 10]);
        }
    }
// Entre cada poste de traba y la pared: el poste se abre 0,8 al bajar la placa
if (prueba == "libre_traba")
    intersection() { caja_base(); for (s = [-1, 1]) translate([35.5, s > 0 ? 27.2 : -29.0, 0.05]) cube([6, 1.8, 13]); }
sondas_cuna = [
    [38.5 - 20.5, 24.2, 10.8], [38.5 + 20.5, 24.2, 10.8],      // apoyos bajo las esquinas (placa desde z = 11)
    [38.5 - 20.5, -24.6, 10.8], [38.5 + 20.5, -24.6, 10.8],
    [38.5 - 22.6, 24, 12.0], [38.5 + 22.6, 24, 12.0],          // escuadras al lado de las esquinas
    [38.5 - 22.6, -24.4, 12.0], [38.5 + 22.6, -24.4, 12.0],
    [38.5, 24.9, 12.65], [38.5, -25.3, 12.65],                 // punta del diente de cada traba (llega a ±25,0)
];
if (prueba == "material_cuna") intersection() { caja_base(); translate(sondas_cuna[sonda]) cube(0.4); }

// Encaje: cerrada, la cuenta queda en la canaleta y no toca la tapa (0,01 arriba para no medir el apoyo coplanar)
if (prueba == "choque_encaje") intersection() { caja_base(); translate([0, 0, 0.01]) caja_tapa(); }
// A medio cerrar (tapa 2 mm arriba) la cuenta pisa la pared: hay apriete
if (prueba == "apriete_encaje") intersection() { caja_base(); translate([0, 0, 2]) caja_tapa(); }
// LiPo de 43 × 25 bajo el techo en (41,5; 13,5) con 1 mm de cinta (y 1–26,3; las escuadras del techo la tocan en 26,5)
if (prueba == "libre_lipo")
    intersection() { union() { caja_base(); caja_tapa(); } translate([20, 1, 25.0]) cube([43, 25.3, 8.95]); }
// Junto al reborde (z ≤ 30,6), la LiPo con los 0,6 que se flexiona el reborde al cerrar (y hasta 26,6) no lo toca
if (prueba == "libre_lipo_reborde")
    intersection() { caja_base(); translate([20, 1, 25.0]) cube([43, 25.6, 5.6]); }
// Botón del indicador (Ø 2,5) de la placa (z = 30, chip de 1,5 contra el bloque en 31,5) a su punta en 36,0
if (prueba == "boton_punta")
    intersection() { caja_tapa(); translate([30.5, -17, 30]) cylinder(d = 2.5, h = 6, $fn = 24); }
// LEDs de Ø 3,5 con paso de 4,5 desde x = 47,5, de la placa hasta 5,5 mm sobre ella
if (prueba == "libre_leds")
    intersection() { caja_tapa(); for (x = [47.5, 52, 56.5, 61]) translate([x, -17, 30]) cylinder(d = 3.5, h = 5.5, $fn = 24); }
sondas_tapa = [
    [30.5 + 3, -17, 31.3],                // bloque del indicador bajo el techo, al lado del botón
    [41.5, 30.1, 28.8],                   // pared de la tapa tras la canaleta (canaleta hasta y = 30,0)
];
if (prueba == "material_tapa") intersection() { caja_tapa(); translate(sondas_tapa[sonda]) cube(0.4); }
// El bloque no baja de z = 31,5: más grueso, el botón quedaría hundido bajo la cara
if (prueba == "bloque_abajo") intersection() { caja_tapa(); translate([30.5 + 3, -17, 31.1]) cube(0.3); }

// Textura de agarre: ranuras en V de 0,6 a 30° de la vertical en los costados largos (cara en y = ±33,7). En
// z = 16 hay una ranura centrada en x = 43,05 (centro del exterior) y la que sube pasa por x = 43,05 + 12·tan 30 en
// la tapa (z = 28); entre ranuras (paso horizontal 4,04) queda material
if (prueba == "ranura_textura")
    intersection() {
        union() { caja_base(); caja_tapa(); }
        for (y = [33.7 - 0.3, -33.7 + 0.1], p = [[43.05, 16], [43.05 + 12 * tan(30), 28]])
            translate([p[0] - 0.1, y, p[1] - 0.1]) cube(0.2);
    }
sondas_textura = [
    [43.05 + 2.02 - 0.1, 33.7 - 0.3, 15.9],             // base, entre 2 ranuras
    [43.05 + 2.02 - 0.1, -33.7 + 0.1, 15.9],
    [43.05 + 12 * tan(30) + 2.02 - 0.1, 33.7 - 0.3, 27.9],   // tapa, entre 2 ranuras
    [8, 33.7 - 0.3, 15.9],                               // fuera de la franja (x < 12): cara lisa
];
if (prueba == "material_textura")
    intersection() { union() { caja_base(); caja_tapa(); } translate(sondas_textura[sonda]) cube(0.2); }

// Bajo la Perma-Proto (cara de abajo en z = 11), fuera de los apoyos de las esquinas: nada de la base sobre z = 6
// (los topes de la cuna del TP4056 llegan a 5,2): ≥ 5 mm para soldaduras y cables por debajo
if (prueba == "libre_bajo_perma")
    intersection() { caja_base(); translate([20, -25.4, 6]) cube([57 - 20, 50.8, 4.95]); }
