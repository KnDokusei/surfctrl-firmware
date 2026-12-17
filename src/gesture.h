#pragma once
#include <stdint.h>

// Detector de gestos puro (sin Arduino), para poder probarlo en el PC.
enum class Gesto : uint8_t { Ninguno = 0, Izquierda, Derecha, Arriba, Abajo };

const char* nombreGesto(Gesto g);

// Con volante, izq/der se hacen inclinando: el detector recibe igual el roll para que un volantazo (roll
// dominante) lo ocupe y lo bloquee, y su resultado lateral se descarta aquí. Así el cabeceo que se cuela
// en el volantazo no sale como salto o agachada.
Gesto soloVertical(Gesto g);

struct DetectorGestos {
  float umbral;          // °/s
  float rearme;          // °/s (debe ser < umbral)
  uint32_t bloqueoMs;    // tras cualquier gesto
  uint32_t opuestoMs;    // tras un gesto, ignora el sentido contrario del mismo eje...
  uint32_t quietoMs;     // ...salvo que la mano haya estado quieta al menos este tiempo

  DetectorGestos(float umbralDps, float rearmeFrac, uint32_t bloqueo, uint32_t opuesto, uint32_t quieto);

  // roll/pitch en °/s ya con signo corregido. ahoraMs = millis().
  Gesto actualizar(float roll, float pitch, uint32_t ahoraMs);

 private:
  bool armado = true;
  bool hayUltimo = false;
  uint32_t tUltimo = 0;
  bool enMovimiento = false;  // algún eje sobre el umbral de rearme
  bool pausaPrevia = false;   // el movimiento actual empezó tras >= quietoMs de reposo
  uint32_t tQuieto = 0;       // momento en que la mano volvió a estar quieta
  Gesto ultimo = Gesto::Ninguno;
};
