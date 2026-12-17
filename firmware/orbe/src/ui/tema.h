// tema.h — Colores de la interfaz, en una tabla, sin LVGL.
// Cada sección de los menús tiene su color: el acento (anillo, valores y puntos) y el
// fondo, ese mismo tono muy oscuro, para que se sepa dónde se está sin leer. Están
// todos aquí, en un Tema, y no repartidos por las vistas: así un modo claro sería otra
// tabla igual (tema_claro()) y las vistas no cambiarían. El modo claro no se hace ahora.
// La partida (paso 19) usa dos canales de color: el del jugador (fondo, anillo,
// "JUGADOR n" y puntos), para saber de quién es la celda sin leer, y el del contador
// (el rótulo: VIDAS en blanco, VENENO en verde, COMANDANTE en ámbar; y rojo si es
// letal). Los jugadores tienen su propia paleta, aparte de las secciones: ninguno es
// coral (HERRAMIENTAS), verde (veneno) ni ámbar (comandante), para que no se confundan.
// La mesa (FRENTE, paso 28) usa los mismos colores de jugador, uno por sector, y añade
// dos: las rayas negras entre sectores y la opacidad del número de los no elegidos.
// Desde el paso 32 cada jugador elige su color en FORMATO: la paleta tiene 8 y la config
// de la partida dice cuál lleva cada uno (un índice; de serie, J1..J4 = 0..3).
// Los colores van como 0xRRGGBB, que es lo que pide lv_color_hex(); qué se pinta con
// cada uno lo decide la vista.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stdint.h>

// Tono con que se pinta el rótulo de un contador: dice qué es (o que es letal), no el
// color. Cada contador de la definición del juego lleva el suyo por nombre
// (ui/aspecto_contador: "neutral", "poison", "commander", "tax" y, desde el paso 44, los
// del catálogo del editor de la web: "gold", "lime", "mint", "sky", "lilac", "magenta",
// "pink" y "sand"); Letal y Meta (paso 49: el contador está en su meta) salen del valor y
// van al final, sin nombre: no se eligen en el JSON (no se guardan: se pueden reordenar).
// Su color, tema_tono().
enum class TonoContador {
  Vidas, Veneno, Comandante, Impuesto,
  Oro, Lima, Menta, Cielo, Lila, Magenta, Rosa, Arena,
  Letal, Meta,
};

// Secciones de los menús, cada una con su color. La pausa y su confirmación de
// "¿BORRAR PARTIDA?" (al DESCARTAR) usan la de Continuar (verde: la partida en curso):
// así no hacen falta colores nuevos. Formato (azul) es la config de las partidas
// nuevas y Dispositivo (morado), los ajustes de la pantalla y la batería: dos secciones
// de ajustes, cada una con su color (paso 25). Neutro (gris) es el fin de una partida en
// empate (paso 26): no gana nadie, así que no lleva el color de ningún jugador. Con un
// ganador, el fin va en los colores de ese jugador (pagina_colores(), pagina_menu.h).
enum class SeccionMenu { Continuar, NuevaPartida, Herramientas, Formato, Dispositivo, Neutro };
constexpr int TEMA_SECCIONES = 6;   // cuántas hay (tamaño de Tema::secciones)

struct ColoresSeccion {
  uint32_t acento;   // 0xRRGGBB: anillo, valor y punto activo
  uint32_t fondo;    // 0xRRGGBB: fondo de toda la pantalla
};

// Colores de un jugador en la partida: los mismos dos que una sección (acento: anillo,
// "JUGADOR n" y puntos; fondo: el de la pantalla).
using ColoresJugador = ColoresSeccion;
constexpr int TEMA_PALETA = 8;   // tamaño de Tema::paleta (= CONFIG_COLORES)

struct Tema {
  ColoresSeccion secciones[TEMA_SECCIONES];   // en el orden de SeccionMenu
  uint32_t texto;                 // rótulo
  uint8_t opa_secundario;         // opacidad del subtítulo sobre el texto (0..255)
  uint8_t opa_punto_inactivo;     // la de los puntos y segmentos de nivel vacíos
  uint32_t bateria_normal;        // indicador de la batería (ver formato_bateria.h),
  uint32_t bateria_baja;          // sin fondo: sobre el de la pantalla que se vea
  uint32_t bateria_critica;
  ColoresJugador paleta[TEMA_PALETA];   // los que puede llevar cada jugador (de serie,
                                        // J1..J4 los 4 primeros)
  uint32_t contador_veneno;       // rótulo VENENO
  uint32_t contador_comandante;   // rótulo COMANDANTE Jn
  uint32_t contador_impuesto;     // rótulo IMPUESTO
  // Los tonos del catálogo de la web (paso 44): solo los rótulos y medidores de los
  // contadores que los elijan. Se leen sobre todos los fondos, pero pueden parecerse a
  // algún color de jugador (prueba_tema lo avisa, no falla).
  uint32_t contador_oro;          // tono "gold"
  uint32_t contador_lima;         // tono "lime"
  uint32_t contador_menta;        // tono "mint"
  uint32_t contador_cielo;        // tono "sky"
  uint32_t contador_lila;         // tono "lilac"
  uint32_t contador_magenta;      // tono "magenta"
  uint32_t contador_rosa;         // tono "pink"
  uint32_t contador_arena;        // tono "sand"
  uint32_t letal;                 // número, rótulo y anillo de un contador letal
  uint32_t meta;                  // lo mismo de un contador en su meta (paso 49): el oro
                                  // de NUEVA PARTIDA y de la corona
  uint32_t mesa_separador;        // las rayas entre los sectores de la mesa (FRENTE)
  uint8_t opa_apagado;            // el número de los no elegidos en LISTA (0..255; en la
                                  // mesa, opa_atenuado desde el paso 54)
  uint32_t cambio_malo;           // la cápsula del cambio acumulado si acerca a perder (paso 39)…
  uint32_t cambio_bueno;          // …y si aleja; con el texto en blanco a 4,5:1 o más
  // En un contador por rival, en la mesa, lo que no es la pareja (paso 41): el fondo del
  // sector y su texto, opaco (el mismo camino sirve para etiquetas e imágenes A8).
  uint32_t mesa_apagado_fondo;
  uint32_t mesa_apagado_texto;
  // En las vistas de mesa (FRENTE, MESA y DOS Y DOS, paso 54), quien no mide y no está
  // apagado: su número en blanco a opa_atenuado (en vez de opa_apagado, que sigue en LISTA)
  // sobre su fondo atenuado hacia el negro mesa_atenuado / 255 (tema_atenuado()). Así el
  // elegido destaca sin leer y los demás siguen diciendo de quién es cada sector.
  uint8_t opa_atenuado;
  uint8_t mesa_atenuado;
  // El borde del círculo del centro de la mesa (paso 55, ui/centro_mesa), sobre su fondo
  // (mesa_separador): un gris que se ve (3:1 o más) sin competir con los sectores.
  uint32_t mesa_centro_borde;
  // El velo del menú radial (paso 57, ui/pagina_radial): el negro de mesa_separador a esta
  // opacidad encima de la partida, que se sigue viendo debajo (a quién se está cambiando),
  // pero sin competir con los iconos del anillo (texto a opa_secundario, 3:1 o más encima).
  uint8_t radial_velo_opa;
  // El velo del selector a pantalla completa (paso 69.3, ui/selector): el mismo negro, más
  // tapado que el del radial (lo de debajo no se toca mientras se elige), con los círculos de
  // las opciones a 3:1 o más sobre él y el título a 4,5:1 (prueba_tema).
  uint8_t selector_velo_opa;
  // El aro del botón de abajo de LISTA y FOCO (paso 69.9, ui/centro_mesa): el botón va
  // sin relleno, sobre el fondo que haya (el de un jugador, el de LISTA o el negro de FOCO), y
  // su aro es el texto (blanco) a esta opacidad: 3:1 o más sobre todos ellos (prueba_tema).
  uint8_t boton_aro_opa;
};

// El tema de siempre: fondos casi negros con texto blanco.
const Tema &tema_oscuro();

// Colores de la sección s en el tema t. Una sección fuera de rango da los de Continuar.
ColoresSeccion tema_seccion(const Tema &t, SeccionMenu s);

// El color de un tono en el tema t y su opacidad (0..255): Vidas en el texto atenuado
// (opa_secundario: lo de siempre no tiene que llamar la atención), los demás en su color
// (contador_veneno, contador_comandante, contador_impuesto, contador_oro…), Letal en
// letal y Meta en meta, opacos.
struct ColorTono {
  uint32_t color;
  uint8_t opa;
};
ColorTono tema_tono(const Tema &t, TonoContador tono);

// El color del medidor de un contador (el anillo, paso 38) de un jugador con ese acento: el
// tono neutro (las vidas), en el acento del jugador; los demás, en el color de su tono
// (veneno en verde, comandante en ámbar, letal en rojo, meta en oro).
uint32_t tema_medidor(const Tema &t, TonoContador tono, uint32_t acento);

// El fondo de la cápsula del cambio acumulado (pasos 38 y 39): roja si el cambio es malo
// (formato_cambio_malo, ui/formato_contador) y verde si no. Más oscuros que letal y que el
// verde del veneno: el blanco sobre ellos no llegaría a 4,5:1 (prueba_tema).
uint32_t tema_cambio(const Tema &t, bool malo);

// El color que se ve al pintar frente (0xRRGGBB) con opacidad opa (0..255) sobre fondo,
// canal a canal y redondeando, como lo mezcla LVGL. Sirve para pintar opaco lo que antes
// iba con opacidad parcial (paso 53: la flecha ‹ › apagada y la pista "gira el borde"):
// una lv_line o un arco con opa < 255 suma la opacidad donde se solapan sus trazos (la
// punta del ángulo, las juntas, el arco con sus alas) y ahí se ve más marcado; con el
// color ya mezclado y opaco, el trazo es uniforme.
uint32_t tema_mezcla(uint32_t frente, uint32_t fondo, uint8_t opa);

// El fondo fondo (0xRRGGBB) atenuado hacia el negro en el tema t (paso 54): el negro a
// mesa_atenuado sobre él, con tema_mezcla(). Lo lleva en la mesa quien no mide.
uint32_t tema_atenuado(const Tema &t, uint32_t fondo);

// La píldora de quien ataca (paso 69.2 en UNO; desde el 69.4, la de LISTA, ui/pagina_mesa): su fondo, su borde y
// su texto. Con un atacante elegido, el fondo de su color (el de su jugador), el borde en su
// acento y el texto en blanco; deducido del turno, el borde y el texto mezclados con ese fondo a
// opa_secundario (LVGL no hace bordes discontinuos: lo deducido va apagado, como en el paso 68).
// NADIE (nadie, o sin atacante): el negro de mesa_separador con el borde en el gris de lo apagado
// de la mesa (mesa_apagado_texto: el de su centro, mesa_centro_borde, se queda en 2,3:1 sobre el
// fondo de algún jugador, y la píldora tiene que verse a 3:1) y el texto a opa_secundario sobre
// él, más claro que el borde. color es el índice de la paleta del
// atacante (sin atacante no cuenta).
struct ColoresPildora {
  uint32_t fondo;
  uint32_t borde;
  uint32_t texto;
};
ColoresPildora tema_pildora(const Tema &t, int color, bool deducida, bool nadie);

// Colores del número color de la paleta del tema t (los de un jugador: el índice que
// lleva en la config de su partida). Uno fuera de rango da el primero.
ColoresJugador tema_color(const Tema &t, int color);
