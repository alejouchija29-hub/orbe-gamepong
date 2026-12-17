// memoria.cpp — Los contadores del montón. Ver memoria.h.

#include "memoria.h"

#include <esp_heap_caps.h>

MemoriaLibre memoria_leer() {
  constexpr uint32_t interna = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  MemoriaLibre m;
  m.interna = (uint32_t)heap_caps_get_free_size(interna);
  m.bloque_mayor = (uint32_t)heap_caps_get_largest_free_block(interna);
  m.minima = (uint32_t)heap_caps_get_minimum_free_size(interna);
  m.psram = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  return m;
}
