// retroiluminacion.cpp (P4) — El AMOLED no tiene retroiluminación: el brillo es un comando al panel
// (DCS 0x51, hw/p4/pantalla.c). Cada píxel da su propia luz, así que el negro no gasta.

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

#include "../retroiluminacion.h"
#include "pantalla_p4.h"

bool retroiluminacion_iniciar() { return true; }   // la pantalla arranca con el brillo a 0

// Antes de que arranque la pantalla no hace nada (el panel aún no existe).
void retroiluminacion_brillo(uint8_t nivel) { pantalla_p4_brillo(nivel); }

#endif  // PLACA_P4
