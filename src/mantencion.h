#pragma once
#include <stddef.h>
#include <stdint.h>

// Mantención por BLE (tools/ble/surfctrl.py): comandos de la serie y actualización del firmware (OTA).
// Puro, sin Arduino, para probarlo en el PC: decide qué se acepta. El BLE y la escritura en flash (clase
// Update del core) están en output.cpp.

// Comandos que se aceptan por BLE en cualquier momento (solo leen). Los demás, solo dentro de la ventana de
// mantención (los primeros BLE_MANTENCION_MS tras encender): así cambiar algo exige tener el control a mano.
bool comandoSoloLectura(char c);

// Paquetes de la característica de control de la OTA (escritura con respuesta):
//   0x01 + tamaño (uint32 LE) + MD5 de la imagen (16 bytes) = iniciar
//   0x02 = terminar: verifica la imagen y la deja para el próximo arranque
//   0x03 = cancelar
// Los datos van en orden por la característica de datos (escritura sin respuesta). El estado se lee como fase,
// error y bytes recibidos (uint32 LE). Leerlo cada pocos KB sirve de control de flujo: el control responde
// después de procesar todo lo escrito antes.
enum class OrdenOta : uint8_t { Iniciar = 1, Terminar = 2, Cancelar = 3 };
constexpr size_t OTA_LARGO_INICIO = 1 + 4 + 16;
constexpr size_t OTA_LARGO_ESTADO = 1 + 1 + 4;

enum class FaseOta : uint8_t { Inactiva = 0, Recibiendo = 1, Terminada = 2, Fallida = 3 };
enum class ErrorOta : uint8_t {
  Ninguno = 0,
  Cerrada,     // fuera de la ventana de mantención
  Paquete,     // paquete de control mal formado
  Tamano,      // 0 o más grande que la partición
  SinIniciar,  // datos o terminar sin una OTA en curso
  Exceso,      // más datos que el tamaño anunciado
  Incompleta,  // terminar antes de recibir todo
  Flash,       // falló la escritura o la verificación (MD5, imagen)
  Cortada,     // se cortó la conexión o pasó mucho tiempo sin datos
};
const char* nombreErrorOta(ErrorOta e);

struct PedidoOta {
  OrdenOta orden;
  uint32_t tamano;  // solo Iniciar
  uint8_t md5[16];  // solo Iniciar
};

class SesionOta {
 public:
  // Interpreta un paquete de control. Ninguno = ejecutar `p` y luego llamar empezar/terminar/cancelar.
  ErrorOta interpretar(const uint8_t* d, size_t n, bool ventanaAbierta, uint32_t maxTamano, PedidoOta& p) const;
  void empezar(uint32_t tamano, uint32_t ahoraMs);
  // Antes de escribir n bytes en la flash. Ninguno = escribirlos.
  ErrorOta datos(size_t n, uint32_t ahoraMs);
  void terminar();  // la flash ya verificó la imagen
  void cancelar();
  // Guarda el primer error hasta el próximo inicio. No pisa una OTA terminada: su firmware ya quedó listo.
  void fallar(ErrorOta e);
  bool vencida(uint32_t ahoraMs, uint32_t plazoMs) const;  // recibiendo y sin datos por plazoMs
  void estado(uint8_t out[OTA_LARGO_ESTADO]) const;

  FaseOta fase() const { return f; }
  ErrorOta error() const { return err; }
  uint32_t recibidos() const { return rec; }
  uint32_t tamano() const { return tam; }

 private:
  FaseOta f = FaseOta::Inactiva;
  ErrorOta err = ErrorOta::Ninguno;
  uint32_t tam = 0;
  uint32_t rec = 0;
  uint32_t tDato = 0;
};

// MD5 en hexadecimal (32 caracteres + '\0'), como lo pide Update::setMD5.
void md5Hex(const uint8_t md5[16], char out[33]);
