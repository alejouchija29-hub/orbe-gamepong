// ajustes_pantalla.cpp — Brillo y tiempos de la pantalla: rangos, tablas y ajustes.

#include "ajustes_pantalla.h"

#include <algorithm>

// PWM de cada nivel de brillo (el índice 0 es el nivel 1). No sube en línea recta a
// propósito: el ojo no ve el brillo de forma lineal (distingue mucho mejor los cambios
// cuando hay poca luz), así que unos escalones iguales en PWM parecerían casi iguales
// arriba y muy bruscos abajo. Son valores de partida: se ajustarán a ojo en la placa.
static constexpr uint8_t S_BRILLO_PWM[] = {26, 64, 115, 179, 255};
static_assert(sizeof S_BRILLO_PWM == AJUSTES_BRILLO_MAX - AJUSTES_BRILLO_MIN + 1,
              "un PWM por nivel");

// Milisegundos de cada opción; 0 = nunca (como en TiemposInactividad).
static constexpr uint32_t S_ATENUAR_MS[] = {15000, 30000, 60000, 0};
static constexpr uint32_t S_APAGAR_MS[] = {60000, 120000, 300000, 600000, 0};
static_assert(sizeof S_ATENUAR_MS / sizeof S_ATENUAR_MS[0] == AJUSTES_ATENUAR_OPCIONES,
              "una entrada por opción");
static_assert(sizeof S_APAGAR_MS / sizeof S_APAGAR_MS[0] == AJUSTES_APAGAR_OPCIONES,
              "una entrada por opción");

AjustesPantalla ajustes_normalizados(AjustesPantalla a) {
  a.brillo = std::clamp(a.brillo, AJUSTES_BRILLO_MIN, AJUSTES_BRILLO_MAX);
  a.atenuar = std::clamp(a.atenuar, 0, AJUSTES_ATENUAR_OPCIONES - 1);
  a.apagar = std::clamp(a.apagar, 0, AJUSTES_APAGAR_OPCIONES - 1);
  const int idioma = static_cast<int>(a.idioma);
  if (idioma < 0 || idioma >= IDIOMAS) a.idioma = IDIOMA_DEFECTO;
  return a;
}

// Suma pasos a valor sin salirse de [minimo, maximo] (como en config_partida.cpp).
static ResultadoAjuste s_sumar(int &valor, int minimo, int maximo, int pasos) {
  if (pasos == 0) return ResultadoAjuste::SinCambio;
  // En long long para que valor + pasos no desborde con pasos enormes.
  const long long destino = static_cast<long long>(valor) + pasos;
  if (destino < minimo || destino > maximo) {
    valor = destino < minimo ? minimo : maximo;
    return ResultadoAjuste::Tope;
  }
  valor = static_cast<int>(destino);
  return ResultadoAjuste::Cambio;
}

// Pone valor a SÍ (pasos > 0) o NO (pasos < 0); Tope si ya lo estaba (como en
// config_partida.cpp).
static ResultadoAjuste s_sumar_si_no(bool &valor, int pasos) {
  if (pasos == 0) return ResultadoAjuste::SinCambio;
  const bool nuevo = pasos > 0;
  if (valor == nuevo) return ResultadoAjuste::Tope;
  valor = nuevo;
  return ResultadoAjuste::Cambio;
}

ResultadoAjuste ajustes_sumar(AjustesPantalla &a, AjustePantalla cual, int pasos) {
  a = ajustes_normalizados(a);
  switch (cual) {
    case AjustePantalla::Brillo:
      return s_sumar(a.brillo, AJUSTES_BRILLO_MIN, AJUSTES_BRILLO_MAX, pasos);
    case AjustePantalla::Atenuar: return s_sumar(a.atenuar, 0, AJUSTES_ATENUAR_OPCIONES - 1, pasos);
    case AjustePantalla::Apagar: return s_sumar(a.apagar, 0, AJUSTES_APAGAR_OPCIONES - 1, pasos);
    case AjustePantalla::Vibracion: return s_sumar_si_no(a.vibracion, pasos);
    case AjustePantalla::Bateria: return s_sumar_si_no(a.bateria_porcentaje, pasos);
    case AjustePantalla::Bluetooth: return s_sumar_si_no(a.bluetooth, pasos);
    case AjustePantalla::Impresora:   // no es un ajuste: la impresora recordada va en su clave
    case AjustePantalla::Version: return ResultadoAjuste::SinCambio;   // no es un ajuste
    case AjustePantalla::Idioma: {
      int i = static_cast<int>(a.idioma);
      const ResultadoAjuste r = s_sumar(i, 0, IDIOMAS - 1, pasos);
      a.idioma = static_cast<Idioma>(i);
      return r;
    }
  }
  return ResultadoAjuste::SinCambio;
}

uint8_t ajustes_brillo_pwm(int nivel) {
  nivel = std::clamp(nivel, AJUSTES_BRILLO_MIN, AJUSTES_BRILLO_MAX);
  return S_BRILLO_PWM[nivel - AJUSTES_BRILLO_MIN];
}

uint8_t ajustes_brillo_atenuado(const AjustesPantalla &a) {
  // Atenuar nunca debe dar más luz que la normal: si el brillo elegido ya es más bajo
  // que el de atenuada, se queda en él.
  return ajustes_brillo_pwm(std::min(AJUSTES_BRILLO_ATENUADO, ajustes_normalizados(a).brillo));
}

uint32_t ajustes_atenuar_ms(int indice) {
  return S_ATENUAR_MS[std::clamp(indice, 0, AJUSTES_ATENUAR_OPCIONES - 1)];
}

uint32_t ajustes_apagar_ms(int indice) {
  return S_APAGAR_MS[std::clamp(indice, 0, AJUSTES_APAGAR_OPCIONES - 1)];
}

TiemposPantalla ajustes_tiempos(const AjustesPantalla &a) {
  return {ajustes_atenuar_ms(a.atenuar), ajustes_apagar_ms(a.apagar)};
}
