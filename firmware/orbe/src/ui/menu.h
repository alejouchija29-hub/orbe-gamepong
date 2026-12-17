// menu.h — Opciones de los menús y textos de las páginas de FORMATO y DISPOSITIVO, sin
// LVGL. Lo que pinta cada página (icono, rótulo, subtítulo o valor) lo arma
// pagina_menu.h con estos textos. Los rótulos van en mayúsculas y en UTF-8, con sus tildes
// ("BATERÍA", "SÍ"): las fuentes de los textos (montserrat_texto_24/32/40, paso 33) tienen
// Á, É, Í, Ó, Ú, Ü, Ñ, ¿ y ¡. Cada letra con tilde ocupa 2 bytes.
// Los textos salen de la tabla de ui/textos (paso 34), en el idioma que se pasa a cada
// función (como el Tema: nada de idioma global); aquí no hay ningún literal de la
// pantalla, solo qué texto de la tabla va en cada sitio. Las líneas del Serial
// (fila_*_linea) van siempre en español.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stddef.h>
#include "../app/ajustes_pantalla.h"
#include "../app/config_partida.h"
#include "../app/idioma.h"
#include "../app/juego_validar.h"

// Todas las opciones de todos los menús. Dado, Moneda y Sorteo (QUIÉN EMPIEZA, paso 56) son
// las de HERRAMIENTAS.
// (No se guardan en la flash: su número puede cambiar. Si y No, de la confirmación de
// DESCARTAR, desaparecen en el paso 36.) Resultado, Terminar y Corregir (con Reiniciar) son las del fin de la
// partida; Resultado no tiene rótulo propio: su página dice quién gana (pagina_fin()).
enum class OpcionMenu {
  Continuar,
  NuevaPartida,
  Herramientas,
  Formato,
  Dispositivo,
  Seguir,
  Reiniciar,
  SalirAlMenu,
  Dado,
  Moneda,
  Sorteo,      // QUIÉN EMPIEZA (paso 56)
  Descartar,   // pausa: borrar la partida sin terminarla (sin preguntar)
  Resultado,   // fin: quién gana, o EMPATE
  Terminar,    // fin: dar la partida por acabada y volver al menú
  Corregir,    // fin: volver a la partida (un error al sumar) y seguir jugando
  TurnoAnterior,   // pausa (paso 59, con TURNOS y algo que deshacer): deshace el último PASAR
  Historial,       // pausa y fin (paso 60): la pantalla HISTORIAL
  Contadores,      // pausa (paso 72.6): los contadores y marcadores activables, a mitad de partida
  Scrolls,         // HERRAMIENTAS (Scrolls, fases 4 y 5): los scrolls del juego activo
};

// Máximo de opciones de un menú (el principal tiene 5, los dados 6, FORMATO 6, la pausa, con todo, 7,
// y DISPOSITIVO, desde VIBRACIÓN, paso 82.1, 9); sirve para dimensionar listas, como los puntos de
// posición. Con 9 la columna de puntos de vista_pagina aún cabe dentro del anillo: mide 134 px y su
// esquina más lejana queda a ~165 px del centro, 3 px por dentro del anillo (168; lo comprueba
// prueba_pagina_menu). Más de 9 ya no cabría sin estrechar la columna.
constexpr int MENU_OPCIONES_MAX = 9;

// Bytes de los rótulos de las opciones y de las filas: "SALIR AL MENÚ" (la Ú, 2 bytes),
// el rótulo más largo, ocupa 15 con el '\0'. prueba_menu comprueba que ninguno se
// recorta.
constexpr size_t MENU_ROTULO_TAM = 16;

// Bytes de una línea del Serial (fila_*_linea): "NOMBRE: VALOR". "IDIOMA: ESPAÑOL" (la Ñ,
// 2 bytes) ocupa 17 con el '\0' y "COMANDANTE: SÍ", 16: no caben en MENU_ROTULO_TAM.
// Deja holgura; prueba_menu comprueba que ninguna se recorta.
constexpr size_t MENU_LINEA_TAM = 40;

// Bytes del resumen de CONTADORES (fila_formato_contadores_resumen): "999 / 5 ACTIVOS", el
// más largo con los CONTADORES_MAX, ocupa 16 con el '\0'. Igual que PAGINA_TEXTO_TAM.
constexpr size_t MENU_RESUMEN_TAM = 24;

// Bytes del título de una pantalla de tirada (TextosTirada, herramientas.h): "MONEDA",
// el más largo, ocupa 7 con el '\0'; deja holgura.
constexpr size_t MENU_TITULO_TAM = 24;

// Rótulo de una opción en el idioma i: "CONTINUAR", "NUEVA PARTIDA"… ("" si no es una
// opción conocida, y en Resultado, que lo pone pagina_fin()).
const char *menu_rotulo(OpcionMenu o, Idioma i);

// --- Pantallas FORMATO y DISPOSITIVO ---
// Dos carruseles de páginas a pantalla completa (pagina_menu.h), una por fila: un
// ajuste con su valor. FORMATO cambia la config con la que empieza NUEVA PARTIDA
// (ConfigPartida), y sus filas, FilaFormato, salen de la definición del juego
// (config_fila, paso 37); DISPOSITIVO cambia
// los de la pantalla (AjustesPantalla), y sus filas son las de AjustePantalla. Así app/
// no sabe nada del menú (cada enum sigue siendo de su struct). Las funciones de
// DISPOSITIVO conservan el nombre de antes (fila_ajustes_*): son los ajustes de la
// pantalla.
// Aquí van los textos: el nombre de cada fila (el rótulo de la página), su valor (el
// detalle, en grande) y la línea "VIDAS: 40" del Serial.
//
// ATENUAR y APAGAR se eligen por separado y no se limita ninguna combinación: si
// ATENUAR no es menor que APAGAR (p. ej. 1 MIN y 1 MIN), la pantalla se apaga
// directamente, sin atenuarse antes (lo decide Inactividad, ver inactividad.h). Es lo
// razonable: atenuar después de apagar no tendría sentido, y obligar a que ATENUAR sea
// menor haría que girar una fila cambiase a escondidas la otra.

// Filas de FORMATO: config_filas(def), en el orden de config_fila (en Magic, JUGADORES,
// CONTADORES, VISTA y COLORES). Caben en un carrusel con sus puntos, igual que el submenú
// de CONTADORES (config_contadores, hasta CONTADORES_MAX).
static_assert(CONTADORES_MAX <= MENU_OPCIONES_MAX, "las páginas de CONTADORES no caben");
// Desde el paso 70.1, CONTADORES lleva también los marcadores con ajuste: como mucho, tantas
// páginas como iconos de contador y marcador tiene el radial (contadores + marcadores <= 8).
static_assert(JUEGO_RADIAL_HUECOS <= MENU_OPCIONES_MAX, "las páginas de CONTADORES no caben");
static_assert(CONFIG_FILAS_MAX <= MENU_OPCIONES_MAX, "las páginas de FORMATO no caben");

// Filas de DISPOSITIVO: las de AjustePantalla, en su orden (BRILLO, ATENUAR, APAGAR,
// VIBRACIÓN, desde el paso 82.1; BATERÍA, IDIOMA, desde el paso 34; BLUETOOTH, desde el 77;
// IMPRESORA, desde los Scrolls, y VERSIÓN, la última desde el 60.1; ni IMPRESORA ni VERSIÓN son
// ajustes). En las placas sin BLE se saltan BLUETOOTH e IMPRESORA (7). La web copia el número a
// mano (DISP_N, pantallas_manual.js).
constexpr int AJUSTES_FILAS = static_cast<int>(AjustePantalla::Version) + 1;    // 9

// Nombre de una fila de FORMATO en el idioma i: "JUEGO" (paso 48.8; su valor, el nombre
// del juego, lo pone el gestor: fila_formato_valor da ""), "JUGADORES", "CONTADORES",
// "VISTA", "COLORES" o, en una de contador, su nombre en la definición def ("VIDAS", "VENENO", "COMANDANTE"); ""
// si no existe.
const char *fila_formato_rotulo(const DefinicionJuego &def, FilaFormato f, Idioma i);

// Nombre de una fila de DISPOSITIVO en el idioma i: "BRILLO", "ATENUAR", "APAGAR",
// "BATERÍA", "IDIOMA", "BLUETOOTH", "IMPRESORA" o "VERSIÓN" ("" si no existe).
const char *fila_ajustes_rotulo(AjustePantalla a, Idioma i);

// Valor de una fila de FORMATO con la config c del juego def en el idioma i: "4"
// (JUGADORES), el de su ajuste en una de contador (un número con Inicio, "40"; "SÍ" o
// "NO" con Activable) o, en VISTA, el nombre de la disposición ("FRENTE", "UNO",
// "LISTA", "FOCO", "MESA"). COLORES no tiene valor de texto (""): su página pinta un
// círculo por jugador (pagina_menu.h). CONTADORES tampoco: lleva un resumen, que no cabe
// aquí (fila_formato_contadores_resumen).
void fila_formato_valor(const DefinicionJuego &def, const ConfigPartida &c, FilaFormato f,
                        Idioma i, char (&texto)[MENU_ROTULO_TAM]);

// El resumen de la página de CONTADORES (paso 42): con qué empieza el principal y cuántos
// de los activables están en SÍ ("40 / 2 ACTIVOS", "40 / 1 ACTIVO"). Sin principal con
// ajuste, solo los activos ("2 ACTIVOS"); sin activables, solo el principal ("40"). Listar
// el valor de cada uno ya no cabría con 6 contadores.
void fila_formato_contadores_resumen(const DefinicionJuego &def, const ConfigPartida &c,
                                     Idioma i, char (&texto)[MENU_RESUMEN_TAM]);

// Valor de una fila de DISPOSITIVO con los ajustes a en el idioma i: "4" (BRILLO),
// "30 S", "2 MIN", "SÍ"… (BATERÍA y BLUETOOTH, SÍ o NO). En IDIOMA, el nombre del idioma elegido en ese mismo idioma
// ("ESPAÑOL", "ENGLISH": idioma_nombre(), igual con cualquier i). VERSIÓN no tiene valor
// (""): su página lleva las versiones (pagina_version()), y su línea del Serial, solo
// "VERSIÓN". IMPRESORA tampoco: su página lleva la impresora recordada (pagina_impresora()).
void fila_ajustes_valor(const AjustesPantalla &a, AjustePantalla f, Idioma i,
                        char (&texto)[MENU_ROTULO_TAM]);

// Texto de cada opción de ATENUAR ("15 S", "30 S", "1 MIN", "NUNCA") y de APAGAR
// ("1 MIN", "2 MIN", "5 MIN", "10 MIN", "NUNCA"), por su índice en AjustesPantalla (se
// acota, como en ajustes_atenuar_ms y ajustes_apagar_ms), en el idioma i. Se arman con
// los milisegundos de la opción (ajustes_*_ms): n + " " + la unidad ("S" o "MIN"), o
// "NUNCA" con 0; así el texto nunca dice otra cosa que el tiempo.
// Están aquí y no en app/ porque son textos de la interfaz: app/ solo sabe de números.
void fila_ajustes_atenuar_texto(int indice, Idioma i, char (&texto)[MENU_ROTULO_TAM]);
void fila_ajustes_apagar_texto(int indice, Idioma i, char (&texto)[MENU_ROTULO_TAM]);

// Nombre de una disposición en el idioma i, el valor de VISTA: "FRENTE", "UNO", "LISTA",
// "FOCO", "MESA" (Disposicion::Alrededor) o "DOS Y DOS" (se acota, como en config_normalizada: una
// desconocida no lee fuera de la tabla).
const char *fila_formato_vista_texto(Disposicion d, Idioma i);

// Nombre de un color de la paleta (el índice de ConfigPartida::colores, paso 32) en el
// idioma i: "AZUL", "ROSA", "TURQUESA", "VIOLETA", "PLATA", "ARENA", "LIMA" o "FUCSIA",
// en el orden de Tema::paleta (se acota a 0..CONFIG_COLORES - 1, como tema_color()).
const char *color_nombre(int color, Idioma i);

// La fila en una línea, para el Serial, siempre en español (como pantalla_nombre): no
// lleva idioma. "VIDAS: 40", "VENENO: SÍ", "VISTA: FRENTE", "BRILLO: 4", "APAGAR: 2 MIN"
// o "BATERÍA: NO" (COLORES, sin valor: solo "COLORES"; sus colores los escribe el .ino).
// La más larga, "IDIOMA: ESPAÑOL" (la Ñ, 2 bytes), ocupa 17 bytes con el '\0': cabe en
// MENU_LINEA_TAM (prueba_menu lo comprueba).
void fila_formato_linea(const DefinicionJuego &def, const ConfigPartida &c, FilaFormato f,
                        char (&texto)[MENU_LINEA_TAM]);
void fila_ajustes_linea(const AjustesPantalla &a, AjustePantalla f,
                        char (&texto)[MENU_LINEA_TAM]);
