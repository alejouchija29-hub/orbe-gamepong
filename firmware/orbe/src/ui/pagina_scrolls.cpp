// pagina_scrolls.cpp — Las páginas de los scrolls, sin LVGL (ver pagina_scrolls.h).

#include "pagina_scrolls.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>

#include "textos.h"

void scroll_nombre_pagina(const FichaScroll &s, char (&salida)[PAGINA_ROTULO_TAM]) {
  if (s.vale && s.cab.nombre[0] != '\0') {
    snprintf(salida, sizeof salida, "%s", s.cab.nombre);
    return;
  }
  // El id ([a-z0-9_]) en mayúsculas: todo queda de 0x20 a 0x5F.
  int n = 0;
  for (; n < SCROLL_ID_MAX && s.id[n] != '\0'; n++) {
    const char c = s.id[n];
    salida[n] = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
  }
  salida[n] = '\0';
}

int scroll_mm(int alto) {
  const int mm = (alto + 4) / 8;
  return mm < 1 ? 1 : mm;
}

// Una página de los scrolls: la sección Herramientas, sin puntos, con el nombre (o el texto que
// sea) de rótulo en la talla que quepa.
static PaginaMenu s_pagina(IconoMenu icono, const char *rotulo, DetallePagina detalle,
                           AnchoTexto ancho) {
  PaginaMenu p;
  p.seccion = SeccionMenu::Herramientas;
  p.icono = icono;
  snprintf(p.rotulo, sizeof p.rotulo, "%s", rotulo);
  p.talla_rotulo = pagina_talla_que_cabe(p.rotulo, ancho);
  p.detalle = detalle;
  return p;
}

PaginaMenu pagina_scroll_lista(const FichaScroll &s, Idioma i, AnchoTexto ancho) {
  char nombre[PAGINA_ROTULO_TAM];
  scroll_nombre_pagina(s, nombre);
  PaginaMenu p = s_pagina(IconoMenu::Scroll, nombre, DetallePagina::Subtitulo, ancho);
  // Paso 82.3: solo el largo; el "1 / 3" de delante no decía nada que sirviera.
  if (s.vale) {
    snprintf(p.texto, sizeof p.texto, "%d MM", scroll_mm(s.cab.alto));
  } else {
    snprintf(p.texto, sizeof p.texto, "%s", texto(Texto::FalloIlegible, i));
  }
  return p;
}

PaginaMenu pagina_scroll_copias(const FichaScroll &s, int copias, Idioma i, AnchoTexto ancho) {
  char nombre[PAGINA_ROTULO_TAM];
  scroll_nombre_pagina(s, nombre);
  PaginaMenu p = s_pagina(IconoMenu::Scroll, nombre, DetallePagina::Valor, ancho);
  copias = std::clamp(copias, 1, static_cast<int>(TRABAJO_COPIAS_MAX));
  snprintf(p.texto, sizeof p.texto, "%d", copias);
  p.flecha_menos = copias > 1 ? FlechaGiro::Encendida : FlechaGiro::Apagada;
  p.flecha_mas = copias < TRABAJO_COPIAS_MAX ? FlechaGiro::Encendida : FlechaGiro::Apagada;
  snprintf(p.pie, sizeof p.pie, "%s", texto(Texto::Copias, i));
  snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::TocaImprimir, i));
  return p;
}

int pagina_texto_que_cabe(const char *utf8, const int *tallas, int n_tallas, int max_px,
                          AnchoTexto ancho, char (&salida)[PAGINA_TEXTO_TAM]) {
  int talla = tallas[n_tallas - 1];
  for (int k = 0; k < n_tallas; k++) {
    talla = tallas[k];
    campo_rotulo_pantalla(utf8, talla, salida, sizeof salida);
    if (ancho == nullptr) return talla;
    const int px = ancho(salida, talla);
    if (px > 0 && px <= max_px) return talla;
  }
  // Ni en la menor: se quita una letra (entera, UTF-8) cada vez hasta que quepa con "...".
  size_t n = strlen(salida);
  char prueba[PAGINA_TEXTO_TAM];
  while (n > 0) {
    do {
      n--;
    } while (n > 0 && (static_cast<uint8_t>(salida[n]) & 0xC0) == 0x80);
    while (n > 0 && salida[n - 1] == ' ') n--;
    if (n + 4 > sizeof prueba) continue;
    memcpy(prueba, salida, n);
    memcpy(prueba + n, "...", 4);
    const int px = ancho(prueba, talla);
    if (px > 0 && px <= max_px) break;
  }
  if (n == 0) {
    snprintf(salida, sizeof salida, "...");
  } else {
    memcpy(salida, prueba, n + 4);
  }
  return talla;
}

PaginaMenu pagina_scroll_campo(const FichaScroll &s, const CampoScroll &c, int32_t v, Idioma i,
                               AnchoTexto ancho) {
  char nombre[PAGINA_ROTULO_TAM];
  scroll_nombre_pagina(s, nombre);
  PaginaMenu p = s_pagina(IconoMenu::Scroll, nombre, DetallePagina::Valor, ancho);
  v = campo_acotar(c, v);
  char papel[SCROLL_VALOR_TAM];
  campo_formato(c, v, papel);
  p.talla_valor = pagina_texto_que_cabe(papel, PAGINA_TALLAS_VALOR,
                                        sizeof PAGINA_TALLAS_VALOR / sizeof PAGINA_TALLAS_VALOR[0],
                                        PAGINA_RUEDA_VALOR_MAX, ancho, p.texto);
  bool tope = false;
  p.flecha_menos = campo_mover(c, v, -1, tope) != v ? FlechaGiro::Encendida : FlechaGiro::Apagada;
  p.flecha_mas = campo_mover(c, v, 1, tope) != v ? FlechaGiro::Encendida : FlechaGiro::Apagada;
  char pie[SCROLL_CAMPO_NOMBRE_TAM + 16];
  if (c.nombre[0] != '\0') {
    snprintf(pie, sizeof pie, "%s", c.nombre);
  } else {
    snprintf(pie, sizeof pie, "%s %d", texto(Texto::Campo, i), static_cast<int>(c.id));
  }
  p.talla_pie = pagina_texto_que_cabe(pie, PAGINA_TALLAS_PIE,
                                      sizeof PAGINA_TALLAS_PIE / sizeof PAGINA_TALLAS_PIE[0],
                                      PAGINA_ROTULO_ANCHO, ancho, p.pie);
  snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::TocaImprimir, i));
  return p;
}

PaginaMenu pagina_scroll_imprimiendo(const FichaScroll &s, FaseTrabajo fase, int copia,
                                     int copias, float progreso, const char *valor, Idioma i,
                                     AnchoTexto ancho) {
  char nombre[PAGINA_ROTULO_TAM];
  scroll_nombre_pagina(s, nombre);
  PaginaMenu p = s_pagina(IconoMenu::Impresora, nombre, DetallePagina::Subtitulo, ancho);
  Texto t = Texto::Imprimiendo;
  bool conectando = false;
  switch (fase) {
    case FaseTrabajo::Preparando:
    case FaseTrabajo::Conectando: t = Texto::Conectando; conectando = true; break;
    case FaseTrabajo::Buscando: t = Texto::Buscando; conectando = true; break;
    case FaseTrabajo::Quieta:
    case FaseTrabajo::Enviando:
    case FaseTrabajo::Cerrando: break;
  }
  snprintf(p.texto, sizeof p.texto, "%s", texto(t, i));
  copias = std::clamp(copias, 1, static_cast<int>(TRABAJO_COPIAS_MAX));
  copia = std::clamp(copia, 1, copias);
  char v[PAGINA_TEXTO_TAM] = "";
  if (valor != nullptr && valor[0] != '\0') campo_rotulo_pantalla(valor, 24, v, sizeof v);
  if (copias > 1) {
    snprintf(p.texto2, sizeof p.texto2, "%d %s %d", copia, texto(Texto::CopiaDe, i), copias);
    // 0.83.0: con lo sorteado detrás, si cabe en la 24 (la del subtítulo; en la 20 no hay «·»).
    // Sin ancho (las pruebas del gestor), siempre.
    if (v[0] != '\0') {
      char junto[PAGINA_TEXTO_TAM];
      const int n = snprintf(junto, sizeof junto, "%s \xC2\xB7 %s", p.texto2, v);
      if (n > 0 && static_cast<size_t>(n) < sizeof junto) {
        const int px = ancho != nullptr ? ancho(junto, 24) : 1;
        if (px > 0 && px <= PAGINA_ROTULO_ANCHO) snprintf(p.texto2, sizeof p.texto2, "%s", junto);
      }
    }
  } else if (v[0] != '\0') {
    pagina_texto_que_cabe(valor, PAGINA_TALLAS_PIE, 1, PAGINA_ROTULO_ANCHO, ancho, p.texto2);
  }
  if (conectando) {
    p.giro = true;
  } else {
    p.progreso = pagina_progreso_grados(progreso);
  }
  snprintf(p.pie, sizeof p.pie, "%s", texto(Texto::MantenParar, i));
  return p;
}

PaginaMenu pagina_scroll_fallo(FalloTrabajo f, const char *impresora,
                               Idioma i, AnchoTexto ancho) {
  PaginaMenu p = s_pagina(IconoMenu::Alerta, pagina_fallo_texto(f, i), DetallePagina::Subtitulo,
                          ancho);
  pagina_nombre_impresora(impresora, p.texto);
  snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::TocaRepetir, i));
  return p;
}
