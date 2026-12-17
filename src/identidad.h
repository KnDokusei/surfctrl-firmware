#pragma once
#include <stddef.h>
#include <stdint.h>

// Nombre y número de serie BLE de cada control (puro, sin Arduino), para poder probarlo en el PC.

// Largo máximo del nombre para que entre en el anuncio de 31 B junto a flags (3), apariencia (4)
// y UUID HID de 16 bit (4), más la cabecera del propio campo (2). La librería agrega el UUID después
// del nombre: con 19-22 caracteres el UUID HID queda fuera (no hay scan response); desde 23, el nombre.
constexpr size_t NOMBRE_BLE_MAX = 18;

// prefijo + número (1-9), p. ej. "SurfCtrl1". Con otro número (0 = sin asignar, o NVS inválida):
// prefijo + 2 últimos bytes de la MAC en hex, p. ej. "SurfCtrl7FA6".
// Devuelve false y deja dst vacío si el nombre supera NOMBRE_BLE_MAX o no cabe en tam.
bool nombreBle(char* dst, size_t tam, const char* prefijo, uint8_t numero, const uint8_t mac[6]);

// "447B30887FA6". tam >= 13.
void serieDesdeMac(char* dst, size_t tam, const uint8_t mac[6]);

// "44:7B:30:88:7F:A6". tam >= 18.
void macTexto(char* dst, size_t tam, const uint8_t mac[6]);
