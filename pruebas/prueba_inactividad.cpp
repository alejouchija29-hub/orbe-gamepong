// prueba_inactividad.cpp — Pruebas de ui/inactividad en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "ui/inactividad.h"

#include "comprobar.h"

static constexpr uint32_t ATENUAR = INACTIVIDAD_ATENUAR_MS;
static constexpr uint32_t APAGAR = INACTIVIDAD_APAGAR_MS;

static void prueba_constantes() {
  COMPROBAR(ATENUAR == 30000);
  COMPROBAR(APAGAR == 120000);
  const TiemposInactividad t;
  COMPROBAR(t.atenuar_ms == ATENUAR);
  COMPROBAR(t.apagar_ms == APAGAR);
}

static void prueba_estado_inicial() {
  Inactividad i;
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
  i.reiniciar(1000);
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
  // Ya estaba encendida: no hay nada que aplicar.
  COMPROBAR(!i.actualizar(1000));
  COMPROBAR(i.tiempos().atenuar_ms == ATENUAR);
  COMPROBAR(i.tiempos().apagar_ms == APAGAR);
}

static void prueba_atenuar_y_apagar() {
  Inactividad i;
  i.reiniciar(1000);
  // Antes de 30 s, encendida.
  COMPROBAR(!i.actualizar(1000 + ATENUAR - 1));
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
  // A los 30 s justos, atenuada, y se avisa una sola vez.
  COMPROBAR(i.actualizar(1000 + ATENUAR));
  COMPROBAR(i.estado() == EstadoLuz::Atenuada);
  COMPROBAR(!i.actualizar(1000 + ATENUAR));
  COMPROBAR(!i.actualizar(1000 + APAGAR - 1));
  COMPROBAR(i.estado() == EstadoLuz::Atenuada);
  // A los 2 min, apagada, una sola vez.
  COMPROBAR(i.actualizar(1000 + APAGAR));
  COMPROBAR(i.estado() == EstadoLuz::Apagada);
  COMPROBAR(!i.actualizar(1000 + APAGAR));
  COMPROBAR(!i.actualizar(1000 + 10 * APAGAR));
  COMPROBAR(i.estado() == EstadoLuz::Apagada);
}

static void prueba_actividad() {
  Inactividad i;
  i.reiniciar(0);
  // Encendida: se atiende y no cambia nada.
  COMPROBAR(i.actividad(1000));
  COMPROBAR(!i.actualizar(1000));
  // Cuenta desde la última actividad: a los 30 s del inicio aún no se atenúa.
  COMPROBAR(!i.actualizar(ATENUAR));
  COMPROBAR(i.actualizar(1000 + ATENUAR));
  COMPROBAR(i.estado() == EstadoLuz::Atenuada);

  // Atenuada: se atiende y vuelve a encendida (actualizar() lo avisa una vez).
  const uint32_t t1 = 1000 + ATENUAR + 500;
  COMPROBAR(i.actividad(t1));
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
  COMPROBAR(i.actualizar(t1));
  COMPROBAR(!i.actualizar(t1));
  // Y cuenta de nuevo desde t1.
  COMPROBAR(!i.actualizar(t1 + ATENUAR - 1));
  COMPROBAR(i.actualizar(t1 + ATENUAR));
  COMPROBAR(i.actualizar(t1 + APAGAR));
  COMPROBAR(i.estado() == EstadoLuz::Apagada);

  // Apagada: solo despierta (false), pero queda encendida y se avisa.
  const uint32_t t2 = t1 + APAGAR + 5000;
  COMPROBAR(!i.actividad(t2));
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
  COMPROBAR(i.actualizar(t2));
  COMPROBAR(!i.actualizar(t2));
  // La siguiente entrada ya se atiende.
  COMPROBAR(i.actividad(t2 + 10));
  COMPROBAR(!i.actualizar(t2 + 10));
  // Y vuelve a contar desde la última.
  COMPROBAR(!i.actualizar(t2 + 10 + ATENUAR - 1));
  COMPROBAR(i.actualizar(t2 + 10 + ATENUAR));
}

static void prueba_actividad_seguida() {
  // Dedo apoyado o rueda girando: una actividad cada 100 ms durante 5 min.
  Inactividad i;
  i.reiniciar(0);
  bool algun_cambio = false;
  for (uint32_t t = 100; t <= 5 * 60000; t += 100) {
    COMPROBAR(i.actividad(t));
    if (i.actualizar(t)) algun_cambio = true;
  }
  COMPROBAR(!algun_cambio);
  COMPROBAR(i.estado() == EstadoLuz::Encendida);
}

static void prueba_nunca() {
  // No atenuar nunca: de encendida directamente a apagada.
  {
    Inactividad i;
    i.cambiar_tiempos({0, APAGAR});
    i.reiniciar(0);
    COMPROBAR(!i.actualizar(ATENUAR));
    COMPROBAR(!i.actualizar(APAGAR - 1));
    COMPROBAR(i.estado() == EstadoLuz::Encendida);
    COMPROBAR(i.actualizar(APAGAR));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
  // No apagar nunca: se queda atenuada.
  {
    Inactividad i;
    i.cambiar_tiempos({ATENUAR, 0});
    i.reiniciar(0);
    COMPROBAR(i.actualizar(ATENUAR));
    COMPROBAR(!i.actualizar(APAGAR));
    COMPROBAR(!i.actualizar(UINT32_MAX));
    COMPROBAR(i.estado() == EstadoLuz::Atenuada);
    // Ni siquiera cuando la resta da la vuelta (~49 días): no se enciende sola.
    COMPROBAR(!i.actualizar(5));
    COMPROBAR(i.estado() == EstadoLuz::Atenuada);
  }
  // Ni atenuar ni apagar: siempre encendida.
  {
    Inactividad i;
    i.cambiar_tiempos({0, 0});
    i.reiniciar(0);
    COMPROBAR(!i.actualizar(ATENUAR));
    COMPROBAR(!i.actualizar(APAGAR));
    COMPROBAR(!i.actualizar(UINT32_MAX));
    COMPROBAR(i.estado() == EstadoLuz::Encendida);
  }
}

static void prueba_apagar_antes_que_atenuar() {
  // apagar <= atenuar: se apaga directamente, sin pasar por atenuada.
  {
    Inactividad i;
    i.cambiar_tiempos({60000, 60000});
    i.reiniciar(0);
    COMPROBAR(!i.actualizar(59999));
    COMPROBAR(i.estado() == EstadoLuz::Encendida);
    COMPROBAR(i.actualizar(60000));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
  {
    Inactividad i;
    i.cambiar_tiempos({60000, 15000});
    i.reiniciar(0);
    COMPROBAR(!i.actualizar(14999));
    COMPROBAR(i.actualizar(15000));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
    COMPROBAR(!i.actualizar(60000));   // a los 60 s no pasa a atenuada
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
}

static void prueba_salto_grande() {
  // Si loop() se retrasa mucho, se salta directamente al estado que toque.
  Inactividad i;
  i.reiniciar(0);
  COMPROBAR(i.actualizar(5 * 60000));
  COMPROBAR(i.estado() == EstadoLuz::Apagada);
  COMPROBAR(!i.actualizar(5 * 60000 + 1));
}

static void prueba_vuelta_de_millis() {
  // millis() da la vuelta a los ~49 días: la última actividad justo antes.
  Inactividad i;
  const uint32_t antes = UINT32_MAX - 999;   // a 1000 ms de la vuelta
  i.reiniciar(antes);
  COMPROBAR(!i.actualizar(UINT32_MAX));
  COMPROBAR(!i.actualizar(0));                    // 1000 ms
  COMPROBAR(!i.actualizar(ATENUAR - 1001));       // ATENUAR - 1 ms
  COMPROBAR(i.actualizar(ATENUAR - 1000));        // ATENUAR justos
  COMPROBAR(i.estado() == EstadoLuz::Atenuada);
  COMPROBAR(i.actualizar(APAGAR - 1000));         // APAGAR justos
  COMPROBAR(i.estado() == EstadoLuz::Apagada);

  // Apagada durante más de 49 días: la resta vuelve a dar poco tiempo, pero sigue
  // apagada (por tiempo solo se avanza).
  COMPROBAR(!i.actualizar(antes));                // 2^32 ms después: "pasado" = 0
  COMPROBAR(!i.actualizar(antes + 10));
  COMPROBAR(i.estado() == EstadoLuz::Apagada);
}

static void prueba_cambiar_tiempos() {
  // En encendida: los nuevos valen desde la última actividad, no desde el cambio.
  {
    Inactividad i;
    i.reiniciar(0);
    COMPROBAR(!i.actualizar(20000));
    i.cambiar_tiempos({15000, 60000});
    COMPROBAR(i.tiempos().atenuar_ms == 15000);
    COMPROBAR(i.actualizar(20000));    // ya han pasado más de 15 s
    COMPROBAR(i.estado() == EstadoLuz::Atenuada);
    COMPROBAR(i.actualizar(60000));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
  // En encendida, a tiempos más largos: no cambia nada.
  {
    Inactividad i;
    i.reiniciar(0);
    i.cambiar_tiempos({60000, 300000});
    COMPROBAR(!i.actualizar(ATENUAR));
    COMPROBAR(i.actualizar(60000));
  }
  // En atenuada, pasando a "no atenuar nunca": vuelve a encendida.
  {
    Inactividad i;
    i.reiniciar(0);
    COMPROBAR(i.actualizar(ATENUAR));
    i.cambiar_tiempos({0, APAGAR});
    COMPROBAR(i.actualizar(ATENUAR + 1));
    COMPROBAR(i.estado() == EstadoLuz::Encendida);
    COMPROBAR(!i.actualizar(ATENUAR + 2));
    COMPROBAR(i.actualizar(APAGAR));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
  // En atenuada, con un apagar más corto que lo ya pasado: apagada.
  {
    Inactividad i;
    i.reiniciar(0);
    COMPROBAR(i.actualizar(40000));
    i.cambiar_tiempos({ATENUAR, 35000});
    COMPROBAR(i.actualizar(40000));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
  // En apagada, pasando a "nunca": vuelve a encendida, una sola vez.
  {
    Inactividad i;
    i.reiniciar(0);
    COMPROBAR(i.actualizar(APAGAR));
    i.cambiar_tiempos({0, 0});
    COMPROBAR(i.actualizar(APAGAR + 1));
    COMPROBAR(i.estado() == EstadoLuz::Encendida);
    COMPROBAR(!i.actualizar(APAGAR + 2));
  }
  // En apagada, con tiempos que siguen diciendo apagada: no se avisa.
  {
    Inactividad i;
    i.reiniciar(0);
    COMPROBAR(i.actualizar(APAGAR));
    i.cambiar_tiempos({15000, 60000});
    COMPROBAR(!i.actualizar(APAGAR + 1));
    COMPROBAR(i.estado() == EstadoLuz::Apagada);
  }
}

static void prueba_nombres() {
  COMPROBAR(std::strcmp(estado_luz_nombre(EstadoLuz::Encendida), "ENCENDIDA") == 0);
  COMPROBAR(std::strcmp(estado_luz_nombre(EstadoLuz::Atenuada), "ATENUADA") == 0);
  COMPROBAR(std::strcmp(estado_luz_nombre(EstadoLuz::Apagada), "APAGADA") == 0);
}

int main() {
  prueba_constantes();
  prueba_estado_inicial();
  prueba_atenuar_y_apagar();
  prueba_actividad();
  prueba_actividad_seguida();
  prueba_nunca();
  prueba_apagar_antes_que_atenuar();
  prueba_salto_grande();
  prueba_vuelta_de_millis();
  prueba_cambiar_tiempos();
  prueba_nombres();

  return comprobar_resumen("prueba_inactividad");
}
