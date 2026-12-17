// tactil.h — El táctil, igual en todas las placas: arrancarlo, leer un punto y diagnosticarlo.
// Cada placa lo implementa en su carpeta (la S3, el CST816 en hw/s3/tactil.cpp). Sin Arduino:
// TactilPunto se usa también en las pruebas del PC.

#pragma once

#include <stddef.h>
#include <stdint.h>

// Un punto leído del táctil, en píxeles de la pantalla (PANTALLA_ANCHO × PANTALLA_ALTO).
struct TactilPunto {
  bool pulsado = false;   // true si hay exactamente un dedo apoyado
  uint16_t x = 0;         // de 0 a PANTALLA_ANCHO - 1
  uint16_t y = 0;         // de 0 a PANTALLA_ALTO - 1
  uint8_t gesto = 0;      // el gesto tal cual lo da el chip (0 = ninguno; no se usa)
};

// Arranca el bus I2C si hace falta, reinicia el chip y comprueba que responde el esperado.
// Devuelve false si no (el motivo, en tactil_error()).
bool tactil_iniciar();

// Qué chip es y cómo ha quedado, para el log (p. ej. "CST816T en 0x15, id 0xB5, proyecto
// 0x00, fw 0x01"). Escribe en texto (siempre terminado en \0).
void tactil_describir(char *texto, size_t tam);

// Paso en el que falló el último tactil_iniciar(), para el log. Cadena vacía si no ha
// fallado. La cadena es estática: no hay que liberarla.
const char *tactil_error();

// Lee el toque y lo deja en punto. Devuelve false si el chip no responde: entonces
// punto.pulsado = false y se suma un fallo. Un fallo es un error real.
bool tactil_leer(TactilPunto &punto);

// Lecturas fallidas desde el arranque. Sirve para diagnosticar el bus I2C, que el táctil
// comparte con otros chips: si la cuenta sube, algo se pisa en el bus o el chip no contesta.
// El .ino la escribe en el log cuando cambia.
uint32_t tactil_fallos();
