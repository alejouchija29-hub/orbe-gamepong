// vista_ruleta.h — Cómo se ve QUIÉN EMPIEZA (paso 56; fichas en el aro desde el 74.7): una ficha
// redonda por jugador con su "Jn" o su nombre, la luz y el tramo del anillo del indicado y el
// disco del centro con "?" o con el elegido (rótulo, nombre y "T1"), más las rayas del destello.
// Qué se pinta y de qué color lo decide ui/pagina_ruleta (y dónde, ui/ruleta), sin LVGL; la vista
// solo lo copia a sus objetos.
// Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace receptor_tactil, y
// qué se ha tocado lo decide el gestor con ruleta_toque()). Como vista_mesa.h, la cabecera no
// incluye <lvgl.h>.

#pragma once

#include "pagina_ruleta.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6

class VistaRuleta {
public:
  // Crea su pantalla y los objetos de los 4 jugadores (JUGADORES_MAX), sin mostrarla (ver
  // cargar()). Llamar tras lvgl_puerto_iniciar(). false si LVGL no tiene memoria.
  bool iniciar();

  // Pinta p con los colores de t, tocando solo lo que haya cambiado desde lo último que pintó
  // (con otro número de jugadores u otro tema, todo). En cada paso del giro cambian dos fichas,
  // sus nombres, la luz y el tramo. t debe vivir mientras exista la vista.
  void mostrar(const PaginaRuleta &p, const Tema &t);

  // La pantalla de LVGL (nullptr si iniciar() no pudo crearla), para ReceptorTactil.
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Hace de ella la que se ve (en el siguiente lvgl_puerto_atender()).
  void cargar();

private:
  // Coloca las fichas de n jugadores (y oculta las que sobran) y las rayas.
  void colocar(const PaginaRuleta &p);

  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *luz_ = nullptr;
  _lv_obj_t *fichas_[JUGADORES_MAX] = {};
  _lv_obj_t *rotulos_[JUGADORES_MAX] = {};
  _lv_obj_t *tramo_ = nullptr;
  _lv_obj_t *disco_ = nullptr;
  _lv_obj_t *pregunta_ = nullptr;
  _lv_obj_t *disco_rotulo_ = nullptr;
  _lv_obj_t *disco_nombre_ = nullptr;
  _lv_obj_t *disco_turno_ = nullptr;
  _lv_obj_t *rayas_[RULETA_RAYAS] = {};

  // Lo último que se pintó, para comparar (pintado_ false: aún nada, todo la primera vez).
  PaginaRuleta mostrada_;
  ColoresRuleta colores_{};
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
