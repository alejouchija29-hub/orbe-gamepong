// tirada.cpp — Tirar un dado, lanzar una moneda o sortear quién empieza.

#include "tirada.h"

int dado_caras(TipoDado t) {
  switch (t) {
    case TipoDado::D4:  return 4;
    case TipoDado::D6:  return 6;
    case TipoDado::D8:  return 8;
    case TipoDado::D10: return 10;
    case TipoDado::D12: return 12;
    case TipoDado::D20: return 20;
  }
  return 20;   // no se llega: el switch cubre todos (está para que el compilador no avise)
}

int dado_tirar(TipoDado t, FuenteAleatoria f) {
  // aleatorio_menor_que da 0..caras-1; los dados empiezan en 1.
  return 1 + static_cast<int>(aleatorio_menor_que(f, static_cast<uint32_t>(dado_caras(t))));
}

int dados_tirar(TipoDado t, int n, FuenteAleatoria f, int *out) {
  if (n < 1) n = 1;
  if (n > DADOS_MAX) n = DADOS_MAX;
  int total = 0;
  for (int i = 0; i < n; i++) {
    out[i] = dado_tirar(t, f);
    total += out[i];
  }
  return total;
}

int dado_indice(TipoDado t) {
  return static_cast<int>(t);   // el enum va de 0 a DADO_TIPOS-1, en orden
}

TipoDado dado_tipo(int indice) {
  if (indice < 0) indice = 0;
  if (indice > DADO_TIPOS - 1) indice = DADO_TIPOS - 1;
  return static_cast<TipoDado>(indice);
}

LadoMoneda moneda_lanzar(FuenteAleatoria f) {
  return aleatorio_menor_que(f, 2) == 0 ? LadoMoneda::Cara : LadoMoneda::Cruz;
}

int jugador_sortear(int jugadores, FuenteAleatoria f) {
  if (jugadores <= 1) return 0;
  return static_cast<int>(aleatorio_menor_que(f, static_cast<uint32_t>(jugadores)));
}
