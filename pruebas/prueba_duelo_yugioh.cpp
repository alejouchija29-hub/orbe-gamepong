// prueba_duelo_yugioh.cpp — Pruebas en el PC de duelo_yugioh, HubGamePong, GestorYugioh y sonido_config.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "app/duelo_yugioh.h"
#include "app/sonido_config.h"
#include "ui/gestor_yugioh.h"

#include "comprobar.h"

namespace {

uint32_t rng_fijo() { return 0x12345678u; }

void escribir_u16(uint8_t *p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFFu);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
}

void escribir_u32(uint8_t *p, uint32_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFFu);
  p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
  p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

size_t construir_wav_prueba(uint8_t *buf, uint32_t sr, uint16_t ch, uint16_t bits,
                            size_t frames, bool con_chunk_extra) {
  const size_t data_bytes = frames * ch * (bits / 8u);
  size_t off = 12;
  memcpy(buf, "RIFF", 4);
  memcpy(buf + 8, "WAVE", 4);

  if (con_chunk_extra) {
    memcpy(buf + off, "JUNK", 4);
    escribir_u32(buf + off + 4, 4);
    memset(buf + off + 8, 0, 4);
    off += 12;
  }

  memcpy(buf + off, "fmt ", 4);
  escribir_u32(buf + off + 4, 16);
  escribir_u16(buf + off + 8, 1);
  escribir_u16(buf + off + 10, ch);
  escribir_u32(buf + off + 12, sr);
  escribir_u32(buf + off + 16, sr * ch * (bits / 8u));
  escribir_u16(buf + off + 20, static_cast<uint16_t>(ch * (bits / 8u)));
  escribir_u16(buf + off + 22, bits);
  off += 24;

  memcpy(buf + off, "data", 4);
  escribir_u32(buf + off + 4, static_cast<uint32_t>(data_bytes));
  memset(buf + off + 8, 0x11, data_bytes);
  off += 8 + data_bytes;

  escribir_u32(buf + 4, static_cast<uint32_t>(off - 8));
  return off;
}

}  // namespace

static void prueba_duelo_basico() {
  DueloYugioh d;
  COMPROBAR(d.lp(0) == 8000);
  COMPROBAR(d.lp(1) == 8000);
  COMPROBAR(d.activo() == 0);
  COMPROBAR(d.escala() == 100);

  const int esperadas[YGO_ESCALAS_N] = {100, 500, 1000, 50, 10};
  for (int i = 0; i < YGO_ESCALAS_N; i++) {
    COMPROBAR(d.escala() == esperadas[i]);
    d.ciclar_escala();
  }
  COMPROBAR(d.escala() == 100);

  // 5 cifras y saturación [0, 99999]
  bool tope = false;
  COMPROBAR(d.sumar_lp(15000, tope));
  COMPROBAR(!tope);
  COMPROBAR(d.lp(0) == 23000);
  COMPROBAR(d.sumar_lp(90000, tope));
  COMPROBAR(tope);
  COMPROBAR(d.lp(0) == YGO_LP_MAX);
  COMPROBAR(!d.sumar_lp(500, tope));
  COMPROBAR(tope);

  // Redondeo oficial Konami hacia arriba al dividir entre 2
  d.reiniciar_duelo(false);
  int32_t antes = 0, despues = 0;
  COMPROBAR(d.sumar_lp(-7875, tope));   // queda 125
  COMPROBAR(d.dividir_mitad(antes, despues));
  COMPROBAR(antes == 125 && despues == 63);
  COMPROBAR(d.dividir_mitad(antes, despues));
  COMPROBAR(antes == 63 && despues == 32);
  COMPROBAR(d.sumar_lp(-31, tope));     // queda 1
  d.registrar_cambio(0, 32, 1, TipoAccionYgo::Delta);
  COMPROBAR(d.dividir_mitad(antes, despues));
  COMPROBAR(antes == 1 && despues == 1);

  COMPROBAR(d.deshacer());
  COMPROBAR(d.lp(0) == 32);
  COMPROBAR(d.deshacer());
  COMPROBAR(d.lp(0) == 63);

  // Anillo de historial máximo 32 entradas
  d.reiniciar_duelo(true);
  for (int k = 0; k < 35; k++) {
    d.registrar_cambio(0, 8000 - k * 100, 8000 - (k + 1) * 100, TipoAccionYgo::Delta);
  }
  COMPROBAR(d.historial_n() == YGO_HISTORIAL_MAX);
  char buf[36];
  ygo_formatear_entrada(d.historial(0), buf, sizeof buf);
  COMPROBAR(igual(buf, "J1 -100 (4500)"));

  // Siguiente duelo mantiene reloj y sube victorias Bo3 hasta 2
  d.elegir_jugador(1);
  COMPROBAR(d.sumar_lp(-8000, tope));
  COMPROBAR(d.lp(1) == 0);
  d.reloj_alternar(1000);
  d.reloj_tic(61000);   // 44:00 restante
  d.siguiente_duelo();
  COMPROBAR(d.victorias(0) == 1);
  COMPROBAR(d.victorias(1) == 0);
  COMPROBAR(d.lp(0) == 8000 && d.lp(1) == 8000);
  COMPROBAR(d.reloj_segundos() == 44u * 60u);
  COMPROBAR(d.historial_n() == 0);

  d.reiniciar_duelo(false);
  COMPROBAR(d.victorias(0) == 0 && d.victorias(1) == 0);
  COMPROBAR(!d.reloj_corriendo());
  COMPROBAR(d.reloj_segundos() == 45u * 60u);
}

static void prueba_reloj_contadores_guardado() {
  DueloYugioh d;
  d.reloj_ajustar_minutos(20);
  COMPROBAR(d.reloj_minutos_cfg() == YGO_RELOJ_MAX_MIN);
  d.reloj_ajustar_minutos(-100);
  COMPROBAR(d.reloj_minutos_cfg() == YGO_RELOJ_MIN_MIN);   // 5 min

  d.reloj_ajustar_minutos(1);   // 10 min
  COMPROBAR(d.reloj_minutos_cfg() == 10);
  d.reloj_alternar(100);
  d.reloj_ajustar_minutos(5);   // bloqueado mientras corre
  COMPROBAR(d.reloj_minutos_cfg() == 10);

  const EventoRelojYgo e1 = d.reloj_tic(100u + 5u * 60000u);   // justo en 5:00
  COMPROBAR(e1.aviso_5min);
  COMPROBAR(!e1.aviso_cero);
  const EventoRelojYgo e2 = d.reloj_tic(100u + 10u * 60000u);  // 00:00
  COMPROBAR(e2.aviso_cero);
  COMPROBAR(!d.reloj_corriendo());
  COMPROBAR(d.reloj_segundos() == 0);

  bool tope = false;
  COMPROBAR(d.sumar_contador(0, 120, tope));
  COMPROBAR(tope && d.contador(0) == YGO_CONTADOR_MAX);
  COMPROBAR(igual(ygo_contador_nombre(0), "MAGIA"));
  COMPROBAR(igual(ygo_contador_nombre(3), "EXTRA"));
  d.cero_contador(0);
  COMPROBAR(d.contador(0) == 0);

  d.reiniciar_duelo(false);
  d.reloj_ajustar_minutos(8);   // 10 + 40 = 50 min
  d.elegir_jugador(1);
  d.ciclar_escala();            // 500
  d.set_j2_girado(true);
  d.sumar_lp(-1500, tope);
  d.sumar_contador(2, 7, tope);

  uint8_t raw[YGO_GUARDADO_TAM];
  d.serializar(raw);

  DueloYugioh d2;
  COMPROBAR(d2.deserializar(raw, sizeof raw, 5000));
  COMPROBAR(d2.lp(0) == 8000 && d2.lp(1) == 6500);
  COMPROBAR(d2.activo() == 1 && d2.escala() == 500);
  COMPROBAR(d2.j2_girado());
  COMPROBAR(d2.contador(2) == 7);
  COMPROBAR(d2.reloj_minutos_cfg() == 50);
  COMPROBAR(!d2.deserializar(raw, 10, 5000));
}

static void prueba_hub_y_gestor_ygo() {
  ConfigSonido cfg;
  HubGamePong hub(0);
  Entrada e_rueda{TipoEntrada::Rueda};
  e_rueda.pasos = 1;
  ReaccionHub rh = hub.atender(e_rueda, cfg);
  COMPROBAR(rh.sonido == SonidoCueYgo::ClicDial);
  COMPROBAR(hub.seleccion() == 1);

  Entrada e_toque{TipoEntrada::Toque};
  rh = hub.atender(e_toque, cfg);
  COMPROBAR(rh.accion == AccionHub::AbrirYugioh);

  hub.atender(e_rueda, cfg);   // -> SONIDO
  rh = hub.atender(e_toque, cfg);
  COMPROBAR(rh.sonido_cambiado && cfg.volumen == 3);
  rh = hub.atender(e_toque, cfg);
  COMPROBAR(rh.sonido_cambiado && cfg.volumen == 0);

  hub.atender(e_rueda, cfg);   // -> CLIC DIAL
  rh = hub.atender(e_toque, cfg);
  COMPROBAR(rh.sonido_cambiado && !cfg.clic_dial);

  GestorYugioh g(rng_fijo);
  Entrada g_rueda{TipoEntrada::Rueda};
  g_rueda.pasos = -5;
  ReaccionYgo ry = g.atender(g_rueda, 1000);
  COMPROBAR(g.duelo().lp(0) == 7500);
  COMPROBAR(ry.sonido == SonidoCueYgo::ClicDial);
  COMPROBAR(g.estado_vista().hay_cambio && g.estado_vista().cambio_delta == -500);

  // Audio diferido a los 650 ms, historial a los 1800 ms
  ry = g.tic(1000 + YGO_AUDIO_DEMORA_MS);
  COMPROBAR(ry.sonido == SonidoCueYgo::BajadaLp);
  COMPROBAR(g.duelo().historial_n() == 0);
  ry = g.tic(1000 + YGO_CAMBIO_DEMORA_MS);
  COMPROBAR(g.duelo().historial_n() == 1);

  // Tocar píldora derecha (/2)
  Entrada e_mitad{TipoEntrada::Toque};
  e_mitad.x = 100;
  e_mitad.y = 0;
  ry = g.atender(e_mitad, 3000);
  COMPROBAR(g.duelo().lp(0) == 3750);
  COMPROBAR(ry.sonido == SonidoCueYgo::BajadaLp);
  COMPROBAR(ry.guardar_ya);

  // Bloqueo de mesa por pulsación larga
  Entrada e_larga{TipoEntrada::PulsacionLarga};
  g.atender(e_larga, 3500);
  COMPROBAR(g.estado_vista().bloqueado);
  g.atender(g_rueda, 3600);
  COMPROBAR(g.duelo().lp(0) == 3750);   // protegido
  g.atender(e_larga, 3700);
  COMPROBAR(!g.estado_vista().bloqueado);

  // Bajar a 0 LP dispara CeroLp inmediato
  g_rueda.pasos = -40;
  ry = g.atender(g_rueda, 4000);
  COMPROBAR(g.duelo().lp(0) == 0);
  COMPROBAR(ry.sonido == SonidoCueYgo::CeroLp);
  COMPROBAR(ry.guardar_ya);

  // Menú -> ConfirmarReset: toque vuelve sin borrar, pulsación larga resetea
  Entrada e_centro{TipoEntrada::Toque};
  e_centro.x = 0;
  e_centro.y = 0;
  ry = g.atender(e_centro, 4200);
  COMPROBAR(g.pantalla() == PantallaYgo::MenuModo);
  Entrada e_nav{TipoEntrada::Rueda};
  e_nav.pasos = 7;   // Reiniciar
  g.atender(e_nav, 4300);
  g.atender(e_toque, 4400);
  COMPROBAR(g.pantalla() == PantallaYgo::ConfirmarReset);
  g.atender(e_larga, 4500);
  COMPROBAR(g.pantalla() == PantallaYgo::LpDual);
  COMPROBAR(g.duelo().lp(0) == 8000 && g.duelo().lp(1) == 8000);
}

static void prueba_sonido_config() {
  ConfigSonido c;
  c.volumen = 2;
  c.clic_dial = false;
  uint8_t raw[4];
  sonido_config_serializar(c, raw);
  ConfigSonido leida;
  COMPROBAR(sonido_config_deserializar(raw, sizeof raw, leida));
  COMPROBAR(leida == c);

  raw[0] = 0x00;
  COMPROBAR(!sonido_config_deserializar(raw, sizeof raw, leida));

  SonidoId id = SonidoId::DialClic;
  COMPROBAR(sonido_por_slug("yugioh_bajar", id) && id == SonidoId::YugiohBajar);
  COMPROBAR(!sonido_por_slug("desconocido", id));
  char ruta[48];
  COMPROBAR(sonido_ruta_wav(SonidoId::MagicDano, false, ruta, sizeof ruta));
  COMPROBAR(igual(ruta, "/sonidos/magic_dano.wav"));

  uint8_t wav[512];
  const size_t n = construir_wav_prueba(wav, 16000, 1, 16, 100, true);
  const WavInfo info = sonido_leer_wav(wav, n);
  COMPROBAR(info.valido && info.sample_rate == 16000 && info.canales == 1 && info.n_frames == 100);
  const size_t n8 = construir_wav_prueba(wav, 16000, 1, 8, 100, false);
  COMPROBAR(!sonido_leer_wav(wav, n8).valido);

  // Base64: "Hola!" -> "SG9sYSE=" (1 padding), "Ho" -> "SG8=" (1 pad), "H" -> "SA==" (2 pad), "Hol" -> "SG9s" (0 pad)
  uint8_t dec[16];
  size_t esc = 0;
  COMPROBAR(sonido_base64_decodificar("SG9sYSE=", 8, dec, sizeof dec, esc) && esc == 5);
  COMPROBAR(memcmp(dec, "Hola!", 5) == 0);
  COMPROBAR(sonido_base64_decodificar("SA==", 4, dec, sizeof dec, esc) && esc == 1 && dec[0] == 'H');
  COMPROBAR(sonido_base64_decodificar("SG9s", 4, dec, sizeof dec, esc) && esc == 3);
  COMPROBAR(!sonido_base64_decodificar("SG9s=", 5, dec, sizeof dec, esc));
  COMPROBAR(!sonido_base64_decodificar("$$==", 4, dec, sizeof dec, esc));
}

int main() {
  prueba_duelo_basico();
  prueba_reloj_contadores_guardado();
  prueba_hub_y_gestor_ygo();
  prueba_sonido_config();
  return comprobar_resumen("prueba_duelo_yugioh");
}
