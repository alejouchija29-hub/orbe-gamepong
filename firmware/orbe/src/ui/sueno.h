// sueno.h — Cuándo puede dormir la placa (light sleep, paso 43), sin Arduino ni ESP-IDF:
// se prueba en el PC (pruebas/prueba_sueno.cpp). Aquí solo se decide; dormir de verdad
// (esp_light_sleep_start() y cómo despertar) es cosa del .ino y de hw/.
//
// Por qué tantas condiciones: dormida, la CPU se para (ni loop(), ni LVGL, ni el
// Serial). Así que solo se duerme cuando nadie lo puede notar:
// - con la pantalla apagada (Inactividad en Apagada) y desde hace SUENO_TRAS_APAGAR_MS:
//   quien acaba de dejar la placa a menudo la vuelve a coger enseguida;
// - sin nada a medias: un guardado de la partida por escribir, una Espera (el fin, su
//   bloqueo, el cambio acumulado), la animación de la tirada o una vibración;
// - sin nadie enlazado por Bluetooth (paso 77: aceptado o preguntando; un enlace no se puede
//   mantener dormida, y la petición que llegue no se atendería). Y sin enlace, dormida no se
//   anuncia: el sdkconfig precompilado del S3 trae «# CONFIG_BT_CTRL_MODEM_SLEEP is not set» y
//   «# CONFIG_PM_ENABLE is not set», así que el controlador no puede seguir anunciándose en light
//   sleep sin recompilar las librerías del core. El .ino deja de anunciarse al entrar en el ciclo
//   de sueño y vuelve a hacerlo al encender la pantalla (atender_ble(): s_usb_suelto);
// - con la rueda en reposo (las dos líneas en alto): se despierta por nivel, y con una
//   baja despertaría en bucle;
// - en batería, con un % ya calculado y SUENO_SIN_USB_MS sin nada que apunte a USB (ni
//   una lectura por encima de BATERIA_USB_MV, ni los SOF, ni el medidor en otra fuente):
//   con el cable puesto no hace falta ahorrar, y dormida se perdería el Serial. Un
//   puerto flojo baja de 4200 mV sin SOF (sesión 25 del registro): por eso no basta con
//   lo que diga el medidor en ese momento. El arranque cuenta como USB visto (a los
//   SUENO_SIN_USB_MS de encender, como pronto);
// - y, si el último intento lo rechazó el chip, SUENO_REINTENTO_MS después.
//
// Todas las cuentas de tiempo son restas sin signo de millis(): valen también cuando da
// la vuelta (a los ~49 días).

#pragma once

#include <stdint.h>

#include "../app/bateria.h"

// 1 = tiempos cortos para probar el sueño en la placa sin esperar: duerme 5 s después de
// apagarse la pantalla, basta con 20 s sin USB y despierta cada 10 s. Dejarlo siempre en
// 0 (pruebas/ejecutar.sh lo vigila).
#define SUENO_PRUEBA_RAPIDA 0

#if SUENO_PRUEBA_RAPIDA
constexpr uint32_t SUENO_SIN_USB_MS = 20000;
constexpr uint32_t SUENO_TRAS_APAGAR_MS = 5000;
constexpr uint32_t SUENO_DESPERTAR_MS = 10000;
#else
constexpr uint32_t SUENO_SIN_USB_MS = 300000;      // 5 min sin nada que apunte a USB
constexpr uint32_t SUENO_TRAS_APAGAR_MS = 30000;   // 30 s con la pantalla apagada
constexpr uint32_t SUENO_DESPERTAR_MS = 60000;     // dormida, despierta sola cada 1 min
#endif
constexpr uint32_t SUENO_REINTENTO_MS = 1000;      // tras un intento rechazado

// Cada cuánto leer la batería: lo normal, y apagada en batería (dormida casi siempre:
// cada lectura despierta la placa, así que pocas; paso 43.5).
constexpr uint32_t SUENO_BATERIA_NORMAL_MS = 2000;
constexpr uint32_t SUENO_BATERIA_APAGADA_MS = 60000;

// Lo que mira motivo(), tal como está ahora. Lo rellena el .ino en cada vuelta.
struct CondicionesSueno {
  bool listo = false;                  // todo arrancado (pantalla, rueda...)
  bool apagada = false;                // Inactividad en Apagada
  uint32_t apagada_desde_ms = 0;       // millis() al apagarse (vale si apagada)
  bool guardado_pendiente = false;     // GuardadoDiferido con algo por escribir
  bool espera_pendiente = false;       // una Espera o la animación de la tirada
  bool vibrando = false;               // el motor aún suena
  bool bluetooth = false;              // hay un ordenador enlazado por BLE (paso 77)
  bool rueda_en_reposo = false;        // las dos líneas de la rueda en alto
  FuenteBateria fuente = FuenteBateria::Desconocida;   // la del medidor
  bool porcentaje_conocido = false;    // el medidor ya tiene un %
};

// Por qué no duerme (el primero que falla, en el orden de motivo()); Ninguno = puede.
enum class MotivoDespierta {
  Ninguno,
  Luz,             // la pantalla no está apagada
  TrasApagar,      // apagada hace menos de SUENO_TRAS_APAGAR_MS
  Pendiente,       // guardado o espera por acabar
  Bluetooth,       // un ordenador enlazado por BLE (paso 77)
  Vibrando,
  Rueda,           // la rueda no está en reposo
  Usb,             // USB ahora o hace menos de SUENO_SIN_USB_MS (o fuente sin decidir)
  SinPorcentaje,   // en batería, pero sin % todavía
  Reintento,       // el último intento se rechazó hace menos de SUENO_REINTENTO_MS
  NoListo,         // aún arrancando
};

// Nombre para el Serial, en ASCII: "NINGUNO", "LUZ", "TRAS_APAGAR"...
const char *sueno_motivo_nombre(MotivoDespierta m);

// Cada cuánto leer la batería: SUENO_BATERIA_APAGADA_MS solo con la pantalla apagada y
// en batería; si no, SUENO_BATERIA_NORMAL_MS.
uint32_t sueno_intervalo_bateria(bool apagada, FuenteBateria fuente);

class Sueno {
public:
  // Cada lectura de la batería (mv, si hay un ordenador por USB y la fuente que ha
  // decidido el medidor). Apunta que se ha visto USB si algo apunta a él.
  void lectura(uint32_t ahora, uint32_t mv, bool datos_usb, FuenteBateria fuente);

  // Por qué no puede dormir ahora; Ninguno si puede.
  MotivoDespierta motivo(const CondicionesSueno &c, uint32_t ahora) const;

  // Si el bus I2C (táctil y háptica) puede quedarse sin atender mientras duerme: solo
  // con la pantalla apagada y en batería.
  static bool bus_puede_quedar_suelto(const CondicionesSueno &c);

  // Tras un intento de dormir, al volver: ahora (millis() al despertar), si ha
  // despertado por la rueda (si no, por tiempo), si el chip lo ha rechazado (no ha
  // llegado a dormir: no cuenta como vez, y no se reintenta hasta SUENO_REINTENTO_MS) y
  // cuánto ha dormido en ms.
  void dormida(uint32_t ahora, bool por_rueda, bool rechazado, uint32_t ms);

  // Para el Serial.
  uint32_t veces() const { return veces_; }
  uint32_t por_rueda() const { return por_rueda_; }
  uint32_t por_tiempo() const { return por_tiempo_; }
  uint32_t rechazos() const { return rechazos_; }
  uint64_t ms_dormida() const { return ms_dormida_; }   // en 64 bits: más de 49 días
  uint32_t usb_visto_ms() const { return usb_visto_ms_; }
  uint32_t ultima_ms() const { return ultima_ms_; }      // la última vuelta de dormir

private:
  uint32_t usb_visto_ms_ = 0;   // 0: el arranque cuenta como USB visto
  bool rechazo_pendiente_ = false;
  uint32_t rechazo_ms_ = 0;
  uint32_t ultima_ms_ = 0;
  uint32_t veces_ = 0;
  uint32_t por_rueda_ = 0;
  uint32_t por_tiempo_ = 0;
  uint32_t rechazos_ = 0;
  uint64_t ms_dormida_ = 0;
};
