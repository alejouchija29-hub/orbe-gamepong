// pose_tirada.h — Cómo están la moneda y el dado en cada instante de su animación (la
// pose), sin LVGL ni Arduino.
// AnimacionTirada dice qué fotograma toca y cuándo hay clic; aquí se calcula, a partir
// de él, lo que se mueve entre clic y clic. De la moneda: lo estrecha que se ve (gira
// sobre su eje vertical: media vuelta por fotograma) y con qué nivel de sus imágenes ya
// estrechadas se pinta, qué cara enseña y cuánto ha saltado. Del dado: en qué muesca de
// su giro va (qué fotograma pregirado de src/recursos/dados se pinta). De los dos: por
// dónde va el cometa del anillo y, tras el final, el destello del anillo durante el
// remate. La vista (VistaTirada::mostrar_pose()) solo copia la pose a LVGL; las cuentas,
// con enteros, se prueban en el PC (pruebas/prueba_pose_tirada.cpp).
// El .ino pide la pose en cada vuelta de loop() mientras el dado o la moneda giran o
// rematan (pose_dado(), pose_moneda()); LVGL repinta lo que cambie a su ritmo
// (LV_DEF_REFR_PERIOD, 33 ms).

#pragma once

#include <stdint.h>

#include "../app/tirada.h"
#include "animacion_tirada.h"
#include "silueta_dado.h"
#include "ultimas_tiradas.h"

// El ancho de la moneda, en 256 partes del normal (256 = 1×, como LV_SCALE_NONE de
// LVGL). No se le pasa a LVGL: con él se elige el nivel (pose_moneda_nivel()).
constexpr int POSE_ESCALA_NORMAL = 256;
// La más estrecha que se pide (de canto, ~5 px): se queda de cuando la moneda se
// estrechaba con lv_image_set_scale_x(), que no admite 0. Cae en el último nivel.
constexpr int POSE_ESCALA_MIN = 8;
// Cuánto sube la moneda en lo más alto del salto, en px.
constexpr int POSE_SALTO_PX = 16;
// Por dónde va el cometa del anillo, en grados de LVGL (0° a las 3, creciendo en el
// sentido de las agujas del reloj): de 90° (abajo) a 450° (= 90°), la vuelta entera al
// anillo de la tirada, que va cerrado (paso 74.1: sin la batería, salvo crítica, no hay hueco
// abajo), con el fin pasado a la vuelta siguiente para que crezca.
constexpr int POSE_ANILLO_INICIO = 90;
constexpr int POSE_ANILLO_FIN = 450;
// Lo largo del cometa, en grados.
constexpr int POSE_COMETA_GRADOS = 40;

// Los niveles de la moneda: imágenes de cada cara ya estrechadas (src/recursos/moneda),
// del 0 (la cara entera) al POSE_MONEDA_NIVELES - 1 (casi de canto). El nivel n se ve
// con el giro POSE_MONEDA_NIVEL_GRADOS[n] (los del script, MONEDA_NIVELES).
constexpr int POSE_MONEDA_NIVELES = 6;
constexpr int POSE_MONEDA_NIVEL_GRADOS[POSE_MONEDA_NIVELES] = {0, 18, 36, 54, 72, 84};
// Dónde se pasa de un nivel al siguiente, en la escala de 256: a medio camino entre los
// cosenos de sus dos ángulos (256 · cos: 256, 243,5, 207,1, 150,5, 79,1 y 26,8). Así cada
// ancho se pinta con el nivel cuyo ancho se le parece más. La prueba lo comprueba con
// std::cos().
constexpr int POSE_MONEDA_NIVEL_UMBRAL[POSE_MONEDA_NIVELES - 1] = {250, 225, 179, 115, 53};

// Las muescas del dado: cuántos fotogramas pregirados tiene cada uno (en el orden de
// TipoDado), uno por paso de giro hasta que la silueta vuelve a verse igual (los del
// script, en src/recursos/dados: el D10 tiene 12 porque la cometa solo se repite cada
// 360°).
constexpr int POSE_DADO_MUESCAS[DADO_TIPOS] = {6, 6, 6, 12, 6, 6};
// Las de los dados pequeños (silueta_dado.h) giran igual: muescas × grados por muesca = el
// periodo de la silueta.
static_assert(POSE_DADO_MUESCAS[0] * SILUETA_GRADOS_MUESCA[0] == SILUETA_PERIODO[0] &&
                  POSE_DADO_MUESCAS[1] * SILUETA_GRADOS_MUESCA[1] == SILUETA_PERIODO[1] &&
                  POSE_DADO_MUESCAS[2] * SILUETA_GRADOS_MUESCA[2] == SILUETA_PERIODO[2] &&
                  POSE_DADO_MUESCAS[3] * SILUETA_GRADOS_MUESCA[3] == SILUETA_PERIODO[3] &&
                  POSE_DADO_MUESCAS[4] * SILUETA_GRADOS_MUESCA[4] == SILUETA_PERIODO[4] &&
                  POSE_DADO_MUESCAS[5] * SILUETA_GRADOS_MUESCA[5] == SILUETA_PERIODO[5],
              "los dados pequeños giran por las mismas muescas que los grandes");
// Cuántas muescas avanza el dado en cada fotograma de la animación: dos en los cuatro
// primeros (los más cortos con RitmoTirada::Frenando) y una en los otros, así que va
// rápido al principio y frena, como la moneda. Suman 12, múltiplo de 6 y de 12: todos
// los dados acaban la tirada en la muesca 0, sin girar, como empezaron.
constexpr int POSE_DADO_MUESCAS_POR_FOTOGRAMA[ANIMACION_TIRADA_FOTOGRAMAS] = {2, 2, 2, 2,
                                                                             1, 1, 1, 1};
constexpr int pose_dado_muescas_por_tirada() {
  int n = 0;
  for (int m : POSE_DADO_MUESCAS_POR_FOTOGRAMA) n += m;
  return n;
}
static_assert(pose_dado_muescas_por_tirada() % 6 == 0 &&
                  pose_dado_muescas_por_tirada() % 12 == 0,
              "el dado debe acabar la tirada sin girar (muesca 0)");

// El radio del disco del centro del dado que queda sin tinta en todos sus fotogramas,
// en px (por abajo): el sitio del número, que va encima sin girar. Son los del script
// (DADOS_RADIO_LIBRE_* de src/recursos/dados/dados.h; vista_tirada comprueba con un
// static_assert que no pasan de ellos). La prueba de pagina_menu mira que cada número de
// cada dado quepa (en la Montserrat 40, la de todos).
constexpr int POSE_DADO_RADIO_LIBRE[DADO_TIPOS] = {31, 31, 36, 33, 36, 31};
// Cuánto se aparta el número del eje del dado, en px (negativo, hacia arriba). Solo el
// D10: su cara de delante es una cometa, más ancha arriba que abajo, y "10" se ve
// centrado en ella 4 px más arriba. El número no gira, así que su disco efectivo es el
// libre menos |dy| (lo que comprueba la prueba).
constexpr int POSE_DADO_NUMERO_DY[DADO_TIPOS] = {0, 0, 0, -4, 0, 0};
// Dónde va el eje del dado en la línea del número: tantos px por encima de su línea base.
// Es donde quedaba con la Montserrat 40 integrada (línea de 44, base 8, centrada en el eje:
// 44 - 8 - 44 / 2 = 14). La de hoy, montserrat_texto_40, tiene una línea de 45 con la
// misma base: centrada igual quedaría a 15 y el número bajaría 1 px; vista_tirada lo
// sube lo que haga falta para que quede a 14 (los mismos píxeles de antes) y la prueba
// de pagina_menu mide desde ahí.
constexpr int POSE_DADO_EJE_SOBRE_BASE = 14;

// --- Varios dados a la vez y el pie de las últimas tiradas (paso 74.3) ---
// Con 1 dado, el de siempre (los fotogramas de arriba, POSE_DADO_* y VISTA_TIRADA_DY_DADO).
// Con 2 a 4 se dibujan solo los contornos (ui/silueta_dado), en una fila en y = POSE_DADOS_Y,
// cada uno con su número (sin girar) dentro, y debajo el total y las últimas tiradas. Las
// medidas (relativas al centro de la pantalla, px, y = hacia abajo; las prueba
// pruebas/prueba_pose_dados.cpp con las fuentes reales):
// - Título (Montserrat 24, -116: de -124 a -107 de tinta) y, a 10 px, el más alto de los dados
//   (el D4 de 2, -96); el más bajo, a -15.
// - El total, en la Montserrat 58 de dígitos (de +1 a +43), y debajo "TOTAL" (la 14, de +57 a
//   +67), en el color del texto: son lo único en blanco, con el pie.
// - El pie, en la 24 como siempre (de +98 a +115): las últimas, la más vieja a la izquierda,
//   cada una en una caja de 40 de paso; la última, opaca y las demás, cada vez más apagadas (pose_ultima_opa). Nada
//   baja de +137 (la batería crítica empieza en +142), ni en x ±50.
// Todo queda a r <= 164 del centro (POSE_LIMITE_R) y los números dentro de su dado.
constexpr int POSE_DADOS_Y = -55;
constexpr int POSE_TOTAL_Y = 22;            // el centro de la etiqueta del total
constexpr int POSE_TOTAL_ROTULO_Y = 62;     // y la de "TOTAL"
constexpr int POSE_PIE_Y = 106;             // el centro de la fila de las últimas
constexpr int POSE_PIE_PASO = 40;           // entre las cajas de las últimas
constexpr int POSE_LIMITE_R = 164;          // lo más lejos del centro que llega nada
constexpr int POSE_LIMITE_Y = 137;          // lo más bajo, dentro de x ±50 (MESA_BATERIA_ARRIBA - 4)
constexpr int POSE_LIMITE_X_BATERIA = 50;

// Dónde va el dado i (0 = el de más a la izquierda) cuando se tiran cuantos (2 a 4) a la vez:
// el centro (x; y es POSE_DADOS_Y), el radio de su contorno (silueta_dado) y la fuente de su
// número (20, 24 o 32: la talla de montserrat_texto_*). Más radio donde el número no cabía
// (el D10 de 4: su cometa es estrecha); la talla, la mayor que cabe dentro del círculo
// inscrito con 3 px de margen. Fuera de rango, el de 2 dados.
struct PuestoDado {
  int x;
  int radio;
  int talla;
};
PuestoDado pose_dado_puesto(TipoDado d, int cuantos, int i);

// El centro x de la i-ésima de n cajas del pie (n = 1 a 5 últimas, de 40 px de paso), con la
// fila centrada: -80, -40, 0, 40 y 80 con 5.
constexpr int pose_pie_x(int n, int i) { return (2 * i - (n - 1)) * POSE_PIE_PASO / 2; }

// La opacidad (de 255) de la i-ésima de n últimas (del dado o de la moneda): la última, opaca, y
// las de antes cada vez más apagadas, para que se vea por dónde entran y por dónde se van. La
// más apagada, 75 (blanco sobre el fondo de HERRAMIENTAS, a más de 3:1).
constexpr int POSE_ULTIMA_OPA[ULTIMAS_MAX] = {255, 150, 125, 100, 75, 75};
constexpr int pose_ultima_opa(int n, int i) {
  return i < 0 || i >= n ? 0 : POSE_ULTIMA_OPA[(n - 1 - i) < ULTIMAS_MAX ? n - 1 - i : ULTIMAS_MAX - 1];
}

// --- La moneda con sus últimas (paso 74.5) ---
// El lado ("CARA" o "CRUZ", la 24: de +73 a +90 de tinta) sube a +80, bajo la moneda (su tinta
// llega a +57; al saltar, menos) y a 25 px de las fichas. Las últimas, hasta 6, una ficha
// redonda cada una (POSE_FICHA_R, sin letras): llena = CARA, hueca (solo el borde) = CRUZ, la
// última (la de más a la derecha) opaca y las demás, cada vez más apagadas. De +115 a +137, con la
// fila centrada (-75 a +75 con 6, hasta r = 162 en la esquina).
constexpr int POSE_MONEDA_LADO_Y = 80;
constexpr int POSE_FICHAS_Y = 126;
constexpr int POSE_FICHA_R = 11;
constexpr int POSE_FICHA_PASO = 30;
constexpr int pose_ficha_x(int n, int i) { return (2 * i - (n - 1)) * POSE_FICHA_PASO / 2; }

// Cuánto se sube el número de un dado pequeño de esa talla (px, negativo = arriba) para que la
// tinta de sus dígitos quede centrada en el dado: LVGL centra la línea y la tinta de los
// dígitos queda ~1 px por debajo en la 20 y la 32 (0,5 en la 24). La prueba lo mide.
constexpr int pose_numero_dy(int talla) { return talla == 24 ? 0 : -1; }

// Lo que la vista pinta de la moneda o del dado en un instante.
struct PoseTirada {
  int moneda_escala;        // ancho de la moneda: de POSE_ESCALA_MIN a POSE_ESCALA_NORMAL
  LadoMoneda moneda_cara;   // qué cara se ve
  int moneda_dy;            // cuánto ha subido (0 o negativo, hasta -POSE_SALTO_PX)
  bool cometa_visible;      // si se ve el cometa del anillo
  int cometa_inicio;        // sus extremos, en grados (POSE_ANILLO_INICIO..FIN)
  int cometa_fin;
  bool destello;            // el anillo en blanco (el remate tras el resultado)
  int moneda_nivel;         // con qué imagen se pinta: pose_moneda_nivel(moneda_escala)
  int dado_muesca;          // qué fotograma del dado: 0..POSE_DADO_MUESCAS[dado]-1

  bool operator==(const PoseTirada &) const = default;
};

// |cos| de una fase en 1024 partes de media vuelta, en 256 partes: 256 en 0, 0 en 512 y
// otra vez 256 en 1024 (simétrica respecto a 512). Con una tabla de 33 valores e
// interpolando entre ellos: nada de float ni de <cmath>. Fuera de 0..1024 se acota.
int pose_coseno_256(int fase_1024);

// Cuánto se ha avanzado de la animación entera con el ritmo r, t ms después de empezar,
// en 1024 partes: cada fotograma cuenta lo mismo (1024 / 8), dure lo que dure. 1024 al
// final y después.
int pose_avance_1024(RitmoTirada r, uint32_t t);

// El nivel de la moneda (0..POSE_MONEDA_NIVELES-1) que se pinta con el ancho escala
// (en 256 partes): 0 a tamaño normal, POSE_MONEDA_NIVELES-1 de canto.
int pose_moneda_nivel(int escala);

// La moneda quieta enseñando cara: a tamaño normal (nivel 0), en su sitio, sin cometa
// (sus ángulos, los del principio) y sin destello. El dado, en la muesca 0.
PoseTirada pose_reposo(LadoMoneda cara);

// La pose de la moneda que gira con el ritmo r, t ms después de empezar, para un
// lanzamiento en el que ha salido lado. En cada fotograma da media vuelta (de normal a
// de canto y otra vez a normal) y cambia de cara a mitad: la primera mitad enseña la del
// fotograma (moneda_falsa(lado, k), la misma que tirada_fotograma()) y la segunda, la del
// siguiente; en la segunda mitad del último, lado. Sube y baja en una parábola, y el
// cometa recorre el anillo. Desde la duración en adelante, la pose final: lado, a tamaño
// normal, en su sitio y con el cometa al final del anillo.
PoseTirada pose_moneda_girando(RitmoTirada r, uint32_t t, LadoMoneda lado);

// La pose de la moneda en ahora según la animación a: si está activa, la que gira; si
// está rematando, en reposo con destello; si no, en reposo. lado es el que ha salido (o
// Cara sin lanzar: lo que diga TextosTirada::cara de los textos finales).
PoseTirada pose_moneda(const AnimacionTirada &a, uint32_t ahora, LadoMoneda lado);

// La pose del dado d que rueda con el ritmo r, t ms después de empezar: en el fotograma
// k avanza POSE_DADO_MUESCAS_POR_FOTOGRAMA[k] muescas, repartidas por igual en lo que
// dura (nunca retrocede), y el cometa recorre el anillo como con la moneda. La moneda,
// en reposo (no se mira). Sin salto: el dado ya llega casi al título. Desde la duración
// en adelante, la muesca 0 y el cometa al final del anillo.
PoseTirada pose_dado_girando(RitmoTirada r, uint32_t t, TipoDado d);

// La pose del dado d en ahora según la animación a, como pose_moneda(): si está activa,
// el que rueda; si está rematando, en reposo con destello; si no, en reposo.
PoseTirada pose_dado(const AnimacionTirada &a, uint32_t ahora, TipoDado d);
