// trabajo_impresion.cpp — Ver trabajo_impresion.h.

#include "trabajo_impresion.h"

const char *trabajo_fallo_nombre(FalloTrabajo f) {
  switch (f) {
    case FalloTrabajo::Ninguno: return "ninguno";
    case FalloTrabajo::NoEncontrada: return "no_encontrada";
    case FalloTrabajo::SinPapel: return "sin_papel";
    case FalloTrabajo::Cortada: return "cortada";
    case FalloTrabajo::SinSeguir: return "sin_seguir";
    case FalloTrabajo::Directo: return "directo";
    case FalloTrabajo::Memoria: return "memoria";
    case FalloTrabajo::Ilegible: return "ilegible";
    case FalloTrabajo::WebConectada: return "web_conectada";
  }
  return "?";
}

FalloTrabajo trabajo_fallo_de(MotivoImpresora m) {
  switch (m) {
    case MotivoImpresora::Ninguno: return FalloTrabajo::Ninguno;
    case MotivoImpresora::SinPapel: return FalloTrabajo::SinPapel;
    case MotivoImpresora::SinSeguir: return FalloTrabajo::SinSeguir;
    case MotivoImpresora::Desconectada: return FalloTrabajo::Cortada;
    case MotivoImpresora::Fallo: return FalloTrabajo::Cortada;
  }
  return FalloTrabajo::Cortada;
}

const char *trabajo_accion_nombre(AccionTrabajo a) {
  switch (a) {
    case AccionTrabajo::Nada: return "nada";
    case AccionTrabajo::CortarWeb: return "cortar_web";
    case AccionTrabajo::IniciarPila: return "iniciar_pila";
    case AccionTrabajo::Buscar: return "buscar";
    case AccionTrabajo::Recordar: return "recordar";
    case AccionTrabajo::Conectar: return "conectar";
    case AccionTrabajo::Armar: return "armar";
    case AccionTrabajo::EmpezarCopia: return "empezar_copia";
    case AccionTrabajo::Soltar: return "soltar";
  }
  return "?";
}

void TrabajoImpresion::poner(AccionTrabajo a) {
  if (n_cola_ < COLA) cola_[n_cola_++] = a;
}

void TrabajoImpresion::empezar(TipoTrabajo t, uint8_t copias, bool recordada, bool directo,
                               uint32_t ahora) {
  n_cola_ = 0;
  tipo_ = t;
  copias_ = copias < 1 ? 1 : copias > TRABAJO_COPIAS_MAX ? TRABAJO_COPIAS_MAX : copias;
  hechas_ = 0;
  enviados_ = 0;
  total_ = 0;
  recordada_ = recordada;
  pila_pedida_ = false;
  fin_ = FinTrabajo::Ninguno;
  fallo_ = FalloTrabajo::Ninguno;
  if (directo) {
    // No se toca nada del Bluetooth: acaba al momento, sin pasar por Cerrando.
    fase_ = FaseTrabajo::Quieta;
    fin_ = FinTrabajo::Fallo;
    fallo_ = FalloTrabajo::Directo;
    return;
  }
  fase_ = FaseTrabajo::Preparando;
  desde_ = ahora;
  poner(AccionTrabajo::CortarWeb);
}

bool TrabajoImpresion::imprimir(uint8_t copias, bool recordada, bool directo, uint32_t ahora) {
  if (fase_ == FaseTrabajo::Cerrando) {
    pendiente_ = true;
    p_tipo_ = TipoTrabajo::Imprimir;
    p_copias_ = copias;
    p_recordada_ = recordada;
    p_directo_ = directo;
    return true;
  }
  if (fase_ != FaseTrabajo::Quieta) return false;
  empezar(TipoTrabajo::Imprimir, copias, recordada, directo, ahora);
  return true;
}

bool TrabajoImpresion::buscar(bool directo, uint32_t ahora) {
  if (fase_ == FaseTrabajo::Cerrando) {
    pendiente_ = true;
    p_tipo_ = TipoTrabajo::Buscar;
    p_copias_ = 1;
    p_recordada_ = false;
    p_directo_ = directo;
    return true;
  }
  if (fase_ != FaseTrabajo::Quieta) return false;
  empezar(TipoTrabajo::Buscar, 1, false, directo, ahora);
  return true;
}

void TrabajoImpresion::terminar(FinTrabajo f, FalloTrabajo motivo, AccionTrabajo antes) {
  n_cola_ = 0;
  if (antes != AccionTrabajo::Nada) poner(antes);
  poner(AccionTrabajo::Soltar);
  fin_ = f;
  fallo_ = f == FinTrabajo::Fallo ? motivo : FalloTrabajo::Ninguno;
  fase_ = FaseTrabajo::Cerrando;
  // desde_ se pone al sacar Soltar (tic()): Cerrando cuenta desde que se suelta de verdad.
}

void TrabajoImpresion::parar() {
  switch (fase_) {
    case FaseTrabajo::Quieta: return;
    case FaseTrabajo::Cerrando: pendiente_ = false; return;
    case FaseTrabajo::Preparando:
    case FaseTrabajo::Buscando:
    case FaseTrabajo::Conectando:
    case FaseTrabajo::Enviando: terminar(FinTrabajo::Parado, FalloTrabajo::Ninguno); return;
  }
}

AccionTrabajo TrabajoImpresion::tic(bool web_suelta, bool central_ocupada, uint32_t ahora) {
  // Primero, lo que haya en la cola (una por vuelta).
  if (n_cola_ > 0) {
    const AccionTrabajo a = cola_[0];
    for (int i = 1; i < n_cola_; i++) cola_[i - 1] = cola_[i];
    n_cola_--;
    // Los plazos de cada fase cuentan desde que se hace de verdad lo que la arranca.
    if (a == AccionTrabajo::Buscar || a == AccionTrabajo::Conectar || a == AccionTrabajo::Soltar) {
      desde_ = ahora;
    }
    return a;
  }
  const uint32_t pasado = ahora - desde_;
  switch (fase_) {
    case FaseTrabajo::Quieta: return AccionTrabajo::Nada;
    case FaseTrabajo::Preparando:
      if (pila_pedida_) return AccionTrabajo::Nada;   // falta pila()
      if (web_suelta) {
        pila_pedida_ = true;
        return AccionTrabajo::IniciarPila;
      }
      if (pasado >= TRABAJO_WEB_MS) terminar(FinTrabajo::Fallo, FalloTrabajo::WebConectada);
      return AccionTrabajo::Nada;
    case FaseTrabajo::Buscando:
      if (pasado >= TRABAJO_BUSCAR_S * 1000 + TRABAJO_MARGEN_MS) {
        terminar(FinTrabajo::Fallo, FalloTrabajo::NoEncontrada);
      }
      return AccionTrabajo::Nada;
    case FaseTrabajo::Conectando:
      if (pasado >= TRABAJO_CONECTAR_MS + TRABAJO_GATT_MS + TRABAJO_MARGEN_MS) {
        terminar(FinTrabajo::Fallo, FalloTrabajo::NoEncontrada);
      }
      return AccionTrabajo::Nada;
    case FaseTrabajo::Enviando: return AccionTrabajo::Nada;   // los plazos, en EnvioImpresora
    case FaseTrabajo::Cerrando:
      if (central_ocupada && pasado < TRABAJO_CERRAR_MS) return AccionTrabajo::Nada;
      fase_ = FaseTrabajo::Quieta;
      if (pendiente_) {
        pendiente_ = false;
        empezar(p_tipo_, p_copias_, p_recordada_, p_directo_, ahora);
      }
      return AccionTrabajo::Nada;
  }
  return AccionTrabajo::Nada;
}

void TrabajoImpresion::pila(bool ok) {
  if (fase_ != FaseTrabajo::Preparando || !pila_pedida_) return;
  if (!ok) {
    terminar(FinTrabajo::Fallo, FalloTrabajo::Memoria);
    return;
  }
  if (tipo_ == TipoTrabajo::Imprimir && recordada_) {
    fase_ = FaseTrabajo::Conectando;
    poner(AccionTrabajo::Conectar);
  } else {
    fase_ = FaseTrabajo::Buscando;
    poner(AccionTrabajo::Buscar);
  }
}

void TrabajoImpresion::busqueda(bool encontrada) {
  if (fase_ != FaseTrabajo::Buscando) return;
  if (!encontrada) {
    terminar(FinTrabajo::Fallo, FalloTrabajo::NoEncontrada);
    return;
  }
  if (tipo_ == TipoTrabajo::Buscar) {
    terminar(FinTrabajo::Hecho, FalloTrabajo::Ninguno, AccionTrabajo::Recordar);
    return;
  }
  recordada_ = true;
  fase_ = FaseTrabajo::Conectando;
  poner(AccionTrabajo::Recordar);
  poner(AccionTrabajo::Conectar);
}

void TrabajoImpresion::conectada(bool ok) {
  if (fase_ != FaseTrabajo::Conectando) return;
  if (!ok) {
    terminar(FinTrabajo::Fallo, FalloTrabajo::NoEncontrada);
    return;
  }
  fase_ = FaseTrabajo::Enviando;
  poner(AccionTrabajo::Armar);
}

void TrabajoImpresion::armada(FalloTrabajo f) {
  if (fase_ != FaseTrabajo::Enviando) return;
  if (f != FalloTrabajo::Ninguno) {
    terminar(FinTrabajo::Fallo, f);
    return;
  }
  enviados_ = 0;
  total_ = 0;
  poner(AccionTrabajo::EmpezarCopia);
}

void TrabajoImpresion::envio(const PasoImpresora &p, size_t enviados, size_t total) {
  if (fase_ != FaseTrabajo::Enviando) return;
  enviados_ = enviados;
  total_ = total;
  switch (p.tipo) {
    case PasoImpresora::Tipo::Esperar:
    case PasoImpresora::Tipo::Escribir: return;
    case PasoImpresora::Tipo::Hecho:
      if (hechas_ < copias_) hechas_++;
      enviados_ = 0;
      total_ = 0;
      if (hechas_ < copias_) {
        poner(AccionTrabajo::EmpezarCopia);
      } else {
        terminar(FinTrabajo::Hecho, FalloTrabajo::Ninguno);
      }
      return;
    case PasoImpresora::Tipo::Error: {
      const FalloTrabajo f = trabajo_fallo_de(p.motivo);
      terminar(FinTrabajo::Fallo, f == FalloTrabajo::Ninguno ? FalloTrabajo::Cortada : f);
      return;
    }
  }
}

float TrabajoImpresion::progreso() const {
  if (copias_ == 0) return 0.0f;
  float parte = 0.0f;
  if (hechas_ < copias_ && total_ > 0) {
    parte = (float)(enviados_ < total_ ? enviados_ : total_) / (float)total_;
  }
  const float p = ((float)hechas_ + parte) / (float)copias_;
  return p > 1.0f ? 1.0f : p;
}
