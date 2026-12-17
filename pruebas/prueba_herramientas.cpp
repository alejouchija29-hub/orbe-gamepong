// prueba_herramientas.cpp — Pruebas de ui/herramientas (rótulos y textos del dado y la
// moneda) en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "ui/animacion_tirada.h"
#include "ui/herramientas.h"

#include "comprobar.h"

// Un dado con su resultado (0: sin tirar) y sin últimas: el de siempre.
static TextosTirada uno(TipoDado t, int resultado, Idioma i) {
  const UltimasTiradas ninguna;
  return dado_textos(t, 1, resultado > 0 ? &resultado : nullptr, ninguna, 0, i);
}

// Unas últimas con esos totales, de la más vieja a la más nueva.
static UltimasTiradas con(std::initializer_list<int> v) {
  UltimasTiradas u;
  for (int x : v) u.apuntar(x);
  return u;
}

static void prueba_rotulos() {
  COMPROBAR(igual(dado_rotulo(TipoDado::D4), "D4"));
  COMPROBAR(igual(dado_rotulo(TipoDado::D6), "D6"));
  COMPROBAR(igual(dado_rotulo(TipoDado::D8), "D8"));
  COMPROBAR(igual(dado_rotulo(TipoDado::D10), "D10"));
  COMPROBAR(igual(dado_rotulo(TipoDado::D12), "D12"));
  COMPROBAR(igual(dado_rotulo(TipoDado::D20), "D20"));
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cara, Idioma::Es), "CARA"));
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cruz, Idioma::Es), "CRUZ"));
  // Todos caben en el título de la vista.
  for (int i = 0; i < DADO_TIPOS; i++) {
    COMPROBAR(std::strlen(dado_rotulo(dado_tipo(i))) < MENU_TITULO_TAM);
  }
  // Con varios a la vez (paso 74.2): "3D6", y con uno, "D6". Se lleva a 1..4.
  char r[8];
  dado_rotulo_n(TipoDado::D6, 3, r, sizeof r);
  COMPROBAR(igual(r, "3D6"));
  dado_rotulo_n(TipoDado::D20, 4, r, sizeof r);
  COMPROBAR(igual(r, "4D20"));
  dado_rotulo_n(TipoDado::D10, 1, r, sizeof r);
  COMPROBAR(igual(r, "D10"));
  dado_rotulo_n(TipoDado::D10, 0, r, sizeof r);
  COMPROBAR(igual(r, "D10"));
  dado_rotulo_n(TipoDado::D12, 9, r, sizeof r);
  COMPROBAR(igual(r, "4D12"));
  for (int i = 0; i < DADO_TIPOS; i++) {
    for (int n = 1; n <= DADOS_MAX; n++) {
      dado_rotulo_n(dado_tipo(i), n, r, sizeof r);
      COMPROBAR(std::strlen(r) < MENU_TITULO_TAM);
    }
  }
}

static void prueba_dado_sin_tirada() {
  // Sin tirada, en grande las caras del dado (la vista las pinta en gris porque
  // hay_resultado es false) y el aviso abajo.
  TextosTirada t = uno(TipoDado::D20, 0, Idioma::Es);
  COMPROBAR(igual(t.titulo, "D20"));
  COMPROBAR(t.cara == LadoMoneda::Cara);   // en el dado no se mira
  COMPROBAR(igual(t.resultado, "20"));
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(!t.es_moneda);
  COMPROBAR(t.opciones == DADO_TIPOS);
  COMPROBAR(t.seleccion == DADO_TIPOS - 1);   // D20 es el último
  COMPROBAR(t.dado == TipoDado::D20);          // la silueta que dibuja la vista
  COMPROBAR(t.cuantos == 1 && igual(t.valores[0], "20") && igual(t.total, ""));
  COMPROBAR(t.n_ultimas == 0);
  // El aviso cabe entero en el pie (15 letras y el '\0': justo los 16).
  COMPROBAR(std::strlen(t.pie) == MENU_ROTULO_TAM - 1);
  t = uno(TipoDado::D4, 0, Idioma::Es);
  COMPROBAR(igual(t.resultado, "4"));
  COMPROBAR(t.dado == TipoDado::D4);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(!t.hay_resultado);
  t = uno(TipoDado::D6, 0, Idioma::Es);
  COMPROBAR(igual(t.resultado, "6"));
  COMPROBAR(!t.hay_resultado);
  // Todos los dados: sus caras, sin tirada.
  for (int i = 0; i < DADO_TIPOS; i++) {
    char caras[MENU_ROTULO_TAM];
    std::snprintf(caras, sizeof caras, "%d", dado_caras(dado_tipo(i)));
    t = uno(dado_tipo(i), 0, Idioma::Es);
    COMPROBAR(igual(t.resultado, caras));
    COMPROBAR(!t.hay_resultado);
  }
}

static void prueba_dado_con_tiradas() {
  // La primera tirada, aún sin verse (sin últimas): el resultado y el aviso sigue en el pie.
  TextosTirada t = uno(TipoDado::D6, 4, Idioma::Es);
  COMPROBAR(igual(t.titulo, "D6"));
  COMPROBAR(igual(t.resultado, "4") && igual(t.valores[0], "4") && igual(t.total, ""));
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR") && t.n_ultimas == 0);
  COMPROBAR(t.hay_resultado);
  COMPROBAR(t.seleccion == 1);
  // Aunque salga el mismo número que las caras, es una tirada (en blanco).
  t = uno(TipoDado::D20, 20, Idioma::Es);
  COMPROBAR(igual(t.resultado, "20"));
  COMPROBAR(t.hay_resultado);
  // Lo que no puede salir en ese dado cuenta como "no hay": las caras, en gris.
  for (int malo : {7, -3, 21}) {
    t = uno(TipoDado::D6, malo, Idioma::Es);
    COMPROBAR(igual(t.resultado, "6"));
    COMPROBAR(!t.hay_resultado);
  }
  t = uno(TipoDado::D4, -1, Idioma::Es);
  COMPROBAR(igual(t.resultado, "4"));
  COMPROBAR(!t.hay_resultado);
}

static void prueba_dado_ultimas() {
  // El pie son las últimas ya vistas, la más vieja primero; el aviso desaparece con la
  // primera.
  const int seis = 4;
  TextosTirada t = dado_textos(TipoDado::D6, 1, &seis, con({4}), 0, Idioma::Es);
  COMPROBAR(t.n_ultimas == 1 && igual(t.ultimas[0], "4") && igual(t.pie, ""));
  // La tirada en curso no se enseña: con ocultas = 1 es como si no estuviera.
  t = dado_textos(TipoDado::D6, 1, &seis, con({4}), 1, Idioma::Es);
  COMPROBAR(t.n_ultimas == 0 && igual(t.pie, "TOCA PARA TIRAR"));
  t = dado_textos(TipoDado::D20, 1, &seis, con({3, 11, 20}), 1, Idioma::Es);
  COMPROBAR(t.n_ultimas == 2 && igual(t.ultimas[0], "3") && igual(t.ultimas[1], "11"));
  COMPROBAR(igual(t.pie, ""));
  // Con más de 5, las 5 últimas (el búfer guarda más por la moneda).
  const UltimasTiradas muchas = con({1, 2, 3, 4, 5, 6});
  t = dado_textos(TipoDado::D20, 1, &seis, muchas, 0, Idioma::Es);
  COMPROBAR(t.n_ultimas == ULTIMAS_DADO);
  for (int k = 0; k < ULTIMAS_DADO; k++) {
    char e[16];
    std::snprintf(e, sizeof e, "%d", k + 2);
    COMPROBAR(igual(t.ultimas[k], e));
  }
  t = dado_textos(TipoDado::D20, 1, &seis, muchas, 1, Idioma::Es);   // sin la última, 1..5
  COMPROBAR(t.n_ultimas == 5 && igual(t.ultimas[0], "1") && igual(t.ultimas[4], "5"));
  // Un total de 80 (4 D20) cabe: dos cifras.
  const int v4[4] = {20, 20, 20, 20};
  t = dado_textos(TipoDado::D20, 4, v4, con({80, 7}), 0, Idioma::Es);
  COMPROBAR(igual(t.ultimas[0], "80") && igual(t.ultimas[1], "7") && igual(t.total, "80"));
}

static void prueba_dados_varios() {
  // 3D6: el título, el número de cada uno y el total; sin tirar, las caras y sin total.
  const int v[3] = {4, 6, 2};
  TextosTirada t = dado_textos(TipoDado::D6, 3, v, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(igual(t.titulo, "3D6") && t.cuantos == 3 && t.hay_resultado);
  COMPROBAR(igual(t.valores[0], "4") && igual(t.valores[1], "6") && igual(t.valores[2], "2"));
  COMPROBAR(igual(t.total, "12") && igual(t.resultado, "12"));
  COMPROBAR(t.opciones == DADO_TIPOS && t.seleccion == 1);
  t = dado_textos(TipoDado::D6, 3, nullptr, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(igual(t.titulo, "3D6") && t.cuantos == 3 && !t.hay_resultado);
  COMPROBAR(igual(t.valores[0], "6") && igual(t.valores[2], "6"));
  COMPROBAR(igual(t.total, "") && igual(t.resultado, ""));
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  // Uno fuera de rango: como si no hubiera tirada.
  const int mal[2] = {3, 7};
  t = dado_textos(TipoDado::D6, 2, mal, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(!t.hay_resultado && igual(t.total, ""));
  // El cuántos se lleva a 1..4.
  t = dado_textos(TipoDado::D6, 9, nullptr, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(t.cuantos == DADOS_MAX && igual(t.titulo, "4D6"));
  t = dado_textos(TipoDado::D6, 0, nullptr, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(t.cuantos == 1 && igual(t.titulo, "D6"));
  // 4 D20: el total más alto, 80.
  const int v4[4] = {20, 20, 20, 20};
  t = dado_textos(TipoDado::D20, 4, v4, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(igual(t.titulo, "4D20") && igual(t.total, "80"));
  // Con un solo dado no hay total.
  const int u = 5;
  t = dado_textos(TipoDado::D6, 1, &u, UltimasTiradas(), 0, Idioma::Es);
  COMPROBAR(igual(t.total, "") && igual(t.resultado, "5"));
}

static void prueba_moneda() {
  const UltimasTiradas ninguna;
  TextosTirada t = moneda_textos(false, LadoMoneda::Cruz, ninguna, 0, Idioma::Es);
  COMPROBAR(igual(t.titulo, "MONEDA"));
  // Sin lanzar, el lado no se mira: sin resultado, con la cara (la corona) en el
  // acento, y el aviso abajo.
  COMPROBAR(igual(t.resultado, ""));
  COMPROBAR(t.cara == LadoMoneda::Cara);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));
  COMPROBAR(!t.hay_resultado);
  COMPROBAR(t.es_moneda);
  COMPROBAR(t.opciones == 1);
  COMPROBAR(t.seleccion == 0);
  COMPROBAR(t.n_monedas == 0 && t.monedas == 0 && t.cuantos == 1);

  // Lanzada: el lado en el pie (en el centro no se escribe: lo dice la cara, en
  // blanco), nunca el anterior.
  t = moneda_textos(true, LadoMoneda::Cara, con({1}), 1, Idioma::Es);
  COMPROBAR(igual(t.resultado, "CARA"));
  COMPROBAR(t.cara == LadoMoneda::Cara);
  COMPROBAR(igual(t.pie, "CARA"));
  COMPROBAR(t.hay_resultado);
  COMPROBAR(t.es_moneda);
  t = moneda_textos(true, LadoMoneda::Cruz, con({1, 0}), 1, Idioma::Es);
  COMPROBAR(igual(t.resultado, "CRUZ"));
  COMPROBAR(t.cara == LadoMoneda::Cruz);   // la cara que se dibuja es la que ha salido
  COMPROBAR(igual(t.pie, "CRUZ"));
  COMPROBAR(t.hay_resultado);
}

// Las fichas de la moneda (paso 74.5): las últimas ya vistas, hasta 6, el bit i = la i-ésima
// (0 = la más vieja) vale 1 si salió CARA; la que rueda no cuenta.
static void prueba_moneda_fichas() {
  // Cara, cruz, cruz, cara: bits 0 y 3.
  TextosTirada t = moneda_textos(true, LadoMoneda::Cara, con({1, 0, 0, 1}), 0, Idioma::Es);
  COMPROBAR(t.n_monedas == 4 && t.monedas == 0b1001);
  // Con la última en curso (ocultas 1): las tres primeras.
  t = moneda_textos(true, LadoMoneda::Cara, con({1, 0, 0, 1}), 1, Idioma::Es);
  COMPROBAR(t.n_monedas == 3 && t.monedas == 0b001);
  // Seis: todas; con más (el búfer guarda una de más, la que rueda), las 6 últimas.
  UltimasTiradas u = con({1, 1, 0, 1, 0, 0});
  t = moneda_textos(true, LadoMoneda::Cruz, u, 0, Idioma::Es);
  COMPROBAR(t.n_monedas == ULTIMAS_MAX && t.monedas == 0b001011);
  u.apuntar(1);   // la más vieja (1) sale
  t = moneda_textos(true, LadoMoneda::Cara, u, 0, Idioma::Es);
  COMPROBAR(t.n_monedas == 6 && t.monedas == 0b100101);
  // Sin lanzar, pero con fichas (no pasa en el gestor, que entra a cero): el aviso sigue.
  t = moneda_textos(false, LadoMoneda::Cara, con({1}), 0, Idioma::Es);
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR") && t.n_monedas == 1);
}

static constexpr int FOTOGRAMAS = ANIMACION_TIRADA_FOTOGRAMAS;

static void prueba_dado_falso() {
  // Todos los dados y todos los resultados posibles.
  for (int i = 0; i < DADO_TIPOS; i++) {
    const TipoDado t = dado_tipo(i);
    const int caras = dado_caras(t);
    for (int resultado = 1; resultado <= caras; resultado++) {
      int previo = 0;
      for (int k = 0; k < FOTOGRAMAS; k++) {
        const int v = dado_falso(t, resultado, k);
        COMPROBAR(v >= 1 && v <= caras);     // un número que puede salir en ese dado
        COMPROBAR(v != previo);              // nunca el mismo dos fotogramas seguidos
        COMPROBAR(v == dado_falso(t, resultado, k));   // sin azar: siempre el mismo
        previo = v;
      }
      // El último falso no es el resultado: se nota cuando sale el de verdad.
      COMPROBAR(dado_falso(t, resultado, FOTOGRAMAS - 1) != resultado);
      // Fuera de la animación, el resultado.
      COMPROBAR(dado_falso(t, resultado, -1) == resultado);
      COMPROBAR(dado_falso(t, resultado, FOTOGRAMAS) == resultado);
    }
  }
  // En el D20 no parece que cuente: no siempre salta lo mismo.
  const int salto1 = dado_falso(TipoDado::D20, 17, 1) - dado_falso(TipoDado::D20, 17, 0);
  bool distinto = false;
  for (int k = 1; k + 1 < FOTOGRAMAS; k++) {
    const int salto = dado_falso(TipoDado::D20, 17, k + 1) - dado_falso(TipoDado::D20, 17, k);
    if (salto != salto1) distinto = true;
  }
  COMPROBAR(distinto);
}

static void prueba_moneda_falsa() {
  const LadoMoneda lados[] = {LadoMoneda::Cara, LadoMoneda::Cruz};
  for (LadoMoneda lado : lados) {
    for (int k = 0; k + 1 < FOTOGRAMAS; k++) {
      COMPROBAR(moneda_falsa(lado, k) != moneda_falsa(lado, k + 1));   // alterna
    }
    COMPROBAR(moneda_falsa(lado, FOTOGRAMAS - 1) != lado);   // el último, el contrario
    COMPROBAR(moneda_falsa(lado, -1) == lado);
    COMPROBAR(moneda_falsa(lado, FOTOGRAMAS) == lado);
  }
}

static void prueba_tirada_fotograma() {
  // DADO: el número falso en gris; título, pie y puntos como los finales.
  const int siete = 7;
  const TextosTirada final = dado_textos(TipoDado::D12, 1, &siete, con({3, 7}), 1, Idioma::Es);
  for (int k = 0; k < FOTOGRAMAS; k++) {
    const TextosTirada t = tirada_fotograma(final, k);
    char esperado[MENU_ROTULO_TAM];
    std::snprintf(esperado, sizeof esperado, "%d", dado_falso(TipoDado::D12, 7, k));
    COMPROBAR(igual(t.resultado, esperado) && igual(t.valores[0], esperado));
    COMPROBAR(!t.hay_resultado);
    COMPROBAR(igual(t.titulo, "D12"));
    COMPROBAR(t.n_ultimas == 1 && igual(t.ultimas[0], "3"));   // el pie no cambia al rodar
    COMPROBAR(t.opciones == final.opciones && t.seleccion == final.seleccion);
    COMPROBAR(!t.es_moneda);
    COMPROBAR(t.dado == TipoDado::D12);   // la silueta no cambia mientras rueda
  }
  // Fuera de la animación (-1: no hay), los finales tal cual: en blanco.
  TextosTirada t = tirada_fotograma(final, -1);
  COMPROBAR(igual(t.resultado, "7") && t.hay_resultado);
  t = tirada_fotograma(final, FOTOGRAMAS);
  COMPROBAR(igual(t.resultado, "7") && t.hay_resultado);
  // Dos cifras: el D20 con 20.
  const TextosTirada d20 = uno(TipoDado::D20, 20, Idioma::Es);
  t = tirada_fotograma(d20, 0);
  char esperado[MENU_ROTULO_TAM];
  std::snprintf(esperado, sizeof esperado, "%d", dado_falso(TipoDado::D20, 20, 0));
  COMPROBAR(igual(t.resultado, esperado));
  COMPROBAR(igual(t.pie, "TOCA PARA TIRAR"));   // la primera tirada: el aviso sigue
  // Sin resultado (no debería animarse), tal cual.
  const TextosTirada sin = uno(TipoDado::D20, 0, Idioma::Es);
  t = tirada_fotograma(sin, 0);
  COMPROBAR(igual(t.resultado, "20") && !t.hay_resultado);

  // VARIOS DADOS: uno falso por dado, cada uno con su desfase de 2 fotogramas (el primero,
  // el de siempre), sin total mientras ruedan; el título, igual.
  const int tres[3] = {4, 6, 2};
  const TextosTirada varios = dado_textos(TipoDado::D6, 3, tres, UltimasTiradas(), 0, Idioma::Es);
  for (int k = 0; k < FOTOGRAMAS; k++) {
    t = tirada_fotograma(varios, k);
    for (int d = 0; d < 3; d++) {
      std::snprintf(esperado, sizeof esperado, "%d",
                    dado_falso(TipoDado::D6, tres[d], (k + 2 * d) % FOTOGRAMAS));
      COMPROBAR(igual(t.valores[d], esperado));
    }
    COMPROBAR(igual(t.valores[0], tirada_fotograma(uno(TipoDado::D6, 4, Idioma::Es), k).valores[0]));
    COMPROBAR(igual(t.total, "") && igual(t.resultado, "") && !t.hay_resultado);
    COMPROBAR(igual(t.titulo, "3D6") && t.cuantos == 3);
  }
  t = tirada_fotograma(varios, -1);
  COMPROBAR(igual(t.total, "12") && t.hay_resultado && igual(t.valores[1], "6"));
  // Dos dados con el mismo resultado no saltan a la vez (el desfase los separa).
  const int iguales[2] = {5, 5};
  const TextosTirada gemelos = dado_textos(TipoDado::D20, 2, iguales, UltimasTiradas(), 0, Idioma::Es);
  int distintos = 0;
  for (int k = 0; k < FOTOGRAMAS; k++) {
    t = tirada_fotograma(gemelos, k);
    if (!igual(t.valores[0], t.valores[1])) distintos++;
  }
  COMPROBAR(distintos >= FOTOGRAMAS - 1);

  // MONEDA: sin resultado y con el pie vacío mientras gira (el lado no se sabe hasta
  // que cae); la cara alterna, en el acento, y en el último fotograma es la contraria
  // del resultado. Las fichas no cambian.
  const LadoMoneda lados[] = {LadoMoneda::Cara, LadoMoneda::Cruz};
  for (LadoMoneda lado : lados) {
    const TextosTirada moneda = moneda_textos(true, lado, con({1, 0, 1}), 1, Idioma::Es);
    for (int k = 0; k < FOTOGRAMAS; k++) {
      t = tirada_fotograma(moneda, k);
      COMPROBAR(igual(t.resultado, ""));
      COMPROBAR(t.cara == moneda_falsa(lado, k));
      COMPROBAR(!t.hay_resultado);
      COMPROBAR(igual(t.titulo, "MONEDA"));
      COMPROBAR(igual(t.pie, ""));
      COMPROBAR(t.es_moneda);
      COMPROBAR(t.n_monedas == 2 && t.monedas == 0b01);
    }
    COMPROBAR(tirada_fotograma(moneda, FOTOGRAMAS - 1).cara != lado);
    // Fuera de la animación (-1: no hay, o pasado el final), los finales tal cual.
    t = tirada_fotograma(moneda, -1);
    COMPROBAR(igual(t.resultado, moneda_rotulo(lado, Idioma::Es)) && t.hay_resultado && t.cara == lado);
    COMPROBAR(igual(t.pie, moneda_rotulo(lado, Idioma::Es)));
    t = tirada_fotograma(moneda, FOTOGRAMAS);
    COMPROBAR(igual(t.resultado, moneda_rotulo(lado, Idioma::Es)) && t.hay_resultado && t.cara == lado);
    COMPROBAR(igual(t.pie, moneda_rotulo(lado, Idioma::Es)));
  }
}

// En inglés (paso 34): los textos de ui/textos; los números, los dados y lo que no es
// texto, igual que en español.
static void prueba_ingles() {
  const Idioma en = Idioma::En;
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cara, en), "HEADS"));
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cruz, en), "TAILS"));
  COMPROBAR(igual(moneda_rotulo(static_cast<LadoMoneda>(9), en), ""));
  TextosTirada t = uno(TipoDado::D20, 0, en);
  COMPROBAR(igual(t.titulo, "D20") && igual(t.resultado, "20"));
  COMPROBAR(igual(t.pie, "TAP TO ROLL"));
  const int v = 17;
  t = dado_textos(TipoDado::D20, 1, &v, con({20, 17}), 0, en);
  COMPROBAR(igual(t.resultado, "17") && igual(t.pie, "") && t.n_ultimas == 2);
  t = dado_textos(TipoDado::D20, 1, &v, con({17}), 1, en);
  COMPROBAR(igual(t.pie, "TAP TO ROLL"));
  const int tres[3] = {4, 6, 2};
  t = dado_textos(TipoDado::D6, 3, tres, UltimasTiradas(), 0, en);
  COMPROBAR(igual(t.titulo, "3D6") && igual(t.total, "12"));
  t = moneda_textos(false, LadoMoneda::Cara, UltimasTiradas(), 0, en);
  COMPROBAR(igual(t.titulo, "COIN") && igual(t.resultado, ""));
  COMPROBAR(igual(t.pie, "TAP TO FLIP"));
  t = moneda_textos(true, LadoMoneda::Cruz, con({0}), 1, en);
  COMPROBAR(igual(t.titulo, "COIN") && igual(t.resultado, "TAILS") && igual(t.pie, "TAILS"));
  // Los fotogramas copian el título y, en el dado, el pie.
  const int siete = 7;
  const TextosTirada final = dado_textos(TipoDado::D12, 1, &siete, UltimasTiradas(), 0, en);
  const TextosTirada f = tirada_fotograma(final, 0);
  COMPROBAR(igual(f.titulo, "D12") && igual(f.pie, "TAP TO ROLL"));
  // Lo que no es texto no cambia con el idioma.
  const int dos = 2;
  for (int i = 0; i < DADO_TIPOS; i++) {
    const TextosTirada es = dado_textos(dado_tipo(i), 1, &dos, con({2}), 0, Idioma::Es);
    const TextosTirada x = dado_textos(dado_tipo(i), 1, &dos, con({2}), 0, en);
    COMPROBAR(igual(es.titulo, x.titulo) && igual(es.resultado, x.resultado));
    COMPROBAR(es.opciones == x.opciones && es.seleccion == x.seleccion && es.dado == x.dado &&
              es.hay_resultado == x.hay_resultado && es.es_moneda == x.es_moneda);
    COMPROBAR(igual(es.ultimas[0], x.ultimas[0]) && es.n_ultimas == x.n_ultimas);
  }
  // Un idioma desconocido, como el de serie.
  COMPROBAR(igual(moneda_textos(false, LadoMoneda::Cara, UltimasTiradas(), 0,
                                static_cast<Idioma>(IDIOMAS)).pie,
                  "TOCA PARA TIRAR"));
}

// Ningún texto se recorta, en ningún idioma: el pie y el resultado, con cada dado y cada
// cuántos, y los de la moneda, son enteros.
static void prueba_bytes() {
  for (const Idioma i : {Idioma::Es, Idioma::En}) {
    // El TextosTirada se guarda entero: un puntero a .pie de un temporal quedaría colgando.
    const TextosTirada sin_tirar = uno(TipoDado::D20, 0, i);
    const char *aviso_dado = sin_tirar.pie;
    for (int d = 0; d < DADO_TIPOS; d++) {
      const TipoDado tipo = dado_tipo(d);
      for (int n = 1; n <= DADOS_MAX; n++) {
        int valores[DADOS_MAX];
        for (int k = 0; k < DADOS_MAX; k++) valores[k] = dado_caras(tipo);   // lo más ancho
        const TextosTirada t = dado_textos(tipo, n, valores, con({80, 80, 80, 80, 80}), 0, i);
        COMPROBAR(std::strlen(t.titulo) + 1 < sizeof t.titulo);
        COMPROBAR(t.n_ultimas == ULTIMAS_DADO && igual(t.pie, ""));
        for (int k = 0; k < n; k++) COMPROBAR(std::strlen(t.valores[k]) <= 2);
        COMPROBAR(std::strlen(t.total) <= 2);
        char esperado[8];
        std::snprintf(esperado, sizeof esperado, "%d", n * dado_caras(tipo));
        COMPROBAR(n == 1 ? igual(t.total, "") : igual(t.total, esperado));
        const TextosTirada s = dado_textos(tipo, n, nullptr, UltimasTiradas(), 0, i);
        COMPROBAR(igual(s.pie, aviso_dado));
      }
    }
    // El aviso entero (en español, "TOCA PARA TIRAR" llena los 16 bytes justos).
    COMPROBAR(igual(aviso_dado, i == Idioma::Es ? "TOCA PARA TIRAR" : "TAP TO ROLL"));
    for (const LadoMoneda l : {LadoMoneda::Cara, LadoMoneda::Cruz}) {
      const TextosTirada t = moneda_textos(true, l, UltimasTiradas(), 0, i);
      COMPROBAR(igual(t.pie, moneda_rotulo(l, i)) && igual(t.resultado, moneda_rotulo(l, i)));
    }
    COMPROBAR(igual(moneda_textos(false, LadoMoneda::Cara, UltimasTiradas(), 0, i).pie,
                    i == Idioma::Es ? "TOCA PARA TIRAR" : "TAP TO FLIP"));
    COMPROBAR(igual(moneda_textos(false, LadoMoneda::Cara, UltimasTiradas(), 0, i).titulo,
                    menu_rotulo(OpcionMenu::Moneda, i)));
  }
}

int main() {
  prueba_rotulos();
  prueba_dado_sin_tirada();
  prueba_dado_con_tiradas();
  prueba_dado_ultimas();
  prueba_dados_varios();
  prueba_moneda();
  prueba_moneda_fichas();
  prueba_dado_falso();
  prueba_moneda_falsa();
  prueba_tirada_fotograma();
  prueba_ingles();
  prueba_bytes();

  return comprobar_resumen("prueba_herramientas");
}
