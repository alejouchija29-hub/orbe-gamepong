// memoria.h — Cuánta memoria queda, para la línea `memoria` del log (paso 77). Solo lee los
// contadores del montón de ESP-IDF: no reserva ni libera nada.
//
// Lo que importa es la RAM interna (la que piden NimBLE y los búferes de dibujo) y, dentro
// de ella, el bloque mayor (lo que de verdad se puede pedir de una vez), más que el total.
// La PSRAM sobra.

#pragma once

#include <stdint.h>

struct MemoriaLibre {
  uint32_t interna;          // RAM interna libre
  uint32_t bloque_mayor;     // el bloque libre más grande de la interna
  uint32_t minima;           // lo menos que ha llegado a quedar libre de la interna desde el arranque
  uint32_t psram;            // PSRAM libre
};

MemoriaLibre memoria_leer();
