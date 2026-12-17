// prueba_ajustes_pantalla.cpp — Pruebas de app/ajustes_pantalla en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <climits>
#include <cstdio>
#include <initializer_list>

#include "app/ajustes_pantalla.h"

#include "comprobar.h"

static constexpr ResultadoAjuste SIN = ResultadoAjuste::SinCambio;
static constexpr ResultadoAjuste CAMBIO = ResultadoAjuste::Cambio;
static constexpr ResultadoAjuste TOPE = ResultadoAjuste::Tope;
static constexpr AjustePantalla BRILLO = AjustePantalla::Brillo;
static constexpr AjustePantalla ATENUAR = AjustePantalla::Atenuar;
static constexpr AjustePantalla APAGAR = AjustePantalla::Apagar;
static constexpr AjustePantalla BATERIA = AjustePantalla::Bateria;
static constexpr AjustePantalla VIBRACION = AjustePantalla::Vibracion;
static constexpr AjustePantalla IDIOMA = AjustePantalla::Idioma;
static constexpr AjustePantalla BLUETOOTH = AjustePantalla::Bluetooth;
static constexpr AjustePantalla VERSION = AjustePantalla::Version;

static void prueba_defecto() {
  const AjustesPantalla a;
  COMPROBAR(a.brillo == 4);
  COMPROBAR(a.bateria_porcentaje == true);   // se ve el %
  COMPROBAR(a.bateria_porcentaje == AJUSTES_BATERIA_PORCENTAJE_DEFECTO);
  COMPROBAR(a.idioma == Idioma::Es);   // español
  COMPROBAR(a.idioma == IDIOMA_DEFECTO);
  COMPROBAR(a.bluetooth == false);   // paso 77: de serie, NO
  COMPROBAR(a.bluetooth == AJUSTES_BLUETOOTH_DEFECTO);
  COMPROBAR(a.vibracion == true);    // paso 82.1: de serie, SÍ
  COMPROBAR(a.vibracion == AJUSTES_VIBRACION_DEFECTO);
  COMPROBAR(IDIOMAS == 2);
  COMPROBAR(ajustes_atenuar_ms(a.atenuar) == 30000);   // 30 S
  COMPROBAR(ajustes_apagar_ms(a.apagar) == 120000);    // 2 MIN
  COMPROBAR(ajustes_normalizados(a) == a);
  // Los mismos que tenía la inactividad antes de poder elegirlos.
  const TiemposPantalla t = ajustes_tiempos(a);
  COMPROBAR(t.atenuar_ms == 30000);
  COMPROBAR(t.apagar_ms == 120000);
}

static void prueba_sumar_brillo() {
  AjustesPantalla a;
  COMPROBAR(ajustes_sumar(a, BRILLO, 0) == SIN);
  COMPROBAR(a.brillo == 4);
  COMPROBAR(ajustes_sumar(a, BRILLO, 1) == CAMBIO);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MAX);
  COMPROBAR(ajustes_sumar(a, BRILLO, 1) == TOPE);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MAX);
  COMPROBAR(ajustes_sumar(a, BRILLO, -4) == CAMBIO);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MIN);
  COMPROBAR(ajustes_sumar(a, BRILLO, -1) == TOPE);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MIN);
  COMPROBAR(ajustes_sumar(a, BRILLO, 10) == TOPE);   // se mueve hasta el máximo
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MAX);
  // Los demás campos no se tocan.
  COMPROBAR(a.atenuar == AJUSTES_ATENUAR_DEFECTO);
  COMPROBAR(a.apagar == AJUSTES_APAGAR_DEFECTO);
}

static void prueba_sumar_tiempos() {
  AjustesPantalla a;
  // ATENUAR: 15 S, 30 S, 1 MIN, NUNCA.
  COMPROBAR(ajustes_sumar(a, ATENUAR, -1) == CAMBIO);
  COMPROBAR(a.atenuar == 0);
  COMPROBAR(ajustes_sumar(a, ATENUAR, -1) == TOPE);
  COMPROBAR(a.atenuar == 0);
  COMPROBAR(ajustes_sumar(a, ATENUAR, 3) == CAMBIO);   // NUNCA es la última
  COMPROBAR(a.atenuar == AJUSTES_ATENUAR_OPCIONES - 1);
  COMPROBAR(ajustes_atenuar_ms(a.atenuar) == 0);
  COMPROBAR(ajustes_sumar(a, ATENUAR, 1) == TOPE);
  COMPROBAR(a.atenuar == AJUSTES_ATENUAR_OPCIONES - 1);

  // APAGAR: 1, 2, 5, 10 MIN, NUNCA.
  COMPROBAR(ajustes_sumar(a, APAGAR, 0) == SIN);
  COMPROBAR(a.apagar == 1);
  COMPROBAR(ajustes_sumar(a, APAGAR, 3) == CAMBIO);
  COMPROBAR(a.apagar == AJUSTES_APAGAR_OPCIONES - 1);
  COMPROBAR(ajustes_apagar_ms(a.apagar) == 0);
  COMPROBAR(ajustes_sumar(a, APAGAR, 1) == TOPE);
  COMPROBAR(ajustes_sumar(a, APAGAR, -10) == TOPE);
  COMPROBAR(a.apagar == 0);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_DEFECTO);
}

// Sumar en BRILLO, ATENUAR o APAGAR no toca el % de la batería, ni normalizar.
static void prueba_sumar_no_toca_porcentaje() {
  for (bool bp : {false, true}) {
    AjustesPantalla a;
    a.bateria_porcentaje = bp;
    ajustes_sumar(a, BRILLO, -1);
    ajustes_sumar(a, ATENUAR, 2);
    ajustes_sumar(a, APAGAR, 10);
    COMPROBAR(a.bateria_porcentaje == bp);
    COMPROBAR(ajustes_normalizados(a).bateria_porcentaje == bp);
  }
}

// BATERÍA: + = SÍ y - = NO, como VENENO en config_sumar; Tope si ya lo estaba.
static void prueba_sumar_bateria() {
  AjustesPantalla a;   // SÍ por defecto
  COMPROBAR(ajustes_sumar(a, BATERIA, 0) == SIN);
  COMPROBAR(a.bateria_porcentaje == true);
  COMPROBAR(ajustes_sumar(a, BATERIA, 1) == TOPE);
  COMPROBAR(a.bateria_porcentaje == true);
  COMPROBAR(ajustes_sumar(a, BATERIA, -1) == CAMBIO);
  COMPROBAR(a.bateria_porcentaje == false);
  COMPROBAR(ajustes_sumar(a, BATERIA, -1) == TOPE);
  COMPROBAR(a.bateria_porcentaje == false);
  COMPROBAR(ajustes_sumar(a, BATERIA, 3) == CAMBIO);
  COMPROBAR(a.bateria_porcentaje == true);
  COMPROBAR(ajustes_sumar(a, BATERIA, INT_MIN) == CAMBIO);
  COMPROBAR(a.bateria_porcentaje == false);
  COMPROBAR(ajustes_sumar(a, BATERIA, INT_MAX) == CAMBIO);
  COMPROBAR(a.bateria_porcentaje == true);
  // Los demás campos no se tocan.
  COMPROBAR(a.brillo == AJUSTES_BRILLO_DEFECTO);
  COMPROBAR(a.atenuar == AJUSTES_ATENUAR_DEFECTO);
  COMPROBAR(a.apagar == AJUSTES_APAGAR_DEFECTO);
}

// BLUETOOTH (paso 77): + = SÍ y - = NO, Tope si ya lo estaba; no toca nada más.
static void prueba_sumar_bluetooth() {
  AjustesPantalla a;   // NO por defecto
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, 0) == SIN);
  COMPROBAR(!a.bluetooth);
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, -1) == TOPE);
  COMPROBAR(!a.bluetooth);
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, 1) == CAMBIO);
  COMPROBAR(a.bluetooth);
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, 1) == TOPE);
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, INT_MIN) == CAMBIO);
  COMPROBAR(!a.bluetooth);
  COMPROBAR(ajustes_sumar(a, BLUETOOTH, INT_MAX) == CAMBIO);
  COMPROBAR(a.bluetooth);
  // Los demás campos no se tocan.
  COMPROBAR(a.brillo == AJUSTES_BRILLO_DEFECTO && a.bateria_porcentaje && a.idioma == Idioma::Es);
  // Y los demás ajustes no tocan BLUETOOTH.
  for (AjustePantalla cual : {BRILLO, ATENUAR, APAGAR, VIBRACION, BATERIA, IDIOMA}) {
    ajustes_sumar(a, cual, 1);
    ajustes_sumar(a, cual, -1);
    COMPROBAR(a.bluetooth);
  }
  // IMPRESORA (Scrolls, fases 4 y 5) va tras BLUETOOTH y VERSIÓN sigue siendo la última fila.
  COMPROBAR(static_cast<int>(AjustePantalla::Impresora) == static_cast<int>(BLUETOOTH) + 1);
  COMPROBAR(static_cast<int>(AjustePantalla::Version) == static_cast<int>(BLUETOOTH) + 2);
}

// VIBRACIÓN (paso 82.1): como BATERÍA, + = SÍ y - = NO, Tope si ya lo estaba; no toca nada más, y
// lo demás no la toca. Va entre APAGAR y BATERÍA.
static void prueba_sumar_vibracion() {
  COMPROBAR(static_cast<int>(VIBRACION) == static_cast<int>(APAGAR) + 1);
  COMPROBAR(static_cast<int>(BATERIA) == static_cast<int>(VIBRACION) + 1);
  AjustesPantalla a;   // SÍ por defecto
  COMPROBAR(ajustes_sumar(a, VIBRACION, 0) == SIN && a.vibracion);
  COMPROBAR(ajustes_sumar(a, VIBRACION, 1) == TOPE && a.vibracion);
  COMPROBAR(ajustes_sumar(a, VIBRACION, -1) == CAMBIO && !a.vibracion);
  COMPROBAR(ajustes_sumar(a, VIBRACION, -1) == TOPE && !a.vibracion);
  COMPROBAR(ajustes_sumar(a, VIBRACION, INT_MAX) == CAMBIO && a.vibracion);
  COMPROBAR(ajustes_sumar(a, VIBRACION, INT_MIN) == CAMBIO && !a.vibracion);
  // Los demás campos no se tocan.
  AjustesPantalla esperado;
  esperado.vibracion = false;
  COMPROBAR(a == esperado);
  // Y los demás ajustes no tocan VIBRACIÓN.
  for (AjustePantalla cual : {BRILLO, ATENUAR, APAGAR, BATERIA, IDIOMA, BLUETOOTH}) {
    ajustes_sumar(a, cual, 1);
    ajustes_sumar(a, cual, -1);
    COMPROBAR(!a.vibracion);
  }
}

// IMPRESORA (Scrolls, fases 4 y 5) no es un ajuste: girar no cambia nada ni lo normaliza a la vista.
static void prueba_sumar_impresora() {
  AjustesPantalla a;
  a.brillo = 3;
  a.bluetooth = true;
  const AjustesPantalla antes = a;
  for (int pasos : {-INT_MAX, -1, 0, 1, INT_MAX}) {
    COMPROBAR(ajustes_sumar(a, AjustePantalla::Impresora, pasos) == ResultadoAjuste::SinCambio);
    COMPROBAR(a == antes);
  }
}

// IDIOMA (paso 34): por el orden de Idioma, con tope en los extremos (no da la vuelta);
// normaliza antes (uno desconocido, al de serie). No toca lo demás.
static void prueba_sumar_idioma() {
  AjustesPantalla a;   // español
  COMPROBAR(ajustes_sumar(a, IDIOMA, 0) == SIN && a.idioma == Idioma::Es);
  COMPROBAR(ajustes_sumar(a, IDIOMA, -1) == TOPE && a.idioma == Idioma::Es);
  COMPROBAR(ajustes_sumar(a, IDIOMA, 1) == CAMBIO && a.idioma == Idioma::En);
  COMPROBAR(ajustes_sumar(a, IDIOMA, 1) == TOPE && a.idioma == Idioma::En);
  COMPROBAR(ajustes_sumar(a, IDIOMA, -1) == CAMBIO && a.idioma == Idioma::Es);
  COMPROBAR(ajustes_sumar(a, IDIOMA, INT_MAX) == TOPE && a.idioma == Idioma::En);
  COMPROBAR(ajustes_sumar(a, IDIOMA, INT_MIN) == TOPE && a.idioma == Idioma::Es);
  a.idioma = static_cast<Idioma>(200);
  COMPROBAR(ajustes_sumar(a, IDIOMA, 1) == CAMBIO && a.idioma == Idioma::En);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_DEFECTO && a.atenuar == AJUSTES_ATENUAR_DEFECTO &&
            a.apagar == AJUSTES_APAGAR_DEFECTO && a.bateria_porcentaje);
}

// VERSIÓN (paso 60.1): no es un ajuste. Girar da SinCambio (no vibra,
// como COLORES) con cualquier paso, y no toca nada.
static void prueba_sumar_version() {
  AjustesPantalla a;
  a.brillo = 2;
  a.bateria_porcentaje = false;
  a.idioma = Idioma::En;
  const AjustesPantalla antes = a;
  for (int pasos : {0, 1, -1, 5, INT_MAX, INT_MIN}) {
    COMPROBAR(ajustes_sumar(a, VERSION, pasos) == SIN);
    COMPROBAR(a == antes);
  }
}

static void prueba_pasos_enormes() {
  // En long long: valor + INT_MAX no desborda, se queda en el límite.
  AjustesPantalla a;
  COMPROBAR(ajustes_sumar(a, BRILLO, INT_MAX) == TOPE);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MAX);
  COMPROBAR(ajustes_sumar(a, BRILLO, INT_MIN) == TOPE);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MIN);
  COMPROBAR(ajustes_sumar(a, ATENUAR, INT_MAX) == TOPE);
  COMPROBAR(a.atenuar == AJUSTES_ATENUAR_OPCIONES - 1);
  COMPROBAR(ajustes_sumar(a, ATENUAR, INT_MIN) == TOPE);
  COMPROBAR(a.atenuar == 0);
  COMPROBAR(ajustes_sumar(a, APAGAR, INT_MAX) == TOPE);
  COMPROBAR(a.apagar == AJUSTES_APAGAR_OPCIONES - 1);
  COMPROBAR(ajustes_sumar(a, APAGAR, INT_MIN) == TOPE);
  COMPROBAR(a.apagar == 0);
}

static void prueba_normalizar() {
  AjustesPantalla a;
  a.brillo = 0;
  a.atenuar = -1;
  a.apagar = 99;
  const AjustesPantalla n = ajustes_normalizados(a);
  COMPROBAR(n.brillo == AJUSTES_BRILLO_MIN);
  COMPROBAR(n.atenuar == 0);
  COMPROBAR(n.apagar == AJUSTES_APAGAR_OPCIONES - 1);

  a.brillo = 9;
  a.atenuar = 4;
  a.apagar = INT_MIN;
  const AjustesPantalla m = ajustes_normalizados(a);
  COMPROBAR(m.brillo == AJUSTES_BRILLO_MAX);
  COMPROBAR(m.atenuar == AJUSTES_ATENUAR_OPCIONES - 1);
  COMPROBAR(m.apagar == 0);

  // Lo que ya está en rango no cambia.
  a.brillo = 2;
  a.atenuar = 2;
  a.apagar = 3;
  COMPROBAR(ajustes_normalizados(a) == a);

  // El idioma: los que hay no cambian; uno que no hay pasa al de serie (no se acota),
  // sin tocar el resto.
  a.idioma = Idioma::En;
  COMPROBAR(ajustes_normalizados(a) == a);
  a.idioma = Idioma::Es;
  COMPROBAR(ajustes_normalizados(a) == a);
  for (int i : {IDIOMAS, 7, 255}) {
    a.idioma = static_cast<Idioma>(i);
    const AjustesPantalla ni = ajustes_normalizados(a);
    COMPROBAR(ni.idioma == IDIOMA_DEFECTO);
    COMPROBAR(ni.brillo == 2 && ni.atenuar == 2 && ni.apagar == 3);
  }
  a.idioma = Idioma::En;
  // Sumar en cualquier ajuste no toca el idioma.
  for (AjustePantalla cual : {BRILLO, ATENUAR, APAGAR, VIBRACION, BATERIA, BLUETOOTH}) {
    AjustesPantalla b = a;
    ajustes_sumar(b, cual, 1);
    ajustes_sumar(b, cual, -1);
    COMPROBAR(b.idioma == Idioma::En);
  }

  // sumar normaliza antes: un valor fuera de rango vuelve dentro aunque pasos sea 0.
  a.brillo = 50;
  COMPROBAR(ajustes_sumar(a, ATENUAR, 0) == SIN);
  COMPROBAR(a.brillo == AJUSTES_BRILLO_MAX);
  a.brillo = -3;
  COMPROBAR(ajustes_sumar(a, BRILLO, 1) == CAMBIO);
  COMPROBAR(a.brillo == 2);
}

static void prueba_brillo() {
  COMPROBAR(ajustes_brillo_pwm(1) == 26);
  COMPROBAR(ajustes_brillo_pwm(2) == 64);
  COMPROBAR(ajustes_brillo_pwm(3) == 115);
  COMPROBAR(ajustes_brillo_pwm(4) == 179);
  COMPROBAR(ajustes_brillo_pwm(5) == 255);
  COMPROBAR(ajustes_brillo_pwm(0) == 26);     // se acota
  COMPROBAR(ajustes_brillo_pwm(INT_MIN) == 26);
  COMPROBAR(ajustes_brillo_pwm(6) == 255);
  COMPROBAR(ajustes_brillo_pwm(INT_MAX) == 255);
  // Cada nivel da más luz que el anterior.
  for (int n = AJUSTES_BRILLO_MIN; n < AJUSTES_BRILLO_MAX; n++) {
    COMPROBAR(ajustes_brillo_pwm(n) < ajustes_brillo_pwm(n + 1));
  }

  // Atenuada: siempre la del nivel 1, y nunca más que la normal.
  AjustesPantalla a;
  for (int n = AJUSTES_BRILLO_MIN; n <= AJUSTES_BRILLO_MAX; n++) {
    a.brillo = n;
    COMPROBAR(ajustes_brillo_atenuado(a) == 26);
    COMPROBAR(ajustes_brillo_atenuado(a) <= ajustes_brillo_pwm(a.brillo));
  }
  a.brillo = -7;   // fuera de rango: se normaliza
  COMPROBAR(ajustes_brillo_atenuado(a) == 26);
}

static void prueba_tiempos() {
  COMPROBAR(ajustes_atenuar_ms(0) == 15000);    // 15 S
  COMPROBAR(ajustes_atenuar_ms(1) == 30000);    // 30 S
  COMPROBAR(ajustes_atenuar_ms(2) == 60000);    // 1 MIN
  COMPROBAR(ajustes_atenuar_ms(3) == 0);        // NUNCA
  COMPROBAR(ajustes_atenuar_ms(-1) == 15000);   // se acota
  COMPROBAR(ajustes_atenuar_ms(4) == 0);

  COMPROBAR(ajustes_apagar_ms(0) == 60000);     // 1 MIN
  COMPROBAR(ajustes_apagar_ms(1) == 120000);    // 2 MIN
  COMPROBAR(ajustes_apagar_ms(2) == 300000);    // 5 MIN
  COMPROBAR(ajustes_apagar_ms(3) == 600000);    // 10 MIN
  COMPROBAR(ajustes_apagar_ms(4) == 0);         // NUNCA
  COMPROBAR(ajustes_apagar_ms(-1) == 60000);
  COMPROBAR(ajustes_apagar_ms(5) == 0);

  AjustesPantalla a;
  a.atenuar = 3;
  a.apagar = 3;
  TiemposPantalla t = ajustes_tiempos(a);
  COMPROBAR(t.atenuar_ms == 0);
  COMPROBAR(t.apagar_ms == 600000);
  a.atenuar = 0;
  a.apagar = 4;
  t = ajustes_tiempos(a);
  COMPROBAR(t.atenuar_ms == 15000);
  COMPROBAR(t.apagar_ms == 0);
}

int main() {
  prueba_defecto();
  prueba_sumar_brillo();
  prueba_sumar_tiempos();
  prueba_sumar_no_toca_porcentaje();
  prueba_sumar_bateria();
  prueba_sumar_idioma();
  prueba_sumar_bluetooth();
  prueba_sumar_vibracion();
  prueba_sumar_version();
  prueba_sumar_impresora();
  prueba_pasos_enormes();
  prueba_normalizar();
  prueba_brillo();
  prueba_tiempos();

  return comprobar_resumen("prueba_ajustes_pantalla");
}
