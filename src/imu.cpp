#include "config.h"
#if !IMU_BNO055
#include "imu.h"
#include <Arduino.h>
#include <Wire.h>

namespace imu {

// Registros comunes a MPU-6050 / MPU-6500 / ICM-20689
static constexpr uint8_t REG_CONFIG       = 0x1A;
static constexpr uint8_t REG_GYRO_CONFIG  = 0x1B;
static constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
static constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
static constexpr uint8_t REG_GYRO_XOUT_H  = 0x43;
static constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;
static constexpr uint8_t REG_WHO_AM_I     = 0x75;

// FS_SEL=3: ±2000 °/s -> 16.4 LSB por °/s (RM-MPU-6000A rev 4.0 §4.4 y §4.20; mismo campo
// GYRO_FS_SEL[4:3] en MPU-6500/9250). Con ±1000 los giros laterales medidos (~1770 °/s) saturaban.
static constexpr uint8_t GYRO_CFG = 0x18;  // FS_SEL=3, Fchoice_b=00 (DLPF activo)
static constexpr float LSB_POR_DPS = 16.4f;
// AFS_SEL=2: ±8 g -> 4096 LSB/g (RM-MPU-6000A rev 4.0 §4.5 y §4.18). Un tirón de mano supera 2 g.
static constexpr uint8_t ACCEL_CFG = 0x10;
static constexpr float LSB_POR_G = 4096.0f;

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

static bool leerCrudo(int16_t g[3]) {
  uint8_t b[6];
  if (!leer(sDir, REG_GYRO_XOUT_H, b, 6)) {
    sErrores++;
    return false;
  }
  for (int i = 0; i < 3; i++) g[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
  return true;
}

bool iniciar(int pinSda, int pinScl) {
  Wire.begin(pinSda, pinScl);
  Wire.setClock(400000);

  const uint8_t candidatas[2] = {0x68, 0x69};
  sDir = 0;
  for (uint8_t d : candidatas) {
    uint8_t id;
    if (leer(d, REG_WHO_AM_I, &id, 1) && id != 0x00 && id != 0xFF) {
      sDir = d;
      sWho = id;
      break;
    }
  }
  if (sDir == 0) return false;

  escribir(REG_PWR_MGMT_1, 0x80);  // reset
  delay(100);
  escribir(REG_PWR_MGMT_1, 0x01);  // despertar, reloj del PLL del gyro
  delay(50);
  escribir(REG_CONFIG, 0x03);       // filtro pasa bajos ~41-44 Hz
  escribir(REG_GYRO_CONFIG, GYRO_CFG);
  escribir(REG_ACCEL_CONFIG, ACCEL_CFG);
  delay(20);
  leer(sDir, REG_GYRO_CONFIG, &sCfg, 1);
  return true;
}

uint8_t direccion() { return sDir; }
uint8_t whoAmI() { return sWho; }
uint8_t configGiro() { return sCfg; }
const char* modelo() { return "MPU-6050/6500"; }
uint32_t erroresLectura() { return sErrores; }

bool leerGiro(float out[3]) {
  int16_t g[3];
  if (!leerCrudo(g)) return false;
  for (int i = 0; i < 3; i++) out[i] = (g[i] - sBias[i]) / LSB_POR_DPS;
  return true;
}

bool leerAcel(float out[3]) {
  uint8_t b[6];
  if (!leer(sDir, REG_ACCEL_XOUT_H, b, 6)) {
    sErrores++;
    return false;
  }
  for (int i = 0; i < 3; i++) out[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]) / LSB_POR_G;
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
#endif  // !IMU_BNO055
