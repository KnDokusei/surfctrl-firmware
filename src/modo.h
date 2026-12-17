#pragma once
#include <stdint.h>
#include "gesture.h"

// Qué hace el movimiento adelante/atrás (puro, sin Arduino; probado en el PC). Se cambia con m0/m1 y queda en NVS.
//  - Gestos: giro rápido = botones 3/4 (saltar/agacharse) y Y = velocidad de cabeceo (lo de siempre).
//  - Inclinacion: Y = ángulo de cabeceo con la misma escala que el volante, sin botones 3/4 desde la IMU (un
//    movimiento brusco no debe saltar).
enum class Modo : uint8_t { Gestos = 0, Inclinacion = 1 };

// '0' o '1' (después de m): asigna y devuelve true. Cualquier otro carácter no cambia nada.
bool modoDesdeDigito(char c, Modo& m);
// Valor guardado en NVS; uno inválido (NVS vieja o dañada) vuelve al modo por defecto.
Modo modoDesdeNvs(uint8_t v);
const char* nombreModo(Modo m);

Gesto gestoSegunModo(Modo m, Gesto g);
// inclinacion = eje del cabeceo filtrado; velocidad = velocidad de cabeceo ya escalada al eje.
int16_t elegirEjeY(Modo m, int16_t inclinacion, int16_t velocidad);
