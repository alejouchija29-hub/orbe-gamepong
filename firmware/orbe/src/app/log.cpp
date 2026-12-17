// log.cpp — Ver log.h.

#include "log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace {

// Un registro: [bytes del registro][nivel][área]['\0'][texto]['\0'], pegado al siguiente, con el
// final del búfer dando la vuelta al principio.
constexpr size_t CABECERA = 2;

char *s_buf = nullptr;
size_t s_tam = 0;
size_t s_inicio = 0;     // dónde empieza el más viejo
size_t s_usados = 0;     // bytes ocupados
uint32_t s_primera = 0;  // número del más viejo
uint32_t s_siguiente = 0;

uint8_t byte_en(size_t i) { return static_cast<uint8_t>(s_buf[i % s_tam]); }

// Quita el registro más viejo.
void quitar_primero() {
  const size_t n = byte_en(s_inicio);
  s_inicio = (s_inicio + n) % s_tam;
  s_usados -= n;
  s_primera++;
  if (s_usados == 0) s_inicio = 0;
}

// Los bytes que tiene que ocupar un texto que se cortó en n: sin partir un carácter UTF-8.
size_t corte_utf8(const char *t, size_t n) {
  size_t i = n;
  while (i > 0 && (static_cast<uint8_t>(t[i - 1]) & 0xC0) == 0x80) i--;   // hasta su primer byte
  if (i == 0) return 0;
  const uint8_t lider = static_cast<uint8_t>(t[i - 1]);
  const size_t largo = lider >= 0xF0 ? 4 : lider >= 0xE0 ? 3 : lider >= 0xC0 ? 2 : 1;
  return i - 1 + largo <= n ? n : i - 1;   // entero, o se queda antes del primer byte
}

void guardar(NivelLog nivel, const char *area, const char *texto, size_t n_texto) {
  size_t n_area = strlen(area);
  if (n_area > LOG_AREA_MAX) n_area = LOG_AREA_MAX;
  const size_t total = CABECERA + n_area + 1 + n_texto + 1;
  if (s_buf == nullptr || total > s_tam || total > 255) return;
  while (s_tam - s_usados < total) quitar_primero();
  size_t i = (s_inicio + s_usados) % s_tam;
  auto poner = [&](uint8_t b) {
    s_buf[i] = static_cast<char>(b);
    i = (i + 1) % s_tam;
  };
  poner(static_cast<uint8_t>(total));
  poner(static_cast<uint8_t>(nivel));
  for (size_t k = 0; k < n_area; k++) poner(static_cast<uint8_t>(area[k]));
  poner(0);
  for (size_t k = 0; k < n_texto; k++) poner(static_cast<uint8_t>(texto[k]));
  poner(0);
  s_usados += total;
  s_siguiente++;
}

void escribir_va(NivelLog nivel, const char *area, const char *fmt, va_list ap) {
  char texto[LOG_TEXTO_MAX + 1];
  const int k = vsnprintf(texto, sizeof texto, fmt, ap);
  size_t n = k < 0 ? 0 : static_cast<size_t>(k);
  if (n > LOG_TEXTO_MAX) n = corte_utf8(texto, LOG_TEXTO_MAX);
  while (n > 0 && (texto[n - 1] == '\n' || texto[n - 1] == '\r')) n--;
  texto[n] = '\0';
  guardar(nivel, area != nullptr ? area : "", texto, n);
}

}  // namespace

const char *log_nivel_nombre(NivelLog n) {
  switch (n) {
    case NivelLog::Info: return "info";
    case NivelLog::Aviso: return "warn";
    case NivelLog::Error: return "error";
  }
  return "info";
}

void log_iniciar(char *bufer, size_t tam) {
  s_buf = bufer;
  s_tam = bufer != nullptr ? tam : 0;
  s_inicio = 0;
  s_usados = 0;
  s_primera = 0;
  s_siguiente = 0;
}

void log_escribir(NivelLog n, const char *area, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  escribir_va(n, area, fmt, ap);
  va_end(ap);
}

void log_info(const char *area, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  escribir_va(NivelLog::Info, area, fmt, ap);
  va_end(ap);
}

void log_warn(const char *area, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  escribir_va(NivelLog::Aviso, area, fmt, ap);
  va_end(ap);
}

void log_error(const char *area, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  escribir_va(NivelLog::Error, area, fmt, ap);
  va_end(ap);
}

uint32_t log_primera() { return s_primera; }
uint32_t log_siguiente() { return s_siguiente; }

bool log_leer(uint32_t desde, LineaLog &l) {
  if (s_buf == nullptr || s_usados == 0 || desde >= s_siguiente) return false;
  size_t i = s_inicio;
  uint32_t num = s_primera;
  while (num < desde) {   // salta los que ya se leyeron
    i = (i + byte_en(i)) % s_tam;
    num++;
  }
  const size_t n = byte_en(i);
  l = LineaLog{};
  l.num = num;
  l.nivel = static_cast<NivelLog>(byte_en(i + 1));
  size_t k = i + CABECERA;
  size_t a = 0;
  while (byte_en(k) != 0 && a < LOG_AREA_MAX) l.area[a++] = static_cast<char>(byte_en(k++));
  while (byte_en(k) != 0) k++;   // por si el área era más larga (no pasa: se corta al guardar)
  k++;
  size_t t = 0;
  while (k < i + n - 1 && t < LOG_TEXTO_MAX) l.texto[t++] = static_cast<char>(byte_en(k++));
  return true;
}

void log_vaciar() {
  s_inicio = 0;
  s_usados = 0;
  s_primera = 0;
  s_siguiente = 0;
}
