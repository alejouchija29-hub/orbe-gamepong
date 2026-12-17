// bateria.cpp — Porcentaje de la batería, si hay USB y los avisos de batería baja.

#include "bateria.h"

namespace {

struct PuntoDescarga {
  uint32_t mv;
  uint8_t porcentaje;
};

// Descarga medida en esta placa el 2026-10-25: una descarga completa, con la pantalla
// casi siempre encendida, registrada cada 10 s. El % es el tiempo que queda: 100 % al
// desenchufar (unos 4130 mV) y 0 % cuando la media de 1 minuto baja de 3400 mV, a los
// 288 min. La placa siguió hasta los 313 min y 2404 mV (ahí corta la protección de la
// LiPo): ese margen se deja sin contar, para que el 0 % llegue antes de apagarse.
// El ADC lee la red "5V", después del power path y con la placa consumiendo, así que
// queda por debajo de la curva típica de una LiPo (4200 llena). Con la pantalla apagada
// la tensión sale unos 50 mV más alta. Con otra batería habría que volver a medir.
// Tras la tercera descarga (2026-10-26) se subieron un poco los puntos de 3950–4050:
// recién cargada, la tensión cae deprisa la primera media hora y el % bajaba hasta 5–6
// puntos de más. No se suben más porque, con la batería cargada a medias, esa tensión es
// la "real" y marcaría de más.
constexpr PuntoDescarga s_tabla[] = {
    {3400, 0},  {3450, 6},  {3500, 11}, {3550, 16}, {3600, 21}, {3650, 25},
    {3700, 30}, {3750, 41}, {3800, 52}, {3850, 60}, {3900, 68}, {3950, 81},
    {4000, 90}, {4050, 95}, {4100, 99}, {4130, 100},
};
constexpr uint32_t s_puntos = sizeof(s_tabla) / sizeof(s_tabla[0]);

}  // namespace

uint8_t bateria_porcentaje(uint32_t mv) {
  if (mv <= s_tabla[0].mv) return 0;
  if (mv >= s_tabla[s_puntos - 1].mv) return 100;
  // El tramo [a, b] que contiene mv (existe: mv está entre el primero y el último).
  uint32_t k = 1;
  while (mv > s_tabla[k].mv) k++;
  const PuntoDescarga &a = s_tabla[k - 1];
  const PuntoDescarga &b = s_tabla[k];
  // Recta entre a y b, en enteros y redondeando: p0 + (dmv × dp) / ancho, con el ×2 y el
  // "+ ancho" para sumar medio antes de dividir (dividir enteros trunca).
  const uint32_t ancho = b.mv - a.mv;
  const uint32_t dp = b.porcentaje - a.porcentaje;
  const uint32_t subida = ((mv - a.mv) * dp * 2 + ancho) / (2 * ancho);
  return static_cast<uint8_t>(a.porcentaje + subida);
}

uint8_t bateria_nivel(uint8_t porcentaje) {
  if (porcentaje <= 15) return 0;   // vacía: lo mismo que el aviso de batería baja
  if (porcentaje <= 40) return 1;
  if (porcentaje <= 65) return 2;
  if (porcentaje <= 90) return 3;
  return 4;
}

const char *fuente_bateria_nombre(FuenteBateria f) {
  switch (f) {
    case FuenteBateria::Desconocida: return "?";
    case FuenteBateria::Usb: return "USB";
    case FuenteBateria::Bateria: return "BAT";
  }
  return "";
}

const char *aviso_bateria_nombre(AvisoBateria a) {
  switch (a) {
    case AvisoBateria::Ninguno: return "NINGUNO";
    case AvisoBateria::Baja: return "BAJA";
    case AvisoBateria::Critica: return "CRITICA";
  }
  return "";
}

bool MedidorBateria::nueva_lectura(uint32_t mv, bool usb_datos) {
  const EstadoBateria antes = estado_;
  // La gracia cuenta lecturas, entren o no en la ventana (antes de que esta pueda
  // empezarla, para que dure BATERIA_GRACIA_AVISOS enteras).
  if (gracia_ > 0) gracia_--;

  // A qué fuente apunta esta lectura suelta: con un ordenador al otro lado, a USB; si
  // no, por la tensión (una LiPo no pasa de 4200 mV).
  const bool usb = usb_datos || mv > BATERIA_USB_MV;
  const FuenteBateria apunta = usb ? FuenteBateria::Usb : FuenteBateria::Bateria;

  const bool de_fuente = apunta == fuente_;   // apunta a la fuente ya confirmada
  if (de_fuente) {
    seguidas_ = 0;   // corta la racha: las candidatas tienen que ir seguidas
  } else {
    // Apunta a otra fuente: cuenta, y al llegar a las que hacen falta, se cambia. Mientras
    // tanto la lectura no entra en la ventana: si es un pico, no se mezcla en la media; y
    // si de verdad ha cambiado la fuente, la ventana se vacía de todos modos.
    if (apunta != candidata_) {
      candidata_ = apunta;
      seguidas_ = 0;
    }
    seguidas_++;
    uint32_t hacen_falta = BATERIA_CONFIRMAR;   // al arrancar, a cualquiera de las dos
    if (fuente_ == FuenteBateria::Usb) hacen_falta = BATERIA_SALIR_USB;
    else if (fuente_ == FuenteBateria::Bateria) hacen_falta = BATERIA_ENTRAR_USB;
    if (usb_datos) hacen_falta = 1;   // con datos es USB seguro: ya, sin confirmar
    if (seguidas_ >= hacen_falta) cambiar_fuente(apunta);
  }

  // Solo entran en la ventana las lecturas de batería con la fuente ya en batería de
  // antes (no la que acaba de confirmarla). Las de USB se descartan (picos, el USB que
  // aún no se ha confirmado y todas las que llegan con datos). Con USB la ventana no
  // hace falta: el % no se pinta.
  // Y no todas: las del asiento y las imposibles, tampoco (admitir()).
  if (de_fuente && fuente_ == FuenteBateria::Bateria && admitir(mv)) {
    ventana_[i_] = mv;
    i_ = (i_ + 1) % BATERIA_VENTANA;
    if (n_ < BATERIA_VENTANA) n_++;
    recalcular();
  }

  return estado_.usb != antes.usb || estado_.conocido != antes.conocido ||
         estado_.porcentaje != antes.porcentaje || estado_.nivel != antes.nivel;
}

AvisoBateria MedidorBateria::tomar_aviso() {
  // En la gracia se guarda: puede que el USB solo se haya ido un momento.
  if (gracia_ > 0) return AvisoBateria::Ninguno;
  const AvisoBateria a = pendiente_;
  pendiente_ = AvisoBateria::Ninguno;
  return a;
}

bool MedidorBateria::admitir(uint32_t mv) {
  if (asentar_ > 0) {
    asentar_--;
    return false;
  }
  // La media de antes (0 sin ninguna lectura: entonces no hay con qué comparar).
  const uint32_t media = estado_.media_mv;
  if (media == 0 || mv + BATERIA_SALTO_MV >= media) {
    saltos_ = 0;
    return true;
  }
  saltos_++;
  if (saltos_ < BATERIA_SALTO_SEGUIDAS) return false;
  // Tantas seguidas ya no son un transitorio: la ventana empieza de nuevo con esta.
  saltos_ = 0;
  n_ = 0;
  i_ = 0;
  return true;
}

void MedidorBateria::vaciar_media() {
  n_ = 0;
  i_ = 0;
  seguidas_ = 0;
  candidata_ = FuenteBateria::Desconocida;
  saltos_ = 0;
}

void MedidorBateria::cambiar_fuente(FuenteBateria f) {
  // Al dejar el USB, un rato sin avisos y las primeras lecturas fuera; al arrancar
  // (desde Desconocida), no.
  const bool deja_usb = fuente_ == FuenteBateria::Usb;
  gracia_ = deja_usb ? BATERIA_GRACIA_AVISOS : 0;
  asentar_ = deja_usb && f == FuenteBateria::Bateria ? BATERIA_ASENTAR : 0;
  saltos_ = 0;
  fuente_ = f;
  n_ = 0;
  i_ = 0;
  seguidas_ = 0;
  seguir_subida_ = 0;
  // Sin %, sin nivel y sin media hasta tener lecturas de la fuente nueva.
  estado_ = EstadoBateria{};
  if (f == FuenteBateria::Usb) {
    estado_.usb = true;
    estado_.conocido = true;
    // Con USB no hay avisos, y al volver a la batería se avisa otra vez si sigue baja
    // (puede que se haya enchufado solo un momento).
    avisado_ = AvisoBateria::Ninguno;
    pendiente_ = AvisoBateria::Ninguno;
  }
}

void MedidorBateria::recalcular() {
  uint32_t suma = 0;
  for (uint32_t k = 0; k < n_; k++) suma += ventana_[k];
  estado_.media_mv = (suma + n_ / 2) / n_;   // redondeada (n_ > 0: acaba de entrar una)
  if (n_ < BATERIA_LECTURAS_MIN) return;     // pocas: el % aún saldría de una sola lectura

  const uint8_t calculado = bateria_porcentaje(estado_.media_mv);
  const uint8_t antes = estado_.porcentaje;
  uint8_t mostrado = antes;
  if (!estado_.conocido) {
    mostrado = calculado;   // el primero, tal cual
  } else if (seguir_subida_ > 0) {
    // Tras una subida grande, la media aún se está llenando de las lecturas nuevas: se
    // sigue una ventana entera, suba o baje, hasta que solo tenga lecturas de después.
    mostrado = calculado;
    seguir_subida_--;
  } else if (calculado < mostrado) {
    mostrado = calculado;   // bajar siempre
  } else if (calculado > mostrado + BATERIA_SUBIDA_MAX) {
    // Subir mucho solo pasa si se ha cargado: se acepta y se sigue a la media.
    mostrado = calculado;
    seguir_subida_ = BATERIA_VENTANA;
  }
  // Si no, una subida pequeña: ruido, o la tensión que se recupera al dejar de vibrar.

  const bool primero = !estado_.conocido;
  estado_.conocido = true;
  estado_.porcentaje = mostrado;
  estado_.nivel = bateria_nivel(mostrado);
  estado_.baja = mostrado <= BATERIA_BAJA;
  estado_.critica = mostrado <= BATERIA_CRITICA;
  if (!primero && mostrado == antes) return;

  // Avisos: cada uno una vez al cruzar su umbral. Si el primer % ya es crítico, solo se
  // avisa del crítico (el de baja se da por dado). Si el % vuelve a subir por encima, se
  // rearma para avisar otra vez al volver a bajar.
  if (mostrado <= BATERIA_CRITICA) {
    if (avisado_ < AvisoBateria::Critica) avisado_ = pendiente_ = AvisoBateria::Critica;
  } else if (mostrado <= BATERIA_BAJA) {
    if (avisado_ == AvisoBateria::Critica) avisado_ = AvisoBateria::Baja;   // rearma
    else if (avisado_ < AvisoBateria::Baja) avisado_ = pendiente_ = AvisoBateria::Baja;
  } else {
    avisado_ = AvisoBateria::Ninguno;
    // Ya no está baja: si había un aviso retenido en la gracia, que no salga tarde.
    pendiente_ = AvisoBateria::Ninguno;
  }
}
