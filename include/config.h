#pragma once
#include <stdint.h>
// Parámetros ajustables. Los pines y USE_IMU vienen de platformio.ini.

#ifndef USE_IMU
#define USE_IMU 1
#endif
// 0 = MPU-6050/6500 (GY-521, hardware final). 1 = BNO055 (solo pruebas).
#ifndef IMU_BNO055
#define IMU_BNO055 0
#endif
#ifndef PIN_SDA
#define PIN_SDA 6
#endif
#ifndef PIN_SCL
#define PIN_SCL 7
#endif
#ifndef PIN_BOOT_BTN
#define PIN_BOOT_BTN 9
#endif
#ifndef DEVICE_NAME
#define DEVICE_NAME "SurfCtrl"
#endif

// --- Detección de gestos (giro rápido de muñeca) ---
// Velocidad angular mínima para disparar un gesto, en °/s.
// 300: ~mitad del pico típico de pitch (~575 °/s) medido con BNO055 el 17-11-2026. Con 200, un
// tercer vaivén de la muñeca (~250 °/s) generaba un gesto duplicado; 250-450 dio 20/20 sin errores.
constexpr float GESTO_UMBRAL_DPS   = 300.0f;
// Debe bajar de este valor (fracción del umbral) para rearmar el detector.
constexpr float GESTO_REARME_FRAC  = 0.4f;
// Tiempo mínimo entre dos gestos cualesquiera, en ms.
constexpr uint32_t GESTO_BLOQUEO_MS   = 250;
// Tiempo en que se ignora el sentido contrario del mismo eje (rebote de muñeca), en ms...
constexpr uint32_t GESTO_OPUESTO_MS   = 500;
// ...salvo que la mano haya estado quieta al menos este tiempo antes (cambio deliberado).
constexpr uint32_t GESTO_QUIETO_MS    = 100;

// --- ARRIBA/ABAJO por desplazamiento de la mano (opcional) ---
// 0 = girar la muñeca (pitch, giroscopio). 1 = subir/bajar la mano entera (acelerómetro);
// IZQ/DER siguen siendo giros. Ver docs/superpowers/specs/2026-11-17-arriba-abajo-desplazamiento-design.md
#ifndef ARRIBA_ABAJO_DESPLAZAMIENTO
#define ARRIBA_ABAJO_DESPLAZAMIENTO 0
#endif
// Captura BNO055 del 17-11-2026: subir/bajar 1,5-3,9 g; giros laterales <= 1,2 g.
constexpr float DESPL_UMBRAL_G         = 1.5f;
constexpr float DESPL_TAU_GRAVEDAD_S   = 0.5f;   // pasa bajos que estima la gravedad
constexpr uint32_t DESPL_BLOQUEO_MS    = 400;
constexpr uint32_t DESPL_OPUESTO_MS    = 600;    // la frenada y una vuelta inmediata no cuentan
constexpr uint32_t DESPL_FRENADA_MS    = 350;    // ni la frenada de esa vuelta (mismo signo que el gesto)

// --- Calibración del giroscopio (comando c) ---
// c guarda el sesgo en NVS y al encender se usa ese, sin calibrar: al prender el control la mano está en el switch
// y el filtro del volante quedaba corrido en sesgo × τ (24-11: ~-35 °/s -> ~-10°). Se rechaza si la desviación
// estándar de algún eje pasa de esto (se movió); en reposo el MPU-6050 da ~0,1 °/s.
constexpr float GIRO_CALIB_RUIDO_MAX_DPS = 1.0f;

// --- Ejes: qué eje del sensor es cada movimiento y su signo (ajustar tras montar) ---
// 0 = X, 1 = Y, 2 = Z del giroscopio.
constexpr int   EJE_ROLL   = 0;    // izquierda / derecha
constexpr int   EJE_PITCH  = 1;    // arriba / abajo
constexpr float SIGNO_ROLL  = 1.0f;
constexpr float SIGNO_PITCH = 1.0f;
// Eje del acelerómetro que apunta hacia arriba con el control horizontal (lo usa el volante).
constexpr int   EJE_VERTICAL = 2;

// --- Volante: izquierda/derecha inclinando el control ---
// 1 = el eje X lleva la inclinación lateral (roll) y los giros laterales ya no generan los botones 1/2;
// ARRIBA/ABAJO siguen siendo gestos. 0 = X es la velocidad de giro y IZQ/DER son gestos (versión anterior).
#ifndef VOLANTE
#define VOLANTE 1
#endif
constexpr float VOLANTE_MAX_GRADOS = 45.0f;         // inclinación que lleva el eje X al tope (±32767)
constexpr float VOLANTE_ZONA_MUERTA_GRADOS = 3.0f;  // alrededor de 0: el pulso de la mano no mueve nada
// Filtro complementario: el giroscopio manda en lo rápido y la gravedad corrige en ~3 τ.
constexpr float VOLANTE_TAU_S = 0.3f;
// Si |aceleración| se aleja de 1 g más que esto, solo manda el giroscopio: al frenar una subida/bajada
// la aceleración medida no apunta hacia abajo (captura del 17-11: sin esto el volante llegaba a -63°).
constexpr float VOLANTE_TOLERANCIA_G = 0.15f;  // relativa a la |a| de reposo medida con z
// Cero (comando z): promedia la gravedad este tiempo con el control quieto en su posición neutra y lo guarda en
// NVS. Se rechaza si el ángulo varía más que VARIACION (se movió) o si el cero pasa de MAX (no estaba neutro).
constexpr uint32_t VOLANTE_CERO_MS = 1000;
constexpr float VOLANTE_CERO_VARIACION_GRADOS = 3.0f;
constexpr float VOLANTE_CERO_MAX_GRADOS = 15.0f;
// Cero al encender (comando Z): se mide en el próximo encendido sin PC por USB, porque el cable puede inclinar la
// caja. Espera ESPERA para soltar el control y reintenta mientras se mueva hasta PLAZO; si no, queda el cero anterior.
constexpr uint32_t VOLANTE_CERO_ESPERA_MS = 5000;
constexpr uint32_t VOLANTE_CERO_PLAZO_MS = 20000;

// --- Salida BLE ---
// Duración del pulso de botón enviado por cada gesto, en ms.
constexpr uint32_t PULSO_BOTON_MS = 80;
// Envío de los ejes X/Y cada N ms. 0 = desactivado.
constexpr uint32_t EJES_PERIODO_MS = 20;
// Eje Y (y X con VOLANTE=0): velocidad angular que corresponde al máximo del eje (32767), en °/s.
constexpr float EJES_ESCALA_DPS = 500.0f;

// --- Conexión BLE (un PC a la vez, ver src/vigilante.h) ---
// Cada cuánto revisa el vigilante el estado de la conexión, en ms.
constexpr uint32_t BLE_VIGILANTE_PERIODO_MS = 20;
// Sin PC conectado y sin anunciar por este tiempo: vuelve a anunciar (respaldo de NimBLE), en ms.
constexpr uint32_t BLE_REANUDAR_ANUNCIO_MS = 1000;
// Conectado sin emparejar por este tiempo: corta, para que no ocupe el único cupo (p. ej. un celular).
// 30 s da margen al diálogo de confirmación de algunos escritorios Linux.
constexpr uint32_t BLE_SIN_CIFRAR_MS = 30000;

// --- Mantención por BLE (tools/ble/surfctrl.py, ver src/mantencion.h) ---
// Tras encender, por este tiempo se aceptan por BLE los comandos que cambian algo y la OTA; después, solo i y h.
// Así cambiar el control exige tenerlo a mano (cualquier PC puede emparejarse con un control libre).
constexpr uint32_t BLE_MANTENCION_MS = 120000;
// OTA sin datos por este tiempo: se cancela (el PC se colgó o se fue) y sigue el firmware actual.
constexpr uint32_t OTA_SIN_DATOS_MS = 10000;

// --- Lazo principal ---
constexpr uint32_t PERIODO_LECTURA_MS = 5;   // ~200 Hz
