// log.h — Las líneas de depuración de la placa (paso 76): una función común en lugar de
// Serial.printf. No salen solas por el USB (el canal es solo del protocolo, app/protocolo): se
// guardan en un búfer circular y las manda como notificaciones log.event {area, level, text} el
// protocolo, desde log.start hasta log.stop (docs/protocol.md, «Logs»). Lo guardado también se
// manda al hacer log.start: no se pierden las del arranque.
//
// Cómo se escribe una línea (docs/development.md, «Logging»):
//   log_info("historial", "reanuda %08lu (%d eventos)", n, eventos);
// - area: una palabra en minúsculas (el módulo o la cosa de la que se habla: «guardado»,
//   «juego», «lvgl»…), de hasta LOG_AREA_MAX bytes; el texto, sin área delante ni salto de línea
//   detrás, de hasta LOG_TEXTO_MAX bytes (lo que pase se corta en un límite de carácter UTF-8).
// - log_info para lo que ha pasado, log_warn para lo que no debería pasar pero se sigue, log_error
//   para lo que falla.
// - Solo desde loop() y setup() (el búfer no está protegido): nunca desde una ISR, un esp_timer o
//   un callback de otra tarea.
//
// El búfer lo da quien lo tenga (log_iniciar(): en la placa, 4 KB de la PSRAM; sin él, nada se
// guarda y log.start no manda nada). Una línea guardada ocupa 3 bytes más su área y su texto; al
// faltar sitio se pierden las más viejas. Cada línea lleva un número (desde 0, crece de uno en
// uno): el protocolo se acuerda del siguiente que le toca mandar.
//
// No depende de Arduino: se prueba en el PC (pruebas/prueba_log.cpp).

#pragma once

#include <stddef.h>
#include <stdint.h>

enum class NivelLog : uint8_t { Info, Aviso, Error };
// "info", "warn" o "error": el "level" de log.event.
const char *log_nivel_nombre(NivelLog n);

constexpr size_t LOG_BUFER_TAM = 4096;   // lo que pide el .ino para el búfer
constexpr size_t LOG_AREA_MAX = 15;      // bytes del área, sin su '\0'
constexpr size_t LOG_TEXTO_MAX = 160;    // bytes del texto, sin su '\0'

// Usa bufer (tam bytes, que tienen que vivir siempre) para guardar las líneas; borra lo que
// hubiera. Con nullptr o menos de lo que cabe una línea, no se guarda nada.
void log_iniciar(char *bufer, size_t tam);

// Escribe una línea. area y texto en UTF-8; la T de las dos, cortada si pasa de su máximo.
void log_escribir(NivelLog n, const char *area, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
void log_info(const char *area, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void log_warn(const char *area, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void log_error(const char *area, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

struct LineaLog {
  uint32_t num = 0;
  NivelLog nivel = NivelLog::Info;
  char area[LOG_AREA_MAX + 1] = {};
  char texto[LOG_TEXTO_MAX + 1] = {};
};

// El número de la línea más vieja que queda y el que tendrá la siguiente que se escriba (iguales
// si no hay ninguna).
uint32_t log_primera();
uint32_t log_siguiente();

// La primera línea guardada con número >= desde (si desde es de una que ya se perdió, la más
// vieja que queda); false si no hay ninguna. Quien la lee sigue con l.num + 1.
bool log_leer(uint32_t desde, LineaLog &l);

// Vacía el búfer y empieza otra vez en el 0 (las pruebas).
void log_vaciar();
