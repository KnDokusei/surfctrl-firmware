// Control de mano tipo Subway Surfers: gesto de muñeca -> gamepad BLE.
// Fase 1 (USE_IMU=0): prueba de Bluetooth sin sensor; gestos por Serial o botón BOOT.
#include <Arduino.h>
#include <Preferences.h>
#include <esp_mac.h>
#include <esp_ota_ops.h>
#include "config.h"
#include "gesture.h"
#include "identidad.h"
#include "mantencion.h"
#include "modo.h"
#include "output.h"
#include "volante.h"
#if USE_IMU
#include "imu.h"
#endif
#if USE_IMU && ARRIBA_ABAJO_DESPLAZAMIENTO
#include "desplazamiento.h"
#endif

static DetectorGestos detector(GESTO_UMBRAL_DPS, GESTO_REARME_FRAC, GESTO_BLOQUEO_MS, GESTO_OPUESTO_MS,
                               GESTO_QUIETO_MS);
#if USE_IMU && ARRIBA_ABAJO_DESPLAZAMIENTO
static DetectorDesplazamiento detectorDespl(DESPL_UMBRAL_G, DESPL_TAU_GRAVEDAD_S, DESPL_BLOQUEO_MS,
                                            DESPL_OPUESTO_MS, DESPL_FRENADA_MS);
#endif
#if USE_IMU && VOLANTE
static Volante volante(EJE_ROLL, EJE_VERTICAL, SIGNO_ROLL, VOLANTE_TAU_S, VOLANTE_MAX_GRADOS,
                       VOLANTE_ZONA_MUERTA_GRADOS, VOLANTE_TOLERANCIA_G);
// Adelante/atrás como eje (modo inclinación, m1): la misma clase alrededor del eje de cabeceo.
static Volante cabeceo(EJE_PITCH, EJE_VERTICAL, SIGNO_PITCH, VOLANTE_TAU_S, VOLANTE_MAX_GRADOS,
                       VOLANTE_ZONA_MUERTA_GRADOS, VOLANTE_TOLERANCIA_G);
static Modo modo = Modo::Gestos;
#endif
static bool verbose = false;
#if USE_IMU
static bool capturaCruda = false;  // 'x': giroscopio + acelerómetro sin procesar, para análisis en el PC
#endif
static bool estabaConectado = false;
static uint32_t tLectura = 0;

// Identidad: DEVICE_NAME + número de control guardado en NVS (n1..n9 por serie).
static_assert(sizeof(DEVICE_NAME) - 1 + 4 <= NOMBRE_BLE_MAX, "DEVICE_NAME demasiado largo para el anuncio BLE");
static uint8_t numero = 0;  // 0 = sin asignar
static uint8_t mac[6];
static char nombre[NOMBRE_BLE_MAX + 1];
static char serie[13];  // vive siempre: la librería guarda el puntero
static char macStr[18];
static char pendiente = 0;  // 'n' y 'm' esperan el dígito; 'o' espera la confirmación 's'
#if USE_IMU
static bool imuLista = false;  // 'c' antes de iniciar la IMU no tiene qué calibrar
static bool sesgoGuardado = false;  // el giroscopio usa el sesgo guardado con c, no uno medido al encender
// Un sesgo por modelo: el de un BNO055 no sirve para un MPU-6050 en la misma placa.
static const char* const CLAVE_SESGO = IMU_BNO055 ? "sesgo_bno" : "sesgo_mpu";
#endif

static uint8_t leerNumero() {
  Preferences p;
  p.begin("surfctrl", false);  // lectura/escritura: crea el espacio la primera vez en vez de fallar
  const uint8_t n = p.getUChar("num", 0);
  p.end();
  return n;
}

#if USE_IMU && VOLANTE
static bool ceroAlEncender = false;  // Z: medir el cero en el próximo encendido sin USB

// Cero del volante y |a| de reposo, medidos con z. Sin medir: 0° y 1 g.
static void leerCero() {
  Preferences p;
  p.begin("surfctrl", false);
  volante.calibrar(p.getFloat("cero", 0.0f), p.getFloat("gref", 1.0f));
  cabeceo.calibrar(p.getFloat("cero2", 0.0f), p.getFloat("gref", 1.0f));
  ceroAlEncender = p.getBool("cerop", false);
  p.end();
}

static void leerModo() {
  Preferences p;
  p.begin("surfctrl", false);
  modo = modoDesdeNvs(p.getUChar("modo", 0));
  p.end();
}

static const char* descripcionModo(Modo m) {
  return m == Modo::Inclinacion ? "Y = inclinacion adelante/atras (+-45 grados), sin botones 3/4 de la IMU"
                                : "adelante/atras rapido = botones 3/4, Y = velocidad de cabeceo";
}

static void guardarCeroAlEncender(bool v) {
  ceroAlEncender = v;
  Preferences p;
  p.begin("surfctrl", false);
  p.putBool("cerop", v);
  p.end();
}

// Con PC por USB. En la WROOM el USB pasa por un conversor a UART y no se puede saber: se asume que no.
static bool usbConectado() {
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  return HWCDC::isPlugged();
#else
  return false;
#endif
}
#endif

#if USE_IMU
static bool leerSesgo() {
  float s[3];
  Preferences p;
  p.begin("surfctrl", false);
  const bool hay = p.getBytes(CLAVE_SESGO, s, sizeof s) == sizeof s;
  p.end();
  if (hay) imu::fijarSesgo(s);
  return hay;
}

// c: calibra con el control quieto y, si de verdad lo estaba, guarda el sesgo para los próximos encendidos.
static void calibrarGiro() {
  if (!imuLista) { consola.println("IMU aun no lista."); return; }
  consola.println("Calibrando el giroscopio: deja el control quieto 1 s...");
  float antes[3];
  imu::sesgo(antes);
  const float ruido = imu::calibrar();
  if (ruido < 0 || ruido > GIRO_CALIB_RUIDO_MAX_DPS) {
    imu::fijarSesgo(antes);
    if (ruido < 0) consola.println("No se pudo leer el giroscopio. Revisar con i. Queda el sesgo anterior.");
    else consola.printf("Se movio durante la calibracion (ruido %.1f grados/s, max %.1f). Queda el sesgo anterior: "
                        "repetir con c.\n", ruido, GIRO_CALIB_RUIDO_MAX_DPS);
    return;
  }
  float s[3];
  imu::sesgo(s);
  Preferences p;
  p.begin("surfctrl", false);
  p.putBytes(CLAVE_SESGO, s, sizeof s);
  p.end();
  sesgoGuardado = true;
  consola.printf("Giroscopio calibrado y guardado: sesgo %+.2f %+.2f %+.2f grados/s (ruido %.2f). Se usa al encender.\n",
                 s[0], s[1], s[2], ruido);
}
#endif

static void reiniciar() {
  Serial.flush();
  delay(200);
  ESP.restart();
}

static void asignarNumero(uint8_t n) {
  if (n == numero) {
    consola.printf("Ya es %s.\n", nombre);
    return;
  }
  Preferences p;
  p.begin("surfctrl", false);
  p.putUChar("num", n);
  p.end();
  char nuevo[NOMBRE_BLE_MAX + 1];
  nombreBle(nuevo, sizeof nuevo, DEVICE_NAME, n, mac);
  consola.printf("Numero guardado: el control se anunciara como %s. Reiniciando...\n", nuevo);
  consola.println("Si un PC ya lo tenia emparejado con el nombre anterior, olvidarlo ahi y volver a emparejar.");
  reiniciar();
}

static void olvidarPcs() {
  if (!salida::olvidarPcs()) {
    consola.println("No se pudieron borrar los emparejamientos. Revisar con i.");
    return;
  }
  consola.printf("Emparejamientos borrados en el control. En cada PC, olvidar %s antes de volver a emparejar. "
                "Reiniciando...\n", nombre);
  reiniciar();
}

static void vigilarBle() {
  const AccionBle accion = salida::vigilar(millis());
  if (accion != AccionBle::Nada) consola.printf("[%lu] vigilante BLE: %s\n", (unsigned long)millis(), nombreAccion(accion));
}

#if USE_IMU && VOLANTE
// Cada control queda inclinado distinto dentro de su caja: el cero se mide en el control y se guarda en NVS
// (sobrevive a apagarlo y a flashear de nuevo), en vez de una constante por control en config.h.
static ResultadoCero medirCero() {
  if (!imuLista) { consola.println("IMU aun no lista."); return ResultadoCero::SinMuestras; }
  consola.println("Midiendo el cero: deja el control quieto en su posicion neutra 1 s...");
  // En modo gestos el cabeceo no se usa: su cero no se evalúa ni se guarda (puede tomarse muy cabeceado).
  const bool conCabeceo = modo == Modo::Inclinacion;
  MedidaCero m, mCab;
  const uint32_t t0 = millis();
  while (millis() - t0 < VOLANTE_CERO_MS) {
    float a[3];
    if (imu::leerAcel(a)) {
      const float norma = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
      m.agregar(volante.gravedad(a), norma);
      mCab.agregar(cabeceo.gravedad(a), norma);
    }
    vigilarBle();
    salida::tick(millis());
    delay(PERIODO_LECTURA_MS);
  }
  ResultadoCero r = m.evaluar(VOLANTE_CERO_VARIACION_GRADOS, VOLANTE_CERO_MAX_GRADOS);
  const MedidaCero* mala = &m;
  const char* eje = "lateral";
  if (r == ResultadoCero::Ok && conCabeceo) {
    r = mCab.evaluar(VOLANTE_CERO_VARIACION_GRADOS, VOLANTE_CERO_MAX_GRADOS);
    mala = &mCab;
    eje = "adelante/atras";
  }
  switch (r) {
    case ResultadoCero::SinMuestras:
      consola.println("No se pudo leer el acelerometro. Revisar con i. No se guardo nada."); return r;
    case ResultadoCero::SeMovio:
      consola.printf("Se movio durante la medicion (el angulo %s vario mas de %.0f grados). No se guardo nada: repetir "
                    "con z.\n", eje, VOLANTE_CERO_VARIACION_GRADOS);
      return r;
    case ResultadoCero::NormaRara:
      consola.printf("|a| = %.2f g no parece la gravedad (sacudida o sensor danado). No se guardo nada.\n", m.norma());
      return r;
    case ResultadoCero::MuyInclinado:
      consola.printf("El control esta inclinado %+.1f grados %s (max %.0f): ponerlo en su posicion neutra y repetir "
                    "con z. No se guardo nada.\n", mala->cero(), eje, VOLANTE_CERO_MAX_GRADOS);
      return r;
    case ResultadoCero::Ok: break;
  }
  Preferences p;
  p.begin("surfctrl", false);
  p.putFloat("cero", m.cero());
  p.putFloat("gref", m.norma());
  if (conCabeceo) p.putFloat("cero2", mCab.cero());
  p.putBool("cerop", false);  // un cero recién medido reemplaza al pendiente de Z
  p.end();
  ceroAlEncender = false;
  volante.calibrar(m.cero(), m.norma());
  cabeceo.calibrar(conCabeceo ? mCab.cero() : cabeceo.cero(), m.norma());
  consola.printf("Cero guardado: cero %+.1f grados", m.cero());
  if (conCabeceo) consola.printf(", cabeceo %+.1f grados", mCab.cero());
  consola.printf(", |a| de reposo %.3f g (%d muestras).\n", m.norma(), m.muestras());
  return r;
}

static void pedirCeroAlEncender() {
  guardarCeroAlEncender(!ceroAlEncender);
  if (!ceroAlEncender) { consola.println("Cero al encender cancelado. Queda el cero actual."); return; }
  consola.println("Cero al encender: desconectar el USB, dejar el control quieto en su posicion neutra y encenderlo "
                 "con el switch sin tocarlo por 15 s. Z de nuevo lo cancela.");
}

// Z pendiente: sin PC por USB, espera a que suelten el control y reintenta mientras se mueva. Se consume con el
// primer resultado definitivo para no volver a medir en otro encendido (p. ej. con el control ya en la mano).
static void atenderCeroAlEncender(uint32_t ahora) {
  static uint32_t tSinUsb = 0;  // 0 = con USB o aún sin mirar
  if (!ceroAlEncender || !imuLista) return;
  if (usbConectado()) { tSinUsb = 0; return; }
  if (tSinUsb == 0) tSinUsb = ahora;
  if (ahora - tSinUsb < VOLANTE_CERO_ESPERA_MS) return;
  const ResultadoCero r = medirCero();
  if (r == ResultadoCero::Ok) return;  // medirCero ya lo borró
  if (r == ResultadoCero::SeMovio && millis() - tSinUsb < VOLANTE_CERO_ESPERA_MS + VOLANTE_CERO_PLAZO_MS) return;
  guardarCeroAlEncender(false);
  consola.println("Cero al encender: no se pudo medir. Queda el cero anterior.");
}
#endif

static void emitir(Gesto g, const char* origen) {
  uint32_t t = millis();
  consola.printf("[%lu] gesto %s (%s)%s\n", (unsigned long)t, nombreGesto(g), origen,
                salida::conectado() ? "" : "  <- sin conexion BLE, no se envia");
  salida::gesto(g, t);
}

// m0 / m1 (ver modo.h): se aplica al tiro y queda en NVS; no cambia el descriptor HID, no hay que re-emparejar.
static void cambiarModo(char c) {
#if USE_IMU && VOLANTE
  Modo nuevo = modo;
  if (!modoDesdeDigito(c, nuevo)) {
    consola.println("m debe ir seguido de 0 (gestos) o 1 (inclinacion). No se cambio nada.");
    return;
  }
  Preferences p;
  p.begin("surfctrl", false);
  p.putUChar("modo", (uint8_t)nuevo);
  p.end();
  modo = nuevo;
  consola.printf("Modo %s: %s.\n", nombreModo(modo), descripcionModo(modo));
  if (modo == Modo::Inclinacion && cabeceo.cero() == 0.0f)
    consola.println("Medir el cero con z, con el control quieto en su posicion neutra.");
#else
  (void)c;
  consola.println("Modo inclinacion no disponible en este firmware (necesita IMU y volante).");
#endif
}

static void ayuda() {
  consola.println(F("Comandos: a=izq d=der w=arriba s=abajo  v=ver velocidades on/off  x=captura cruda on/off  "
                    "c=calibrar giroscopio  z=cero del volante  Z=cero al encender sin USB  i=info  h=ayuda\n"
                    "          n1..n9=numero de control (n0 lo borra)  o y luego s=olvidar PCs emparejados\n"
                    "          m0=adelante/atras como gestos (salto/agacharse)  m1=adelante/atras como eje Y (inclinacion)\n"
                    "Por BLE (tools/ble/surfctrl.py) van los mismos comandos y la OTA; pasados 2 min del encendido, solo i y h."));
}

static void info() {
  char pc[24];
  consola.printf("Dispositivo: %s | MAC %s | PCs emparejados %d | BLE: ", nombre, macStr, salida::pcsEmparejados());
  if (salida::direccionPc(pc, sizeof pc))
    consola.printf("%s %s\n", salida::conectado() ? "conectado a" : "enlace sin emparejar con", pc);
  else
    consola.println("esperando PC");
  if (numero < 1 || numero > 9) consola.println("Sin numero de control: enviar n1..n9 (antes de emparejar).");
  // El MD5 es el de firmware.bin y la partición alterna con cada OTA: confirman qué versión corre.
  consola.printf("Firmware MD5 %s en %s | mantencion por BLE ", ESP.getSketchMD5().c_str(),
                 esp_ota_get_running_partition()->label);
  if (salida::mantencionAbierta())
    consola.printf("abierta %lu s mas\n", (unsigned long)((BLE_MANTENCION_MS - millis()) / 1000));
  else
    consola.println("cerrada (solo i y h; apagar y encender para abrirla)");
  consola.print("IMU: ");
#if USE_IMU
  consola.printf("%s dir 0x%02X ID 0x%02X cfg giro 0x%02X | SDA %d SCL %d | errores I2C %lu | izq/der por %s | "
                "arriba/abajo por %s\n",
                imu::modelo(), imu::direccion(), imu::whoAmI(), imu::configGiro(), PIN_SDA, PIN_SCL,
                (unsigned long)imu::erroresLectura(), VOLANTE ? "inclinacion (volante, eje X)" : "giro",
                ARRIBA_ABAJO_DESPLAZAMIENTO ? "desplazamiento" : "giro");
  float s[3];
  imu::sesgo(s);
  consola.printf("Giroscopio: sesgo %+.2f %+.2f %+.2f grados/s, %s\n", s[0], s[1], s[2],
                 sesgoGuardado ? "guardado con c" : "medido al encender (enviar c con el control quieto para guardarlo)");
#if VOLANTE
  consola.printf("Volante: cero %+.1f grados, |a| de reposo %.3f g%s%s\n", volante.cero(), volante.normaRef(),
                volante.cero() == 0.0f && volante.normaRef() == 1.0f ? " (sin medir: enviar z)" : "",
                ceroAlEncender ? " | cero al encender pendiente (Z)" : "");
  consola.printf("Modo: %s (%s; m0/m1 lo cambia)\n", nombreModo(modo), descripcionModo(modo));
  if (modo == Modo::Inclinacion)
    consola.printf("Cabeceo: cero %+.1f grados%s\n", cabeceo.cero(), cabeceo.cero() == 0.0f ? " (sin medir: enviar z)" : "");
#endif
#else
  consola.println("desactivada (modo prueba BLE)");
#endif
}

// Un carácter de la serie o del BLE (tools/ble/surfctrl.py). Por BLE, pasada la ventana de mantención solo se
// aceptan los que leen: cualquier PC puede emparejarse con un control libre (ver mantencion.h).
static void atenderComando(char c, bool porBle) {
  if (porBle && pendiente == 0 && !comandoSoloLectura(c) && !salida::mantencionAbierta()) {
    if (c != '\n' && c != '\r')
      consola.printf("%c no se acepta por BLE pasados %lu s desde el encendido (solo i y h). Apagar y encender el "
                     "control y repetir.\n", c, (unsigned long)(BLE_MANTENCION_MS / 1000));
    return;
  }
  if (pendiente == 'n') {
    pendiente = 0;
    if (c >= '0' && c <= '9') asignarNumero(c - '0');
    else consola.println("n debe ir seguido de un digito (n1..n9, n0 lo borra). No se cambio nada.");
    return;
  }
  if (pendiente == 'm') {
    pendiente = 0;
    cambiarModo(c);
    return;
  }
  if (pendiente == 'o') {  // borrar emparejamientos obliga a re-emparejar en cada PC: se confirma
    pendiente = 0;
    if (c == 's') olvidarPcs();
    else consola.println("Cancelado: no se borro nada.");
    return;
  }
  switch (c) {
    case 'a': emitir(Gesto::Izquierda, porBle ? "BLE" : "serial"); break;
    case 'd': emitir(Gesto::Derecha, porBle ? "BLE" : "serial"); break;
    case 'w': emitir(Gesto::Arriba, porBle ? "BLE" : "serial"); break;
    case 's': emitir(Gesto::Abajo, porBle ? "BLE" : "serial"); break;
    case 'v': verbose = !verbose; consola.printf("verbose %s\n", verbose ? "ON" : "OFF"); break;
#if USE_IMU
    case 'c': calibrarGiro(); break;
    case 'x': capturaCruda = !capturaCruda; consola.printf("captura cruda %s\n", capturaCruda ? "ON" : "OFF"); break;
#endif
#if USE_IMU && VOLANTE
    case 'z': medirCero(); break;
    case 'Z': pedirCeroAlEncender(); break;
#endif
    case 'n': pendiente = 'n'; break;
    case 'm': pendiente = 'm'; break;
    case 'o':
      pendiente = 'o';
      consola.println("Borrar todos los PCs emparejados? Enviar s para confirmar; otra tecla cancela.");
      break;
    case 'i': info(); break;
    case 'h': case '?': ayuda(); break;
    default: break;
  }
}

static void leerComandos() {
  while (Serial.available()) atenderComando((char)Serial.read(), false);
  char c;
  while (salida::leerComando(c)) atenderComando(c, true);
}

// Espera atendiendo la conexión BLE y los comandos: el BLE ya está activo durante el arranque, y así
// n/o/i funcionan aunque la IMU no responda.
static void esperar(uint32_t ms) {
  const uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    leerComandos();
    vigilarBle();
    delay(1);
  }
}

// Botón BOOT: cada pulsación envía el siguiente gesto de la secuencia (prueba sin teclado).
static void leerBoton(uint32_t ahora) {
  static bool previo = true;
  static uint32_t tCambio = 0;
  static uint8_t indice = 0;
  bool actual = digitalRead(PIN_BOOT_BTN);
  if (actual != previo && ahora - tCambio > 30) {
    tCambio = ahora;
    previo = actual;
    if (!actual) {  // flanco de bajada = presionado
      const Gesto seq[4] = {Gesto::Izquierda, Gesto::Derecha, Gesto::Arriba, Gesto::Abajo};
      emitir(seq[indice], "boton BOOT");
      indice = (indice + 1) % 4;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);

  // El BLE parte antes de esperar el monitor y de calibrar: el PC puede ir reconectándose.
  numero = leerNumero();
#if USE_IMU && VOLANTE
  leerModo();  // antes de la IMU: i muestra el modo aunque el sensor no responda
#endif
  esp_read_mac(mac, ESP_MAC_BT);  // la misma dirección que anuncia el BLE
  nombreBle(nombre, sizeof nombre, DEVICE_NAME, numero, mac);  // siempre cabe: static_assert de arriba
  serieDesdeMac(serie, sizeof serie, mac);
  macTexto(macStr, sizeof macStr, mac);
  salida::iniciar(nombre, serie);

  esperar(1500);  // tiempo para abrir el monitor serie (USB CDC en la C3)
  consola.printf("\n=== %s ===\n", nombre);
  if (numero < 1 || numero > 9) consola.println("Sin numero de control: enviar n1..n9 (antes de emparejar).");

#if USE_IMU
  while (!imu::iniciar(PIN_SDA, PIN_SCL)) {
    consola.printf("IMU %s no responde en SDA %d / SCL %d. Revisar cableado.\n", imu::modelo(), PIN_SDA, PIN_SCL);
    esperar(1000);
  }
  consola.printf("IMU %s en 0x%02X, ID = 0x%02X, cfg giro = 0x%02X\n", imu::modelo(), imu::direccion(),
                imu::whoAmI(), imu::configGiro());
  sesgoGuardado = leerSesgo();
  if (sesgoGuardado) {
    consola.println("Giroscopio: sesgo guardado (c).");
  } else {
    consola.println("Calibrando giroscopio: deja el control quieto 1 s...");
    imu::calibrar();
  }
  imuLista = true;
#if VOLANTE
  leerCero();
#endif
#endif

  consola.println("BLE anunciando. Emparejar desde el PC como gamepad.");
  ayuda();
}

void loop() {
  const uint32_t ahora = millis();
  leerComandos();
  leerBoton(ahora);

  bool con = salida::conectado();
  if (con != estabaConectado) {
    estabaConectado = con;
    consola.printf("[%lu] BLE %s\n", (unsigned long)ahora, con ? "CONECTADO" : "DESCONECTADO");
  }
  vigilarBle();
  if (salida::atenderOta(ahora, consola)) {  // firmware nuevo verificado
    esperar(1000);  // el PC alcanza a leer el estado final
    reiniciar();
  }
#if USE_IMU && VOLANTE
  atenderCeroAlEncender(ahora);
#endif

#if USE_IMU
  if (ahora - tLectura >= PERIODO_LECTURA_MS) {
    tLectura = ahora;
    float g[3];
    if (imu::leerGiro(g)) {
      const float roll = g[EJE_ROLL] * SIGNO_ROLL;
      const float pitch = g[EJE_PITCH] * SIGNO_PITCH;
      float a[3];
      const bool hayAcel = (VOLANTE || ARRIBA_ABAJO_DESPLAZAMIENTO || capturaCruda) && imu::leerAcel(a);
#if VOLANTE
      if (hayAcel) {
        volante.actualizar(a, roll, ahora);
        cabeceo.actualizar(a, pitch, ahora);  // también en modo gestos: al pasar a m1 ya está al día
      }
      Gesto gesto = soloVertical(detector.actualizar(roll, pitch, ahora));  // ver gesture.h
      const int16_t ejeX = volante.eje();
      const int16_t ejeY = elegirEjeY(modo, cabeceo.eje(), escalarEje(pitch, EJES_ESCALA_DPS));
#else
      Gesto gesto = detector.actualizar(roll, pitch, ahora);
      const int16_t ejeX = escalarEje(roll, EJES_ESCALA_DPS);
      const int16_t ejeY = escalarEje(pitch, EJES_ESCALA_DPS);
#endif
#if ARRIBA_ABAJO_DESPLAZAMIENTO
      gesto = combinar(gesto, hayAcel ? detectorDespl.actualizar(a, ahora) : Gesto::Ninguno);
#endif
#if VOLANTE
      gesto = gestoSegunModo(modo, gesto);  // modo inclinación: adelante/atrás es el eje Y, no salta
#endif
      if (verbose) {
        Serial.printf("roll %7.1f  pitch %7.1f  (°/s)", roll, pitch);
#if VOLANTE
        Serial.printf("  volante %6.1f° -> X %6d  cabeceo %6.1f° -> Y %6d", volante.angulo(), ejeX, cabeceo.angulo(),
                      ejeY);
#endif
#if ARRIBA_ABAJO_DESPLAZAMIENTO
        Serial.printf("  vert %5.2f g", detectorDespl.vertical());
#endif
        Serial.println();
      }
      // Cada 2 lecturas (~100 Hz): a 200 Hz la línea no cabe en 115200 baud y frenaría el lazo.
      static uint8_t nCaptura = 0;
      if (capturaCruda && hayAcel && (++nCaptura & 1))
        Serial.printf("X %lu %.1f %.1f %.1f %.3f %.3f %.3f\n", (unsigned long)ahora, g[0], g[1], g[2], a[0], a[1], a[2]);
      if (gesto != Gesto::Ninguno) emitir(gesto, "IMU");
      salida::ejes(ejeX, ejeY, ahora);
    }
  }
#else
  (void)detector;
  (void)tLectura;
#endif

  salida::tick(millis());  // no usar `ahora`: emitir() pudo fijar sTPulso después y la resta haría underflow
  delay(1);
}
