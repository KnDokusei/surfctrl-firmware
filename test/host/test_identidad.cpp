// Prueba del armado de nombre/serie BLE en el PC (sin ESP32).
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc test/host/test_identidad.cpp src/identidad.cpp -o /tmp/ti && /tmp/ti
#include <cstdio>
#include <cstring>
#include "identidad.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

static const uint8_t MAC[6] = {0x44, 0x7B, 0x30, 0x88, 0x7F, 0xA6};  // la C3 Super Mini del 18-11

int main() {
  char b[32];

  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 1, MAC) && !std::strcmp(b, "SurfCtrl1"), "numero 1 -> SurfCtrl1");
  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 3, MAC) && !std::strcmp(b, "SurfCtrl3"), "numero 3 -> SurfCtrl3");
  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 9, MAC) && !std::strcmp(b, "SurfCtrl9"), "numero 9 -> SurfCtrl9");

  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 0, MAC) && !std::strcmp(b, "SurfCtrl7FA6"), "sin numero -> MAC");
  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 10, MAC) && !std::strcmp(b, "SurfCtrl7FA6"), "numero 10 (NVS invalida) -> MAC");
  CHECK(nombreBle(b, sizeof b, "SurfCtrl", 255, MAC) && !std::strcmp(b, "SurfCtrl7FA6"), "numero 255 (NVS invalida) -> MAC");

  CHECK(nombreBle(b, sizeof b, "SurfCtrl-WROOM", 2, MAC) && !std::strcmp(b, "SurfCtrl-WROOM2"), "WROOM con numero");
  CHECK(nombreBle(b, sizeof b, "SurfCtrl-WROOM", 0, MAC) && !std::strcmp(b, "SurfCtrl-WROOM7FA6"),
        "WROOM sin numero: 18 caracteres, cabe");
  CHECK(std::strlen("SurfCtrl-WROOM7FA6") == NOMBRE_BLE_MAX, "NOMBRE_BLE_MAX = 18");

  std::strcpy(b, "basura");
  CHECK(!nombreBle(b, sizeof b, "SurfCtrl-WROOM-XYZ", 1, MAC) && b[0] == '\0', "19 caracteres -> false y vacio");
  char chico[5];
  CHECK(!nombreBle(chico, sizeof chico, "SurfCtrl", 1, MAC) && chico[0] == '\0', "buffer chico -> false y vacio");

  char s[13];
  serieDesdeMac(s, sizeof s, MAC);
  CHECK(!std::strcmp(s, "447B30887FA6"), "serie = MAC en hex");
  char m[18];
  macTexto(m, sizeof m, MAC);
  CHECK(!std::strcmp(m, "44:7B:30:88:7F:A6"), "MAC con dos puntos");

  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
