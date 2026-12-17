// psram.cpp — Memoria de la PSRAM.

#include "psram.h"

#include "esp_heap_caps.h"

void *psram_pedir(size_t n) {
  return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}

void psram_soltar(void *p) { heap_caps_free(p); }
