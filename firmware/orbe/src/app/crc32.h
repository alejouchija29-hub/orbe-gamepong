// crc32.h — El CRC32 de unos bytes (paso 48.2): el de zlib (zlib.crc32() de Python, el
// de PNG y de ZIP; polinomio 0xEDB88320, reflejado, empieza y acaba con todos los bits a
// 1). Es el de la huella de un juego (enviar_juego.py y huella.js de la web).
// Se puede calcular por trozos: crc32_sumar(crc32_sumar(0, a, na), b, nb) es el CRC32
// de a seguido de b, sin juntarlos en un búfer.
// No depende de Arduino: se prueba en el PC (pruebas/).

#pragma once

#include <stddef.h>
#include <stdint.h>

// El CRC32 de lo que se llevaba (crc; 0 para empezar) seguido de los n bytes de datos.
uint32_t crc32_sumar(uint32_t crc, const void *datos, size_t n);
