// sonido_config.cpp — Configuración de audio, validación RIFF/WAV y Base64 sin dependencias externas.

#include "sonido_config.h"

#include <stdio.h>
#include <string.h>

namespace {

constexpr uint8_t MAGIC_SONIDO = 0x53;   // 'S'
constexpr uint8_t VERSION_SONIDO = 1;

const char *const SLUGS[SONIDOS_TOTAL] = {
    "dial_clic",
    "magic_dano",
    "magic_cura",
    "yugioh_bajar",
    "yugioh_cero",
    "moneda_dado",
};

inline uint16_t leer_u16_le(const uint8_t *p) {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t leer_u32_le(const uint8_t *p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
         (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

int b64_valor(unsigned char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return 26 + (c - 'a');
  if (c >= '0' && c <= '9') return 52 + (c - '0');
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

}  // namespace

const char *sonido_slug(SonidoId id) {
  const int idx = static_cast<int>(id);
  if (idx < 0 || idx >= SONIDOS_TOTAL) return nullptr;
  return SLUGS[idx];
}

bool sonido_por_slug(const char *s, SonidoId &id) {
  if (s == nullptr) return false;
  for (int i = 0; i < SONIDOS_TOTAL; i++) {
    if (strcmp(s, SLUGS[i]) == 0) {
      id = static_cast<SonidoId>(i);
      return true;
    }
  }
  return false;
}

bool sonido_ruta_wav(SonidoId id, bool temporal, char *ruta, size_t tam) {
  const char *slug = sonido_slug(id);
  if (slug == nullptr || ruta == nullptr || tam == 0) return false;
  const int n = snprintf(ruta, tam, "/sonidos/%s.%s", slug, temporal ? "tmp" : "wav");
  return n > 0 && static_cast<size_t>(n) < tam;
}

ConfigSonido sonido_config_normalizada(ConfigSonido c) {
  if (c.volumen > 3) c.volumen = 3;
  return c;
}

void sonido_config_serializar(const ConfigSonido &c, uint8_t (&out)[4]) {
  const ConfigSonido norm = sonido_config_normalizada(c);
  out[0] = MAGIC_SONIDO;
  out[1] = VERSION_SONIDO;
  out[2] = norm.volumen;
  out[3] = norm.clic_dial ? 1u : 0u;
}

bool sonido_config_deserializar(const uint8_t *in, size_t n, ConfigSonido &c) {
  if (in == nullptr || n < 4) return false;
  if (in[0] != MAGIC_SONIDO || in[1] != VERSION_SONIDO) return false;
  ConfigSonido res;
  res.volumen = in[2] <= 3 ? in[2] : 3;
  res.clic_dial = in[3] != 0;
  c = res;
  return true;
}

const char *sonido_volumen_texto(uint8_t vol, bool ingles) {
  switch (vol) {
    case 0: return ingles ? "MUTE" : "SILENCIO";
    case 1: return ingles ? "LOW" : "BAJO";
    case 2: return ingles ? "MED" : "MEDIO";
    default: return ingles ? "HIGH" : "ALTO";
  }
}

WavInfo sonido_leer_wav(const uint8_t *datos, size_t n) {
  WavInfo info;
  if (datos == nullptr || n < 44) return info;
  if (memcmp(datos, "RIFF", 4) != 0 || memcmp(datos + 8, "WAVE", 4) != 0) return info;

  bool vio_fmt = false;
  uint16_t audio_fmt = 0;
  uint16_t canales = 0;
  uint32_t sr = 0;
  uint16_t bits = 0;
  const uint8_t *pcm_ptr = nullptr;
  uint32_t pcm_bytes = 0;

  size_t off = 12;
  while (off + 8 <= n) {
    const uint8_t *hdr = datos + off;
    const uint32_t csize = leer_u32_le(hdr + 4);
    if (csize > n - (off + 8)) return WavInfo{};

    if (memcmp(hdr, "fmt ", 4) == 0) {
      if (csize < 16) return WavInfo{};
      const uint8_t *fmt = hdr + 8;
      audio_fmt = leer_u16_le(fmt + 0);
      canales = leer_u16_le(fmt + 2);
      sr = leer_u32_le(fmt + 4);
      bits = leer_u16_le(fmt + 14);
      if (audio_fmt != 1 || (canales != 1 && canales != 2) || bits != 16 ||
          sr < 8000u || sr > 48000u) {
        return WavInfo{};
      }
      vio_fmt = true;
    } else if (memcmp(hdr, "data", 4) == 0 && pcm_ptr == nullptr) {
      pcm_ptr = hdr + 8;
      pcm_bytes = csize;
    }

    const size_t paso = 8 + static_cast<size_t>(csize) + (csize & 1u);
    if (paso > n - off) break;
    off += paso;
  }

  if (!vio_fmt || pcm_ptr == nullptr) return info;
  const size_t frame_bytes = static_cast<size_t>(canales) * 2u;
  const size_t frames = pcm_bytes / frame_bytes;
  if (frames == 0) return info;

  info.valido = true;
  info.sample_rate = sr;
  info.canales = static_cast<uint8_t>(canales);
  info.muestras = reinterpret_cast<const int16_t *>(pcm_ptr);
  info.n_frames = frames;
  return info;
}

bool sonido_base64_decodificar(const char *b64, size_t len, uint8_t *out, size_t cap,
                               size_t &escritos) {
  escritos = 0;
  if (b64 == nullptr || out == nullptr) return false;

  uint32_t acc = 0;
  int bits = 0;
  int pads = 0;
  for (size_t i = 0; i < len; i++) {
    const unsigned char c = static_cast<unsigned char>(b64[i]);
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
    if (c == '=') {
      pads++;
      if (pads > 2) return false;
      continue;
    }
    if (pads > 0) return false;
    const int v = b64_valor(c);
    if (v < 0) return false;
    acc = (acc << 6) | static_cast<uint32_t>(v);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (escritos >= cap) return false;
      out[escritos++] = static_cast<uint8_t>((acc >> bits) & 0xFFu);
    }
  }
  return bits == pads * 2;
}
