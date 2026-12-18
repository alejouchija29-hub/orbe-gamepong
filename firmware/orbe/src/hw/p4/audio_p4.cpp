// audio_p4.cpp — Stub sin audio I2S para la variante ESP32-P4.

#include "../placa.h"
#if PLACA_P4

#include "../audio.h"

static ConfigSonido s_cfg;

bool audio_iniciar() { return true; }
void audio_configurar(const ConfigSonido &cfg) { s_cfg = sonido_config_normalizada(cfg); }
ConfigSonido audio_config() { return s_cfg; }
void audio_reproducir(SonidoId) {}
bool audio_ocupado() { return false; }
bool audio_personalizado(SonidoId) { return false; }
bool audio_guardar_personalizado(SonidoId, const uint8_t *, size_t) { return false; }
bool audio_restaurar_fabrica(SonidoId) { return false; }

#endif
