#include "mantencion.h"
#include <string.h>

bool comandoSoloLectura(char c) { return c == 'i' || c == 'h' || c == '?'; }

const char* nombreErrorOta(ErrorOta e) {
  switch (e) {
    case ErrorOta::Ninguno:    return "ninguno";
    case ErrorOta::Cerrada:    return "fuera de la ventana de mantencion";
    case ErrorOta::Paquete:    return "paquete de control mal formado";
    case ErrorOta::Tamano:     return "tamano invalido o mayor que la particion";
    case ErrorOta::SinIniciar: return "no hay una OTA en curso";
    case ErrorOta::Exceso:     return "llegaron mas datos que el tamano anunciado";
    case ErrorOta::Incompleta: return "faltan datos";
    case ErrorOta::Flash:      return "fallo la escritura o la verificacion";
    case ErrorOta::Cortada:    return "se corto la conexion o dejaron de llegar datos";
  }
  return "?";
}

static uint32_t leerU32(const uint8_t* d) {
  return (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}

ErrorOta SesionOta::interpretar(const uint8_t* d, size_t n, bool ventanaAbierta, uint32_t maxTamano,
                                PedidoOta& p) const {
  if (n == 0) return ErrorOta::Paquete;
  switch ((OrdenOta)d[0]) {
    case OrdenOta::Iniciar:
      if (n != OTA_LARGO_INICIO) return ErrorOta::Paquete;
      if (!ventanaAbierta) return ErrorOta::Cerrada;
      p.orden = OrdenOta::Iniciar;
      p.tamano = leerU32(d + 1);
      if (p.tamano == 0 || p.tamano > maxTamano) return ErrorOta::Tamano;
      memcpy(p.md5, d + 5, sizeof p.md5);
      return ErrorOta::Ninguno;
    case OrdenOta::Terminar:
      if (n != 1) return ErrorOta::Paquete;
      if (f != FaseOta::Recibiendo) return ErrorOta::SinIniciar;
      if (rec != tam) return ErrorOta::Incompleta;
      p.orden = OrdenOta::Terminar;
      return ErrorOta::Ninguno;
    case OrdenOta::Cancelar:
      if (n != 1) return ErrorOta::Paquete;
      p.orden = OrdenOta::Cancelar;
      return ErrorOta::Ninguno;
  }
  return ErrorOta::Paquete;
}

void SesionOta::empezar(uint32_t tamano, uint32_t ahoraMs) {
  f = FaseOta::Recibiendo;
  err = ErrorOta::Ninguno;
  tam = tamano;
  rec = 0;
  tDato = ahoraMs;
}

ErrorOta SesionOta::datos(size_t n, uint32_t ahoraMs) {
  if (f != FaseOta::Recibiendo) return ErrorOta::SinIniciar;
  if (n > tam - rec) return ErrorOta::Exceso;
  rec += n;
  tDato = ahoraMs;
  return ErrorOta::Ninguno;
}

void SesionOta::terminar() { f = FaseOta::Terminada; }

void SesionOta::cancelar() {
  f = FaseOta::Inactiva;
  err = ErrorOta::Ninguno;
  tam = rec = 0;
}

void SesionOta::fallar(ErrorOta e) {
  if (f == FaseOta::Fallida || f == FaseOta::Terminada) return;
  f = FaseOta::Fallida;
  err = e;
}

bool SesionOta::vencida(uint32_t ahoraMs, uint32_t plazoMs) const {
  // Con signo: la tarea de NimBLE puede anotar un dato después de que el loop tomó `ahoraMs`, y sin signo esa
  // diferencia negativa sería enorme.
  return f == FaseOta::Recibiendo && (int32_t)(ahoraMs - tDato) >= (int32_t)plazoMs;
}

void SesionOta::estado(uint8_t out[OTA_LARGO_ESTADO]) const {
  out[0] = (uint8_t)f;
  out[1] = (uint8_t)err;
  for (int i = 0; i < 4; i++) out[2 + i] = (uint8_t)(rec >> (8 * i));
}

void md5Hex(const uint8_t md5[16], char out[33]) {
  static const char HEX[] = "0123456789abcdef";
  for (int i = 0; i < 16; i++) {
    out[2 * i] = HEX[md5[i] >> 4];
    out[2 * i + 1] = HEX[md5[i] & 0x0F];
  }
  out[32] = '\0';
}
