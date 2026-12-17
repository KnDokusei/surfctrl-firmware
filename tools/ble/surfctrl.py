#!/usr/bin/env python3
"""Mantención del control por Bluetooth: comandos de la serie y actualización del firmware (OTA).

Usa la conexión que el PC ya tiene con el control emparejado como gamepad: no escanea, porque el control
conectado no se anuncia. Los comandos que cambian algo y la OTA solo se aceptan en los primeros 2 min tras
encender el control (ventana de mantención); `i` y `h`, siempre. Protocolo: src/mantencion.h.

Funciona en Linux (BlueZ) y en Windows (bleak con WinRT). Preparación (una vez, desde la raíz del proyecto):
    Linux:    python3 -m venv tools/ble/.venv && tools/ble/.venv/bin/pip install -r tools/ble/requirements.txt
    Windows:  py -m venv tools\\ble\\.venv  y luego  tools\\ble\\.venv\\Scripts\\pip install -r tools\\ble\\requirements.txt

Uso (en Windows, tools\\ble\\.venv\\Scripts\\python tools\\ble\\surfctrl.py ...):
    tools/ble/.venv/bin/python tools/ble/surfctrl.py i            # estado (incluye el MD5 del firmware)
    tools/ble/.venv/bin/python tools/ble/surfctrl.py z            # cero del volante: control quieto y neutro
    tools/ble/.venv/bin/python tools/ble/surfctrl.py m1           # adelante/atrás = eje Y (inclinación); luego z
    tools/ble/.venv/bin/python tools/ble/surfctrl.py m0           # adelante/atrás = gestos salto/agacharse
    tools/ble/.venv/bin/python tools/ble/surfctrl.py ota firmware/surfctrl-c3_supermini.bin
    tools/ble/.venv/bin/python tools/ble/surfctrl.py escuchar     # lo que imprime el control (Ctrl+C sale)
    tools/ble/.venv/bin/python tools/ble/surfctrl.py diagnostico  # sistema, controles conectados e i de cada uno
Con más de un control conectado: --control SurfCtrl2 (nombre) o --control 44:7B:30:88:7F:A6.
"""
import argparse
import asyncio
import hashlib
import pathlib
import platform
import struct
import sys
import time
from importlib.metadata import version

from bleak import BleakAdapter, BleakClient
from bleak.exc import BleakCharacteristicNotFoundError, BleakError

NUS = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"     # servicio de mantención (comandos y registro)
NUS_RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  # PC -> control: comandos
NUS_TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"  # control -> PC: registro
OTA_CONTROL = "83060002-4c42-47a4-8a13-ef7b688c1755"
OTA_DATOS = "83060003-4c42-47a4-8a13-ef7b688c1755"
OTA_ESTADO = "83060004-4c42-47a4-8a13-ef7b688c1755"
HID = "1812"

# Igual que src/mantencion.h.
INICIAR, TERMINAR, CANCELAR = 1, 2, 3
INACTIVA, RECIBIENDO, TERMINADA, FALLIDA = range(4)
ERRORES = [
    "ninguno",
    "fuera de la ventana de mantención: apagar y encender el control y repetir antes de 2 min",
    "paquete de control mal formado",
    "tamaño inválido o mayor que la partición",
    "no hay una OTA en curso",
    "llegaron más datos que el tamaño anunciado",
    "faltan datos",
    "falló la escritura o la verificación (MD5, imagen)",
    "se cortó la conexión o dejaron de llegar datos",
]
MAGIA_APP = 0xABCD5432  # esp_app_desc_t, a 32 bytes del inicio de una imagen de app (no de firmware.factory.bin)
TROZO_MAX = 244         # datos de una escritura que caben en un solo paquete con DLE (251 - L2CAP - ATT)
SINCRONIZAR_CADA = 16   # trozos entre lecturas del estado (~4 KB): control de flujo y verificación
SILENCIO_S = 1.5        # sin texto nuevo por este tiempo, el comando terminó (z mide 1 s antes de responder)
RUTA_DIAGNOSTICO = pathlib.Path(__file__).resolve().with_name("diagnostico.txt")


class Fallo(Exception):
    pass


def error_ota(codigo):
    return ERRORES[codigo] if codigo < len(ERRORES) else f"error {codigo}"


def servicio_busqueda(plataforma):
    """Servicio por el que se reconoce un SurfCtrl conectado: en Windows el HID lo toma el sistema y puede no listarse."""
    return NUS if plataforma == "win32" else HID


def es_surfctrl(nombre):
    return bool(nombre) and nombre.startswith("SurfCtrl")


def solucion_gatt(plataforma, direccion):
    if plataforma == "win32":
        return ("Con el firmware nuevo ya cargado: Configuración → Bluetooth y dispositivos → el SurfCtrl → Quitar "
                "dispositivo, y volver a emparejarlo.")
    return (f"Con el firmware nuevo ya cargado: bluetoothctl remove {direccion} y volver a emparejarlo con un agente "
            "(README, Emparejar).")


async def buscar(control):
    adaptador = await BleakAdapter.get()
    conectados = [d for d in await adaptador.get_connected_devices([servicio_busqueda(sys.platform)])
                  if es_surfctrl(d.name)]
    if control:
        conectados = [d for d in conectados if control.upper() in (d.address.upper(), (d.name or "").upper())]
    if not conectados:
        raise Fallo("No hay ningún SurfCtrl conectado a este PC" + (f" que sea {control}" if control else "") +
                    ". Encender el control, esperar a que el PC lo conecte (unos 6 s) y repetir.")
    if len(conectados) > 1:
        lista = ", ".join(f"{d.name} ({d.address})" for d in conectados)
        raise Fallo(f"Hay varios controles conectados: {lista}. Elegir uno con --control.")
    return conectados[0]


async def soltar(cliente):
    # Linux: no llamar disconnect(): en BlueZ corta el enlace entero (también el gamepad) y, como lo pidió el PC,
    # BlueZ no lo reconecta solo. Basta con cerrar la conexión de este programa al D-Bus. Windows: disconnect() solo
    # cierra la sesión GATT de este programa; el enlace del gamepad lo mantiene el sistema.
    try:
        if sys.platform == "win32":
            await cliente.disconnect()
        else:
            await cliente._backend._release_bus()
    except Exception:
        pass


class Registro:
    """Muestra lo que el control imprime por la consola (NUS TX), lo guarda y recuerda cuándo llegó lo último."""

    def __init__(self, eco=True):
        self.ultimo = time.monotonic()
        self.eco = eco
        self.texto = ""

    def __call__(self, _caracteristica, datos):
        trozo = bytes(datos).decode("utf-8", "replace")
        self.texto += trozo
        if self.eco:
            sys.stdout.write(trozo)
            sys.stdout.flush()
        self.ultimo = time.monotonic()

    async def esperar_silencio(self, segundos, maximo):
        inicio = time.monotonic()
        while time.monotonic() - inicio < maximo and time.monotonic() - self.ultimo < segundos:
            await asyncio.sleep(0.05)


async def comando(cliente, texto, eco=True):
    registro = Registro(eco)
    await cliente.start_notify(NUS_TX, registro)
    await cliente.write_gatt_char(NUS_RX, texto.encode(), response=True)
    await registro.esperar_silencio(SILENCIO_S, 10)
    if cliente.is_connected:
        await cliente.stop_notify(NUS_TX)
    return registro.texto


async def diagnostico(control):
    """Sistema, dispositivos BLE conectados e `i` de cada SurfCtrl; se imprime y se agrega a RUTA_DIAGNOSTICO."""
    lineas = []

    def anotar(texto=""):
        print(texto, flush=True)
        lineas.append(texto)

    anotar(f"=== diagnostico {time.strftime('%Y-%m-%d %H:%M:%S')} ===")
    anotar(f"Sistema: {platform.platform()} | Python {platform.python_version()} | bleak {version('bleak')}")
    adaptador = await BleakAdapter.get()
    # La consulta filtra por servicio y cada sistema lista servicios distintos: se juntan las tres.
    todos = {}
    for servicio in ("1801", HID, NUS):
        for d in await adaptador.get_connected_devices([servicio]):
            todos.setdefault(d.address.upper(), d)
    con_nus = {d.address.upper() for d in await adaptador.get_connected_devices([NUS])}
    anotar(f"Dispositivos BLE conectados: {len(todos)}")
    for direccion, d in sorted(todos.items()):
        anotar(f"  {d.name or '(sin nombre)'} ({direccion})"
               + (" con servicio de mantención" if direccion in con_nus else " sin servicio de mantención"))
    elegidos = [d for direccion, d in sorted(todos.items()) if es_surfctrl(d.name) and direccion in con_nus
                and (not control or control.upper() in (direccion, d.name.upper()))]
    if not elegidos:
        anotar("Ningún SurfCtrl conectado con el servicio de mantención.")
    for d in elegidos:
        anotar(f"--- {d.name}: i")
        cliente = BleakClient(d)
        try:
            await cliente.connect()
            try:
                for linea in (await comando(cliente, "i", eco=False)).splitlines():
                    anotar(f"  {linea}")
            finally:
                await soltar(cliente)
        except Exception as e:  # un control que falla no corta el informe de los demás
            anotar(f"  error: {type(e).__name__}: {e}")
    try:
        with open(RUTA_DIAGNOSTICO, "a", encoding="utf-8") as f:
            f.write("\n".join(lineas) + "\n\n")
        print(f"Guardado en {RUTA_DIAGNOSTICO}")
    except OSError as e:
        print(f"No se pudo guardar en {RUTA_DIAGNOSTICO}: {e}", file=sys.stderr)


async def escuchar(cliente):
    await cliente.start_notify(NUS_TX, Registro())
    print("Escuchando al control (Ctrl+C sale)...", file=sys.stderr)
    while cliente.is_connected:
        await asyncio.sleep(0.2)
    print("El control se desconectó.", file=sys.stderr)


async def leer_estado(cliente):
    return struct.unpack("<BBI", bytes(await cliente.read_gatt_char(OTA_ESTADO)))


def leer_imagen(ruta):
    with open(ruta, "rb") as f:
        imagen = f.read()
    if len(imagen) < 64 or imagen[0] != 0xE9 or struct.unpack_from("<I", imagen, 32)[0] != MAGIA_APP:
        raise Fallo(f"{ruta} no es una imagen de app de ESP32: usar firmware.bin (no firmware.factory.bin).")
    return imagen


async def ota(cliente, imagen):
    md5 = hashlib.md5(imagen)
    await cliente.write_gatt_char(OTA_CONTROL, struct.pack("<BI", INICIAR, len(imagen)) + md5.digest(),
                                  response=True)
    fase, error, _ = await leer_estado(cliente)
    if fase != RECIBIENDO:
        raise Fallo(f"El control rechazó la OTA: {error_ota(error)}.")

    trozo = max(20, min(cliente.services.get_characteristic(OTA_DATOS).max_write_without_response_size, TROZO_MAX))
    inicio = time.monotonic()
    enviados = 0
    try:
        for n, i in enumerate(range(0, len(imagen), trozo), 1):
            parte = imagen[i:i + trozo]
            await cliente.write_gatt_char(OTA_DATOS, parte, response=False)
            enviados += len(parte)
            if n % SINCRONIZAR_CADA and enviados < len(imagen):
                continue
            # El control responde después de escribir en la flash todo lo anterior: esto frena el envío al ritmo
            # de la flash y confirma que no se perdió nada.
            fase, error, recibidos = await leer_estado(cliente)
            if fase != RECIBIENDO or recibidos != enviados:
                raise Fallo(f"La OTA se interrumpió en {recibidos} de {len(imagen)} bytes: {error_ota(error)}.")
            seg = time.monotonic() - inicio
            print(f"\rOTA: {100 * enviados // len(imagen):3d} %  ({enviados // 1024} de {len(imagen) // 1024} KB, "
                  f"{enviados / 1024 / seg:.1f} KB/s)", end="", flush=True)
        print()
        await cliente.write_gatt_char(OTA_CONTROL, bytes([TERMINAR]), response=True)
        fase, error, _ = await leer_estado(cliente)
    except BaseException:
        print()
        try:  # deja el control como estaba; si ya falló por su cuenta, no cambia nada
            await cliente.write_gatt_char(OTA_CONTROL, bytes([CANCELAR]), response=True)
        except Exception:
            pass
        raise
    if fase != TERMINADA:
        raise Fallo(f"El control no aceptó la imagen: {error_ota(error)}. Sigue con el firmware anterior.")
    seg = time.monotonic() - inicio
    print(f"OTA lista: {len(imagen) // 1024} KB en {seg:.0f} s ({len(imagen) / 1024 / seg:.1f} KB/s), MD5 verificado "
          f"en el control. Reinicia con el firmware nuevo y el PC lo reconecta solo en unos segundos.\n"
          f"Para confirmar: surfctrl.py i  ->  Firmware MD5 {md5.hexdigest()}")


async def principal(args):
    if args.accion == "diagnostico":
        await diagnostico(args.control)
        return
    imagen = None
    if args.accion == "ota":
        if not args.archivo:
            raise Fallo("Falta el archivo: surfctrl.py ota .pio/build/<entorno>/firmware.bin")
        imagen = leer_imagen(args.archivo)
    dispositivo = await buscar(args.control)
    print(f"{dispositivo.name} ({dispositivo.address})", file=sys.stderr)
    cliente = BleakClient(dispositivo)
    await cliente.connect()  # ya conectado: solo toma la conexión existente y su tabla GATT
    try:
        if imagen is not None:
            await ota(cliente, imagen)
        elif args.accion == "escuchar":
            await escuchar(cliente)
        else:
            await comando(cliente, args.accion)
    except BleakCharacteristicNotFoundError:
        raise Fallo("El control no muestra el servicio de mantención: tiene un firmware anterior o el sistema guarda "
                    "la tabla GATT vieja. " + solucion_gatt(sys.platform, dispositivo.address))
    finally:
        await soltar(cliente)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("accion", help="comando de la serie (i, z, Z, c, m0, m1, n1, o, s, h...), ota, escuchar o "
                                  "diagnostico")
    p.add_argument("archivo", nargs="?", help="con ota: firmware.bin")
    p.add_argument("--control", help="nombre (SurfCtrl2) o MAC del control, si hay más de uno conectado")
    args = p.parse_args()
    try:
        asyncio.run(principal(args))
    except Fallo as e:
        sys.exit(str(e))
    except BleakError as e:
        sys.exit(f"Error de Bluetooth: {e}")
    except KeyboardInterrupt:
        sys.exit(130)


if __name__ == "__main__":
    main()
