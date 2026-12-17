#include "desplazamiento.h"
#include <math.h>

static constexpr float DT_MAX_S = 0.05f;      // un hueco largo no debe arrastrar la gravedad de golpe
static constexpr float REARME_FRAC = 0.4f;    // excursión que cuenta como lóbulo para la regla de frenada

DetectorDesplazamiento::DetectorDesplazamiento(float umbralG, float tauGravedadS, uint32_t bloqueo,
                                               uint32_t opuesto, uint32_t frenada)
    : umbral(umbralG), tau(tauGravedadS), bloqueoMs(bloqueo), opuestoMs(opuesto), frenadaMs(frenada) {}

Gesto DetectorDesplazamiento::actualizar(const float a[3], uint32_t ahoraMs) {
  if (!iniciado) {
    for (int k = 0; k < 3; k++) gravedad[k] = a[k];
    iniciado = true;
    tPrevio = ahoraMs;
    ultimaVertical = 0;
    return Gesto::Ninguno;
  }
  float dt = (ahoraMs - tPrevio) / 1000.0f;  // seguro ante desborde de millis()
  tPrevio = ahoraMs;
  if (dt > DT_MAX_S) dt = DT_MAX_S;
  const float k = dt / (tau + dt);
  for (int i = 0; i < 3; i++) gravedad[i] += k * (a[i] - gravedad[i]);

  const float modulo = sqrtf(gravedad[0] * gravedad[0] + gravedad[1] * gravedad[1] + gravedad[2] * gravedad[2]);
  if (modulo < 1e-3f) return Gesto::Ninguno;
  const float vert = (a[0] * gravedad[0] + a[1] * gravedad[1] + a[2] * gravedad[2]) / modulo - modulo;
  ultimaVertical = vert;

  // Frenada: el lóbulo llega justo después de uno contrario (ej. el final de una vuelta rápida,
  // que tiene el mismo signo que el gesto original y escapa a la regla de "opuesto").
  const bool trasNegativo = hayNegativo && (ahoraMs - tNegativo) < frenadaMs;
  const bool trasPositivo = hayPositivo && (ahoraMs - tPositivo) < frenadaMs;
  const float rearme = umbral * REARME_FRAC;
  if (vert > rearme) { hayPositivo = true; tPositivo = ahoraMs; }
  if (vert < -rearme) { hayNegativo = true; tNegativo = ahoraMs; }

  if (fabsf(vert) < umbral) return Gesto::Ninguno;
  const uint32_t desde = ahoraMs - tUltimo;
  if (hayUltimo && desde < bloqueoMs) return Gesto::Ninguno;
  const int8_t signo = vert > 0 ? 1 : -1;
  if (hayUltimo && signo == -signoUltimo && desde < opuestoMs) return Gesto::Ninguno;
  if (signo > 0 ? trasNegativo : trasPositivo) return Gesto::Ninguno;

  hayUltimo = true;
  signoUltimo = signo;
  tUltimo = ahoraMs;
  return signo > 0 ? Gesto::Arriba : Gesto::Abajo;
}

Gesto combinar(Gesto deGiro, Gesto deDesplazamiento) {
  if (deDesplazamiento != Gesto::Ninguno) return deDesplazamiento;
  if (deGiro == Gesto::Izquierda || deGiro == Gesto::Derecha) return deGiro;
  return Gesto::Ninguno;
}
