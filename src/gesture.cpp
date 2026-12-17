#include "gesture.h"
#include <math.h>

const char* nombreGesto(Gesto g) {
  switch (g) {
    case Gesto::Izquierda: return "IZQUIERDA";
    case Gesto::Derecha:   return "DERECHA";
    case Gesto::Arriba:    return "ARRIBA";
    case Gesto::Abajo:     return "ABAJO";
    default:               return "NINGUNO";
  }
}

Gesto soloVertical(Gesto g) {
  return (g == Gesto::Izquierda || g == Gesto::Derecha) ? Gesto::Ninguno : g;
}

static Gesto opuesto(Gesto g) {
  switch (g) {
    case Gesto::Izquierda: return Gesto::Derecha;
    case Gesto::Derecha:   return Gesto::Izquierda;
    case Gesto::Arriba:    return Gesto::Abajo;
    case Gesto::Abajo:     return Gesto::Arriba;
    default:               return Gesto::Ninguno;
  }
}

DetectorGestos::DetectorGestos(float umbralDps, float rearmeFrac, uint32_t bloqueo, uint32_t opuestoMs_,
                               uint32_t quieto)
    : umbral(umbralDps), rearme(umbralDps * rearmeFrac), bloqueoMs(bloqueo), opuestoMs(opuestoMs_),
      quietoMs(quieto) {}

Gesto DetectorGestos::actualizar(float roll, float pitch, uint32_t ahoraMs) {
  const float ar = fabsf(roll), ap = fabsf(pitch);
  const float mayor = ar > ap ? ar : ap;

  // Rearme: ambos ejes deben volver cerca de cero antes de aceptar otro gesto.
  if (mayor < rearme) {
    if (enMovimiento) { enMovimiento = false; tQuieto = ahoraMs; }
    armado = true;
    return Gesto::Ninguno;
  }
  // La pausa se mide al empezar el movimiento: si el gesto se acepta más tarde (fin del
  // bloqueo), la mano ya no está quieta y medirla entonces confunde un rebote con una pausa.
  if (!enMovimiento) {
    enMovimiento = true;
    pausaPrevia = (ahoraMs - tQuieto) >= quietoMs;
  }
  if (!armado) return Gesto::Ninguno;

  const uint32_t dt = ahoraMs - tUltimo;  // seguro ante desborde de millis()
  if (hayUltimo && dt < bloqueoMs) return Gesto::Ninguno;
  if (mayor < umbral) return Gesto::Ninguno;

  Gesto g;
  if (ar >= ap) g = roll > 0 ? Gesto::Derecha : Gesto::Izquierda;
  else          g = pitch > 0 ? Gesto::Arriba : Gesto::Abajo;

  // Rebote: la vuelta de la muñeca llega justo después del gesto, sin pausa.
  // Un cambio de sentido deliberado tiene la mano quieta un momento antes.
  if (hayUltimo && g == opuesto(ultimo) && dt < opuestoMs && !pausaPrevia) {
    armado = false;
    return Gesto::Ninguno;
  }

  ultimo = g;
  tUltimo = ahoraMs;
  hayUltimo = true;
  armado = false;
  return g;
}
