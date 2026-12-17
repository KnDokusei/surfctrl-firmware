// Sección por el eje de un tornillo de esquina (plano y = 23,25), para ver dónde queda cada cabeza.
// Gris: caja de referencia con los rebajes medidos (maciza: el poste por dentro, con su inserto y el
// separador, no está dibujado, así que el espacio entre las puntas no es real).
// Azul: funda y cubierta de la tapa, sacadas del modelo. Gris oscuro: tornillos con la cubierta puesta,
// con la cabeza en el rebaje de la cubierta (bajo_cabeza = 1,2 mm de PLA bajo ella, como en la delgada).
// Naranjo: la cabeza como estaba antes, asentada en el rebaje.
// Solo para mirar (F5); no se imprime.

include <pruebas.scad>
pieza = "ninguna";

x0 = caja_largo / 2 - tapa_tornillo_sep_x / 2;   // poste de la esquina x ≈ 5
y0 = tapa_tornillo_sep_y / 2;

// Sección en el plano y = y0: x queda en X y z en Y
module seccion() projection(cut = true) rotate([-90, 0, 0]) translate([0, -y0, 0]) children();
module ventana() intersection() { children(); translate([x0 - 9, -6]) square([18, z_techo + 12]); }
module capa(z, c, a = 1) color(c, a) translate([0, 0, z]) linear_extrude(0.1) children();
module cota(y1, y2, txt) {
    translate([x0 + 3.8, min(y1, y2)]) square([0.15, abs(y2 - y1)]);
    for (y = [y1, y2]) translate([x0 + 3.4, y - 0.075]) square([0.95, 0.15]);
    translate([x0 + 4.6, (y1 + y2) / 2 - 0.5]) text(txt, size = 1, valign = "baseline");
}

capa(0, "Gainsboro") ventana() seccion() caja_prueba(0, z_techo);
capa(0.2, "SteelBlue") ventana() seccion() { funda_base(); cubierta_tapa(); }

// Arriba: tornillo de 20 mm con la cabeza en el rebaje de la cubierta; antes iba en el rebaje de 2 mm de la tapa
capa(0.4, "DimGray") translate([x0, 0]) {
    translate([-3, z_techo + bajo_cabeza]) square([6, 2]);
    translate([-1.65, z_techo + bajo_cabeza - 20]) square([3.3, 20]);
}
capa(0.6, "Orange", 0.6) translate([x0 - 3, z_techo - 2]) square([6, 2]);
capa(0.8, "Black") cota(z_techo - 2, z_techo + bajo_cabeza, "3,2 = 2 + 1,2");

// Abajo: tornillo de 14,5 mm con la cabeza en el rebaje de la funda; antes iba en el rebaje de 2,5 mm del fondo
capa(0.4, "DimGray") translate([x0, 0]) {
    translate([-3, -bajo_cabeza - 2]) square([6, 2]);
    translate([-1.65, -bajo_cabeza]) square([3.3, 14.5]);
}
capa(0.6, "Orange", 0.6) translate([x0 - 3, 2.5 - 2]) square([6, 2]);
capa(0.8, "Black") cota(-bajo_cabeza, 2.5, "3,7 = 2,5 + 1,2");

$vpr = [0, 0, 0];
$vpt = [x0 + 3, z_techo / 2, 0];
$vpd = 120;
