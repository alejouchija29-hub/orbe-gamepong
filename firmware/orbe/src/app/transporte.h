// transporte.h — De qué transporte se leen los bytes del protocolo y por cuál se contesta
// (paso 77): el USB (Serial) o el BLE (hw/ble). Puro, sin Arduino: se prueba en el PC
// (pruebas/prueba_transporte.cpp).
//
// El protocolo tiene un solo LectorLineas, así que dos transportes no pueden meterle bytes a la
// vez sin pegar sus líneas. Las reglas:
// - Se lee de los dos, pero un transporte solo toma el turno si el otro no tiene una línea a
//   medias (acepta()). Los bytes que no se leen se quedan en su búfer (el del USB, el anillo del
//   BLE) y se leen cuando acabe la línea del otro.
// - Se contesta por el último que ha completado una línea (via_salida()), y los eventos del
//   directo lo siguen: con el directo en marcha, el que lo pidió es el último en hablar (la
//   limitación de «un transporte a la vez», decisión 10 del plan).
// - La salida solo cambia de transporte entre líneas: con la línea de delante a medio mandar
//   (hecho > 0), sigue por el mismo.
// - Una línea a medias que no avanza no bloquea al otro para siempre: con TRANSPORTE_LINEA_MS (2 s)
//   sin recibir un byte, caduca() la da por muerta (quien llama hace Protocolo::descartar_linea()) y
//   el otro transporte puede tomar el turno. millis() entra como parámetro (vale con su vuelta).
// - Al perderse el BLE (perdido_ble()), lo que tenía de línea a medias se descarta (quien llama
//   hace Protocolo::descartar_linea()) y todo vuelve al USB.

#pragma once

#include <stddef.h>
#include <stdint.h>

enum class Via { Usb, Ble };

// Lo que puede estar una línea de entrada a medias sin recibir un byte antes de darla por muerta.
constexpr uint32_t TRANSPORTE_LINEA_MS = 2000;

class Transporte {
public:
  // true si de via se puede leer ahora: el otro no tiene una línea a medias.
  bool acepta(Via v) const { return parcial_ == Sin || parcial_ == v_(v); }

  // Un byte leído de v (solo si acepta(v)). Un '\n' cierra la línea (v pasa a ser el último que
  // ha hablado); un '\r' no cuenta; cualquier otro la deja a medias.
  void byte(Via v, char c, uint32_t ahora);

  // Si hay una línea a medias que lleva TRANSPORTE_LINEA_MS sin recibir bytes: la olvida, dice en v de
  // quién era y devuelve true (quien llama descarta la del protocolo). Si no, false.
  bool caduca(uint32_t ahora, Via &v);

  // Por dónde sale lo siguiente. hecho es lo que se lleva mandado de la línea de delante: con
  // más de 0 no cambia de transporte.
  Via via_salida(size_t hecho);

  // Quién tiene la línea de entrada a medias, si alguien.
  bool a_medias(Via v) const { return parcial_ == v_(v); }

  // El BLE se ha ido. Devuelve lo que había de suyo, para que quien llama limpie:
  struct Perdida {
    bool entrada_a_medias;   // había una línea suya a medias: descartar_linea()
    bool era_el_ultimo;      // contestaba por él (y el directo, si lo había, era suyo): parar_directo()
    bool salida_suya;        // la salida iba por él: quitar lo que lleve de la línea de delante
  };
  Perdida perdido_ble();

  // El último que ha completado una línea (el USB al empezar).
  Via ultimo() const { return ultimo_; }

private:
  enum Parcial { Sin, DeUsb, DeBle };
  static Parcial v_(Via v) { return v == Via::Usb ? DeUsb : DeBle; }

  Parcial parcial_ = Sin;
  uint32_t byte_ms_ = 0;   // cuándo llegó el último byte de la línea a medias
  Via ultimo_ = Via::Usb;
  Via salida_ = Via::Usb;
};
