// prueba_pagina_radial.cpp — Qué pinta el menú radial (paso 57, ui/pagina_radial): la marcada,
// los iconos de cada opción, el nombre del centro con su caída (COMANDANTE pasa a "CMDR"), el
// menú siempre derecho (también en MESA y DOS Y DOS), la batería y los colores; y que el nombre de todos los contadores de
// los juegos publicados cabe en el centro (en la 24 o con su caída).

#include <cmath>
#include <cstdio>
#include <string>

#include "recursos/radial/radial_medidas.h"
#include "ui/pagina_radial.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

static int s_ancho(const char *t, int talla) {
  return fuente_ancho(talla == 14 ? montserrat_texto_14 : montserrat_texto_24, t);
}

static EstadoBateria bateria(uint8_t pc, bool usb = false) {
  EstadoBateria e;
  e.conocido = true;
  e.usb = usb;
  e.porcentaje = pc;
  e.nivel = pc >= 80 ? 4 : pc / 20;
  e.baja = pc <= BATERIA_BAJA;
  e.critica = pc <= BATERIA_CRITICA;
  return e;
}

static void prueba_magic() {
  // Paso 70.1: con los marcadores de Magic activos (de serie van en NO).
  const ConfigPartida c = con_marcadores(magic_commander());
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  PaginaRadial x = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho);
  // Paso 70: en un solo anillo, con los 4 marcadores de Magic (del 3 al 6) antes de los atajos.
  COMPROBAR(x.n == 10 && x.marca == 0);
  COMPROBAR(igual(x.nombre, "VIDAS") && x.nombre_talla == 24);
  COMPROBAR(x.op[0].icono == 0);   // heart, el primero
  COMPROBAR(x.op[7].icono == RADIAL_ICONO_DADO && x.op[8].icono == RADIAL_ICONO_AZAR &&
            x.op[9].icono == RADIAL_ICONO_MENU);
  COMPROBAR(x.centro_icono == x.op[0].icono);
  COMPROBAR(igual(x.bateria.porcentaje, "93%") && x.bateria.color == ColorBateria::Normal);
  COMPROBAR(x.icono_pos.x == 0 && x.icono_pos.y == PAGINA_RADIAL_ICONO_DY);
  for (int k = 0; k < x.n; k++) COMPROBAR(x.op[k].icono >= 0 && x.op[k].icono < RADIAL_ICONOS_N);
  // COMANDANTE no cabe en la 24: su table_label.
  x = pagina_radial(l, 2, p, nav, ES, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "CMDR") && x.nombre_talla == 24);
  x = pagina_radial(l, 2, p, nav, EN, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "CMDR") && x.nombre_talla == 24);
  // Sin medir, el nombre tal cual.
  x = pagina_radial(l, 2, p, nav, ES, bateria(93), nullptr);
  COMPROBAR(igual(x.nombre, "COMANDANTE"));
  // Los atajos.
  x = pagina_radial(l, 8, p, nav, ES, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "AL AZAR"));
  x = pagina_radial(l, 9, p, nav, EN, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "MENU"));
  x = pagina_radial(l, 7, p, nav, ES, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "DADO"));
  // Batería: crítica en rojo con %; con USB, el símbolo; BATERÍA en NO no cuenta aquí.
  x = pagina_radial(l, 0, p, nav, ES, bateria(4), s_ancho);
  COMPROBAR(x.bateria.color == ColorBateria::Critica && igual(x.bateria.porcentaje, "4%"));
  x = pagina_radial(l, 0, p, nav, ES, bateria(50, true), s_ancho);
  COMPROBAR(x.bateria.icono == IconoBateria::Usb && x.bateria.porcentaje[0] == '\0');
  // Una marca fuera de rango se acota.
  COMPROBAR(pagina_radial(l, 15, p, nav, ES, bateria(93), s_ancho).marca == 9);
}

// Los marcadores (paso 70): el icono de una marca o un sí/no es el suyo; el de un estado, el de su
// valor (sin valor, el del primero); el nombre, el del marcador, en la 24 o en la 14.
static void prueba_marcadores() {
  const ConfigPartida c = con_marcadores(magic_commander());
  const DefinicionJuego &d = juego_magic();
  Partida p(d, c);
  Navegacion nav(d, c);
  const ListaRadial l = radial_opciones(d, c);
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  const int estrella = radial_icono_por_nombre("star"), torre = radial_icono_por_nombre("tower");
  const int sol = radial_icono_por_nombre("sun"), luna = radial_icono_por_nombre("moon");
  const int gema = radial_icono_por_nombre("gem");
  COMPROBAR(estrella >= 0 && torre >= 0 && sol >= 0 && luna >= 0 && gema >= 0);
  PaginaRadial x = pagina_radial(l, 3, p, nav, ES, bateria(93), s_ancho, nullptr, 0, &e);
  COMPROBAR(x.op[3].icono == estrella && x.op[4].icono == torre && x.op[5].icono == sol &&
            x.op[6].icono == gema);
  COMPROBAR(igual(x.nombre, "MONARCA") && x.nombre_talla == 24 && x.centro_icono == estrella);
  marcadores_poner_valor(d, e, 2, 0);   // DIA
  x = pagina_radial(l, 5, p, nav, ES, bateria(93), s_ancho, nullptr, 0, &e);
  COMPROBAR(x.op[5].icono == sol && x.centro_icono == sol);
  marcadores_poner_valor(d, e, 2, 1);   // NOCHE
  x = pagina_radial(l, 5, p, nav, ES, bateria(93), s_ancho, nullptr, 0, &e);
  COMPROBAR(x.op[5].icono == luna && x.centro_icono == luna);
  // DIA Y NOCHE no cabe en la 24 (RADIAL_NOMBRE_MAX): en la 14.
  COMPROBAR(s_ancho("DIA Y NOCHE", 24) > RADIAL_NOMBRE_MAX);
  COMPROBAR(igual(x.nombre, "DIA Y NOCHE") && x.nombre_talla == 14);
  // Sin el estado de los marcadores, el primer valor.
  x = pagina_radial(l, 5, p, nav, ES, bateria(93), s_ancho);
  COMPROBAR(x.op[5].icono == sol);
  // En inglés.
  const DefinicionJuego &en = juego_magic_en();
  Partida q(en, c);
  x = pagina_radial(radial_opciones(en, c), 5, q, nav, EN, bateria(93), s_ancho, nullptr, 0, &e);
  COMPROBAR(igual(x.nombre, "DAY/NIGHT") && x.op[5].icono == luna);
}

// PASAR (paso 59): su icono y su nombre, en los dos idiomas (cabe en la 24).
static void prueba_pasar() {
  ConfigPartida c = con_marcadores(magic_commander());
  c.turnos = true;
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  PaginaRadial x = pagina_radial(l, 7, p, nav, ES, bateria(93), s_ancho);
  COMPROBAR(x.n == 11 && x.op[7].icono == RADIAL_ICONO_PASAR && x.centro_icono == RADIAL_ICONO_PASAR);
  COMPROBAR(igual(x.nombre, "PASAR") && x.nombre_talla == 24);
  x = pagina_radial(l, 7, p, nav, EN, bateria(93), s_ancho);
  COMPROBAR(igual(x.nombre, "PASS") && x.nombre_talla == 24);
  COMPROBAR(RADIAL_ICONO_PASAR == RADIAL_ICONO_MENU + 1 && RADIAL_ICONO_PASAR < RADIAL_ICONOS_N);
}

// La línea del turno (paso 59.8): con TURNOS y turno, "T7 · 2:14" arriba (en el acento del que
// juega), el icono más abajo y el nombre un poco; que cabe en el disco (r <= 72) hasta "T999 ·
// 59:59" y, si no, solo la duración; y que no se pisa con el icono ni el icono con el nombre.
static void prueba_turno() {
  ConfigPartida c = magic_commander();
  c.turnos = true;
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  Turnos t;
  PaginaRadial x = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho, &t, 0);
  COMPROBAR(x.turno[0] == '\0' && x.icono_pos.y == PAGINA_RADIAL_ICONO_DY);   // sin turno
  t.correr(true, 0);
  t.empezar(2, 0);
  for (int k = 0; k < 6; k++) t.pasar(4, 0x0F, 0);
  x = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho, &t, 134000);
  COMPROBAR(igual(x.turno, "T7 \xC2\xB7 2:14"));
  COMPROBAR(x.turno_color == c.colores[t.juega()]);
  COMPROBAR(x.turno_pos.y == PAGINA_RADIAL_TURNO_DY && x.icono_pos.y == PAGINA_RADIAL_TURNO_ICONO_DY);
  COMPROBAR(x.nombre_pos.y == PAGINA_RADIAL_TURNO_NOMBRE_DY && x.bateria_pos.y == PAGINA_RADIAL_BATERIA_DY);
  // Cambia cada segundo (la vista repinta).
  COMPROBAR(!(pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho, &t, 135000) == x));
  // Sin TURNOS en la partida, nada aunque haya Turnos.
  Partida q(juego_magic(), magic_commander());
  COMPROBAR(pagina_radial(l, 0, q, nav, ES, bateria(93), s_ancho, &t, 0).turno[0] == '\0');
  // Lo que cabe: la tinta en la 14, centrada en su línea, a r <= 72 con su línea en TURNO_DY.
  auto radio = [](const char *texto) {
    const lv_font_t &f = montserrat_texto_14;
    const int w = fuente_ancho(f, texto);
    // Cada píxel con tinta, con la etiqueta centrada en (0, TURNO_DY), y su esquina más lejana.
    double peor = 0;
    fuente_pixeles(f, texto, [&](int px, int py, int) {
      const double dx = px + 0.5 - w / 2.0;
      const double dy = PAGINA_RADIAL_TURNO_DY + py + 0.5 - fuente_alto(f) / 2.0;
      const double r = std::sqrt(dx * dx + dy * dy) + 0.71;
      if (r > peor) peor = r;
    });
    return peor;
  };
  const double r_peor = radio("T999 \xC2\xB7 59:59");
  COMPROBAR(s_ancho("T999 \xC2\xB7 59:59", 14) <= PAGINA_RADIAL_TURNO_MAX);
  COMPROBAR(r_peor <= 72);
  COMPROBAR(radio("99:59:59") <= 72);
  // Más ancho: solo la duración.
  Turnos h;
  h.restaurar({0, 0, 999, 0, 9 * 3600 + 59 * 60 + 59});
  x = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho, &h, 0);
  COMPROBAR(igual(x.turno, "9:59:59"));
  // El turno no pisa el icono, ni el icono el nombre (en vertical, con la tinta más lejana).
  const double icono = RADIAL_ICONO_TINTA_LEJOS_D / 10.0;
  COMPROBAR(PAGINA_RADIAL_TURNO_DY + 5 < PAGINA_RADIAL_TURNO_ICONO_DY - icono);
  const double nombre_arriba = PAGINA_RADIAL_TURNO_NOMBRE_DY - fuente_alto(montserrat_texto_24) / 2.0 + 5;
  COMPROBAR(PAGINA_RADIAL_TURNO_ICONO_DY + icono < nombre_arriba);
  std::printf("prueba_pagina_radial: la linea del turno, \"T999 · 59:59\" hasta r %.1f (de 72)\n",
              r_peor);
}

// Retoque del paso 59: derecho en todas las vistas; del activo solo toma el color de la marca.
static void prueba_derecho() {
  ConfigPartida c = magic_commander();
  c.turnos = true;
  for (Disposicion disp : {Disposicion::Frente, Disposicion::Alrededor, Disposicion::DosYDos,
                           Disposicion::Lista, Disposicion::Foco}) {
    for (int n : {3, 4}) {
      if (disp == Disposicion::DosYDos && n != 4) continue;
      c.disposicion = disp;
      c.jugadores = n;
      Partida p(juego_magic(), c);
      Navegacion nav(juego_magic(), p.config());
      const ListaRadial l = radial_opciones(juego_magic(), p.config());
      Turnos t;
      t.empezar(1, 0);
      for (int j = 0; j < n; j++) {
        nav.elegir_jugador(j);
        const PaginaRadial x = pagina_radial(l, 0, p, nav, ES, bateria(50), s_ancho, &t, 0);
        COMPROBAR(x.color_marca == p.config().colores[j]);
        for (int k = 0; k < x.n; k++) {
          COMPROBAR(x.op[k].pos.x == radial_posicion(l, k).x &&
                    x.op[k].pos.y == radial_posicion(l, k).y);
        }
        COMPROBAR(x.icono_pos.x == 0 && x.icono_pos.y == PAGINA_RADIAL_TURNO_ICONO_DY);
        COMPROBAR(x.nombre_pos.x == 0 && x.nombre_pos.y == PAGINA_RADIAL_TURNO_NOMBRE_DY);
        COMPROBAR(x.turno_pos.x == 0 && x.turno_pos.y == PAGINA_RADIAL_TURNO_DY);
        COMPROBAR(x.bateria_pos.x == 0 && x.bateria_pos.y == PAGINA_RADIAL_BATERIA_DY);
      }
    }
  }
}

static void prueba_colores() {
  const Tema &t = tema_oscuro();
  const ConfigPartida c = magic_commander();
  Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  nav.elegir_jugador(3);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  const ColoresRadial k = colores_radial(pagina_radial(l, 0, p, nav, ES, bateria(10), s_ancho), t);
  COMPROBAR(k.velo == t.mesa_separador && k.velo_opa == t.radial_velo_opa);
  COMPROBAR(k.icono == t.texto && k.icono_opa == t.opa_secundario);
  COMPROBAR(k.marca == tema_color(t, c.colores[3]).acento);
  COMPROBAR(k.icono_marcado == t.mesa_separador);
  COMPROBAR(k.centro_fondo == t.mesa_separador && k.centro_borde == t.mesa_centro_borde);
  COMPROBAR(k.bateria == t.bateria_baja);
}

// Todos los contadores de los juegos publicados (los de cada idioma, paso 63): su nombre cabe
// (en la 24 o en la 14).
static void prueba_publicados() {
  for (const std::string &ruta : juegos_publicados()) {
    static JuegoCargado s_juego;
    juego_de_fichero(ruta.c_str(), s_juego);
    const char *id = ruta.c_str();
    for (int k = 0; k < s_juego.def.n_contadores; k++) {
      for (Idioma i : IDIOMAS_TODOS) {
        char nombre[PAGINA_RADIAL_NOMBRE_TAM];
        const int talla = radial_nombre(s_juego.def, {TipoOpcionRadial::Contador, k}, i,
                                        s_ancho, nombre);
        const int px = s_ancho(nombre, talla);
        COMPROBAR(px > 0 && px <= RADIAL_NOMBRE_MAX);
        if (px <= 0 || px > RADIAL_NOMBRE_MAX) std::printf("  no cabe: %s \"%s\"\n", id, nombre);
        COMPROBAR(radial_icono(s_juego.def, {TipoOpcionRadial::Contador, k}) >= 0);
      }
    }
    // Y sus marcadores (paso 70).
    for (int m = 0; m < s_juego.def.n_marcadores; m++) {
      char nombre[PAGINA_RADIAL_NOMBRE_TAM];
      const OpcionRadial o{TipoOpcionRadial::Marcador, -1, m};
      const int talla = radial_nombre(s_juego.def, o, ES, s_ancho, nombre);
      const int px = s_ancho(nombre, talla);
      COMPROBAR(px > 0 && px <= RADIAL_NOMBRE_MAX);
      if (px <= 0 || px > RADIAL_NOMBRE_MAX) std::printf("  no cabe: %s \"%s\"\n", id, nombre);
      COMPROBAR(radial_icono(s_juego.def, o) >= 0);
    }
  }
}

// Paso 77: con un ordenador aceptado, el símbolo de Bluetooth (bluetooth) va en la fila de la
// batería, en el acento de DISPOSITIVO; el sitio de la fila no cambia (la vista centra las dos
// piezas juntas) y sin él, nada cambia.
static void prueba_bluetooth() {
  const ConfigPartida c = magic_commander();
  const Partida p(juego_magic(), c);
  Navegacion nav(juego_magic(), c);
  const ListaRadial l = radial_opciones(juego_magic(), c);
  const PaginaRadial sin = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho);
  const PaginaRadial con = pagina_radial(l, 0, p, nav, ES, bateria(93), s_ancho, nullptr, 0,
                                         nullptr, true);
  COMPROBAR(!sin.bluetooth && con.bluetooth);
  COMPROBAR(sin != con);
  COMPROBAR(con.bateria_pos.x == 0 && con.bateria_pos.y == PAGINA_RADIAL_BATERIA_DY);
  COMPROBAR(con.bateria == sin.bateria);   // la batería igual: solo cambia el símbolo
  const Tema &t = tema_oscuro();
  const ColoresRadial k = colores_radial(con, t);
  COMPROBAR(k.bluetooth == tema_seccion(t, SeccionMenu::Dispositivo).acento);
}

int main() {
  prueba_bluetooth();
  prueba_turno();
  prueba_pasar();
  prueba_magic();
  prueba_marcadores();
  prueba_derecho();
  prueba_colores();
  prueba_publicados();
  return comprobar_resumen("prueba_pagina_radial");
}
