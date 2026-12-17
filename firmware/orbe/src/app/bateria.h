// bateria.h — Qué porcentaje de batería queda, si hay USB y cuándo avisar de batería
// baja, a partir de las lecturas en mV (las da hw/bateria: cada 2 s, o en ráfagas cada
// minuto con la pantalla apagada).
// El ADC no lee la batería sola sino la red "5V" de la placa: con USB, ~4590–4686 mV con
// un cargador y 4207–4520 con el puerto flojo del portátil; sin USB, la batería (una
// LiPo: con la placa en marcha, ~4130 mV llena y 3400 vacía, medido en varias descargas),
// con ruido de ±15 mV. Así que lo primero es saber de dónde viene la tensión.
// Una LiPo no pasa de 4,2 V (lo más alto medido en batería fue 4148, con la pantalla
// apagada 4128), así que basta un umbral, BATERIA_USB_MV: cada lectura suelta por encima
// apunta a USB y el resto a batería. El puerto flojo baja de 4200 en el 1,6 % de sus
// lecturas, sueltas; por eso cambiar no es simétrico: para entrar en USB bastan
// BATERIA_ENTRAR_USB seguidas, pero para dejarlo hacen falta BATERIA_SALIR_USB (~6 s).
// Al arrancar, BATERIA_CONFIRMAR para cualquiera de las dos.
// Con un ordenador al otro lado (usb_datos, lo dice hw/usb por los SOF) es USB seguro,
// aunque la tensión baje de 4200 (el puerto flojo del portátil llega a 4094): se entra en
// USB en esa misma lectura y la racha para salir vuelve a empezar. Pero que no haya datos
// no dice que se haya ido (cargador, USB-C girado o un parpadeo de los SOF): para salir
// manda la tensión, como sin datos. Las lecturas con datos nunca entran en la media.
// Al dejar el USB hay BATERIA_GRACIA_AVISOS lecturas (~60 s) sin avisos: si se ha ido un
// momento con la batería vacía (cargándola), no se avisa; si de verdad se ha
// desenchufado y sigue baja, se avisa una vez al acabar. Al arrancar no hay gracia.
// En batería, el % sale de la media de las últimas BATERIA_VENTANA lecturas por una
// tabla de descarga medida en esta placa. Una batería no se recarga sola, así que el %
// mostrado solo baja: si la media sube un poco (ruido, se ha dejado de vibrar o se ha
// apagado la pantalla, que sube la tensión ~50 mV y, entre 3700 y 3750, unos 10–11
// puntos) no se hace caso. Solo si sube más de BATERIA_SUBIDA_MAX puntos (se ha cargado)
// se sigue a la media una ventana entera.
// Lecturas imposibles: una LiPo no pierde 150 mV en segundos. En batería, una lectura
// más de BATERIA_SALTO_MV por debajo de la media (un transitorio al enchufar o
// desenchufar, o el ADC recién despierto) no entra en la ventana; si se repite
// BATERIA_SALTO_SEGUIDAS veces seguidas, es de verdad (o la media era mala): se acepta y
// la ventana empieza de nuevo con ella. Y al pasar de USB a batería, las
// BATERIA_ASENTAR primeras lecturas de batería se tiran: el power path aún se está
// asentando y pueden salir muy bajas (3359 mV en la sesión 25 del registro).
// vaciar_media() empieza la ventana de nuevo sin tocar la fuente, el % ni los avisos:
// para cuando la media ya no vale (la placa ha dormido minutos y la batería ha seguido
// bajando).
// No depende de Arduino ni del tiempo: cada nueva_lectura() es una lectura (cada cuánto,
// lo decide el .ino). Así se puede probar en el PC (pruebas/).
//
// Uso desde loop() (atender_bateria() del .ino), con la pantalla encendida, cada 2 s:
//   if (medidor.nueva_lectura(bateria_leer_mv(), usb_hay_ordenador())) -> repintar
//   aviso = medidor.tomar_aviso(); si no es Ninguno -> avisar (una vez)
// Con la pantalla apagada y en batería (la placa duerme casi siempre, paso 43.5), cada
// minuto: vaciar_media() y una ráfaga de BATERIA_VENTANA nueva_lectura() seguidas, y
// tomar_aviso() una vez tras la ráfaga. Las cuentas que van por lecturas (la gracia tras
// dejar el USB, las rachas para cambiar de fuente) cuentan igual las de la ráfaga.

#pragma once

#include <stdint.h>

constexpr uint32_t BATERIA_VENTANA = 8;          // lecturas promediadas (8 × 2 s = 16 s;
                                                 // apagada, una ráfaga seguida)
constexpr uint32_t BATERIA_LECTURAS_MIN = 3;     // lecturas para dar el primer %
constexpr uint32_t BATERIA_USB_MV = 4200;        // lectura > esto: candidata a USB; si
                                                 // no, a batería
constexpr uint32_t BATERIA_CONFIRMAR = 2;        // candidatas seguidas al arrancar
constexpr uint32_t BATERIA_ENTRAR_USB = 2;       // seguidas para pasar a USB
constexpr uint32_t BATERIA_SALIR_USB = 3;        // seguidas para dejar el USB (~6 s)
constexpr uint32_t BATERIA_GRACIA_AVISOS = 30;   // lecturas sin avisos al dejar el USB
                                                 // (~60 s)
constexpr uint8_t BATERIA_SUBIDA_MAX = 20;       // puntos: subir más que esto sí vale
                                                 // (más que los ~11 de apagar la pantalla)
constexpr uint32_t BATERIA_SALTO_MV = 150;       // más por debajo de la media: imposible
constexpr uint32_t BATERIA_SALTO_SEGUIDAS = 3;   // imposibles seguidas que se aceptan
constexpr uint32_t BATERIA_ASENTAR = 2;          // de batería que se tiran al dejar el USB
constexpr uint8_t BATERIA_BAJA = 15;             // % de aviso de batería baja (incluido)
constexpr uint8_t BATERIA_CRITICA = 5;           // % de aviso crítico (incluido)

// De dónde viene la tensión. Desconocida solo al arrancar, hasta confirmar una.
enum class FuenteBateria { Desconocida, Usb, Bateria };

// Aviso de batería baja. El orden es la gravedad: se compara con < y >.
enum class AvisoBateria { Ninguno, Baja, Critica };

// Lo que hay que pintar.
struct EstadoBateria {
  bool usb = false;        // USB confirmado: símbolo sin %
  bool conocido = false;   // USB, o un % ya calculado
  uint8_t porcentaje = 0;  // válido si conocido && !usb
  uint8_t nivel = 0;       // 0..4 -> LV_SYMBOL_BATTERY_EMPTY/1/2/3/FULL
  bool baja = false;       // porcentaje <= BATERIA_BAJA (y conocido, !usb)
  bool critica = false;    // porcentaje <= BATERIA_CRITICA
  uint32_t media_mv = 0;   // media de la ventana (0 si vacía)
};

// % de una LiPo con mv milivoltios (0..100), interpolando en la tabla de descarga.
uint8_t bateria_porcentaje(uint32_t mv);

// Cuántas rayas tiene el icono (0..4) con ese %.
uint8_t bateria_nivel(uint8_t porcentaje);

// Nombres para el Serial: "?", "USB", "BAT" y "NINGUNO", "BAJA", "CRITICA".
const char *fuente_bateria_nombre(FuenteBateria f);
const char *aviso_bateria_nombre(AvisoBateria a);

class MedidorBateria {
public:
  // Una lectura nueva, en mV. usb_datos = hay un ordenador al otro lado (USB seguro,
  // sin esperar a confirmarlo). true si cambia lo que se pinta (usb, conocido,
  // porcentaje o nivel); si solo cambia media_mv, false.
  bool nueva_lectura(uint32_t mv, bool usb_datos = false);

  const EstadoBateria &estado() const { return estado_; }
  FuenteBateria fuente() const { return fuente_; }

  // El aviso pendiente (el más grave desde el último tomar_aviso()) una sola vez: lo
  // borra. Cada aviso se da una vez al cruzar el umbral; vuelve a darse solo si antes el
  // % ha vuelto a subir por encima (se ha cargado) o ha habido USB. En la gracia tras
  // dejar el USB, Ninguno, sin borrar el pendiente.
  AvisoBateria tomar_aviso();

  // Vacía la ventana (la media vuelve a llenarse con las lecturas que vengan) y la racha
  // de candidatas a otra fuente. Conserva la fuente, el % mostrado, los avisos y la
  // última media (con la que se miran las lecturas imposibles): el % no cambia hasta
  // tener BATERIA_LECTURAS_MIN lecturas nuevas.
  void vaciar_media();

private:
  // Si una lectura de batería entra en la ventana: no en el asiento tras dejar el USB ni
  // si es imposible (salvo la BATERIA_SALTO_SEGUIDAS.ª seguida, que la vacía antes).
  bool admitir(uint32_t mv);
  // Empieza de cero con la fuente f: ventana vacía y, con USB, sin avisos.
  void cambiar_fuente(FuenteBateria f);
  // Calcula la media, el % mostrado y los avisos con lo que hay en la ventana.
  void recalcular();

  uint32_t ventana_[BATERIA_VENTANA] = {};   // en círculo
  uint32_t n_ = 0;   // cuántas lecturas hay (hasta BATERIA_VENTANA)
  uint32_t i_ = 0;   // dónde va la siguiente
  FuenteBateria fuente_ = FuenteBateria::Desconocida;
  FuenteBateria candidata_ = FuenteBateria::Desconocida;   // a la que apuntan seguidas_
  uint32_t seguidas_ = 0;
  uint32_t seguir_subida_ = 0;   // recálculos en los que el % sigue a la media
  uint32_t gracia_ = 0;          // lecturas que quedan sin avisos tras dejar el USB
  uint32_t asentar_ = 0;         // lecturas de batería que quedan por tirar
  uint32_t saltos_ = 0;          // lecturas imposibles seguidas
  AvisoBateria avisado_ = AvisoBateria::Ninguno;     // el último aviso dado (sin rearmar)
  AvisoBateria pendiente_ = AvisoBateria::Ninguno;   // el que dará tomar_aviso()
  EstadoBateria estado_;
};
