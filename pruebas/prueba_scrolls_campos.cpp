// prueba_scrolls_campos.cpp — Los campos de un scroll (0.83.0, app/scrolls_campos): leer la META,
// cada regla de lo que no vale, los valores (de paso en paso, con tope), cómo se escriben (con
// signo y «−»), las líneas con sus valores, el sorteo de cada copia con una fuente fija y los
// textos de la pantalla (tildes, Ñ, lo demás a ASCII). Con ESCRIBIR_EJEMPLO=1 escribe
// protocolo/datos/scroll_campos_1.bin (los datos de la versión 2 de meta_ejemplo(), el vector que
// compara la web); sin él, comprueba que sigue igual. Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "app/crc32.h"
#include "app/scrolls_campos.h"
#include "comprobar.h"
#include "meta_scroll.h"

static bool s_vale(const std::vector<uint8_t> &m, int alto = 100) {
  return campos_meta_leer(m.data(), m.size(), alto, nullptr);
}

// Una META de un campo de número y una línea, con lo que cambie quien la llama.
static std::vector<uint8_t> s_uno(int32_t mn, int32_t mx, int32_t paso, int32_t ini,
                                  const std::string &linea = "{1}", int talla = 20, int cx = 192,
                                  int y = 50) {
  MetaPrueba m;
  m.u8(1);
  m.numero(1, "N", mn, mx, paso, ini);
  m.u8(1);
  m.linea(cx, y, talla, false, linea);
  return m.b;
}

static void s_meta() {
  const std::vector<uint8_t> e = meta_ejemplo();
  static MetaScroll me;
  COMPROBAR(campos_meta_leer(e.data(), e.size(), EJEMPLO_ALTO, &me));
  COMPROBAR(me.campos.n == 2 && me.n_lineas == 2);
  const CampoScroll &a = me.campos.c[0], &b = me.campos.c[1];
  COMPROBAR(a.id == 1 && a.tipo == TipoCampo::Numero && a.signo && !a.azar);
  COMPROBAR(igual(a.nombre, "Fuerza") && a.minimo == -2 && a.maximo == 5 && a.paso == 1 &&
            a.inicio == 1);
  COMPROBAR(b.id == 2 && b.tipo == TipoCampo::Lista && b.azar && b.n_opciones == 3);
  COMPROBAR(igual(b.nombre, "Botín") && igual(b.opciones[2], "Ñu") && b.inicio == 0);
  COMPROBAR(b.minimo == 0 && b.maximo == 2 && b.paso == 1);
  COMPROBAR(me.lineas[0].cx == 192 && me.lineas[0].y_base == 30 && me.lineas[0].talla == 28 &&
            me.lineas[0].negrita && igual(me.lineas[0].texto, "{1}/{1}"));
  COMPROBAR(me.lineas[1].talla == 20 && !me.lineas[1].negrita &&
            igual(me.lineas[1].texto, "y {2} monedas"));
  // Sin out solo comprueba, igual.
  COMPROBAR(s_vale(e, EJEMPLO_ALTO));
  // La línea 70 no cabe en 70 filas.
  COMPROBAR(!s_vale(e, 70));
  COMPROBAR(s_vale(e, 71));

  // Cada regla.
  COMPROBAR(s_vale(s_uno(0, 1000, 1, 700)));
  COMPROBAR(s_vale(s_uno(-99999, 99999, 1, 0)));
  COMPROBAR(!s_vale(s_uno(-100000, 5, 1, 0)));          // fuera de ±99999
  COMPROBAR(!s_vale(s_uno(0, 100000, 1, 0)));
  COMPROBAR(!s_vale(s_uno(5, 4, 1, 5)));                // máximo < mínimo
  COMPROBAR(!s_vale(s_uno(0, 10, 0, 0)));               // paso 0
  COMPROBAR(!s_vale(s_uno(0, 10, 3, 4)));               // empieza fuera de los pasos
  COMPROBAR(s_vale(s_uno(0, 10, 3, 9)));
  COMPROBAR(!s_vale(s_uno(0, 10, 1, 11)));              // empieza fuera del rango
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "sin campo")));   // la línea no nombra ninguno
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{2}")));         // ni uno que exista
  COMPROBAR(s_vale(s_uno(0, 5, 1, 1, "{1} y {2}")));    // {2} sin campo: tal cual
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "")));            // vacía
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1}", 24)));     // talla que no es del editor
  COMPROBAR(s_vale(s_uno(0, 5, 1, 1, "{1}", 60)));
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1}", 20, 385)));   // fuera del papel
  COMPROBAR(s_vale(s_uno(0, 5, 1, 1, "{1}", 20, 384)));
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1}", 20, 192, 100)));
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1}\xC2\xAD")));    // el guion suave
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1} \xC4\x80")));   // Ā, fuera del recorte
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1} \xC3")));       // UTF-8 cortado
  COMPROBAR(!s_vale(s_uno(0, 5, 1, 1, "{1} \xC1\x81")));   // largo de más
  COMPROBAR(s_vale(s_uno(0, 5, 1, 1, "{1} \xE2\x86\x92 \xE2\x80\xA6")));   // → …
  {
    std::vector<uint8_t> m = s_uno(0, 5, 1, 1);
    m.push_back(0);
    COMPROBAR(!s_vale(m));                              // algo detrás
    m.pop_back();
    m.pop_back();
    COMPROBAR(!s_vale(m));                              // cortada
    COMPROBAR(!campos_meta_leer(nullptr, 0, 100, nullptr));
  }
  {
    MetaPrueba m;
    m.u8(0);
    COMPROBAR(!s_vale(m.b));                            // sin campos
  }
  {
    MetaPrueba m;
    m.u8(3);
    for (int i = 0; i < 3; i++) m.numero(1 + i % 2, "", 0, 1, 1, 0);
    m.u8(1);
    m.linea(10, 10, 20, false, "{1}");
    COMPROBAR(!s_vale(m.b));                            // tres campos
  }
  {
    MetaPrueba m;
    m.u8(2);
    m.numero(1, "", 0, 1, 1, 0);
    m.numero(1, "", 0, 1, 1, 0);
    m.u8(1);
    m.linea(10, 10, 20, false, "{1}");
    COMPROBAR(!s_vale(m.b));                            // id repetido
  }
  {
    MetaPrueba m;
    m.u8(1);
    m.numero(3, "", 0, 1, 1, 0);
    m.u8(1);
    m.linea(10, 10, 20, false, "{3}");
    COMPROBAR(!s_vale(m.b));                            // id 3
  }
  {
    MetaPrueba m;
    m.u8(1);
    m.numero(1, "12345678901234567", 0, 1, 1, 0);   // 17 letras
    m.u8(1);
    m.linea(10, 10, 20, false, "{1}");
    COMPROBAR(!s_vale(m.b));
    m = MetaPrueba{};
    m.u8(1);
    m.numero(1, "ÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑÑ", 0, 1, 1, 0);    // 16 letras de 2 bytes
    m.u8(1);
    m.linea(10, 10, 20, false, "{1}");
    COMPROBAR(s_vale(m.b));
  }
  {
    MetaPrueba m;
    m.u8(1);   // un campo: id 1, número y flags desconocidos
    m.u8(1);
    m.u8(0);
    m.u8(4);
    m.texto("");
    m.i32(0);
    m.i32(1);
    m.i32(1);
    m.i32(0);
    m.u8(1);
    m.linea(10, 10, 20, false, "{1}");
    COMPROBAR(!s_vale(m.b));
  }
  // Listas.
  const auto lista = [](const std::vector<std::string> &ops, int ini, int lineas = 1) {
    MetaPrueba m;
    m.u8(1);
    m.lista(1, "L", ops, ini);
    m.u8(lineas);
    for (int i = 0; i < lineas; i++) m.linea(192, 20, 40, true, "{1}");
    return s_vale(m.b);
  };
  COMPROBAR(lista({"a"}, 0));
  COMPROBAR(!lista({}, 0));
  COMPROBAR(!lista({"a", "b"}, 2));
  COMPROBAR(!lista({"a", ""}, 0));
  COMPROBAR(lista({"123456789012345678901234"}, 0));
  COMPROBAR(!lista({"1234567890123456789012345"}, 0));
  COMPROBAR(lista({"ÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁ"}, 0));
  std::vector<std::string> veinte(20, "x"), veintiuno(21, "x");
  COMPROBAR(lista(veinte, 19));
  COMPROBAR(!lista(veintiuno, 0));
  COMPROBAR(lista({"a"}, 0, 16));
  COMPROBAR(!lista({"a"}, 0, 17));
  COMPROBAR(!lista({"a"}, 0, 0));
  // Una línea que con sus valores pasaría de SCROLL_LINEA_RESUELTA_TAM.
  {
    MetaPrueba m;
    m.u8(1);
    m.lista(1, "L", {"ÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁÁ"}, 0);
    m.u8(1);
    std::string larga;
    for (int i = 0; i < 12; i++) larga += "{1}";
    m.linea(192, 20, 20, false, larga);
    COMPROBAR(!s_vale(m.b));   // 12 × 48 bytes
  }
}

static void s_datos() {
  const std::vector<uint8_t> d = datos_v2(meta_ejemplo(), bits_ejemplo());
  COMPROBAR(campos_datos_validos(d.data(), d.size(), EJEMPLO_ALTO, 2));
  COMPROBAR(campos_datos_validos(d.data(), d.size(), EJEMPLO_ALTO, 0));
  COMPROBAR(!campos_datos_validos(d.data(), d.size(), EJEMPLO_ALTO, 1));   // otro fields
  COMPROBAR(!campos_datos_validos(d.data(), d.size(), EJEMPLO_ALTO + 1, 2));   // otro alto
  std::vector<uint8_t> mal = d;
  mal[0] = 0xFF;
  mal[1] = 0x7F;
  COMPROBAR(!campos_datos_validos(mal.data(), mal.size(), EJEMPLO_ALTO, 2));   // M de más
  mal = d;
  mal.pop_back();
  COMPROBAR(!campos_datos_validos(mal.data(), mal.size(), EJEMPLO_ALTO, 2));   // imagen corta
  // Las partes.
  const uint8_t *meta, *img;
  size_t m, ni;
  COMPROBAR(scroll_partes(d.data(), d.size(), 2, meta, m, img, ni));
  COMPROBAR(m == meta_ejemplo().size() && meta == d.data() + 2 && ni == d.size() - 2 - m);
  COMPROBAR(scroll_partes(d.data(), d.size(), 1, meta, m, img, ni) && m == 0 && ni == d.size());
  COMPROBAR(!scroll_partes(d.data(), 2 + meta_ejemplo().size(), 2, meta, m, img, ni));
  COMPROBAR(!scroll_partes(d.data(), d.size(), 3, meta, m, img, ni));

  // El vector de la web.
  const char *ruta = "protocolo/datos/scroll_campos_1.bin";
  const uint32_t crc = crc32_sumar(0, d.data(), d.size());
  std::printf("scroll_campos_1.bin: %zu bytes (META %zu), crc %08x\n", d.size(),
              meta_ejemplo().size(), (unsigned)crc);
  if (std::getenv("ESCRIBIR_EJEMPLO") != nullptr) {
    std::ofstream f(ruta, std::ios::binary);
    f.write(reinterpret_cast<const char *>(d.data()), static_cast<std::streamsize>(d.size()));
    COMPROBAR(f.good());
  } else {
    std::ifstream f(ruta, std::ios::binary);
    const std::vector<uint8_t> leido((std::istreambuf_iterator<char>(f)),
                                     std::istreambuf_iterator<char>());
    COMPROBAR(leido == d);
  }
}

static void s_valores() {
  CampoScroll c;
  c.minimo = 0;
  c.maximo = 1000;
  c.paso = 1;
  COMPROBAR(campo_n_valores(c) == 1001);
  COMPROBAR(campo_valor(c, 700) == 700 && campo_valor(c, 5000) == 1000);
  bool tope = false;
  COMPROBAR(campo_mover(c, 700, 1, tope) == 701 && !tope);
  COMPROBAR(campo_mover(c, 700, 25, tope) == 725 && !tope);   // un giro rápido, proporcional
  COMPROBAR(campo_mover(c, 990, 25, tope) == 1000 && tope);
  COMPROBAR(campo_mover(c, 1000, 1, tope) == 1000 && tope);
  COMPROBAR(campo_mover(c, 0, -1, tope) == 0 && tope);
  c.minimo = -10;
  c.maximo = 10;
  c.paso = 4;   // −10, −6, −2, 2, 6, 10
  COMPROBAR(campo_n_valores(c) == 6);
  COMPROBAR(campo_acotar(c, 0) == 2 && campo_acotar(c, -1) == -2 && campo_acotar(c, 99) == 10);
  COMPROBAR(campo_acotar(c, -99) == -10);
  COMPROBAR(campo_mover(c, -2, 2, tope) == 6 && !tope);
  c.maximo = 11;   // el 11 no es un paso: el último, 10
  COMPROBAR(campo_n_valores(c) == 6 && campo_valor(c, 5) == 10);

  char t[SCROLL_VALOR_TAM];
  CampoScroll n;
  n.minimo = -5;
  n.maximo = 5;
  campo_formato(n, 3, t);
  COMPROBAR(igual(t, "3"));
  campo_formato(n, -2, t);
  COMPROBAR(igual(t, "\xE2\x88\x92" "2"));
  campo_formato(n, 0, t);
  COMPROBAR(igual(t, "0"));
  n.signo = true;
  campo_formato(n, 0, t);
  COMPROBAR(igual(t, "+0"));
  campo_formato(n, 3, t);
  COMPROBAR(igual(t, "+3"));
  campo_formato(n, -99999, t);
  COMPROBAR(igual(t, "\xE2\x88\x92" "99999"));
  CampoScroll l;
  l.tipo = TipoCampo::Lista;
  l.n_opciones = 2;
  std::strcpy(l.opciones[0], "oro");
  std::strcpy(l.opciones[1], "Ñu");
  campo_formato(l, 1, t);
  COMPROBAR(igual(t, "Ñu"));
  campo_formato(l, 2, t);
  COMPROBAR(igual(t, ""));

  // Resolver las líneas.
  const std::vector<uint8_t> e = meta_ejemplo();
  static MetaScroll m;
  COMPROBAR(campos_meta_leer(e.data(), e.size(), EJEMPLO_ALTO, &m));
  const int32_t v[2] = {-2, 2};
  char r[SCROLL_LINEA_RESUELTA_TAM];
  COMPROBAR(campos_resolver(m.lineas[0].texto, m.campos, v, r, sizeof r));
  COMPROBAR(igual(r, "\xE2\x88\x92" "2/" "\xE2\x88\x92" "2"));
  COMPROBAR(campos_resolver(m.lineas[1].texto, m.campos, v, r, sizeof r));
  COMPROBAR(igual(r, "y Ñu monedas"));
  COMPROBAR(campos_resolver("{1} {3} {2}", m.campos, v, r, sizeof r));
  COMPROBAR(igual(r, "\xE2\x88\x92" "2 {3} Ñu"));
  COMPROBAR(!campos_resolver("y {2} monedas", m.campos, v, r, 8));   // no cabe
}

// Una fuente que da 0, 1, 2… (aleatorio_menor_que la toma tal cual mientras no tenga sesgo).
static uint32_t s_cuenta = 0;
static uint32_t s_fuente() { return s_cuenta++; }

static void s_sorteo() {
  const std::vector<uint8_t> e = meta_ejemplo();
  static MetaScroll m;
  COMPROBAR(campos_meta_leer(e.data(), e.size(), EJEMPLO_ALTO, &m));
  const int32_t elegidos[2] = {4, 0};
  int vistos[3] = {};
  s_cuenta = 0;
  for (int i = 0; i < 30; i++) {
    int32_t v[2] = {};
    campos_valores_copia(m.campos, elegidos, s_fuente, v);
    COMPROBAR(v[0] == 4);                 // el elegido, siempre
    COMPROBAR(v[1] >= 0 && v[1] <= 2);    // al azar
    if (v[1] >= 0 && v[1] <= 2) vistos[v[1]]++;
  }
  COMPROBAR(vistos[0] == 10 && vistos[1] == 10 && vistos[2] == 10);
  // Un elegido que ya no es un valor (el scroll cambió): al más cercano.
  const int32_t raro[2] = {99, 0};
  int32_t v[2] = {};
  campos_valores_copia(m.campos, raro, s_fuente, v);
  COMPROBAR(v[0] == 5);
}

static void s_pantalla() {
  char t[64];
  campo_rotulo_pantalla("Botín", 24, t, sizeof t);
  COMPROBAR(igual(t, "BOTÍN"));
  campo_rotulo_pantalla("año ñu ü", 40, t, sizeof t);
  COMPROBAR(igual(t, "AÑO ÑU Ü"));
  campo_rotulo_pantalla("À la carte, Ça", 32, t, sizeof t);
  COMPROBAR(igual(t, "A LA CARTE, CA"));
  campo_rotulo_pantalla("Straße", 20, t, sizeof t);
  COMPROBAR(igual(t, "STRASSE"));
  campo_rotulo_pantalla("\xE2\x88\x92" "3 \xC2\xB7 x", 24, t, sizeof t);
  COMPROBAR(igual(t, "\xE2\x88\x92" "3 \xC2\xB7 X"));
  campo_rotulo_pantalla("\xE2\x88\x92" "3 \xC2\xB7 x", 32, t, sizeof t);
  COMPROBAR(igual(t, "-3 - X"));
  campo_rotulo_pantalla("«sí»… → ¿qué? {a}", 20, t, sizeof t);
  COMPROBAR(igual(t, "\"SÍ\"... > ¿QUÉ? (A)"));
  campo_rotulo_pantalla("\xE2\x80\x9C" "x" "\xE2\x80\x9D \xE2\x80\x93 \xE2\x80\x98y\xE2\x80\x99", 20, t,
                        sizeof t);
  COMPROBAR(igual(t, "\"X\" - 'Y'"));
  campo_rotulo_pantalla("ÁÁÁÁ", 20, t, 6);   // no parte una letra
  COMPROBAR(igual(t, "ÁÁ"));
  campo_rotulo_pantalla(nullptr, 20, t, sizeof t);
  COMPROBAR(igual(t, ""));
  // Todo lo que sale es de la pantalla: 0x20–0x5F y las de las fuentes.
  for (uint32_t c = 0x20; c <= 0x2212; c++) {
    if (!campo_letra_imprimible(c)) continue;
    char in[8] = {};
    if (c < 0x80) {
      in[0] = (char)c;
    } else if (c < 0x800) {
      in[0] = (char)(0xC0 | (c >> 6));
      in[1] = (char)(0x80 | (c & 0x3F));
    } else {
      in[0] = (char)(0xE0 | (c >> 12));
      in[1] = (char)(0x80 | ((c >> 6) & 0x3F));
      in[2] = (char)(0x80 | (c & 0x3F));
    }
    for (int talla : {20, 24, 32, 40}) {
      campo_rotulo_pantalla(in, talla, t, sizeof t);
      COMPROBAR((c == '?' || t[0] != '?') && t[0] != '\0');
      for (const char *p = t; *p != '\0';) {
        uint32_t k;
        COMPROBAR(campo_utf8_siguiente(p, k));
        const bool ok = (k >= 0x20 && k <= 0x5F) || k == 0xC1 || k == 0xC9 || k == 0xCD ||
                        k == 0xD3 || k == 0xDA || k == 0xDC || k == 0xD1 || k == 0xA1 ||
                        k == 0xBF || (talla <= 24 && (k == 0x2212 || k == 0xB7));
        if (!ok) std::printf("  U+%04X da U+%04X en la %d\n", (unsigned)c, (unsigned)k, talla);
        COMPROBAR(ok);
      }
    }
  }
}

int main() {
  s_meta();
  s_datos();
  s_valores();
  s_sorteo();
  s_pantalla();
  return comprobar_resumen("prueba_scrolls_campos");
}
