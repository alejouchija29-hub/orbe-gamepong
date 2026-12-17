// almacen.h — Guarda y lee bytes en la flash (NVS) para que sobrevivan a un apagado.
// En C++ (almacen.cpp) porque usa Preferences, la librería de Arduino sobre NVS. Es el
// único sitio donde se usa Preferences: el resto del firmware solo ve bytes.
// Qué significan esos bytes lo decide app/guardado; aquí solo se guardan tal cual.
//
// NVS (Non-Volatile Storage) es una pequeña base de datos clave → valor que ESP-IDF
// mantiene en su propia partición de la flash (0x5000 bytes con app3M_fat9M_16MB).
// Cada entrada lleva su CRC32 y escribe rotando por las páginas, para repartir el
// desgaste; aun así, la flash aguanta un número limitado de borrados, así que no
// conviene escribir en cada giro de la rueda (ver app/guardado_diferido).

#pragma once

#include <stddef.h>
#include <stdint.h>

// Espacio de nombres de NVS: agrupa nuestras claves y las separa de las de otras
// librerías. Como las claves, como mucho 15 caracteres. "mtg" es el nombre histórico
// (de antes de llamarse Orbe, paso 45); no cambiar: con otro, la placa no encontraría
// la config, la partida ni los ajustes ya guardados.
#define ALMACEN_ESPACIO "mtg"

// Claves (como mucho 15 caracteres: lo exige NVS).
#define ALMACEN_CLAVE_CONFIG "config"     // configuración de NUEVA PARTIDA
#define ALMACEN_CLAVE_PARTIDA "partida"   // partida en curso
#define ALMACEN_CLAVE_AJUSTES "ajustes"   // ajustes de la pantalla (brillo, tiempos, % batería)
// Paso 48.5 (formato en app/guardado.h): el id del juego activo y la huella del juego al
// que pertenecen la config y la partida.
#define ALMACEN_CLAVE_JUEGO "juego"
#define ALMACEN_CLAVE_HUELLA "huella"
// Paso 60 (formato en app/registro_partidas.h): la placa (uid), el último número de partida y
// la activa (la del fichero al que se añade).
#define ALMACEN_CLAVE_HISTORIAL "historial"
// Paso 62 (formato en app/nombres.h): los nombres de los jugadores (los de NUEVA PARTIDA, los
// de la partida en curso y los de siempre). De la placa, no del juego.
#define ALMACEN_CLAVE_NOMBRES "nombres"
// Paso 70 (formato en app/guardado_marcadores.h): lo que tienen los marcadores de la partida en
// curso (quién tiene cada marca, el valor de cada estado). Se guarda y se borra con la partida.
#define ALMACEN_CLAVE_MARCADORES "marcadores"
// Scrolls, fases 4 y 5 (formato en app/impresora_recordada.h): la impresora térmica recordada
// (dirección, tipo y nombre). De la placa, no del juego; buscar otra la sustituye.
#define ALMACEN_CLAVE_IMPRESORA "impresora"

// Abre el espacio ALMACEN_ESPACIO para leer y escribir. La partición NVS ya la ha
// preparado el core de Arduino antes de setup(). Se puede llamar varias veces: solo
// abre la primera. Devuelve false si NVS no se pudo abrir; entonces leer y escribir
// devuelven false.
bool almacen_iniciar();

// Copia en datos el valor de clave. Devuelve true solo si la clave existe, es de bytes
// y mide exactamente tam: así unos datos de otro tamaño (otra versión del formato) no
// se leen a medias. Si devuelve false, datos puede no haberse tocado. Para leer una
// versión anterior de otro tamaño (p. ej. los ajustes v1), se vuelve a llamar con él.
bool almacen_leer(const char *clave, uint8_t *datos, size_t tam);

// Guarda tam bytes en clave. Antes lee lo que hay y, si es igual, no escribe: no gasta
// flash por nada. Devuelve true si al terminar está guardado (escrito ahora o ya igual).
// Si se quiere saber si ha escrito, almacen_escribio() lo dice.
bool almacen_escribir(const char *clave, const uint8_t *datos, size_t tam);

// Borra clave. Si no existe, no toca nada (no gasta flash) y devuelve true: lo que se
// quería, que no esté, ya se cumple. Devuelve false si NVS no está abierto o falla al
// borrar. Sirve para la partida terminada o descartada: sin ella, al encender el menú
// no ofrece CONTINUAR. Si se quiere saber si había algo que borrar, almacen_escribio()
// lo dice.
bool almacen_borrar(const char *clave);

// true si el último almacen_escribir() o almacen_borrar() que devolvió true cambió de
// verdad la flash; false si lo que había ya era igual (o, al borrar, si no había nada).
// Solo sirve para contarlo por el Serial.
bool almacen_escribio();
