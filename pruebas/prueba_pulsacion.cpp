// prueba_pulsacion.cpp — Pruebas de ui/pulsacion (paso 53.8) en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <initializer_list>

#include "ui/pulsacion.h"

#include "comprobar.h"

static constexpr uint32_t LARGA = 1000;   // LVGL_PUERTO_PULSACION_LARGA_MS de la placa

// Un toque corto: sin anillo, y al soltar cuenta. Los toques seguidos (MESA, LISTA, FOCO,
// el dado), igual cada uno: cada apoyar() empieza de cero.
static void prueba_toque() {
  COMPROBAR(PULSACION_UMBRAL_MS == 350);
  Pulsacion p(LARGA);
  COMPROBAR(!p.apoyada() && p.toque_vale() && p.larga_vale());   // sin nada apuntado
  for (uint32_t t0 : {1000u, 1150u, 1300u, 1420u}) {
    p.apoyar(t0, 50, -40);
    COMPROBAR(p.apoyada() && p.anillo(t0) == -1 && p.anillo(t0 + 120) == -1);
    p.soltar(t0 + 120);
    COMPROBAR(!p.apoyada() && p.toque_vale());
    COMPROBAR(p.anillo(t0 + 400) == -1);   // ya suelto: nada
  }
  // Justo antes del umbral, todavía es un toque; en el umbral, ya no.
  p.apoyar(5000, 0, 0);
  p.soltar(5000 + PULSACION_UMBRAL_MS - 1);
  COMPROBAR(p.toque_vale());
  p.apoyar(6000, 0, 0);
  p.soltar(6000 + PULSACION_UMBRAL_MS);
  COMPROBAR(!p.toque_vale());
  // Un temblor de unos px no lo cambia.
  p.apoyar(7000, 10, 10);
  p.mover(10 + PULSACION_ARRASTRE_PX, 10 - PULSACION_ARRASTRE_PX);
  COMPROBAR(!p.arrastrada());
  p.soltar(7100);
  COMPROBAR(p.toque_vale());
}

// Mantener: el anillo sale en el umbral, se llena en línea recta hasta la larga y se va al
// llegar a ella (la larga cambia de pantalla); la larga cuenta. Soltar con el anillo a
// medias no es nada: ni toque.
static void prueba_mantener() {
  Pulsacion p(LARGA);
  p.apoyar(2000, 0, 0);
  COMPROBAR(p.anillo(2000 + PULSACION_UMBRAL_MS - 1) == -1);
  COMPROBAR(p.anillo(2000 + PULSACION_UMBRAL_MS) == 0);
  const uint32_t medio = PULSACION_UMBRAL_MS + (LARGA - PULSACION_UMBRAL_MS) / 2;
  COMPROBAR(p.anillo(2000 + medio) == PULSACION_ANILLO_LLENO / 2);
  COMPROBAR(p.anillo(2000 + LARGA - 1) > 990 && p.anillo(2000 + LARGA - 1) < PULSACION_ANILLO_LLENO);
  COMPROBAR(p.anillo(2000 + LARGA) == -1);
  // Nunca baja mientras se mantiene.
  int antes = -1;
  bool sube = true;
  for (uint32_t t = PULSACION_UMBRAL_MS; t < LARGA; t++) {
    const int a = p.anillo(2000 + t);
    sube = sube && a >= antes && a >= 0 && a <= PULSACION_ANILLO_LLENO;
    antes = a;
  }
  COMPROBAR(sube);
  COMPROBAR(p.larga_vale());
  p.soltar(2000 + LARGA + 200);
  COMPROBAR(!p.toque_vale());

  // Soltar a medias: ni toque (decisión 3) ni anillo. La duración queda apuntada (el
  // Serial la cuenta para ajustar el umbral).
  p.apoyar(9000, 0, 0);
  COMPROBAR(p.anillo(9000 + 600) > 0);
  COMPROBAR(p.duracion() == 0);   // aún apoyada
  p.soltar(9000 + 600);
  COMPROBAR(!p.toque_vale() && p.duracion() == 600);
  COMPROBAR(p.anillo(9000 + 700) == -1);
}

// Arrastrar (decisión 4): más de PULSACION_ARRASTRE_PX en x o en y, o un gesto, y no hay
// anillo ni pulsación larga, aunque pase el tiempo. El toque de un arrastre lo decide el
// receptor (como antes: el movimiento entre dos lecturas, de LVGL), no esto.
static void prueba_arrastre() {
  Pulsacion p(LARGA);
  p.apoyar(0, 100, 100);
  p.mover(100 + PULSACION_ARRASTRE_PX + 1, 100);
  COMPROBAR(p.arrastrada() && p.anillo(500) == -1 && !p.larga_vale());
  // Volver al sitio no lo deshace.
  p.mover(100, 100);
  COMPROBAR(p.arrastrada() && p.anillo(800) == -1);
  p.soltar(1100);
  // En y y hacia atrás, igual.
  p.apoyar(2000, 100, 100);
  COMPROBAR(!p.arrastrada() && p.larga_vale());
  p.mover(100, 100 - PULSACION_ARRASTRE_PX - 1);
  COMPROBAR(p.arrastrada() && !p.larga_vale());
  p.soltar(3100);
  // Un gesto.
  p.apoyar(4000, 0, 0);
  p.arrastrar();
  COMPROBAR(p.arrastrada() && p.anillo(4600) == -1 && !p.larga_vale());
  p.soltar(4700);
  // Sin dedo, mover() y arrastrar() no hacen nada; el siguiente apoyar() empieza limpio.
  p.mover(500, 500);
  p.arrastrar();
  p.apoyar(5000, 0, 0);
  COMPROBAR(!p.arrastrada() && p.larga_vale() && p.anillo(5000 + PULSACION_UMBRAL_MS) == 0);
}

// Los bordes: millis() que da la vuelta, una larga que no pasa del umbral y soltar dos veces.
static void prueba_bordes() {
  Pulsacion p(LARGA);
  const uint32_t casi = 0xFFFFFFFFu - 100;
  p.apoyar(casi, 0, 0);
  COMPROBAR(p.anillo(casi + 50) == -1);
  COMPROBAR(p.anillo(casi + PULSACION_UMBRAL_MS) == 0);   // ya ha dado la vuelta
  p.soltar(casi + 120);
  COMPROBAR(p.toque_vale());
  p.soltar(casi + 5000);   // otra vez: no cambia nada
  COMPROBAR(p.toque_vale());

  Pulsacion corta(100);   // menos que el umbral: el anillo no llega a verse
  corta.apoyar(0, 0, 0);
  for (uint32_t t = 0; t < 2000; t += 10) COMPROBAR(corta.anillo(t) == -1);
}

// Paso 58: mover() avisa solo la vez que pasa a arrastrada (ahí empieza el arrastre).
static void prueba_aviso_arrastre() {
  Pulsacion p(1000);
  COMPROBAR(!p.mover(500, 500));   // sin dedo
  p.apoyar(0, 100, 100);
  COMPROBAR(p.x0() == 100 && p.y0() == 100);
  COMPROBAR(!p.mover(100 + PULSACION_ARRASTRE_PX, 100));   // justo en el umbral: aún no
  COMPROBAR(p.mover(100 + PULSACION_ARRASTRE_PX + 1, 100));
  COMPROBAR(!p.mover(200, 200));   // ya lo estaba
  COMPROBAR(!p.mover(100, 100));
  COMPROBAR(p.arrastrada());
  // Otra pulsación: otra vez.
  p.soltar(300);
  p.apoyar(400, 0, 0);
  COMPROBAR(p.mover(0, -PULSACION_ARRASTRE_PX - 1));
  // Tras arrastrar() (un gesto), mover() ya no avisa.
  p.soltar(500);
  p.apoyar(600, 0, 0);
  p.arrastrar();
  COMPROBAR(!p.mover(100, 100) && p.arrastrada());
}

int main() {
  prueba_toque();
  prueba_mantener();
  prueba_arrastre();
  prueba_bordes();
  prueba_aviso_arrastre();
  return comprobar_resumen("prueba_pulsacion");
}
