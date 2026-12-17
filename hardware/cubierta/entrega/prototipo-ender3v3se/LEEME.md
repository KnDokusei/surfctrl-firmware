# Prototipo de la cubierta laminado para la Ender-3 V3 SE

- `proto_cubierta.gcode`: va a la raíz de la tarjeta SD (FAT32). Funda y tapa con tornillos juntas, Hyper PLA
  de Creality, 1 h 50 min y 55 g según OrcaSlicer, 80 capas. Laminado de nuevo el 02-12 con los ajustes del
  primer prototipo (tapa de 13,5 mm, junta de 0,5 por pieza, USB-C y switch en su posición medida).
- `proto_frente.gcode`: solo la pieza `frente` (16 min, 5 g), para comprobar el USB-C y el switch en una caja
  antes de imprimir la funda.
- `proto_tapa.gcode`: solo la cubierta de la tapa. 02-12: el botón del indicador lleva una cuenca cónica de Ø 12 en la
  cara a Ø 7,2 abajo (antes un agujero recto de Ø 6) para que el dedo llegue al botón.
- `proto_cubierta.3mf`: el mismo proyecto, para abrirlo en OrcaSlicer y ver la vista previa o cambiar algo.
- `perfiles/`: los perfiles oficiales de OrcaSlicer 2.5.3 (`resources/profiles/Creality/`, etiqueta v2.5.3),
  con la herencia aplanada: impresora "Creality Ender-3 V3 SE 0.4 nozzle", proceso "0.24mm Draft
  @Creality Ender3V3SE 0.4" con capa de 0,28 y pata de elefante de 0,15, filamento "CR-PLA @Ender-3 V3
  SE-all" reemplazado por "Hyper PLA @Ender-3 V3 SE-all" con la boquilla en 210 °C (el perfil trae 190, el borde
  bajo del rango 190–230 del Hyper PLA, y deja el doble de caudal; 210 es lo que usa Creality para Hyper PLA en
  la CR-10 SE) y la cama en 50 °C. Sin falda: el inicio de Creality hace una línea de purga.

Laminado el 01-12-2026 con el AppImage de OrcaSlicer 2.5.3 (`~/Applications/`), desde las STL de
`stl/tornillos/`. Para repetirlo si cambia el modelo (después de `probar.py --exportar`):

```bash
~/Applications/OrcaSlicer_Linux_AppImage_Ubuntu2404_V2.5.3.AppImage --datadir /tmp/orca-datos \
  --load-settings "perfiles/machine.json;perfiles/process.json" --load-filaments perfiles/filament.json \
  --arrange 1 --orient 0 --slice 0 --export-3mf proto_cubierta.3mf --outputdir . \
  ../../stl/tornillos/funda.stl ../../stl/tornillos/tapa.stl && mv plate_1.gcode proto_cubierta.gcode
```
(correr dentro de esta carpeta)

## Con EN-PLA (PLA común de Creality)
Los archivos sin sufijo están laminados para **Hyper PLA** (PLA de alta velocidad: hasta 23 mm³/s a 210 °C). Para
**EN-PLA**, que es PLA común, usar los `*_enpla.gcode`: perfil oficial "CR-PLA @Ender-3 V3 SE-all" (caudal máximo
12 mm³/s) con la boquilla en 205 °C (rango de PLA de Creality 190–220) y la cama en 50 °C, en `perfiles/filament_enpla.json`.
- `proto_cubierta_enpla.gcode`: funda + tapa, 1 h 55 min, 55 g.
- `proto_tapa_enpla.gcode`: solo la tapa, 54 min, 25 g.
- `proto_frente_enpla.gcode`: solo el frente.
Para repetirlos, el mismo comando de arriba con `--load-filaments perfiles/filament_enpla.json`.
