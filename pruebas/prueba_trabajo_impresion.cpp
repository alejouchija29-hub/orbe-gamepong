// prueba_trabajo_impresion.cpp — La política de un trabajo de la impresora (app/trabajo_impresion,
// Scrolls fases 4 y 5): el orden de las acciones al imprimir con y sin impresora recordada, las
// copias y el progreso, buscar sin imprimir, parar en cada fase, cada motivo de fallo, los plazos
// (también con la vuelta de millis()), Cerrando, el trabajo pendiente y cuándo mantiene la luz.

#include <stdint.h>

#include "comprobar.h"
#include "app/trabajo_impresion.h"

using A = AccionTrabajo;
using F = FaseTrabajo;

static PasoImpresora paso(PasoImpresora::Tipo t, MotivoImpresora m = MotivoImpresora::Ninguno) {
  PasoImpresora p;
  p.tipo = t;
  p.motivo = m;
  return p;
}

// Lleva un trabajo de imprimir hasta Enviando (la copia 1 empezada), comprobando cada acción.
// recordada: conecta sin buscar.
static bool hasta_enviando(TrabajoImpresion &t, uint8_t copias, bool recordada, uint32_t &ahora) {
  bool ok = t.imprimir(copias, recordada, false, ahora);
  ok = ok && t.fase() == F::Preparando && t.ocupado();
  ok = ok && t.tic(false, false, ahora) == A::CortarWeb;
  ahora += 100;
  ok = ok && t.tic(false, false, ahora) == A::Nada;   // la web aún enlazada
  ahora += 100;
  ok = ok && t.tic(true, false, ahora) == A::IniciarPila;
  ok = ok && t.tic(true, false, ahora) == A::Nada;    // sin pila() no repite
  t.pila(true);
  if (recordada) {
    ok = ok && t.fase() == F::Conectando && t.tic(true, false, ahora) == A::Conectar;
  } else {
    ok = ok && t.fase() == F::Buscando && t.tic(true, false, ahora) == A::Buscar;
    ahora += 3000;
    t.busqueda(true);
    ok = ok && t.fase() == F::Conectando;
    ok = ok && t.tic(true, false, ahora) == A::Recordar;
    ok = ok && t.tic(true, false, ahora) == A::Conectar;
  }
  ahora += 1500;
  t.conectada(true);
  ok = ok && t.fase() == F::Enviando && t.tic(true, true, ahora) == A::Armar;
  t.armada(FalloTrabajo::Ninguno);
  ok = ok && t.tic(true, true, ahora) == A::EmpezarCopia;
  ok = ok && t.fin() == FinTrabajo::Ninguno && t.progreso() == 0.0f;
  return ok;
}

// Tras terminar: Soltar, y Cerrando hasta que el central quede libre.
static bool cierra(TrabajoImpresion &t, uint32_t &ahora) {
  bool ok = t.fase() == F::Cerrando && t.ocupado();
  ok = ok && t.tic(true, true, ahora) == A::Soltar;
  ahora += 500;
  ok = ok && t.tic(true, true, ahora) == A::Nada && t.fase() == F::Cerrando;
  ahora += 100;
  ok = ok && t.tic(true, false, ahora) == A::Nada;
  ok = ok && t.fase() == F::Quieta && !t.ocupado();
  return ok;
}

static void prueba_una_copia() {
  TrabajoImpresion t;
  COMPROBAR(t.fase() == F::Quieta && !t.ocupado() && t.fin() == FinTrabajo::Ninguno);
  COMPROBAR(t.tic(true, false, 0) == A::Nada);
  uint32_t ahora = 1000;
  COMPROBAR(hasta_enviando(t, 1, true, ahora));
  COMPROBAR(t.copias() == 1 && t.copia() == 1 && t.tipo() == TipoTrabajo::Imprimir);
  // Ya en marcha, otro trabajo no entra.
  COMPROBAR(!t.imprimir(1, true, false, ahora) && !t.buscar(false, ahora));
  t.envio(paso(PasoImpresora::Tipo::Escribir), 500, 1000);
  COMPROBAR(t.progreso() == 0.5f);
  t.envio(paso(PasoImpresora::Tipo::Esperar), 1000, 1000);
  COMPROBAR(t.progreso() == 1.0f && t.fin() == FinTrabajo::Ninguno);
  t.envio(paso(PasoImpresora::Tipo::Hecho), 1000, 1000);
  COMPROBAR(t.fin() == FinTrabajo::Hecho && t.fallo() == FalloTrabajo::Ninguno);
  COMPROBAR(t.progreso() == 1.0f && t.hechas() == 1 && t.copia() == 1);
  COMPROBAR(cierra(t, ahora));
  COMPROBAR(t.fin() == FinTrabajo::Hecho);   // el resultado sigue en Quieta
}

static void prueba_copias() {
  TrabajoImpresion t;
  uint32_t ahora = 0;
  COMPROBAR(hasta_enviando(t, 3, false, ahora));   // sin recordada: busca y la recuerda
  COMPROBAR(t.copias() == 3 && t.copia() == 1);
  t.envio(paso(PasoImpresora::Tipo::Escribir), 100, 200);
  COMPROBAR(t.progreso() > 0.16f && t.progreso() < 0.17f);   // (0 + 0,5) / 3
  t.envio(paso(PasoImpresora::Tipo::Hecho), 200, 200);
  COMPROBAR(t.hechas() == 1 && t.copia() == 2 && t.fin() == FinTrabajo::Ninguno);
  COMPROBAR(t.progreso() > 0.33f && t.progreso() < 0.34f);
  // La copia siguiente, en la misma conexión: sin Armar otra vez.
  COMPROBAR(t.tic(true, true, ahora) == A::EmpezarCopia);
  COMPROBAR(t.tic(true, true, ahora) == A::Nada);
  t.envio(paso(PasoImpresora::Tipo::Hecho), 200, 200);
  COMPROBAR(t.copia() == 3 && t.tic(true, true, ahora) == A::EmpezarCopia);
  t.envio(paso(PasoImpresora::Tipo::Escribir), 50, 200);
  COMPROBAR(t.progreso() > 0.74f && t.progreso() < 0.76f);   // (2 + 0,25) / 3
  t.envio(paso(PasoImpresora::Tipo::Hecho), 200, 200);
  COMPROBAR(t.fin() == FinTrabajo::Hecho && t.hechas() == 3 && t.copia() == 3);
  COMPROBAR(t.progreso() == 1.0f);
  COMPROBAR(cierra(t, ahora));

  // Las copias, de 1 a TRABAJO_COPIAS_MAX.
  TrabajoImpresion u;
  COMPROBAR(u.imprimir(0, true, false, 0) && u.copias() == 1);
  u.parar();
  TrabajoImpresion v;
  COMPROBAR(v.imprimir(200, true, false, 0) && v.copias() == TRABAJO_COPIAS_MAX);
  TrabajoImpresion w;
  COMPROBAR(w.imprimir(TRABAJO_COPIAS_MAX, true, false, 0) && w.copias() == 9);
}

static void prueba_buscar() {
  // Buscar sin imprimir: la encuentra, la recuerda y suelta.
  TrabajoImpresion t;
  uint32_t ahora = 50;
  COMPROBAR(t.buscar(false, ahora) && t.tipo() == TipoTrabajo::Buscar);
  COMPROBAR(t.tic(true, false, ahora) == A::CortarWeb);
  COMPROBAR(t.tic(true, false, ahora) == A::IniciarPila);
  t.pila(true);
  COMPROBAR(t.fase() == F::Buscando && t.tic(true, false, ahora) == A::Buscar);
  ahora += 5000;
  t.busqueda(true);
  COMPROBAR(t.fin() == FinTrabajo::Hecho && t.fase() == F::Cerrando);
  COMPROBAR(t.tic(true, false, ahora) == A::Recordar);
  COMPROBAR(t.tic(true, false, ahora) == A::Soltar);
  COMPROBAR(t.tic(true, false, ahora) == A::Nada && t.fase() == F::Quieta);

  // Buscar, aunque haya recordada, busca (es sustituirla); y si no ve ninguna, NoEncontrada.
  TrabajoImpresion u;
  ahora = 0;
  COMPROBAR(u.buscar(false, ahora));
  COMPROBAR(u.tic(true, false, ahora) == A::CortarWeb && u.tic(true, false, ahora) == A::IniciarPila);
  u.pila(true);
  COMPROBAR(u.tic(true, false, ahora) == A::Buscar);
  u.busqueda(false);
  COMPROBAR(u.fin() == FinTrabajo::Fallo && u.fallo() == FalloTrabajo::NoEncontrada);
  COMPROBAR(cierra(u, ahora));
}

static void prueba_directo() {
  // Con el directo por BLE no se toca nada: acaba al momento, sin acciones.
  TrabajoImpresion t;
  COMPROBAR(t.imprimir(2, true, true, 10));
  COMPROBAR(t.fase() == F::Quieta && !t.ocupado());
  COMPROBAR(t.fin() == FinTrabajo::Fallo && t.fallo() == FalloTrabajo::Directo);
  COMPROBAR(t.tic(true, false, 20) == A::Nada);
  COMPROBAR(t.buscar(true, 30) && t.fallo() == FalloTrabajo::Directo);
  COMPROBAR(t.tic(true, false, 40) == A::Nada);
  // Y después, sin el directo, imprime: el fallo de antes se borra al empezar.
  COMPROBAR(t.imprimir(1, true, false, 50) && t.fin() == FinTrabajo::Ninguno &&
            t.fallo() == FalloTrabajo::Ninguno);
}

// Un fallo en cada sitio: su motivo y Soltar.
static void prueba_fallos() {
  // La web no se suelta en TRABAJO_WEB_MS.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, true, false, ahora);
    COMPROBAR(t.tic(false, false, ahora) == A::CortarWeb);
    COMPROBAR(t.tic(false, false, TRABAJO_WEB_MS - 1) == A::Nada && t.fin() == FinTrabajo::Ninguno);
    ahora = TRABAJO_WEB_MS;
    COMPROBAR(t.tic(false, false, ahora) == A::Nada);
    COMPROBAR(t.fin() == FinTrabajo::Fallo && t.fallo() == FalloTrabajo::WebConectada);
    COMPROBAR(cierra(t, ahora));
  }
  // La pila no arranca.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, true, false, ahora);
    t.tic(true, false, ahora);
    COMPROBAR(t.tic(true, false, ahora) == A::IniciarPila);
    t.pila(false);
    COMPROBAR(t.fallo() == FalloTrabajo::Memoria && cierra(t, ahora));
  }
  // La recordada no contesta: NoEncontrada (no se busca otra).
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, true, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    COMPROBAR(t.tic(true, false, ahora) == A::Conectar);
    t.conectada(false);
    COMPROBAR(t.fallo() == FalloTrabajo::NoEncontrada && cierra(t, ahora));
  }
  // El central no avisa: la red de seguridad de Conectando, contada desde Conectar.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, true, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    ahora = 700;
    COMPROBAR(t.tic(true, false, ahora) == A::Conectar);
    const uint32_t plazo = TRABAJO_CONECTAR_MS + TRABAJO_GATT_MS + TRABAJO_MARGEN_MS;
    COMPROBAR(t.tic(true, true, ahora + plazo - 1) == A::Nada && t.fin() == FinTrabajo::Ninguno);
    ahora += plazo;
    t.tic(true, true, ahora);
    COMPROBAR(t.fallo() == FalloTrabajo::NoEncontrada && cierra(t, ahora));
  }
  // La búsqueda no avisa: su red de seguridad.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, false, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    COMPROBAR(t.tic(true, false, ahora) == A::Buscar);
    const uint32_t plazo = TRABAJO_BUSCAR_S * 1000 + TRABAJO_MARGEN_MS;
    COMPROBAR(t.tic(true, false, plazo - 1) == A::Nada && t.fase() == F::Buscando);
    ahora = plazo;
    t.tic(true, false, ahora);
    COMPROBAR(t.fallo() == FalloTrabajo::NoEncontrada && cierra(t, ahora));
  }
  // Armar: sin memoria o el scroll ilegible.
  const FalloTrabajo de_armar[] = {FalloTrabajo::Memoria, FalloTrabajo::Ilegible};
  for (FalloTrabajo f : de_armar) {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(2, true, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    t.tic(true, false, ahora);
    t.conectada(true);
    COMPROBAR(t.tic(true, true, ahora) == A::Armar);
    t.armada(f);
    COMPROBAR(t.fin() == FinTrabajo::Fallo && t.fallo() == f && cierra(t, ahora));
  }
  // Los del envío, en la segunda copia: sin papel, sin seguir, cortada y fallo de escritura.
  const MotivoImpresora motivos[] = {MotivoImpresora::SinPapel, MotivoImpresora::SinSeguir,
                                     MotivoImpresora::Desconectada, MotivoImpresora::Fallo,
                                     MotivoImpresora::Ninguno};
  const FalloTrabajo esperados[] = {FalloTrabajo::SinPapel, FalloTrabajo::SinSeguir,
                                    FalloTrabajo::Cortada, FalloTrabajo::Cortada,
                                    FalloTrabajo::Cortada};
  for (int i = 0; i < 5; i++) {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    COMPROBAR(hasta_enviando(t, 2, true, ahora));
    t.envio(paso(PasoImpresora::Tipo::Hecho), 10, 10);
    COMPROBAR(t.tic(true, true, ahora) == A::EmpezarCopia);
    t.envio(paso(PasoImpresora::Tipo::Escribir), 5, 10);
    t.envio(paso(PasoImpresora::Tipo::Error, motivos[i]), 5, 10);
    COMPROBAR(t.fin() == FinTrabajo::Fallo && t.fallo() == esperados[i]);
    COMPROBAR(t.hechas() == 1 && t.copia() == 2);   // «2 DE 2» en la página del fallo
    COMPROBAR(t.progreso() == 0.75f);
    COMPROBAR(cierra(t, ahora));
  }
  COMPROBAR(trabajo_fallo_de(MotivoImpresora::Ninguno) == FalloTrabajo::Ninguno);
  COMPROBAR(igual(trabajo_fallo_nombre(FalloTrabajo::SinPapel), "sin_papel"));
  COMPROBAR(igual(trabajo_fallo_nombre(FalloTrabajo::WebConectada), "web_conectada"));
  COMPROBAR(igual(trabajo_accion_nombre(AccionTrabajo::EmpezarCopia), "empezar_copia"));
}

static void prueba_parar() {
  // En Preparando, antes de cortar la web: suelta sin más.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, true, false, ahora);
    t.parar();
    COMPROBAR(t.fin() == FinTrabajo::Parado && t.fallo() == FalloTrabajo::Ninguno);
    COMPROBAR(cierra(t, ahora));   // sin CortarWeb: la cola se vacía
  }
  // Buscando: Soltar (para la búsqueda); lo que llegue tarde no hace nada.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, false, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    COMPROBAR(t.tic(true, false, ahora) == A::Buscar);
    t.parar();
    t.busqueda(true);   // tarde
    COMPROBAR(t.fin() == FinTrabajo::Parado && cierra(t, ahora));
  }
  // Con Recordar y Conectar en la cola: se va todo, solo Soltar.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    t.imprimir(1, false, false, ahora);
    t.tic(true, false, ahora);
    t.tic(true, false, ahora);
    t.pila(true);
    t.tic(true, false, ahora);
    t.busqueda(true);
    t.parar();
    COMPROBAR(cierra(t, ahora) && t.fin() == FinTrabajo::Parado);
  }
  // A mitad de la copia 2 de 3.
  {
    TrabajoImpresion t;
    uint32_t ahora = 0;
    COMPROBAR(hasta_enviando(t, 3, true, ahora));
    t.envio(paso(PasoImpresora::Tipo::Hecho), 10, 10);
    t.tic(true, true, ahora);
    t.envio(paso(PasoImpresora::Tipo::Escribir), 4, 10);
    t.parar();
    t.envio(paso(PasoImpresora::Tipo::Hecho), 10, 10);   // tarde: no cuenta
    COMPROBAR(t.fin() == FinTrabajo::Parado && t.hechas() == 1);
    COMPROBAR(cierra(t, ahora));
    t.parar();   // Quieta: nada
    COMPROBAR(t.fin() == FinTrabajo::Parado && !t.ocupado());
  }
}

static void prueba_cerrando() {
  // El enlace no cae: Cerrando se rinde a los TRABAJO_CERRAR_MS de soltar.
  TrabajoImpresion t;
  uint32_t ahora = 0;
  t.imprimir(1, true, false, ahora);
  t.parar();
  ahora = 1000;
  COMPROBAR(t.tic(true, true, ahora) == A::Soltar);
  COMPROBAR(t.tic(true, true, ahora + TRABAJO_CERRAR_MS - 1) == A::Nada && t.fase() == F::Cerrando);
  COMPROBAR(t.tic(true, true, ahora + TRABAJO_CERRAR_MS) == A::Nada && t.fase() == F::Quieta);

  // REPETIR durante Cerrando: queda pendiente (sigue ocupado) y empieza al quedar Quieta.
  TrabajoImpresion u;
  ahora = 0;
  COMPROBAR(hasta_enviando(u, 2, true, ahora));
  u.envio(paso(PasoImpresora::Tipo::Error, MotivoImpresora::SinPapel), 0, 10);
  COMPROBAR(u.tic(true, true, ahora) == A::Soltar);
  COMPROBAR(u.imprimir(2, true, false, ahora) && u.ocupado());
  COMPROBAR(u.fallo() == FalloTrabajo::SinPapel);   // la página del fallo aún lo enseña
  COMPROBAR(u.pendiente() && u.tipo_pendiente() == TipoTrabajo::Imprimir);
  COMPROBAR(u.tic(true, false, ahora + 10) == A::Nada && !u.pendiente());
  COMPROBAR(u.fase() == F::Preparando && u.fin() == FinTrabajo::Ninguno && u.copias() == 2);
  COMPROBAR(u.tic(true, false, ahora + 20) == A::CortarWeb);
  // Y parar durante Cerrando anula el pendiente.
  TrabajoImpresion v;
  v.imprimir(1, true, false, 0);
  v.parar();
  COMPROBAR(v.tic(true, true, 0) == A::Soltar);
  COMPROBAR(v.buscar(false, 0) && v.ocupado());
  COMPROBAR(v.pendiente() && v.tipo_pendiente() == TipoTrabajo::Buscar);
  v.parar();
  COMPROBAR(!v.pendiente());
  COMPROBAR(v.tic(true, false, 5) == A::Nada && v.fase() == F::Quieta && !v.ocupado());
  COMPROBAR(v.fin() == FinTrabajo::Parado);
}

static void prueba_vuelta_millis() {
  // Todo pasa cerca de 2^32: los plazos siguen bien.
  TrabajoImpresion t;
  uint32_t ahora = 0xFFFFFFFFu - 500;
  t.imprimir(1, true, false, ahora);
  COMPROBAR(t.tic(false, false, ahora) == A::CortarWeb);
  COMPROBAR(t.tic(false, false, ahora + 1000) == A::Nada && t.fin() == FinTrabajo::Ninguno);
  COMPROBAR(t.tic(false, false, ahora + TRABAJO_WEB_MS) == A::Nada);
  COMPROBAR(t.fallo() == FalloTrabajo::WebConectada);
  ahora += TRABAJO_WEB_MS;   // ya ha dado la vuelta
  COMPROBAR(cierra(t, ahora));
}

static void prueba_mantiene_luz() {
  // Quieta, no; imprimiendo, de Preparando a Cerrando; buscando, no; con un Imprimir pendiente, sí.
  TrabajoImpresion t;
  COMPROBAR(!t.mantiene_luz());
  uint32_t ahora = 0;
  t.imprimir(1, true, false, ahora);
  COMPROBAR(t.fase() == F::Preparando && t.mantiene_luz());
  COMPROBAR(t.tic(true, false, ahora) == A::CortarWeb);
  COMPROBAR(t.tic(true, false, ahora) == A::IniciarPila);
  t.pila(true);
  COMPROBAR(t.fase() == F::Conectando && t.mantiene_luz());
  COMPROBAR(t.tic(true, false, ahora) == A::Conectar);
  t.conectada(true);
  COMPROBAR(t.fase() == F::Enviando && t.mantiene_luz());
  COMPROBAR(t.tic(true, true, ahora) == A::Armar);
  t.armada(FalloTrabajo::Ninguno);
  COMPROBAR(t.tic(true, true, ahora) == A::EmpezarCopia);
  t.envio(paso(PasoImpresora::Tipo::Hecho), 10, 10);
  COMPROBAR(t.fase() == F::Cerrando && t.mantiene_luz());
  COMPROBAR(cierra(t, ahora));
  COMPROBAR(!t.mantiene_luz());

  TrabajoImpresion u;
  COMPROBAR(u.buscar(false, 0) && u.ocupado() && !u.mantiene_luz());
  COMPROBAR(u.tic(true, false, 0) == A::CortarWeb && u.tic(true, false, 0) == A::IniciarPila);
  u.pila(true);
  COMPROBAR(u.fase() == F::Buscando && !u.mantiene_luz());
  u.busqueda(false);
  COMPROBAR(u.fase() == F::Cerrando && !u.mantiene_luz());
  // Un Imprimir pedido mientras cierra la búsqueda: ya mantiene la luz.
  COMPROBAR(u.tic(true, true, 0) == A::Soltar);
  COMPROBAR(u.imprimir(1, true, false, 0) && u.pendiente() && u.mantiene_luz());
}

int main() {
  prueba_una_copia();
  prueba_copias();
  prueba_buscar();
  prueba_directo();
  prueba_fallos();
  prueba_parar();
  prueba_cerrando();
  prueba_vuelta_millis();
  prueba_mantiene_luz();
  return comprobar_resumen("prueba_trabajo_impresion");
}
