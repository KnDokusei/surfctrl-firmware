// Prueba del volante (inclinación lateral -> eje X) en el PC, sintética y con la captura real.
// Compilar y correr:  g++ -std=c++17 -Wall -Isrc -Iinclude test/host/test_volante.cpp src/volante.cpp -o /tmp/tvo && /tmp/tvo
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include "config.h"
#include "volante.h"

static int fallas = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("FALLA: %s\n", msg); fallas++; } else { std::printf("ok   : %s\n", msg); } } while (0)

static const double RAD = M_PI / 180.0;

// Control inclinado `grados` alrededor de X, con Z hacia arriba en reposo.
static void inclinadoX(float a[3], double grados) {
  a[0] = 0;
  a[1] = (float)std::sin(grados * RAD);
  a[2] = (float)std::cos(grados * RAD);
}

static Volante nuevo(float signo = 1.0f) { return Volante(0, 2, signo, 0.3f, 45.0f, 3.0f, 0.15f); }

static bool cerca(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

int main() {
  float a[3];

  CHECK(escalarEje(250, 500) == 16383 && escalarEje(500, 500) == 32767 && escalarEje(0, 500) == 0,
        "escalarEje: proporcional, tope 32767");
  CHECK(escalarEje(600, 500) == 32767 && escalarEje(-600, 500) == -32767, "escalarEje: satura en +-32767");

  {
    auto v = nuevo();
    inclinadoX(a, 0);
    v.actualizar(a, 0, 1000);
    CHECK(cerca(v.angulo(), 0, 0.01) && v.eje() == 0, "plano en reposo -> 0");
  }
  {
    auto v = nuevo();
    inclinadoX(a, 30);
    v.actualizar(a, 0, 1000);
    CHECK(cerca(v.angulo(), 30, 0.01), "primera muestra toma el angulo de la gravedad (30)");
    CHECK(std::abs(v.eje() - 21064) <= 2, "30 grados -> (30-3)/(45-3) del tope = 21064");
  }
  {
    auto v = nuevo();
    inclinadoX(a, 60);
    v.actualizar(a, 0, 1000);
    const int16_t mas = v.eje();
    auto w = nuevo();
    inclinadoX(a, -60);
    w.actualizar(a, 0, 1000);
    CHECK(mas == 32767 && w.eje() == -32767, "60 grados -> tope; -60 -> -tope");
  }
  {
    auto v = nuevo();
    inclinadoX(a, 2);
    v.actualizar(a, 0, 1000);
    auto w = nuevo();
    inclinadoX(a, -2.9);
    w.actualizar(a, 0, 1000);
    CHECK(v.eje() == 0 && w.eje() == 0, "dentro de la zona muerta (+-3) -> 0");
  }
  {
    auto v = nuevo(-1.0f);
    inclinadoX(a, 30);
    v.actualizar(a, 0, 1000);
    CHECK(cerca(v.angulo(), -30, 0.01), "signo -1 invierte el angulo");
  }
  {
    // giro alrededor de Y con Z arriba: la gravedad aparece en -X
    Volante v(1, 2, 1.0f, 0.3f, 45.0f, 3.0f, 0.15f);
    const float b[3] = {(float)-std::sin(20 * RAD), 0, (float)std::cos(20 * RAD)};
    v.actualizar(b, 0, 1000);
    CHECK(cerca(v.angulo(), 20, 0.01), "giro en Y con Z arriba -> +20");
  }
  {
    // sensor montado con X hacia arriba y giro alrededor de Z: la gravedad aparece en -Y
    Volante v(2, 0, 1.0f, 0.3f, 45.0f, 3.0f, 0.15f);
    const float b[3] = {(float)std::cos(25 * RAD), (float)-std::sin(25 * RAD), 0};
    v.actualizar(b, 0, 1000);
    CHECK(cerca(v.angulo(), 25, 0.01), "giro en Z con X arriba -> +25");
  }
  {
    // la gravedad cambia de golpe a 30 grados sin giro medido: el filtro la sigue con retardo
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 0);
    for (; t < 2000; t += 5) v.actualizar(a, 0, t);
    inclinadoX(a, 30);
    for (uint32_t fin = t + 50; t < fin; t += 5) v.actualizar(a, 0, t);
    const float a50 = v.angulo();
    for (uint32_t fin = t + 1450; t < fin; t += 5) v.actualizar(a, 0, t);
    CHECK(a50 < 15, "escalon de gravedad: a los 50 ms aun no llega a la mitad");
    CHECK(v.angulo() > 29, "escalon de gravedad: a los 1,5 s ya llego");
  }
  {
    // giro real a 60 grados/s durante 0,5 s, con la gravedad acompanando: sigue al angulo
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 0);
    v.actualizar(a, 0, t);
    for (int i = 1; i <= 100; i++) {
      t += 5;
      inclinadoX(a, 60.0 * i * 0.005);
      v.actualizar(a, 60, t);
    }
    CHECK(cerca(v.angulo(), 30, 1.0), "giro a 60 grados/s por 0,5 s -> 30");
  }
  {
    // tiron lineal de 1,5 g de costado por 20 ms sin girar: casi no mueve el volante
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 0);
    for (; t < 1500; t += 5) v.actualizar(a, 0, t);
    float maxAbs = 0;
    const float tiron[3] = {0, 1.5f, 1.0f};
    for (int i = 0; i < 4; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(tiron, 0, t)));
    for (int i = 0; i < 40; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(a, 0, t)));
    CHECK(maxAbs < 6, "tiron lateral de 20 ms -> menos de 6 grados");
  }
  {
    // frenar una bajada de la mano: la aceleracion medida apunta hacia abajo (az = -2 g) por 100 ms
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 0);
    for (; t < 1500; t += 5) v.actualizar(a, 0, t);
    float maxAbs = 0;
    const float frenada[3] = {0, 0.05f, -2.0f};
    for (int i = 0; i < 20; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(frenada, 0, t)));
    for (int i = 0; i < 20; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(a, 0, t)));
    CHECK(maxAbs < 3, "aceleracion invertida (frenada de -2 g) por 100 ms -> el volante no se mueve");
  }
  {
    // caida libre: casi no hay aceleracion medida y su direccion no dice nada
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 0);
    for (; t < 1500; t += 5) v.actualizar(a, 0, t);
    float maxAbs = 0;
    const float caida[3] = {0, 0.08f, 0.03f};
    for (int i = 0; i < 20; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(caida, 0, t)));
    CHECK(maxAbs < 3, "caida libre (|a| = 0,09 g) por 100 ms -> el volante no se mueve");
  }
  {
    // sin lecturas por mas de 100 ms: vuelve a tomar la gravedad directamente
    auto v = nuevo();
    inclinadoX(a, 0);
    v.actualizar(a, 0, 1000);
    inclinadoX(a, 40);
    v.actualizar(a, 0, 1200);
    CHECK(cerca(v.angulo(), 40, 0.01), "hueco de 200 ms -> reinicia con la gravedad");
  }
  {
    // punta hacia arriba pasada la vertical (cabeceo de 100 grados) sin inclinar de lado: con atan2(ay, az)
    // el eje vertical queda negativo y el angulo saltaba a 180 (hardware 23-11: X de +32767 a -32767)
    auto v = nuevo();
    const float b[3] = {(float)-std::sin(100 * RAD), 0, (float)std::cos(100 * RAD)};
    v.actualizar(b, 0, 1000);
    CHECK(cerca(v.angulo(), 0, 0.01), "cabeceo de 100 grados sin inclinar de lado -> 0, no se da vuelta");
  }
  {
    // el mismo cabeceo con el eje lateral levantado 30 grados -> 30, sin importar el cabeceo
    auto v = nuevo();
    const double resto = std::cos(30 * RAD);
    const float b[3] = {(float)(-resto * std::sin(100 * RAD)), (float)std::sin(30 * RAD), (float)(resto * std::cos(100 * RAD))};
    v.actualizar(b, 0, 1000);
    CHECK(cerca(v.angulo(), 30, 0.01), "eje lateral levantado 30 grados con cabeceo de 100 -> 30");
  }
  {
    // cero de 3,5 grados (sensor inclinado dentro de la caja): esa posicion pasa a ser 0
    auto v = nuevo();
    v.calibrar(3.5f, 1.0f);
    inclinadoX(a, 3.5);
    v.actualizar(a, 0, 1000);
    CHECK(cerca(v.angulo(), 0, 0.01) && v.eje() == 0, "cero de 3,5: inclinado 3,5 -> 0");
    auto w = nuevo();
    w.calibrar(3.5f, 1.0f);
    inclinadoX(a, 33.5);
    w.actualizar(a, 0, 1000);
    CHECK(cerca(w.angulo(), 30, 0.01) && std::abs(w.eje() - 21064) <= 2, "cero de 3,5: inclinado 33,5 -> 30");
  }
  {
    // calibrar en marcha no deja una cola de 1 s: la siguiente muestra ya usa el cero nuevo
    auto v = nuevo();
    uint32_t t = 1000;
    inclinadoX(a, 3.5);
    for (; t < 2000; t += 5) v.actualizar(a, 0, t);
    v.calibrar(3.5f, 1.0f);
    v.actualizar(a, 0, t);
    CHECK(cerca(v.angulo(), 0, 0.01), "calibrar en marcha -> la siguiente muestra ya da 0");
  }
  {
    // MPU-6050 clon que mide 1,11 g en reposo y la mano lo mueve un poco (1,16 g): con la referencia
    // en 1 g la gravedad queda fuera de la tolerancia y el volante no la sigue; con 1,11 g si
    auto escalon = [&](Volante& v) {
      uint32_t t = 1000;
      inclinadoX(a, 0);
      for (int i = 0; i < 3; i++) a[i] *= 1.11f;
      for (; t < 2000; t += 5) v.actualizar(a, 0, t);
      inclinadoX(a, 30);
      for (int i = 0; i < 3; i++) a[i] *= 1.16f;
      for (uint32_t fin = t + 1500; t < fin; t += 5) v.actualizar(a, 0, t);
      return v.angulo();
    };
    auto v = nuevo();
    auto w = nuevo();
    w.calibrar(0, 1.11f);
    const float sinRef = escalon(v), conRef = escalon(w);
    CHECK(sinRef < 1 && conRef > 29, "|a| de referencia 1,11 g: sigue a la gravedad medida a 1,16 g");
  }
  {
    // la referencia no abre la puerta a las frenadas: -2 g sigue descartado
    auto v = nuevo();
    v.calibrar(0, 1.11f);
    uint32_t t = 1000;
    inclinadoX(a, 0);
    for (; t < 1500; t += 5) v.actualizar(a, 0, t);
    float maxAbs = 0;
    const float frenada[3] = {0, 0.05f, -2.0f};
    for (int i = 0; i < 20; i++, t += 5) maxAbs = std::fmax(maxAbs, std::fabs(v.actualizar(frenada, 0, t)));
    CHECK(maxAbs < 3, "con referencia 1,11 g la frenada de -2 g sigue sin mover el volante");
  }
  {
    // medicion del cero (comando z): promedio del angulo y de |a| con el control quieto
    MedidaCero m;
    for (int i = 0; i < 200; i++) m.agregar(3.4f + 0.5f * std::sin(i * 0.7), 1.11f);
    CHECK(m.evaluar(3.0f, 15.0f) == ResultadoCero::Ok && cerca(m.cero(), 3.4, 0.05) && cerca(m.norma(), 1.11, 0.001),
          "medida del cero: quieto con ruido de +-0,5 -> cero 3,4 y |a| 1,11");
    MedidaCero movido;
    for (int i = 0; i < 200; i++) movido.agregar(3.0f + 6.0f * i / 199, 1.0f);
    CHECK(movido.evaluar(3.0f, 15.0f) == ResultadoCero::SeMovio, "medida del cero: el angulo vario 6 grados -> SeMovio");
    MedidaCero inclinado;
    for (int i = 0; i < 200; i++) inclinado.agregar(20.0f, 1.0f);
    CHECK(inclinado.evaluar(3.0f, 15.0f) == ResultadoCero::MuyInclinado, "medida del cero: 20 grados -> MuyInclinado");
    MedidaCero sacudido;
    for (int i = 0; i < 200; i++) sacudido.agregar(1.0f, 1.5f);
    CHECK(sacudido.evaluar(3.0f, 15.0f) == ResultadoCero::NormaRara, "medida del cero: |a| de 1,5 g -> NormaRara");
    MedidaCero vacio;
    CHECK(vacio.evaluar(3.0f, 15.0f) == ResultadoCero::SinMuestras, "medida del cero: sin muestras -> SinMuestras");
  }
  {
    // gravedad() da el angulo sin el cero: es lo que promedia el comando z
    auto v = nuevo();
    v.calibrar(3.5f, 1.0f);
    inclinadoX(a, 10);
    CHECK(cerca(v.gravedad(a), 10, 0.01), "gravedad() no resta el cero");
  }
  {
    // desborde de millis() en medio de un escalon: el filtro no lo toma como hueco
    auto v = nuevo();
    uint32_t t = 0xFFFFFFE0u;
    inclinadoX(a, 0);
    v.actualizar(a, 0, t);
    inclinadoX(a, 30);
    for (int i = 0; i < 10; i++) { t += 5; v.actualizar(a, 0, t); }
    CHECK(v.angulo() < 15, "funciona cruzando el desborde de millis()");
  }

  // Cabeceo (modo inclinacion, m1): la misma clase con los ejes de config.h. Gravedad y giroscopio tienen que dar el
  // mismo signo; si no, el filtro tira el angulo hacia atras mientras se inclina.
  {
    auto v = Volante(EJE_PITCH, EJE_VERTICAL, SIGNO_PITCH, VOLANTE_TAU_S, VOLANTE_MAX_GRADOS,
                     VOLANTE_ZONA_MUERTA_GRADOS, VOLANTE_TOLERANCIA_G);
    // Gravedad vista por el sensor girado `grados` (regla de la mano derecha) alrededor de EJE_PITCH.
    auto gravedadGirada = [](float g[3], double grados) {
      const int i = (EJE_PITCH + 1) % 3, j = (EJE_PITCH + 2) % 3;
      const double phi = -grados * RAD;
      float g0[3] = {0, 0, 0};
      g0[EJE_VERTICAL] = 1;
      g[EJE_PITCH] = g0[EJE_PITCH];
      g[i] = (float)(std::cos(phi) * g0[i] - std::sin(phi) * g0[j]);
      g[j] = (float)(std::sin(phi) * g0[i] + std::cos(phi) * g0[j]);
    };
    double peor = 0;
    uint32_t t = 1000;
    gravedadGirada(a, 0);
    v.actualizar(a, 0, t);
    for (int k = 1; k <= 200; k++) {  // +20 grados/s durante 1 s, en pasos de 5 ms
      t += 5;
      const double grados = 20.0 * k / 200;
      gravedadGirada(a, grados);
      v.actualizar(a, 20.0f * SIGNO_PITCH, t);
      peor = std::fmax(peor, std::fabs(v.angulo() - SIGNO_PITCH * grados));
    }
    std::printf("       cabeceo: angulo final %.2f, peor desvio %.3f grados\n", v.angulo(), peor);
    CHECK(cerca(v.angulo(), 20 * SIGNO_PITCH, 1.0) && peor < 1.0,
          "cabeceo (EJE_PITCH): gravedad y giroscopio coinciden en signo, sigue el angulo");
    CHECK(v.eje() > 0, "cabeceo positivo (punta arriba con SIGNO_PITCH = 1) -> Y positivo");
  }

  // Captura real del BNO055 (17-11): 5 giros de muneca por lado, subidas/bajadas y reposo.
  {
    std::ifstream f("test/host/datos/captura_bno055_desplazamiento.csv");
    std::string linea;
    std::getline(f, linea);  // encabezado
    auto v = Volante(EJE_ROLL, EJE_VERTICAL, SIGNO_ROLL, VOLANTE_TAU_S, VOLANTE_MAX_GRADOS,
                     VOLANTE_ZONA_MUERTA_GRADOS, VOLANTE_TOLERANCIA_G);
    std::map<std::string, float> minimo, maximo;
    int filas = 0;
    while (std::getline(f, linea)) {
      std::stringstream ss(linea);
      std::string c[11];
      for (int i = 0; i < 11 && std::getline(ss, c[i], ','); i++) {}
      if (c[2] != "x") continue;  // las filas "g" solo marcan gestos detectados
      const float g[3] = {std::stof(c[4]), std::stof(c[5]), std::stof(c[6])};
      const float ac[3] = {std::stof(c[7]), std::stof(c[8]), std::stof(c[9])};
      const float ang = v.actualizar(ac, g[EJE_ROLL] * SIGNO_ROLL, (uint32_t)std::stoul(c[3]));
      const std::string fase = c[0];
      if (!minimo.count(fase)) minimo[fase] = maximo[fase] = ang;
      minimo[fase] = std::fmin(minimo[fase], ang);
      maximo[fase] = std::fmax(maximo[fase], ang);
      filas++;
    }
    std::printf("       captura: %d filas; angulo min/max por fase:", filas);
    for (auto& [fase, mn] : minimo) std::printf(" %s %.1f/%.1f", fase.c_str(), mn, maximo[fase]);
    std::printf("\n");
    CHECK(filas > 4000, "captura leida");
    // Los tramos QUIETO de esta captura incluyen movimiento (hasta 3 g), asi que no sirven como reposo.
    // Al subir/bajar la mano la muneca gira a lo mas ~7 grados (SUBE) y ~15 (BAJA) segun el giroscopio;
    // sin descartar las frenadas el volante llegaba a -63 grados.
    CHECK(std::fmax(-minimo["SUBE"], maximo["SUBE"]) < 20 && std::fmax(-minimo["BAJA"], maximo["BAJA"]) < 30,
          "captura: subir/bajar la mano no lleva el volante al tope (SUBE < 20, BAJA < 30 grados)");
    CHECK(maximo["DERECHA"] > 15 && minimo["IZQUIERDA"] < -15,
          "captura: giro a la derecha -> angulo positivo; a la izquierda -> negativo");
  }

  std::printf("\n%s (%d fallas)\n", fallas ? "HAY FALLAS" : "TODO OK", fallas);
  return fallas ? 1 : 0;
}
