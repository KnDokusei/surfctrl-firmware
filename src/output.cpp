#include "output.h"
#include <Arduino.h>
#include <BleGamepad.h>
#include <NimBLEDevice.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>
#include <algorithm>
#include "config.h"
#include "mantencion.h"

namespace salida {

static uint8_t sBotonActivo = 0;   // 0 = ninguno
static uint32_t sTPulso = 0;
static uint32_t sTEjes = 0;
static bool sPendiente = false;

constexpr uint16_t SIN_ENLACE = 0xFFFF;  // = BLE_HS_CONN_HANDLE_NONE
static VigilanteBle sVigilante(BLE_REANUDAR_ANUNCIO_MS, BLE_SIN_CIFRAR_MS);
static uint16_t sConservado = SIN_ENLACE;  // enlace del PC que se atiende
static bool sListo = false;                // la librería ya configuró y lanzó el anuncio
static uint32_t sTVigilar = 0;

// --- Mantención por BLE ---
// Nordic UART Service: además de tools/ble/surfctrl.py lo entienden las terminales BLE genéricas.
static const char* const UUID_NUS = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* const UUID_NUS_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";  // PC -> control: comandos
static const char* const UUID_NUS_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";  // control -> PC: registro
static const char* const UUID_OTA = "83060001-4c42-47a4-8a13-ef7b688c1755";
static const char* const UUID_OTA_CONTROL = "83060002-4c42-47a4-8a13-ef7b688c1755";
static const char* const UUID_OTA_DATOS = "83060003-4c42-47a4-8a13-ef7b688c1755";
static const char* const UUID_OTA_ESTADO = "83060004-4c42-47a4-8a13-ef7b688c1755";

static StreamBufferHandle_t sComandos = nullptr;  // de la tarea de NimBLE al loop
static NimBLECharacteristic* sRegistro = nullptr;
static volatile uint16_t sSuscrito = SIN_ENLACE;  // enlace suscrito al registro
static char sLinea[244];  // una notificación por línea; 244 = lo que cabe en un paquete con DLE
static size_t sLargo = 0;
static size_t sCapacidad = 0;

// La OTA se escribe en la flash dentro de cada escritura BLE (tarea de NimBLE): el ATT procesa en orden, así que
// leer el estado después de un bloque confirma que todo lo anterior ya se escribió.
static SesionOta sOta;
static char sDetalle[40];  // Update::errorString() del fallo

static void fallarOta(ErrorOta e, const char* detalle) {
  if (Update.isRunning()) Update.abort();
  if (sOta.fase() == FaseOta::Fallida || sOta.fase() == FaseOta::Terminada) return;  // vale el primer error
  snprintf(sDetalle, sizeof sDetalle, "%s", detalle);
  sOta.fallar(e);
}

class CbComandos : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    const NimBLEAttValue& v = c->getValue();
    xStreamBufferSend(sComandos, v.data(), v.size(), 0);
  }
};

class CbRegistro : public NimBLECharacteristicCallbacks {
  void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo& info, uint16_t sub) override {
    sSuscrito = (sub & 1) ? info.getConnHandle() : SIN_ENLACE;
  }
};

class CbOtaControl : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    const NimBLEAttValue& v = c->getValue();
    const esp_partition_t* destino = esp_ota_get_next_update_partition(nullptr);
    PedidoOta p;
    const ErrorOta e = sOta.interpretar(v.data(), v.size(), mantencionAbierta(), destino ? destino->size : 0, p);
    if (e != ErrorOta::Ninguno) {
      // Un inicio rechazado informa su propio error, no el de una OTA fallida antes.
      if (v.size() && v.data()[0] == (uint8_t)OrdenOta::Iniciar && sOta.fase() == FaseOta::Fallida) sOta.cancelar();
      fallarOta(e, "");
      return;
    }
    switch (p.orden) {
      case OrdenOta::Iniciar: {
        if (Update.isRunning()) Update.abort();  // un inicio nuevo reemplaza al anterior
        char md5[33];
        md5Hex(p.md5, md5);
        sOta.empezar(p.tamano, millis());
        if (!Update.begin(p.tamano) || !Update.setMD5(md5)) fallarOta(ErrorOta::Flash, Update.errorString());
        break;
      }
      case OrdenOta::Terminar:
        // Verifica MD5 e imagen y la deja como partición de arranque; el firmware actual sigue hasta reiniciar.
        if (Update.end()) sOta.terminar();
        else fallarOta(ErrorOta::Flash, Update.errorString());
        break;
      case OrdenOta::Cancelar:
        if (Update.isRunning()) Update.abort();
        sOta.cancelar();
        break;
    }
  }
};

class CbOtaDatos : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    const NimBLEAttValue& v = c->getValue();
    const ErrorOta e = sOta.datos(v.size(), millis());
    if (e != ErrorOta::Ninguno) { fallarOta(e, ""); return; }
    if (Update.write(const_cast<uint8_t*>(v.data()), v.size()) != v.size()) fallarOta(ErrorOta::Flash, Update.errorString());
  }
};

class CbOtaEstado : public NimBLECharacteristicCallbacks {
  void onRead(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    uint8_t e[OTA_LARGO_ESTADO];
    sOta.estado(e);
    c->setValue(e, sizeof e);
  }
};

static CbComandos sCbComandos;
static CbRegistro sCbRegistro;
static CbOtaControl sCbOtaControl;
static CbOtaDatos sCbOtaDatos;
static CbOtaEstado sCbOtaEstado;

class Gamepad : public BleGamepad {
 public:
  using BleGamepad::BleGamepad;

 protected:
  // La tarea de la librería lo llama antes de anunciar: los servicios quedan en la tabla GATT desde el inicio.
  // Todo exige enlace cifrado (PC emparejado) salvo suscribirse al registro.
  void onStarted(NimBLEServer* srv) override {
    NimBLEService* nus = srv->createService(UUID_NUS);
    nus->createCharacteristic(UUID_NUS_RX, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE_ENC, 64)
        ->setCallbacks(&sCbComandos);
    sRegistro = nus->createCharacteristic(UUID_NUS_TX, NIMBLE_PROPERTY::NOTIFY, sizeof sLinea);
    sRegistro->setCallbacks(&sCbRegistro);
    NimBLEService* ota = srv->createService(UUID_OTA);
    ota->createCharacteristic(UUID_OTA_CONTROL, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC, OTA_LARGO_INICIO)
        ->setCallbacks(&sCbOtaControl);
    ota->createCharacteristic(UUID_OTA_DATOS, NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE_ENC, 512)
        ->setCallbacks(&sCbOtaDatos);
    ota->createCharacteristic(UUID_OTA_ESTADO, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC, OTA_LARGO_ESTADO)
        ->setCallbacks(&sCbOtaEstado);
  }
};

static Gamepad* sPad = nullptr;

void iniciar(const char* nombre, const char* serie) {
  sComandos = xStreamBufferCreate(128, 1);  // antes de begin(): la tarea de la librería ya puede recibir escrituras
  sPad = new Gamepad(nombre, "DIY", 100, false);
  BleGamepadConfiguration cfg;
  cfg.setSerialNumber(serie);
  cfg.setControllerType(CONTROLLER_TYPE_GAMEPAD);
  cfg.setAutoReport(false);          // se envía un reporte solo cuando cambia algo
  cfg.setButtonCount(4);
  cfg.setHatSwitchCount(1);
  cfg.setIncludeStart(false);
  cfg.setIncludeSelect(false);
  cfg.setWhichAxes(true, true, false, false, false, false, false, false);  // solo X e Y
  cfg.setAxesMin(-32767);
  cfg.setAxesMax(32767);
  sPad->begin(&cfg);
}

bool conectado() { return sPad && sPad->isConnected(); }

AccionBle vigilar(uint32_t ahoraMs) {
  // Cada BLE_VIGILANTE_PERIODO_MS y no en cada vuelta: getPeerDevices() reserva memoria.
  if (ahoraMs - sTVigilar < BLE_VIGILANTE_PERIODO_MS) return AccionBle::Nada;
  sTVigilar = ahoraMs;
  NimBLEServer* srv = NimBLEDevice::getServer();  // lo crea la tarea de la librería, no begin()
  if (!srv) return AccionBle::Nada;
  const uint8_t n = srv->getConnectedCount();
  // ble_gap_adv_active() y no getAdvertising()->isAdvertising(): getAdvertising() crea el objeto si
  // no existe, y antes de sListo competiría con la tarea de la librería que lo está creando.
  const bool anunciando = ble_gap_adv_active();
  if (!sListo) {
    if (n == 0 && !anunciando) return AccionBle::Nada;  // no reanudar un anuncio aún sin datos
    sListo = true;
  }
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();

  std::vector<uint16_t> enlaces;
  if (n > 0) enlaces = srv->getPeerDevices();
  if (enlaces.empty()) sConservado = SIN_ENLACE;
  else if (std::find(enlaces.begin(), enlaces.end(), sConservado) == enlaces.end()) sConservado = enlaces[0];
  const bool cifrado = sConservado != SIN_ENLACE && srv->getPeerInfoByHandle(sConservado).isEncrypted();

  const AccionBle a = sVigilante.actualizar({n, anunciando, cifrado}, ahoraMs);
  switch (a) {
    case AccionBle::CortarSobrantes:
      for (uint16_t h : enlaces) if (h != sConservado) srv->disconnect(h);
      break;
    case AccionBle::DetenerAnuncio:  adv->stop(); break;
    case AccionBle::CortarSinCifrar: srv->disconnect(sConservado); break;
    case AccionBle::ReanudarAnuncio: adv->start(); break;
    default: break;
  }
  return a;
}

int pcsEmparejados() { return NimBLEDevice::isInitialized() ? NimBLEDevice::getNumBonds() : -1; }

bool direccionPc(char* dst, size_t tam) {
  NimBLEServer* srv = NimBLEDevice::getServer();
  if (!srv || sConservado == SIN_ENLACE || srv->getConnectedCount() == 0) return false;
  // Dirección de identidad: si el PC usa una dirección privada, ya resuelta con su llave.
  snprintf(dst, tam, "%s", srv->getPeerInfoByHandle(sConservado).getIdAddress().toString().c_str());
  return true;
}

bool olvidarPcs() { return NimBLEDevice::isInitialized() && NimBLEDevice::deleteAllBonds(); }

void gesto(Gesto g, uint32_t ahoraMs) {
  if (!conectado() || g == Gesto::Ninguno) return;
  uint8_t boton = 0;
  signed char hat = HAT_CENTERED;
  switch (g) {
    case Gesto::Izquierda: boton = BUTTON_1; hat = HAT_LEFT;  break;
    case Gesto::Derecha:   boton = BUTTON_2; hat = HAT_RIGHT; break;
    case Gesto::Arriba:    boton = BUTTON_3; hat = HAT_UP;    break;
    case Gesto::Abajo:     boton = BUTTON_4; hat = HAT_DOWN;  break;
    default: return;
  }
  if (sBotonActivo) sPad->release(sBotonActivo);  // corta un pulso anterior
  sPad->press(boton);
  sPad->setHat1(hat);
  sBotonActivo = boton;
  sTPulso = ahoraMs;
  sPad->sendReport();
}

void ejes(int16_t x, int16_t y, uint32_t ahoraMs) {
  if (EJES_PERIODO_MS == 0 || !conectado()) return;
  if (ahoraMs - sTEjes < EJES_PERIODO_MS) return;
  sTEjes = ahoraMs;
  sPad->setX(x);
  sPad->setY(y);
  sPendiente = true;
}

void tick(uint32_t ahoraMs) {
  if (!conectado()) {
    // BleGamepad conserva los botones entre conexiones: sin soltarlo, el botón
    // viajaría pegado en el primer reporte tras reconectar.
    if (sBotonActivo) {
      sPad->release(sBotonActivo);
      sPad->setHat1(HAT_CENTERED);
      sBotonActivo = 0;
    }
    sPendiente = false;
    return;
  }
  if (sBotonActivo && ahoraMs - sTPulso >= PULSO_BOTON_MS) {
    sPad->release(sBotonActivo);
    sPad->setHat1(HAT_CENTERED);
    sBotonActivo = 0;
    sPendiente = true;
  }
  if (sPendiente) {
    sPad->sendReport();
    sPendiente = false;
  }
}

bool leerComando(char& c) { return sComandos && xStreamBufferReceive(sComandos, &c, 1, 0) == 1; }

bool mantencionAbierta() { return millis() < BLE_MANTENCION_MS; }

void registrar(const uint8_t* datos, size_t n) {
  const uint16_t h = sSuscrito;
  if (!sRegistro || h == SIN_ENLACE) return;  // nadie escucha: no se gasta radio
  if (!conectado()) {  // al cortarse el enlace NimBLE no avisa la desuscripción
    sSuscrito = SIN_ENLACE;
    sLargo = 0;
    return;
  }
  for (size_t i = 0; i < n; i++) {
    if (sLargo == 0) {
      const uint16_t mtu = NimBLEDevice::getServer()->getPeerMTU(h);
      sCapacidad = std::min(sizeof sLinea, mtu > 3 ? (size_t)(mtu - 3) : (size_t)20);
    }
    sLinea[sLargo++] = (char)datos[i];
    if (datos[i] == '\n' || sLargo >= sCapacidad) {
      sRegistro->notify(reinterpret_cast<const uint8_t*>(sLinea), sLargo, h);
      sLargo = 0;
    }
  }
}

bool atenderOta(uint32_t ahoraMs, Print& log) {
  static FaseOta antes = FaseOta::Inactiva;
  static uint32_t decimoAntes = 0;
  if (sOta.fase() == FaseOta::Recibiendo && (!conectado() || sOta.vencida(ahoraMs, OTA_SIN_DATOS_MS)))
    fallarOta(ErrorOta::Cortada, "");
  const FaseOta f = sOta.fase();
  if (f == FaseOta::Recibiendo) {
    if (antes != FaseOta::Recibiendo) {
      log.printf("OTA: recibiendo %lu bytes...\n", (unsigned long)sOta.tamano());
      decimoAntes = 0;
    }
    const uint32_t decimo = (uint32_t)((uint64_t)sOta.recibidos() * 10 / sOta.tamano());
    if (decimo > decimoAntes && decimo < 10) {
      decimoAntes = decimo;
      log.printf("OTA: %lu %%\n", (unsigned long)decimo * 10);
    }
  } else if (f != antes) {
    if (f == FaseOta::Terminada)
      log.println("OTA lista: MD5 e imagen verificados. Reiniciando con el firmware nuevo...");
    else if (f == FaseOta::Fallida)
      log.printf("OTA fallida: %s%s%s%s. Sigue el firmware actual.\n", nombreErrorOta(sOta.error()),
                 sDetalle[0] ? " (" : "", sDetalle, sDetalle[0] ? ")" : "");
    else if (antes == FaseOta::Recibiendo)
      log.println("OTA cancelada. Sigue el firmware actual.");
  }
  antes = f;
  return f == FaseOta::Terminada;
}

}  // namespace salida

Consola consola;

size_t Consola::write(uint8_t c) { return write(&c, 1); }

size_t Consola::write(const uint8_t* b, size_t n) {
  Serial.write(b, n);
  salida::registrar(b, n);
  return n;
}
