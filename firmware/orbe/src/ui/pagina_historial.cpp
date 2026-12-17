// pagina_historial.cpp — Qué pinta la pantalla HISTORIAL, sin LVGL.

#include "pagina_historial.h"

#include <stdio.h>
#include <string.h>

#include "formato_contador.h"
#include "textos.h"

// Paso 71: los marcadores, sin fila (decisión del autor): HISTORIAL es la de los números, y una
// fila de marca no tendría sitio para su icono. Se ven en Partidas y en el directo.
static bool s_visible(TipoEvento t) {
  return t != TipoEvento::Efecto && t != TipoEvento::Valor && t != TipoEvento::Marcador;
}

static int s_visibles(const Historial *h) {
  if (h == nullptr) return 0;
  int n = 0;
  for (int i = 0; i < h->eventos(); i++) n += s_visible(h->evento(i).tipo) ? 1 : 0;
  return n;
}

// El índice del evento de la fila visible k (0: el más reciente), o -1.
static int s_evento_de(const Historial &h, int k) {
  for (int i = h.eventos() - 1; i >= 0; i--) {
    if (!s_visible(h.evento(i).tipo)) continue;
    if (k == 0) return i;
    k--;
  }
  return -1;
}

int historial_filas(const Historial *h, const Partida &p, bool resumen) {
  return (resumen ? p.jugadores() : 0) + s_visibles(h);
}

// El orden del resumen (decisión 18): el ganador; los que siguen en pie, de más a menos en el
// contador principal; y los que cayeron, del último al primero.
static int s_orden(const Historial *h, const Partida &p, int (&orden)[JUGADORES_MAX]) {
  const ResultadoPartida r = partida_resultado(p);
  const int n = p.jugadores();
  int k = 0;
  bool puesto[JUGADORES_MAX] = {};
  if (r.estado == EstadoPartida::Gana && r.ganador >= 0 && r.ganador < n) {
    orden[k++] = r.ganador;
    puesto[r.ganador] = true;
  }
  for (;;) {   // en pie, por valor
    int mejor = -1;
    for (int j = 0; j < n; j++) {
      if (puesto[j] || p.jugador(j).ha_perdido()) continue;
      if (mejor < 0 || p.valor(j, p.principal()) > p.valor(mejor, p.principal())) mejor = j;
    }
    if (mejor < 0) break;
    orden[k++] = mejor;
    puesto[mejor] = true;
  }
  for (;;) {   // fuera, el último en caer antes
    int mejor = -1, en_mejor = -1;
    for (int j = 0; j < n; j++) {
      if (puesto[j]) continue;
      const int en = h != nullptr ? h->eliminado_en(j) : -1;
      if (mejor < 0 || en > en_mejor) {
        mejor = j;
        en_mejor = en;
      }
    }
    if (mejor < 0) break;
    orden[k++] = mejor;
    puesto[mejor] = true;
  }
  return k;
}

static void s_jn(int j, Idioma i, char (&buf)[4]) {
  const char c = static_cast<char>('1' + (j < 0 ? 0 : (j > 8 ? 8 : j)));
  snprintf(buf, sizeof buf, "%s%c", texto(Texto::PrefijoJugador, i), c);
}

// "T7", "12:04" o, desde la hora, "1H02" (horas y minutos: "1:02:03" no cabe delante del
// círculo).
static void s_momento(const Evento &e, bool tiempo, char *buf, size_t tam) {
  if (!tiempo && e.turno > 0) {
    snprintf(buf, tam, "T%u", (unsigned)e.turno);
  } else if (e.t_s >= 3600) {
    const unsigned long h = e.t_s / 3600 > 9 ? 9 : e.t_s / 3600;
    snprintf(buf, tam, "%luH%02lu", h, (unsigned long)((e.t_s / 60) % 60));
  } else {
    historial_duracion(e.t_s, buf, tam);
  }
}

// "−3" (U+2212) o "+2".
static void s_cambio(int d, char *buf, size_t tam) {
  if (d > 99999) d = 99999;   // no pasa (el rango es -99..999): solo para que quepa
  if (d < -99999) d = -99999;
  if (d < 0) {
    snprintf(buf, tam, "\xE2\x88\x92%d", -d);
  } else {
    snprintf(buf, tam, "+%d", d);
  }
}

static int s_ancho(AnchoHistorial ancho, const char *t, int talla) {
  if (ancho == nullptr || t == nullptr || t[0] == '\0') return 0;
  const int a = ancho(t, talla);
  return a < 0 ? 0 : a;
}

// Pone en f los trozos seguidos desde x.
static void s_trozos(FilaHistorial &f, int x, AnchoHistorial ancho) {
  for (int k = 0; k < HISTORIAL_TROZOS; k++) {
    f.trozo_x[k] = x;
    x += s_ancho(ancho, f.trozo[k], 14);
  }
}

// Una fila de jugador y texto: "TURNO DE J3" / "P3 TURN"; con nombre (paso 62, solo PASAR),
// "TURNO DE ANA".
static void s_texto_jugador(FilaHistorial &f, Texto t, int j, Idioma i,
                            const char *nombre = nullptr) {
  char jn[4];
  s_jn(j, i, jn);
  const char *quien = nombre != nullptr && nombre[0] != '\0' ? nombre : jn;
  if (texto_jugador_delante(t, i)) {
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s %s", quien, texto(t, i));
  } else {
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s %s", texto(t, i), quien);
  }
}

// Paso 62: si las filas de PASAR llevan el nombre: con ancho, algún nombre y la de todos los que
// lo tienen en HISTORIAL_TURNO_NOMBRE_MAX ("todos o ninguno").
static bool s_turno_con_nombres(const Partida &p, Idioma i, AnchoHistorial ancho) {
  if (ancho == nullptr) return false;
  bool alguno = false;
  for (int j = 0; j < p.jugadores() && j < JUGADORES_MAX; j++) {
    const char *n = p.config().nombres[j];
    if (n[0] == '\0') continue;
    alguno = true;
    FilaHistorial f;
    s_texto_jugador(f, Texto::FilaTurno, j, i, n);
    if (ancho(f.trozo[0], 14) > HISTORIAL_TURNO_NOMBRE_MAX) return false;
  }
  return alguno;
}

static const char *s_etiqueta(const DefinicionJuego &def, int k) {
  if (k < 0 || k >= def.n_contadores || k >= CONTADORES_MAX) return "";
  return juego_texto(def.contadores[k].etiqueta_mesa);
}

static FilaHistorial s_fila_evento(const Historial &h, int ev, const Partida &p, bool tiempo,
                                   Idioma i, AnchoHistorial ancho) {
  FilaHistorial f;
  f.hay = true;
  const Evento &e = h.evento(ev);
  const DefinicionJuego &def = p.definicion();
  const ConfigPartida &cfg = p.config();
  s_momento(e, tiempo, f.izq, sizeof f.izq);
  const auto circulo = [&](int j) {
    if (j < 0 || j >= p.jugadores()) return;
    f.color = cfg.colores[j];
    s_jn(j, i, f.circulo);
  };
  switch (e.tipo) {
    case TipoEvento::Cambio: {
      const Evento &s = h.evento(ev + 1);
      const bool efecto = ev + 1 < h.eventos() && s.tipo == TipoEvento::Efecto && s.jugador == e.jugador;
      // Con el efecto, se ve lo de las vidas (lo que de verdad le cuesta a la víctima).
      const int k = efecto ? s.contador : e.contador;
      const int d = efecto ? s.delta : e.delta;
      const int v = efecto ? s.valor : e.valor;
      s_cambio(d, f.numero, sizeof f.numero);
      f.numero_cambio = true;
      if (k >= 0 && k < def.n_contadores) f.numero_malo = formato_cambio_malo(def.contadores[k], d);
      const int x = HISTORIAL_NUMERO_X + s_ancho(ancho, f.numero, 24) + HISTORIAL_DETALLE_HUECO;
      if (e.rival >= 0) {
        circulo(e.rival);   // quien ataca
        snprintf(f.trozo[0], sizeof f.trozo[0], "%s > ", s_etiqueta(def, e.contador));
        char jn[4];
        s_jn(e.jugador, i, jn);
        snprintf(f.trozo[1], sizeof f.trozo[1], "%s", jn);
        f.trozo_color = e.jugador >= 0 && e.jugador < p.jugadores() ? cfg.colores[e.jugador] : -1;
        snprintf(f.trozo[2], sizeof f.trozo[2], " \xC2\xB7 %d", v);
      } else {
        circulo(e.jugador);
        snprintf(f.trozo[0], sizeof f.trozo[0], "%s %d", s_etiqueta(def, e.contador), e.valor);
      }
      s_trozos(f, x, ancho);
      return f;
    }
    case TipoEvento::Pasar:
      circulo(e.jugador);
      s_texto_jugador(f, Texto::FilaTurno, e.jugador, i,
                      s_turno_con_nombres(p, i, ancho) && e.jugador >= 0 &&
                              e.jugador < JUGADORES_MAX
                          ? cfg.nombres[e.jugador]
                          : nullptr);
      break;
    case TipoEvento::Empieza:
      circulo(e.jugador);
      s_texto_jugador(f, Texto::FilaEmpieza, e.jugador, i);
      break;
    case TipoEvento::Fuera:
      circulo(e.jugador);
      s_texto_jugador(f, Texto::FilaFuera, e.jugador, i);
      f.tono = TonoFila::Fuera;
      break;
    case TipoEvento::Vuelve:
      circulo(e.jugador);
      s_texto_jugador(f, Texto::FilaVuelve, e.jugador, i);
      break;
    case TipoEvento::Fin:
      f.tono = TonoFila::Oro;
      if (e.jugador >= 0) {
        circulo(e.jugador);
        s_texto_jugador(f, Texto::FilaGana, e.jugador, i);
      } else {
        snprintf(f.trozo[0], sizeof f.trozo[0], "%s", texto(Texto::Empate, i));
      }
      break;
    case TipoEvento::Corregir:
      snprintf(f.trozo[0], sizeof f.trozo[0], "%s", texto(Texto::Corregir, i));
      break;
    case TipoEvento::Reanuda:
      snprintf(f.trozo[0], sizeof f.trozo[0], "%s", texto(Texto::FilaReanuda, i));
      break;
    case TipoEvento::Efecto:
    case TipoEvento::Valor:
    case TipoEvento::Marcador: break;   // sin fila (paso 71)
  }
  s_trozos(f, HISTORIAL_TEXTO_X, ancho);
  return f;
}

static FilaHistorial s_fila_resumen(const Historial *h, const Partida &p, int j, bool tiempo,
                                    Idioma i, AnchoHistorial ancho) {
  FilaHistorial f;
  f.hay = true;
  const ResultadoPartida r = partida_resultado(p);
  f.color = p.config().colores[j];
  f.circulo_x = HISTORIAL_RESUMEN_CIRCULO_X;
  s_jn(j, i, f.circulo);
  snprintf(f.numero, sizeof f.numero, "%d", p.valor(j, p.principal()));
  f.numero_x = HISTORIAL_RESUMEN_NUMERO_X - s_ancho(ancho, f.numero, 24) / 2;
  if (r.estado == EstadoPartida::Gana && r.ganador == j) {
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s", texto(Texto::FilaGana, i));
    f.tono = TonoFila::Oro;
  } else if (p.jugador(j).ha_perdido()) {
    char cuando[12] = "";
    const int en = h != nullptr ? h->eliminado_en(j) : -1;
    if (en >= 0) s_momento(h->evento(en), tiempo, cuando, sizeof cuando);
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s%s%s", texto(Texto::FilaFuera, i),
             cuando[0] != '\0' ? " " : "", cuando);
    f.tono = TonoFila::Fuera;
  } else if (r.estado == EstadoPartida::Empate) {
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s", texto(Texto::Empate, i));
    f.tono = TonoFila::Oro;
  } else {
    snprintf(f.trozo[0], sizeof f.trozo[0], "%s",
             s_etiqueta(p.definicion(), p.principal().indice));
  }
  s_trozos(f, HISTORIAL_RESUMEN_TEXTO_X, ancho);
  return f;
}

PaginaHistorial pagina_historial(const Historial *h, const Partida &p, bool resumen,
                                 int seleccion, bool tiempo, bool modo, Idioma i,
                                 AnchoHistorial ancho) {
  PaginaHistorial pg;
  snprintf(pg.titulo, sizeof pg.titulo, "%s", texto(Texto::Historial, i));
  const int n = historial_filas(h, p, resumen);
  const int n_resumen = resumen ? p.jugadores() : 0;
  if (n == 0) {
    snprintf(pg.pie, sizeof pg.pie, "%s", texto(Texto::SinCambios, i));
    return pg;
  }
  if (seleccion < 0) seleccion = 0;
  if (seleccion >= n) seleccion = n - 1;
  int ini = seleccion - HISTORIAL_FILAS / 2;
  if (ini > n - HISTORIAL_FILAS) ini = n - HISTORIAL_FILAS;
  if (ini < 0) ini = 0;
  int orden[JUGADORES_MAX] = {};
  if (resumen) s_orden(h, p, orden);
  for (int k = 0; k < HISTORIAL_FILAS && ini + k < n; k++) {
    const int fila = ini + k;
    if (fila < n_resumen) {
      pg.filas[k] = s_fila_resumen(h, p, orden[fila], tiempo, i, ancho);
    } else {
      pg.filas[k] = s_fila_evento(*h, s_evento_de(*h, fila - n_resumen), p, tiempo, i, ancho);
    }
    if (fila == seleccion) {
      pg.marcada = k;
      pg.marca_color = pg.filas[k].color;
    }
  }
  if (modo) {
    snprintf(pg.pie, sizeof pg.pie, "%s", texto(tiempo ? Texto::HistorialTiempo : Texto::HistorialTurno, i));
  } else {
    snprintf(pg.pie, sizeof pg.pie, "%d / %d", (seleccion + 1) % 10000, n % 10000);
  }
  if (n > HISTORIAL_FILAS) {
    pg.barra = true;
    int alto = HISTORIAL_BARRA_ALTO * HISTORIAL_FILAS / n;
    if (alto < HISTORIAL_BARRA_MIN) alto = HISTORIAL_BARRA_MIN;
    pg.barra_alto = alto;
    pg.barra_y = HISTORIAL_BARRA_Y0 + (HISTORIAL_BARRA_ALTO - alto) * seleccion / (n - 1);
  }
  return pg;
}
