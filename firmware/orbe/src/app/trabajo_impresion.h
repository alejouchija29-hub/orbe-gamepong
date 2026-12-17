// trabajo_impresion.h — La política de un trabajo de la impresora térmica (Scrolls, fases 4 y 5):
// imprimir un scroll N veces o solo buscar la impresora (DISPOSITIVO › IMPRESORA). Es la máquina que
// la fase 2 dejó dentro del .ino (la prueba de concepto), sacada aquí sin Arduino ni NimBLE: el tiempo
// llega como un número (millis() en la placa) y se prueba en el PC (pruebas/prueba_trabajo_impresion).
//
// Quién hace las cosas es el .ino: en cada vuelta llama a tic(), que devuelve como mucho una
// AccionTrabajo, la ejecuta (con hw/ble, hw/ble_central, app/impresora…) y cuenta lo que pasó con
// pila(), busqueda(), conectada(), armada() y envio(). Aquí solo se decide qué toca y cuándo se
// rinde. Las reglas:
// - con el directo por BLE en marcha no se empieza: acaba al momento con FalloTrabajo::Directo;
// - con la web enlazada, se corta (CortarWeb) y se espera a que se suelte y deje de anunciarse
//   (TRABAJO_WEB_MS como mucho; si no, WebConectada); luego la pila (IniciarPila: ~250 ms y su
//   RAM hasta reiniciar);
// - imprimir con una impresora recordada conecta sin buscar y, si no contesta, NoEncontrada (no se
//   olvida: buscar otra en DISPOSITIVO › IMPRESORA la sustituye); sin recordada, busca
//   TRABAJO_BUSCAR_S, recuerda la que encuentre (Recordar) y conecta;
// - buscar (sin imprimir) acaba en cuanto encuentra una y la recuerda;
// - lista la impresora, Armar (la secuencia de la imagen, una vez) y una EmpezarCopia por copia, en
//   la misma conexión; la copia la manda EnvioImpresora (app/impresora), que el .ino lleva y cuyo
//   paso se cuenta con envio();
// - parar() en cualquier momento suelta y acaba en Parado;
// - al acabar (bien, parado o con fallo), Soltar (desconectar, parar la búsqueda, soltar los
//   búferes) y Cerrando, hasta que el central quede libre o pasen TRABAJO_CERRAR_MS. El resultado
//   (fin(), fallo()) ya vale desde que se suelta; ocupado() sigue hasta Quieta: mientras, ni se
//   anuncia ni duerme;
// - imprimir() o buscar() durante Cerrando se guardan y empiezan al quedar Quieta (tocar REPETIR
//   justo tras un fallo).
// Las restas de tiempo son sin signo: vale cuando millis() da la vuelta.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "impresora.h"

// Los plazos (los de la prueba de la fase 2, probados en la X6h-197A).
constexpr uint32_t TRABAJO_BUSCAR_S = 5;             // buscar la impresora
constexpr uint32_t TRABAJO_WEB_MS = 3000;            // que la web se desenlace y no se anuncie
constexpr uint32_t TRABAJO_CONECTAR_MS = 6000;       // que conteste (plazo de NimBLE)
constexpr uint32_t TRABAJO_GATT_MS = 4000;           // de conectada a lista
constexpr uint32_t TRABAJO_CERRAR_MS = 2000;         // que caiga el enlace al soltar
// Red de seguridad sobre los plazos de hw/ble_central: si no avisa en este margen, se rinde aquí.
constexpr uint32_t TRABAJO_MARGEN_MS = 2000;
constexpr uint8_t TRABAJO_COPIAS_MAX = 9;            // las que se eligen con la rueda

enum class TipoTrabajo : uint8_t { Imprimir, Buscar };

enum class FaseTrabajo : uint8_t {
  Quieta,      // sin trabajo (o ya cerrado: fin() dice cómo acabó el último)
  Preparando,  // cortando la web y arrancando la pila
  Buscando,
  Conectando,
  Enviando,    // armando y mandando las copias
  Cerrando,    // soltada: esperando a que caiga el enlace
};

enum class FinTrabajo : uint8_t { Ninguno, Hecho, Parado, Fallo };

enum class FalloTrabajo : uint8_t {
  Ninguno,
  NoEncontrada,  // la búsqueda no ve ninguna o la recordada no contesta
  SinPapel,      // el estado dice sin papel
  Cortada,       // se cortó el enlace (o falló una escritura) a mitad
  SinSeguir,     // pidió parar y no dijo seguir a tiempo
  Directo,       // el directo va por BLE: no se imprime
  Memoria,       // sin PSRAM para la imagen, o la pila BLE no arranca
  Ilegible,      // el scroll no se lee, tiene el CRC mal o no da sus filas
  WebConectada,  // la web no suelta el BLE en TRABAJO_WEB_MS
};
const char *trabajo_fallo_nombre(FalloTrabajo f);

// El fallo de un envío (app/impresora) visto como fallo del trabajo.
FalloTrabajo trabajo_fallo_de(MotivoImpresora m);

enum class AccionTrabajo : uint8_t {
  Nada,
  CortarWeb,     // desenlazar la web (ble_desconectar, ble_vaciar); deja de anunciarse sola
  IniciarPila,   // ble_pila_iniciar() y, enseguida, pila(ok)
  Buscar,        // empezar a buscar TRABAJO_BUSCAR_S; al acabar, busqueda()
  Recordar,      // guardar la encontrada (app/impresora_recordada, clave "impresora")
  Conectar,      // a la recordada (o la recién encontrada); al quedar lista o fallar, conectada()
  Armar,         // la secuencia de la imagen en la PSRAM; luego armada()
  EmpezarCopia,  // EnvioImpresora::empezar() con la secuencia ya armada; luego envio() cada vuelta
  Soltar,        // desconectar, parar la búsqueda y soltar los búferes
};
const char *trabajo_accion_nombre(AccionTrabajo a);

class TrabajoImpresion {
public:
  // Imprimir copias veces (de 1 a TRABAJO_COPIAS_MAX; fuera, se ajusta). recordada: hay una
  // impresora recordada (se conecta sin buscar). directo: el directo va por BLE. false si ya hay un
  // trabajo en marcha (salvo en Cerrando, que lo deja pendiente).
  bool imprimir(uint8_t copias, bool recordada, bool directo, uint32_t ahora);
  // Buscar una impresora y recordarla, sin imprimir.
  bool buscar(bool directo, uint32_t ahora);
  // Parar (mantener en IMPRIMIENDO): suelta y acaba en Parado. Quieta, nada; en Cerrando, anula
  // el pendiente.
  void parar();

  // En cada vuelta: la acción que toca (como mucho una). web_suelta: la web no está enlazada ni se
  // anuncia; central_ocupada: hw/ble_central aún no está libre (para Cerrando).
  AccionTrabajo tic(bool web_suelta, bool central_ocupada, uint32_t ahora);

  // Lo que pasó al hacer la acción.
  void pila(bool ok);                  // tras IniciarPila
  void busqueda(bool encontrada);      // la búsqueda acabó (encontró una o pasó el tiempo)
  void conectada(bool ok);             // lista (con AE01 y AE02) o no conecta
  void armada(FalloTrabajo f);         // Ninguno: armada; Memoria o Ilegible: no
  // El paso de EnvioImpresora en esta vuelta (Esperar y Escribir solo mueven el progreso; Hecho
  // acaba la copia; Error acaba el trabajo) y sus cuentas.
  void envio(const PasoImpresora &p, size_t enviados, size_t total);

  FaseTrabajo fase() const { return fase_; }
  TipoTrabajo tipo() const { return tipo_; }
  // En marcha o cerrando (o con uno pendiente): ni anunciarse ni dormir.
  bool ocupado() const { return fase_ != FaseTrabajo::Quieta || pendiente_; }
  // Un trabajo de imprimir en marcha (o pendiente) mantiene la pantalla encendida: IMPRIMIENDO se
  // ve entero aunque las copias pasen del tiempo de atenuar. Buscar no (dura TRABAJO_BUSCAR_S).
  bool mantiene_luz() const {
    if (!ocupado()) return false;
    return pendiente_ ? p_tipo_ == TipoTrabajo::Imprimir : tipo_ == TipoTrabajo::Imprimir;
  }
  // Hay uno pedido durante Cerrando, que empezará al quedar Quieta, y de qué tipo: mientras, fin()
  // y fallo() aún son los del anterior.
  bool pendiente() const { return pendiente_; }
  TipoTrabajo tipo_pendiente() const { return p_tipo_; }
  // Cómo acabó (Ninguno mientras sigue).
  FinTrabajo fin() const { return fin_; }
  FalloTrabajo fallo() const { return fallo_; }
  uint8_t copias() const { return copias_; }
  // La copia que se manda ahora, de 1 a copias() («2 DE 3»).
  uint8_t copia() const { return hechas_ < copias_ ? (uint8_t)(hechas_ + 1) : copias_; }
  uint8_t hechas() const { return hechas_; }
  // De 0 a 1: las copias hechas más lo mandado de la actual.
  float progreso() const;

private:
  void empezar(TipoTrabajo t, uint8_t copias, bool recordada, bool directo, uint32_t ahora);
  void terminar(FinTrabajo f, FalloTrabajo motivo, AccionTrabajo antes = AccionTrabajo::Nada);
  void poner(AccionTrabajo a);

  static constexpr int COLA = 3;
  AccionTrabajo cola_[COLA] = {};
  uint8_t n_cola_ = 0;

  FaseTrabajo fase_ = FaseTrabajo::Quieta;
  TipoTrabajo tipo_ = TipoTrabajo::Imprimir;
  FinTrabajo fin_ = FinTrabajo::Ninguno;
  FalloTrabajo fallo_ = FalloTrabajo::Ninguno;
  uint32_t desde_ = 0;          // cuándo empezó la fase (o la acción que la arrancó)
  bool recordada_ = false;
  bool pila_pedida_ = false;
  uint8_t copias_ = 1;
  uint8_t hechas_ = 0;
  size_t enviados_ = 0;
  size_t total_ = 0;

  // Lo pedido durante Cerrando.
  bool pendiente_ = false;
  TipoTrabajo p_tipo_ = TipoTrabajo::Imprimir;
  uint8_t p_copias_ = 1;
  bool p_recordada_ = false;
  bool p_directo_ = false;
};
