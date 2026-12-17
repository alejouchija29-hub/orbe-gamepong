// herramientas.cpp — Rótulos y textos de las pantallas DADO y MONEDA, sin LVGL.
// Todo cabe sin recortar: el título más largo es "MONEDA" (7 bytes de 24, con el '\0')
// y el pie más largo, "TOCA PARA TIRAR" (16 de 16, justo); en inglés, "TAP TO ROLL" y
// "TAP TO FLIP" (12). prueba_herramientas lo comprueba en los dos idiomas, y en pantalla
// también caben: ver las cuentas de vista_tirada.cpp y prueba_pagina_menu.

#include "herramientas.h"

#include <stdio.h>
#include <stdlib.h>   // atoi()

#include "animacion_tirada.h"
#include "textos.h"

// Lo que dice el pie de DADO y de MONEDA mientras no haya una tirada anterior que
// contar (Texto::AvisoDado y AvisoMoneda). En español, el mismo en los dos, para que se
// aprenda una vez ("TOCA PARA LANZAR", que sonaría mejor con la moneda, tiene 17 bytes
// con el '\0' y no cabe en MENU_ROTULO_TAM); en inglés, cada uno con su verbo.

const char *dado_rotulo(TipoDado t) {
  switch (t) {
    case TipoDado::D4: return "D4";
    case TipoDado::D6: return "D6";
    case TipoDado::D8: return "D8";
    case TipoDado::D10: return "D10";
    case TipoDado::D12: return "D12";
    case TipoDado::D20: return "D20";
  }
  return "";
}

const char *moneda_rotulo(LadoMoneda l, Idioma i) {
  switch (l) {
    case LadoMoneda::Cara: return texto(Texto::Cara, i);
    case LadoMoneda::Cruz: return texto(Texto::Cruz, i);
  }
  return "";
}

void dado_rotulo_n(TipoDado t, int cuantos, char *out, size_t tam) {
  if (cuantos < 1) cuantos = 1;
  if (cuantos > DADOS_MAX) cuantos = DADOS_MAX;
  if (cuantos == 1) {
    snprintf(out, tam, "%s", dado_rotulo(t));
  } else {
    snprintf(out, tam, "%d%s", cuantos, dado_rotulo(t));
  }
}

// true si v puede haber salido en el dado t (de 1 a sus caras); si no, es "no hay".
static bool s_es_tirada(TipoDado t, int v) {
  return v >= 1 && v <= dado_caras(t);
}

TextosTirada dado_textos(TipoDado t, int cuantos, const int *valores,
                         const UltimasTiradas &ultimas, int ocultas, Idioma i) {
  TextosTirada x = {};   // todo a cero: los textos que no se escriban quedan ""
  if (cuantos < 1) cuantos = 1;
  if (cuantos > DADOS_MAX) cuantos = DADOS_MAX;
  dado_rotulo_n(t, cuantos, x.titulo, sizeof x.titulo);
  x.cuantos = cuantos;
  x.hay_resultado = valores != nullptr;
  int total = 0;
  for (int k = 0; k < cuantos && x.hay_resultado; k++) {
    if (!s_es_tirada(t, valores[k])) x.hay_resultado = false;
    total += valores[k];
  }
  for (int k = 0; k < cuantos; k++) {
    // Sin tirada, en grande las caras del dado ("20" en el D20), que la vista pinta en el
    // acento (hay_resultado false) para que no parezcan una tirada. El "% 100" no cambia
    // nada (como mucho es un 20), pero le asegura a GCC que caben dos cifras.
    snprintf(x.valores[k], sizeof x.valores[k], "%d",
             (x.hay_resultado ? valores[k] : dado_caras(t)) % 100);
  }
  if (cuantos == 1) {
    snprintf(x.resultado, sizeof x.resultado, "%s", x.valores[0]);
  } else if (x.hay_resultado) {
    snprintf(x.total, sizeof x.total, "%d", total % 100);
    snprintf(x.resultado, sizeof x.resultado, "%s", x.total);
  }
  if (cuantos > 1) snprintf(x.rotulo_total, sizeof x.rotulo_total, "%s", texto(Texto::Total, i));
  // El pie: las últimas ya vistas (sin la tirada en curso) o, si no hay ninguna, el aviso.
  int n = ultimas.cuantas() - (ocultas < 0 ? 0 : ocultas);
  if (n > ULTIMAS_DADO) n = ULTIMAS_DADO;
  if (n < 0) n = 0;
  const int desde = ultimas.cuantas() - (ocultas < 0 ? 0 : ocultas) - n;
  for (int k = 0; k < n; k++) {
    snprintf(x.ultimas[k], sizeof x.ultimas[k], "%d", ultimas.valor(desde + k) % 100);
  }
  x.n_ultimas = n;
  if (n == 0) snprintf(x.pie, sizeof x.pie, "%s", texto(Texto::AvisoDado, i));
  x.opciones = DADO_TIPOS;
  x.seleccion = dado_indice(t);
  x.es_moneda = false;
  x.cara = LadoMoneda::Cara;   // no se mira
  x.dado = t;
  return x;
}

TextosTirada moneda_textos(bool lanzada, LadoMoneda lado, const UltimasTiradas &ultimas,
                           int ocultas, Idioma i) {
  TextosTirada x = {};
  snprintf(x.titulo, sizeof x.titulo, "%s", menu_rotulo(OpcionMenu::Moneda, i));
  x.cuantos = 1;
  // Como en el dado: sin lanzar, hay_resultado false y la vista pinta la moneda en el
  // acento, con la cara (la corona) y sin resultado ("": todavía no hay lado).
  x.hay_resultado = lanzada;
  x.cara = lanzada ? lado : LadoMoneda::Cara;
  // El pie, el lado que ha salido (el mismo texto que el resultado) o, sin lanzar, el
  // aviso.
  if (lanzada) {
    snprintf(x.resultado, sizeof x.resultado, "%s", moneda_rotulo(lado, i));
    snprintf(x.pie, sizeof x.pie, "%s", moneda_rotulo(lado, i));
  } else {
    snprintf(x.pie, sizeof x.pie, "%s", texto(Texto::AvisoMoneda, i));
  }
  // Las fichas: las últimas ya vistas, sin la tirada en curso.
  int n = ultimas.cuantas() - (ocultas < 0 ? 0 : ocultas);
  if (n > ULTIMAS_MAX) n = ULTIMAS_MAX;
  if (n < 0) n = 0;
  const int desde = ultimas.cuantas() - (ocultas < 0 ? 0 : ocultas) - n;
  for (int k = 0; k < n; k++) {
    if (ultimas.valor(desde + k) != 0) x.monedas = static_cast<uint8_t>(x.monedas | (1u << k));
  }
  x.n_monedas = n;
  x.opciones = 1;   // una sola opción: la vista no pinta puntos
  x.seleccion = 0;
  x.es_moneda = true;
  x.dado = DADO_POR_DEFECTO;   // no se mira
  return x;
}

// Lo que salta el dado falso de un fotograma al siguiente, antes de ajustarlo a las
// caras del dado (ver dado_falso()). Números sin orden aparente: con un salto fijo, en el
// D4 y el D6 parecería que cuenta (en ellos los únicos saltos fijos que no repiten
// enseguida son ±1). Uno por fotograma.
static constexpr int HERRAMIENTAS_SALTOS[] = {5, 2, 11, 7, 3, 13, 4, 9};
static_assert(sizeof HERRAMIENTAS_SALTOS / sizeof HERRAMIENTAS_SALTOS[0] >=
                  ANIMACION_TIRADA_FOTOGRAMAS,
              "hace falta un salto por fotograma");

static bool s_es_fotograma(int fotograma) {
  return fotograma >= 0 && fotograma < ANIMACION_TIRADA_FOTOGRAMAS;
}

int dado_falso(TipoDado t, int resultado, int fotograma) {
  if (!s_es_fotograma(fotograma)) return resultado;
  const int caras = dado_caras(t);
  // Se va hacia atrás desde el resultado: el fotograma k está a los saltos k..último
  // de él. Cada salto se lleva a [1, caras-1]: nunca 0 ni un múltiplo de las caras, así
  // que dos fotogramas seguidos (y el último y el resultado) nunca dan lo mismo.
  int atras = 0;
  for (int j = fotograma; j < ANIMACION_TIRADA_FOTOGRAMAS; j++) {
    atras = (atras + 1 + HERRAMIENTAS_SALTOS[j] % (caras - 1)) % caras;
  }
  // De 1..caras a 0..caras-1 para hacer la cuenta, restar y volver; "+ caras" evita
  // los negativos (en C++, -3 % 20 es -3, no 17).
  return ((resultado - 1 - atras) % caras + caras) % caras + 1;
}

LadoMoneda moneda_falsa(LadoMoneda lado, int fotograma) {
  if (!s_es_fotograma(fotograma)) return lado;
  // Hacia atrás desde el resultado, como el dado: el último fotograma es el contrario,
  // el penúltimo el mismo, y así.
  const bool contrario = (ANIMACION_TIRADA_FOTOGRAMAS - fotograma) % 2 == 1;
  if (!contrario) return lado;
  return lado == LadoMoneda::Cara ? LadoMoneda::Cruz : LadoMoneda::Cara;
}

TextosTirada tirada_fotograma(const TextosTirada &final, int fotograma) {
  if (!s_es_fotograma(fotograma) || !final.hay_resultado) return final;
  TextosTirada x = final;   // título, pie y puntos, igual que los finales (salvo el pie
                            // de la moneda)
  x.hay_resultado = false;  // en el acento: aún no es el resultado
  // El resultado se saca de los propios textos finales (los ha escrito esta misma
  // unidad): así al .ino le basta con gestor.textos_tirada(). En DADO, dado dice qué
  // dado es y resultado es su número; en MONEDA, cara es el lado que ha salido. El dado
  // (como el resto) se copia tal cual: la vista dibuja su silueta.
  if (final.es_moneda) {
    // Mientras gira, sin lado: solo la cara falsa (el lado sale con el resultado, en el
    // pie: si estuviera ya mientras gira, se sabría antes de que caiga).
    x.resultado[0] = '\0';
    x.pie[0] = '\0';
    x.cara = moneda_falsa(final.cara, fotograma);
  } else {
    // Un valor falso por dado, cada uno con su desfase (2 fotogramas por dado: con varios
    // iguales, no saltan a la vez). El primero, el de siempre. Sin total mientras ruedan.
    // Como en dado_textos(), el "% 100" solo le asegura a GCC que caben dos cifras.
    for (int k = 0; k < final.cuantos && k < DADOS_MAX; k++) {
      const int f = (fotograma + 2 * k) % ANIMACION_TIRADA_FOTOGRAMAS;
      snprintf(x.valores[k], sizeof x.valores[k], "%d",
               dado_falso(final.dado, atoi(final.valores[k]), f) % 100);
    }
    x.total[0] = '\0';
    if (final.cuantos > 1) {
      x.resultado[0] = '\0';
    } else {
      snprintf(x.resultado, sizeof x.resultado, "%s", x.valores[0]);
    }
  }
  return x;
}
