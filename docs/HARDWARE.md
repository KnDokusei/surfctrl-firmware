# Hardware y conexiones

## Fase 1: ESP32 WROOM (DevKit V1), solo Bluetooth
Solo el cable USB. Sin IMU. Botón BOOT = GPIO0 (envía el siguiente gesto de la secuencia).

## Fase 2 opcional: WROOM + GY-521 (si hay uno a mano)
| GY-521 | ESP32 WROOM |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |
| AD0 | GND (recomendado; la placa trae pull-down, pero así no queda al aire) |

## Prueba con BNO055 (Adafruit 2472, del inventario) en vez del GY-521
Entorno `wroom_bno055`. Conectar con el USB desenchufado.

| BNO055 (Adafruit) | ESP32 WROOM |
|---|---|
| VIN | 3V3 (no usar 5V/VIN: así todo el bus queda en 3,3 V) |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |
| ADR | sin conectar → dirección 0x28 (a 3V3 → 0x29; el driver prueba ambas) |
| RST, INT, PS0, PS1, 3Vo | sin conectar |

- La placa trae pull-ups de 10 kΩ en SDA/SCL: no agregar otras.
- El BNO055 hace *clock stretching* en I2C (datasheet §4.6). El driver usa 100 kHz y cuenta las
  lecturas fallidas: `i` en el monitor serie muestra `errores I2C`.
- Se usa en modo ACCGYRO (sin fusión): mismos datos que el MPU-6050, velocidad angular en °/s y
  aceleración en g (±8 g, con la gravedad incluida).

## Hardware final, opción A: Seeed XIAO ESP32-C3
| GY-521 | XIAO ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | D4 = GPIO6 |
| SCL | D5 = GPIO7 |
| AD0 | GND |

Batería LiPo 3,7 V: `+` → switch → pad BAT+ (cara inferior); `−` → pad BAT−. La XIAO trae cargador:
carga por su USB-C. Con el switch en OFF la batería queda desconectada y no carga.

## Hardware final, opción Global Electrónica: ESP32-C3 Super Mini
Diagrama completo (conexiones, ubicación en la Perma-Proto y notas): `docs/conexiones.svg`.

| GY-521 | C3 Super Mini |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO6 |
| SCL | GPIO7 |
| AD0 | GND |

Energía (la Super Mini no trae cargador). Batería: LiPo plana 852540 (3,7 V, 600 mAh, con PCM,
43×25×8 mm; autonomía estimada ~10 h con ~50 mA, sin medir).
- **Antes de conectar la LiPo, cambiar R_PROG del TP4056**: de fábrica trae 1,2 kΩ (carga a 1 A) y la
  852540 admite como máximo 600 mA. Con 3,9 kΩ carga a ~310 mA (tabla R_PROG del datasheet TP4056:
  4 kΩ → 300 mA, 3 kΩ → 400 mA). Si el módulo ya trae 2 kΩ o más, no hace falta.
  Cómo (módulo TP4056P-C de Global, 0603): R_PROG es **R3**, bajo los pines 1–2 del TP4056 (pin 1
  abajo a la izquierda con el USB-C a la izquierda; los LEDs van a los pines 6–7 de arriba). Medir
  ~1,2 kΩ en R3. Con flux, cubrir sus dos extremos con una gota de estaño y retirarla; limpiar con malla.
  La de 3,9 kΩ (1/4 W, THT) no va sobre los 2 pads: una pata entra por el agujero del pad **−** de
  entrada (GND del TP4056; no es B−, que queda detrás de los MOSFET de protección U2/Q1), el cuerpo va
  acostado en el borde inferior y la otra pata,
  corta y con termorretráctil, se suelda solo al pad **derecho** de R3 (continuidad con el pin 2). Si la
  pata es muy gruesa para el pad, unir con una hebra de cable multifilar. Fijar el cuerpo con una gota de
  silicona caliente. Medir ~3,9 kΩ entre pin 2 y el pad − antes de conectar la LiPo.
  Medido el 19-11 en un módulo: pad derecho de R3 ↔ pin 2; pad izquierdo de R3 ↔ pad −; OUT− ↔ pad −;
  OUT+ ↔ B+. La protección corta el negativo: OUT− e IN− son la tierra del sistema y B− va aparte.
  Hecho el 20-11 en el primer módulo: R3 reemplazada por 2 SMD de 8,2 kΩ en paralelo sobre sus mismos
  pads (4,1 kΩ medidos ~4 kΩ → ~293 mA). Prueba del cargador: `docs/PRUEBAS.md` §4.
- LiPo `+` (rojo) → TP4056 B+ ; LiPo `−` (negro) → TP4056 B−. Si se corta el conector MX2.0, cortar
  un cable a la vez.
- TP4056 OUT+ → switch → Super Mini 5V ; TP4056 OUT− → Super Mini GND
  El pin 5V es la entrada del regulador de 3,3 V de la placa (LDO), así que acepta los 3,0–4,2 V de la
  LiPo: con la batería sobre ~3,5 V el 3V3 queda en 3,3 V, y más abajo sigue a la batería menos la
  caída del LDO (el ESP32-C3 funciona desde 3,0 V). Nunca conectar la batería al pin 3V3 (4,2 V > 3,6 V
  máx. del ESP32-C3). El modelo del LDO varía según el lote: medir el 3V3 con la batería al armar.
- Switch: deslizante B144W312 (SPDT, 30 V 0,3 A). Terminal central + uno lateral. Por él pasa solo el
  consumo del control (~40–60 mA, picos de BLE), nunca la corriente de carga.
- Usar OUT+/OUT− (salida protegida, corta a ~2,5 V), nunca B+/B− para la carga.
- **Cargar con el switch en OFF.** La batería carga por el USB-C del TP4056 aunque el switch esté en
  OFF, y así debe hacerse: el TP4056 termina la carga cuando la corriente baja a 1/10 de la programada
  (~31 mA), y con el control encendido (~50 mA estimados) nunca llega ahí.
- **Antes de conectar el USB-C de la Super Mini para programar, poner el switch en OFF**: si no, la
  batería y el USB alimentan el pin 5V al mismo tiempo.
- Con una 18650 (alternativa, va con portapila): mismo cableado y sin cambiar R_PROG.

Pines a evitar en la C3: GPIO8 (LED y strapping), GPIO9 (BOOT y strapping), GPIO2 (strapping),
GPIO18/19 (USB).

### Provisional: C3 Super Mini con el BNO055
Entorno `c3_bno055`, mientras no llega el GY-521. Conectar con el USB desenchufado.

| BNO055 (Adafruit) | C3 Super Mini |
|---|---|
| VIN | 3V3 |
| GND | GND |
| SDA | GPIO6 |
| SCL | GPIO7 |
| ADR, RST, INT, PS0, PS1, 3Vo | sin conectar |

Las mismas notas de la sección del BNO055 con la WROOM (pull-ups, clock stretching, modo ACCGYRO).

Una Super Mini nueva viene con la flash vacía: la ROM imprime `invalid header: 0xffffffff`, el watchdog
la reinicia cada ~2,5 s y el USB se desconecta y reconecta en ciclo. Se acaba al flashear. Si
`lsusb` no muestra `303a:1001` y el kernel no registra nada, el cable es solo de carga.

## Montaje
- La IMU va rígida (tornillos o pegamento caliente), con su eje X a lo largo del control.
- La LiPo va con cinta doble contacto de espuma, lejos de tornillos y perforaciones: pinchada o
  aplastada puede incendiarse.
- El switch va por dentro de la pared: la perilla asoma por una ranura y la brida se fija con 2 pernos
  M2×8 desde afuera y tuerca por dentro. Medir la ranura y la separación de los agujeros en el switch
  recibido antes de perforar.
- Indicador de carga (módulo 44 × 9 mm; desde el extremo de los pads + −: botón a 11 mm, LEDs a 28–41,5 mm
  con paso ~4,5; LEDs Ø3,5 y ~5–6 mm de alto, botón Ø2,5 y 6 mm, chip 1,5 mm): pegado por dentro de la
  tapa, a lo largo del lado largo sin LiPo, con los pads hacia el USB-C y el chip apoyado en el techo.
  Por fuera, con el USB-C a la derecha y medido desde el borde derecho: botón a 30,5 mm (broca 3,5) y
  ranura de LEDs de 4,5 × 18 mm entre 45,3 y 63,3 mm; la fila va a 12 mm del borde largo libre.
  Plantilla 1:1 para marcar: `hardware/cubierta/entrega/plantilla-indicador.pdf`. **Se usa la opción B**
  (24-11): LiPo en el lado cercano e indicador en el lejano, mirando desde arriba con el USB-C a la derecha.
  La cubierta estética trae los agujeros en ese lado, así que las otras tapas se perforan igual.
- Encima va una cubierta estética impresa en PLA negro (`hardware/cubierta/`, `docs/PRUEBAS.md` §5;
  diseño en `docs/superpowers/specs/2026-11-24-cubierta-estetica-design.md`): 91,5 × 67,4 mm por fuera y 39 mm
  de alto armada (caja cerrada: 34 mm, medida con el prototipo del 02-12). Se toma con la mano derecha, palma sobre la tapa, pulgar en el extremo opuesto al USB-C y
  canto de la mano en el del USB-C: costados de 4,4 mm, extremo del pulgar de 5,5 mm con una cuenca, pared del
  USB-C de 2,4 mm, esquinas de r 9, biseles, ranura en V en la junta, rayo grabado e ícono de batería.
  Frente con una abertura de 16 × 9,6 mm para la goma del USB-C (centro a 0,2 mm a la izquierda del centro de la
  pared y 6,0 mm sobre el fondo de la caja) y una ventana de 13,6 × 5,2 mm para la perilla (1,2 mm a la izquierda,
  15,6 mm de alto; recorrido de ~7 mm); las cabezas M2, a 16 mm entre sí y a la altura de la perilla, quedan en un
  bolsillo por dentro de la pared. Medido el 02-12 en la caja de `SurfCtrl1` con el prototipo puesto. Techo con una cuenca cónica para el
  botón (Ø 12 en la cara, Ø 7,2 contra la tapa, para que llegue el dedo) y una ranura de 19,5 × 6 mm para los LEDs. Las dos piezas se aprietan con tornillos en
  los 4 postes de las esquinas (arriba, los de la tapa de 20 mm en vez de 16; abajo, tornillo con separador
  desde los agujeros del fondo), con tapones que llenan los rebajes de la caja y las cabezas hundidas
  1,2 mm en la cubierta. La versión delgada anterior quedó en `hardware/cubierta/anterior/`. El PLA se
  ablanda a ~55–60 °C: no dejar el control al sol ni dentro de un auto.
- **Tercer control: caja impresa** (`hardware/caja/`, diseño en
  `docs/superpowers/specs/2026-12-03-caja-tercer-control-design.md`), sin IP65 ni tornillos en la tapa. Armado:
  (1) flashear y numerar (`n3`) la Super Mini por USB antes de montarla: con la placa puesta el enchufe no cabe;
  (2) switch con la brida por dentro, 2 M2 × 8 desde afuera y tuerca M2 por dentro, con la base vacía;
  (3) TP4056 en su cuna con silicona caliente y la Perma-Proto encima, a presión entre las 2 trabas (si queda
  suelta, una gota de silicona); (4) LiPo con cinta de espuma entre sus escuadras del techo de la tapa, indicador con
  el chip contra el bloque bajo el techo; (5) tapa a presión hasta que suenen las cuentas. Se abre con una moneda por
  la muesca de un costado.
- Después de montar, revisar con `v` en el monitor serie qué eje y signo corresponde a cada movimiento
  y ajustar `EJE_ROLL`, `EJE_PITCH`, `SIGNO_ROLL`, `SIGNO_PITCH` en `include/config.h`, y
  `EJE_VERTICAL` (el eje del sensor que queda hacia arriba con el control horizontal) para el volante.
- Con la caja cerrada, medir el cero del volante con `z` (control quieto en su posición neutra): corrige
  que el sensor haya quedado algo inclinado dentro de la caja y queda en NVS (`docs/PRUEBAS.md` §2, paso 7).
  Si el cable USB inclina la caja o mueve la placa, usar `Z`: el cero se mide en el próximo encendido a batería.
