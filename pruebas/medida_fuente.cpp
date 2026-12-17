// medida_fuente.cpp — Ver medida_fuente.h.

#include "medida_fuente.h"

#include <cmath>


static const lv_font_fmt_txt_dsc_t &s_dsc(const lv_font_t &f) {
  return *static_cast<const lv_font_fmt_txt_dsc_t *>(f.dsc);
}

// Lee la siguiente letra de UTF-8 y avanza p; 0 al final y 0xFFFFFFFF si no es válida.
static uint32_t s_siguiente(const char *&p) {
  const unsigned char *u = reinterpret_cast<const unsigned char *>(p);
  if (u[0] == 0) return 0;
  int n;
  uint32_t c;
  if (u[0] < 0x80) {
    n = 1;
    c = u[0];
  } else if ((u[0] & 0xE0) == 0xC0) {
    n = 2;
    c = u[0] & 0x1F;
  } else if ((u[0] & 0xF0) == 0xE0) {
    n = 3;
    c = u[0] & 0x0F;
  } else if ((u[0] & 0xF8) == 0xF0) {
    n = 4;
    c = u[0] & 0x07;
  } else {
    return 0xFFFFFFFF;
  }
  for (int i = 1; i < n; i++) {
    if ((u[i] & 0xC0) != 0x80) return 0xFFFFFFFF;
    c = (c << 6) | (u[i] & 0x3F);
  }
  p += n;
  return c;
}

// Como get_glyph_dsc_id() de lv_font_fmt_txt.c.
uint32_t fuente_glifo(const lv_font_t &f, uint32_t letra) {
  if (letra == 0) return 0;
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  for (int i = 0; i < d.cmap_num; i++) {
    const lv_font_fmt_txt_cmap_t &m = d.cmaps[i];
    const uint32_t rcp = letra - m.range_start;   // sin signo: por debajo, enorme
    if (rcp >= m.range_length) continue;
    switch (m.type) {
      case LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY:
        return m.glyph_id_start + rcp;
      case LV_FONT_FMT_TXT_CMAP_FORMAT0_FULL: {
        const uint8_t *ofs = static_cast<const uint8_t *>(m.glyph_id_ofs_list);
        // Un 0 que no es la primera del rango es una letra que falta: sigue buscando.
        if (ofs[rcp] == 0 && letra != m.range_start) continue;
        return m.glyph_id_start + ofs[rcp];
      }
      case LV_FONT_FMT_TXT_CMAP_SPARSE_TINY:
      case LV_FONT_FMT_TXT_CMAP_SPARSE_FULL:
        for (int k = 0; k < m.list_length; k++) {
          if (m.unicode_list[k] != rcp) continue;
          if (m.type == LV_FONT_FMT_TXT_CMAP_SPARSE_TINY) return m.glyph_id_start + k;
          return m.glyph_id_start + static_cast<const uint16_t *>(m.glyph_id_ofs_list)[k];
        }
        return 0;
    }
    return 0;
  }
  return 0;
}

// Como get_kern_value() de lv_font_fmt_txt.c (sin búsqueda binaria: da lo mismo).
static int s_kern(const lv_font_t &f, uint32_t izq, uint32_t der) {
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  if (d.kern_dsc == nullptr) return 0;
  if (d.kern_classes) {
    const auto &k = *static_cast<const lv_font_fmt_txt_kern_classes_t *>(d.kern_dsc);
    const int i = k.left_class_mapping[izq];
    const int j = k.right_class_mapping[der];
    if (i > 0 && j > 0) return k.class_pair_values[(i - 1) * k.right_class_cnt + (j - 1)];
    return 0;
  }
  const auto &k = *static_cast<const lv_font_fmt_txt_kern_pair_t *>(d.kern_dsc);
  for (uint32_t p = 0; p < k.pair_cnt; p++) {
    uint32_t a, b;
    if (k.glyph_ids_size == 0) {
      const uint8_t *g = static_cast<const uint8_t *>(k.glyph_ids);
      a = g[2 * p];
      b = g[2 * p + 1];
    } else {
      const uint16_t *g = static_cast<const uint16_t *>(k.glyph_ids);
      a = g[2 * p];
      b = g[2 * p + 1];
    }
    if (a == izq && b == der) return k.values[p];
  }
  return 0;
}

// Como lv_font_get_glyph_dsc_fmt_txt(): avance con kerning, redondeado.
int fuente_avance(const lv_font_t &f, uint32_t letra, uint32_t siguiente) {
  const uint32_t g = fuente_glifo(f, letra);
  if (g == 0) return -1;
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  int kv = 0;
  const uint32_t g_sig = fuente_glifo(f, siguiente);
  if (g_sig != 0) kv = (s_kern(f, g, g_sig) * d.kern_scale) >> 4;
  int w = static_cast<int>(d.glyph_dsc[g].adv_w) + kv;
  if (w < 0) w = 0;
  return (w + 8) >> 4;
}

int fuente_ancho(const lv_font_t &f, const char *utf8) {
  const char *p = utf8;
  uint32_t letra = s_siguiente(p);
  int ancho = 0;
  while (letra != 0) {
    if (letra == 0xFFFFFFFF) return -1;
    const char *q = p;
    const uint32_t siguiente = s_siguiente(q);
    const int a = fuente_avance(f, letra, siguiente == 0xFFFFFFFF ? 0 : siguiente);
    if (a < 0) return -1;
    ancho += a;
    p = q;
    letra = siguiente;
  }
  return ancho;
}

bool fuente_pixeles(const lv_font_t &f, const char *utf8,
                    const std::function<void(int x, int y, int alfa)> &pixel) {
  if (fuente_ancho(f, utf8) < 0) return false;   // falta algún glifo
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  if (d.bpp != 4 || d.bitmap_format != 0 || d.stride != 0) return false;   // solo 4 bpp planas
  const char *p = utf8;
  uint32_t letra = s_siguiente(p);
  int pluma = 0;
  while (letra != 0) {
    const char *q = p;
    const uint32_t siguiente = s_siguiente(q);
    const lv_font_fmt_txt_glyph_dsc_t &g = d.glyph_dsc[fuente_glifo(f, letra)];
    const int x0 = pluma + g.ofs_x;
    const int y0 = (f.line_height - f.base_line) - g.box_h - g.ofs_y;
    // A 4 bpp sin stride, las filas van seguidas: el píxel i, en el nibble alto del byte
    // i / 2 si i es par.
    const uint8_t *bits = d.glyph_bitmap + g.bitmap_index;
    for (int y = 0; y < g.box_h; y++) {
      for (int x = 0; x < g.box_w; x++) {
        const int i = y * g.box_w + x;
        const int alfa = i % 2 == 0 ? bits[i / 2] >> 4 : bits[i / 2] & 0x0F;
        if (alfa > 0) pixel(x0 + x, y0 + y, alfa);
      }
    }
    pluma += fuente_avance(f, letra, siguiente);
    p = q;
    letra = siguiente;
  }
  return true;
}


// Une la caja (x, y, w, h) a t.
static void s_unir(TintaFuente &t, int x, int y, int w, int h) {
  if (!t.hay) {
    t = {true, x, x + w, y, y + h};
    return;
  }
  if (x < t.izquierda) t.izquierda = x;
  if (x + w > t.derecha) t.derecha = x + w;
  if (y < t.arriba) t.arriba = y;
  if (y + h > t.abajo) t.abajo = y + h;
}

TintaFuente fuente_tinta(const lv_font_t &f, const char *utf8) {
  TintaFuente t;
  fuente_pixeles(f, utf8, [&t](int x, int y, int) { s_unir(t, x, y, 1, 1); });
  return t;
}

TintaFuente fuente_caja(const lv_font_t &f, const char *utf8) {
  TintaFuente t;
  if (fuente_ancho(f, utf8) < 0) return t;   // falta algún glifo
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  const char *p = utf8;
  uint32_t letra = s_siguiente(p);
  int pluma = 0;
  while (letra != 0) {
    const char *q = p;
    const uint32_t siguiente = s_siguiente(q);
    const lv_font_fmt_txt_glyph_dsc_t &g = d.glyph_dsc[fuente_glifo(f, letra)];
    if (g.box_w > 0 && g.box_h > 0) {
      s_unir(t, pluma + g.ofs_x, (f.line_height - f.base_line) - g.box_h - g.ofs_y, g.box_w,
             g.box_h);
    }
    pluma += fuente_avance(f, letra, siguiente);
    p = q;
    letra = siguiente;
  }
  return t;
}

double fuente_radio_tinta(const lv_font_t &f, const char *utf8, int ancho_etiqueta,
                          double eje_y) {
  const int ancho = fuente_ancho(f, utf8);
  if (ancho < 0) return -1;
  const int pluma = (ancho_etiqueta - ancho) / 2;
  const double eje_x = ancho_etiqueta / 2.0;
  double r = 0;
  fuente_pixeles(f, utf8, [&](int x, int y, int) {
    const double d = std::hypot(pluma + x + 0.5 - eje_x, y + 0.5 - eje_y);
    if (d > r) r = d;
  });
  return r;
}

bool fuente_glifo_a8(const lv_font_t &f, uint32_t letra, uint32_t siguiente, uint8_t *pixeles,
                     int capacidad, GlifoA8 &g) {
  g = GlifoA8{};
  const uint32_t id = fuente_glifo(f, letra);
  if (id == 0) return false;
  const lv_font_fmt_txt_dsc_t &d = s_dsc(f);
  if (d.bpp != 4 || d.bitmap_format != 0 || d.stride != 0) return false;   // solo 4 bpp planas
  const lv_font_fmt_txt_glyph_dsc_t &c = d.glyph_dsc[id];
  g.avance = fuente_avance(f, letra, siguiente);
  g.ancho = c.box_w;
  g.alto = c.box_h;
  g.ofs_x = c.ofs_x;
  g.ofs_y = c.ofs_y;
  if (pixeles == nullptr) return true;
  if (g.ancho * g.alto > capacidad) return false;
  const uint8_t *bits = d.glyph_bitmap + c.bitmap_index;
  for (int i = 0; i < g.ancho * g.alto; i++) {
    const int alfa = i % 2 == 0 ? bits[i / 2] >> 4 : bits[i / 2] & 0x0F;
    pixeles[i] = static_cast<uint8_t>(alfa * 17);
  }
  g.pixeles = pixeles;
  return true;
}
