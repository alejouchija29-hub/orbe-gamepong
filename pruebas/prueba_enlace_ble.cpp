// prueba_enlace_ble.cpp — La política del Bluetooth (app/enlace_ble, paso 77): el antirrebote del
// ajuste, la pregunta (una vez, el plazo, sin preguntar si no se puede), aceptar y los 10 min de
// inactividad (con el directo no corta), la reconexión rápida, la espera tras un NO, la vuelta de
// millis() y lo que queda del plazo (el anillo de la pregunta).

#include <stdint.h>

#include "comprobar.h"
#include "app/enlace_ble.h"

static_assert(ENLACE_BLE_PRUEBA_RAPIDA == 0, "los plazos de la prueba rápida no se commitean");

static void prueba_ajuste() {
  AjusteBle a;
  a.iniciar(false);
  COMPROBAR(!a.toca(0) && !a.quiere() && !a.puesto());
  // SÍ: no toca hasta que pasa el antirrebote sin cambios.
  a.querer(true, 1000);
  COMPROBAR(!a.toca(1000) && !a.toca(1000 + BLE_ANTIRREBOTE_MS - 1));
  COMPROBAR(a.toca(1000 + BLE_ANTIRREBOTE_MS));
  a.aplicado();
  COMPROBAR(a.puesto() && !a.toca(99999));
  // SÍ → NO → SÍ rápido: vuelve a lo puesto y no hace nada.
  a.querer(false, 5000);
  a.querer(true, 5400);
  COMPROBAR(!a.toca(5400 + 10 * BLE_ANTIRREBOTE_MS));
  // Cada cambio reinicia la espera: NO, luego otro giro a SÍ y otra vez NO.
  a.querer(false, 6000);
  a.querer(true, 6500);
  a.querer(false, 6800);
  COMPROBAR(!a.toca(6800 + BLE_ANTIRREBOTE_MS - 1) && a.toca(6800 + BLE_ANTIRREBOTE_MS));
  // Con la vuelta de millis().
  AjusteBle b;
  b.iniciar(false);
  const uint32_t casi = 0xFFFFFFFFu - 100;
  b.querer(true, casi);
  COMPROBAR(!b.toca(casi + 500) && b.toca(casi + BLE_ANTIRREBOTE_MS));   // pasa de 2^32
  // Al arrancar con SÍ: ya está puesto.
  AjusteBle c;
  c.iniciar(true);
  COMPROBAR(c.puesto() && c.quiere() && !c.toca(0));
}

static void prueba_anunciar() {
  COMPROBAR(ble_anunciar_ahora(true, false, false));
  COMPROBAR(!ble_anunciar_ahora(false, false, false));   // el ajuste en NO
  COMPROBAR(!ble_anunciar_ahora(true, true, false));     // con alguien enlazado
  COMPROBAR(!ble_anunciar_ahora(true, false, true));     // en el ciclo de sueño
}

static void prueba_pregunta() {
  EnlaceBle e;
  COMPROBAR(e.fase() == FaseBle::Apagado && !e.atiende() && !e.retiene());
  // Apagado, un enlace no hace nada.
  e.enlazada(1, 0);
  COMPROBAR(e.fase() == FaseBle::Apagado);
  e.encendido(true);
  COMPROBAR(e.fase() == FaseBle::Libre);
  COMPROBAR(e.tic(100, true, false).accion == AccionBle::Nada);

  // Se enlaza: pregunta una sola vez y retiene.
  e.enlazada(1, 1000);
  COMPROBAR(e.fase() == FaseBle::Pregunta && e.retiene() && !e.atiende());
  COMPROBAR(e.tic(1000, true, false).accion == AccionBle::Preguntar);
  COMPROBAR(e.tic(1010, true, false).accion == AccionBle::Nada);
  COMPROBAR(e.tic(1020, true, false).accion == AccionBle::Nada);
  // El mismo enlace otra vez (el .ino no lo hace, pero no debe reiniciar la pregunta).
  e.enlazada(1, 5000);
  COMPROBAR(e.tic(5000, true, false).accion == AccionBle::Nada);

  // Plazo: a los BLE_PREGUNTA_MS del enlace, no de la pregunta.
  TicBle t = e.tic(1000 + BLE_PREGUNTA_MS - 1, true, false);
  COMPROBAR(t.accion == AccionBle::Nada);
  t = e.tic(1000 + BLE_PREGUNTA_MS, true, false);
  COMPROBAR(t.accion == AccionBle::Cortar && t.motivo == MotivoCorte::Plazo);
  COMPROBAR(e.fase() == FaseBle::Libre && !e.retiene());
  // Corta una vez; el desenlace de después no hace nada raro.
  COMPROBAR(e.tic(1000 + BLE_PREGUNTA_MS + 10, true, false).accion == AccionBle::Nada);
  e.desenlazada();
  COMPROBAR(e.fase() == FaseBle::Libre);
}

static void prueba_sin_preguntar() {
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(7, 2000);
  // No se puede preguntar (SIN JUEGOS, reinicio pendiente, CAMBIANDO): se corta al momento.
  const TicBle t = e.tic(2000, false, false);
  COMPROBAR(t.accion == AccionBle::Cortar && t.motivo == MotivoCorte::NoAhora);
  COMPROBAR(e.fase() == FaseBle::Libre);
  COMPROBAR(!e.puede_anunciar(2000 + BLE_ESPERA_TRAS_NO_MS - 1));
  COMPROBAR(e.puede_anunciar(2000 + BLE_ESPERA_TRAS_NO_MS));
}

static void prueba_aceptar_e_inactividad() {
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(1, 0);
  COMPROBAR(e.tic(0, true, false).accion == AccionBle::Preguntar);
  e.aceptar(4000);
  COMPROBAR(e.fase() == FaseBle::Aceptada && e.atiende() && !e.retiene());
  // Sin plazo de contestar ya.
  COMPROBAR(e.tic(4000 + BLE_PREGUNTA_MS * 2, true, false).accion == AccionBle::Nada);
  // Las líneas reinician la cuenta; la inactividad cuenta desde la última.
  e.linea(10000);
  COMPROBAR(e.tic(10000 + BLE_INACTIVA_MS - 1, true, false).accion == AccionBle::Nada);
  const TicBle t = e.tic(10000 + BLE_INACTIVA_MS, true, false);
  COMPROBAR(t.accion == AccionBle::Cortar && t.motivo == MotivoCorte::Inactiva);
  COMPROBAR(e.fase() == FaseBle::Libre && !e.atiende());
  // Cortar por inactividad no hace esperar para anunciarse.
  COMPROBAR(e.puede_anunciar(10000 + BLE_INACTIVA_MS));
  // Una línea fuera de Aceptada no cuenta.
  e.linea(1);
  COMPROBAR(e.tic(2, true, false).accion == AccionBle::Nada);
}

static void prueba_directo() {
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(1, 0);
  e.tic(0, true, false);
  e.aceptar(0);
  // Con el directo en marcha para el BLE no corta, por mucho que pase.
  for (uint32_t t = 0; t <= 5 * BLE_INACTIVA_MS; t += 1000) {
    COMPROBAR(e.tic(t, true, true).accion == AccionBle::Nada);
  }
  const uint32_t parado = 5 * BLE_INACTIVA_MS;
  // La cuenta empieza al pararlo.
  COMPROBAR(e.tic(parado + BLE_INACTIVA_MS - 1, true, false).accion == AccionBle::Nada);
  COMPROBAR(e.tic(parado + BLE_INACTIVA_MS, true, false).accion == AccionBle::Cortar);
}

static void prueba_rechazar_y_espera() {
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(1, 0);
  e.tic(0, true, false);
  e.rechazar(3000);
  COMPROBAR(e.fase() == FaseBle::Libre);
  // Tras un NO, 10 s sin anunciarse.
  COMPROBAR(!e.puede_anunciar(3000) && !e.puede_anunciar(3000 + BLE_ESPERA_TRAS_NO_MS - 1));
  COMPROBAR(e.puede_anunciar(3000 + BLE_ESPERA_TRAS_NO_MS));
  e.tic(3000 + BLE_ESPERA_TRAS_NO_MS, true, false);   // la espera se da por acabada
  COMPROBAR(e.puede_anunciar(3000 + BLE_ESPERA_TRAS_NO_MS + 1));
  // Rechazar fuera de la pregunta no hace nada.
  e.rechazar(50000);
  COMPROBAR(e.puede_anunciar(50000));
  // Un plazo vencido también hace esperar.
  e.enlazada(2, 60000);
  e.tic(60000, true, false);
  e.tic(60000 + BLE_PREGUNTA_MS, true, false);
  COMPROBAR(!e.puede_anunciar(60000 + BLE_PREGUNTA_MS + 1));
  COMPROBAR(e.puede_anunciar(60000 + BLE_PREGUNTA_MS + BLE_ESPERA_TRAS_NO_MS));
}

static void prueba_reconexion() {
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(1, 0);
  e.tic(0, true, false);
  e.aceptar(100);
  COMPROBAR(e.atiende());
  // Otro enlace entre dos vueltas (otro id): vuelve a preguntar, con plazo propio.
  e.enlazada(2, 9000);
  COMPROBAR(e.fase() == FaseBle::Pregunta && e.retiene());
  COMPROBAR(e.tic(9000, true, false).accion == AccionBle::Preguntar);
  COMPROBAR(e.tic(9000 + BLE_PREGUNTA_MS - 1, true, false).accion == AccionBle::Nada);
  COMPROBAR(e.tic(9000 + BLE_PREGUNTA_MS, true, false).accion == AccionBle::Cortar);
  // Apagar desde cualquier fase.
  e.enlazada(3, 100000);
  e.encendido(false);
  COMPROBAR(e.fase() == FaseBle::Apagado && !e.retiene() && !e.atiende());
  COMPROBAR(e.tic(100000 + BLE_PREGUNTA_MS * 3, true, false).accion == AccionBle::Nada);
}

static void prueba_vuelta_de_millis() {
  const uint32_t casi = 0xFFFFFFFFu - 5000;
  // El plazo de contestar, pasando de 2^32.
  EnlaceBle e;
  e.encendido(true);
  e.enlazada(1, casi);
  COMPROBAR(e.tic(casi, true, false).accion == AccionBle::Preguntar);
  COMPROBAR(e.tic(casi + 10000, true, false).accion == AccionBle::Nada);
  COMPROBAR(e.tic(casi + BLE_PREGUNTA_MS, true, false).accion == AccionBle::Cortar);
  // La inactividad.
  EnlaceBle f;
  f.encendido(true);
  f.enlazada(1, 0);
  f.tic(0, true, false);
  f.aceptar(casi);
  COMPROBAR(f.tic(casi + BLE_INACTIVA_MS - 1, true, false).accion == AccionBle::Nada);
  COMPROBAR(f.tic(casi + BLE_INACTIVA_MS, true, false).accion == AccionBle::Cortar);
  // La espera tras un NO.
  EnlaceBle g;
  g.encendido(true);
  g.enlazada(1, casi);
  g.tic(casi, true, false);
  g.rechazar(casi);
  COMPROBAR(!g.puede_anunciar(casi + 100) && g.puede_anunciar(casi + BLE_ESPERA_TRAS_NO_MS));
}

// Lo que queda del plazo (fraccion_restante, el anillo que se vacía en la pregunta): 1 al
// enlazarse, la mitad a medio plazo, 0 al vencer (el mismo instante en que tic() corta) y después;
// 0 fuera de Pregunta (antes de enlazarse, aceptada, rechazada), y vale pasando de 2^32.
static bool s_cerca(float a, float b) { return a - b < 0.001f && b - a < 0.001f; }

static void prueba_fraccion_restante() {
  EnlaceBle e;
  COMPROBAR(s_cerca(e.fraccion_restante(0), 0.0f));   // apagado
  e.encendido(true);
  COMPROBAR(s_cerca(e.fraccion_restante(0), 0.0f));   // libre
  e.enlazada(1, 1000);
  COMPROBAR(s_cerca(e.fraccion_restante(1000), 1.0f));
  e.tic(1000, true, false);   // pregunta
  COMPROBAR(s_cerca(e.fraccion_restante(1000 + BLE_PREGUNTA_MS / 2), 0.5f));
  COMPROBAR(s_cerca(e.fraccion_restante(1000 + BLE_PREGUNTA_MS / 4), 0.75f));
  COMPROBAR(e.fraccion_restante(1000 + BLE_PREGUNTA_MS - 1) > 0.0f);
  COMPROBAR(s_cerca(e.fraccion_restante(1000 + BLE_PREGUNTA_MS), 0.0f));
  COMPROBAR(s_cerca(e.fraccion_restante(1000 + 2 * BLE_PREGUNTA_MS), 0.0f));
  // Nunca crece con el tiempo.
  float antes = 1.0f;
  for (uint32_t t = 1000; t <= 1000 + BLE_PREGUNTA_MS; t += 250) {
    const float f = e.fraccion_restante(t);
    COMPROBAR(f <= antes && f >= 0.0f && f <= 1.0f);
    antes = f;
  }
  // Aceptada: ya no hay plazo.
  e.aceptar(2000);
  COMPROBAR(s_cerca(e.fraccion_restante(2000), 0.0f));
  // Rechazada, igual.
  EnlaceBle r;
  r.encendido(true);
  r.enlazada(1, 0);
  r.tic(0, true, false);
  r.rechazar(100);
  COMPROBAR(s_cerca(r.fraccion_restante(100), 0.0f));
  // Pasando de 2^32.
  const uint32_t casi = 0xFFFFFFFFu - 5000;
  EnlaceBle v;
  v.encendido(true);
  v.enlazada(1, casi);
  v.tic(casi, true, false);
  COMPROBAR(s_cerca(v.fraccion_restante(casi + BLE_PREGUNTA_MS / 2), 0.5f));
  COMPROBAR(s_cerca(v.fraccion_restante(casi + BLE_PREGUNTA_MS), 0.0f));
}

int main() {
  prueba_ajuste();
  prueba_anunciar();
  prueba_pregunta();
  prueba_sin_preguntar();
  prueba_aceptar_e_inactividad();
  prueba_directo();
  prueba_rechazar_y_espera();
  prueba_reconexion();
  prueba_vuelta_de_millis();
  prueba_fraccion_restante();
  return comprobar_resumen("prueba_enlace_ble");
}
