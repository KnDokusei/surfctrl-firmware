#pragma once
#include <stdint.h>

// Vigilante de la conexión BLE (puro, sin Arduino), para poder probarlo en el PC.
// Mantiene un solo PC conectado y recupera el anuncio si se detuvo.

struct EstadoBle {
  uint8_t conexiones;  // enlaces abiertos
  bool anunciando;
  bool cifrado;        // el enlace que se conserva está cifrado (emparejado)
};

enum class AccionBle : uint8_t { Nada = 0, CortarSobrantes, DetenerAnuncio, CortarSinCifrar, ReanudarAnuncio };

const char* nombreAccion(AccionBle a);

struct VigilanteBle {
  uint32_t reanudarMs;   // sin conexión y sin anunciar por este tiempo -> reanudar
  uint32_t sinCifrarMs;  // conectado sin cifrar por este tiempo -> cortar

  VigilanteBle(uint32_t reanudar, uint32_t sinCifrar);

  // Llamar en cada vuelta del loop. ahoraMs = millis(). Devuelve una acción por llamada.
  AccionBle actualizar(const EstadoBle& e, uint32_t ahoraMs);

 private:
  bool sinAnuncio = false;  // condición de reanudar en curso
  uint32_t tSinAnuncio = 0;
  bool sinCifrar = false;   // condición de cortar sin cifrar en curso
  uint32_t tSinCifrar = 0;
};
