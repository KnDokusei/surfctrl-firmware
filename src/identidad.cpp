#include "identidad.h"
#include <stdio.h>

bool nombreBle(char* dst, size_t tam, const char* prefijo, uint8_t numero, const uint8_t mac[6]) {
  int n = (numero >= 1 && numero <= 9) ? snprintf(dst, tam, "%s%u", prefijo, (unsigned)numero)
                                       : snprintf(dst, tam, "%s%02X%02X", prefijo, mac[4], mac[5]);
  if (n < 0 || (size_t)n >= tam || (size_t)n > NOMBRE_BLE_MAX) {
    if (tam) dst[0] = '\0';
    return false;
  }
  return true;
}

void serieDesdeMac(char* dst, size_t tam, const uint8_t mac[6]) {
  snprintf(dst, tam, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void macTexto(char* dst, size_t tam, const uint8_t mac[6]) {
  snprintf(dst, tam, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
