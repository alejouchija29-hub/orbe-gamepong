// prueba_formato_bateria.cpp — Pruebas de ui/formato_bateria en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "ui/formato_bateria.h"

#include "comprobar.h"

// Un estado en batería con ese %, su nivel y sus avisos, como lo deja MedidorBateria.
static EstadoBateria en_bateria(uint8_t porcentaje) {
  EstadoBateria e;
  e.conocido = true;
  e.porcentaje = porcentaje;
  e.nivel = bateria_nivel(porcentaje);
  e.baja = porcentaje <= BATERIA_BAJA;
  e.critica = porcentaje <= BATERIA_CRITICA;
  return e;
}

static void prueba_sin_dato() {
  const EstadoBateria e;
  for (bool en_partida : {false, true}) {
    const IndicadorBateria ind = formato_bateria(e, en_partida);
    COMPROBAR(ind.icono == IconoBateria::Ninguno);
    COMPROBAR(ind.color == ColorBateria::Normal);
    COMPROBAR(std::strcmp(ind.porcentaje, "") == 0);
  }
}

static void prueba_usb() {
  EstadoBateria e;
  e.usb = true;
  e.conocido = true;
  const IndicadorBateria ind = formato_bateria(e, false);
  COMPROBAR(ind.icono == IconoBateria::Usb);
  COMPROBAR(ind.color == ColorBateria::Normal);
  COMPROBAR(std::strcmp(ind.porcentaje, "") == 0);
  // En la partida, tampoco el USB (paso 55).
  COMPROBAR(formato_bateria(e, true) == IndicadorBateria{});
}

static void prueba_porcentaje() {
  IndicadorBateria ind = formato_bateria(en_bateria(93), false);
  COMPROBAR(ind.icono == IconoBateria::Llena);
  COMPROBAR(ind.color == ColorBateria::Normal);
  COMPROBAR(std::strcmp(ind.porcentaje, "93%") == 0);

  // En la partida, nada (paso 55).
  ind = formato_bateria(en_bateria(93), true);
  COMPROBAR(ind == IndicadorBateria{});

  // Los extremos: "100%" cabe justo en FORMATO_BATERIA_TAM.
  ind = formato_bateria(en_bateria(100), false);
  COMPROBAR(std::strcmp(ind.porcentaje, "100%") == 0);
  COMPROBAR(std::strlen(ind.porcentaje) + 1 == FORMATO_BATERIA_TAM);
  ind = formato_bateria(en_bateria(0), false);
  COMPROBAR(std::strcmp(ind.porcentaje, "0%") == 0);
  COMPROBAR(ind.icono == IconoBateria::Vacia);
  COMPROBAR(ind.color == ColorBateria::Critica);
}

static void prueba_niveles() {
  const IconoBateria esperado[] = {IconoBateria::Vacia, IconoBateria::Nivel1,
                                   IconoBateria::Nivel2, IconoBateria::Nivel3,
                                   IconoBateria::Llena};
  EstadoBateria e;
  e.conocido = true;
  e.porcentaje = 50;
  for (uint8_t n = 0; n <= 4; n++) {
    e.nivel = n;
    COMPROBAR(formato_bateria(e, false).icono == esperado[n]);
  }
  // Un nivel fuera de rango se acota a Llena.
  e.nivel = 7;
  COMPROBAR(formato_bateria(e, false).icono == IconoBateria::Llena);
}

static void prueba_colores() {
  COMPROBAR(formato_bateria(en_bateria(16), false).color == ColorBateria::Normal);
  COMPROBAR(formato_bateria(en_bateria(15), false).color == ColorBateria::Baja);
  // Crítica también es baja: gana la crítica.
  COMPROBAR(formato_bateria(en_bateria(5), false).color == ColorBateria::Critica);

  // En la partida, nada: tampoco la crítica (paso 55; hasta el 57, solo vibra).
  COMPROBAR(formato_bateria(en_bateria(5), true) == IndicadorBateria{});
}

// Con un MedidorBateria de verdad: de las lecturas al indicador.
static void prueba_de_punta_a_punta() {
  MedidorBateria m;
  for (int k = 0; k < 2; k++) m.nueva_lectura(3530);   // confirma batería
  COMPROBAR(formato_bateria(m.estado(), false).icono == IconoBateria::Ninguno);
  for (int k = 0; k < 3; k++) m.nueva_lectura(3530);   // BATERIA_LECTURAS_MIN
  IndicadorBateria ind = formato_bateria(m.estado(), false);
  COMPROBAR(ind.icono == IconoBateria::Vacia);
  COMPROBAR(ind.color == ColorBateria::Baja);
  char esperado[FORMATO_BATERIA_TAM];
  std::snprintf(esperado, sizeof(esperado), "%u%%", (unsigned)m.estado().porcentaje);
  COMPROBAR(std::strcmp(ind.porcentaje, esperado) == 0);
  COMPROBAR(m.estado().porcentaje == 14);

  for (int k = 0; k < 2; k++) m.nueva_lectura(4500);   // confirma USB
  ind = formato_bateria(m.estado(), false);
  COMPROBAR(ind.icono == IconoBateria::Usb);
  COMPROBAR(ind.color == ColorBateria::Normal);
  COMPROBAR(std::strcmp(ind.porcentaje, "") == 0);
}

static void prueba_igualdad() {
  const IndicadorBateria a = formato_bateria(en_bateria(93), false);
  IndicadorBateria b = a;
  COMPROBAR(a == b);

  // Solo cambia el texto.
  b = formato_bateria(en_bateria(92), false);
  COMPROBAR(b.icono == a.icono && b.color == a.color);
  COMPROBAR(!(a == b));

  // Solo cambia el color.
  EstadoBateria e = en_bateria(93);
  e.baja = true;
  b = formato_bateria(e, false);
  COMPROBAR(b.icono == a.icono && std::strcmp(b.porcentaje, a.porcentaje) == 0);
  COMPROBAR(!(a == b));

  // El de por defecto es igual que el de "sin dato".
  COMPROBAR(IndicadorBateria{} == formato_bateria(EstadoBateria{}, false));
}

// Con BATERÍA: NO no se pinta nada (Ninguno, sin texto), salvo la batería crítica, que
// se ve igual que con SÍ: icono rojo y %; en la partida, nada.
static void prueba_sin_porcentaje() {
  const IndicadorBateria nada{};
  COMPROBAR(formato_bateria(en_bateria(93), false, false) == nada);
  COMPROBAR(formato_bateria(en_bateria(16), false, false) == nada);
  COMPROBAR(formato_bateria(en_bateria(15), false, false) == nada);   // baja: tampoco
  COMPROBAR(formato_bateria(en_bateria(93), true, false) == nada);
  COMPROBAR(formato_bateria(en_bateria(15), true, false) == nada);

  // Crítica: se ve igual, para que el aviso no dependa del ajuste.
  IndicadorBateria ind = formato_bateria(en_bateria(5), false, false);
  COMPROBAR(ind.icono == IconoBateria::Vacia);
  COMPROBAR(ind.color == ColorBateria::Critica);
  COMPROBAR(std::strcmp(ind.porcentaje, "5%") == 0);
  ind = formato_bateria(en_bateria(0), false, false);
  COMPROBAR(ind.icono == IconoBateria::Vacia);
  COMPROBAR(ind.color == ColorBateria::Critica);
  COMPROBAR(std::strcmp(ind.porcentaje, "0%") == 0);
  // En la partida, nada (paso 55): ni con SÍ, ni la crítica, ni el USB.
  for (bool con : {false, true}) {
    for (uint8_t p : {93, 15, 5, 0}) {
      COMPROBAR(formato_bateria(en_bateria(p), true, con) == nada);
    }
  }

  // Con USB, nada (con SÍ, el símbolo USB); sin lecturas, nada.
  EstadoBateria usb;
  usb.usb = true;
  usb.conocido = true;
  COMPROBAR(formato_bateria(usb, false, false) == nada);
  COMPROBAR(formato_bateria(usb, true, false) == nada);
  COMPROBAR(formato_bateria(usb, true, true) == nada);
  COMPROBAR(formato_bateria(usb, false, true).icono == IconoBateria::Usb);
  COMPROBAR(formato_bateria(EstadoBateria{}, false, false) == nada);

  // Por defecto, con SÍ; y la crítica es igual con SÍ y con NO.
  COMPROBAR(formato_bateria(en_bateria(93), false) ==
            formato_bateria(en_bateria(93), false, true));
  COMPROBAR(!(formato_bateria(en_bateria(93), false, true) ==
              formato_bateria(en_bateria(93), false, false)));
  COMPROBAR(formato_bateria(en_bateria(5), false, true) ==
            formato_bateria(en_bateria(5), false, false));
  COMPROBAR(formato_bateria(en_bateria(5), true, true) ==
            formato_bateria(en_bateria(5), true, false));
}

// Si vibra cada aviso (paso 36): la tabla entera, con cada aviso, con y sin USB, con
// BATERÍA SÍ y NO, y con estados de todos los %.
static void prueba_vibracion() {
  const VibracionBateria NINGUNA = VibracionBateria::Ninguna;
  // En batería: Baja solo con SÍ; Critica siempre; sin aviso, nunca.
  for (uint8_t p : {100, 50, 16, 15, 10, 6, 5, 1, 0}) {
    const EstadoBateria e = en_bateria(p);
    for (bool visible : {true, false}) {
      COMPROBAR(bateria_vibracion(AvisoBateria::Ninguno, e, visible) == NINGUNA);
      COMPROBAR(bateria_vibracion(AvisoBateria::Critica, e, visible) ==
                VibracionBateria::Critica);
    }
    COMPROBAR(bateria_vibracion(AvisoBateria::Baja, e, true) == VibracionBateria::Baja);
    COMPROBAR(bateria_vibracion(AvisoBateria::Baja, e, false) == NINGUNA);
  }
  // Con USB (cargando), nada, sea cual sea el aviso o el ajuste.
  EstadoBateria usb;
  usb.usb = true;
  usb.conocido = true;
  for (AvisoBateria a : {AvisoBateria::Ninguno, AvisoBateria::Baja, AvisoBateria::Critica}) {
    for (bool visible : {true, false}) COMPROBAR(bateria_vibracion(a, usb, visible) == NINGUNA);
  }
  // Aún sin dato (no debería llegar un aviso, pero no vibra de menos).
  const EstadoBateria nada;
  COMPROBAR(bateria_vibracion(AvisoBateria::Ninguno, nada, true) == NINGUNA);
  COMPROBAR(bateria_vibracion(AvisoBateria::Critica, nada, false) == VibracionBateria::Critica);

  // De punta a punta, con MedidorBateria: arrancar con la batería baja vibra una vez
  // (Baja con SÍ, nada con NO), y al cruzar el crítico, Critica (también con NO).
  for (bool visible : {true, false}) {
    MedidorBateria m;
    int bajas = 0;
    int criticas = 0;
    // 3530 da 14 (baja); 3440, 5 (crítica). Ver prueba_bateria.
    for (uint32_t mv : {3530u, 3530u, 3530u, 3530u, 3530u, 3530u, 3530u, 3530u}) {
      m.nueva_lectura(mv);
      const VibracionBateria v = bateria_vibracion(m.tomar_aviso(), m.estado(), visible);
      if (v == VibracionBateria::Baja) bajas++;
      if (v == VibracionBateria::Critica) criticas++;
    }
    COMPROBAR(bajas == (visible ? 1 : 0) && criticas == 0);
    for (int k = 0; k < 2 * static_cast<int>(BATERIA_VENTANA); k++) {
      m.nueva_lectura(3440);
      const VibracionBateria v = bateria_vibracion(m.tomar_aviso(), m.estado(), visible);
      if (v == VibracionBateria::Baja) bajas++;
      if (v == VibracionBateria::Critica) criticas++;
    }
    COMPROBAR(m.estado().critica);
    COMPROBAR(bajas == (visible ? 1 : 0) && criticas == 1);
  }
}

int main() {
  prueba_sin_dato();
  prueba_usb();
  prueba_porcentaje();
  prueba_niveles();
  prueba_colores();
  prueba_de_punta_a_punta();
  prueba_igualdad();
  prueba_sin_porcentaje();
  prueba_vibracion();

  return comprobar_resumen("prueba_formato_bateria");
}
