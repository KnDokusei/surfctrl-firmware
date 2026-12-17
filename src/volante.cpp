#include "volante.h"
#include <math.h>

// Sin lecturas por más que esto (I2C caído, recalibración): se vuelve a partir de la gravedad.
static constexpr uint32_t HUECO_MS = 100;
static constexpr float GRADOS = 57.29578f;

int16_t escalarEje(float valor, float maximo) {
  float v = valor / maximo * 32767.0f;
  if (v > 32767.0f) v = 32767.0f;
  if (v < -32767.0f) v = -32767.0f;
  return (int16_t)v;
}

Volante::Volante(int eG, int eV, float s, float tau, float max, float zm, float tolG)
    : ejeGiro(eG), ejeVertical(eV), signo(s), tauS(tau), maxGrados(max), zonaMuerta(zm), toleranciaG(tolG) {}

float Volante::gravedad(const float a[3]) const {
  // Al inclinar alrededor de ejeGiro, la gravedad pasa del eje vertical al tercer eje. Su signo depende
  // de si (giro, tercero, vertical) va en orden X->Y->Z (regla de la mano derecha, como el giroscopio).
  const int tercero = 3 - ejeGiro - ejeVertical;
  const float s = ((tercero - ejeGiro + 3) % 3 == 1) ? 1.0f : -1.0f;
  // Ángulo del eje lateral sobre la horizontal: el denominador junta el eje vertical y el del giro, así el
  // cabeceo no cuenta. Con atan2(tercero, vertical) solo, pasar la vertical con la punta hacia arriba dejaba
  // el eje vertical negativo y el ángulo saltaba a ±180° (hardware 23-11).
  const float resto = sqrtf(a[ejeGiro] * a[ejeGiro] + a[ejeVertical] * a[ejeVertical]);
  return signo * atan2f(s * a[tercero], resto) * GRADOS;
}

void Volante::calibrar(float ceroGrados, float normaRefG) {
  ceroG = ceroGrados;
  refG = normaRefG;
  iniciado = false;
}

float Volante::actualizar(const float a[3], float velDps, uint32_t ahoraMs) {
  const float grav = gravedad(a) - ceroG;
  const uint32_t dtMs = ahoraMs - tPrevio;
  tPrevio = ahoraMs;
  if (!iniciado || dtMs > HUECO_MS) {
    iniciado = true;
    ang = grav;
    return ang;
  }
  const float dt = dtMs / 1000.0f;
  ang += velDps * dt;
  // Lejos de la |a| de reposo la aceleración medida no es la gravedad: solo manda el giroscopio. Relativo a
  // refG porque el error de escala del acelerómetro multiplica todo lo que mide.
  const float norma = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  if (fabsf(norma - refG) <= toleranciaG * refG) {
    const float alfa = tauS / (tauS + dt);
    ang = alfa * ang + (1.0f - alfa) * grav;
  }
  return ang;
}

// Un acelerómetro sano en reposo mide 1 g con algunos % de error de escala (el clon del 23-11: 1,11 g).
static constexpr float NORMA_DESVIO_MAX = 0.25f;

void MedidaCero::agregar(float anguloGravedad, float normaG) {
  if (n == 0) minAng = maxAng = anguloGravedad;
  if (anguloGravedad < minAng) minAng = anguloGravedad;
  if (anguloGravedad > maxAng) maxAng = anguloGravedad;
  sumaAng += anguloGravedad;
  sumaNorma += normaG;
  n++;
}

ResultadoCero MedidaCero::evaluar(float variacionMax, float ceroMax) const {
  if (n == 0) return ResultadoCero::SinMuestras;
  if (maxAng - minAng > variacionMax) return ResultadoCero::SeMovio;
  if (fabsf(norma() - 1.0f) > NORMA_DESVIO_MAX) return ResultadoCero::NormaRara;
  if (fabsf(cero()) > ceroMax) return ResultadoCero::MuyInclinado;
  return ResultadoCero::Ok;
}

float MedidaCero::cero() const { return n ? sumaAng / n : 0; }
float MedidaCero::norma() const { return n ? sumaNorma / n : 0; }

int16_t Volante::eje() const {
  const float mag = fabsf(ang) - zonaMuerta;
  if (mag <= 0) return 0;
  return escalarEje(ang > 0 ? mag : -mag, maxGrados - zonaMuerta);
}
