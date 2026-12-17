// sueno.h — Dormir la placa en light sleep hasta que gire la rueda o pase un tiempo
// (paso 43). Cuándo se puede dormir lo decide ui/sueno (sin ESP-IDF); aquí solo se
// duerme. Esta cabecera no incluye ESP-IDF: la puede ver cualquiera.
//
// En light sleep la CPU se para y casi todo el chip queda sin reloj, pero la RAM, los
// registros y los GPIO se conservan: al despertar, el programa sigue justo detrás de la
// llamada, como si nada (no es un reinicio, como el deep sleep). millis() salta hacia
// delante lo dormido. Los esp_timer (la rueda) no corren mientras tanto y al volver
// hacen una llamada atrasada. Sin delay() ni esperas: vuelve en cuanto despierta.

#pragma once

#include <stdint.h>

// Por qué ha vuelto sueno_dormir().
enum class CausaDespertar {
  Rueda,       // una línea de la rueda ha bajado (o seguía baja al despertar)
  Tiempo,      // ha pasado max_ms con la rueda quieta
  Rechazado,   // el chip no ha llegado a dormir (una fuente ya activa o muy poco tiempo)
};

struct Despertar {
  CausaDespertar causa = CausaDespertar::Rechazado;
  uint32_t dormido_ms = 0;   // lo dormido de verdad (0 si Rechazado)
};

// Duerme hasta que baje una línea de la rueda (PIN_RUEDA_A o PIN_RUEDA_B) o pasen
// max_ms. Solo desde loop(), con la pantalla apagada y la rueda en reposo
// (rueda_en_reposo()): con una línea ya baja, el chip lo rechaza o despierta al momento.
// Deja las fuentes de despertar como estaban (ninguna).
Despertar sueno_dormir(uint32_t max_ms);
