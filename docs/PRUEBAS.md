# Plan de pruebas

## 0. Pruebas en el PC (sin hardware)
```bash
g++ -std=c++17 -Wall -Isrc test/host/test_gesture.cpp src/gesture.cpp -o /tmp/tg && /tmp/tg
g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_desplazamiento.cpp src/desplazamiento.cpp src/gesture.cpp -o /tmp/td && /tmp/td
g++ -std=c++17 -Wall -Isrc test/host/test_identidad.cpp src/identidad.cpp -o /tmp/ti && /tmp/ti
g++ -std=c++17 -Wall -Isrc test/host/test_vigilante.cpp src/vigilante.cpp -o /tmp/tv && /tmp/tv
g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_volante.cpp src/volante.cpp -o /tmp/tvo && /tmp/tvo
node --test tools/juego-prueba/
```
Aceptación: las cinco primeras terminan en `TODO OK (0 fallas)` (detector, desplazamiento con la
captura real de `test/host/datos/`, nombre BLE, vigilante de la conexión y volante, este también con la
captura real); la última, `# fail 0`.

## 1. Bluetooth en ESP32 WROOM (sin IMU)
1. `pio run -e wroom_ble_test -t upload`
   - Si no sube: mantener BOOT presionado cuando aparezca `Connecting...`.
   - En Linux, si no hay permiso sobre `/dev/ttyUSB0`: `sudo usermod -aG dialout $USER` y cerrar sesión.
2. `pio device monitor -b 115200` → debe mostrar `=== SurfCtrl-WROOMxxxx ===` (4 hex de la MAC; con
   número asignado, `SurfCtrl-WROOMn`, ver §3) y `BLE anunciando`.
3. Emparejar desde el PC:
   - **Linux**: `bluetoothctl` → `scan on` → `pair <MAC>` → `trust <MAC>` → `connect <MAC>`.
     O desde la configuración de Bluetooth del escritorio. Usar `bluetoothctl` interactivo: con
     `bluetoothctl pair <MAC>` en una sola línea no queda agente registrado y el emparejamiento falla
     (`No agent available for request type 2` en `journalctl -u bluetooth`).
   - **Windows**: Configuración → Bluetooth → Agregar dispositivo → el nombre que mostró el monitor.
   - El monitor serie debe mostrar `BLE CONECTADO`.
4. Ver los datos en el PC:
   - **Linux**: `sudo apt install joystick evtest` → `jstest /dev/input/js0`
     (o `evtest` y elegir el dispositivo con ese nombre).
     `hid-input` pone `fuzz` = 255 en X/Y: `evtest` no muestra cambios menores a ~128 (≈ 2 °/s), así
     que en reposo los ejes no generan eventos aunque el firmware los envíe cada 20 ms.
   - **Windows**: Win+R → `joy.cpl` → seleccionar el gamepad → Propiedades.
5. En el monitor serie enviar `a`, `d`, `w`, `s` (uno por vez), y también probar el botón BOOT.

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| `a` | Botón 1 se activa ~80 ms y se suelta; hat a la izquierda y vuelve al centro |
| `d` | Botón 2, hat a la derecha |
| `w` | Botón 3, hat arriba |
| `s` | Botón 4, hat abajo |
| BOOT x4 | Recorre izquierda → derecha → arriba → abajo |
| 10 `d` seguidos rápido | Llegan los 10 pulsos, ninguno queda pegado |
| Reiniciar la ESP32 (EN) | El PC se reconecta solo en < 10 s, sin volver a emparejar |
| Apagar y prender el BT del PC | Se reconecta solo |
| Ejes X/Y | Quietos en 0 (sin IMU no se envían) |

Si el PC no ve el gamepad tras cambiar firmware: olvidar el dispositivo y volver a emparejar.

## 2. Con IMU (GY-521, o BNO055 para probar antes)
1. `pio run -e wroom_imu -t upload` (o `xiao_c3` / `c3_supermini` con el hardware final).
   Con el BNO055 del inventario: `pio run -e wroom_bno055 -t upload` (conexión en `docs/HARDWARE.md`).
2. El monitor debe mostrar `IMU MPU-6050/6500 en 0x68, ID = 0x..`. Anotar el valor (0x68 original,
   0x70 MPU-6500, 0x98 clon tipo ICM-20689: todos sirven). Con BNO055: `IMU BNO055 en 0x28, ID = 0xA0`.
   `i` muestra además `errores I2C`: debe quedarse en 0 (o casi) durante los giros.
   `cfg giro` debe ser `0x18` (±2000 °/s) en ambos sensores. En el BNO055, `0x38` significa que la
   configuración no se aplicó (quedó el valor de reset).
3. Dejar el control quieto durante la calibración.
4. `v` activa la impresión de velocidades. Hacer giros de muñeca y anotar picos típicos.
   Ajustar `GESTO_UMBRAL_DPS` a ~la mitad del pico típico.
5. Opcional, ARRIBA/ABAJO por desplazamiento: `pio run -e wroom_bno055_despl -t upload`. `i` debe decir
   `arriba/abajo por desplazamiento`; `v` agrega `vert` (aceleración vertical sin gravedad, en g).
   Subir/bajar la mano entera rápido (~15 cm) da ARRIBA/ABAJO (umbral `DESPL_UMBRAL_G` = 1,5 g); girar la
   muñeca en pitch ya no los genera. Juego de prueba: `tools/juego-prueba/index.html`.
6. Verificar en el PC:
   - Un giro = un solo botón (la vuelta de la muñeca no debe generar el gesto contrario).
   - Cambio deliberado de sentido con una pausa breve sí genera los dos gestos.
   - Eje Y se mueve con el giro en pitch y vuelve a ~0 en reposo.
7. Volante (`VOLANTE=1`, por defecto): `i` dice `izq/der por inclinacion (volante, eje X)`; `v` agrega
   `volante <ángulo>° -> X <valor>`. Con el control ya montado en su caja, medir el cero una vez: control quieto
   en su posición neutra (apoyado en una mesa plana o como se sostiene para jugar) y enviar `z` (o **Medir el
   cero** en `tools/monitor-vivo` por USB). Queda en NVS; `i` lo muestra (`Volante: cero ... |a| de reposo ...`).
   Antes de `z`, calibrar el giroscopio con `c` y el control quieto: queda guardado y se usa al encender. Sin eso, al
   prender se calibra con la mano en el switch y el volante queda corrido varios grados (24-11: ~10°).
   Si el cable USB inclina la caja o mueve la placa (pasó el 24-11: +10,0° con cable contra ~3,3° sin él), usar
   `Z` en vez de `z`: con el switch en OFF y el USB conectado, enviar `Z`; desconectar el USB, dejar el control
   quieto en su posición neutra, encenderlo con el switch y no tocarlo por 15 s. Mide sin USB unos 5 s después de
   encender y reintenta hasta 20 s si se mueve (mientras tanto el volante no responde). Para comprobarlo, con
   el monitor por Bluetooth: X vuelve a 0 en reposo; o, después, por USB, `i`.

| Prueba | Resultado esperado |
|---|---|
| `c` con el control quieto (sobre la mesa) | `Giroscopio calibrado y guardado: sesgo ... (ruido ~0,1)`; `i`: `Giroscopio: ... guardado con c` |
| `c` moviéndolo | `Se movio durante la calibracion ...`, queda el sesgo anterior |
| Apagar y prender con el switch, moviendo el control al prender | `Giroscopio: sesgo guardado (c).` (no calibra); en reposo X = 0 igual |
| `z` con el control quieto en su posición neutra | `Cero guardado: cero ±x grados, \|a\| de reposo ~1 g` |
| `z` moviéndolo, o inclinado más de 15° | `No se guardo nada`, el cero anterior sigue |
| `Z` y luego `i`, con USB | `Cero al encender: desconectar el USB...`; `i` agrega `cero al encender pendiente (Z)`; no mide mientras siga el USB |
| `Z` dos veces | `Cero al encender cancelado. Queda el cero actual.` |
| Tras `Z`: sin USB, encender con el switch y dejarlo quieto 15 s | X = 0 en reposo; después, por USB, `i` muestra el cero nuevo y ya sin `pendiente` |
| Apagar y prender | `i` muestra el mismo cero |
| Control en su posición neutra, quieto | Ángulo dentro de ±3°, X = 0 |
| Inclinar a la derecha 20° y sostener | X positivo y estable (~13000), no vuelve a 0 |
| Inclinar 45° o más | X = 32767 (−32767 hacia la izquierda) |
| Inclinar rápido (volantazo) | X sigue al ángulo; no hay botón 1/2 ni 3/4 |
| Punta hacia arriba pasada la vertical, sin inclinar de lado | X cerca de 0, no salta al tope contrario |
| Giro rápido en pitch (saltar/agacharse) | Botón 3/4 como antes; X casi no cambia |
| Subir/bajar la mano sin girarla | X no llega al tope |

   Prueba de manejo: `tools/juego-conduccion/` (servirlo con `python3 -m http.server 8767 --directory
   tools/juego-conduccion` y abrir `http://localhost:8767` en Chrome/Brave/Firefox). Inclinar a la derecha debe
   llevar el auto a la derecha; el panel cuenta los saltos sin barrera (volantazos que disparan el botón 3) y los
   botones izq/der que no deberían llegar con `VOLANTE=1`.

   Si inclinar a la derecha da X negativo, cambiar `SIGNO_ROLL`. Si al inclinar el ángulo no cambia
   (o cambia al girar en otro sentido), revisar `EJE_ROLL` y `EJE_VERTICAL`.

## 3. Identidad de cada control y conexión (firmware final)
Con cualquier entorno (`c3_bno055` mientras no llega el GY-521). Se hace una vez por control, **antes de
emparejarlo**: Windows recuerda el nombre que vio al emparejar. En Linux (18-11), `bluetoothctl` muestra el
nombre nuevo sin re-emparejar, pero el dispositivo de entrada (evdev/js) conserva el anterior hasta
olvidar y volver a emparejar.
1. Monitor serie: un control nuevo dice `=== SurfCtrlXXXX ===` (4 hex de la MAC) y `Sin numero de control`.
2. Enviar `n1` (o `n2`, `n3`): guarda el número y reinicia. Pegar una etiqueta con el número en la carcasa.
   No hace falta tener la IMU conectada: los comandos funcionan mientras espera al sensor.
3. `i` muestra nombre, MAC, PCs emparejados y el PC conectado. La MAC debe ser la que muestra
   `bluetoothctl` en el PC.

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| `n2` | Reinicia y se anuncia como `SurfCtrl2`; `i` ya no dice `Sin numero` |
| `n2` de nuevo | `Ya es SurfCtrl2.`, sin reiniciar |
| `n0` | Reinicia como `SurfCtrlXXXX` |
| `n` y Enter | `n debe ir seguido de un digito...`, sin reiniciar ni cambiar el nombre |
| Conectado a un PC, escanear desde otro (`bluetoothctl scan on` o el celular) | No aparece mientras siga conectado; el monitor mostró `vigilante BLE: detener anuncio` al conectar |
| Desconectar el PC (apagar su BT) | Vuelve a aparecer en el escaneo del otro equipo en < 2 s |
| Reiniciar la ESP32 (EN) | El PC se reconecta solo en < 10 s, sin volver a emparejar |
| Celular con nRF Connect: conectar sin emparejar | A los 30 s: `vigilante BLE: cortar conexion sin emparejar`; el PC luego reconecta solo |
| Tres controles numerados encendidos a la vez | En "Agregar dispositivo" aparecen `SurfCtrl1`, `SurfCtrl2`, `SurfCtrl3` (los libres) |
| `o` y luego otra tecla (o Enter) | `Cancelado: no se borro nada.`; `i` sigue mostrando los mismos PCs emparejados |
| `o` y luego `s` | Reinicia; `i` muestra `PCs emparejados 0`. Olvidar el control en el PC y volver a emparejar: funciona |
| Entorno con IMU y el sensor desconectado | Repite `IMU ... no responde`, pero `n2`, `i` y `o`/`s` siguen funcionando (numerar sin sensor); responden con hasta ~1,6 s de retraso. Probado el 18-11 |
| PC que olvidó el control y vuelve a emparejar (sin `o`) | Empareja sin tocar el control |

## 4. Cargador TP4056 (después de cambiar R_PROG)
Con el módulo solo (sin Super Mini ni switch) y cualquier batería de litio de **una celda, 3,7 V nominal
y 4,2 V llena** (revisar la etiqueta: no sirve para LiFePO4 de 3,2 V). Cargar supervisado y sobre una
superficie que no se queme.
1. Sin USB ni batería, medir R_PROG entre el pin 2 y el pad −. Corriente esperada = 1200 / R_PROG (kΩ):
   3,9 kΩ → ~308 mA; 2 × 8,2 kΩ en paralelo (4,1 kΩ) → ~293 mA.
2. Medir la batería: entre 3,0 y 4,0 V se ve la corriente constante. Sobre ~4,1 V ya está en voltaje
   constante y la corriente es menor; bajo 2,9 V carga en goteo (~1/8 de la corriente).
3. Comprobar la polaridad del conector de la batería con el multímetro (los colores no siempre
   coinciden con la placa) y conectarla a B+/B−.
4. Alimentar por el USB-C con un cargador de celular **USB-A y cable A→C**: siempre da 5 V. Con un
   cargador USB-C y cable C→C, el cargador solo entrega 5 V si el módulo trae las resistencias de 5,1 kΩ
   en CC; si no se enciende ningún LED, usar A→C. Los cargadores rápidos se quedan en 5 V porque el
   módulo no negocia QC/PD. No usar adaptadores que fuercen 9/12 V: el TP4056 admite 8 V como máximo.
5. Corriente sin cortar nada: voltímetro entre el pin 2 y el pad −. En corriente constante V_PROG ≈ 1 V
   e I = 1200 × V_PROG / R_PROG. Confirmar una vez con el amperímetro en serie entre B+ y el + de la
   batería, en la escala de 10 A (300 mA queman el fusible de la escala de 200 mA).
   El amperímetro solo sirve en corriente constante (V_PROG ≈ 1 V, batería bajo ~4,0 V). En voltaje
   constante (V_PROG < 1 V) la corriente depende de unas decenas de mV entre los 4,2 V del chip y la
   batería, y la resistencia del amperímetro y sus cables la reduce mucho. Pasó el 20-11 con una
   batería casi llena (OUT ≈ 4,1 V): V_PROG 0,74 V (≈ 217 mA) sin amperímetro y 0,07 A con él.

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| R_PROG en frío | 3,9–4,1 kΩ |
| USB sin batería | Un LED fijo y el de carga parpadeando (normal sin batería, datasheet pág. 3) |
| Batería entre 3,0 y 4,0 V | LED de carga encendido; V_PROG ≈ 1 V; amperímetro 0,26–0,33 A |
| Temperatura tras 15 min | Batería apenas tibia; el chip tibio, se puede tocar |
| Fin de carga | Cambia el LED; la corriente cae a ~30 mA antes de cortar; batería en 4,14–4,26 V |
| OUT+/OUT− con la batería conectada | Mismo voltaje que la batería |

## 5. Cubierta impresa sobre la caja IP65
Modelo y STL en `hardware/cubierta/` (diseño: `docs/superpowers/specs/2026-11-24-cubierta-estetica-design.md`,
sobre `2026-11-20-cubierta-ip65-design.md`). Hay dos versiones: con tornillos (esta sección) y pegada
(`hardware/cubierta/entrega/instrucciones-pegada.pdf`).
Antes de imprimir: `python3 hardware/cubierta/probar.py` (48/48, las dos versiones). Imprimir en PLA negro,
boquilla de 0,4 y capa de 0,2, 6 perímetros, 12 capas arriba y abajo y relleno ≥ 40 % (las paredes de 2,4 quedan
macizas; las de 4,4 y 5,5, con relleno), sin soportes, con las STL tal como salen (la cubierta de la tapa va con el techo en la cama).
Las dos piezas se aprietan con los tornillos de los 4 postes de las esquinas: arriba los de la tapa, de
**20 mm** en vez de 16, y abajo un tornillo con separador desde cada agujero del fondo. Cada pieza lleva
tapones que llenan los rebajes de la caja, y la cabeza aprieta en un rebaje de la pieza con 1,2 mm de PLA
debajo.
0. Prototipo (recomendado, 01-12): `hardware/cubierta/entrega/cubierta-prototipo.zip` trae la funda y la tapa
   con tornillos y `PROTOTIPO.pdf`: perfil borrador (capa 0,28, 2 paredes, 15 %; ~55 g, ~1–3 h según la Creality)
   y qué revisar, incluido cómo se siente en la mano. Si calza, los pasos 1–3 se pueden saltar. Para la Ender-3 V3 SE
   ya está laminado: `hardware/cubierta/entrega/prototipo-ender3v3se/proto_cubierta.gcode` (OrcaSlicer 2.5.3 con los
   perfiles oficiales de Creality, Hyper PLA a 210 °C, 1 h 48 min, 54 g; cómo repetirlo en su `LEEME.md`).
1. Imprimir `tapones.stl` (marco con los 4 tapones, ~10 min). Apoyarlo sobre la tapa, con los tapones
   hacia abajo: los 4 tienen que entrar en los rebajes de los tornillos. Repetir en el fondo, en los 4
   agujeros de las esquinas. Si no entran, corregir `tapa_tornillo_sep_x`/`_y` o `tapon_d` en
   `cubierta.scad`.
2. Imprimir `anillo.stl` y deslizarlo en la base desde el fondo **hasta la junta**, y en la tapa desde
   arriba hasta la junta. Juzgar en el punto más apretado: la caja puede ser algo cónica por el molde, y
   un anillo que se siente suelto cerca del fondo puede trabarse arriba. Si queda apretado, subir
   `holgura` en `cubierta.scad` (de a 0,05 mm); si queda suelto, bajarla. Exportar de nuevo con
   `python3 hardware/cubierta/probar.py --exportar`.
3. Imprimir `frente.stl` (los primeros 10 mm de la funda) y calzarlo en **cada caja** desde abajo: el cable
   del cargador entra hasta el fondo, la perilla del switch se ve y se mueve con el dedo, y la pieza queda
   apoyada en la pared (las cabezas M2 no la empujan: el bolsillo supone hasta 1,6 mm). Si una caja tiene el
   USB-C o el switch corridos, cambiar `usb_y`/`usb_z` o `switch_y`/`switch_z` y exportar la funda de esa caja.
4. Imprimir `funda.stl` y `tapa.stl`. Si la rosca no pasa por el agujero de Ø 3,8 de los tapones,
   repasarlo con una broca de 4 mm.
5. Indicador: perforar las tapas que falten con `hardware/cubierta/entrega/plantilla-indicador.pdf`,
   **opción B** (la cubierta trae los agujeros en ese lado). Pegar el módulo por dentro con el chip apoyado
   en el techo. Medir cuánto asoman el botón y los LEDs sobre la tapa: con ~2 mm o más, el botón queda casi
   al ras de la cubierta; con menos de ~1,5 mm queda hundido y hay que agregar un pulsador impreso.
6. Armar: la funda con los 4 tornillos de abajo y la cubierta de la tapa con los 4 de arriba. Apretar
   hasta que asienten, sin forzar: es PLA. Abajo, la cabeza queda 3,7 mm más afuera que asentada en el
   rebaje (2,5 + 1,2 mm), así que el tornillo entra eso menos en el separador. Si queda con poca rosca,
   usar uno ~2 mm más largo. Enchufar el cable del cargador, mover el switch con el dedo y apretar el
   botón del indicador.

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| Placa de tapones | Los 4 tapones entran en los rebajes de la tapa y en los del fondo |
| Anillo | Entra a mano en la base y en la tapa, sin forzar |
| Frente | En cada caja: el cable entra hasta el fondo, la perilla se mueve y la pieza queda apoyada en la pared |
| Funda | Las cabezas de los separadores pasan por sus agujeros y la caja queda plana sobre el piso |
| Junta | La tapa cierra igual que sin cubierta |
| Tornillos | Las 2 piezas quedan firmes, sin juego, y el PLA no se agrieta alrededor de las cabezas |
| USB-C | El cable del cargador Xiaomi entra hasta el fondo y se enciende el LED del TP4056 |
| Switch | La perilla se mueve con el dedo a ON y a OFF |
| Abrir | Sacando los 4 tornillos de arriba, la tapa sale con su cubierta y la funda queda puesta |
| Indicador | Por la ranura se ven los 4 LEDs y el botón se aprieta con el dedo por su agujero |

## 6. Mantención por Bluetooth (comandos y OTA)
Firmware con `src/mantencion.*` (24-11) en un control emparejado y conectado al PC. Preparación del PC (una vez):
`python3 -m venv tools/ble/.venv && tools/ble/.venv/bin/pip install -r tools/ble/requirements.txt`. Los comandos
van con `tools/ble/.venv/bin/python tools/ble/surfctrl.py <comando>`; con más de un control conectado, agregar
`--control SurfCtrl2`. La primera vez que un control recibe este firmware (por USB) BlueZ puede seguir con la tabla
GATT vieja y el control puede perder el emparejamiento (24-11: `i` por serie decía `PCs emparejados 0`, BlueZ marcaba
`Connected: yes` sin enlace real y registraba "Unlikely Error"). Si `surfctrl.py i` no ve el servicio o se queda
esperando: `bluetoothctl remove <MAC>` (puede quedarse colgado intentando desconectar; el dispositivo igual sale de
la lista) y emparejar con un agente activo, porque sin agente BlueZ rechaza el emparejamiento que pide el control
(`No agent available for request type 2`): en `bluetoothctl`, `agent NoInputNoOutput`, `default-agent`,
`scan le`, `pair <MAC>`, `trust <MAC>`. Después `i` por serie debe decir `PCs emparejados 1`, también tras reiniciar.

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| `surfctrl.py i` | El texto de `i`; `Firmware MD5` igual a `md5sum .pio/build/<entorno>/firmware.bin`. Después el gamepad sigue conectado (`bluetoothctl info` → `Connected: yes`, el juego responde) |
| `surfctrl.py z` en los primeros 2 min tras encender, control quieto en su posición neutra | `Cero guardado: ...`; luego X = 0 en reposo |
| `surfctrl.py z` pasados 2 min | `z no se acepta por BLE pasados 120 s...`; `i` muestra el mismo cero |
| `surfctrl.py ota .pio/build/c3_supermini/firmware.bin` en la ventana | Llega a 100 % y `OTA lista ... MD5 verificado`; el control reinicia, el PC lo reconecta solo y `i` muestra el MD5 nuevo, la otra partición (`app0` ↔ `app1`) y el mismo número y cero. Probado el 24-11: 656 KB en 9–10 s |
| La misma OTA pasados 2 min | `El control rechazó la OTA: fuera de la ventana de mantención...` |
| `surfctrl.py ota .../firmware.factory.bin` | Se rechaza en el PC, sin conectarse al control |
| Ctrl+C a mitad de la OTA | `OTA cancelada` en la serie; sigue el firmware anterior (`i`: mismo MD5) |
| Apagar el control a mitad de la OTA | Al encender arranca el firmware anterior: la imagen incompleta nunca se activa |

## 7. Juego real para dos: SuperTuxKart con el puente
SuperTuxKart pide mantener "acelerar" y el control solo manda pulsos, así que `tools/puente-juegos/puente.py` crea por
cada SurfCtrl un control virtual (identidad de mando de Xbox 360): inclinar = stick izquierdo X, gesto ARRIBA = A,
gesto ABAJO = marcha atrás 1,2 s (suelta Y y mantiene X: frenar, y detenido retrocede; 03-12: con el acelerador
siempre apretado no se podía salir de una pared), y Y (más RT) apretados mientras el acelerador automático esté
encendido (Enter lo alterna). Con un
mando de Xbox, SuperTuxKart 1.4 acelera con Y (`initSDLMapping()` en `src/input/gamepad_config.cpp`), que en los
menús no hace nada. SDL lee los botones por eventos: si el juego abre el control con Y ya apretado no lo ve (03-12: los
karts no avanzaban), así que el puente suelta y aprieta Y cada 1 s en dos reportes seguidos. En `~/.config/supertuxkart/config-0.10/input.xml`, con el juego cerrado (03-12): en
`"Xbox 360 Controller"` fire = id 0 (A, gesto ARRIBA; en menús elige), nitro = id 1 (B; el puente ya no lo manda),
lookBack = id 9 (L3, nunca), y `enabled="false"` en los gamepads `SurfCtrlN` originales (el puente los
tiene tomados). Los `id` son índices crudos de botón del control virtual: A 0, B 1, X 2, Y 3, LB 4, RB 5.
Preparación (una vez, en el PC del juego):
```bash
sudo apt install supertuxkart python3-evdev
echo 'KERNEL=="uinput", GROUP="input", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/99-uinput.rules
sudo udevadm control --reload-rules && sudo udevadm trigger
```
(El usuario debe estar en el grupo `input`.) Uso: encender los dos controles, abrir el puente
(`python3 tools/puente-juegos/puente.py`) y después SuperTuxKart.

| Prueba | Resultado esperado |
|---|---|
| Abrir el puente con los dos controles conectados | Una línea `SurfCtrlN (...) -> control virtual` por control |
| Gesto ARRIBA / ABAJO | El puente imprime `ARRIBA -> A` / `ABAJO -> marcha atrás 1.2 s` |
| Kart contra una pared | Gesto ABAJO: retrocede ~1 s y vuelve a acelerar solo |
| SuperTuxKart, pantalla de karts | Cada jugador se une con su control |
| En carrera | Inclinar dobla en proporción, el kart acelera solo, los gestos usan las acciones asignadas |
| Ctrl+C en el puente | Los SurfCtrl vuelven a verse como gamepads normales |

### DerrapeTotal (juego de karts en el navegador, artefacto de claude.ai)
Mismo puente con otro perfil: `python3 tools/puente-juegos/puente.py --juego derrape`, y después abrir el juego en
Chrome o Brave. El juego lee la Gamepad API con el mapeo estándar (03-12): acelera con A o RT, frena con B (detenido,
retrocede hasta −12), ítem con LB o Y (con él se une cada jugador), confirma con A, derrapa con RB o X, y gira con
`axes[0]` descontando una zona muerta de 0,18. El perfil mantiene RT (Y no, porque es el ítem), manda A + LB con el
gesto ARRIBA (confirmar y unirse en los menús, ítem en carrera), B 1,2 s con el gesto ABAJO (marcha atrás; en los
menús, volver) y corre el eje para compensar esa zona muerta: el giro que usa el juego queda igual al del control
(sin eso, el kart recién doblaría con ~10,6° de inclinación). El derrape queda sin gesto.

| Prueba | Resultado esperado |
|---|---|
| Abrir el juego con el puente corriendo, gesto ARRIBA | El juego avisa `Mando N conectado` |
| Pantalla "Elige piloto", gesto ARRIBA en cada control | Cada jugador se une con su control |
| En carrera | El kart acelera solo, inclinar dobla en proporción, ARRIBA usa el ítem |
| Kart contra una pared | Gesto ABAJO: retrocede ~1 s y vuelve a acelerar solo |

## 8. Modo inclinación (adelante/atrás como eje)
Firmware con `src/modo.*` (17-12). Por BLE (`surfctrl.py`), en los 2 min después de encender. Para ver X e Y en
grados sin `fuzz`, leer evdev con `EVIOCSABS` (`fuzz` 0), como en "Lectura de X en Linux".

### Criterios de aceptación
| Prueba | Resultado esperado |
|---|---|
| `i` con un control recién cargado | `Modo: gestos` (por defecto) |
| `m1` | `Modo inclinacion: ...`; `i` muestra `Modo: inclinacion` y `Cabeceo: cero` |
| `m2` o `m` y Enter | `m debe ir seguido de 0 (gestos) o 1 (inclinacion). No se cambio nada.` |
| `z` en `m1`, control quieto y neutro | `Cero guardado: cero ..., cabeceo ..., ...` |
| `m1`: inclinar adelante/atrás hasta el tope y sostener | Y llega a ∓32767 y se mantiene mientras está inclinado (es ángulo, no velocidad); vuelve a ~0 |
| `m1`: giros rápidos adelante/atrás | No salen botones 3/4 |
| `m0` | Vuelven los gestos (botones 3/4) y Y es la velocidad de giro |
| Apagar y encender | Queda el último modo |

Probado el 17-12 en `SurfCtrl3` (OTA a MD5 84d87410): en `m0`, 15 gestos (8 saltos, 7 agacharse); en `m1`, Y sostenido
en +45° hasta 4,4 s y en −45°, sin botones; `m1`/`m0` aceptados por BLE; `c` +2,85 / +2,33 / −2,02 °/s, `z` cero −1,2°
y cabeceo −0,2°.

## 9. Windows: emparejar, JoyToKey y OTA
Para comprobar en Windows lo que el README dice en "Windows: JoyToKey y OTA". En un PC con dos sistemas, al
emparejar en Windows los controles dejan de conectarse en Linux hasta volver a emparejarlos allí (y al revés).

Preparación en Windows:
1. Descargar el repositorio desde GitHub (Code → Download ZIP) y extraerlo en `C:\` → queda `C:\surfctrl-firmware-main`.
2. Instalar Python ≥ 3.10 desde python.org con **Add python.exe to PATH**.
3. En PowerShell, en esa carpeta: `py -m venv tools\ble\.venv` y `tools\ble\.venv\Scripts\pip install -r tools\ble\requirements.txt`.
4. Anotar lo que pase en `tools\ble\resultados-windows.txt` (un número por prueba, OK o lo que se vio).
5. Para volver a Linux, usar **Reiniciar** (no Apagar): así Windows no deja la partición hibernada.

### Criterios de aceptación
| # | Prueba | Resultado esperado |
|---|---|---|
| 1 | Emparejar `SurfCtrl1` en Configuración → Bluetooth | Aparece, empareja sin PIN y queda "Conectado" |
| 2 | `joy.cpl` → Propiedades, inclinar a los lados y hacer gestos | La cruz se mueve con X; los gestos encienden el botón 3 / 4 y la POV arriba / abajo |
| 3 | `tools\ble\.venv\Scripts\python tools\ble\surfctrl.py diagnostico` | Lista el control "con servicio de mantención", su `i` completo y `Guardado en ...diagnostico.txt` |
| 4 | Después de 3, volver a `joy.cpl` | El control sigue respondiendo (no se cortó el gamepad) |
| 5 | Apagar los demás controles, apagar y prender `SurfCtrl1`, y antes de 2 min: `surfctrl.py --control SurfCtrl1 ota firmware\surfctrl-c3_supermini.bin` | Llega a 100 %, `OTA lista ... MD5 verificado`; reconecta solo y `i` muestra la otra partición (`app0` ↔ `app1`) |
| 6 | Dentro de la ventana que abre el reinicio de 5: `m1`, inclinar adelante/atrás en `joy.cpl`, y `m0` | En `m1` la cruz sube/baja con la inclinación y no hay botones 3/4; en `m0` vuelven los gestos |
| 7 | JoyToKey: Button 3 → ↑, Button 4 → ↓, Stick1 ← / → → ← / →; abrir el Bloc de notas | Inclinar escribe flechas mientras se mantiene; 10 giros rápidos hacia arriba dan 10 ↑ (ninguno perdido) |
| 8 | Emparejar los 3 y fijar su número en Settings → Configure joysticks → Advanced setting for each device; cerrar y abrir JoyToKey | Cada SurfCtrl queda en su número y con sus teclas |
| 9 | `surfctrl.py diagnostico` al final | Los 3 listados con su `i` |

Al volver a Linux: leer `diagnostico.txt` y `resultados-windows.txt` desde la partición de Windows y volver a
emparejar los controles en Linux (§6, con agente).
