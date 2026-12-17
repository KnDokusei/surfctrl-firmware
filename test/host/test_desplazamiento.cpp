// Prueba del detector de desplazamiento vertical en el PC (sin ESP32).
// Compilar y correr (desde la raíz del proyecto):
//   g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_desplazamiento.cpp src/desplazamiento.cpp src/gesture.cpp -o /tmp/td && /tmp/td
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "config.h"
#include "desplazamiento.h"
#include "gesture.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

static DetectorDesplazamiento nuevo() {
  return DetectorDesplazamiento(DESPL_UMBRAL_G, DESPL_TAU_GRAVEDAD_S, DESPL_BLOQUEO_MS, DESPL_OPUESTO_MS,
                                DESPL_FRENADA_MS);
}

// Muestras a 200 Hz: gravedad `arriba` (unitario) + aceleración lineal vertical `lin(t)` en g.
template <typename F>
static std::vector<Gesto> correr(DetectorDesplazamiento& d, const float arriba[3], uint32_t durMs, F lin,
                                 uint32_t t0 = 1000) {
  std::vector<Gesto> out;
  for (uint32_t t = 0; t <= durMs; t += 5) {
    const float l = lin(t);
    const float ruido = 0.01f * (float)std::sin(t * 0.37);  // determinista
    float a[3];
    for (int k = 0; k < 3; k++) a[k] = arriba[k] * (1.0f + l) + ruido;
    Gesto g = d.actualizar(a, t0 + t);
    if (g != Gesto::Ninguno) out.push_back(g);
  }
  return out;
}

// Movimiento de la mano: lóbulo de aceleración de signo `s` y luego frenada contraria, 150 ms cada uno.
static float movimiento(uint32_t t, uint32_t inicio, float s, float amp = 2.2f) {
  if (t < inicio || t >= inicio + 300) return 0;
  const uint32_t u = t - inicio;
  const float lobulo = amp * (float)std::sin(M_PI * (u % 150) / 150.0);
  return u < 150 ? s * lobulo : -s * lobulo;
}

static const float Z[3] = {0, 0, 1};

static void sinteticas() {
  {
    auto d = nuevo();
    auto r = correr(d, Z, 2000, [](uint32_t) { return 0.0f; });
    CHECK(r.empty(), "reposo con ruido -> nada");
  }
  {
    auto d = nuevo();
    auto r = correr(d, Z, 1500, [](uint32_t t) { return movimiento(t, 600, +1); });
    CHECK(r.size() == 1 && r[0] == Gesto::Arriba, "subir la mano -> 1 ARRIBA (la frenada no cuenta)");
  }
  {
    auto d = nuevo();
    auto r = correr(d, Z, 1500, [](uint32_t t) { return movimiento(t, 600, -1); });
    CHECK(r.size() == 1 && r[0] == Gesto::Abajo, "bajar la mano -> 1 ABAJO");
  }
  {
    auto d = nuevo();
    auto r = correr(d, Z, 1500, [](uint32_t t) { return movimiento(t, 600, +1, 1.2f); });
    CHECK(r.empty(), "movimiento suave (1,2 g, como un giro lateral) -> nada");
  }
  {
    // Inclinar 30° en 1 s sin desplazar: la gravedad cambia de eje lentamente.
    auto d = nuevo();
    std::vector<Gesto> out;
    for (uint32_t t = 0; t <= 2000; t += 5) {
      const float ang = (float)(M_PI / 6) * std::fmin(1.0f, t / 1000.0f);
      const float a[3] = {std::sin(ang), 0, std::cos(ang)};
      Gesto g = d.actualizar(a, 1000 + t);
      if (g != Gesto::Ninguno) out.push_back(g);
    }
    CHECK(out.empty(), "inclinar 30 grados en 1 s -> nada");
  }
  {
    const float X[3] = {1, 0, 0};  // control de lado: la vertical es el eje X del sensor
    auto d = nuevo();
    auto r = correr(d, X, 1500, [](uint32_t t) { return movimiento(t, 600, +1); });
    CHECK(r.size() == 1 && r[0] == Gesto::Arriba, "control de lado (gravedad en X), subir -> ARRIBA");
  }
  {
    auto d = nuevo();
    auto r = correr(d, Z, 2500, [](uint32_t t) { return movimiento(t, 600, +1) + movimiento(t, 1600, +1); });
    CHECK(r.size() == 2 && r[0] == Gesto::Arriba && r[1] == Gesto::Arriba, "dos subidas separadas 1 s -> 2 ARRIBA");
  }
  {
    // Subir y volver enseguida: la bajada empieza 50 ms después de la frenada (dentro de DESPL_OPUESTO_MS).
    auto d = nuevo();
    auto r = correr(d, Z, 1800, [](uint32_t t) { return movimiento(t, 600, +1) + movimiento(t, 950, -1); });
    CHECK(r.size() == 1 && r[0] == Gesto::Arriba, "subir y volver enseguida -> solo ARRIBA");
  }
  {
    CHECK(combinar(Gesto::Derecha, Gesto::Ninguno) == Gesto::Derecha, "combinar: IZQ/DER del giro pasan");
    CHECK(combinar(Gesto::Arriba, Gesto::Ninguno) == Gesto::Ninguno, "combinar: ARRIBA/ABAJO del giro se descartan");
    CHECK(combinar(Gesto::Ninguno, Gesto::Abajo) == Gesto::Abajo, "combinar: ARRIBA/ABAJO del desplazamiento pasan");
  }
}

// Reproduce la captura real (BNO055, 17-11-2026) con la misma lógica del firmware en modo desplazamiento.
static void captura() {
  std::ifstream f("test/host/datos/captura_bno055_desplazamiento.csv");
  if (!f) { std::printf("FALLA: no se pudo abrir la captura (correr desde la raíz del proyecto)\n"); fallas++; return; }
  DetectorGestos giro(GESTO_UMBRAL_DPS, GESTO_REARME_FRAC, GESTO_BLOQUEO_MS, GESTO_OPUESTO_MS, GESTO_QUIETO_MS);
  auto despl = nuevo();
  std::map<std::string, std::vector<Gesto>> por;  // "FASE n" -> gestos
  std::string linea;
  std::getline(f, linea);
  while (std::getline(f, linea)) {
    std::stringstream ss(linea);
    std::string c[11];
    for (int i = 0; i < 11; i++) std::getline(ss, c[i], ',');
    if (c[2] != "x") continue;
    const uint32_t t = (uint32_t)std::stoul(c[3]);
    const float g[3] = {std::stof(c[4]), std::stof(c[5]), std::stof(c[6])};
    const float a[3] = {std::stof(c[7]), std::stof(c[8]), std::stof(c[9])};
    const float roll = g[EJE_ROLL] * SIGNO_ROLL, pitch = g[EJE_PITCH] * SIGNO_PITCH;
    Gesto r = combinar(giro.actualizar(roll, pitch, t), despl.actualizar(a, t));
    if (r != Gesto::Ninguno) por[c[0] + " " + c[1]].push_back(r);
  }
  auto cuenta = [&](const std::string& fase, Gesto g) {
    int n = 0;
    for (auto& [k, v] : por)
      if (k.rfind(fase + " ", 0) == 0) for (auto x : v) n += (x == g);
    return n;
  };
  int subeOk = 0, bajaOk = 0;
  for (int i = 1; i <= 5; i++) {
    for (auto x : por["SUBE " + std::to_string(i)]) subeOk += (x == Gesto::Arriba);
    for (auto x : por["BAJA " + std::to_string(i)]) bajaOk += (x == Gesto::Abajo);
  }
  // SUBE 1 tiene dos subidas reales; BAJA 1 se hizo fuera de su ventana (análisis del 17-11-2026).
  CHECK(subeOk >= 5, "captura: los 5 SUBE dan ARRIBA");
  CHECK(bajaOk >= 4, "captura: BAJA 2-5 dan ABAJO");
  CHECK(cuenta("SUBE", Gesto::Abajo) == 0 && cuenta("BAJA", Gesto::Arriba) == 0, "captura: ninguna direccion vertical invertida");
  CHECK(cuenta("SUBE", Gesto::Izquierda) + cuenta("SUBE", Gesto::Derecha) + cuenta("BAJA", Gesto::Izquierda) +
            cuenta("BAJA", Gesto::Derecha) == 0,
        "captura: subir/bajar no genera IZQ/DER (el giro de muñeca que lo acompaña se descarta)");
  CHECK(cuenta("IZQUIERDA", Gesto::Arriba) + cuenta("IZQUIERDA", Gesto::Abajo) + cuenta("DERECHA", Gesto::Arriba) +
            cuenta("DERECHA", Gesto::Abajo) == 0,
        "captura: los giros laterales no generan ARRIBA/ABAJO");
  CHECK(cuenta("IZQUIERDA", Gesto::Izquierda) >= 4 && cuenta("DERECHA", Gesto::Derecha) >= 5 &&
            cuenta("IZQUIERDA", Gesto::Derecha) == 0 && cuenta("DERECHA", Gesto::Izquierda) == 0,
        "captura: los giros laterales siguen funcionando (IZQ >= 4/5, DER 5/5, sin invertidos)");
}

int main() {
  sinteticas();
  captura();
  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
