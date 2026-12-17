// Driver por registros para el Bosch BNO055 en modo ACCGYRO (acelerómetro + giroscopio, sin fusión).
// Referencia: datasheet BST-BNO055-DS000 rev 1.8 (oct 2021). Se compila con IMU_BNO055=1.
#include "config.h"
#if IMU_BNO055
#include "imu.h"
#include <Arduino.h>
#include <Wire.h>

namespace imu {

// Página 0 (§4.2.1)
static constexpr uint8_t REG_CHIP_ID      = 0x00;  // fijo 0xA0
static constexpr uint8_t REG_PAGE_ID      = 0x07;
static constexpr uint8_t REG_ACC_DATA_X_L = 0x08;  // X,Y,Z: LSB primero
static constexpr uint8_t REG_GYR_DATA_X_L = 0x14;  // X,Y,Z: LSB primero
static constexpr uint8_t REG_UNIT_SEL     = 0x3B;
static constexpr uint8_t REG_OPR_MODE     = 0x3D;
static constexpr uint8_t REG_PWR_MODE     = 0x3E;
static constexpr uint8_t REG_SYS_TRIGGER  = 0x3F;
// Página 1 (§4.4)
static constexpr uint8_t REG_ACC_CONFIG   = 0x08;
static constexpr uint8_t REG_GYR_CONFIG_0 = 0x0A;
static constexpr uint8_t REG_GYR_CONFIG_1 = 0x0B;

static constexpr uint8_t CHIP_ID_BNO055   = 0xA0;
static constexpr uint8_t MODO_CONFIG      = 0x00;
static constexpr uint8_t MODO_ACCGYRO     = 0x05;  // sin fusión: la gravedad queda incluida
static constexpr uint8_t SYS_RST          = 0x20;  // SYS_TRIGGER bit 5
// ACC_Config (Tabla 3-8): range <1:0> = 10 (±8 g), bandwidth <4:2> = 100 (125 Hz), modo normal.
// Reset = 0x0D (±4 g, 62,5 Hz). Un tirón de mano supera 4 g.
static constexpr uint8_t ACC_CFG          = 0x12;
// GYR_Config_0: bandwidth <5:3> = 011 (47 Hz, parecido al DLPF ~42 Hz del MPU-6050),
// range <2:0> = 000 (±2000 °/s; los giros laterales medidos llegan a ~1770 °/s).
// Se escribe en CONFIGMODE y se mantiene al pasar a un modo sin fusión. Medido el 17-11-2026:
// escrito estando ya en GYROONLY se ignora (se lee 0x38, el valor de reset).
static constexpr uint8_t GYR_CFG0         = 0x18;

// Salida en dps: 1 °/s = 16 LSB (Tabla 3-22), independiente del rango.
static constexpr float LSB_POR_DPS = 16.0f;
// Aceleración en m/s² (UNIT_SEL bit 0 = 0): 1 m/s² = 100 LSB.
static constexpr float LSB_POR_G = 100.0f * 9.80665f;

static uint8_t sDir = 0;
static uint8_t sWho = 0;
static uint8_t sCfg = 0;
static float sBias[3] = {0, 0, 0};
static uint32_t sErrores = 0;

static bool escribir(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(sDir);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool leer(uint8_t dir, uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(dir, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// Tras POR o RST_SYS el chip tarda hasta 650 ms en responder (Tabla 0-2, TPOR).
static bool esperarChipId(uint8_t dir, uint32_t timeoutMs) {
  const uint32_t t0 = millis();
  do {
    uint8_t id;
    if (leer(dir, REG_CHIP_ID, &id, 1) && id == CHIP_ID_BNO055) return true;
    delay(10);
  } while (millis() - t0 < timeoutMs);
  return false;
}

static bool leerCrudo(int16_t g[3]) {
  uint8_t b[6];
  if (!leer(sDir, REG_GYR_DATA_X_L, b, 6)) {
    sErrores++;
    return false;
  }
  for (int i = 0; i < 3; i++) g[i] = (int16_t)((b[2 * i + 1] << 8) | b[2 * i]);
  return true;
}

bool iniciar(int pinSda, int pinScl) {
  Wire.begin(pinSda, pinScl);
  // El BNO055 hace clock stretching (§4.6); 100 kHz deja margen y una lectura de 6 bytes
  // sigue tardando < 1 ms.
  Wire.setClock(100000);

  const uint8_t candidatas[2] = {0x28, 0x29};  // COM3/ADR bajo = 0x28 (Adafruit por defecto)
  sDir = 0;
  for (uint8_t d : candidatas) {
    if (esperarChipId(d, 800)) {
      sDir = d;
      sWho = CHIP_ID_BNO055;
      break;
    }
  }
  if (sDir == 0) return false;

  escribir(REG_PAGE_ID, 0);
  escribir(REG_OPR_MODE, MODO_CONFIG);
  delay(25);                          // cualquier modo -> CONFIG: 19 ms (Tabla 3-6)
  escribir(REG_SYS_TRIGGER, SYS_RST);
  delay(650);                         // TPOR; antes el chip no responde (NACK) y el core lo loguea
  if (!esperarChipId(sDir, 500)) return false;

  escribir(REG_PWR_MODE, 0x00);       // normal
  escribir(REG_PAGE_ID, 0);
  escribir(REG_UNIT_SEL, 0x00);       // °/s, °C, grados, m/s², orientación Windows
  delay(10);

  escribir(REG_PAGE_ID, 1);
  escribir(REG_ACC_CONFIG, ACC_CFG);
  escribir(REG_GYR_CONFIG_0, GYR_CFG0);
  escribir(REG_GYR_CONFIG_1, 0x00);   // giroscopio en modo normal
  escribir(REG_PAGE_ID, 0);

  escribir(REG_OPR_MODE, MODO_ACCGYRO);
  delay(20);                          // CONFIG -> otro modo: 7 ms

  // Verificación ya en ACCGYRO: debe leerse GYR_CFG0 (0x38 = valor de reset, no se aplicó).
  escribir(REG_PAGE_ID, 1);
  leer(sDir, REG_GYR_CONFIG_0, &sCfg, 1);
  escribir(REG_PAGE_ID, 0);
  return true;
}

uint8_t direccion() { return sDir; }
uint8_t whoAmI() { return sWho; }
uint8_t configGiro() { return sCfg; }
const char* modelo() { return "BNO055"; }
uint32_t erroresLectura() { return sErrores; }

bool leerGiro(float out[3]) {
  int16_t g[3];
  if (!leerCrudo(g)) return false;
  for (int i = 0; i < 3; i++) out[i] = (g[i] - sBias[i]) / LSB_POR_DPS;
  return true;
}

bool leerAcel(float out[3]) {
  uint8_t b[6];
  if (!leer(sDir, REG_ACC_DATA_X_L, b, 6)) {
    sErrores++;
    return false;
  }
  for (int i = 0; i < 3; i++) out[i] = (int16_t)((b[2 * i + 1] << 8) | b[2 * i]) / LSB_POR_G;
  return true;
}

float calibrar(uint16_t muestras) {
  long suma[3] = {0, 0, 0};
  int64_t cuad[3] = {0, 0, 0};
  uint16_t ok = 0;
  for (uint16_t i = 0; i < muestras; i++) {
    int16_t g[3];
    if (leerCrudo(g)) {
      for (int k = 0; k < 3; k++) {
        suma[k] += g[k];
        cuad[k] += (int32_t)g[k] * g[k];
      }
      ok++;
    }
    delay(3);
  }
  if (ok == 0) return -1.0f;
  float ruido = 0;
  for (int k = 0; k < 3; k++) {
    sBias[k] = (float)suma[k] / ok;
    const float var = (float)cuad[k] / ok - sBias[k] * sBias[k];
    ruido = fmaxf(ruido, sqrtf(fmaxf(var, 0.0f)) / LSB_POR_DPS);
  }
  return ruido;
}

void sesgo(float dps[3]) {
  for (int k = 0; k < 3; k++) dps[k] = sBias[k] / LSB_POR_DPS;
}

void fijarSesgo(const float dps[3]) {
  for (int k = 0; k < 3; k++) sBias[k] = dps[k] * LSB_POR_DPS;
}

}  // namespace imu
#endif  // IMU_BNO055
