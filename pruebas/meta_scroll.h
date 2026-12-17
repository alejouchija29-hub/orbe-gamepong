// meta_scroll.h — Arma en las pruebas la META de un scroll con campos (app/scrolls_campos.h dice
// sus bytes) y sus datos de la versión 2: lo que hace la web (papel_campos.js) y
// herramientas/scrolls/enviar_scroll.py --campos.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "app/scrolls.h"

struct MetaPrueba {
  std::vector<uint8_t> b;
  void u8(int v) { b.push_back(static_cast<uint8_t>(v)); }
  void u16(int v) {
    u8(v & 0xFF);
    u8((v >> 8) & 0xFF);
  }
  void i32(int32_t v) {
    const uint32_t u = static_cast<uint32_t>(v);
    for (int i = 0; i < 4; i++) u8((u >> (8 * i)) & 0xFF);
  }
  void texto(const std::string &s) {
    u8(static_cast<int>(s.size()));
    b.insert(b.end(), s.begin(), s.end());
  }
  void numero(int id, const std::string &nombre, int32_t mn, int32_t mx, int32_t paso, int32_t ini,
              bool azar = false, bool signo = false) {
    u8(id);
    u8(0);
    u8((azar ? 1 : 0) | (signo ? 2 : 0));
    texto(nombre);
    i32(mn);
    i32(mx);
    i32(paso);
    i32(ini);
  }
  void lista(int id, const std::string &nombre, const std::vector<std::string> &ops, int ini,
             bool azar = false) {
    u8(id);
    u8(1);
    u8(azar ? 1 : 0);
    texto(nombre);
    u8(static_cast<int>(ops.size()));
    u8(ini);
    for (const auto &o : ops) texto(o);
  }
  void linea(int cx, int y, int talla, bool negrita, const std::string &t) {
    u16(cx);
    u16(y);
    u8(talla);
    u8(negrita ? 1 : 0);
    texto(t);
  }
};

// Los datos de la versión 2: u16 M, la META y la imagen empaquetada.
inline std::vector<uint8_t> datos_v2(const std::vector<uint8_t> &meta, const std::vector<uint8_t> &bits) {
  std::vector<uint8_t> d;
  d.push_back(static_cast<uint8_t>(meta.size() & 0xFF));
  d.push_back(static_cast<uint8_t>(meta.size() >> 8));
  d.insert(d.end(), meta.begin(), meta.end());
  std::vector<uint8_t> p(scroll_empaquetado_max(bits.size()));
  const size_t n = scroll_empaquetar(bits.data(), bits.size(), p.data(), p.size());
  d.insert(d.end(), p.begin(), p.begin() + static_cast<long>(n));
  return d;
}

// La META de ejemplo (protocolo/datos/scroll_campos_1.bin): un número con signo de −2 a 5 que
// empieza en 1 y una lista al azar con tildes y Ñ; dos líneas («{1}/{1}» en la 28 SemiBold y
// «y {2} monedas» en la 20 Medium) en una imagen de 80 filas con una raya en la 40.
inline std::vector<uint8_t> meta_ejemplo() {
  MetaPrueba m;
  m.u8(2);
  m.numero(1, "Fuerza", -2, 5, 1, 1, false, true);
  m.lista(2, "Botín", {"oro", "plata", "Ñu"}, 0, true);
  m.u8(2);
  m.linea(192, 30, 28, true, "{1}/{1}");
  m.linea(192, 70, 20, false, "y {2} monedas");
  return m.b;
}
constexpr int EJEMPLO_ALTO = 80;
inline std::vector<uint8_t> bits_ejemplo() {
  std::vector<uint8_t> bits(EJEMPLO_ALTO * SCROLL_BYTES_FILA, 0);
  for (int x = 0; x < SCROLL_BYTES_FILA; x++) bits[40 * SCROLL_BYTES_FILA + x] = 0xFF;
  return bits;
}
