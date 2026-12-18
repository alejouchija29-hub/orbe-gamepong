// sonido_config.h — Configuración de audio, validación de WAV PCM y decodificador Base64.
// Sin dependencias de Arduino, ESP-IDF ni LVGL: se prueba directamente en el PC.

#pragma once

#include <stddef.h>
#include <stdint.h>

enum class SonidoId : uint8_t {
  DialClic = 0,
  MagicDano = 1,
  MagicCura = 2,
  YugiohBajar = 3,
  YugiohCero = 4,
  MonedaDado = 5,
};

constexpr int SONIDOS_TOTAL = 6;
constexpr size_t SONIDO_WAV_MAX = 131072;   // 128 KB máx. por sonido personalizado en LittleFS

// Devuelve el identificador corto ("dial_clic", "magic_dano", ...) o nullptr si está fuera de rango.
const char *sonido_slug(SonidoId id);
bool sonido_por_slug(const char *s, SonidoId &id);

// Ruta del WAV personalizado dentro de LittleFS ("/sonidos/<slug>.wav" o ".tmp").
bool sonido_ruta_wav(SonidoId id, bool temporal, char *ruta, size_t tam);

struct ConfigSonido {
  uint8_t volumen = 2;     // 0 = SILENCIO, 1 = BAJO, 2 = MEDIO, 3 = ALTO
  bool clic_dial = true;   // sonido breve al girar la rueda

  bool operator==(const ConfigSonido &) const = default;
};

// Serialización compacta de 4 bytes para NVS ("sonido_gp").
void sonido_config_serializar(const ConfigSonido &c, uint8_t (&out)[4]);
bool sonido_config_deserializar(const uint8_t *in, size_t n, ConfigSonido &c);
ConfigSonido sonido_config_normalizada(ConfigSonido c);

const char *sonido_volumen_texto(uint8_t vol, bool ingles = false);

struct WavInfo {
  bool valido = false;
  uint32_t sample_rate = 0;
  uint8_t canales = 0;
  const int16_t *muestras = nullptr;
  size_t n_frames = 0;
};

// Valida y localiza los datos PCM de un archivo RIFF/WAVE en memoria (16-bit signed, 1 o 2 canales, 8..48 kHz).
WavInfo sonido_leer_wav(const uint8_t *datos, size_t n);

// Decodifica b64[0..len) a out[0..cap) ignorando espacios/saltos de línea.
bool sonido_base64_decodificar(const char *b64, size_t len, uint8_t *out, size_t cap,
                               size_t &escritos);
