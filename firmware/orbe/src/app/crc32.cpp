// crc32.cpp — El CRC32 de zlib, de cuatro en cuatro bits.

#include "crc32.h"

// El resto de cada medio byte: 16 filas (64 bytes) en vez de las 256 de la tabla de
// zlib. Es más lento, pero solo se usa con unos pocos KB (un juego), una vez.
static constexpr uint32_t S_TABLA[16] = {
    0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u,
    0x4DB26158u, 0x5005713Cu, 0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
    0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
};

uint32_t crc32_sumar(uint32_t crc, const void *datos, size_t n) {
  const uint8_t *p = static_cast<const uint8_t *>(datos);
  // Como zlib: el valor de fuera va sin invertir; por dentro, invertido.
  crc = ~crc;
  for (size_t i = 0; i < n; i++) {
    crc ^= p[i];
    crc = (crc >> 4) ^ S_TABLA[crc & 0x0F];
    crc = (crc >> 4) ^ S_TABLA[crc & 0x0F];
  }
  return ~crc;
}
