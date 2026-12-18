// audio.h — Interfaz de reproducción I2S (PCM5100A) y gestión de sonidos en LittleFS + PSRAM.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../app/sonido_config.h"

bool audio_iniciar();
void audio_configurar(const ConfigSonido &cfg);
ConfigSonido audio_config();
void audio_reproducir(SonidoId id);
bool audio_ocupado();
bool audio_personalizado(SonidoId id);
bool audio_guardar_personalizado(SonidoId id, const uint8_t *wav, size_t n);
bool audio_restaurar_fabrica(SonidoId id);
