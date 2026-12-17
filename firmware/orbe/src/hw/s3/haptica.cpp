// haptica.cpp — Driver mínimo del DRV2605L (datasheet TI SLOS854D, "Register Map").
//
// El chip trae una biblioteca de efectos en ROM: se elige la biblioteca (0x03), se
// carga el número de efecto en el secuenciador (0x04…) y se pone GO = 1 (0x0C).
// Antes hay que decirle qué motor tiene: el de esta placa es un LRA (motor lineal
// resonante), que vibra bien solo cerca de su frecuencia de resonancia.

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../haptica.h"

#include <Arduino.h>
#include <stdio.h>

#include "../bus_i2c.h"

// Dirección de 7 bits del DRV2605L (fija; datasheet, apartado "I2C Interface").
#define HAPTICA_DIRECCION_I2C 0x5A

// Resultado de la autocalibración (solo en el modo LRA calibrado).
struct HapticaCalibracion {
  bool hecha = false;      // true si se intentó calibrar
  bool ok = false;         // true si el chip dio la calibración por buena (DIAG_RESULT = 0)
  uint8_t comp = 0;        // A_CAL_COMP (0x18): compensación de nivel
  uint8_t bemf = 0;        // A_CAL_BEMF (0x19): nivel de fuerza contraelectromotriz
  uint8_t bemf_gain = 0;   // BEMF_GAIN (bits 1-0 de 0x1A): ganancia del amplificador de BEMF
};

// ---- Modo del motor: cambia HAPTICA_MODO para probar los tres --------------------
// 1) LRA calibrado (por defecto): lazo cerrado. El chip mide la fuerza
//    contraelectromotriz (BEMF) del motor y sigue su resonancia solo
//    (auto-resonancia); la autocalibración ajusta el nivel a este motor concreto.
// 2) LRA lazo abierto: lo mueve a una frecuencia fija (~203 Hz), sin medir nada.
//    Sirve si la calibración falla o el lazo cerrado se comporta raro.
// 3) ERM demo: como las demos de Waveshare (motor ERM, de masa excéntrica, en lazo
//    abierto y biblioteca 1). Funciona peor porque el motor es un LRA; solo para comparar.
#define HAPTICA_MODO_LRA_CALIBRADO    1
#define HAPTICA_MODO_LRA_LAZO_ABIERTO 2
#define HAPTICA_MODO_ERM_DEMO         3

#if defined(PLACA_HAPTICA_ERM) && PLACA_HAPTICA_ERM
#define HAPTICA_MODO HAPTICA_MODO_ERM_DEMO
#else
#define HAPTICA_MODO HAPTICA_MODO_LRA_CALIBRADO
#endif

// Efectos de la biblioteca de ROM (datasheet, "Waveform Library Effects List").
// Los mismos números existen en la biblioteca LRA (6) y en las ERM (1–5, 7).
#define HAPTICA_EFECTO_CLIC  1    // Strong Click - 100%
#define HAPTICA_EFECTO_DOBLE 10   // Double Click - 100%
// El del fin de la partida. Si se prefiere un zumbido más seco, el 47 ("Buzz 1 - 100%",
// más corto): habría que bajar también HAPTICA_PAUSA_LARGA_MS (haptica.h).
#define HAPTICA_EFECTO_LARGA 15   // 750 ms Alert 100%

// La alerta de la batería crítica: larga, pausa de 300 ms y larga, en una sola secuencia
// del secuenciador (registros WAVESEQ 0x04…0x0B). Datasheet SLOS854D, apartado 8.6.5
// "Waveform Sequencer", tabla 8: con el bit 7 (WAIT) a 1, los bits 6-0 no son un efecto
// sino una espera en la que el chip no hace nada, de 10 ms × WAV_FRM_SEQ[6:0]; la
// secuencia acaba en el primer 0 (o tras los 8 registros). 0x80 | 30 = esperar 300 ms.
#define HAPTICA_ESPERA(ms_10) (0x80 | (ms_10))
static const uint8_t s_secuencia_alerta[] = {HAPTICA_EFECTO_LARGA, HAPTICA_ESPERA(30),
                                             HAPTICA_EFECTO_LARGA, 0};
// Lo que se apunta en s_efecto_cargado con la alerta cargada: no es un efecto de la ROM
// (van de 1 a 123), así que no se confunde con ninguno y el próximo efecto suelto
// reescribe la secuencia.
#define HAPTICA_CARGADA_ALERTA 0xFF

// ---- Registros (datasheet, tabla "Register Map Overview") ------------------------
#define HAPTICA_REG_STATUS        0x00   // bits 7-5 DEVICE_ID, bit 3 DIAG_RESULT
#define HAPTICA_REG_MODE          0x01   // bit 7 DEV_RESET, bit 6 STANDBY, bits 2-0 modo
#define HAPTICA_REG_LIBRARY       0x03   // bits 2-0 LIBRARY_SEL
#define HAPTICA_REG_WAVESEQ1      0x04   // 0x04…0x0B: secuencia de efectos (0 = fin)
#define HAPTICA_REG_GO            0x0C   // bit 0 GO
#define HAPTICA_REG_RATED_VOLTAGE 0x16
#define HAPTICA_REG_OD_CLAMP      0x17
#define HAPTICA_REG_A_CAL_COMP    0x18
#define HAPTICA_REG_A_CAL_BEMF    0x19
#define HAPTICA_REG_FEEDBACK      0x1A   // N_ERM_LRA, FB_BRAKE_FACTOR, LOOP_GAIN, BEMF_GAIN
#define HAPTICA_REG_CONTROL1      0x1B   // STARTUP_BOOST, DRIVE_TIME
#define HAPTICA_REG_CONTROL2      0x1C   // SAMPLE_TIME, BLANKING_TIME, IDISS_TIME
#define HAPTICA_REG_CONTROL3      0x1D   // ERM_OPEN_LOOP (bit 5), LRA_OPEN_LOOP (bit 0)
#define HAPTICA_REG_CONTROL4      0x1E   // AUTO_CAL_TIME
#define HAPTICA_REG_OL_LRA_PERIOD 0x20

#define HAPTICA_MODE_DEV_RESET   0x80
#define HAPTICA_MODE_INTERNO     0x00   // STANDBY = 0 y disparo interno (GO por I2C)
#define HAPTICA_MODE_AUTOCAL     0x07   // STANDBY = 0 y autocalibración
// STANDBY = 1 (bit 6 de MODE, datasheet SLOS854D, tabla 7 "Mode Register", 8.3.10
// "Low-Power Standby" y 8.4.1.4 "Operation With STANDBY Control"): el chip apaga su parte analógica y gasta casi nada, pero conserva
// todos los registros (también la calibración). Para volver basta con escribir MODE con
// STANDBY = 0 (HAPTICA_MODE_INTERNO): no hace falta configurar otra vez.
#define HAPTICA_MODE_STANDBY     0x40
#define HAPTICA_STATUS_DIAG      0x08
#define HAPTICA_LIBRERIA_ERM_A   1
#define HAPTICA_LIBRERIA_LRA     6

// ---- Valores para el LRA ---------------------------------------------------------
// No tenemos la hoja del motor: usamos valores típicos y prudentes de un LRA de
// móvil (2,0 V rms nominales, resonancia entre 170 y 235 Hz; tomamos 205 Hz).
// La placa alimenta el DRV2605L a 3,3 V, así que ninguna tensión puede pasar de ahí.
//
// RATED_VOLTAGE (0x16), lazo cerrado. Ecuación 5 del datasheet ("Rated Voltage Programming"):
//   V_rms = 20,58 mV × RATED_VOLTAGE / √(1 − (4 × t_SAMPLE + 300 µs) × f_LRA)
//   con t_SAMPLE = 300 µs (SAMPLE_TIME = 3) y f_LRA = 205 Hz:
//   √(1 − 1,5 ms × 205 Hz) = √0,6925 = 0,832
//   RATED_VOLTAGE = 1,6 V × 0,832 / 20,58 mV = 64,7 → 65 = 0x41 (1,61 V rms)
//   Bajado de 2,0 a 1,6 V rms (−20 %) tras probarlo: a 2,0 V se notaba algo fuerte y
//   zumbón. Para ajustar la fuerza, cambia este valor (la autocalibración se repite en
//   cada arranque).
#define HAPTICA_LRA_RATED_VOLTAGE 0x41
//
// OD_CLAMP (0x17), lazo cerrado: tensión de pico máxima durante la sobreexcitación
// (arranque y frenado). Ecuación 9 ("Overdrive Voltage-Clamp Programming"):
//   V_pico = 21,22 mV × OD_CLAMP
//   OD_CLAMP = 2,8 V / 21,22 mV = 131,9 → 132 = 0x84 (2,80 V)
//   2,8 V: algo de margen sobre el nominal para arrancar y frenar rápido, por
//   debajo de los 3 V típicos de pico de un LRA y de los 3,3 V de alimentación.
//   Se deja en 2,8 V aunque se baje RATED_VOLTAGE: es el techo de la sobreexcitación (arranque y
//   frenado), no la amplitud estable; bajarlo restaría nitidez al toque.
#define HAPTICA_LRA_OD_CLAMP_LAZO_CERRADO 0x84
//
// OD_CLAMP en lazo abierto: aquí RATED_VOLTAGE no se usa y OD_CLAMP fija la
// tensión de régimen. Ecuación 7:
//   V_rms = 21,32 mV × OD_CLAMP × √(1 − f_LRA × 800 µs)
//   √(1 − 205 × 800 µs) = √0,836 = 0,914
//   OD_CLAMP = 1,6 V / (21,32 mV × 0,914) = 82,1 → 82 = 0x52 (1,60 V rms)
//   Bajado de 2,0 a 1,6 V rms (−20 %), igual que RATED_VOLTAGE en lazo cerrado.
#define HAPTICA_LRA_OD_CLAMP_LAZO_ABIERTO 0x52
//
// FEEDBACK (0x1A): N_ERM_LRA = 1 (LRA), FB_BRAKE_FACTOR = 2 (3x), LOOP_GAIN = 2 (alta),
// BEMF_GAIN = 2 (la calibración lo sobrescribe). Valores 2 y 2 recomendados en el
// "Auto Calibration Procedure" para la mayoría de motores.
//   1 010 10 10 = 0xAA
#define HAPTICA_LRA_FEEDBACK 0xAA
//
// CONTROL1 (0x1B): STARTUP_BOOST = 1 (más ganancia al arrancar) y DRIVE_TIME, la
// primera estimación del semiperíodo del LRA (luego el chip lo ajusta solo).
//   Semiperíodo a 205 Hz = 1 / 205 / 2 = 2,44 ms
//   DRIVE_TIME (ms) = DRIVE_TIME × 0,1 ms + 0,5 ms → (2,44 − 0,5) / 0,1 = 19,4 → 19 = 0x13
//   (2,4 ms, unos 208 Hz). 0x80 | 0x13 = 0x93, que coincide con el valor de fábrica.
#define HAPTICA_LRA_CONTROL1 0x93
//
// CONTROL2 (0x1C): BIDIR_INPUT = 1, BRAKE_STABILIZER = 1, SAMPLE_TIME = 3 (300 µs),
// BLANKING_TIME = 1, IDISS_TIME = 1: lo recomendado para la mayoría de motores.
//   1 1 11 01 01 = 0xF5 (también el valor de fábrica)
#define HAPTICA_LRA_CONTROL2 0xF5
//
// CONTROL3 (0x1D): NG_THRESH = 2 (valor de fábrica, solo afecta a la entrada PWM),
// ERM_OPEN_LOOP = 0 (no se usa con LRA) y LRA_OPEN_LOOP en el bit 0.
#define HAPTICA_LRA_CONTROL3_LAZO_CERRADO 0x80
#define HAPTICA_LRA_CONTROL3_LAZO_ABIERTO 0x81
//
// CONTROL4 (0x1E): AUTO_CAL_TIME = 3 (de 1000 a 1200 ms), lo recomendado; ZC_DET_TIME = 0.
//   00 11 0000 = 0x30
#define HAPTICA_LRA_CONTROL4 0x30
//
// OL_LRA_PERIOD (0x20): período en lazo abierto ("LRA Open Loop Period"):
//   período (µs) = OL_LRA_PERIOD × 98,46 µs
//   1 / 205 Hz = 4878 µs → 4878 / 98,46 = 49,5 → 50 = 0x32 (4923 µs, 203 Hz)
#define HAPTICA_LRA_OL_PERIOD 0x32

// Tiempos de espera.
// El datasheet no da la duración de DEV_RESET; solo dice que equivale a apagar y
// encender ("performs the equivalent of power cycling the device", apartado 8.4.1.5)
// y que tras encender hay que esperar al menos 250 µs antes de mandarle I2C
// ("Initialization Procedure", 9.3.1). Esperamos 2 ms antes de la primera lectura
// y, mientras dura la espera, toleramos que no conteste (NACK).
#define HAPTICA_PAUSA_TRAS_RESET_MS 2
#define HAPTICA_ESPERA_RESET_MS  100    // DEV_RESET se borra en mucho menos
#define HAPTICA_ESPERA_AUTOCAL_MS 2000  // AUTO_CAL_TIME = 3 dura como mucho 1200 ms

static bool s_lista = false;
static uint8_t s_id = 0;
static uint8_t s_status = 0;              // último byte de STATUS leído
static const char *s_error = "";          // paso que falló en haptica_iniciar ("" si ninguno)
static char s_error_texto[48];            // para los mensajes que llevan el registro
static uint8_t s_reg_fallido = 0;         // registro de la última lectura o escritura fallida
static HapticaCalibracion s_calibracion;
static const char *s_modo_nombre = "ninguno";
static uint8_t s_efecto_cargado = 0;      // efecto que hay ahora en WAVESEQ1 (0 = no sabemos)
static bool s_hubo_efecto = false;
static unsigned long s_ultimo_ms = 0;     // último efecto de cualquier tipo
static bool s_hubo_doble = false;
static unsigned long s_ultimo_doble_ms = 0;
// La última vibración que no se debe cortar (larga o alerta): desde cuándo y cuánto dura.
static bool s_hubo_protegida = false;
static unsigned long s_protegida_desde_ms = 0;
static unsigned long s_protegida_ms = 0;
// Reposo (paso 43.3a): se pide con haptica_reposo() y se entra en haptica_atender(),
// cuando ya no suena nada (STANDBY a mitad de un efecto lo cortaría).
static bool s_reposo_pedido = false;
static bool s_en_reposo = false;              // MODE tiene STANDBY = 1 (lo último escrito)
static bool s_hubo_fallo_reposo = false;      // la última escritura de STANDBY falló
static unsigned long s_fallo_reposo_ms = 0;

// true mientras dura la última larga o alerta: nada la corta.
static bool s_protegida_sonando(unsigned long ahora) {
  return s_hubo_protegida && ahora - s_protegida_desde_ms < s_protegida_ms;
}

// Apunta que desde ahora suena algo que no se debe cortar durante ms.
static void s_proteger(unsigned long ahora, unsigned long ms) {
  s_hubo_protegida = true;
  s_protegida_desde_ms = ahora;
  s_protegida_ms = ms;
}

// escribir() y leer() apuntan el registro si fallan, para decir luego cuál fue.
static bool escribir(uint8_t reg, uint8_t valor) {
  if (bus_i2c_escribir_byte(HAPTICA_DIRECCION_I2C, reg, valor)) return true;
  s_reg_fallido = reg;
  return false;
}

static bool leer(uint8_t reg, uint8_t &valor) {
  if (bus_i2c_leer(HAPTICA_DIRECCION_I2C, reg, &valor, 1)) {
    if (reg == HAPTICA_REG_STATUS) s_status = valor;
    return true;
  }
  s_reg_fallido = reg;
  return false;
}

// Apunta el paso que ha fallado y el registro (p. ej. "configuración (registro 0x1A)").
static bool fallo_en_registro(const char *paso) {
  snprintf(s_error_texto, sizeof(s_error_texto), "%s (registro 0x%02X)", paso, s_reg_fallido);
  s_error = s_error_texto;
  return false;
}

// Espera a que los bits de mascara del registro reg se pongan a 0 (los borra el chip).
// Una lectura fallida no corta la espera: tras DEV_RESET el chip puede no contestar
// un momento. Si se agota el tiempo, respondio dice si la última lectura llegó.
static bool esperar_bits_a_cero(uint8_t reg, uint8_t mascara, unsigned long espera_ms,
                                bool &respondio) {
  const unsigned long inicio = millis();
  for (;;) {
    uint8_t valor;
    respondio = leer(reg, valor);
    if (respondio && (valor & mascara) == 0) return true;
    if (millis() - inicio > espera_ms) return false;
    delay(5);
  }
}

// Configuración común de los dos modos LRA (todo menos CONTROL3 y OD_CLAMP).
// [[maybe_unused]]: según HAPTICA_MODO, algunas de estas funciones no se usan.
[[maybe_unused]] static bool configurar_lra() {
  return escribir(HAPTICA_REG_FEEDBACK, HAPTICA_LRA_FEEDBACK) &&   // primero: decide LRA/ERM
         escribir(HAPTICA_REG_RATED_VOLTAGE, HAPTICA_LRA_RATED_VOLTAGE) &&
         escribir(HAPTICA_REG_CONTROL1, HAPTICA_LRA_CONTROL1) &&
         escribir(HAPTICA_REG_CONTROL2, HAPTICA_LRA_CONTROL2) &&
         escribir(HAPTICA_REG_CONTROL4, HAPTICA_LRA_CONTROL4) &&
         escribir(HAPTICA_REG_OL_LRA_PERIOD, HAPTICA_LRA_OL_PERIOD) &&
         escribir(HAPTICA_REG_LIBRARY, HAPTICA_LIBRERIA_LRA);
}

[[maybe_unused]] static bool configurar_lra_lazo_abierto() {
  return escribir(HAPTICA_REG_OD_CLAMP, HAPTICA_LRA_OD_CLAMP_LAZO_ABIERTO) &&
         escribir(HAPTICA_REG_CONTROL3, HAPTICA_LRA_CONTROL3_LAZO_ABIERTO);
}

// Autocalibración ("Auto Calibration Procedure"): con los parámetros ya escritos,
// MODE = 7, GO = 1, esperar a que GO vuelva a 0 y mirar DIAG_RESULT. Si el chip
// la da por buena, deja sus resultados en A_CAL_COMP, A_CAL_BEMF y BEMF_GAIN.
// Devuelve false solo si falla el I2C; un fallo de calibración queda en s_calibracion.
[[maybe_unused]] static bool calibrar() {
  s_calibracion.hecha = true;
  if (!escribir(HAPTICA_REG_MODE, HAPTICA_MODE_AUTOCAL)) return false;
  if (!escribir(HAPTICA_REG_GO, 1)) return false;
  bool respondio;
  const bool termino = esperar_bits_a_cero(HAPTICA_REG_GO, 0x01, HAPTICA_ESPERA_AUTOCAL_MS,
                                           respondio);
  if (!termino) escribir(HAPTICA_REG_GO, 0);   // no terminó a tiempo: la cancelamos

  uint8_t estado = 0, comp = 0, bemf = 0, feedback = 0;
  // DIAG_RESULT se borra al leerlo: lo leemos una sola vez, con GO ya a 0.
  if (!leer(HAPTICA_REG_STATUS, estado) ||
      !leer(HAPTICA_REG_A_CAL_COMP, comp) ||
      !leer(HAPTICA_REG_A_CAL_BEMF, bemf) ||
      !leer(HAPTICA_REG_FEEDBACK, feedback)) {
    return false;
  }
  s_calibracion.ok = termino && (estado & HAPTICA_STATUS_DIAG) == 0;
  s_calibracion.comp = comp;
  s_calibracion.bemf = bemf;
  s_calibracion.bemf_gain = feedback & 0x03;

  // Volvemos al disparo interno, que es el que usan haptica_clic() y haptica_doble().
  return escribir(HAPTICA_REG_MODE, HAPTICA_MODE_INTERNO);
}

// Si falla, deja en s_error el paso y el registro.
static bool configurar() {
#if HAPTICA_MODO == HAPTICA_MODO_LRA_CALIBRADO
  if (!configurar_lra() ||
      !escribir(HAPTICA_REG_OD_CLAMP, HAPTICA_LRA_OD_CLAMP_LAZO_CERRADO) ||
      !escribir(HAPTICA_REG_CONTROL3, HAPTICA_LRA_CONTROL3_LAZO_CERRADO)) {
    return fallo_en_registro("configuración");
  }
  if (!calibrar()) return fallo_en_registro("autocalibración (I2C)");
  if (s_calibracion.ok) {
    s_modo_nombre = "LRA calibrado";
    return true;
  }
  // Sin una calibración válida, el lazo cerrado no sabe qué nivel de BEMF esperar
  // y puede vibrar mal o nada. Pasamos a lazo abierto LRA: no depende de la
  // calibración y sigue moviendo el motor cerca de su resonancia.
  s_modo_nombre = "LRA lazo abierto (falló la calibración)";
  return configurar_lra_lazo_abierto() || fallo_en_registro("configuración");
#elif HAPTICA_MODO == HAPTICA_MODO_LRA_LAZO_ABIERTO
  s_modo_nombre = "LRA lazo abierto";
  return (configurar_lra() && configurar_lra_lazo_abierto()) || fallo_en_registro("configuración");
#elif HAPTICA_MODO == HAPTICA_MODO_ERM_DEMO
  // Lo que hacen las demos: tras el reinicio, FEEDBACK (0x36) ya trae N_ERM_LRA = 0
  // (ERM) y CONTROL3 (0xA0) ERM_OPEN_LOOP = 1; RATED_VOLTAGE y OD_CLAMP, los de fábrica.
  // Los escribimos igualmente para que quede claro qué se usa.
  s_modo_nombre = "ERM lazo abierto (demo)";
  return (escribir(HAPTICA_REG_FEEDBACK, 0x36) &&
          escribir(HAPTICA_REG_CONTROL3, 0xA0) &&
          escribir(HAPTICA_REG_LIBRARY, HAPTICA_LIBRERIA_ERM_A)) ||
         fallo_en_registro("configuración");
#else
#error "HAPTICA_MODO no válido"
#endif
}

bool haptica_iniciar() {
  s_lista = false;
  s_id = 0;
  s_status = 0;
  s_error = "";
  s_calibracion = HapticaCalibracion{};
  s_efecto_cargado = 0;
  s_en_reposo = false;   // el reinicio de abajo deja MODE con el disparo interno
  if (!bus_i2c_iniciar()) {
    s_error = "bus I2C no arrancó";
    return false;
  }

  // ¿Hay un DRV2605 al otro lado? DEVICE_ID está en los bits 7-5 de STATUS.
  // Valores del datasheet (tabla 4, "Status Register Field Descriptions"):
  //   3 = DRV2605, 4 = DRV2604, 6 = DRV2604L, 7 = DRV2605L.
  // Los DRV2604 no traen la biblioteca de efectos en ROM (solo RAM), y este driver
  // usa la ROM: aceptamos solo 3 y 7.
  uint8_t estado;
  if (!leer(HAPTICA_REG_STATUS, estado)) {
    s_error = "STATUS sin respuesta en 0x5A";
    return false;
  }
  s_id = estado >> 5;
  if (s_id != 7 && s_id != 3) {
    s_error = "DEVICE_ID inesperado";
    return false;
  }

  // Reinicio por software: todos los registros vuelven a su valor de fábrica, así
  // partimos de un estado conocido aunque el chip venga de otro firmware.
  // DEV_RESET se borra solo cuando ha terminado.
  if (!escribir(HAPTICA_REG_MODE, HAPTICA_MODE_DEV_RESET)) {
    s_error = "escritura de DEV_RESET";
    return false;
  }
  delay(HAPTICA_PAUSA_TRAS_RESET_MS);
  bool respondio;
  if (!esperar_bits_a_cero(HAPTICA_REG_MODE, HAPTICA_MODE_DEV_RESET, HAPTICA_ESPERA_RESET_MS,
                           respondio)) {
    s_error = respondio ? "el reinicio no terminó (DEV_RESET sigue a 1)"
                        : "el reinicio no terminó (MODE sin respuesta)";
    return false;
  }
  // Tras el reinicio el chip está en STANDBY: lo sacamos, con disparo interno.
  if (!escribir(HAPTICA_REG_MODE, HAPTICA_MODE_INTERNO)) {
    s_error = "salir de standby";
    return false;
  }

  if (!configurar()) return false;   // configurar() ya deja el motivo en s_error
  s_lista = true;
  return true;
}

const char *haptica_error() {
  return s_error;
}

// DRV2605 en 0x5A con su DEVICE_ID (7 = DRV2605L, 3 = DRV2605; 0 si no se leyó), el modo, el
// último STATUS y, si se calibró, el resultado de la autocalibración.
void haptica_describir(char *texto, size_t tam) {
  int n = snprintf(texto, tam, "DRV2605 en 0x%02X, id %u, modo %s, STATUS 0x%02X",
                   HAPTICA_DIRECCION_I2C, s_id, s_modo_nombre, s_status);
  if (s_calibracion.hecha && n > 0 && static_cast<size_t>(n) < tam) {
    snprintf(texto + n, tam - n, "; calibración %s (comp 0x%02X, bemf 0x%02X, bemf_gain %u)",
             s_calibracion.ok ? "ok" : "fallo", s_calibracion.comp, s_calibracion.bemf,
             s_calibracion.bemf_gain);
  }
}

// Saca el chip de STANDBY (si estaba) con el disparo interno. false si el I2C falla:
// entonces sigue en reposo y no se puede disparar nada.
static bool despertar() {
  if (!s_en_reposo) return true;
  if (!escribir(HAPTICA_REG_MODE, HAPTICA_MODE_INTERNO)) return false;
  s_en_reposo = false;
  return true;
}

// Carga la secuencia (n bytes, acabada en 0) si no es la que ya está (cargada la
// identifica) y la dispara. Si el chip está en reposo (p. ej. un aviso de la batería con
// la pantalla apagada), primero lo despierta: en STANDBY, GO no hace nada. Después,
// haptica_atender() lo vuelve a dormir cuando acabe, si el reposo sigue pedido.
static void reproducir_secuencia(uint8_t cargada, const uint8_t *secuencia, size_t n) {
  if (!despertar()) return;
  if (cargada != s_efecto_cargado) {
    // GO = 0 corta el efecto en curso antes de cambiar la secuencia.
    if (!escribir(HAPTICA_REG_GO, 0) ||
        !bus_i2c_escribir(HAPTICA_DIRECCION_I2C, HAPTICA_REG_WAVESEQ1, secuencia, n)) {
      s_efecto_cargado = 0;   // no sabemos qué ha quedado: lo recargamos la próxima vez
      return;
    }
    s_efecto_cargado = cargada;
  }
  escribir(HAPTICA_REG_GO, 1);
}

// Carga el efecto suelto (si no es el que ya está) y lo dispara. La secuencia es
// {efecto, 0}: el 0 marca el final (lo que quede detrás de una alerta no se toca).
static void reproducir(uint8_t efecto) {
  const uint8_t secuencia[2] = {efecto, 0};
  reproducir_secuencia(efecto, secuencia, sizeof secuencia);
}

void haptica_clic() {
  if (!s_lista) return;
  const unsigned long ahora = millis();
  if (s_hubo_efecto && ahora - s_ultimo_ms < HAPTICA_PAUSA_CLIC_MS) return;
  if (s_hubo_doble && ahora - s_ultimo_doble_ms < HAPTICA_PAUSA_TOPE_MS) return;
  if (s_protegida_sonando(ahora)) return;
  reproducir(HAPTICA_EFECTO_CLIC);
  s_hubo_efecto = true;
  s_ultimo_ms = ahora;
}

void haptica_doble() {
  if (!s_lista) return;
  const unsigned long ahora = millis();
  if (s_hubo_doble && ahora - s_ultimo_doble_ms < HAPTICA_PAUSA_TOPE_MS) return;
  if (s_protegida_sonando(ahora)) return;
  reproducir(HAPTICA_EFECTO_DOBLE);
  s_hubo_doble = true;
  s_ultimo_doble_ms = ahora;
  s_hubo_efecto = true;
  s_ultimo_ms = ahora;
}

void haptica_larga() {
  if (!s_lista) return;
  const unsigned long ahora = millis();
  if (s_protegida_sonando(ahora)) return;
  reproducir(HAPTICA_EFECTO_LARGA);
  s_proteger(ahora, HAPTICA_PAUSA_LARGA_MS);
  s_hubo_efecto = true;
  s_ultimo_ms = ahora;
}

void haptica_alerta() {
  if (!s_lista) return;
  const unsigned long ahora = millis();
  // Otra alerta seguida no la vuelve a empezar; cualquier otra cosa, sí la corta ella.
  if (s_protegida_sonando(ahora) && s_protegida_ms == HAPTICA_PAUSA_ALERTA_MS) return;
  reproducir_secuencia(HAPTICA_CARGADA_ALERTA, s_secuencia_alerta, sizeof s_secuencia_alerta);
  s_proteger(ahora, HAPTICA_PAUSA_ALERTA_MS);
  s_hubo_efecto = true;
  s_ultimo_ms = ahora;
}

// Lo que puede durar un clic o un doble toque de la ROM (los dos, bastante menos): no
// hay un registro que diga cuánto, así que se deja margen. Las largas y la alerta ya
// llevan su duración (s_protegida_sonando()).
#define HAPTICA_DURACION_SUELTO_MS 300
// Si escribir STANDBY falla (I2C), se reintenta tras esta pausa, no en cada vuelta.
#define HAPTICA_REINTENTO_REPOSO_MS 1000

// true mientras el motor puede estar sonando (o su último efecto acaba de empezar).
static bool s_sonando(unsigned long ahora) {
  return s_protegida_sonando(ahora) ||
         (s_hubo_efecto && ahora - s_ultimo_ms < HAPTICA_DURACION_SUELTO_MS);
}

void haptica_reposo(bool reposo) {
  s_reposo_pedido = reposo;
  s_hubo_fallo_reposo = false;
  // Al encender se despierta ya, no con el primer clic: así ese clic sale como siempre.
  // Si falla, lo reintentará reproducir_secuencia().
  if (!reposo && s_lista) despertar();
}

void haptica_atender() {
  if (!s_lista || !s_reposo_pedido || s_en_reposo) return;
  const unsigned long ahora = millis();
  if (s_sonando(ahora)) return;
  if (s_hubo_fallo_reposo && ahora - s_fallo_reposo_ms < HAPTICA_REINTENTO_REPOSO_MS) return;
  if (escribir(HAPTICA_REG_MODE, HAPTICA_MODE_STANDBY)) {
    s_en_reposo = true;
    s_hubo_fallo_reposo = false;
  } else {
    s_hubo_fallo_reposo = true;
    s_fallo_reposo_ms = ahora;
  }
}

bool haptica_ocupada() {
  return s_lista && s_sonando(millis());
}

bool haptica_en_reposo() {
  return s_en_reposo;
}

#endif  // PLACA_S3
