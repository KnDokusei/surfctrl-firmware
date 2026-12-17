// Geometría de prueba para probar.py. Cada prueba es una intersección:
// las "vacías" deben dar "Current top level object is empty." y las "llenas" deben exportar algo.
// Uso: openscad -D 'pieza="ninguna"' -D 'prueba="choque_funda"' -D 'sujecion="pegada"' -o x.stl pruebas.scad
// Las pruebas comunes valen para las dos versiones; las demás dicen en su nombre de cuál son.
// Medidas de la caja y de lo que asoma de ella: literales, para que una prueba no vigile su propio parámetro.

include <cubierta.scad>

prueba = "ninguna";

// Postes de las esquinas, posición medida (72,5 × 46,5 entre centros)
module esquinas_medidas() {
    for (sx = [-1, 1], sy = [-1, 1]) translate([41.5 + sx * 72.5 / 2, sy * 46.5 / 2, 0]) children();
}

// Caja de referencia con los rebajes de las cabezas (Ø 6): ~2 mm en la tapa, ~2,5 mm en el fondo
module caja_prueba(z0, z1) {
    difference() {
        caja_ref(z0, z1);
        esquinas_medidas() {
            translate([0, 0, -1]) cylinder(d = 6, h = 1 + 2.5);
            translate([0, 0, base_alto + tapa_alto - 2]) cylinder(d = 6, h = 3);
        }
    }
}

// Forma 2D en (y, z) extruida delante de la pared del USB-C, de x = −0,05 hacia afuera
module adelante(largo) multmatrix([[0, 0, -1, -0.05], [1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 0, 1]]) linear_extrude(largo) children();

// Lo que la funda no debe tocar
module libres_base() {
    // Posiciones medidas en la caja con el prototipo (02-12, regla + foto): USB-C en (0,2; 6,0), perilla en (1,2; 15,6)
    // goma USB-C de 13 × 8 (r 2) centrada en el USB-C, corrido ±1 a lo ancho y ±0,4 en alto
    adelante(15) hull() for (dy = [-1, 1], dz = [-0.4, 0.4]) translate([0.2 + dy, 6.0 + dz]) offset(r = 2) square([9, 4], center = true);
    // recorrido de la perilla (~4 mm + 7 de desplazamiento = 11) corrido ±1, y su alto (~3,7) corrido ±0,4
    adelante(15) translate([1.2 - 6.5, 15.6 - 2.25]) square([13, 4.5]);
    // cabezas M2 de Ø 3,8 a 16 mm entre centros, a la altura de la perilla, que sobresalen 1,6 mm, corridas ±1
    adelante(1.55) for (s = [-1, 1]) hull() for (dy = [-1, 1], dz = [-1, 1]) translate([1.2 + s * 8 + dy, 15.6 + dz]) circle(d = 3.8);
    // cabezas del fondo, Ø 6 con 1,4 mm de corrimiento posible → Ø 8,8; posición medida (38; ±37/2)
    for (s = [-1, 1]) translate([38, s * 37 / 2, -3]) cylinder(d = 8.8, h = 2.95);
}

if (prueba == "choque_funda") intersection() { funda_base(); caja_prueba(0.05, base_alto); }
// Junta libre: valor fijo del diseño, no el parámetro (si no, la prueba no vigila nada)
junta_libre = 0.5;
if (prueba == "junta_funda")  intersection() { funda_base(); translate([-5, -35, base_alto - junta_libre + 0.05]) cube([95, 70, 5]); }
if (prueba == "libre_funda")  intersection() { funda_base(); libres_base(); }
// Con tornillos: el vástago de los de abajo (rosca de hasta 3,5 mm) pasa por el piso y el tapón
if (prueba == "libre_funda_esquinas")
    intersection() { funda_base(); esquinas_medidas() translate([0, 0, -3]) cylinder(d = 3.5, h = 6); }
// Con tornillos: la cabeza de abajo (Ø 6, corrida 0,4 con la rosca) entra en su rebaje y apoya a 1,2 mm del fondo
// de la caja, como en la cubierta delgada: así siguen sirviendo los tornillos de la lista
if (prueba == "libre_funda_cabezas")
    intersection() { funda_base(); esquinas_medidas() translate([0, 0, -6]) cylinder(d = 6.8, h = 6 - 1.25); }
// Sondas de material: cubos de 0,4 mm donde debe haber pieza. probar.py las prueba de a una (`sonda`),
// porque en una unión basta que quede una para que la intersección no salga vacía.
sonda = 0;
sondas_funda = [
    [caja_largo + holgura + 0.1, -0.5, 10],   // pared x = 83
    [41.5, -0.5, -piso + 0.1],                // piso, al centro
    [-holgura - 1.1, -21, 10],                // pared x = 0, a la derecha de las aberturas
    [-holgura - 1.1, 21, 10],                 // pared x = 0, a la izquierda
    [-2.6, -7.2, 13.2],                       // piel que tapa una cabeza M2
    [85.0, -0.2, 9.8],                        // pared detrás de la cuenca del pulgar (cara en x = 88,8)
    [88.2, 20, 9.8],                          // cara del pulgar fuera de la cuenca: llega a x = 88,8
    [-0.99, 28.5, 10],                        // esquina del lado del USB-C, en la diagonal (r 9, costado de 4,4)
];
if (prueba == "material_funda") intersection() { funda_base(); translate(sondas_funda[sonda]) cube(0.4); }
// Cuenca del pulgar: al centro, el primer milímetro bajo la cara del extremo (x = 83 + 0,3 + 5,5) está vacío
if (prueba == "libre_pulgar") intersection() { funda_base(); translate([88.8 - 1.0, -1, 9.5]) cube([0.95, 2, 1]); }
// Macizas: la zona entera debe ser pieza (la diferencia sale vacía), lejos de los biseles de la cara.
// Barra entre el USB-C y el switch: al menos z 11–12,2 (la goma llega a 10,4; el bolsillo empieza en 12,4)
if (prueba == "macizo_barra") difference() { translate([-2.2, 0, 11.0]) cube([1.8, 4, 1.2]); funda_base(); }
// Pared sobre el switch: al menos z 18,9–19,4, entre el bolsillo (18,8) y el bisel de la junta
if (prueba == "macizo_sobre_switch") difference() { translate([-2.2, 0, 18.9]) cube([1.8, 4, 0.5]); funda_base(); }
// Con tornillos: tapón de una esquina, entre el agujero y su borde
if (prueba == "material_funda_tapon") intersection() { funda_base(); translate([41.5 - 36.25 + 2.1, 23.05, 1.0]) cube(0.4); }
// Con tornillos: piso justo sobre la cara donde apoya la cabeza de abajo (z = −1,2): un rebaje más hondo la deja vacía
if (prueba == "material_funda_bajo_cabeza")
    intersection() { funda_base(); translate([41.5 - 36.25 + 2.1, 23.05, -1.15]) cube([0.4, 0.4, 0.15]); }
// Pegada: el piso sigue entero bajo la esquina (sin agujero ni tapón), para pegarlo
if (prueba == "material_funda_esquina") intersection() { funda_base(); translate([41.5 - 36.25 - 0.2, 23.05, -0.8]) cube(0.4); }

if (prueba == "choque_tapa")   intersection() { cubierta_tapa(); caja_prueba(base_alto, base_alto + tapa_alto - 0.05); }
if (prueba == "junta_tapa")    intersection() { cubierta_tapa(); translate([-5, -35, base_alto - 1]) cube([95, 70, 1 + junta_libre - 0.05]); }
// Con tornillos: el vástago de los de la tapa pasa por el techo y el tapón
if (prueba == "libre_tapa_vastago")
    intersection() { cubierta_tapa(); esquinas_medidas() translate([0, 0, base_alto + tapa_alto - 3]) cylinder(d = 3.5, h = 8); }
// Con tornillos: la cabeza de arriba entra en su rebaje y apoya a 1,2 mm del techo de la tapa
if (prueba == "libre_tapa_cabezas")
    intersection() { cubierta_tapa(); esquinas_medidas() translate([0, 0, base_alto + tapa_alto + 1.25]) cylinder(d = 6.8, h = 5); }
// Pegada: el destornillador llega a las cabezas (~5,5 mm, con ~1,1 mm de corrimiento → Ø 7,8)
if (prueba == "libre_tapa_destornillador")
    intersection() { cubierta_tapa(); esquinas_medidas() translate([0, 0, base_alto + tapa_alto - 2]) cylinder(d = 7.8, h = 7); }
if (prueba == "choque_anillo") intersection() { translate([0, 0, 8]) anillo_prueba(); caja_ref(0.05, base_alto); }
// Indicador, opción B de la plantilla (fila en y = −17): botón de Ø 2,5 en x = 30,5 corrido hasta ±1,5 y
// LEDs de Ø 3,5 de x = 47,5 a 61 corridos hasta ±1 (plantilla, perforación a mano y holgura)
if (prueba == "libre_indicador")
    intersection() {
        cubierta_tapa();
        translate([0, 0, base_alto + tapa_alto - 0.5]) linear_extrude(5) {
            translate([30.5, -17]) circle(d = 5.5);
            hull() for (x = [47.5, 61]) translate([x, -17]) circle(d = 5.5);
        }
    }
// Dedo en el botón: una yema rígida de r 8 sobre el botón (30,5; −17) baja hasta tocar la tapa de la caja sin chocar
// con la cubierta (02-12: con el agujero recto de Ø 6 + bisel, el dedo no llegaba al botón)
if (prueba == "libre_dedo_boton")
    intersection() { cubierta_tapa(); translate([30.5, -17, base_alto + tapa_alto + 8 + 0.05]) sphere(r = 8, $fn = 96); }
sondas_tapa = [
    [41.5, -0.5, base_alto + tapa_alto + 0.1],   // techo, al centro
    [-holgura - 1.1, -0.5, 27],                  // falda x = 0
    [38, -17.2, base_alto + tapa_alto + 2.0],    // techo entre el botón y los LEDs
    [41.5, -26, base_alto + tapa_alto + 2.0],    // techo entre el indicador y el borde lejano
    [15, 5, base_alto + tapa_alto + 2.0],        // techo liso, lejos de los grabados
];
if (prueba == "material_tapa") intersection() { cubierta_tapa(); translate(sondas_tapa[sonda]) cube(0.4); }
// Con tornillos: tapón de una esquina
if (prueba == "material_tapa_tapon")
    intersection() { cubierta_tapa(); translate([41.5 - 36.25 + 2.1, 23.05, base_alto + tapa_alto - 1.2]) cube(0.4); }
// Con tornillos: techo justo bajo la cara donde apoya la cabeza de arriba (1,2 mm sobre la tapa)
if (prueba == "material_tapa_bajo_cabeza")
    intersection() { cubierta_tapa(); translate([41.5 - 36.25 + 2.1, 23.05, base_alto + tapa_alto + 1.05]) cube([0.4, 0.4, 0.15]); }
if (prueba == "material_tapa_impresion")   // techo en la cama: hay material en z 0,1–1,1, en el techo liso
    intersection() { translate([0, 0, base_alto + tapa_alto + techo]) rotate([180, 0, 0]) cubierta_tapa();
                     translate([15, -5.5, 0.1]) cube([1, 1, 1]); }

// Con tornillos: placa de tapones, bajo el fondo (tapones hacia arriba) y sobre la tapa (dada vuelta)
if (prueba == "choque_tapones") union() {
    intersection() { translate([0, 0, -placa_alto]) placa_tapones(); caja_prueba(0.05, base_alto); }
    intersection() { translate([0, 0, base_alto + tapa_alto + placa_alto]) rotate([180, 0, 0]) placa_tapones();
                     caja_prueba(base_alto, base_alto + tapa_alto - 0.05); }
}
if (prueba == "libre_tapones") intersection() { placa_tapones(); esquinas_medidas() translate([0, 0, -1]) cylinder(d = 3.5, h = 6); }
sondas_tapones = [
    [41.5 - 36.25 + 2.1, 23.05, placa_alto + 1.0],   // tapón
    [41.5, 26, 0.4],                                 // marco
];
if (prueba == "material_tapones") intersection() { placa_tapones(); translate(sondas_tapones[sonda]) cube(0.4); }
