# SurfCtrl: controles de mano por Bluetooth

Cada SurfCtrl es un control que se sostiene en una mano. **Inclinarlo** a los lados funciona como volante y
un **giro rápido de muñeca** hacia arriba o hacia abajo es un gesto (saltar / agacharse). Se conecta al PC o
al celular por **Bluetooth LE como gamepad genérico**: no hay que instalar drivers y cualquier juego o motor
que lea gamepads lo ve.

Hay 3 controles: `SurfCtrl1`, `SurfCtrl2` y `SurfCtrl3`, cada uno con su número pegado en la carcasa.

Este repositorio tiene el firmware, el binario listo para actualizar por OTA, la herramienta de mantención por
Bluetooth, un puente para juegos que piden mantener botones apretados y el diseño de las cajas impresas.

## Contenido

| Ruta | Qué es |
|---|---|
| `firmware/` | Firmware ya compilado (`surfctrl-c3_supermini.bin`) y su MD5: lo que se carga por OTA |
| `tools/ble/surfctrl.py` | Comandos y actualización del firmware por Bluetooth (Linux y Windows) |
| `tools/puente-juegos/puente.py` | Convierte cada SurfCtrl en un mando de Xbox virtual, para juegos que piden mantener un botón (Linux) |
| `src/`, `include/config.h`, `platformio.ini` | Código del firmware (PlatformIO, Arduino-ESP32); todo lo ajustable está en `config.h` |
| `test/host/` | Pruebas de la lógica del firmware que corren en el PC |
| `docs/HARDWARE.md`, `docs/conexiones.svg` | Conexiones, batería, cargador y montaje |
| `docs/PRUEBAS.md` | Plan de pruebas paso a paso (las secciones que usan juegos de prueba del navegador se refieren a herramientas que no están en este repositorio) |
| `hardware/cubierta/` | Cubierta impresa sobre la caja IP65 (controles 1 y 2) |
| `hardware/caja/` | Caja impresa completa (control 3) |

## Inicio rápido (para hacer un juego)

1. Encender el control con el switch.
2. Emparejarlo como cualquier dispositivo Bluetooth: aparece como `SurfCtrlN` (ver [Emparejar](#emparejar)).
3. En el juego, leerlo como gamepad: **eje 0** = volante, **botón índice 2** = ARRIBA (saltar), **botón
   índice 3** = ABAJO (agacharse). Los botones son **pulsos de 80 ms**: hay que detectar cuándo se aprietan, no
   cuánto tiempo están apretados (ver [Usar los controles en un juego](#usar-los-controles-en-un-juego)).
4. Si el juego necesita adelante/atrás como un eje (por ejemplo, acelerar y frenar inclinando), pasar el control
   al **modo inclinación** con `surfctrl.py m1` (ver [Modos](#modos-adelanteatrás-como-gestos-o-como-eje)).

## Qué manda el control

Es un gamepad HID genérico (`VID e502`, `PID bbab`) con 4 botones, 2 ejes y una cruceta (hat). Lo que hace el
movimiento adelante/atrás depende del [modo](#modos-adelanteatrás-como-gestos-o-como-eje) (`m0` por defecto).

| Entrada HID | Qué es | Valores |
|---|---|---|
| Eje X | **Volante**: inclinación lateral respecto de la gravedad | −32767..32767 = −45°..+45°. Positivo = inclinado a la derecha. ±3° alrededor del cero no mueven nada (zona muerta). Pasado ±45° queda en el tope |
| Eje Y, modo gestos (`m0`) | Velocidad de giro en cabeceo (pitch) | −32767..32767 = −500..+500 °/s. 0 = quieto |
| Eje Y, modo inclinación (`m1`) | **Inclinación adelante/atrás** respecto de la gravedad | Igual que X: ±32767 = ±45°, zona muerta ±3°. Positivo = punta hacia arriba; inclinar hacia adelante (punta abajo) da negativo, como empujar un stick hacia adelante |
| Botón 3 | **ARRIBA**: giro rápido de muñeca hacia arriba | Pulso: apretado 80 ms y suelto. Solo en modo gestos |
| Botón 4 | **ABAJO**: giro rápido de muñeca hacia abajo | Pulso de 80 ms. Solo en modo gestos |
| Botones 1 y 2 | IZQUIERDA / DERECHA | Con el volante activo (por defecto) **no salen de los movimientos**: solo con los comandos de prueba `a`/`d`. No usarlos en un juego |
| Hat (cruceta) | Misma dirección que el gesto, durante el pulso | Arriba/abajo durante 80 ms y vuelve al centro |

- Un gesto se reconoce cuando el giro pasa de **300 °/s** (`GESTO_UMBRAL_DPS` en `config.h`). Tras un gesto hay
  250 ms de bloqueo y el giro de vuelta no cuenta como gesto contrario.
- Los ejes se envían cada 20 ms y solo cuando cambian: unos 40–50 reportes por segundo. En modo inclinación, con el
  control quieto dentro de la zona muerta, X e Y no cambian y no se envía nada: es normal.
- El cero de cada eje es la posición neutra medida con el comando `z` ([Calibración](#calibración)).
- No hay botones Start/Select.

## Modos: adelante/atrás como gestos o como eje

| Modo | Comando | Adelante/atrás | Eje Y | Botones 3/4 |
|---|---|---|---|---|
| Gestos (por defecto) | `m0` | Giro rápido = saltar / agacharse | Velocidad de giro (±500 °/s) | Sí |
| Inclinación | `m1` | Inclinar = eje analógico, igual que el volante | Ángulo (±45°) | No: un movimiento brusco no salta |

El modo se cambia por Bluetooth, sin cables ni compilar, y queda guardado en el control (sobrevive a apagarlo y a
actualizar el firmware). Por Bluetooth se acepta en los **primeros 2 minutos después de encender** el control
(ver [Mantención por Bluetooth](#mantención-por-bluetooth)):

```bash
tools/ble/.venv/bin/python tools/ble/surfctrl.py --control SurfCtrl2 m1   # adelante/atrás = eje Y
tools/ble/.venv/bin/python tools/ble/surfctrl.py --control SurfCtrl2 z    # cero de los dos ejes (quieto, neutro)
tools/ble/.venv/bin/python tools/ble/surfctrl.py --control SurfCtrl2 m0   # volver a saltar/agacharse
```

- Después de pasar a `m1`, medir el cero con `z` una vez: en modo inclinación `z` mide también el cero
  adelante/atrás. En modo gestos ese cero no se usa.
- `i` muestra el modo actual (línea `Modo:`) y, en `m1`, el cero del cabeceo.
- No cambia la cantidad de ejes ni de botones, así que **no hay que volver a emparejar**.
- Cada control tiene su propio modo: con 3 controles, cambiarlo en los 3.

## Ajustar la sensibilidad

**En el juego, sin tocar el firmware** (lo más simple):

- **Volante e inclinación:** `axes[0]` (y `axes[1]` en `m1`) llegan de −1 a 1 = ±45°. Multiplicarlos (por ejemplo
  ×1,5 y recortar a ±1) hace que lleguen al tope con 30°; también se puede agregar una zona muerta o una curva propia.
- **Gestos con otro umbral:** en modo gestos, `axes[1]` es la velocidad de giro adelante/atrás (±1 = ±500 °/s). El
  juego puede detectar sus propios saltos con el umbral que quiera (por ejemplo, `axes[1] > 0.4` = 200 °/s) en vez de
  usar los botones 3/4.

**En el firmware** (`include/config.h`; después [compilar](#compilar) y cargar por
[OTA](#actualizar-el-firmware-por-ota)):

| Constante | Valor | Qué cambia |
|---|---|---|
| `GESTO_UMBRAL_DPS` | 300 | Qué tan rápido hay que girar la muñeca para que cuente como gesto (más bajo = más sensible) |
| `GESTO_BLOQUEO_MS` | 250 | Tiempo mínimo entre dos gestos |
| `VOLANTE_MAX_GRADOS` | 45 | Inclinación que lleva X (e Y en `m1`) al tope |
| `VOLANTE_ZONA_MUERTA_GRADOS` | 3 | Cuánto se puede mover sin que el eje reaccione |
| `VOLANTE_TAU_S` | 0,3 | Suavizado del ángulo: más corto responde antes, más largo tiembla menos |

Un cambio en el firmware vale para todos los controles a los que se le cargue; los ajustes en el juego, solo para ese
juego.

## Emparejar

**Reglas del control**

- Se conecta a **un equipo a la vez**. Mientras está conectado no se anuncia, así que otro equipo no lo ve.
- Al encenderlo, el último equipo emparejado que esté cerca con el Bluetooth activo lo **reconecta solo** en unos
  6 s. Para usarlo en otro equipo, apagar el Bluetooth del anterior (o alejarlo).
- Recuerda hasta **3 equipos**. Según el código de NimBLE, al emparejar un cuarto borra el más antiguo, que tendría
  que olvidarlo y volver a emparejar (sin probar).
- Si un equipo se conecta y no empareja (cifra el enlace) en **30 s**, el control lo corta. Así un celular que solo
  curiosea no ocupa el único lugar. Al emparejar desde la configuración de Bluetooth no se nota.
- No pide PIN.

**Windows:** Configuración → Bluetooth y dispositivos → Agregar dispositivo → Bluetooth → `SurfCtrlN`. Debería
quedar como control de juego (se revisa con `joy.cpl`).

**Linux con escritorio:** desde la configuración de Bluetooth, como cualquier dispositivo.

**Linux solo por terminal:** hace falta un agente, porque sin él BlueZ rechaza el emparejamiento (`No agent
available for request type 2`):

```bash
bluetoothctl
```

y dentro de `bluetoothctl`:

```
agent NoInputNoOutput
default-agent
scan le
pair 44:7B:30:85:20:B2
trust 44:7B:30:85:20:B2
```

**Android:** Ajustes → Bluetooth → Vincular dispositivo nuevo → `SurfCtrlN`. Android acepta gamepads Bluetooth LE
genéricos y varios a la vez.

**iPhone / iPad: no sirve.** iOS solo acepta en los juegos mandos MFi, de Xbox, PlayStation o el Switch Pro.

Probado: Linux (BlueZ), los 3 controles conectados al mismo PC a la vez, 75 s sin cortes y una carrera de 10 min
en SuperTuxKart sin desconexiones (16-12-2026). Windows y Android deberían funcionar como con cualquier gamepad
Bluetooth, pero todavía no se han probado con estos controles.

## Usar los controles en un juego

**En el navegador (Gamepad API).** El navegador muestra el control recién después de recibir una entrada:
pedir al jugador que lo incline o haga un gesto. Como los botones son pulsos de 80 ms, conviene leer los mandos
cada ~8 ms (no solo en cada cuadro de dibujo) y quedarse con el flanco de subida:

```js
// Linux (Chrome/Brave): el mapeo no es "standard" y los botones HID 1–4 son buttons[0..3].
const ARRIBA = 2, ABAJO = 3;
const antes = new Map();  // índice del mando -> botones del ciclo anterior

setInterval(() => {
  for (const pad of navigator.getGamepads()) {
    if (!pad || !/SurfCtrl/.test(pad.id)) continue;      // el id trae el nombre: "SurfCtrl2 (Vendor: e502 ...)"
    const volante = pad.axes[0];                         // -1 = 45° a la izquierda ... +1 = 45° a la derecha
    const ahora = pad.buttons.map(b => b.pressed);
    const previo = antes.get(pad.index) || [];
    if (ahora[ARRIBA] && !previo[ARRIBA]) saltar(pad.index, volante);
    if (ahora[ABAJO] && !previo[ABAJO]) agacharse(pad.index, volante);
    antes.set(pad.index, ahora);
  }
}, 8);
```

La numeración de los botones depende del sistema y del navegador. En Linux está comprobada así. En Windows y
Android no se ha revisado: si el navegador entrega el mando con `pad.mapping === "standard"`, el botón HID 3
podría no aparecer y la cruceta quedaría en `buttons[12]` (arriba) y `buttons[13]` (abajo). Como el hat apunta
igual que el gesto durante el pulso, leer también la cruceta hace el juego más robusto. Para ver qué entrega un
sistema, escribir `navigator.getGamepads()` en la consola del navegador después de mover el control.

**En un motor (Unity, Godot, SDL, pygame...).** Se ve como joystick genérico: botones 0–3 en el orden HID
(ARRIBA = 2, ABAJO = 3), eje 0 = volante, eje 1 = cabeceo. En Linux, evdev entrega `BTN_SOUTH`, `BTN_EAST`,
`BTN_C` y `BTN_NORTH` para los botones 1–4, `ABS_X`/`ABS_Y` para los ejes y `ABS_HAT0X`/`ABS_HAT0Y` para la
cruceta. evdev le pone un `fuzz` de 255 a los ejes: al volver al centro, X puede quedar en un valor intermedio
de hasta ~255 (menos del 1 % del rango). En un juego no se nota. No se ha probado en Unity ni en Godot.

**Con teclado.** Para juegos que solo usan teclado, un mapeador convierte los botones y el eje en teclas:
JoyToKey en Windows (paso a paso en [Windows](#windows-joytokey-y-ota)) o AntiMicroX en Linux. Con 3 controles, el
juego tiene que aceptar 3 juegos de teclas distintos.

**Juegos que piden mantener un botón** (por ejemplo, acelerar en un juego de carreras): el control solo manda
pulsos, así que en Linux está `tools/puente-juegos/puente.py`. Por cada SurfCtrl conectado crea un mando de Xbox
360 virtual: inclinar = stick izquierdo, ARRIBA = botón A, ABAJO = marcha atrás durante 1,2 s, y el acelerador
queda apretado solo. Toma los SurfCtrl originales en exclusiva mientras corre.

```bash
sudo apt install python3-evdev
echo 'KERNEL=="uinput", GROUP="input", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/99-uinput.rules
sudo udevadm control --reload-rules && sudo udevadm trigger
python3 tools/puente-juegos/puente.py            # abrir antes que el juego; Ctrl+C lo cierra
```

El usuario tiene que estar en el grupo `input`. Hay perfiles para SuperTuxKart (`--juego stk`, por defecto) y
para un juego de karts en el navegador (`--juego derrape`); `--ganancia 1.5` llega al tope del stick con 30° en
vez de 45°. Detalles: `docs/PRUEBAS.md` §7. El puente es solo para Linux.

## Windows: JoyToKey y OTA

> Estado (17-12-2026): preparado; la prueba en Windows (`docs/PRUEBAS.md` §9) está pendiente.

### Emparejar y comprobar

1. Configuración → Bluetooth y dispositivos → Agregar dispositivo → Bluetooth → `SurfCtrlN`. No pide PIN.
2. Comprobar que Windows lo ve como gamepad: tecla Windows + R → `joy.cpl` → elegir el SurfCtrl → **Propiedades**.
   Al inclinar a los lados se mueve la cruz (eje X); en modo gestos, un giro rápido de muñeca enciende el botón 3 o
   el 4 por un instante, y la cruceta (POV) apunta arriba o abajo. Windows puede mostrar un nombre genérico en vez
   de `SurfCtrlN`: es normal.

### JoyToKey (teclas desde el control)

[JoyToKey](https://joytokey.net/en/) es shareware: se puede usar sin límites para probar y pide una licencia para
seguir usándolo. Instalador oficial: <https://joytokey.net/download/JoyToKeySetup_en.exe>.

1. Con los controles encendidos y conectados, abrir JoyToKey. Cada control aparece como una pestaña (Joystick 1, 2,
   3...), con el nombre del dispositivo.
2. **Fijar qué control es cada número** (Windows puede cambiar el orden al reiniciar): menú **Settings** →
   **Configure joysticks** → pestaña **2. Advanced setting for each device** → asignar a cada SurfCtrl su número
   preferido (por ejemplo SurfCtrl1 → Joystick 1).
3. En la pestaña de cada joystick, hacer doble clic en una fila de la derecha y apretar la tecla que debe
   simular:

   | Fila de JoyToKey | Movimiento | Ejemplo jugador 1 | Jugador 2 | Jugador 3 |
   |---|---|---|---|---|
   | Stick1: ← | Inclinar a la izquierda | ← | A | J |
   | Stick1: → | Inclinar a la derecha | → | D | L |
   | Button 3 | Giro rápido hacia arriba (saltar), modo gestos | ↑ | W | I |
   | Button 4 | Giro rápido hacia abajo (agacharse), modo gestos | ↓ | S | K |
   | Stick1: ↑ / ↓ | Inclinar adelante / atrás, solo en modo inclinación (`m1`) | ↑ / ↓ | W / S | I / K |

   En modo gestos no asignar Stick1 ↑ / ↓: el eje Y es una velocidad y daría pulsaciones falsas. En modo
   inclinación, inclinar hacia adelante es Stick1 ↑.
4. **Umbral de inclinación:** pestaña **Options** del perfil → **Threshold for input** (también por dispositivo en
   Configure joysticks → Advanced setting → Threshold for analog input). Es el % de inclinación desde el que la
   flecha cuenta como apretada: con el control, 100 % = 45°, así que 30 % ≈ 16°.
5. Los gestos llegan como un toque corto de la tecla (unos 80 ms), igual que apretarla y soltarla rápido. Si un juego
   necesita la tecla apretada más tiempo, ver [Juegos que piden mantener un
   botón](#usar-los-controles-en-un-juego) (en Windows no hay puente: el juego tiene que aceptar toques).

### Comandos y OTA en Windows

`surfctrl.py` funciona igual que en Linux (ver [Mantención por Bluetooth](#mantención-por-bluetooth) y
[OTA](#actualizar-el-firmware-por-ota)); solo cambian la instalación y las rutas.

1. Instalar Python 3.10 o más nuevo desde <https://www.python.org/downloads/> (marcar **Add python.exe to PATH**).
2. Descargar este repositorio (Code → Download ZIP en GitHub, o `git clone`) y abrir una terminal (PowerShell) en
   su carpeta.
3. Una vez:

   ```powershell
   py -m venv tools\ble\.venv
   tools\ble\.venv\Scripts\pip install -r tools\ble\requirements.txt
   ```

4. Con el control emparejado y conectado:

   ```powershell
   tools\ble\.venv\Scripts\python tools\ble\surfctrl.py --control SurfCtrl1 i
   tools\ble\.venv\Scripts\python tools\ble\surfctrl.py --control SurfCtrl1 ota firmware\surfctrl-c3_supermini.bin
   ```

   La OTA, igual que en Linux, dentro de los 2 minutos después de encender el control y de a un control a la vez.
5. Si algo falla, `tools\ble\.venv\Scripts\python tools\ble\surfctrl.py diagnostico` muestra el sistema, los
   controles conectados y el estado de cada uno, y lo guarda en `tools\ble\diagnostico.txt` para enviarlo.

Si un control deja de conectarse o `surfctrl.py` no ve su servicio de mantención: Configuración → Bluetooth y
dispositivos → el SurfCtrl → **Quitar dispositivo**, y volver a emparejarlo.

**PC con dos sistemas (Windows y Linux):** cada sistema genera sus propias claves al emparejar, y el control guarda
una sola entrada por PC. Al emparejarlo en uno, el otro deja de conectarse hasta volver a emparejarlo allí.

## Calibración

Se hace **una vez por control**, ya armado en su caja y a batería, por Bluetooth (ver [Mantención por
Bluetooth](#mantención-por-bluetooth)) o por USB. Queda guardada en el control y sobrevive a reinicios y a
actualizaciones de firmware.

1. **`c`: giroscopio.** Dejar el control quieto sobre la mesa y enviar `c`. Mide el sesgo durante 1 s y lo guarda
   solo si de verdad estuvo quieto. Sin esto, el control calibra cada vez que se enciende, y como en ese momento
   suele estar en la mano, el volante queda corrido varios grados (con 25 °/s de error, unos 8°).
2. **`z`: cero del volante.** Sostener el control quieto en la posición en que se juega y enviar `z`. Mide 1 s; se
   rechaza si se movió más de 3° o si la posición está a más de 15° de la horizontal. En modo inclinación (`m1`)
   mide también el cero adelante/atrás, con las mismas condiciones.
3. **`Z`: cero en el próximo encendido.** Si el cable USB inclina el control, enviar `Z`, desconectar el USB,
   dejarlo en la posición neutra y encenderlo con el switch sin tocarlo por 15 s. `Z` de nuevo lo cancela.

`i` muestra el sesgo guardado y el cero.

## Mantención por Bluetooth

`tools/ble/surfctrl.py` manda los comandos del control y la actualización del firmware por la misma conexión
Bluetooth del gamepad, sin cables. Funciona en **Linux y Windows** (en Windows, instalación y rutas en
[Comandos y OTA en Windows](#comandos-y-ota-en-windows)).

Preparación en Linux, una vez:

```bash
python3 -m venv tools/ble/.venv && tools/ble/.venv/bin/pip install -r tools/ble/requirements.txt
```

El control tiene que estar emparejado con ese PC y conectado (encendido). Con más de un control conectado, se
elige uno con `--control SurfCtrl2` (nombre o MAC):

```bash
tools/ble/.venv/bin/python tools/ble/surfctrl.py --control SurfCtrl2 i
```

**Ventana de mantención:** como cualquier equipo puede emparejarse con un control libre, por Bluetooth los
comandos que cambian algo y la OTA solo se aceptan durante los **primeros 2 minutos después de encender** el
control. `i` y `h` funcionan siempre. Para abrir la ventana otra vez, apagar y encender con el switch. Por USB no
hay ventana.

| Comando | Qué hace |
|---|---|
| `i` | Estado: nombre, MAC, equipos emparejados, MD5 del firmware y partición, IMU y errores I2C, sesgo del giroscopio, cero del volante, modo |
| `h` | Ayuda |
| `m0` / `m1` | Modo gestos / modo inclinación ([Modos](#modos-adelanteatrás-como-gestos-o-como-eje)) |
| `c` | Calibrar y guardar el sesgo del giroscopio (control quieto) |
| `z` | Medir y guardar el cero del volante, y en `m1` también el adelante/atrás (control quieto en su posición neutra) |
| `Z` | Medir el cero en el próximo encendido sin USB |
| `n1` ... `n9` | Número del control: se anuncia como `SurfCtrlN` y reinicia. `n0` lo borra |
| `o` y luego `s` | Olvidar **todos** los equipos emparejados (después hay que olvidarlo también en cada equipo). Otra tecla después de `o` cancela |
| `a`, `d`, `w`, `s` | Gesto de prueba: botón 1, 2, 3 o 4 (IZQ, DER, ARRIBA, ABAJO), sin mover el control |
| `v` | Mostrar las velocidades angulares (encender / apagar) |
| `x` | Captura cruda de la IMU para análisis (encender / apagar) |
| `escuchar` | Muestra lo que imprime el control hasta Ctrl+C (útil después de `v`) |
| `ota <archivo>` | Actualizar el firmware ([siguiente sección](#actualizar-el-firmware-por-ota)) |

`o` y `s` van en dos llamadas: `surfctrl.py o` y luego `surfctrl.py s`.

## Actualizar el firmware por OTA

Sin cables y sin compilar, con el binario de `firmware/`:

1. En un PC con Linux o Windows, con `surfctrl.py` preparado y el control emparejado con ese PC (en Windows, las
   rutas con `\`: [Comandos y OTA en Windows](#comandos-y-ota-en-windows)).
2. Encender el control y esperar a que el PC lo conecte (~6 s).
3. **Dentro de los 2 minutos desde que se encendió:**

   ```bash
   tools/ble/.venv/bin/python tools/ble/surfctrl.py --control SurfCtrl2 ota firmware/surfctrl-c3_supermini.bin
   ```

   Tarda unos 10 s (650 KB a ~70 KB/s). Al terminar, el control reinicia con el firmware nuevo y el PC lo
   reconecta solo. **Actualizar de a un control, con los demás apagados:** con los 3 conectados al mismo PC la
   transferencia se hizo mucho más lenta (más de 90 s sin terminar) y no alcanzaba dentro de la ventana.
4. Comprobar con `surfctrl.py --control SurfCtrl2 i`: `Firmware MD5` tiene que ser el de
   `firmware/surfctrl-c3_supermini.bin.md5`, y la partición cambia (`app0` ↔ `app1`). El número, los
   emparejamientos y la calibración se mantienen.

Seguridad:

- El control verifica el MD5 de la imagen completa **antes** de activarla. Si la transferencia se corta (Ctrl+C,
  se aleja, se apaga), sigue con el firmware anterior.
- No hay vuelta atrás automática: si un firmware nuevo arranca pero no levanta el Bluetooth, solo se recupera por
  USB ([Flashear por USB](#flashear-por-usb)). Por eso conviene probar un firmware nuevo en un control antes de
  pasarlo a los otros.
- Se usa `firmware.bin`. `firmware.factory.bin` se rechaza.

Mensajes posibles:

- `fuera de la ventana de mantención`: pasaron más de 2 min desde el encendido. Apagar, encender y repetir.
- `El control no muestra el servicio de mantención`: BlueZ guarda la tabla GATT de un firmware anterior. Olvidar el
  control (`bluetoothctl remove <MAC>`) y volver a emparejarlo con el agente ([Emparejar](#emparejar)).

**Con un firmware compilado por uno mismo:** `pio run -e c3_supermini` deja el binario en
`.pio/build/c3_supermini/firmware.bin`. Para publicarlo, copiarlo a `firmware/surfctrl-c3_supermini.bin` y
regenerar el MD5:

```bash
cp .pio/build/c3_supermini/firmware.bin firmware/surfctrl-c3_supermini.bin
cd firmware && md5sum surfctrl-c3_supermini.bin > surfctrl-c3_supermini.bin.md5
```

## Flashear por USB

Para un control nuevo (flash vacía) o para recuperar uno que no arranca el Bluetooth. Con la caja del control 3,
la placa se saca de su cuna para llegar al conector.

1. **Poner el switch en OFF** antes de conectar el USB-C de la Super Mini: si no, la batería y el USB alimentan la
   placa al mismo tiempo. (El USB-C del cargador TP4056 es otro y no sirve para programar.)
2. Compilar y subir:

   ```bash
   pio run -e c3_supermini -t upload
   ```

   Si no conecta, mantener apretado BOOT al enchufar el cable (modo descarga). Una placa nueva viene con la
   flash vacía y se reinicia sola cada ~2,5 s: así se flashea igual.
3. Subir por USB **no borra** el número, los emparejamientos ni la calibración (están en otra zona de la flash).

Monitor serie, para ver lo que imprime el control y mandarle los mismos comandos de la tabla (por USB, sin
ventana de tiempo):

```bash
pio device monitor -b 115200
```

Abrir el puerto reinicia la placa.

Preparación en Linux, una vez:

```bash
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core/develop/platformio/assets/system/99-platformio-udev.rules | sudo tee /etc/udev/rules.d/99-platformio-udev.rules
sudo usermod -aG dialout $USER   # cerrar sesión y volver a entrar
# Que ModemManager no sondee la ESP32-C3: si no, al enchufarla le escribe caracteres al firmware
# (una vez llegaron "o" y "s" y se borraron los emparejamientos)
echo 'ATTRS{idVendor}=="303a", ATTRS{idProduct}=="1001", ENV{ID_MM_DEVICE_IGNORE}="1"' | sudo tee /etc/udev/rules.d/99-surfctrl-mm.rules
sudo udevadm control --reload-rules && sudo udevadm trigger
```

## Un control nuevo

1. Flashear por USB.
2. En el monitor serie, numerarlo con `n4` (o el número que corresponda) **antes de emparejarlo**: Windows recuerda
   el nombre que vio al emparejar, y en Linux el dispositivo de entrada conserva el nombre anterior hasta volver a
   emparejar. Sin número se anuncia como `SurfCtrl` + 4 dígitos de su MAC.
3. Pegar la etiqueta con el número en la caja.
4. Emparejarlo, armarlo y calibrarlo ([Calibración](#calibración)).

## Compilar

[PlatformIO](https://platformio.org) con la plataforma **pioarduino 55.03.313** (Arduino-ESP32 core 3.3.13) y las
librerías **NimBLE-Arduino 2.5.2** y **ESP32-BLE-Gamepad v0.8.0**, fijadas en `platformio.ini`. La primera
compilación descarga ~500 MB.

```bash
pipx install platformio
pio run -e c3_supermini
```

| Entorno | Para qué |
|---|---|
| `c3_supermini` | **El de los controles**: ESP32-C3 Super Mini + MPU-6050 |
| `xiao_c3` | Seeed XIAO ESP32-C3 + MPU-6050 (alternativa, mismos pines) |
| `c3_bno055` | Super Mini con un BNO055 en vez del MPU-6050 |
| `wroom_ble_test`, `wroom_imu`, `wroom_bno055`, `wroom_bno055_despl` | Pruebas con una ESP32 WROOM (DevKit) |

`pio run` sin `-e` compila solo `wroom_ble_test`. Después de cualquier cambio de firmware, compilar
`c3_supermini` y correr las pruebas.

## Pruebas en el PC

La lógica del firmware (detector de gestos, volante y cabeceo, modos, nombre, conexión, protocolo OTA) no depende de Arduino y
se prueba en el PC:

```bash
g++ -std=c++17 -Wall -Isrc test/host/test_gesture.cpp src/gesture.cpp -o /tmp/tg && /tmp/tg
g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_desplazamiento.cpp src/desplazamiento.cpp src/gesture.cpp -o /tmp/td && /tmp/td
g++ -std=c++17 -Wall -Isrc test/host/test_identidad.cpp src/identidad.cpp -o /tmp/ti && /tmp/ti
g++ -std=c++17 -Wall -Isrc test/host/test_vigilante.cpp src/vigilante.cpp -o /tmp/tv && /tmp/tv
g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_volante.cpp src/volante.cpp -o /tmp/tvo && /tmp/tvo
g++ -std=c++17 -Wall -Isrc test/host/test_mantencion.cpp src/mantencion.cpp -o /tmp/tm && /tmp/tm
g++ -std=c++17 -Wall -Isrc test/host/test_modo.cpp src/modo.cpp -o /tmp/tmo && /tmp/tmo
tools/ble/.venv/bin/python -m unittest discover -s tools/ble -v   # surfctrl.py: lo que depende del sistema
```

Cada una termina en `TODO OK (0 fallas)`.

## Hardware

| Pieza | Detalle |
|---|---|
| Microcontrolador | ESP32-C3 Super Mini (4 MB de flash) |
| IMU | GY-521 (MPU-6050; se aceptan clones con cualquier WHO_AM_I salvo 0x00/0xFF, en 0x68 o 0x69) |
| Batería | LiPo 852540, 3,7 V, 600 mAh, con protección |
| Cargador | TP4056 con USB-C, R_PROG cambiada a ~3,9–4,1 kΩ (~300 mA; de fábrica carga a 1 A, demasiado para esta LiPo) |
| Encendido | Switch deslizante entre la salida del TP4056 y el pin 5V |
| Indicador | Módulo de nivel de batería de 4 LEDs con botón |

| GY-521 | Super Mini |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO6 |
| SCL | GPIO7 |
| AD0 | GND |

- **No usar GPIO8 (LED) ni GPIO9 (BOOT) para I2C**: son pines de arranque. Si el sensor no responde, revisar que
  SDA/SCL estén en 6/7 y no corridos un par de agujeros.
- **Cargar con el switch en OFF**, por el USB-C del TP4056. Con el control encendido la carga no termina nunca.
- Autonomía estimada ~10 h (~50 mA), sin medir.
- Conexiones completas, cambio de R_PROG paso a paso y montaje: `docs/HARDWARE.md` y `docs/conexiones.svg`.
- Cajas impresas: `hardware/cubierta/` (sobre la caja IP65) y `hardware/caja/` (completa), en OpenSCAD 2021.01 con
  STL, vistas y G-code para una Ender-3 V3 SE. `python3 hardware/cubierta/probar.py` y
  `python3 hardware/caja/probar.py` revisan choques y medidas (necesitan `openscad`).

## Estado de los controles (17-12-2026)

Los 3 tienen el firmware de `firmware/` (MD5 `84d87410bcb2ba575d3a160c8b7f3dfc`, con los modos), cargado por OTA.

| Control | MAC Bluetooth | Caja | Modo | Calibración (`c`, `z`) |
|---|---|---|---|---|
| SurfCtrl1 | 44:7B:30:88:7F:A6 | IP65 | gestos | hecha |
| SurfCtrl2 | 44:7B:30:85:23:5E | IP65 | gestos | hecha |
| SurfCtrl3 | 44:7B:30:85:20:B2 | caja impresa | inclinación (`m1`) | hecha, también el cero adelante/atrás |

Para usar el modo inclinación en `SurfCtrl1` o `SurfCtrl2`, enviarles `m1` y después `z`.

## Problemas frecuentes

| Problema | Qué hacer |
|---|---|
| El equipo no ve el control al buscar | Está conectado a otro equipo (no se anuncia): apagar el Bluetooth de ese equipo. O está sin batería |
| Linux no lo empareja por terminal | Falta el agente: `agent NoInputNoOutput` y `default-agent` en `bluetoothctl` |
| El volante no queda en 0 en reposo | Falta `c` o `z` ([Calibración](#calibración)) |
| Los gestos no salen, o salen de más | Revisar con `i` que esté en modo gestos (`m0`: en `m1` no salen); con `v`, las velocidades; el umbral es `GESTO_UMBRAL_DPS` (300 °/s) en `config.h` |
| En modo inclinación Y no queda en 0 en reposo | Falta `z` después de pasar a `m1` |
| `m1` no hace nada | El control tiene el firmware anterior (`i` → `Firmware MD5`): cargarle el de `firmware/` por OTA |
| Los botones 1 y 2 nunca llegan | Es lo esperado con el volante activo |
| `i` dice `IMU ... no responde` | Revisar cables: SDA en GPIO6, SCL en GPIO7, alimentación 3V3 |
| `surfctrl.py` no encuentra el control | Tiene que estar conectado a ese PC (`bluetoothctl info <MAC>` → `Connected: yes`) |
| `surfctrl.py` no ve el servicio de mantención | `bluetoothctl remove <MAC>` y volver a emparejar |
| La OTA o `z` se rechazan por BLE | Pasaron 2 min desde el encendido: apagar y encender |

## Decisiones de diseño

- **Gamepad y no teclado Bluetooth:** el gamepad lo puede remapear quien lo use sin tocar el firmware, y la
  librería de teclado BLE tenía problemas de conexión en la ESP32-C3.
- **Driver del MPU-6050 por registros:** muchos GY-521 traen clones que la librería de Adafruit rechaza.
- **Un equipo a la vez**, sin bloqueo por dueño: cualquier equipo puede emparejarse con un control libre; lo que
  distingue a los 3 es el nombre.
- **OTA propia por Bluetooth**, sin librerías nuevas, con ventana de 2 min por la misma razón.
- La ESP32-C3 no puede ser HID por USB (su USB es solo serie/JTAG): el control funciona solo por Bluetooth.
