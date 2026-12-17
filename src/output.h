#pragma once
#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "gesture.h"
#include "vigilante.h"

// Salida como gamepad BLE genérico (HID). Mapeo:
//   Botón 1 = IZQUIERDA, Botón 2 = DERECHA, Botón 3 = ARRIBA, Botón 4 = ABAJO
//   Hat/D-pad = misma dirección mientras dura el pulso
//   Eje X = inclinación lateral (volante; con VOLANTE=0, velocidad de giro "roll"),
//   Eje Y = velocidad de giro "pitch" (-32767..32767, 0 = horizontal / quieto)
namespace salida {

// serie: número de serie del servicio Device Information. La librería guarda el puntero: debe vivir siempre.
void iniciar(const char* nombre, const char* serie);
bool conectado();

// Un solo PC a la vez: deja de anunciar al conectar, corta enlaces sobrantes o sin emparejar y
// reanuda el anuncio si se detuvo. Llamar en cada vuelta del loop; devuelve la acción tomada.
AccionBle vigilar(uint32_t ahoraMs);

// PCs emparejados guardados en el control, o -1 si el BLE aún no inicia.
int pcsEmparejados();
// Dirección del PC conectado ("AA:BB:..."). false si no hay ninguno.
bool direccionPc(char* dst, size_t tam);
// Borra todos los emparejamientos guardados en el control (los PCs conservan el suyo). false si falló.
bool olvidarPcs();

// Envía un pulso (presionar y soltar tras PULSO_BOTON_MS) del botón del gesto.
void gesto(Gesto g, uint32_t ahoraMs);

// Actualiza los ejes analógicos, ya escalados a -32767..32767. Se envían solo cada EJES_PERIODO_MS.
void ejes(int16_t x, int16_t y, uint32_t ahoraMs);

// Debe llamarse en cada vuelta del loop: suelta botones y envía reportes pendientes.
void tick(uint32_t ahoraMs);

// --- Mantención por BLE (tools/ble/surfctrl.py, src/mantencion.h) ---
// Servicios aparte del HID, fuera del anuncio: sin un PC que los use no gastan radio.
// Comandos de la serie por el Nordic UART Service. Entrega un carácter recibido; false si no hay.
bool leerComando(char& c);
// Ventana tras encender en que se aceptan los comandos que cambian algo y la OTA (BLE_MANTENCION_MS).
bool mantencionAbierta();
// Copia al registro BLE (NUS TX) lo que imprime `consola`, solo si un PC está suscrito.
void registrar(const uint8_t* datos, size_t n);
// Llamar en cada vuelta del loop: cancela una OTA colgada y cuenta sus avances en `log`.
// true = el firmware nuevo quedó verificado y hay que reiniciar.
bool atenderOta(uint32_t ahoraMs, Print& log);

}  // namespace salida

// Imprime en la serie y en el registro BLE (lo que lee tools/ble/surfctrl.py).
class Consola : public Print {
 public:
  size_t write(uint8_t c) override;
  size_t write(const uint8_t* b, size_t n) override;
};
extern Consola consola;
