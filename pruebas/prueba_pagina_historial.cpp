// prueba_pagina_historial.cpp — Qué pinta HISTORIAL (paso 60, ui/pagina_historial): las filas de
// cada evento (cambio, comandante con su efecto, turno, fuera, gana, empate, corregir, se
// reanuda), lo más reciente arriba, la ventana de cinco y la marca, el pie, la barrita, turno o
// tiempo, el resumen del fin en su orden, los dos idiomas y que la fila más ancha cabe en el
// círculo con todos los juegos publicados.

#include <cmath>
#include <cstdio>
#include <string>

#include "app/historial.h"
#include "ui/pagina_historial.h"
#include "ui/textos.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

static int s_ancho(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : montserrat_texto_24, t);
}

static Evento s_ev[HISTORIAL_EVENTOS_MAX];

static Evento ev(TipoEvento t, int j, int c, int r, int d, int v, uint32_t s, int n) {
  Evento e;
  e.tipo = t;
  e.jugador = (int8_t)j;
  e.contador = (int8_t)c;
  e.rival = (int8_t)r;
  e.delta = d;
  e.valor = (int16_t)v;
  e.t_s = s;
  e.turno = (uint16_t)n;
  return e;
}

static Partida s_partida() {
  ConfigPartida c = config_de_serie(juego_magic());
  c.turnos = true;
  return Partida(juego_magic(), c);
}

// La partida corta de siempre: empieza J2, J1 −5, pasa a J3, J3 hace 3 de comandante a J1 (−3
// vidas), J4 cae.
static void s_partida_corta(Historial &h) {
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(historial_cabecera(s_partida()));
  h.apuntar(ev(TipoEvento::Empieza, 1, -1, -1, 0, 0, 0, 1));
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_VIDAS, -1, -5, 35, 30, 1));
  h.apuntar(ev(TipoEvento::Pasar, 2, -1, -1, 60, 0, 60, 2));
  h.apuntar(ev(TipoEvento::Cambio, 0, MAGIC_COMANDANTE, 2, 3, 3, 90, 2));
  h.apuntar(ev(TipoEvento::Efecto, 0, MAGIC_VIDAS, -1, -3, 32, 90, 2));
  h.apuntar(ev(TipoEvento::Cambio, 3, MAGIC_VIDAS, -1, -40, 0, 100, 2));
  h.apuntar(ev(TipoEvento::Fuera, 3, MAGIC_VIDAS, -1, 0, 0, 100, 2));
}

static std::string trozos(const FilaHistorial &f) {
  return std::string(f.trozo[0]) + f.trozo[1] + f.trozo[2];
}

static void prueba_filas() {
  Historial h;
  s_partida_corta(h);
  const Partida p = s_partida();
  COMPROBAR(historial_filas(&h, p, false) == 6);   // sin el efecto
  COMPROBAR(historial_filas(&h, p, true) == 10);
  COMPROBAR(historial_filas(nullptr, p, false) == 0);
  PaginaHistorial pg = pagina_historial(&h, p, false, 0, false, false, ES, s_ancho);
  COMPROBAR(igual(pg.titulo, "HISTORIAL") && igual(pg.pie, "1 / 6"));
  COMPROBAR(pg.marcada == 0 && pg.barra);
  // Arriba, lo más reciente: J4 FUERA, en coral, con su círculo.
  const FilaHistorial &f0 = pg.filas[0];
  COMPROBAR(igual(f0.izq, "T2") && igual(f0.circulo, "J4") && f0.color == 3);
  COMPROBAR(trozos(f0) == "J4 FUERA" && f0.tono == TonoFila::Fuera && igual(f0.numero, ""));
  COMPROBAR(pg.marca_color == 3);
  // J4 −40: "VIDAS 0", rojo.
  const FilaHistorial &f1 = pg.filas[1];
  COMPROBAR(igual(f1.numero, "\xE2\x88\x92" "40") && f1.numero_malo && f1.numero_cambio);
  COMPROBAR(trozos(f1) == "VIDAS 0" && igual(f1.circulo, "J4"));
  COMPROBAR(f1.trozo_x[0] == HISTORIAL_NUMERO_X + s_ancho(f1.numero, 24) + HISTORIAL_DETALLE_HUECO);
  // El comandante: el círculo, quien ataca (J3); el cambio, el de las vidas (−3); "CMDR > J1 · 32"
  // con J1 en su color.
  const FilaHistorial &f2 = pg.filas[2];
  COMPROBAR(igual(f2.circulo, "J3") && f2.color == 2 && igual(f2.numero, "\xE2\x88\x92" "3"));
  COMPROBAR(igual(f2.trozo[0], "CMDR > ") && igual(f2.trozo[1], "J1") &&
            igual(f2.trozo[2], " \xC2\xB7 32"));
  COMPROBAR(f2.trozo_color == 0);
  COMPROBAR(f2.trozo_x[1] == f2.trozo_x[0] + s_ancho("CMDR > ", 14));
  // El PASAR y el empieza.
  COMPROBAR(trozos(pg.filas[3]) == "TURNO DE J3" && pg.filas[3].trozo_x[0] == HISTORIAL_TEXTO_X);
  COMPROBAR(trozos(pg.filas[4]) == "VIDAS 35" && igual(pg.filas[4].izq, "T1"));
  // Tiempo en vez de turno.
  pg = pagina_historial(&h, p, false, 0, true, false, ES, s_ancho);
  COMPROBAR(igual(pg.filas[0].izq, "1:40") && igual(pg.filas[4].izq, "0:30"));
  // En inglés.
  pg = pagina_historial(&h, p, false, 5, false, false, EN, s_ancho);
  COMPROBAR(igual(pg.titulo, "HISTORY") && igual(pg.pie, "6 / 6"));
  COMPROBAR(pg.marcada == 4 && trozos(pg.filas[4]) == "P2 STARTS");
  COMPROBAR(trozos(pg.filas[2]) == "P3 TURN");
  COMPROBAR(trozos(pg.filas[0]) == "VIDAS 0");   // la etiqueta, la del juego (paso 63)
  // El pie con el modo.
  COMPROBAR(igual(pagina_historial(&h, p, false, 0, true, true, ES, s_ancho).pie, "TIEMPO"));
  COMPROBAR(igual(pagina_historial(&h, p, false, 0, false, true, EN, s_ancho).pie, "TURN"));
  // Sin nada.
  const PaginaHistorial vacia = pagina_historial(nullptr, p, false, 0, false, false, ES, s_ancho);
  COMPROBAR(igual(vacia.pie, "SIN CAMBIOS") && vacia.marcada == -1 && !vacia.filas[0].hay);
}

static void prueba_otras() {
  Historial h;
  s_partida_corta(h);
  h.apuntar(ev(TipoEvento::Vuelve, 3, MAGIC_VIDAS, -1, 0, 0, 110, 2));
  Evento fin = ev(TipoEvento::Fin, 0, -1, -1, 0, 0, 120, 2);
  h.apuntar(fin);
  h.apuntar(ev(TipoEvento::Corregir, -1, -1, -1, 0, 0, 130, 2));
  h.apuntar(ev(TipoEvento::Reanuda, -1, -1, -1, 0, 0, 4000, 2));
  h.apuntar(ev(TipoEvento::Valor, 1, 0, -1, 0, 30, 4000, 2));   // sin fila
  h.apuntar(ev(TipoEvento::Fin, -1, -1, -1, 0, 0, 4000, 2));
  const Partida p = s_partida();
  const PaginaHistorial pg = pagina_historial(&h, p, false, 0, true, false, ES, s_ancho);
  COMPROBAR(trozos(pg.filas[0]) == "EMPATE" && pg.filas[0].tono == TonoFila::Oro && pg.filas[0].color == -1);
  COMPROBAR(trozos(pg.filas[1]) == "SE REANUDA" && igual(pg.filas[1].izq, "1H06"));
  COMPROBAR(trozos(pg.filas[2]) == "CORREGIR");
  COMPROBAR(trozos(pg.filas[3]) == "GANA J1" && pg.filas[3].tono == TonoFila::Oro);
  COMPROBAR(trozos(pg.filas[4]) == "J4 VUELVE");
  COMPROBAR(pg.marca_color == -1);
}

static void prueba_ventana() {
  Historial h;
  h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
  h.empezar(historial_cabecera(s_partida()));
  for (int k = 0; k < 300; k++) {
    h.apuntar(ev(TipoEvento::Cambio, k % 4, MAGIC_VIDAS, -1, -1, 39 - k / 4, (uint32_t)k, 1 + k / 6));
  }
  const Partida p = s_partida();
  for (int sel : {0, 1, 2, 150, 298, 299}) {
    const PaginaHistorial pg = pagina_historial(&h, p, false, sel, false, false, ES, s_ancho);
    const int esperada = sel < 2 ? sel : (sel > 297 ? sel - 295 : 2);
    COMPROBAR(pg.marcada == esperada);
    COMPROBAR(pg.barra && pg.barra_alto == HISTORIAL_BARRA_MIN);
    COMPROBAR(pg.barra_y >= HISTORIAL_BARRA_Y0 &&
              pg.barra_y + pg.barra_alto <= HISTORIAL_BARRA_Y0 + HISTORIAL_BARRA_ALTO);
  }
  COMPROBAR(pagina_historial(&h, p, false, 0, false, false, ES, s_ancho).barra_y == HISTORIAL_BARRA_Y0);
  COMPROBAR(pagina_historial(&h, p, false, 299, false, false, ES, s_ancho).barra_y ==
            HISTORIAL_BARRA_Y0 + HISTORIAL_BARRA_ALTO - HISTORIAL_BARRA_MIN);
  COMPROBAR(igual(pagina_historial(&h, p, false, 299, false, false, ES, s_ancho).pie, "300 / 300"));
  // Una sola fila: sin barra.
  Historial u;
  s_partida_corta(u);
  u.deshacer_pasar();
  const PaginaHistorial pg = pagina_historial(&u, p, false, 0, false, false, ES, s_ancho);
  COMPROBAR(!pg.barra && pg.filas[1].hay && !pg.filas[2].hay);
}

static void prueba_resumen() {
  Historial h;
  s_partida_corta(h);
  h.apuntar(ev(TipoEvento::Fuera, 2, MAGIC_VIDAS, -1, 0, 0, 1900, 9));
  Partida p = s_partida();
  p.sumar(3, p.principal(), -40);   // J4 fuera el primero
  p.sumar(2, p.principal(), -40);   // J3 después
  p.sumar(1, p.principal(), -40);   // J2, sin Fuera apuntado
  PaginaHistorial pg = pagina_historial(&h, p, true, 0, false, false, ES, s_ancho);
  COMPROBAR(igual(pg.filas[0].circulo, "J1") && igual(pg.filas[0].numero, "40"));
  COMPROBAR(trozos(pg.filas[0]) == "GANA" && pg.filas[0].tono == TonoFila::Oro);
  COMPROBAR(pg.filas[0].circulo_x == HISTORIAL_RESUMEN_CIRCULO_X);
  COMPROBAR(pg.filas[0].numero_x == HISTORIAL_RESUMEN_NUMERO_X - s_ancho("40", 24) / 2);
  COMPROBAR(trozos(pg.filas[1]) == "FUERA T9" && igual(pg.filas[1].circulo, "J3"));
  COMPROBAR(trozos(pg.filas[2]) == "FUERA T2" && igual(pg.filas[2].circulo, "J4"));
  COMPROBAR(trozos(pg.filas[3]) == "FUERA" && igual(pg.filas[3].circulo, "J2"));
  COMPROBAR(pg.filas[1].tono == TonoFila::Fuera);
  pg = pagina_historial(&h, p, true, 0, true, false, ES, s_ancho);
  COMPROBAR(trozos(pg.filas[1]) == "FUERA 31:40");
  // Detrás del resumen, los eventos.
  COMPROBAR(trozos(pg.filas[4]) == "J3 FUERA");
  // Empate (nadie en pie) y, sin acabar, la etiqueta del principal.
  Partida q = s_partida();
  for (int j = 0; j < 4; j++) q.sumar(j, q.principal(), -40);
  pg = pagina_historial(nullptr, q, true, 0, false, false, EN, s_ancho);
  COMPROBAR(trozos(pg.filas[0]) == "OUT");
  Partida r = s_partida();
  pg = pagina_historial(nullptr, r, true, 0, false, false, ES, s_ancho);
  COMPROBAR(trozos(pg.filas[0]) == "VIDAS" && pg.filas[0].tono == TonoFila::Secundario);
}

// La fila más ancha cabe dentro del círculo (r 168) a la altura de su fila, con todos los juegos
// publicados (los de cada idioma, paso 63): el cambio más largo ("−1098"), la etiqueta de la
// mesa de cada contador y el valor más largo, con la placa en los dos idiomas.
static void prueba_cabe() {
  double peor = 0;
  std::string que;
  for (const std::string &ruta : juegos_publicados()) {
    static JuegoCargado j;
    juego_de_fichero(ruta.c_str(), j);
    ConfigPartida c = config_de_serie(j.def);
    c.jugadores = j.def.jugadores.maximo;
    c.turnos = true;
    const Partida p(j.def, c);
    for (int k = 0; k < j.def.n_contadores; k++) {
      Historial h;
      h.usar_bufer(s_ev, HISTORIAL_EVENTOS_MAX);
      h.empezar(historial_cabecera(p));
      const bool por_rival = j.def.contadores[k].por_rival;
      h.apuntar(ev(TipoEvento::Cambio, 0, k, por_rival ? 1 : -1, -1098, -99, 3599, TURNOS_NUMERO_MAX));
      for (Idioma i : IDIOMAS_TODOS) {
        const PaginaHistorial pg = pagina_historial(&h, p, false, 0, false, false, i, s_ancho);
        const FilaHistorial &f = pg.filas[0];
        const int ultimo = f.trozo[2][0] != '\0' ? 2 : 0;
        const int derecha = f.trozo_x[ultimo] + s_ancho(f.trozo[ultimo], 14);
        // En la fila de arriba o abajo del todo (y ±88), con media línea de la 14 (8).
        const double r = std::sqrt(double(derecha) * derecha + 96.0 * 96.0);
        if (r > peor) {
          peor = r;
          que = ruta + " " + juego_texto(j.def.contadores[k].etiqueta_mesa);
        }
        COMPROBAR(r <= 166.0);
        if (r > 166.0) std::printf("  no cabe: %s %s (r %.1f)\n", ruta.c_str(), trozos(f).c_str(), r);
        // La izquierda acaba antes del círculo.
        COMPROBAR(HISTORIAL_IZQ_X + s_ancho("T999", 14) < HISTORIAL_CIRCULO_X - HISTORIAL_CIRCULO_R);
        COMPROBAR(HISTORIAL_IZQ_X + s_ancho("59:59", 14) < HISTORIAL_CIRCULO_X - HISTORIAL_CIRCULO_R);
        COMPROBAR(HISTORIAL_IZQ_X + s_ancho("9H59", 14) < HISTORIAL_CIRCULO_X - HISTORIAL_CIRCULO_R);
      }
    }
  }
  std::printf("prueba_pagina_historial: la fila más ancha llega a r %.1f (%s; de 166)\n", peor,
              que.c_str());
  // Los textos de la 14, con sus glifos (solo ASCII), en los dos idiomas.
  for (Idioma i : IDIOMAS_TODOS) {
    for (Texto t : {Texto::Historial, Texto::HistorialTurno, Texto::HistorialTiempo, Texto::FilaTurno,
                    Texto::FilaEmpieza, Texto::FilaFuera, Texto::FilaVuelve, Texto::FilaGana,
                    Texto::FilaReanuda, Texto::SinCambios, Texto::Empate, Texto::Corregir}) {
      COMPROBAR(s_ancho(texto(t, i), 14) > 0);
    }
  }
}

// Paso 62: la fila de PASAR con el nombre ("TURNO DE LUIS", "LUIS TURN") si caben todas; las
// demás, "Jn".
static void prueba_nombres() {
  ConfigPartida c = config_de_serie(juego_magic());
  c.turnos = true;
  nombre_copiar(c.nombres[2], "LUIS");
  nombre_copiar(c.nombres[3], "EVA");
  const Partida p(juego_magic(), c);
  Historial h;
  s_partida_corta(h);
  PaginaHistorial pg = pagina_historial(&h, p, false, 0, false, false, ES, s_ancho);
  COMPROBAR(trozos(pg.filas[0]) == "J4 FUERA");   // las demás, "Jn"
  bool turno = false;
  for (const FilaHistorial &f : pg.filas) turno = turno || trozos(f) == "TURNO DE LUIS";
  COMPROBAR(turno);
  pg = pagina_historial(&h, p, false, 0, false, false, EN, s_ancho);
  turno = false;
  for (const FilaHistorial &f : pg.filas) turno = turno || trozos(f) == "LUIS TURN";
  COMPROBAR(turno);
  // Sin medir, "Jn"; y si uno no cabe (el peor de la 14 con "TURNO DE "), todos "Jn".
  pg = pagina_historial(&h, p, false, 0, false, false, ES, nullptr);
  turno = false;
  for (const FilaHistorial &f : pg.filas) turno = turno || trozos(f) == "TURNO DE J3";
  COMPROBAR(turno);
  nombre_copiar(c.nombres[0], "WWWWWWG");
  const Partida q(juego_magic(), c);
  pg = pagina_historial(&h, q, false, 0, false, false, ES, s_ancho);
  turno = false;
  for (const FilaHistorial &f : pg.filas) turno = turno || trozos(f) == "TURNO DE J3";
  COMPROBAR(turno);
}

int main() {
  prueba_nombres();
  prueba_filas();
  prueba_otras();
  prueba_ventana();
  prueba_resumen();
  prueba_cabe();
  return comprobar_resumen("prueba_pagina_historial");
}
