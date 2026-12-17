// Prueba de la mantención por BLE (comandos y protocolo de la OTA) en el PC (sin ESP32).
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc test/host/test_mantencion.cpp src/mantencion.cpp -o /tmp/tm && /tmp/tm
#include <cstdio>
#include <cstring>
#include "mantencion.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

static const uint32_t MAX = 1310720;  // slot OTA de la Super Mini

static size_t inicio(uint8_t* d, uint32_t tamano) {
  d[0] = (uint8_t)OrdenOta::Iniciar;
  for (int i = 0; i < 4; i++) d[1 + i] = (uint8_t)(tamano >> (8 * i));
  for (int i = 0; i < 16; i++) d[5 + i] = (uint8_t)(0xA0 + i);
  return OTA_LARGO_INICIO;
}

int main() {
  {
    bool ok = comandoSoloLectura('i') && comandoSoloLectura('h') && comandoSoloLectura('?');
    for (char c : "zZnosadwcvx") ok = ok && (c == '\0' || !comandoSoloLectura(c));
    CHECK(ok, "por BLE solo i, h y ? se aceptan fuera de la ventana");
  }
  {
    SesionOta s;
    uint8_t d[OTA_LARGO_INICIO];
    PedidoOta p{};
    const size_t n = inicio(d, 649488);
    bool ok = s.interpretar(d, n, true, MAX, p) == ErrorOta::Ninguno && p.orden == OrdenOta::Iniciar &&
              p.tamano == 649488 && p.md5[0] == 0xA0 && p.md5[15] == 0xAF;
    CHECK(ok, "iniciar dentro de la ventana -> tamano y MD5 leidos");
    CHECK(s.interpretar(d, n, false, MAX, p) == ErrorOta::Cerrada, "iniciar fuera de la ventana -> Cerrada");
    inicio(d, 0);
    CHECK(s.interpretar(d, n, true, MAX, p) == ErrorOta::Tamano, "tamano 0 -> Tamano");
    inicio(d, MAX + 1);
    CHECK(s.interpretar(d, n, true, MAX, p) == ErrorOta::Tamano, "mas grande que la particion -> Tamano");
  }
  {
    SesionOta s;
    PedidoOta p{};
    uint8_t d[OTA_LARGO_INICIO];
    inicio(d, 1000);
    const uint8_t raro[] = {0x09};
    const uint8_t terminarLargo[] = {(uint8_t)OrdenOta::Terminar, 0};
    bool ok = s.interpretar(d, 0, true, MAX, p) == ErrorOta::Paquete &&
              s.interpretar(d, OTA_LARGO_INICIO - 1, true, MAX, p) == ErrorOta::Paquete &&
              s.interpretar(raro, 1, true, MAX, p) == ErrorOta::Paquete &&
              s.interpretar(terminarLargo, 2, true, MAX, p) == ErrorOta::Paquete;
    CHECK(ok, "vacio, corto, orden desconocida o largo de mas -> Paquete");
  }
  {
    SesionOta s;
    PedidoOta p{};
    const uint8_t fin[] = {(uint8_t)OrdenOta::Terminar};
    s.empezar(1000, 0);
    bool ok = s.datos(600, 10) == ErrorOta::Ninguno && s.datos(400, 20) == ErrorOta::Ninguno &&
              s.recibidos() == 1000 && s.interpretar(fin, 1, false, MAX, p) == ErrorOta::Ninguno &&
              p.orden == OrdenOta::Terminar;
    s.terminar();
    CHECK(ok && s.fase() == FaseOta::Terminada && s.error() == ErrorOta::Ninguno,
          "1000 bytes en dos partes y terminar (aun fuera de la ventana) -> Terminada");
  }
  {
    SesionOta s;
    CHECK(s.datos(10, 0) == ErrorOta::SinIniciar && s.recibidos() == 0, "datos sin iniciar -> SinIniciar");
    PedidoOta p{};
    const uint8_t fin[] = {(uint8_t)OrdenOta::Terminar};
    CHECK(s.interpretar(fin, 1, true, MAX, p) == ErrorOta::SinIniciar, "terminar sin iniciar -> SinIniciar");
  }
  {
    SesionOta s;
    s.empezar(1000, 0);
    bool ok = s.datos(600, 0) == ErrorOta::Ninguno && s.datos(401, 0) == ErrorOta::Exceso && s.recibidos() == 600;
    CHECK(ok, "mas datos que el tamano -> Exceso, sin contarlos");
    PedidoOta p{};
    const uint8_t fin[] = {(uint8_t)OrdenOta::Terminar};
    CHECK(s.interpretar(fin, 1, true, MAX, p) == ErrorOta::Incompleta, "terminar con 600 de 1000 -> Incompleta");
  }
  {
    SesionOta s;
    s.empezar(1000, 0);
    s.fallar(ErrorOta::Flash);
    s.fallar(ErrorOta::Cortada);
    bool ok = s.fase() == FaseOta::Fallida && s.error() == ErrorOta::Flash && s.datos(10, 0) == ErrorOta::SinIniciar;
    CHECK(ok, "queda el primer error y ya no acepta datos");
    s.empezar(500, 0);
    CHECK(s.fase() == FaseOta::Recibiendo && s.error() == ErrorOta::Ninguno && s.recibidos() == 0,
          "un inicio nuevo limpia el error");
  }
  {
    SesionOta s;
    s.empezar(10, 0);
    s.datos(10, 0);
    s.terminar();
    s.fallar(ErrorOta::SinIniciar);
    CHECK(s.fase() == FaseOta::Terminada && s.error() == ErrorOta::Ninguno, "un error tardio no pisa una OTA terminada");
  }
  {
    SesionOta s;
    PedidoOta p{};
    const uint8_t cancelar[] = {(uint8_t)OrdenOta::Cancelar};
    s.empezar(1000, 0);
    s.datos(100, 0);
    bool ok = s.interpretar(cancelar, 1, false, MAX, p) == ErrorOta::Ninguno && p.orden == OrdenOta::Cancelar;
    s.cancelar();
    CHECK(ok && s.fase() == FaseOta::Inactiva && s.recibidos() == 0, "cancelar se acepta siempre y vuelve a Inactiva");
  }
  {
    SesionOta s;
    CHECK(!s.vencida(100000, 10000), "sin OTA nunca vence");
    s.empezar(1000, 1000);
    bool ok = !s.vencida(10999, 10000) && s.vencida(11000, 10000);
    s.datos(10, 11000);
    ok = ok && !s.vencida(20999, 10000) && s.vencida(21000, 10000);
    CHECK(ok, "vence tras 10 s sin datos, contados desde el ultimo");
    SesionOta t;
    t.empezar(1000, 0xFFFFF000u);
    CHECK(!t.vencida(0x00000100u, 10000) && t.vencida(0x00002000u, 10000), "vence bien cruzando el desborde de millis()");
    // El loop toma `ahora` al empezar su vuelta y la tarea de NimBLE puede anotar un dato después (hardware 24-11:
    // la OTA se cortaba en ~280 KB con datos llegando a 73 KB/s).
    SesionOta u;
    u.empezar(1000, 5000);
    u.datos(10, 5003);
    CHECK(!u.vencida(5000, 10000), "un dato anotado despues de `ahora` (otra tarea) no la vence");
  }
  {
    SesionOta s;
    s.empezar(0x02000000u, 0);
    s.datos(0x01020304u, 0);
    uint8_t e[OTA_LARGO_ESTADO];
    s.estado(e);
    bool ok = e[0] == (uint8_t)FaseOta::Recibiendo && e[1] == 0 && e[2] == 0x04 && e[3] == 0x03 && e[4] == 0x02 &&
              e[5] == 0x01;
    CHECK(ok, "estado = fase, error, recibidos en little endian");
  }
  {
    const uint8_t md5[16] = {0x00, 0x01, 0x0f, 0x10, 0xab, 0xcd, 0xef, 0xff, 0, 0, 0, 0, 0, 0, 0, 0x9a};
    char hex[33];
    md5Hex(md5, hex);
    CHECK(std::strcmp(hex, "00010f10abcdefff000000000000009a") == 0, "md5Hex en minusculas, 32 caracteres");
  }
  {
    bool ok = true;
    for (int i = 0; i <= (int)ErrorOta::Cortada; i++) ok = ok && nombreErrorOta((ErrorOta)i)[0] != '\0';
    CHECK(ok, "nombreErrorOta tiene texto para cada error");
  }
  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
