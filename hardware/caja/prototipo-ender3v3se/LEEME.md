# Piezas de prueba de la caja del tercer control, laminadas para la Ender-3 V3 SE

Filamento: **Creality EN-PLA Black de 1,75 mm** (perfil `perfiles/filament_enpla.json`: 205 °C, cama 50 °C). Capa de
0,20, 2 paredes, 15 %, sin soportes. Tiempos y gramos según OrcaSlicer 2.5.3.

| Archivo | Pieza | Tiempo | Filamento |
|---|---|---|---|
| `caja_base.gcode` | **Base final**, de pie (con la textura de agarre) | 1 h 42 min | 36 g |
| `caja_tapa.gcode` | **Tapa final**, boca abajo | 1 h 6 min | 24 g |
| `caja_completa.gcode` | **Base y tapa juntas** en la misma cama (caben de sobra en 220 × 220) | 2 h 48 min | 60 g |
| `prueba_switch.gcode` | Frente de la base hasta x = 12 mm: USB-C, switch, rebaje y agujeros M2 | 27 min | 7 g |
| `prueba_cuna.gcode` | Piso de la base con la cuna de la Perma-Proto (esquineros y trabas), sin paredes | 26 min | 8 g |
| `prueba_encaje.gcode` | Anillo de la base (reborde con las cuentas) y anillo de la tapa (canaleta), juntos | 1 h 2 min | 20 g |

Base y tapa juntas: **60 g**.

**09-12: encaje reforzado.** La tapa se soltaba tras varias aperturas. `caja_base`, `caja_tapa`, `caja_completa` y
`prueba_encaje` se laminaron de nuevo con el encaje nuevo: apriete de 0,6 mm (antes 0,3), cara que retiene a 30° de
la horizontal (antes 45°), reborde de 1,4 × 10 mm (antes 1,2 × 8) y cuenta de 50 mm (antes 40). Hay que reimprimir
**las dos piezas**: la base lleva el reborde y la tapa, la canaleta que le corresponde. Si el PLA no alcanza para las piezas de prueba, se pueden saltar: los agujeros del switch
son pasantes (si aprietan, broca de 2,5), la Perma-Proto se ajusta limando el diente o con una gota de silicona, y si
la tapa cuesta cerrarla **no se fuerza**: se liman un poco las cuentas de la base (las 2 franjas en relieve del
reborde) y se prueba de nuevo.

Qué revisar en las piezas de prueba:
1. **Switch:** los M2 × 8 pasan a mano por los agujeros (en gota, Ø 2,6), las cabezas quedan al ras en el rebaje, la
   tuerca M2 entra por dentro sobre la brida y la perilla recorre de punta a punta. Si un tornillo aprieta, broca de
   2,5 mm (el agujero es pasante).
2. **Cuna:** la Perma-Proto baja entre los esquineros y entra con un clic bajo las 2 trabas; sin juego al sacudirla;
   sale abriendo las trabas con la uña. Si queda suelta: bajar `traba_z`; si no entra: subir `pp_juego`
   (`hardware/caja/caja.scad`).
3. **Encaje:** el anillo de la tapa entra a mano sobre el de la base hasta que suenan las cuentas, no se suelta al
   sacudirlos y se abre con una moneda por la muesca de un costado. Si queda suelto o no entra, cambiar
   `encaje_apriete` de a 0,1 mm.

La primera pieza (03-12, `prueba_caja.gcode`, ya impresa) quedó reemplazada: confirmó la cuna del TP4056 y el USB-C.

Para repetirlo (dentro de esta carpeta, después de `python3 ../probar.py --exportar`), por ejemplo la del encaje:
```bash
~/Applications/OrcaSlicer_Linux_AppImage_Ubuntu2404_V2.5.3.AppImage --datadir /tmp/orca-datos \
  --load-settings "perfiles/machine.json;perfiles/process.json" --load-filaments perfiles/filament_enpla.json \
  --arrange 1 --orient 0 --slice 0 --outputdir . ../stl/prueba_encaje_base.stl ../stl/prueba_encaje_tapa.stl \
  && mv plate_1.gcode prueba_encaje.gcode
```

## Si se despega de la cama (10-12)
Imprimiendo `caja_completa` (cama a 50 °C, sin brim, ventilador al 100 % desde la 2ª capa) una pieza se empezó a
despegar. Para esas piezas anchas y planas hay una variante con más adherencia, mismo EN-PLA y mismas medidas:
- `perfiles/filament_enpla_adherencia.json`: cama a **60 °C durante toda la impresión** (en todos los tipos de
  plancha: OrcaSlicer usa `cool_plate_temp` con esta impresora; hasta el 10-12 a las 14:26 bajaba a 55 °C desde la
  2ª capa), boquilla a 210 °C en la 1ª capa y ventilador apagado en las 3 primeras.
- `perfiles/process_brim.json`: el proceso de siempre con **brim de 5 mm** por fuera, separado 0,1 mm (se despega con
  la mano; el resto que quede en el bisel de abajo se recorta con un cúter).

| Archivo | Pieza | Tiempo | Filamento |
|---|---|---|---|
| `caja_completa_brim.gcode` | Base y tapa juntas | 2 h 51 min | 60 g |
| `caja_base_brim.gcode` | Solo la base | 1 h 44 min | 36 g |
| `caja_tapa_brim.gcode` | Solo la tapa | 1 h 8 min | 24 g |

Antes de imprimir: limpiar la plancha con alcohol isopropílico (sin tocarla con los dedos) y revisar la primera capa
(líneas aplastadas y unidas). Sin corrientes de aire cerca de la impresora.
