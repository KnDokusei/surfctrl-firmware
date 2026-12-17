#include "modo.h"

bool modoDesdeDigito(char c, Modo& m) {
  if (c == '0') { m = Modo::Gestos; return true; }
  if (c == '1') { m = Modo::Inclinacion; return true; }
  return false;
}

Modo modoDesdeNvs(uint8_t v) { return v == 1 ? Modo::Inclinacion : Modo::Gestos; }

const char* nombreModo(Modo m) { return m == Modo::Inclinacion ? "inclinacion" : "gestos"; }

Gesto gestoSegunModo(Modo m, Gesto g) { return m == Modo::Inclinacion ? Gesto::Ninguno : g; }

int16_t elegirEjeY(Modo m, int16_t inclinacion, int16_t velocidad) {
  return m == Modo::Inclinacion ? inclinacion : velocidad;
}
