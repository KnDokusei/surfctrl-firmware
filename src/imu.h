#pragma once
#include <stdint.h>

// Interfaz común de la IMU. Dos implementaciones por registros, sin librerías:
//   imu.cpp        (IMU_BNO055=0): MPU-6050 (WHO_AM_I 0x68), MPU-6500 (0x70), MPU-9250 (0x71)
//                  y clones GY-521 (p. ej. 0x98, ICM-20689). Así no falla con chips de otro WHO_AM_I.
//   imu_bno055.cpp (IMU_BNO055=1): Bosch BNO055 en modo ACCGYRO, sin fusión. Solo para pruebas con el
//                  sensor disponible; el hardware final sigue siendo el GY-521.
namespace imu {

// Inicia el bus I2C y el sensor. MPU: prueba 0x68 y 0x69. BNO055: 0x28 y 0x29.
// Devuelve false si no responde.
bool iniciar(int pinSda, int pinScl);

uint8_t direccion();   // dirección I2C encontrada (0 si no se encontró)
uint8_t whoAmI();      // MPU: registro WHO_AM_I (0x75). BNO055: CHIP_ID (0x00) = 0xA0
const char* modelo();  // nombre del driver compilado
uint8_t configGiro();  // config. del giroscopio leída de vuelta (MPU: GYRO_CONFIG, BNO055: GYR_Config_0)
uint32_t erroresLectura();  // lecturas I2C fallidas desde el arranque

// Velocidad angular en °/s (ya restado el offset de calibración).
bool leerGiro(float out[3]);

// Aceleración en g, con la gravedad incluida (rango ±8 g). Ejes del sensor, sin remapear.
bool leerAcel(float out[3]);

// Promedia el giroscopio y deja ese promedio como sesgo. El control debe estar quieto: devuelve la mayor
// desviación estándar entre los ejes, en °/s (si es alta, se movió y el sesgo no sirve), o -1 si no leyó nada.
float calibrar(uint16_t muestras = 300);
// Sesgo que se resta a cada lectura, en °/s: para guardarlo y usarlo al encender sin volver a calibrar.
void sesgo(float dps[3]);
void fijarSesgo(const float dps[3]);

}  // namespace imu
