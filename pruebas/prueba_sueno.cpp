// prueba_sueno.cpp — Pruebas de ui/sueno: cuándo puede dormir la placa (paso 43.1).
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>

#include "ui/sueno.h"

#include "comprobar.h"

// Un instante cualquiera, lejos del arranque y de la vuelta de millis().
static constexpr uint32_t T = 1000000;

// Todo a favor en T: apagada hace 1 min, en batería con %, sin nada pendiente.
static CondicionesSueno puede() {
  CondicionesSueno c;
  c.listo = true;
  c.apagada = true;
  c.apagada_desde_ms = T - 60000;
  c.guardado_pendiente = false;
  c.espera_pendiente = false;
  c.vibrando = false;
  c.rueda_en_reposo = true;
  c.fuente = FuenteBateria::Bateria;
  c.porcentaje_conocido = true;
  return c;
}

// Un Sueno que vio USB por última vez en usb_ms (con una lectura alta).
static Sueno visto_usb(uint32_t usb_ms) {
  Sueno s;
  s.lectura(usb_ms, BATERIA_USB_MV + 1, false, FuenteBateria::Bateria);
  return s;
}

static void prueba_constantes() {
  COMPROBAR(SUENO_PRUEBA_RAPIDA == 0);
  COMPROBAR(SUENO_SIN_USB_MS == 300000);
  COMPROBAR(SUENO_TRAS_APAGAR_MS == 30000);
  COMPROBAR(SUENO_DESPERTAR_MS == 60000);
  COMPROBAR(SUENO_REINTENTO_MS == 1000);
}

static void prueba_nombres() {
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Ninguno), "NINGUNO"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Luz), "LUZ"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::TrasApagar), "TRAS_APAGAR"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Pendiente), "PENDIENTE"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Bluetooth), "BLUETOOTH"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Vibrando), "VIBRANDO"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Rueda), "RUEDA"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Usb), "USB"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::SinPorcentaje), "SIN_PORCENTAJE"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::Reintento), "REINTENTO"));
  COMPROBAR(igual(sueno_motivo_nombre(MotivoDespierta::NoListo), "NO_LISTO"));
  // ASCII imprimible, para el Serial.
  for (int m = 0; m <= (int)MotivoDespierta::NoListo; m++) {
    const char *n = sueno_motivo_nombre((MotivoDespierta)m);
    bool ascii = n[0] != '\0';
    for (const char *p = n; *p; p++) ascii = ascii && *p >= 0x20 && *p < 0x7F;
    COMPROBAR(ascii);
  }
}

static void prueba_todo_a_favor() {
  const Sueno s;   // sin lecturas: el último USB, el arranque (0)
  COMPROBAR(s.motivo(puede(), T) == MotivoDespierta::Ninguno);
  COMPROBAR(s.motivo(CondicionesSueno{}, T) == MotivoDespierta::NoListo);
}

static void prueba_cada_condicion() {
  const Sueno s;
  CondicionesSueno c = puede();
  c.listo = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::NoListo);
  c = puede();
  c.apagada = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Luz);
  c = puede();
  c.guardado_pendiente = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Pendiente);
  c = puede();
  c.espera_pendiente = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Pendiente);
  // Paso 77: con un ordenador enlazado por Bluetooth no duerme; sin enlace, como siempre.
  c = puede();
  COMPROBAR(!c.bluetooth);
  c.bluetooth = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Bluetooth);
  c.bluetooth = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Ninguno);
  c = puede();
  c.vibrando = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Vibrando);
  c = puede();
  c.rueda_en_reposo = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Rueda);
  c = puede();
  c.porcentaje_conocido = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::SinPorcentaje);
  c = puede();
  c.fuente = FuenteBateria::Usb;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Usb);
  c.fuente = FuenteBateria::Desconocida;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Usb);
}

static void prueba_orden() {
  // Lo que dura gana a lo pasajero: con todo en contra, NoListo; luego Luz; apagada con
  // USB y recién apagada, Usb (no TrasApagar), lo que verá el autor con el cable puesto.
  const Sueno s;
  CondicionesSueno c{};
  c.apagada = false;
  c.guardado_pendiente = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::NoListo);
  c.listo = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Luz);
  c.apagada = true;
  c.apagada_desde_ms = T;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Usb);
  c.fuente = FuenteBateria::Bateria;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::SinPorcentaje);
  c.porcentaje_conocido = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::TrasApagar);
  c.apagada_desde_ms = T - SUENO_TRAS_APAGAR_MS;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Pendiente);
  c.guardado_pendiente = false;
  c.bluetooth = true;   // paso 77: detrás de lo pendiente y delante de la vibración
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Bluetooth);
  c.bluetooth = false;
  c.vibrando = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Vibrando);
  c.vibrando = false;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Rueda);
  c.rueda_en_reposo = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Ninguno);
}

static void prueba_tras_apagar() {
  // Justo SUENO_TRAS_APAGAR_MS: sí; 1 ms antes: no.
  const Sueno s;
  CondicionesSueno c = puede();
  c.apagada_desde_ms = T - SUENO_TRAS_APAGAR_MS;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Ninguno);
  COMPROBAR(s.motivo(c, T - 1) == MotivoDespierta::TrasApagar);
  c.apagada_desde_ms = T;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::TrasApagar);
  // Con millis() dando la vuelta entre medias: apagada 1 s antes de la vuelta.
  Sueno lejos = visto_usb(UINT32_MAX - 400000);
  c.apagada_desde_ms = UINT32_MAX - 999;
  COMPROBAR(lejos.motivo(c, SUENO_TRAS_APAGAR_MS - 1000) == MotivoDespierta::Ninguno);
  COMPROBAR(lejos.motivo(c, SUENO_TRAS_APAGAR_MS - 1001) == MotivoDespierta::TrasApagar);
}

static void prueba_sin_usb() {
  CondicionesSueno c = puede();
  // Sin lecturas, el arranque cuenta como USB visto: nunca antes de SUENO_SIN_USB_MS.
  const Sueno nuevo;
  c.apagada_desde_ms = 0;
  COMPROBAR(nuevo.motivo(c, SUENO_SIN_USB_MS) == MotivoDespierta::Ninguno);
  COMPROBAR(nuevo.motivo(c, SUENO_SIN_USB_MS - 1) == MotivoDespierta::Usb);
  COMPROBAR(nuevo.usb_visto_ms() == 0);
  // Justo SUENO_SIN_USB_MS desde el último USB: sí; 1 ms antes: no.
  c = puede();
  const Sueno s = visto_usb(T - SUENO_SIN_USB_MS);
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Ninguno);
  COMPROBAR(s.motivo(c, T - 1) == MotivoDespierta::Usb);
  // Los 30 s tras apagar no bastan si el USB fue hace menos de 5 min.
  const Sueno reciente = visto_usb(T - 30000);
  COMPROBAR(reciente.motivo(c, T) == MotivoDespierta::Usb);
  // Con millis() dando la vuelta: USB 1000 ms antes de la vuelta.
  const Sueno vuelta = visto_usb(UINT32_MAX - 999);
  c.apagada_desde_ms = UINT32_MAX - 999;
  COMPROBAR(vuelta.motivo(c, SUENO_SIN_USB_MS - 1000) == MotivoDespierta::Ninguno);
  COMPROBAR(vuelta.motivo(c, SUENO_SIN_USB_MS - 1001) == MotivoDespierta::Usb);
  COMPROBAR(vuelta.motivo(c, 1000) == MotivoDespierta::Usb);
}

static void prueba_lectura() {
  // Qué lecturas apuntan USB: por encima de BATERIA_USB_MV (no igual), con datos o con
  // el medidor en otra fuente.
  Sueno s;
  s.lectura(5000, BATERIA_USB_MV, false, FuenteBateria::Bateria);
  COMPROBAR(s.usb_visto_ms() == 0);
  s.lectura(6000, 3700, false, FuenteBateria::Bateria);
  COMPROBAR(s.usb_visto_ms() == 0);
  s.lectura(7000, BATERIA_USB_MV + 1, false, FuenteBateria::Bateria);
  COMPROBAR(s.usb_visto_ms() == 7000);
  s.lectura(8000, 4100, true, FuenteBateria::Bateria);   // puerto flojo con SOF
  COMPROBAR(s.usb_visto_ms() == 8000);
  s.lectura(9000, 4100, false, FuenteBateria::Usb);      // el medidor aún en USB
  COMPROBAR(s.usb_visto_ms() == 9000);
  s.lectura(10000, 3700, false, FuenteBateria::Desconocida);
  COMPROBAR(s.usb_visto_ms() == 10000);
  s.lectura(11000, 3700, false, FuenteBateria::Bateria);   // en batería: no cambia
  COMPROBAR(s.usb_visto_ms() == 10000);
  // Una lectura alta suelta en medio de la batería vuelve a empezar la cuenta.
  CondicionesSueno c = puede();
  c.apagada_desde_ms = 0;
  COMPROBAR(s.motivo(c, 10000 + SUENO_SIN_USB_MS) == MotivoDespierta::Ninguno);
  s.lectura(10000 + SUENO_SIN_USB_MS, BATERIA_USB_MV + 50, false, FuenteBateria::Bateria);
  COMPROBAR(s.motivo(c, 10000 + SUENO_SIN_USB_MS) == MotivoDespierta::Usb);
}

static void prueba_reintento() {
  Sueno s;
  CondicionesSueno c = puede();
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Ninguno);
  // Rechazado en T: hasta T + SUENO_REINTENTO_MS - 1, Reintento; en T + 1000, ya puede.
  s.dormida(T, false, true, 0);
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Reintento);
  COMPROBAR(s.motivo(c, T + SUENO_REINTENTO_MS - 1) == MotivoDespierta::Reintento);
  COMPROBAR(s.motivo(c, T + SUENO_REINTENTO_MS) == MotivoDespierta::Ninguno);
  // Cualquier otro motivo va antes que el reintento.
  c.vibrando = true;
  COMPROBAR(s.motivo(c, T) == MotivoDespierta::Vibrando);
  c.vibrando = false;
  // Un sueño que sí llega olvida el rechazo.
  s.dormida(T + 10, true, false, 5);
  COMPROBAR(s.motivo(c, T + 10) == MotivoDespierta::Ninguno);
  // Con millis() dando la vuelta.
  Sueno v = visto_usb(UINT32_MAX - 400000);
  c.apagada_desde_ms = UINT32_MAX - 100000;
  v.dormida(UINT32_MAX - 499, false, true, 0);
  COMPROBAR(v.motivo(c, 499) == MotivoDespierta::Reintento);
  COMPROBAR(v.motivo(c, 500) == MotivoDespierta::Ninguno);
}

static void prueba_cuentas() {
  Sueno s;
  COMPROBAR(s.veces() == 0 && s.por_rueda() == 0 && s.por_tiempo() == 0);
  COMPROBAR(s.rechazos() == 0 && s.ms_dormida() == 0);
  s.dormida(1000, false, false, SUENO_DESPERTAR_MS);
  s.dormida(70000, true, false, 12345);
  s.dormida(80000, false, true, 0);   // rechazado: no es una vez ni suma ms
  s.dormida(90000, false, false, 400);
  COMPROBAR(s.veces() == 3);
  COMPROBAR(s.por_rueda() == 1);
  COMPROBAR(s.por_tiempo() == 2);
  COMPROBAR(s.rechazos() == 1);
  COMPROBAR(s.ms_dormida() == SUENO_DESPERTAR_MS + 12345 + 400);
  COMPROBAR(s.ultima_ms() == 90000);
  // Los ms dormida no se desbordan a los 49 días (64 bits).
  Sueno largo;
  for (int i = 0; i < 3; i++) largo.dormida(0, false, false, UINT32_MAX);
  COMPROBAR(largo.ms_dormida() == 3ull * UINT32_MAX);
}

static void prueba_bus() {
  CondicionesSueno c = puede();
  COMPROBAR(Sueno::bus_puede_quedar_suelto(c));
  c.apagada = false;
  COMPROBAR(!Sueno::bus_puede_quedar_suelto(c));
  c = puede();
  c.fuente = FuenteBateria::Usb;
  COMPROBAR(!Sueno::bus_puede_quedar_suelto(c));
  c.fuente = FuenteBateria::Desconocida;
  COMPROBAR(!Sueno::bus_puede_quedar_suelto(c));
  // Lo demás no cuenta: solo apagada y en batería.
  c = CondicionesSueno{};
  c.apagada = true;
  c.fuente = FuenteBateria::Bateria;
  COMPROBAR(Sueno::bus_puede_quedar_suelto(c));
}

static void prueba_intervalo() {
  COMPROBAR(SUENO_BATERIA_NORMAL_MS == 2000);
  COMPROBAR(SUENO_BATERIA_APAGADA_MS == 60000);
  COMPROBAR(sueno_intervalo_bateria(true, FuenteBateria::Bateria) == 60000);
  COMPROBAR(sueno_intervalo_bateria(false, FuenteBateria::Bateria) == 2000);
  COMPROBAR(sueno_intervalo_bateria(true, FuenteBateria::Usb) == 2000);
  COMPROBAR(sueno_intervalo_bateria(true, FuenteBateria::Desconocida) == 2000);
  COMPROBAR(sueno_intervalo_bateria(false, FuenteBateria::Usb) == 2000);
}

int main() {
  prueba_constantes();
  prueba_nombres();
  prueba_todo_a_favor();
  prueba_cada_condicion();
  prueba_orden();
  prueba_tras_apagar();
  prueba_sin_usb();
  prueba_lectura();
  prueba_reintento();
  prueba_cuentas();
  prueba_bus();
  prueba_intervalo();
  return comprobar_resumen("prueba_sueno");
}
