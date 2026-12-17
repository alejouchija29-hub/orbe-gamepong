// recepcion_juego.h — Recibir el JSON de un juego por el USB, a trozos (paso 48.4), sin
// tocar el Serial ni la memoria: una máquina de estados a la que app/protocolo pasa
// games.send y games.chunk ya leídos y el tiempo (millis()), y que le dice qué contestar.
// El búfer donde se juntan los bytes no lo pide ella: app/ no sabe de la PSRAM. El .ino
// lo pide (hw/psram) al llegar games.send, se lo da con empezar() y lo suelta con lo que
// devuelve terminar(), que deja la recepción sin búfer.
// Por qué así (docs/development.md, «Games in JSON»): cada trozo espera su
// respuesta ({"received": N}) antes del siguiente, así que nunca hay más de una línea en vuelo
// y el búfer del Serial (512 bytes) no se llena. Si un OK se pierde, quien manda repite
// el trozo y la placa vuelve a confirmar sin añadirlo (offset < recibidos). Un trozo que
// se salta bytes (offset > recibidos), uno que se pasa del final, 5 s sin trozos o
// cualquier otra orden en medio acaban la recepción: es más sencillo volver a empezar que
// recomponer.
// Al llegar el último byte se compara el CRC32 de todo con el anunciado; si cuadra, el
// .ino lee, valida, decide (app/catalogo_juegos) y guarda (hw/almacen_juegos).
// Desde la 0.78.0 recibe también los scrolls (scrolls.send/scrolls.chunk): lo único que cambia es
// el tope (max: JUEGO_JSON_MAX para un juego, SCROLL_DATOS_MAX para un scroll), y los bytes, que
// para un scroll ya llegan sin base64 (app/protocolo los decodifica).
// No depende de Arduino: se prueba en el PC (pruebas/prueba_recepcion_juego).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "catalogo_juegos.h"

// Lo más que se espera entre una orden de la recepción y la siguiente.
constexpr uint32_t RECEPCION_ESPERA_MS = 5000;

// Si se puede recibir algo de esos bytes con ese tope, antes de pedir el búfer.
enum class Admision : uint8_t {
  Vale,     // de 1 a max: {"received":0} tras empezar()
  Grande,   // más de max: TooBig
  Orden,    // 0 bytes
};
Admision recepcion_admitir(uint32_t bytes, uint32_t max = JUEGO_JSON_MAX);

// Qué hacer tras una orden o tras atender().
enum class PasoRecepcion : uint8_t {
  Nada,       // atender(): sigue esperando (o no había recepción)
  Confirmar,  // {"received": recibidos}: sigue
  Completo,   // ya están todos y el CRC cuadra: el .ino evalúa datos() y terminar()
  Crc,        // ya están todos y el CRC no cuadra: Crc y terminar()
  Orden,      // trozo sin recepción, saltado o más allá del final:
              // Offset y terminar() (sin recepción, da nullptr)
  Tiempo,     // atender(): RECEPCION_ESPERA_MS sin órdenes; terminar() (y decirlo)
};

struct AccionRecepcion {
  PasoRecepcion paso = PasoRecepcion::Nada;
  size_t recibidos = 0;   // los bytes juntados hasta ahora
};

class RecepcionJuego {
public:
  // Empieza una recepción de bytes bytes (recepcion_admitir(bytes, max) == Vale) con ese CRC32,
  // juntándolos en bufer (de al menos bytes bytes). false si ya había una (terminar()
  // antes), bufer es nullptr o los bytes no se admiten: entonces no cambia nada.
  bool empezar(char *bufer, uint32_t bytes, uint32_t crc, uint32_t ahora,
               uint32_t max = JUEGO_JSON_MAX);

  // Un trozo "T <offset> <datos>" (n bytes de datos).
  AccionRecepcion trozo(uint32_t offset, const char *datos, size_t n, uint32_t ahora);

  // En cada vuelta de loop(): Tiempo si ha pasado RECEPCION_ESPERA_MS desde la última
  // orden (con la vuelta de millis()); si no, Nada.
  AccionRecepcion atender(uint32_t ahora);

  // Acaba la recepción (haya ido bien o no) y devuelve su búfer para soltarlo (nullptr si
  // no había).
  char *terminar();

  // Hay una recepción a medias o completa sin terminar().
  bool activa() const { return bufer_ != nullptr; }
  // Lo juntado: datos() con recibidos() bytes (con Completo, el JSON entero).
  const char *datos() const { return bufer_; }
  size_t recibidos() const { return recibidos_; }
  // El CRC32 anunciado en "JUEGO" (con Completo, el de datos()).
  uint32_t crc() const { return crc_; }

private:
  char *bufer_ = nullptr;
  size_t bytes_ = 0;
  size_t recibidos_ = 0;
  uint32_t crc_ = 0;
  uint32_t crc_llevado_ = 0;
  uint32_t ultima_ = 0;     // millis() de la última orden
  bool acabada_ = false;    // ya ha devuelto Completo, Crc u Orden: espera a terminar()
};
