// Prueba del modo (gestos / inclinación adelante-atrás) en el PC (sin ESP32).
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc test/host/test_modo.cpp src/modo.cpp -o /tmp/tmo && /tmp/tmo
#include <cstdio>
#include <cstring>
#include "modo.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

int main() {
  Modo m = Modo::Inclinacion;
  CHECK(modoDesdeDigito('0', m) && m == Modo::Gestos, "m0 -> gestos");
  CHECK(modoDesdeDigito('1', m) && m == Modo::Inclinacion, "m1 -> inclinacion");
  CHECK(!modoDesdeDigito('2', m) && m == Modo::Inclinacion, "m2 -> rechazado, sin cambiar");
  CHECK(!modoDesdeDigito('x', m) && m == Modo::Inclinacion, "mx -> rechazado, sin cambiar");
  CHECK(!modoDesdeDigito('\n', m) && m == Modo::Inclinacion, "m y Enter -> rechazado, sin cambiar");

  CHECK(modoDesdeNvs(0) == Modo::Gestos, "NVS 0 -> gestos");
  CHECK(modoDesdeNvs(1) == Modo::Inclinacion, "NVS 1 -> inclinacion");
  CHECK(modoDesdeNvs(2) == Modo::Gestos, "NVS 2 (invalido) -> gestos");
  CHECK(modoDesdeNvs(255) == Modo::Gestos, "NVS 255 (invalido) -> gestos");

  CHECK(!std::strcmp(nombreModo(Modo::Gestos), "gestos"), "nombre gestos");
  CHECK(!std::strcmp(nombreModo(Modo::Inclinacion), "inclinacion"), "nombre inclinacion");

  CHECK(gestoSegunModo(Modo::Gestos, Gesto::Arriba) == Gesto::Arriba, "gestos: ARRIBA pasa");
  CHECK(gestoSegunModo(Modo::Gestos, Gesto::Abajo) == Gesto::Abajo, "gestos: ABAJO pasa");
  CHECK(gestoSegunModo(Modo::Inclinacion, Gesto::Arriba) == Gesto::Ninguno, "inclinacion: ARRIBA no sale");
  CHECK(gestoSegunModo(Modo::Inclinacion, Gesto::Abajo) == Gesto::Ninguno, "inclinacion: ABAJO no sale");
  CHECK(gestoSegunModo(Modo::Inclinacion, Gesto::Ninguno) == Gesto::Ninguno, "inclinacion: sin gesto sigue sin gesto");

  CHECK(elegirEjeY(Modo::Gestos, 100, -200) == -200, "gestos: Y = velocidad de cabeceo");
  CHECK(elegirEjeY(Modo::Inclinacion, 100, -200) == 100, "inclinacion: Y = angulo de cabeceo");

  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
