// Prueba del vigilante de la conexión BLE en el PC (sin ESP32).
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc test/host/test_vigilante.cpp src/vigilante.cpp -o /tmp/tv && /tmp/tv
#include <cstdio>
#include "vigilante.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

static VigilanteBle nuevo() { return VigilanteBle(1000, 30000); }

static const EstadoBle LIBRE_ANUNCIANDO = {0, true, false};
static const EstadoBle LIBRE_SIN_ANUNCIO = {0, false, false};
static const EstadoBle CONECTADO_OK = {1, false, true};
static const EstadoBle SIN_CIFRAR = {1, false, false};

int main() {
  {
    auto v = nuevo();
    CHECK(v.actualizar(CONECTADO_OK, 0) == AccionBle::Nada && v.actualizar(CONECTADO_OK, 60000) == AccionBle::Nada,
          "conectado y cifrado, sin anunciar -> nada");
  }
  {
    auto v = nuevo();
    CHECK(v.actualizar({1, true, true}, 0) == AccionBle::DetenerAnuncio, "conectado y anunciando -> detener anuncio");
  }
  {
    auto v = nuevo();
    bool ok = v.actualizar({2, true, true}, 0) == AccionBle::CortarSobrantes &&
              v.actualizar({2, false, true}, 1) == AccionBle::CortarSobrantes;
    CHECK(ok, "dos conexiones -> cortar sobrantes");
  }
  {
    auto v = nuevo();
    bool ok = true;
    for (uint32_t t = 0; t <= 5000; t += 5) ok = ok && v.actualizar(LIBRE_ANUNCIANDO, t) == AccionBle::Nada;
    CHECK(ok, "libre y anunciando -> nada");
  }
  {
    auto v = nuevo();
    bool ok = v.actualizar(LIBRE_SIN_ANUNCIO, 0) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, 999) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, 1000) == AccionBle::ReanudarAnuncio &&
              v.actualizar(LIBRE_SIN_ANUNCIO, 1001) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, 2000) == AccionBle::ReanudarAnuncio;
    CHECK(ok, "libre sin anunciar 1 s -> reanudar, y de nuevo 1 s despues");
  }
  {
    auto v = nuevo();
    v.actualizar(LIBRE_SIN_ANUNCIO, 0);
    v.actualizar(LIBRE_SIN_ANUNCIO, 500);
    v.actualizar(LIBRE_ANUNCIANDO, 600);
    v.actualizar(LIBRE_SIN_ANUNCIO, 700);
    bool ok = v.actualizar(LIBRE_SIN_ANUNCIO, 1500) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, 1700) == AccionBle::ReanudarAnuncio;
    CHECK(ok, "volver a anunciar reinicia el plazo de reanudar");
  }
  {
    auto v = nuevo();
    bool ok = v.actualizar(SIN_CIFRAR, 0) == AccionBle::Nada &&
              v.actualizar(SIN_CIFRAR, 29999) == AccionBle::Nada &&
              v.actualizar(SIN_CIFRAR, 30000) == AccionBle::CortarSinCifrar;
    CHECK(ok, "conexion sin cifrar 30 s -> cortar");
  }
  {
    auto v = nuevo();
    v.actualizar(SIN_CIFRAR, 0);
    v.actualizar(SIN_CIFRAR, 10000);
    v.actualizar(CONECTADO_OK, 10001);
    CHECK(v.actualizar(CONECTADO_OK, 40000) == AccionBle::Nada, "si se cifra a tiempo no se corta");
  }
  {
    auto v = nuevo();
    bool ok = v.actualizar({1, true, false}, 0) == AccionBle::DetenerAnuncio &&
              v.actualizar(SIN_CIFRAR, 1) == AccionBle::Nada &&
              v.actualizar(SIN_CIFRAR, 30000) == AccionBle::CortarSinCifrar;
    CHECK(ok, "sin cifrar y anunciando: primero detener, el plazo de 30 s corre igual");
  }
  {
    // desborde de millis(): empieza cerca de 2^32
    auto v = nuevo();
    const uint32_t t0 = 0xFFFFFF00u;
    bool ok = v.actualizar(LIBRE_SIN_ANUNCIO, t0) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, t0 + 999) == AccionBle::Nada &&
              v.actualizar(LIBRE_SIN_ANUNCIO, t0 + 1000) == AccionBle::ReanudarAnuncio;
    CHECK(ok, "funciona cruzando el desborde de millis()");
  }
  {
    const AccionBle todas[] = {AccionBle::Nada, AccionBle::CortarSobrantes, AccionBle::DetenerAnuncio,
                               AccionBle::CortarSinCifrar, AccionBle::ReanudarAnuncio};
    bool ok = true;
    for (AccionBle a : todas) ok = ok && nombreAccion(a) != nullptr && nombreAccion(a)[0] != '\0';
    CHECK(ok, "nombreAccion tiene texto para cada accion");
  }
  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
