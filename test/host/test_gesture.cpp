// Prueba del detector de gestos en el PC (sin ESP32).
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc test/host/test_gesture.cpp src/gesture.cpp -o /tmp/tg && /tmp/tg
#include <cstdio>
#include <cmath>
#include <vector>
#include "gesture.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

// Simula un giro de muñeca: pulso seno de amplitud A (°/s) y duración d (ms), muestreado cada 5 ms.
// Si rebote=true agrega la vuelta (pulso de signo contrario con 70 % de amplitud).
struct Muestra { uint32_t t; float roll; float pitch; };

static std::vector<Muestra> flick(uint32_t t0, float ampRoll, float ampPitch, uint32_t dur, bool rebote) {
  std::vector<Muestra> v;
  for (uint32_t t = 0; t <= dur; t += 5) {
    float s = std::sin(M_PI * t / dur);
    v.push_back({t0 + t, ampRoll * s, ampPitch * s});
  }
  uint32_t t1 = t0 + dur;
  if (rebote) {
    for (uint32_t t = 5; t <= dur; t += 5) {
      float s = std::sin(M_PI * t / dur);
      v.push_back({t1 + t, -0.7f * ampRoll * s, -0.7f * ampPitch * s});
    }
    t1 += dur;
  }
  for (uint32_t t = 5; t <= 200; t += 5) v.push_back({t1 + t, 0, 0});  // reposo
  return v;
}

static std::vector<Gesto> correr(DetectorGestos& d, const std::vector<Muestra>& m) {
  std::vector<Gesto> out;
  for (auto& s : m) {
    Gesto g = d.actualizar(s.roll, s.pitch, s.t);
    if (g != Gesto::Ninguno) out.push_back(g);
  }
  return out;
}

static DetectorGestos nuevo() { return DetectorGestos(200.0f, 0.4f, 250, 500, 100); }

int main() {
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, 400, 0, 120, false));
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "flick derecha simple -> 1 DERECHA");
  }
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, -400, 0, 120, false));
    CHECK(r.size() == 1 && r[0] == Gesto::Izquierda, "flick izquierda simple -> 1 IZQUIERDA");
  }
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, 400, 0, 120, true));
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "flick derecha con rebote de muñeca -> solo 1 DERECHA");
  }
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, 0, 350, 150, true));
    CHECK(r.size() == 1 && r[0] == Gesto::Arriba, "flick arriba con rebote -> solo 1 ARRIBA");
  }
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, 150, 120, 120, false));
    CHECK(r.empty(), "movimiento lento bajo el umbral -> nada");
  }
  {
    auto d = nuevo();
    auto a = flick(1000, 400, 0, 120, false);
    auto b = flick(a.back().t + 5, 400, 0, 120, false);  // dos derechas seguidas
    a.insert(a.end(), b.begin(), b.end());
    auto r = correr(d, a);
    CHECK(r.size() == 2 && r[0] == Gesto::Derecha && r[1] == Gesto::Derecha, "dos flicks derecha seguidos -> 2 DERECHA");
  }
  {
    auto d = nuevo();
    auto a = flick(1000, 400, 0, 120, false);
    auto b = flick(a.back().t + 5, -400, 0, 120, false);  // derecha, pausa de 200 ms, izquierda
    a.insert(a.end(), b.begin(), b.end());
    auto r = correr(d, a);
    CHECK(r.size() == 2 && r[0] == Gesto::Derecha && r[1] == Gesto::Izquierda, "derecha, pausa 200 ms, izquierda -> 2 gestos");
  }
  {
    // derecha y casi de inmediato izquierda (pausa de 40 ms): se trata como rebote
    auto d = nuevo();
    std::vector<Muestra> a;
    for (uint32_t t = 0; t <= 120; t += 5) a.push_back({1000 + t, 400.0f * (float)std::sin(M_PI * t / 120), 0});
    for (uint32_t t = 5; t <= 40; t += 5) a.push_back({1120 + t, 0, 0});
    for (uint32_t t = 5; t <= 120; t += 5) a.push_back({1160 + t, -400.0f * (float)std::sin(M_PI * t / 120), 0});
    auto r = correr(d, a);
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "pausa de solo 40 ms antes del contrario -> se ignora como rebote");
  }
  {
    // Giro rápido (120 ms) y vuelta lenta (300 ms) sin pausa: la vuelta sigue sobre el umbral
    // cuando termina el bloqueo. Visto con el BNO055: salía el gesto contrario a los 250 ms.
    auto d = nuevo();
    std::vector<Muestra> a;
    for (uint32_t t = 0; t <= 120; t += 5) a.push_back({1000 + t, 400.0f * (float)std::sin(M_PI * t / 120), 0});
    for (uint32_t t = 5; t <= 300; t += 5) a.push_back({1120 + t, -300.0f * (float)std::sin(M_PI * t / 300), 0});
    for (uint32_t t = 5; t <= 200; t += 5) a.push_back({1420 + t, 0, 0});
    auto r = correr(d, a);
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "giro rapido + vuelta lenta sin pausa -> solo 1 DERECHA");
  }
  {
    // Lo mismo en pitch, con la vuelta cruzando el eje contrario.
    auto d = nuevo();
    std::vector<Muestra> a;
    for (uint32_t t = 0; t <= 120; t += 5) a.push_back({1000 + t, 0, -380.0f * (float)std::sin(M_PI * t / 120)});
    for (uint32_t t = 5; t <= 280; t += 5) a.push_back({1120 + t, 0, 290.0f * (float)std::sin(M_PI * t / 280)});
    for (uint32_t t = 5; t <= 200; t += 5) a.push_back({1400 + t, 0, 0});
    auto r = correr(d, a);
    CHECK(r.size() == 1 && r[0] == Gesto::Abajo, "abajo + vuelta lenta sin pausa -> solo 1 ABAJO");
  }
  {
    // Cambio deliberado cuyo segundo giro empieza dentro del bloqueo: la pausa previa (~110 ms)
    // cuenta aunque el gesto se acepte después, al terminar el bloqueo.
    auto d = nuevo();
    std::vector<Muestra> a;
    for (uint32_t t = 0; t <= 120; t += 5) a.push_back({1000 + t, 400.0f * (float)std::sin(M_PI * t / 120), 0});
    for (uint32_t t = 5; t <= 110; t += 5) a.push_back({1120 + t, 0, 0});
    for (uint32_t t = 5; t <= 120; t += 5) a.push_back({1230 + t, -400.0f * (float)std::sin(M_PI * t / 120), 0});
    for (uint32_t t = 5; t <= 200; t += 5) a.push_back({1350 + t, 0, 0});
    auto r = correr(d, a);
    CHECK(r.size() == 2 && r[0] == Gesto::Derecha && r[1] == Gesto::Izquierda,
          "pausa de 110 ms y contrario dentro del bloqueo -> 2 gestos");
  }
  {
    auto d = nuevo();
    auto r = correr(d, flick(1000, 420, 300, 120, false));
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "movimiento diagonal -> gana el eje dominante");
  }
  {
    // Volante (VOLANTE=1): un volantazo (roll 800 °/s) arrastra ~450 °/s de cabeceo (hardware 23-11). Con el
    // roll fuera del detector salía un salto falso; con el roll dentro gana el lateral, que no se emite.
    DetectorGestos sinRoll(300.0f, 0.4f, 250, 500, 100), conRoll(300.0f, 0.4f, 250, 500, 100);
    std::vector<Gesto> antes, ahora;
    for (auto& s : flick(1000, 800, 450, 150, true)) {
      const Gesto a = sinRoll.actualizar(0, s.pitch, s.t);
      const Gesto b = soloVertical(conRoll.actualizar(s.roll, s.pitch, s.t));
      if (a != Gesto::Ninguno) antes.push_back(a);
      if (b != Gesto::Ninguno) ahora.push_back(b);
    }
    CHECK(!antes.empty() && ahora.empty(), "volantazo con cabeceo de 450: sin roll salia un salto; con roll, nada");
  }
  {
    // un salto real con algo de giro lateral (~35 %, visto con el BNO055) sigue saliendo
    DetectorGestos d(300.0f, 0.4f, 250, 500, 100);
    std::vector<Gesto> r;
    for (auto& s : flick(1000, 200, 575, 120, true)) {
      const Gesto g = soloVertical(d.actualizar(s.roll, s.pitch, s.t));
      if (g != Gesto::Ninguno) r.push_back(g);
    }
    CHECK(r.size() == 1 && r[0] == Gesto::Arriba, "salto con 35 % de giro lateral -> 1 ARRIBA");
  }
  CHECK(soloVertical(Gesto::Izquierda) == Gesto::Ninguno && soloVertical(Gesto::Derecha) == Gesto::Ninguno &&
            soloVertical(Gesto::Arriba) == Gesto::Arriba && soloVertical(Gesto::Abajo) == Gesto::Abajo,
        "soloVertical descarta izq/der y deja arriba/abajo");
  {
    // desborde de millis(): empieza cerca de 2^32
    auto d = nuevo();
    auto a = flick(0xFFFFFF00u, 400, 0, 120, false);
    auto r = correr(d, a);
    CHECK(r.size() == 1 && r[0] == Gesto::Derecha, "funciona cruzando el desborde de millis()");
  }
  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
