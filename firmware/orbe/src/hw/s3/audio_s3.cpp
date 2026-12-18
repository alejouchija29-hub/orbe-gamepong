// audio_s3.cpp — Reproductor I2S para PCM5100A en ESP32-S3 (altavoz interno y salida 3,5 mm).
// Mezcla/remuestrea a 48 kHz estéreo 32 bits en segundo plano usando la PSRAM para los WAV
// personalizados de LittleFS (/sonidos/<slug>.wav) y sonriendo sin ruido con PIN_DAC_MUTE.

#include "../placa.h"
#if PLACA_S3

#include "../audio.h"

#include <Arduino.h>
#include <ESP_I2S.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <string.h>

#include "../../app/log.h"
#include "../../recursos/sonidos/sonidos_base.h"
#include "../almacen_juegos.h"
#include "../psram.h"

#if defined(PLACA_TIENE_AUDIO) && PLACA_TIENE_AUDIO

namespace {

struct RanuraSonido {
  uint8_t *buf_psram = nullptr;
  WavInfo custom;
  bool es_custom = false;
};

struct FuenteActiva {
  const int16_t *muestras = nullptr;
  size_t n_frames = 0;
  uint32_t sample_rate = 16000;
  uint8_t canales = 1;
};

constexpr uint32_t I2S_SAMPLE_RATE = 48000;
constexpr int CHUNK_FRAMES = 240;   // 5 ms a 48 kHz

RanuraSonido s_ranuras[SONIDOS_TOTAL];
SemaphoreHandle_t s_mutex = nullptr;
TaskHandle_t s_tarea = nullptr;
I2SClass s_i2s;
bool s_listo = false;

ConfigSonido s_cfg;
volatile int s_pedido_id = -1;
volatile uint32_t s_generacion = 0;
volatile bool s_ocupado = false;
volatile int s_sonando_id = -1;

uint8_t ganancia_q8(uint8_t vol) {
  switch (vol) {
    case 0: return 0;
    case 1: return 72;    // ~28 %
    case 2: return 158;   // ~62 %
    default: return 240;  // ~94 %
  }
}

void cargar_desde_fs(int idx) {
  const SonidoId id = static_cast<SonidoId>(idx);
  char ruta[48];
  if (!sonido_ruta_wav(id, false, ruta, sizeof ruta)) return;
  size_t bytes = 0;
  if (!juegos_fs_tam(ruta, bytes) || bytes < 44 || bytes > SONIDO_WAV_MAX) return;
  uint8_t *buf = static_cast<uint8_t *>(psram_pedir(bytes));
  if (buf == nullptr) {
    log_warn("audio", "sin PSRAM para %s (%u B)", ruta, (unsigned)bytes);
    return;
  }
  size_t leidos = 0;
  if (juegos_fs_leer(ruta, reinterpret_cast<char *>(buf), bytes, leidos) != LecturaJuego::Bien ||
      leidos != bytes) {
    psram_soltar(buf);
    return;
  }
  const WavInfo w = sonido_leer_wav(buf, leidos);
  if (!w.valido) {
    psram_soltar(buf);
    log_warn("audio", "%s WAV no valido: se ignora", ruta);
    return;
  }
  s_ranuras[idx].buf_psram = buf;
  s_ranuras[idx].custom = w;
  s_ranuras[idx].es_custom = true;
}

FuenteActiva obtener_fuente_bloqueado(int idx) {
  FuenteActiva f;
  if (idx < 0 || idx >= SONIDOS_TOTAL) return f;
  if (s_ranuras[idx].es_custom && s_ranuras[idx].custom.valido) {
    f.muestras = s_ranuras[idx].custom.muestras;
    f.n_frames = s_ranuras[idx].custom.n_frames;
    f.sample_rate = s_ranuras[idx].custom.sample_rate;
    f.canales = s_ranuras[idx].custom.canales;
    return f;
  }
  const MuestraSonidoBase *base = sonido_base_obtener(idx);
  if (base != nullptr) {
    f.muestras = base->muestras;
    f.n_frames = base->n_muestras;
    f.sample_rate = base->sample_rate;
    f.canales = 1;
  }
  return f;
}

void escribir_silencio_ms(int ms) {
  static int32_t ceros[CHUNK_FRAMES * 2] = {};
  const int bloques = (ms + 4) / 5;
  for (int b = 0; b < bloques; b++) {
    s_i2s.write(reinterpret_cast<const uint8_t *>(ceros), sizeof ceros);
  }
}

void reproducir_clip(int idx, uint32_t gen_inicial) {
  static int32_t stereo[CHUNK_FRAMES * 2];
  uint64_t pos_q16 = 0;
  for (;;) {
    if (s_generacion != gen_inicial) break;
    const ConfigSonido cfg = s_cfg;
    if (cfg.volumen == 0) break;
    const int32_t gain = ganancia_q8(cfg.volumen);

    int frames = 0;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    const FuenteActiva f = obtener_fuente_bloqueado(idx);
    if (f.muestras != nullptr && f.n_frames > 0 && f.sample_rate > 0) {
      const uint64_t paso_q16 = (static_cast<uint64_t>(f.sample_rate) << 16) / I2S_SAMPLE_RATE;
      while (frames < CHUNK_FRAMES) {
        const size_t i0 = static_cast<size_t>(pos_q16 >> 16);
        if (i0 >= f.n_frames) break;
        const size_t i1 = (i0 + 1 < f.n_frames) ? (i0 + 1) : i0;
        const int32_t frac = static_cast<int32_t>((pos_q16 & 0xFFFFu) >> 8);
        int32_t s0 = 0;
        int32_t s1 = 0;
        if (f.canales == 2) {
          s0 = (static_cast<int32_t>(f.muestras[i0 * 2]) +
                static_cast<int32_t>(f.muestras[i0 * 2 + 1])) / 2;
          s1 = (static_cast<int32_t>(f.muestras[i1 * 2]) +
                static_cast<int32_t>(f.muestras[i1 * 2 + 1])) / 2;
        } else {
          s0 = static_cast<int32_t>(f.muestras[i0]);
          s1 = static_cast<int32_t>(f.muestras[i1]);
        }
        int32_t val = s0 + (((s1 - s0) * frac) >> 8);
        val = (val * gain) >> 8;
        if (val > 32767) val = 32767;
        if (val < -32767) val = -32767;
        const int32_t out32 = val << 16;
        stereo[frames * 2] = out32;
        stereo[frames * 2 + 1] = out32;
        frames++;
        pos_q16 += paso_q16;
      }
    }
    xSemaphoreGive(s_mutex);

    if (frames == 0) break;
    if (frames < CHUNK_FRAMES) {
      memset(&stereo[frames * 2], 0, static_cast<size_t>((CHUNK_FRAMES - frames) * 2) * sizeof(int32_t));
    }
    s_i2s.write(reinterpret_cast<const uint8_t *>(stereo), static_cast<size_t>(CHUNK_FRAMES) * 8u);
    if (frames < CHUNK_FRAMES) break;
  }
}

void tarea_audio(void *) {
  uint32_t gen_vista = 0;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (gen_vista == s_generacion) continue;

    s_ocupado = true;
#ifdef PIN_DAC_MUTE
    digitalWrite(PIN_DAC_MUTE, HIGH);
#endif
    escribir_silencio_ms(10);

    while (gen_vista != s_generacion) {
      gen_vista = s_generacion;
      const int idx = s_pedido_id;
      s_sonando_id = idx;
      if (idx >= 0 && idx < SONIDOS_TOTAL) reproducir_clip(idx, gen_vista);
    }

    escribir_silencio_ms(25);
#ifdef PIN_DAC_MUTE
    digitalWrite(PIN_DAC_MUTE, LOW);
#endif
    s_sonando_id = -1;
    s_ocupado = false;
  }
}

}  // namespace

bool audio_iniciar() {
#ifdef PIN_DAC_MUTE
  pinMode(PIN_DAC_MUTE, OUTPUT);
  digitalWrite(PIN_DAC_MUTE, LOW);
#endif
  if (s_listo) return true;

  s_mutex = xSemaphoreCreateMutex();
  if (s_mutex == nullptr) return false;

  juegos_fs_crear_carpeta("/sonidos");
  for (int i = 0; i < SONIDOS_TOTAL; i++) cargar_desde_fs(i);

  s_i2s.setPins(PIN_I2S_BCK, PIN_I2S_WS, PIN_I2S_DOUT);
  if (!s_i2s.begin(I2S_MODE_STD, I2S_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) {
    log_warn("audio", "I2S no arranco (%d/%d/%d)", PIN_I2S_BCK, PIN_I2S_WS, PIN_I2S_DOUT);
    return false;
  }

  const BaseType_t ok =
      xTaskCreatePinnedToCore(tarea_audio, "orbe_audio", 4096, nullptr, 2, &s_tarea, 0);
  if (ok != pdPASS || s_tarea == nullptr) {
    s_i2s.end();
    return false;
  }
  s_listo = true;
  log_info("audio", "PCM5100A I2S listo (%u Hz, BCK %d WS %d DOUT %d MUTE %d)",
           (unsigned)I2S_SAMPLE_RATE, PIN_I2S_BCK, PIN_I2S_WS, PIN_I2S_DOUT, PIN_DAC_MUTE);
  return true;
}

void audio_configurar(const ConfigSonido &cfg) { s_cfg = sonido_config_normalizada(cfg); }

ConfigSonido audio_config() { return s_cfg; }

void audio_reproducir(SonidoId id) {
  if (!s_listo || s_tarea == nullptr) return;
  const ConfigSonido cfg = s_cfg;
  if (cfg.volumen == 0) return;
  if (id == SonidoId::DialClic && !cfg.clic_dial) return;
  const int idx = static_cast<int>(id);
  if (idx < 0 || idx >= SONIDOS_TOTAL) return;
  // Un clic de dial nunca corta un efecto largo (bajada LP, daño, coin flip).
  if (id == SonidoId::DialClic && s_ocupado &&
      s_sonando_id != static_cast<int>(SonidoId::DialClic)) {
    return;
  }
  s_pedido_id = idx;
  s_generacion = s_generacion + 1u;
  xTaskNotifyGive(s_tarea);
}

bool audio_ocupado() { return s_ocupado; }

bool audio_personalizado(SonidoId id) {
  const int idx = static_cast<int>(id);
  if (idx < 0 || idx >= SONIDOS_TOTAL || s_mutex == nullptr) return false;
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  const bool si = s_ranuras[idx].es_custom;
  xSemaphoreGive(s_mutex);
  return si;
}

bool audio_guardar_personalizado(SonidoId id, const uint8_t *wav, size_t n) {
  const int idx = static_cast<int>(id);
  if (!s_listo || idx < 0 || idx >= SONIDOS_TOTAL || wav == nullptr || n < 44 ||
      n > SONIDO_WAV_MAX) {
    return false;
  }
  if (!sonido_leer_wav(wav, n).valido) return false;

  char ruta[48], tmp[48];
  if (!sonido_ruta_wav(id, false, ruta, sizeof ruta) ||
      !sonido_ruta_wav(id, true, tmp, sizeof tmp)) {
    return false;
  }
  uint8_t *copia = static_cast<uint8_t *>(psram_pedir(n));
  if (copia == nullptr) return false;
  memcpy(copia, wav, n);
  const WavInfo info = sonido_leer_wav(copia, n);
  if (!info.valido || !juegos_fs_guardar(tmp, ruta, wav, n)) {
    psram_soltar(copia);
    return false;
  }

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  uint8_t *anterior = s_ranuras[idx].buf_psram;
  s_ranuras[idx].buf_psram = copia;
  s_ranuras[idx].custom = info;
  s_ranuras[idx].es_custom = true;
  xSemaphoreGive(s_mutex);

  psram_soltar(anterior);
  log_info("audio", "sonido %s actualizado (%u bytes)", sonido_slug(id), (unsigned)n);
  return true;
}

bool audio_restaurar_fabrica(SonidoId id) {
  const int idx = static_cast<int>(id);
  if (!s_listo || idx < 0 || idx >= SONIDOS_TOTAL) return false;
  char ruta[48];
  if (sonido_ruta_wav(id, false, ruta, sizeof ruta)) juegos_fs_borrar(ruta);

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  uint8_t *anterior = s_ranuras[idx].buf_psram;
  s_ranuras[idx].buf_psram = nullptr;
  s_ranuras[idx].custom = WavInfo{};
  s_ranuras[idx].es_custom = false;
  xSemaphoreGive(s_mutex);

  psram_soltar(anterior);
  log_info("audio", "sonido %s restaurado a fabrica", sonido_slug(id));
  return true;
}

#else

static ConfigSonido s_cfg;

bool audio_iniciar() { return true; }
void audio_configurar(const ConfigSonido &cfg) { s_cfg = sonido_config_normalizada(cfg); }
ConfigSonido audio_config() { return s_cfg; }
void audio_reproducir(SonidoId) {}
bool audio_ocupado() { return false; }
bool audio_personalizado(SonidoId) { return false; }
bool audio_guardar_personalizado(SonidoId, const uint8_t *, size_t) { return false; }
bool audio_restaurar_fabrica(SonidoId) { return false; }

#endif  // PLACA_TIENE_AUDIO

#endif  // PLACA_S3
