// impresora.cpp — La impresora térmica sin Bluetooth (Scrolls, fase 2). Ver impresora.h.

#include "impresora.h"

#include <string.h>

uint8_t impresora_crc8(const uint8_t *d, size_t n) {
  uint8_t crc = 0;
  for (size_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

size_t impresora_comando(uint8_t cmd, const uint8_t *datos, uint16_t n, uint8_t *dest, size_t cap) {
  const size_t tam = IMPRESORA_COMANDO_EXTRA + n;
  if (dest == nullptr || cap < tam || (n > 0 && datos == nullptr)) return 0;
  dest[0] = 0x51;
  dest[1] = 0x78;
  dest[2] = cmd;
  dest[3] = 0x00;
  dest[4] = (uint8_t)(n & 0xFF);
  dest[5] = (uint8_t)(n >> 8);
  if (n > 0) memcpy(dest + 6, datos, n);
  dest[6 + n] = impresora_crc8(datos, n);
  dest[7 + n] = 0xFF;
  return tam;
}

size_t impresora_secuencia_tam(int alto) {
  if (alto < 1) return 0;
  // A3, A4, BE y BD (9 cada uno), AF (10), dos lattice (19 cada uno), dos avances (10 cada uno)
  // y una fila de 56 por cada línea.
  return 104 + (size_t)(IMPRESORA_COMANDO_EXTRA + IMPRESORA_BYTES_FILA) * (size_t)alto;
}

size_t impresora_secuencia(const uint8_t *bits, int alto, uint16_t energia, uint8_t *dest,
                           size_t cap) {
  const size_t tam = impresora_secuencia_tam(alto);
  if (bits == nullptr || tam == 0 || dest == nullptr || cap < tam) return 0;
  size_t i = 0;
  // Cada comando cabe: el total ya se ha comprobado.
  const auto poner = [&](uint8_t cmd, const uint8_t *d, uint16_t n) {
    i += impresora_comando(cmd, d, n, dest + i, tam - i);
  };
  const uint8_t cero = 0x00;
  const uint8_t calidad = 0x33;
  const uint8_t e[2] = {(uint8_t)(energia & 0xFF), (uint8_t)(energia >> 8)};
  const uint8_t aplicar = 0x01;
  const uint8_t velocidad = IMPRESORA_VELOCIDAD;
  const uint8_t avance[2] = {(uint8_t)(IMPRESORA_AVANCE & 0xFF), (uint8_t)(IMPRESORA_AVANCE >> 8)};
  const uint8_t avance_final[2] = {(uint8_t)(IMPRESORA_AVANCE_FINAL & 0xFF),
                                   (uint8_t)(IMPRESORA_AVANCE_FINAL >> 8)};
  poner(IMPRESORA_CMD_ESTADO, &cero, 1);
  poner(IMPRESORA_CMD_CALIDAD, &calidad, 1);
  poner(IMPRESORA_CMD_ENERGIA, e, 2);
  poner(IMPRESORA_CMD_APLICAR_ENERGIA, &aplicar, 1);
  poner(IMPRESORA_CMD_VELOCIDAD, &velocidad, 1);
  poner(IMPRESORA_CMD_LATTICE, IMPRESORA_LATTICE_INICIO, IMPRESORA_LATTICE_TAM);
  for (int y = 0; y < alto; y++) {
    poner(IMPRESORA_CMD_FILA, bits + (size_t)y * IMPRESORA_BYTES_FILA, IMPRESORA_BYTES_FILA);
  }
  poner(IMPRESORA_CMD_AVANZAR, avance, 2);
  poner(IMPRESORA_CMD_LATTICE, IMPRESORA_LATTICE_FIN, IMPRESORA_LATTICE_TAM);
  poner(IMPRESORA_CMD_AVANZAR, avance_final, 2);
  return i == tam ? tam : 0;
}

bool impresora_nombre_valido(const char *nombre) {
  if (nombre == nullptr) return false;
  static const char *const PREFIJOS[] = {"X6", "GB0", "GT0", "MX"};
  for (const char *p : PREFIJOS) {
    if (strncmp(nombre, p, strlen(p)) == 0) return true;
  }
  return false;
}

AvisoImpresora impresora_aviso(const uint8_t *d, size_t n) {
  AvisoImpresora a;
  if (d == nullptr || n < IMPRESORA_COMANDO_EXTRA || d[0] != 0x51 || d[1] != 0x78 ||
      d[n - 1] != 0xFF) {
    return a;
  }
  const uint8_t cmd = d[2];
  const size_t len = (size_t)d[4] | ((size_t)d[5] << 8);
  if (n != IMPRESORA_COMANDO_EXTRA + len) return a;
  a.valor = cmd;
  if (cmd == IMPRESORA_CMD_FLUJO && len == 1) {
    if (d[6] == 0x10) {
      a.tipo = AvisoImpresora::Tipo::Parar;
      a.valor = 0;
    } else if (d[6] == 0x00) {
      a.tipo = AvisoImpresora::Tipo::Seguir;
      a.valor = 0;
    }
    return a;
  }
  if (cmd == IMPRESORA_CMD_ESTADO && len >= 1) {
    a.tipo = AvisoImpresora::Tipo::Estado;
    a.valor = d[6];
  }
  return a;
}

const char *impresora_motivo_nombre(MotivoImpresora m) {
  switch (m) {
    case MotivoImpresora::Ninguno: return "ninguno";
    case MotivoImpresora::SinPapel: return "sin papel";
    case MotivoImpresora::SinSeguir: return "sin seguir";
    case MotivoImpresora::Desconectada: return "desconectada";
    case MotivoImpresora::Fallo: return "fallo";
  }
  return "?";
}

size_t EnvioImpresora::trozo(uint16_t mtu) {
  const size_t util = mtu > 3 ? (size_t)(mtu - 3) : 20;   // sin MTU, el de serie (23 − 3)
  return util < IMPRESORA_TROZO ? util : IMPRESORA_TROZO;
}

void EnvioImpresora::empezar(size_t total, uint32_t ahora) {
  *this = EnvioImpresora();
  total_ = total;
  ultimo_ms_ = ahora;
  fase_ = total > 0 ? Fase::Estado : Fase::Hecho;
}

void EnvioImpresora::aviso(const AvisoImpresora &a, uint32_t ahora) {
  switch (a.tipo) {
    case AvisoImpresora::Tipo::Parar:
      if (!parada_) {
        parada_ = true;
        parada_desde_ = ahora;
        paradas_++;
      }
      break;
    case AvisoImpresora::Tipo::Seguir:
      parada_ = false;
      break;
    case AvisoImpresora::Tipo::Estado:
      // Solo cuenta el primero, el que responde a A3 (como el JS: luego ya no se espera).
      if (!estado_visto_ && (fase_ == Fase::Estado || fase_ == Fase::EsperaEstado)) {
        estado_visto_ = true;
        estado_ = a.valor;
      }
      break;
    case AvisoImpresora::Tipo::Otro:
      break;
  }
}

void EnvioImpresora::cortada() {
  if (fase_ == Fase::Hecho || fase_ == Fase::Error || fase_ == Fase::Quieto) return;
  fase_ = Fase::Error;
  motivo_ = MotivoImpresora::Desconectada;
}

void EnvioImpresora::fallo() {
  if (fase_ == Fase::Hecho || fase_ == Fase::Error || fase_ == Fase::Quieto) return;
  fase_ = Fase::Error;
  motivo_ = MotivoImpresora::Fallo;
}

PasoImpresora EnvioImpresora::siguiente(uint32_t ahora, uint16_t mtu) {
  PasoImpresora p;
  if (fase_ == Fase::EsperaEstado) {
    if (estado_visto_) {
      if (impresora_sin_papel(estado_)) {
        fase_ = Fase::Error;
        motivo_ = MotivoImpresora::SinPapel;
      } else {
        fase_ = Fase::Cuerpo;
      }
    } else if (ahora - estado_desde_ >= IMPRESORA_ESPERA_ESTADO_MS) {
      fase_ = Fase::Cuerpo;   // sin respuesta: se sigue (como el JS)
    } else {
      return p;
    }
  }
  if (fase_ == Fase::Cuerpo && enviados_ >= total_) fase_ = Fase::Hecho;
  if (fase_ == Fase::Quieto || fase_ == Fase::Hecho) {
    p.tipo = PasoImpresora::Tipo::Hecho;
    return p;
  }
  if (fase_ == Fase::Error) {
    p.tipo = PasoImpresora::Tipo::Error;
    p.motivo = motivo_;
    return p;
  }
  // Estado o Cuerpo: escribir, si no está parada ni dentro de la pausa.
  if (parada_) {
    if (ahora - parada_desde_ >= IMPRESORA_ESPERA_SEGUIR_MS) {
      fase_ = Fase::Error;
      motivo_ = MotivoImpresora::SinSeguir;
      p.tipo = PasoImpresora::Tipo::Error;
      p.motivo = motivo_;
    }
    return p;
  }
  if (escrito_alguno_ && ahora - ultimo_ms_ < IMPRESORA_PAUSA_MS) return p;
  const size_t fin = fase_ == Fase::Estado ? (IMPRESORA_ESTADO_TAM < total_ ? IMPRESORA_ESTADO_TAM
                                                                             : total_)
                                           : total_;
  const size_t t = trozo(mtu);
  const size_t quedan = fin - enviados_;
  p.tipo = PasoImpresora::Tipo::Escribir;
  p.desde = enviados_;
  p.n = quedan < t ? quedan : t;
  return p;
}

void EnvioImpresora::escrito(size_t n, uint32_t ahora) {
  if (fase_ != Fase::Estado && fase_ != Fase::Cuerpo) return;
  enviados_ += n;
  if (enviados_ > total_) enviados_ = total_;
  escrituras_++;
  escrito_alguno_ = true;
  ultimo_ms_ = ahora;
  if (fase_ == Fase::Estado && enviados_ >= IMPRESORA_ESTADO_TAM) {
    if (enviados_ >= total_) {
      fase_ = Fase::Hecho;
    } else {
      fase_ = Fase::EsperaEstado;
      estado_desde_ = ahora;
    }
  }
}
