// gestor_yugioh.cpp — Hub de Game Pong y máquina de estados del modo dedicado Yu-Gi-Oh! TCG.

#include "gestor_yugioh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr int HUB_OPCIONES = 4;
constexpr int MENU_YGO_OPCIONES = 9;
constexpr int CONFIRMAR_OPCIONES = 2;

VibracionYgo de_resultado_mover(ResultadoMover m) {
  if (m == ResultadoMover::Tope) return VibracionYgo::Doble;
  if (m == ResultadoMover::Movido) return VibracionYgo::Clic;
  return VibracionYgo::Ninguna;
}

void formatear_mm_ss(uint32_t segs, char *buf, size_t tam) {
  const uint32_t mm = segs / 60u;
  const uint32_t ss = segs % 60u;
  snprintf(buf, tam, "%02lu:%02lu", static_cast<unsigned long>(mm), static_cast<unsigned long>(ss));
}

}  // namespace

// ---------------- HubGamePong ----------------

HubGamePong::HubGamePong(int opcion_inicial)
    : carrusel_(HUB_OPCIONES, opcion_inicial, false) {}

void HubGamePong::elegir_inicio(int opcion) {
  const int sel = (opcion == 1) ? 1 : 0;
  carrusel_ = Carrusel(HUB_OPCIONES, sel, false);
}

ReaccionHub HubGamePong::atender(const Entrada &e, ConfigSonido &cfg) {
  ReaccionHub r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    if (carrusel_.seleccion() != 0) {
      carrusel_ = Carrusel(HUB_OPCIONES, 0, false);
      r.vibracion = VibracionYgo::Clic;
      r.repintar = true;
    }
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda) {
    const ResultadoMover m = carrusel_.mover(e.pasos);
    r.vibracion = de_resultado_mover(m);
    if (m == ResultadoMover::Movido) r.sonido = SonidoCueYgo::ClicDial;
    r.repintar = (m != ResultadoMover::SinCambio);
    return r;
  }
  if (e.tipo == TipoEntrada::Deslizar) {
    const int d = (e.direccion == Direccion::Abajo || e.direccion == Direccion::Derecha) ? 1 : -1;
    const ResultadoMover m = carrusel_.mover(d);
    r.vibracion = de_resultado_mover(m);
    r.repintar = (m != ResultadoMover::SinCambio);
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    switch (carrusel_.seleccion()) {
      case 0:
        r.vibracion = VibracionYgo::Clic;
        r.accion = AccionHub::AbrirMagic;
        return r;
      case 1:
        r.vibracion = VibracionYgo::Clic;
        r.accion = AccionHub::AbrirYugioh;
        return r;
      case 2:
        cfg.volumen = static_cast<uint8_t>((cfg.volumen + 1u) % 4u);
        r.sonido_cambiado = true;
        r.vibracion = VibracionYgo::Clic;
        r.sonido = SonidoCueYgo::MonedaDado;
        r.repintar = true;
        return r;
      case 3:
        cfg.clic_dial = !cfg.clic_dial;
        r.sonido_cambiado = true;
        r.vibracion = VibracionYgo::Clic;
        r.sonido = SonidoCueYgo::ClicDial;
        r.repintar = true;
        return r;
    }
  }
  return r;
}

PaginaMenu HubGamePong::pagina(const ConfigSonido &cfg) const {
  PaginaMenu p;
  p.opciones = carrusel_.opciones();
  p.seleccion = carrusel_.seleccion();
  switch (carrusel_.seleccion()) {
    case 0:
      p.seccion = SeccionMenu::NuevaPartida;
      p.icono = IconoMenu::Cartas;
      p.detalle = DetallePagina::Subtitulo;
      snprintf(p.rotulo, sizeof p.rotulo, "MAGIC");
      snprintf(p.texto, sizeof p.texto, "COMMANDER Y MULTIJUEGO");
      break;
    case 1:
      p.seccion = SeccionMenu::Herramientas;
      p.icono = IconoMenu::Espada;
      p.detalle = DetallePagina::Subtitulo;
      snprintf(p.rotulo, sizeof p.rotulo, "YU-GI-OH!");
      snprintf(p.texto, sizeof p.texto, "8000 LP · RELOJ · LOG");
      break;
    case 2:
      p.seccion = SeccionMenu::Dispositivo;
      p.icono = IconoMenu::Vibracion;
      p.detalle = DetallePagina::Valor;
      snprintf(p.rotulo, sizeof p.rotulo, "SONIDO");
      snprintf(p.texto, sizeof p.texto, "%s", sonido_volumen_texto(cfg.volumen, false));
      snprintf(p.pie, sizeof p.pie, "TOCA: VOLUMEN");
      break;
    case 3:
    default:
      p.seccion = SeccionMenu::Dispositivo;
      p.icono = IconoMenu::Engranaje;
      p.detalle = DetallePagina::Valor;
      snprintf(p.rotulo, sizeof p.rotulo, "CLIC DIAL");
      snprintf(p.texto, sizeof p.texto, "%s", cfg.clic_dial ? "SÍ" : "NO");
      snprintf(p.pie, sizeof p.pie, "TOCA: CAMBIAR");
      break;
  }
  return p;
}

// ---------------- GestorYugioh ----------------

GestorYugioh::GestorYugioh(FuenteAleatoria rng)
    : rng_(rng),
      menu_(MENU_YGO_OPCIONES, 0, false),
      confirmar_(CONFIRMAR_OPCIONES, 0, false) {}

bool GestorYugioh::necesita_despertar_luz() const {
  return cambio_activo_ || duelo_.reloj_corriendo() || aviso_hasta_ms_ != 0;
}

void GestorYugioh::volver_a_lp() {
  pantalla_ = PantallaYgo::LpDual;
}

void GestorYugioh::ir_a(PantallaYgo p, ReaccionYgo &r) {
  if (pantalla_ == p) return;
  pantalla_ = p;
  r.pantalla_cambiada = true;
  r.repintar = true;
}

void GestorYugioh::fijar_aviso(const char *txt, uint32_t ahora_ms) {
  snprintf(aviso_texto_, sizeof aviso_texto_, "%s", txt != nullptr ? txt : "");
  aviso_hasta_ms_ = ahora_ms + YGO_AVISO_DEMORA_MS;
}

void GestorYugioh::consolidar_cambio(ReaccionYgo *r_opt, uint32_t ahora_ms, bool emitir_sonido) {
  (void)ahora_ms;
  if (!cambio_activo_) return;
  const int32_t ahora_lp = duelo_.lp(delta_jugador_);
  const int32_t diff = ahora_lp - delta_antes_lp_;
  duelo_.registrar_cambio(delta_jugador_, delta_antes_lp_, ahora_lp, TipoAccionYgo::Delta);
  if (emitir_sonido && r_opt != nullptr && audio_pendiente_hasta_ms_ != 0) {
    if (ahora_lp == 0 && diff < 0) {
      r_opt->sonido = SonidoCueYgo::CeroLp;
    } else if (diff < 0) {
      r_opt->sonido = SonidoCueYgo::BajadaLp;
    } else if (diff > 0) {
      r_opt->sonido = SonidoCueYgo::CurarLp;
    }
  }
  cambio_activo_ = false;
  audio_pendiente_hasta_ms_ = 0;
  cambio_hasta_ms_ = 0;
  if (diff != 0 && r_opt != nullptr) {
    r_opt->guardar_diferido = true;
    r_opt->repintar = true;
  }
}

ReaccionYgo GestorYugioh::tic(uint32_t ahora_ms) {
  ReaccionYgo r;
  const EventoRelojYgo ev = duelo_.reloj_tic(ahora_ms);
  if (ev.aviso_cero) {
    r.vibracion = VibracionYgo::Larga;
    r.sonido = SonidoCueYgo::Alerta;
    r.guardar_ya = true;
    r.repintar = true;
  } else if (ev.aviso_5min) {
    r.vibracion = VibracionYgo::Larga;
    r.sonido = SonidoCueYgo::Alerta;
    r.repintar = true;
  } else if (ev.segundo_cambiado &&
             (pantalla_ == PantallaYgo::LpDual || pantalla_ == PantallaYgo::Reloj ||
              pantalla_ == PantallaYgo::MenuModo)) {
    r.repintar = true;
  }

  if (aviso_hasta_ms_ != 0 &&
      static_cast<int32_t>(ahora_ms - aviso_hasta_ms_) >= 0) {
    aviso_hasta_ms_ = 0;
    aviso_texto_[0] = '\0';
    r.repintar = true;
  }

  if (cambio_activo_) {
    if (audio_pendiente_hasta_ms_ != 0 &&
        static_cast<int32_t>(ahora_ms - audio_pendiente_hasta_ms_) >= 0) {
      audio_pendiente_hasta_ms_ = 0;
      const int32_t ahora_lp = duelo_.lp(delta_jugador_);
      const int32_t diff = ahora_lp - delta_antes_lp_;
      if (ahora_lp == 0 && diff < 0) {
        r.sonido = SonidoCueYgo::CeroLp;
      } else if (diff < 0) {
        r.sonido = SonidoCueYgo::BajadaLp;
      } else if (diff > 0) {
        r.sonido = SonidoCueYgo::CurarLp;
      }
    }
    if (cambio_hasta_ms_ != 0 &&
        static_cast<int32_t>(ahora_ms - cambio_hasta_ms_) >= 0) {
      consolidar_cambio(&r, ahora_ms, false);
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender(const Entrada &e, uint32_t ahora_ms) {
  switch (pantalla_) {
    case PantallaYgo::LpDual: return atender_lp(e, ahora_ms);
    case PantallaYgo::MenuModo: return atender_menu(e);
    case PantallaYgo::Reloj: return atender_reloj(e, ahora_ms);
    case PantallaYgo::Historial: return atender_historial(e);
    case PantallaYgo::Contadores: return atender_contadores(e);
    case PantallaYgo::Moneda: return atender_moneda(e);
    case PantallaYgo::DadoD6: return atender_dado(e);
    case PantallaYgo::ConfirmarReset: return atender_confirmar(e);
  }
  return ReaccionYgo{};
}

ReaccionYgo GestorYugioh::atender_lp(const Entrada &e, uint32_t ahora_ms) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    consolidar_cambio(&r, ahora_ms, false);
    bloqueado_ = !bloqueado_;
    fijar_aviso(bloqueado_ ? "BLOQUEADO" : "LISTO", ahora_ms);
    r.vibracion = VibracionYgo::Doble;
    r.repintar = true;
    return r;
  }

  if (bloqueado_) {
    fijar_aviso("BLOQUEADO", ahora_ms);
    if (e.tipo == TipoEntrada::Rueda) r.vibracion = VibracionYgo::Doble;
    r.repintar = true;
    return r;
  }

  if (e.tipo == TipoEntrada::Rueda) {
    if (e.pasos == 0) return r;
    const uint8_t j = duelo_.activo();
    if (cambio_activo_ && delta_jugador_ != j) {
      consolidar_cambio(&r, ahora_ms, true);
    }
    if (!cambio_activo_) {
      cambio_activo_ = true;
      delta_jugador_ = j;
      delta_antes_lp_ = duelo_.lp(j);
    }
    bool tope = false;
    const bool cambio = duelo_.sumar_lp(e.pasos * duelo_.escala(), tope);
    if (!cambio && !tope) return r;
    if (duelo_.lp(j) == 0 && cambio) {
      audio_pendiente_hasta_ms_ = 0;
      consolidar_cambio(&r, ahora_ms, false);
      r.sonido = SonidoCueYgo::CeroLp;
      r.vibracion = VibracionYgo::Larga;
      r.guardar_ya = true;
      r.repintar = true;
      return r;
    }
    r.vibracion = tope ? VibracionYgo::Doble : VibracionYgo::Clic;
    r.sonido = SonidoCueYgo::ClicDial;
    audio_pendiente_hasta_ms_ = ahora_ms + YGO_AUDIO_DEMORA_MS;
    cambio_hasta_ms_ = ahora_ms + YGO_CAMBIO_DEMORA_MS;
    r.guardar_diferido = true;
    r.repintar = true;
    return r;
  }

  if (e.tipo == TipoEntrada::Deslizar) {
    consolidar_cambio(&r, ahora_ms, true);
    duelo_.ciclar_escala();
    r.vibracion = VibracionYgo::Clic;
    r.guardar_diferido = true;
    r.repintar = true;
    return r;
  }

  if (e.tipo == TipoEntrada::Toque) {
    // Centro: menú de modos (reloj, historial, contadores, moneda, dado, reset, hub).
    if (abs(e.x) <= 54 && abs(e.y) <= 30) {
      consolidar_cambio(&r, ahora_ms, true);
      menu_ = Carrusel(MENU_YGO_OPCIONES, 0, false);
      ir_a(PantallaYgo::MenuModo, r);
      r.vibracion = VibracionYgo::Clic;
      return r;
    }
    // Píldora izquierda: cambiar escala de paso.
    if (e.x < -54 && abs(e.y) <= 36) {
      consolidar_cambio(&r, ahora_ms, true);
      duelo_.ciclar_escala();
      r.vibracion = VibracionYgo::Clic;
      if (r.sonido == SonidoCueYgo::Ninguno) r.sonido = SonidoCueYgo::ClicDial;
      r.guardar_diferido = true;
      r.repintar = true;
      return r;
    }
    // Píldora derecha: dividir entre 2 los LP del jugador activo.
    if (e.x > 54 && abs(e.y) <= 36) {
      consolidar_cambio(&r, ahora_ms, false);
      int32_t antes = 0, despues = 0;
      if (duelo_.dividir_mitad(antes, despues)) {
        r.vibracion = VibracionYgo::Doble;
        r.sonido = (despues == 0) ? SonidoCueYgo::CeroLp : SonidoCueYgo::BajadaLp;
        r.guardar_ya = true;
        r.repintar = true;
      } else {
        r.vibracion = VibracionYgo::Doble;
      }
      return r;
    }
    // Semisferio superior = J2, inferior = J1.
    const uint8_t target = (e.y < 0) ? 1 : 0;
    if (duelo_.activo() != target) {
      consolidar_cambio(&r, ahora_ms, true);
      duelo_.elegir_jugador(target);
      r.vibracion = VibracionYgo::Clic;
      r.guardar_diferido = true;
      r.repintar = true;
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_menu(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda) {
    const ResultadoMover m = menu_.mover(e.pasos);
    r.vibracion = de_resultado_mover(m);
    if (m == ResultadoMover::Movido) r.sonido = SonidoCueYgo::ClicDial;
    r.repintar = (m != ResultadoMover::SinCambio);
    return r;
  }
  if (e.tipo == TipoEntrada::Deslizar) {
    const int d = (e.direccion == Direccion::Abajo || e.direccion == Direccion::Derecha) ? 1 : -1;
    const ResultadoMover m = menu_.mover(d);
    r.vibracion = de_resultado_mover(m);
    r.repintar = (m != ResultadoMover::SinCambio);
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    const bool alguien_cero = (duelo_.lp(0) == 0 || duelo_.lp(1) == 0);
    switch (menu_.seleccion()) {
      case 0:
        if (alguien_cero) {
          duelo_.siguiente_duelo();
          r.vibracion = VibracionYgo::Doble;
          r.sonido = SonidoCueYgo::CurarLp;
          r.guardar_ya = true;
        } else {
          r.vibracion = VibracionYgo::Clic;
        }
        ir_a(PantallaYgo::LpDual, r);
        return r;
      case 1:
        ir_a(PantallaYgo::Reloj, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 2:
        historial_scroll_ = 0;
        ir_a(PantallaYgo::Historial, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 3:
        ir_a(PantallaYgo::Contadores, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 4:
        moneda_lanzada_ = false;
        ultimas_moneda_.borrar();
        ir_a(PantallaYgo::Moneda, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 5:
        dado_lanzado_ = false;
        ultimas_dado_.borrar();
        ir_a(PantallaYgo::DadoD6, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 6:
        duelo_.set_j2_girado(!duelo_.j2_girado());
        r.vibracion = VibracionYgo::Clic;
        r.sonido = SonidoCueYgo::ClicDial;
        r.guardar_ya = true;
        r.repintar = true;
        return r;
      case 7:
        confirmar_ = Carrusel(CONFIRMAR_OPCIONES, 0, false);
        ir_a(PantallaYgo::ConfirmarReset, r);
        r.vibracion = VibracionYgo::Clic;
        return r;
      case 8:
        r.vibracion = VibracionYgo::Clic;
        r.accion = AccionYgo::IrAlHub;
        return r;
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_reloj(const Entrada &e, uint32_t ahora_ms) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda) {
    if (!duelo_.reloj_corriendo() && e.pasos != 0) {
      const int antes = duelo_.reloj_minutos_cfg();
      duelo_.reloj_ajustar_minutos(e.pasos);
      const bool cambio = (duelo_.reloj_minutos_cfg() != antes);
      r.vibracion = cambio ? VibracionYgo::Clic : VibracionYgo::Doble;
      if (cambio) r.sonido = SonidoCueYgo::ClicDial;
      r.guardar_diferido = cambio;
      r.repintar = cambio;
    } else if (e.pasos != 0) {
      r.vibracion = VibracionYgo::Doble;
    }
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    if (abs(e.y) >= 86) {
      duelo_.reloj_reiniciar();
      r.vibracion = VibracionYgo::Doble;
      r.guardar_ya = true;
      r.repintar = true;
    } else {
      duelo_.reloj_alternar(ahora_ms);
      r.vibracion = VibracionYgo::Doble;
      r.sonido = SonidoCueYgo::ClicDial;
      r.guardar_ya = true;
      r.repintar = true;
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_historial(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  const int max_scroll = duelo_.historial_n() > YGO_HISTORIAL_LINEAS_VIS
                             ? duelo_.historial_n() - YGO_HISTORIAL_LINEAS_VIS
                             : 0;
  if (e.tipo == TipoEntrada::Rueda || e.tipo == TipoEntrada::Deslizar) {
    int delta = 0;
    if (e.tipo == TipoEntrada::Rueda) {
      delta = e.pasos;
    } else {
      delta = (e.direccion == Direccion::Abajo || e.direccion == Direccion::Derecha) ? 1 : -1;
    }
    if (delta == 0) return r;
    const int antes = historial_scroll_;
    historial_scroll_ += delta;
    if (historial_scroll_ < 0) historial_scroll_ = 0;
    if (historial_scroll_ > max_scroll) historial_scroll_ = max_scroll;
    const bool movio = (historial_scroll_ != antes);
    r.vibracion = movio ? VibracionYgo::Clic : VibracionYgo::Doble;
    if (movio && e.tipo == TipoEntrada::Rueda) r.sonido = SonidoCueYgo::ClicDial;
    r.repintar = movio;
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    if (e.y >= 65 && duelo_.deshacer()) {
      const int max_nuevo = duelo_.historial_n() > YGO_HISTORIAL_LINEAS_VIS
                                ? duelo_.historial_n() - YGO_HISTORIAL_LINEAS_VIS
                                : 0;
      if (historial_scroll_ > max_nuevo) historial_scroll_ = max_nuevo;
      r.vibracion = VibracionYgo::Doble;
      r.sonido = SonidoCueYgo::CurarLp;
      r.guardar_ya = true;
      r.repintar = true;
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_contadores(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda) {
    if (e.pasos == 0) return r;
    bool tope = false;
    const bool cambio = duelo_.sumar_contador(contador_sel_, e.pasos, tope);
    r.vibracion = tope ? VibracionYgo::Doble : VibracionYgo::Clic;
    if (cambio) r.sonido = SonidoCueYgo::ClicDial;
    r.guardar_diferido = cambio;
    r.repintar = cambio;
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    if (abs(e.x) <= 44 && abs(e.y) <= 28) {
      duelo_.cero_contador(contador_sel_);
      r.vibracion = VibracionYgo::Doble;
      r.guardar_ya = true;
      r.repintar = true;
      return r;
    }
    const int nuevo = (e.y < 0) ? ((e.x < 0) ? 0 : 1) : ((e.x < 0) ? 2 : 3);
    if (nuevo != contador_sel_) {
      contador_sel_ = nuevo;
      r.vibracion = VibracionYgo::Clic;
      r.repintar = true;
    }
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_moneda(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    r.cancelar_animacion = true;
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Deslizar) {
    r.cancelar_animacion = true;
    dado_lanzado_ = false;
    ultimas_dado_.borrar();
    ir_a(PantallaYgo::DadoD6, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    moneda_cara_ = moneda_lanzar(rng_);
    moneda_lanzada_ = true;
    ultimas_moneda_.apuntar(moneda_cara_ == LadoMoneda::Cara ? 1 : 0);
    r.animar_tirada = true;
    r.sonido = SonidoCueYgo::MonedaDado;
    r.repintar = true;
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_dado(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    r.cancelar_animacion = true;
    ir_a(PantallaYgo::LpDual, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Deslizar) {
    r.cancelar_animacion = true;
    moneda_lanzada_ = false;
    ultimas_moneda_.borrar();
    ir_a(PantallaYgo::Moneda, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda) {
    if (e.pasos == 0) return r;
    const int antes = dados_ygo_;
    dados_ygo_ += e.pasos;
    bool tope = false;
    if (dados_ygo_ < 1) {
      dados_ygo_ = 1;
      tope = true;
    } else if (dados_ygo_ > DADOS_MAX) {
      dados_ygo_ = DADOS_MAX;
      tope = true;
    }
    const bool movio = (dados_ygo_ != antes);
    if (movio) {
      r.cancelar_animacion = true;
      dado_lanzado_ = false;
      ultimas_dado_.borrar();
      r.sonido = SonidoCueYgo::ClicDial;
    }
    r.vibracion = tope ? VibracionYgo::Doble : (movio ? VibracionYgo::Clic : VibracionYgo::Ninguna);
    r.repintar = movio;
    return r;
  }
  if (e.tipo == TipoEntrada::Toque) {
    const int total = dados_tirar(TipoDado::D6, dados_ygo_, rng_, valores_dado_);
    dado_lanzado_ = true;
    ultimas_dado_.apuntar(total);
    r.animar_tirada = true;
    r.sonido = SonidoCueYgo::MonedaDado;
    r.repintar = true;
  }
  return r;
}

ReaccionYgo GestorYugioh::atender_confirmar(const Entrada &e) {
  ReaccionYgo r;
  if (e.tipo == TipoEntrada::Toque) {
    ir_a(PantallaYgo::MenuModo, r);
    r.vibracion = VibracionYgo::Clic;
    return r;
  }
  if (e.tipo == TipoEntrada::Rueda || e.tipo == TipoEntrada::Deslizar) {
    const int p = (e.tipo == TipoEntrada::Rueda)
                      ? e.pasos
                      : ((e.direccion == Direccion::Abajo || e.direccion == Direccion::Derecha) ? 1 : -1);
    const ResultadoMover m = confirmar_.mover(p);
    r.vibracion = de_resultado_mover(m);
    if (m == ResultadoMover::Movido && e.tipo == TipoEntrada::Rueda) r.sonido = SonidoCueYgo::ClicDial;
    r.repintar = (m != ResultadoMover::SinCambio);
    return r;
  }
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    const bool todo_match = (confirmar_.seleccion() == 1);
    duelo_.reiniciar_duelo(!todo_match);
    r.vibracion = VibracionYgo::Doble;
    r.sonido = SonidoCueYgo::CurarLp;
    r.guardar_ya = true;
    ir_a(PantallaYgo::LpDual, r);
  }
  return r;
}

EstadoVistaYgo GestorYugioh::estado_vista() const {
  EstadoVistaYgo st;
  st.pantalla = pantalla_;
  st.lp[0] = duelo_.lp(0);
  st.lp[1] = duelo_.lp(1);
  st.victorias[0] = duelo_.victorias(0);
  st.victorias[1] = duelo_.victorias(1);
  st.activo = duelo_.activo();
  st.escala = duelo_.escala();
  st.j2_girado = duelo_.j2_girado();
  st.bloqueado = bloqueado_;
  st.mostrar_aviso = (aviso_hasta_ms_ != 0);
  snprintf(st.aviso_texto, sizeof st.aviso_texto, "%s", aviso_texto_);
  st.hay_cambio = cambio_activo_ && (duelo_.lp(delta_jugador_) != delta_antes_lp_);
  st.cambio_jugador = delta_jugador_;
  st.cambio_delta = duelo_.lp(delta_jugador_) - delta_antes_lp_;
  st.reloj_segundos = duelo_.reloj_segundos();
  st.reloj_min_cfg = duelo_.reloj_minutos_cfg();
  st.reloj_corriendo = duelo_.reloj_corriendo();
  st.historial_n = duelo_.historial_n();
  st.historial_scroll = historial_scroll_;
  for (int i = 0; i < YGO_HISTORIAL_LINEAS_VIS; i++) {
    const int idx = historial_scroll_ + i;
    if (idx >= 0 && idx < duelo_.historial_n()) {
      ygo_formatear_entrada(duelo_.historial(idx), st.historial_lineas[i],
                            sizeof st.historial_lineas[i]);
    } else {
      st.historial_lineas[i][0] = '\0';
    }
  }
  for (int s = 0; s < YGO_CONTADORES_N; s++) st.contadores[s] = duelo_.contador(s);
  st.contador_sel = contador_sel_;
  return st;
}

PaginaMenu GestorYugioh::pagina() const {
  PaginaMenu p;
  if (pantalla_ == PantallaYgo::ConfirmarReset) {
    p.seccion = SeccionMenu::Dispositivo;
    p.icono = IconoMenu::Reiniciar;
    p.detalle = DetallePagina::Pregunta;
    p.opciones = confirmar_.opciones();
    p.seleccion = confirmar_.seleccion();
    p.talla_valor = 32;
    snprintf(p.rotulo, sizeof p.rotulo, "¿REINICIAR?");
    snprintf(p.texto2, sizeof p.texto2, "MANTÉN: CONFIRMAR");
    snprintf(p.texto, sizeof p.texto, "%s",
             confirmar_.seleccion() == 0 ? "NUEVO DUELO" : "TODO EL MATCH");
    snprintf(p.aviso, sizeof p.aviso, "GIRA: OPCIÓN · TOCA: VOLVER");
    return p;
  }

  p.opciones = menu_.opciones();
  p.seleccion = menu_.seleccion();
  p.detalle = DetallePagina::Subtitulo;
  const bool alguien_cero = (duelo_.lp(0) == 0 || duelo_.lp(1) == 0);
  char tiempo_txt[12];
  formatear_mm_ss(duelo_.reloj_segundos(), tiempo_txt, sizeof tiempo_txt);

  switch (menu_.seleccion()) {
    case 0:
      p.seccion = alguien_cero ? SeccionMenu::NuevaPartida : SeccionMenu::Continuar;
      p.icono = IconoMenu::Play;
      if (alguien_cero) {
        snprintf(p.rotulo, sizeof p.rotulo, "SIGUIENTE DUELO");
        snprintf(p.texto, sizeof p.texto, "%s · MANTIENE RELOJ",
                 duelo_.lp(0) == 0 ? "GANA J2" : "GANA J1");
      } else {
        snprintf(p.rotulo, sizeof p.rotulo, "SEGUIR DUELO");
        snprintf(p.texto, sizeof p.texto, "%ld A %ld LP", static_cast<long>(duelo_.lp(0)),
                 static_cast<long>(duelo_.lp(1)));
      }
      break;
    case 1:
      p.seccion = SeccionMenu::Herramientas;
      p.icono = IconoMenu::Reloj;
      snprintf(p.rotulo, sizeof p.rotulo, "RELOJ RONDA");
      snprintf(p.texto, sizeof p.texto, "%s · %s", tiempo_txt,
               duelo_.reloj_corriendo() ? "EN MARCHA" : "PAUSA");
      break;
    case 2:
      p.seccion = SeccionMenu::Continuar;
      p.icono = IconoMenu::Lista;
      snprintf(p.rotulo, sizeof p.rotulo, "HISTORIAL");
      if (duelo_.historial_n() == 0) {
        snprintf(p.texto, sizeof p.texto, "SIN CAMBIOS");
      } else {
        snprintf(p.texto, sizeof p.texto, "%d CAMBIOS · DESHACER", duelo_.historial_n());
      }
      break;
    case 3:
      p.seccion = SeccionMenu::Formato;
      p.icono = IconoMenu::Contadores;
      snprintf(p.rotulo, sizeof p.rotulo, "CONTADORES");
      snprintf(p.texto, sizeof p.texto, "M:%d  K:%d  T:%d  E:%d", duelo_.contador(0),
               duelo_.contador(1), duelo_.contador(2), duelo_.contador(3));
      break;
    case 4:
      p.seccion = SeccionMenu::Herramientas;
      p.icono = IconoMenu::Moneda;
      snprintf(p.rotulo, sizeof p.rotulo, "MONEDA");
      snprintf(p.texto, sizeof p.texto, "CARA O CRUZ");
      break;
    case 5:
      p.seccion = SeccionMenu::Herramientas;
      p.icono = IconoMenu::D6;
      snprintf(p.rotulo, sizeof p.rotulo, "DADO D6");
      snprintf(p.texto, sizeof p.texto, "1 A 4 DADOS");
      break;
    case 6:
      p.seccion = SeccionMenu::Dispositivo;
      p.icono = IconoMenu::Rejilla;
      p.detalle = DetallePagina::Valor;
      snprintf(p.rotulo, sizeof p.rotulo, "J2 GIRADO");
      snprintf(p.texto, sizeof p.texto, "%s", duelo_.j2_girado() ? "SÍ" : "NO");
      snprintf(p.pie, sizeof p.pie, "TOCA: GIRAR 180");
      break;
    case 7:
      p.seccion = SeccionMenu::Dispositivo;
      p.icono = IconoMenu::Reiniciar;
      snprintf(p.rotulo, sizeof p.rotulo, "REINICIAR");
      snprintf(p.texto, sizeof p.texto, "8000 LP / MATCH");
      break;
    case 8:
    default:
      p.seccion = SeccionMenu::NuevaPartida;
      p.icono = IconoMenu::Casa;
      snprintf(p.rotulo, sizeof p.rotulo, "MENÚ GAME PONG");
      snprintf(p.texto, sizeof p.texto, "MAGIC · SONIDOS");
      break;
  }
  return p;
}

TextosTirada GestorYugioh::textos_tirada(bool animando) const {
  const int ocultas = animando ? 1 : 0;
  if (pantalla_ == PantallaYgo::DadoD6) {
    return dado_textos(TipoDado::D6, dados_ygo_, dado_lanzado_ ? valores_dado_ : nullptr,
                       ultimas_dado_, ocultas, Idioma::Es);
  }
  return moneda_textos(moneda_lanzada_, moneda_cara_, ultimas_moneda_, ocultas, Idioma::Es);
}
