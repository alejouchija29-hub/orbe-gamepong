// prueba_pagina_scrolls.cpp — Pruebas de ui/pagina_scrolls en el PC, sin framework (Scrolls, fases
// 4 y 5): la lista, las copias, IMPRIMIENDO y el fallo, en los dos idiomas, medidos con las fuentes
// reales; el peor nombre de 16 bytes (W y M) baja a la talla que quepa.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "app/scrolls_campos.h"
#include "ui/pagina_scrolls.h"
#include "ui/textos.h"

#include "medida_fuente.h"
#include "comprobar.h"

static const lv_font_t &s_fuente(int talla) {
  return talla == 14   ? montserrat_texto_14
         : talla == 20 ? montserrat_texto_20
         : talla == 32 ? montserrat_texto_32
         : talla == 40 ? montserrat_texto_40
                       : montserrat_texto_24;
}

// Como ancho_radial() del .ino.
static int s_ancho(const char *t, int talla) { return fuente_ancho(s_fuente(talla), t); }

static bool s_cabe(const lv_font_t &f, const char *t, int max = 280) {
  const int px = fuente_ancho(f, t);
  if (px <= 0 || px > max) {
    std::printf("  no cabe: \"%s\" %d px (máx. %d)\n", t, px, max);
    return false;
  }
  return true;
}

// Todo lo que lleva p cabe en su sitio con su fuente y ningún texto se ha recortado: el rótulo en
// su talla, el subtítulo y texto2 en la 24 (el valor, en la 40 entre las flechas), el pie en la 24
// y el aviso en la 14.
static bool s_cabe_pagina(const PaginaMenu &p) {
  bool ok = true;
  for (const char *t : {p.rotulo, p.texto, p.texto2, p.pie, p.aviso}) {
    ok = ok && std::strlen(t) + 1 < PAGINA_TEXTO_TAM;
  }
  ok = ok && s_cabe(s_fuente(p.talla_rotulo), p.rotulo, PAGINA_ROTULO_ANCHO);
  ok = ok && p.talla_valor >= 20 && p.talla_pie >= 20;
  if (p.detalle == DetallePagina::Valor) {
    ok = ok && s_cabe(s_fuente(p.talla_valor), p.texto, PAGINA_RUEDA_VALOR_MAX);
  } else if (p.texto[0] != '\0') {
    ok = ok && s_cabe(montserrat_texto_24, p.texto);
  }
  if (p.texto2[0] != '\0') ok = ok && s_cabe(montserrat_texto_24, p.texto2);
  if (p.pie[0] != '\0') ok = ok && s_cabe(s_fuente(p.talla_pie), p.pie);
  if (p.aviso[0] != '\0') ok = ok && s_cabe(montserrat_texto_14, p.aviso);
  return ok;
}

static FichaScroll s_ficha(const char *id, const char *nombre, int alto, bool vale = true) {
  FichaScroll s;
  std::snprintf(s.id, sizeof s.id, "%s", id);
  std::snprintf(s.cab.nombre, sizeof s.cab.nombre, "%s", nombre);
  s.cab.alto = static_cast<uint16_t>(alto);
  s.vale = vale;
  return s;
}

static void prueba_nombre_y_mm() {
  char n[PAGINA_ROTULO_TAM];
  scroll_nombre_pagina(s_ficha("tesoro", "TESORO", 200), n);
  COMPROBAR(igual(n, "TESORO"));
  scroll_nombre_pagina(s_ficha("zombi_2", "", 200), n);   // sin nombre: el id
  COMPROBAR(igual(n, "ZOMBI_2"));
  scroll_nombre_pagina(s_ficha("roto9", "BASURA", 0, false), n);   // no se lee: el id
  COMPROBAR(igual(n, "ROTO9"));
  scroll_nombre_pagina(s_ficha("abcdefghijklmno", "WWWWWWWWWWWWWWWW", 800), n);   // 16 bytes
  COMPROBAR(igual(n, "WWWWWWWWWWWWWWWW"));

  COMPROBAR(scroll_mm(200) == 25 && scroll_mm(800) == 100 && scroll_mm(1) == 1);
  COMPROBAR(scroll_mm(0) == 1 && scroll_mm(203) == 25 && scroll_mm(204) == 26);
}

static void prueba_lista() {
  const FichaScroll t = s_ficha("tesoro", "TESORO", 200);
  PaginaMenu p = pagina_scroll_lista(t, Idioma::Es, s_ancho);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Scroll);
  COMPROBAR(igual(p.rotulo, "TESORO") && p.talla_rotulo == 32);
  COMPROBAR(p.detalle == DetallePagina::Subtitulo && igual(p.texto, "25 MM"));
  COMPROBAR(p.opciones == 1 && p.flecha_menos == FlechaGiro::Ninguna && p.progreso == -1);
  COMPROBAR(s_cabe_pagina(p));
  // Paso 82.3: solo el largo, igual en inglés; uno que no se lee lo dice.
  p = pagina_scroll_lista(t, Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto, "25 MM"));
  p = pagina_scroll_lista(s_ficha("roto", "", 0, false), Idioma::Es, s_ancho);
  COMPROBAR(igual(p.rotulo, "ROTO") && igual(p.texto, "ILEGIBLE"));
  p = pagina_scroll_lista(s_ficha("roto", "", 0, false), Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto, "UNREADABLE") && s_cabe_pagina(p));
}

// Los nombres que bajan de talla: el peor de 16 bytes (W y M), uno de 16 normal y uno corto. Cabe
// en alguna, y en la mayor que puede.
static void prueba_nombres_largos() {
  const struct {
    const char *nombre;
    int talla;
  } casos[] = {
      {"TESORO", 32},
      {"TESORO DEL DRAGO", 24},
      {"MMMMMMMMMMMMMMMM", 14},
      {"WWWWWWWWWWWWWWWW", 14},
      {"ZOMBI 2/2 _ #?!.", 32},   // signos estrechos: en la 32
  };
  for (const auto &x : casos) {
    const FichaScroll s = s_ficha("x", x.nombre, 800);
    for (Idioma i : IDIOMAS_TODOS) {
      const PaginaMenu ps[] = {
          pagina_scroll_lista(s, i, s_ancho),
          pagina_scroll_copias(s, 9, i, s_ancho),
          pagina_scroll_imprimiendo(s, FaseTrabajo::Enviando, 9, 9, 0.5f, "", i, s_ancho),
      };
      for (const PaginaMenu &p : ps) {
        COMPROBAR(igual(p.rotulo, x.nombre) && p.talla_rotulo == x.talla && s_cabe_pagina(p));
        if (p.talla_rotulo != x.talla) {
          std::printf("  \"%s\": talla %d (esperaba %d)\n", x.nombre, p.talla_rotulo, x.talla);
        }
      }
    }
  }
  // Todos los nombres de 16 de una sola letra (0x20..0x5F menos el espacio): caben en alguna talla.
  int peor = 32;
  for (char c = 0x21; c <= 0x5F; c++) {
    const std::string n(SCROLL_NOMBRE_MAX, c);
    const FichaScroll s = s_ficha("x", n.c_str(), 8);
    const PaginaMenu p = pagina_scroll_lista(s, Idioma::Es, s_ancho);
    COMPROBAR(s_cabe_pagina(p));
    if (p.talla_rotulo < peor) peor = p.talla_rotulo;
  }
  std::printf("prueba_pagina_scrolls: 16 W en la %d (%d px); la talla más pequeña usada, %d\n",
              pagina_talla_que_cabe("WWWWWWWWWWWWWWWW", s_ancho),
              s_ancho("WWWWWWWWWWWWWWWW", 14), peor);
}

static void prueba_copias() {
  const FichaScroll t = s_ficha("tesoro", "TESORO", 200);
  PaginaMenu p = pagina_scroll_copias(t, 3, Idioma::Es, s_ancho);
  COMPROBAR(p.icono == IconoMenu::Scroll && igual(p.rotulo, "TESORO"));
  COMPROBAR(p.detalle == DetallePagina::Valor && igual(p.texto, "3"));
  COMPROBAR(p.flecha_menos == FlechaGiro::Encendida && p.flecha_mas == FlechaGiro::Encendida);
  COMPROBAR(igual(p.pie, "COPIAS") && igual(p.aviso, "TOCA: IMPRIMIR"));
  COMPROBAR(s_cabe_pagina(p));
  // Los topes: 1 y TRABAJO_COPIAS_MAX; fuera, se acotan.
  p = pagina_scroll_copias(t, 1, Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto, "1") && p.flecha_menos == FlechaGiro::Apagada &&
            p.flecha_mas == FlechaGiro::Encendida);
  COMPROBAR(igual(p.pie, "COPIES") && igual(p.aviso, "TAP: PRINT") && s_cabe_pagina(p));
  p = pagina_scroll_copias(t, TRABAJO_COPIAS_MAX, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto, "9") && p.flecha_menos == FlechaGiro::Encendida &&
            p.flecha_mas == FlechaGiro::Apagada);
  COMPROBAR(pagina_scroll_copias(t, 0, Idioma::Es, s_ancho) ==
            pagina_scroll_copias(t, 1, Idioma::Es, s_ancho));
  COMPROBAR(pagina_scroll_copias(t, 99, Idioma::Es, s_ancho) == p);
  // La pista la pone el gestor (pagina_poner_pista), como en las demás con flechas.
  pagina_poner_pista(p);
  COMPROBAR(p.pista);
}

static void prueba_imprimiendo() {
  const FichaScroll t = s_ficha("tesoro", "TESORO", 200);
  PaginaMenu p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 2, 3, 0.5f, "", Idioma::Es,
                                           s_ancho);
  COMPROBAR(p.icono == IconoMenu::Impresora && igual(p.rotulo, "TESORO"));
  COMPROBAR(igual(p.texto, "IMPRIMIENDO") && igual(p.texto2, "2 DE 3"));
  COMPROBAR(igual(p.pie, "MANTÉN: PARAR") && !p.giro);
  COMPROBAR(p.progreso == PAGINA_PLAZO_GRADOS / 2 && s_cabe_pagina(p));
  // Una sola copia: sin "1 DE 1".
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 1, 1, 1.0f, "", Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto, "PRINTING") && igual(p.texto2, "") && igual(p.pie, "HOLD: STOP"));
  COMPROBAR(p.progreso == PAGINA_PLAZO_GRADOS && s_cabe_pagina(p));
  // Hasta que conecta: el tramo que gira, sin progreso.
  const struct {
    FaseTrabajo f;
    const char *es;
    bool giro;
  } fases[] = {
      {FaseTrabajo::Preparando, "CONECTANDO", true}, {FaseTrabajo::Buscando, "BUSCANDO", true},
      {FaseTrabajo::Conectando, "CONECTANDO", true}, {FaseTrabajo::Enviando, "IMPRIMIENDO", false},
      {FaseTrabajo::Cerrando, "IMPRIMIENDO", false}, {FaseTrabajo::Quieta, "IMPRIMIENDO", false},
  };
  for (const auto &x : fases) {
    p = pagina_scroll_imprimiendo(t, x.f, 1, 2, 0.25f, "", Idioma::Es, s_ancho);
    COMPROBAR(igual(p.texto, x.es) && p.giro == x.giro);
    COMPROBAR(p.progreso == (x.giro ? -1 : pagina_progreso_grados(0.25f)));
    COMPROBAR(s_cabe_pagina(p));
    COMPROBAR(s_cabe_pagina(pagina_scroll_imprimiendo(t, x.f, 9, 9, 0.9f, "", Idioma::En, s_ancho)));
  }
  // La copia y las copias se acotan.
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 7, 3, 0.0f, "", Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto2, "3 DE 3") && p.progreso == 0);
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 0, 40, std::nanf(""), "", Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto2, "1 DE 9") && p.progreso == 0);
}

// Todas las letras de t están en la fuente de la talla (lo que no está, LVGL no lo pinta).
static bool s_letras_en(const char *t, int talla) {
  const lv_font_t &f = s_fuente(talla);
  for (const char *q = t; *q != '\0';) {
    uint32_t c;
    if (!campo_utf8_siguiente(q, c)) return false;
    if (fuente_glifo(f, c) == 0) {
      std::printf("  sin U+%04X en la %d: \"%s\"\n", (unsigned)c, talla, t);
      return false;
    }
  }
  return true;
}

static CampoScroll s_numero(int32_t mn, int32_t mx, int32_t paso, bool signo, const char *nombre) {
  CampoScroll c;
  c.id = 1;
  c.minimo = mn;
  c.maximo = mx;
  c.paso = paso;
  c.inicio = mn;
  c.signo = signo;
  std::snprintf(c.nombre, sizeof c.nombre, "%s", nombre);
  return c;
}

static CampoScroll s_lista(std::initializer_list<const char *> ops, const char *nombre) {
  CampoScroll c;
  c.id = 2;
  c.tipo = TipoCampo::Lista;
  for (const char *o : ops) std::snprintf(c.opciones[c.n_opciones++], SCROLL_OPCION_TAM, "%s", o);
  c.maximo = c.n_opciones - 1;
  std::snprintf(c.nombre, sizeof c.nombre, "%s", nombre);
  return c;
}

// 0.83.0: la página de un campo que se elige en la placa.
static void prueba_campo() {
  const FichaScroll t = s_ficha("botin", "BOTIN", 200);
  // Un número con signo: «−3» en la 40 (la «−» de la 24 y la 20 pasa a «-»), las flechas, el
  // nombre del campo de pie con su tilde, y TOCA: IMPRIMIR.
  const CampoScroll fuerza = s_numero(-3, 5, 1, true, "Fuerza mágica");
  PaginaMenu p = pagina_scroll_campo(t, fuerza, -3, Idioma::Es, s_ancho);
  COMPROBAR(p.detalle == DetallePagina::Valor && igual(p.rotulo, "BOTIN"));
  COMPROBAR(igual(p.texto, "-3") && p.talla_valor == 40);
  COMPROBAR(p.flecha_menos == FlechaGiro::Apagada && p.flecha_mas == FlechaGiro::Encendida);
  COMPROBAR(igual(p.pie, "FUERZA MÁGICA") && p.talla_pie == 24 && igual(p.aviso, "TOCA: IMPRIMIR"));
  COMPROBAR(s_cabe_pagina(p) && s_letras_en(p.texto, p.talla_valor) && s_letras_en(p.pie, 24));
  p = pagina_scroll_campo(t, fuerza, 0, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto, "+0") && p.flecha_menos == FlechaGiro::Encendida);
  p = pagina_scroll_campo(t, fuerza, 99, Idioma::Es, s_ancho);   // fuera: se acota
  COMPROBAR(igual(p.texto, "+5") && p.flecha_mas == FlechaGiro::Apagada);
  // Con paso, el último valor no es el máximo: su flecha, apagada igual.
  const CampoScroll tres = s_numero(0, 10, 3, false, "");
  p = pagina_scroll_campo(t, tres, 9, Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto, "9") && p.flecha_mas == FlechaGiro::Apagada);
  COMPROBAR(igual(p.pie, "FIELD 1"));   // sin nombre
  p = pagina_scroll_campo(t, tres, 9, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.pie, "CAMPO 1"));
  // El número más ancho baja de talla y cabe sin cortar.
  const CampoScroll grande = s_numero(-99999, 99999, 1, true, "");
  p = pagina_scroll_campo(t, grande, -88888, Idioma::Es, s_ancho);
  COMPROBAR(s_cabe_pagina(p) && std::strstr(p.texto, "...") == nullptr);
  std::printf("prueba_pagina_scrolls: \"%s\" en la %d\n", p.texto, p.talla_valor);
  // Una lista: la opción en mayúsculas, con tildes y Ñ; la más larga (24 letras anchas) baja a la
  // 20 y, si ni así, se corta con «...»; nunca menos de 20.
  const CampoScroll l = s_lista({"oro", "Piña colada", "WWWWWWWWWWWWWWWWWWWWWWWW",
                                 "àçß «niño» — ¿qué?…"}, "Botín del cofre");
  p = pagina_scroll_campo(t, l, 0, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto, "ORO") && p.talla_valor == 40 && p.flecha_menos == FlechaGiro::Apagada);
  COMPROBAR(igual(p.pie, "BOTÍN DEL COFRE"));
  p = pagina_scroll_campo(t, l, 1, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto, "PIÑA COLADA") && s_letras_en(p.texto, p.talla_valor) && s_cabe_pagina(p));
  p = pagina_scroll_campo(t, l, 2, Idioma::Es, s_ancho);
  COMPROBAR(p.talla_valor == 20 && std::strstr(p.texto, "...") != nullptr && s_cabe_pagina(p));
  COMPROBAR(p.flecha_mas == FlechaGiro::Encendida);
  p = pagina_scroll_campo(t, l, 3, Idioma::Es, s_ancho);
  COMPROBAR(s_letras_en(p.texto, p.talla_valor) && s_cabe_pagina(p));
  COMPROBAR(p.flecha_mas == FlechaGiro::Apagada);
  std::printf("prueba_pagina_scrolls: \"%s\" en la %d\n", p.texto, p.talla_valor);
  // Un nombre de campo de 16 letras anchas baja a la 20 o se corta, sin bajar de 20.
  p = pagina_scroll_campo(t, s_numero(0, 9, 1, false, "WWWWWWWWWWWWWWWW"), 0, Idioma::Es, s_ancho);
  COMPROBAR(p.talla_pie == 20 && s_cabe_pagina(p));
  // Todas las letras imprimibles, en cada talla del valor: solo letras de su fuente.
  for (uint32_t c = 0x20; c <= 0x2212; c++) {
    if (!campo_letra_imprimible(c)) continue;
    char u[8] = {};
    if (c < 0x80) {
      u[0] = (char)c;
    } else if (c < 0x800) {
      u[0] = (char)(0xC0 | (c >> 6));
      u[1] = (char)(0x80 | (c & 0x3F));
    } else {
      u[0] = (char)(0xE0 | (c >> 12));
      u[1] = (char)(0x80 | ((c >> 6) & 0x3F));
      u[2] = (char)(0x80 | (c & 0x3F));
    }
    CampoScroll x = s_lista({u}, u);
    p = pagina_scroll_campo(t, x, 0, Idioma::Es, s_ancho);
    COMPROBAR(s_letras_en(p.texto, p.talla_valor) && s_letras_en(p.pie, p.talla_pie));
  }
}

// IMPRIMIENDO con lo sorteado (0.83.0).
static void prueba_imprimiendo_valor() {
  const FichaScroll t = s_ficha("botin", "BOTIN", 200);
  PaginaMenu p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 2, 3, 0.5f, "700",
                                           Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto2, "2 DE 3 · 700") && s_cabe_pagina(p));
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 1, 1, 0.5f, "\xE2\x88\x92" "3",
                                Idioma::Es, s_ancho);
  COMPROBAR(igual(p.texto2, "\xE2\x88\x92" "3") && s_cabe_pagina(p));
  // Lo que no cabe detrás: solo la copia.
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 2, 3, 0.5f,
                                "WWWWWWWWWWWWWWWWWWWWWWWW", Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto2, "2 OF 3") && s_cabe_pagina(p));
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 1, 1, 0.5f,
                                "WWWWWWWWWWWWWWWWWWWWWWWW", Idioma::En, s_ancho);
  COMPROBAR(std::strstr(p.texto2, "...") != nullptr && s_cabe_pagina(p));
  p = pagina_scroll_imprimiendo(t, FaseTrabajo::Enviando, 1, 1, 0.5f, "Ñu", Idioma::En, s_ancho);
  COMPROBAR(igual(p.texto2, "ÑU"));
}

static void prueba_fallo() {
  PaginaMenu p = pagina_scroll_fallo(FalloTrabajo::SinPapel, "X6h-197A", Idioma::Es, s_ancho);
  COMPROBAR(p.seccion == SeccionMenu::Herramientas && p.icono == IconoMenu::Alerta);
  COMPROBAR(igual(p.rotulo, "SIN PAPEL") && p.talla_rotulo == 32);
  COMPROBAR(igual(p.texto, "X6H-197A") && igual(p.aviso, "TOCA: REPETIR"));
  COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna && !p.giro && p.progreso == -1);
  COMPROBAR(s_cabe_pagina(p));
  p = pagina_scroll_fallo(FalloTrabajo::WebConectada, nullptr, Idioma::Es, s_ancho);
  COMPROBAR(igual(p.rotulo, "WEB CONECTADA") && p.talla_rotulo == 24 && igual(p.texto, ""));
  p = pagina_scroll_fallo(FalloTrabajo::Directo, "", Idioma::Es, s_ancho);
  COMPROBAR(igual(p.rotulo, "DIRECTO POR BLUETOOTH") && p.talla_rotulo == 20);
  p = pagina_scroll_fallo(FalloTrabajo::NoEncontrada, "MXW01", Idioma::En, s_ancho);
  COMPROBAR(igual(p.rotulo, "NOT FOUND") && igual(p.aviso, "TAP: RETRY"));
  // Todos los motivos, en los dos idiomas, caben (en alguna talla) con el nombre de una impresora.
  for (Idioma i : IDIOMAS_TODOS) {
    for (int f = 1; f <= static_cast<int>(FalloTrabajo::WebConectada); f++) {
      p = pagina_scroll_fallo(static_cast<FalloTrabajo>(f), "X6h-197A", i, s_ancho);
      COMPROBAR(igual(p.rotulo, pagina_fallo_texto(static_cast<FalloTrabajo>(f), i)));
      COMPROBAR(p.talla_rotulo >= 20 && s_cabe_pagina(p));
      std::printf("prueba_pagina_scrolls: \"%s\" en la %d\n", p.rotulo, p.talla_rotulo);
    }
  }
}

int main() {
  prueba_nombre_y_mm();
  prueba_lista();
  prueba_nombres_largos();
  prueba_copias();
  prueba_imprimiendo();
  prueba_fallo();
  prueba_campo();
  prueba_imprimiendo_valor();
  return comprobar_resumen("prueba_pagina_scrolls");
}
