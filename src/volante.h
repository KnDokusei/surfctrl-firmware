#pragma once
#include <stdint.h>

// Volante (puro, sin Arduino), para poder probarlo en el PC: ángulo de inclinación lateral a partir de
// la gravedad (acelerómetro) y el giroscopio, unidos con un filtro complementario, y su paso al eje.

// valor/maximo -> -32767..32767, saturado.
int16_t escalarEje(float valor, float maximo);

struct Volante {
  int ejeGiro;       // eje del sensor alrededor del cual se inclina (0 = X, 1 = Y, 2 = Z)
  int ejeVertical;   // eje del sensor que apunta hacia arriba con el control horizontal
  float signo;       // +-1, el mismo que el del giroscopio de ese eje
  float tauS;        // constante del filtro: más corta sigue antes a la gravedad, más larga filtra más
  float maxGrados;   // inclinación que lleva el eje al tope
  float zonaMuerta;  // grados alrededor de 0 que dan 0
  float toleranciaG; // si |a| se aleja de 1 g más que esto, la gravedad no se usa (frenadas, caída libre)

  Volante(int ejeGiro, int ejeVertical, float signo, float tauS, float maxGrados, float zonaMuertaGrados,
          float toleranciaG);

  // a = aceleración en g (ejes del sensor). velDps = velocidad de giro alrededor de ejeGiro, ya con signo.
  // ahoraMs = millis(). Devuelve el ángulo filtrado en grados.
  float actualizar(const float a[3], float velDps, uint32_t ahoraMs);

  // Inclinación del eje lateral según la gravedad, sin restar el cero (±90°, no depende del cabeceo).
  float gravedad(const float a[3]) const;

  // Cero (inclinación del sensor dentro de la caja) y |a| que mide este sensor en reposo, tomados con el
  // control quieto en su posición neutra (comando z). La siguiente muestra ya parte de la gravedad.
  void calibrar(float ceroGrados, float normaRefG);
  float cero() const { return ceroG; }
  float normaRef() const { return refG; }

  float angulo() const { return ang; }
  int16_t eje() const;  // ángulo -> -32767..32767, con zona muerta y saturación

 private:
  bool iniciado = false;
  float ang = 0;
  uint32_t tPrevio = 0;
  float ceroG = 0;
  float refG = 1.0f;
};

// Medición del cero: se agregan muestras de gravedad() y |a| con el control quieto, y se evalúa al final.
enum class ResultadoCero : uint8_t { Ok, SinMuestras, SeMovio, MuyInclinado, NormaRara };

struct MedidaCero {
  void agregar(float anguloGravedad, float normaG);
  // SeMovio si el ángulo varió más de variacionMax; MuyInclinado si el cero pasa de ±ceroMax (el control no
  // estaba en su posición neutra); NormaRara si |a| no parece la gravedad (sacudida o sensor dañado).
  ResultadoCero evaluar(float variacionMax, float ceroMax) const;
  float cero() const;   // promedio del ángulo
  float norma() const;  // promedio de |a|
  int muestras() const { return n; }

 private:
  int n = 0;
  float sumaAng = 0, sumaNorma = 0, minAng = 0, maxAng = 0;
};
