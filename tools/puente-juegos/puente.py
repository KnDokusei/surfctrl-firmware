#!/usr/bin/env python3
"""Puente SurfCtrl -> gamepad virtual, para juegos que piden mantener un botón apretado (acelerar).

El control solo manda pulsos de 80 ms. Por cada SurfCtrl conectado se crea un control virtual con la identidad de un
mando de Xbox 360 (así SDL, los navegadores y los juegos ya conocen su mapeo) y lo que hace cada cosa depende del
juego (--juego, ver PERFILES):
  - inclinar (eje X)    -> stick izquierdo X, proporcional (--ganancia para llegar al tope con menos inclinación)
  - gesto ARRIBA (b3)   -> los botones de "arriba" del perfil (disparar / ítem; en los menús, elegir)
  - gesto ABAJO (b4)    -> marcha atrás REVERSA_S: suelta el acelerador y mantiene el freno del perfil (detenido,
                           retrocede), para salir de una pared con el acelerador siempre apretado
  - acelerar            -> RT y los botones de "acelera" del perfil, apretados mientras el acelerador automático
                           esté encendido
El SurfCtrl original queda tomado en exclusiva (EVIOCGRAB): el juego no recibe nada de él.
Abrir el puente antes que el juego. Enter alterna el acelerador automático; Ctrl+C sale y suelta todo.

Requiere python3-evdev y permiso de escritura en /dev/uinput (regla udev en docs/PRUEBAS.md §7).
    python3 tools/puente-juegos/puente.py [--juego stk|derrape] [--ganancia 1.5] [--sin-acelerar]
"""
import argparse
import math
import re
import select
import sys
import time

import evdev
from evdev import AbsInfo, UInput
from evdev import ecodes as e

# Botones 3 y 4 del contrato (ARRIBA/ABAJO) según los mapea hid-input en Linux: BTN_C y BTN_NORTH.
ORIGEN_ARRIBA, ORIGEN_ABAJO = e.BTN_C, e.BTN_NORTH
REVERSA_S = 1.2
NOMBRE_SURFCTRL = re.compile(r'^SurfCtrl\S*$')  # sin espacios: excluye los virtuales "SurfCtrl1 (puente)"

# Qué botón del mando de Xbox hace cada cosa en cada juego.
PERFILES = {
    # SuperTuxKart 1.4: acelera con Y (gamepad_config.cpp, initSDLMapping), que en los menús no hace nada; frena con X.
    # SDL lee los botones por eventos: si abre el control con Y ya apretado no lo ve, así que se reaprieta cada 1 s.
    # input.xml: fire = A (gesto ARRIBA), docs/PRUEBAS.md §7.
    'stk': {'acelera': [e.BTN_Y], 'reapretar': True, 'arriba': [e.BTN_A], 'freno': [e.BTN_X], 'zona_muerta': 0.0},
    # DerrapeTotal (artefacto de claude.ai): acelera con A o RT, frena con B (detenido, retrocede hasta -12), ítem con
    # LB o Y (con él se une cada jugador), confirma con A. La Gamepad API entrega estados: no hace falta reapretar.
    # Su giro tiene zona muerta de 0,18 sobre axes[0]: se compensa para que doble apenas pasa la del control (±3°).
    'derrape': {'acelera': [], 'reapretar': False, 'arriba': [e.BTN_A, e.BTN_TL], 'freno': [e.BTN_B],
                'zona_muerta': 0.18},
}

# Mismos códigos que el driver xpad de un mando de Xbox 360: SDL y Chrome le aplican su mapeo estándar.
BOTONES = [e.BTN_A, e.BTN_B, e.BTN_X, e.BTN_Y, e.BTN_TL, e.BTN_TR, e.BTN_SELECT, e.BTN_START, e.BTN_MODE,
           e.BTN_THUMBL, e.BTN_THUMBR]
STICK = AbsInfo(value=0, min=-32768, max=32767, fuzz=16, flat=128, resolution=0)
GATILLO = AbsInfo(value=0, min=0, max=255, fuzz=0, flat=0, resolution=0)
CRUZ = AbsInfo(value=0, min=-1, max=1, fuzz=0, flat=0, resolution=0)
CAPACIDADES = {
    e.EV_KEY: BOTONES,
    e.EV_ABS: [(e.ABS_X, STICK), (e.ABS_Y, STICK), (e.ABS_Z, GATILLO), (e.ABS_RX, STICK), (e.ABS_RY, STICK),
               (e.ABS_RZ, GATILLO), (e.ABS_HAT0X, CRUZ), (e.ABS_HAT0Y, CRUZ)],
}


def eje_para_juego(x, ganancia, zona_muerta):
    """Eje X del control (-32767..32767, 0 dentro de su zona muerta) -> stick del juego. Si el juego descarta
    |x| < zona_muerta, el valor se corre para que el primer grado fuera de la zona muerta del control ya doble."""
    x = max(-1.0, min(1.0, x * ganancia / 32767))
    if x and zona_muerta:
        x = math.copysign(zona_muerta + (1 - zona_muerta) * abs(x), x)
    return round(x * 32767)


class Puente:
    def __init__(self, origen, perfil, ganancia, acelerar):
        self.origen = origen
        self.perfil = perfil
        self.ganancia = ganancia
        self.acelerando = acelerar
        self.reversa_hasta = 0.0  # 0 = no está en marcha atrás
        origen.grab()
        self.virtual = UInput(CAPACIDADES, name=f'{origen.name} (puente)', bustype=e.BUS_USB,
                              vendor=0x045E, product=0x028E, version=0x0110)
        self.aplicar_acelerador()

    def aplicar_acelerador(self):
        apretado = self.acelerando and not self.reversa_hasta
        for boton in self.perfil['acelera']:
            self.virtual.write(e.EV_KEY, boton, int(apretado))
        self.virtual.write(e.EV_ABS, e.ABS_RZ, 255 if apretado else 0)
        self.virtual.syn()

    def acelerar(self, encendido):
        self.acelerando = encendido
        self.aplicar_acelerador()

    def reapretar(self):
        # Soltar y apretar en dos reportes seguidos muestra la pulsación a quien haya abierto el control después.
        if not self.perfil['reapretar'] or not self.acelerando or self.reversa_hasta:
            return
        for valor in (0, 1):
            for boton in self.perfil['acelera']:
                self.virtual.write(e.EV_KEY, boton, valor)
            self.virtual.syn()

    def marcha_atras(self):
        self.reversa_hasta = time.monotonic() + REVERSA_S  # otro gesto ABAJO la alarga
        self.aplicar_acelerador()
        for boton in self.perfil['freno']:
            self.virtual.write(e.EV_KEY, boton, 1)
        self.virtual.syn()

    def tick(self):
        """Termina la marcha atrás a su tiempo. Devuelve True mientras siga en marcha atrás."""
        if self.reversa_hasta and time.monotonic() >= self.reversa_hasta:
            self.reversa_hasta = 0.0
            for boton in self.perfil['freno']:
                self.virtual.write(e.EV_KEY, boton, 0)
            self.aplicar_acelerador()
        return bool(self.reversa_hasta)

    def atender(self):
        """Pasa los eventos pendientes. Devuelve False si el control se desconectó."""
        try:
            for ev in self.origen.read():
                if ev.type == e.EV_ABS and ev.code == e.ABS_X:
                    x = eje_para_juego(ev.value, self.ganancia, self.perfil['zona_muerta'])
                    self.virtual.write(e.EV_ABS, e.ABS_X, x)
                elif ev.type == e.EV_KEY and ev.code == ORIGEN_ARRIBA:
                    for boton in self.perfil['arriba']:
                        self.virtual.write(e.EV_KEY, boton, ev.value)
                    if ev.value:
                        print(f'{time.strftime("%T")} {self.origen.name}: ARRIBA', flush=True)
                elif ev.type == e.EV_KEY and ev.code == ORIGEN_ABAJO and ev.value:
                    self.marcha_atras()
                    print(f'{time.strftime("%T")} {self.origen.name}: ABAJO -> marcha atrás {REVERSA_S} s', flush=True)
                elif ev.type == e.EV_SYN:
                    self.virtual.syn()
        except (BlockingIOError, InterruptedError):
            pass
        except OSError:
            return False
        return True

    def cerrar(self):
        for accion in (lambda: self.acelerar(False), self.virtual.close, self.origen.ungrab, self.origen.close):
            try:
                accion()
            except OSError:
                pass


def buscar(ocupados):
    nuevos = []
    for ruta in evdev.list_devices():
        if ruta in ocupados:
            continue
        try:
            d = evdev.InputDevice(ruta)
        except OSError:
            continue
        abs_ = dict(d.capabilities().get(e.EV_ABS, []))
        if NOMBRE_SURFCTRL.match(d.name) and e.ABS_X in abs_:
            nuevos.append(d)
        else:
            d.close()
    return nuevos


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--juego', choices=sorted(PERFILES), default='stk',
                   help='stk = SuperTuxKart (por defecto), derrape = DerrapeTotal en el navegador')
    p.add_argument('--ganancia', type=float, default=1.0,
                   help='multiplica la inclinación: 1.5 llega al tope con 30° en vez de 45°')
    p.add_argument('--sin-acelerar', action='store_true', help='empezar con el acelerador automático apagado')
    args = p.parse_args()
    try:
        open('/dev/uinput', 'wb').close()
    except PermissionError:
        sys.exit('Sin permiso de escritura en /dev/uinput: instalar la regla udev de docs/PRUEBAS.md §7.')

    perfil = PERFILES[args.juego]
    acelerar = not args.sin_acelerar
    puentes = {}  # ruta evdev del SurfCtrl -> Puente
    print(f'Puente listo para {args.juego}. Enter: acelerador automático encendido/apagado. Ctrl+C: salir.',
          flush=True)
    print(f'Acelerador automático {"ENCENDIDO" if acelerar else "APAGADO"}.', flush=True)
    t_busqueda = t_reapretar = 0.0
    teclado = [sys.stdin] if sys.stdin.isatty() else []  # sin terminal (en segundo plano) no hay Enter
    try:
        while True:
            if time.monotonic() - t_busqueda > 2:
                t_busqueda = time.monotonic()
                for d in buscar(puentes):
                    try:
                        puentes[d.path] = Puente(d, perfil, args.ganancia, acelerar)
                        print(f'{time.strftime("%T")} {d.name} ({d.uniq}) -> control virtual "{d.name} (puente)"',
                              flush=True)
                    except OSError as err:
                        print(f'{d.name}: no se pudo tomar ({err}); ¿otro programa lo tiene?', flush=True)
                        d.close()
            if time.monotonic() - t_reapretar > 1:
                t_reapretar = time.monotonic()
                for pu in puentes.values():
                    pu.reapretar()
            en_reversa = [pu.tick() for pu in puentes.values()]
            fds = {pu.origen.fd: ruta for ruta, pu in puentes.items()}
            listos, _, _ = select.select(list(fds) + teclado, [], [], 0.05 if any(en_reversa) else 0.5)
            for fd in listos:
                if fd is sys.stdin:
                    if not sys.stdin.readline():  # fin de la entrada: dejar de mirarla
                        teclado.clear()
                        continue
                    acelerar = not acelerar
                    for pu in puentes.values():
                        pu.acelerar(acelerar)
                    print(f'Acelerador automático {"ENCENDIDO" if acelerar else "APAGADO"}.', flush=True)
                    continue
                ruta = fds[fd]
                if not puentes[ruta].atender():
                    print(f'{time.strftime("%T")} {puentes[ruta].origen.name} se desconectó', flush=True)
                    puentes.pop(ruta).cerrar()
    except KeyboardInterrupt:
        pass
    finally:
        for pu in puentes.values():
            pu.cerrar()


if __name__ == '__main__':
    main()
