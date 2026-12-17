#pragma once
#include <stdint.h>
#include "gesture.h"

// Detector de desplazamiento vertical de la mano (sin Arduino), para ARRIBA/ABAJO por acelerómetro.
// La gravedad se estima con un pasa bajos; la aceleración vertical lineal es a·û − |ĝ|, así funciona
// en cualquier orientación del control. Un movimiento = lóbulo de aceleración + frenada contraria:
// la frenada (y una vuelta inmediata) se descartan como el rebote del detector de giros.
struct DetectorDesplazamiento {
  float umbral;        // g de aceleración vertical lineal
  float tau;           // s, constante del pasa bajos de la gravedad
  uint32_t bloqueoMs;  // tras cualquier gesto
  uint32_t opuestoMs;  // tras un gesto, ignora el sentido contrario (frenada / vuelta)
  uint32_t frenadaMs;  // un lóbulo que llega tan poco después de uno contrario es su frenada

  DetectorDesplazamiento(float umbralG, float tauGravedadS, uint32_t bloqueo, uint32_t opuesto, uint32_t frenada);

  // a: aceleración en g con la gravedad incluida, ejes del sensor. ahoraMs = millis().
  Gesto actualizar(const float a[3], uint32_t ahoraMs);

  float vertical() const { return ultimaVertical; }  // última aceleración vertical lineal (g)

 private:
  float gravedad[3] = {0, 0, 0};
  bool iniciado = false;
  bool hayUltimo = false;
  int8_t signoUltimo = 0;
  uint32_t tPrevio = 0;
  uint32_t tUltimo = 0;
  bool hayPositivo = false, hayNegativo = false;
  uint32_t tPositivo = 0, tNegativo = 0;  // última vez sobre +rearme / bajo −rearme
  float ultimaVertical = 0;
};

// Modo desplazamiento: IZQ/DER vienen del giro de muñeca y ARRIBA/ABAJO solo del desplazamiento.
// Los ARRIBA/ABAJO del giro se descartan (al subir/bajar la mano, la muñeca también gira en pitch).
Gesto combinar(Gesto deGiro, Gesto deDesplazamiento);
