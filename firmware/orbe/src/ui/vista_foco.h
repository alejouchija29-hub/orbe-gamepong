// vista_foco.h — Cómo se ve FOCO (paso 69.6): la franja del de arriba (su fondo, el aro de arriba,
// su nombre, su número y el rótulo) y, debajo, sobre negro, una tarjeta por cada uno de los
// demás, con la flecha hacia la víctima elegida, las cápsulas del cambio y el botón del menú
// radial. Qué se pinta lo decide ui/pagina_foco (PaginaFoco y colores_foco) y dónde, ui/mesa
// (mesa_tarjeta, MESA_FOCO_*), sin LVGL; la vista solo lo copia.
// Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace receptor_tactil). La
// cabecera no incluye <lvgl.h>.

#pragma once

#include "vista_marcas.h"

#include "pagina_foco.h"
#include "tema.h"
#include "vista_boton.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaFoco {
public:
  // Crea su pantalla y sus objetos (las 3 tarjetas de JUGADORES_MAX - 1), sin mostrarla todavía.
  // Llamar tras lvgl_puerto_iniciar(). false si LVGL no tiene memoria.
  bool iniciar();
  // Paso 70.8: crea las imágenes de las marcas (las que puede llevar un jugador del juego activo).
  // Una vez, en setup(), tras iniciar(). Sin llamarla, sin marcas.
  bool preparar_marcas(int por_jugador);

  // Pinta p con los colores de t, tocando solo lo que haya cambiado desde lo último (con otro
  // tema, todo). t debe vivir mientras exista la vista: se guarda su dirección para comparar.
  void mostrar(const PaginaFoco &p, const Tema &t);

  // Su pantalla (nullptr si iniciar() no pudo crearla), para ReceptorTactil::escuchar() y la
  // VistaArrastre de FOCO.
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Hace de ella la que se ve (en el siguiente lvgl_puerto_atender()).
  void cargar();

private:
  // La tarjeta k (su caja, sus textos y sus colores), solo lo que cambie (o todo).
  void mostrar_tarjeta(int k, const PaginaFoco &p, const ColoresFoco &c, bool todo);
  void mostrar_capsulas(const PaginaFoco &p, const Tema &t, bool todo);

  struct Tarjeta {
    _lv_obj_t *caja = nullptr;     // lv_obj con radio y, la elegida, borde blanco
    _lv_obj_t *nombre = nullptr;   // la 14
    _lv_obj_t *numero = nullptr;   // la 24 o, la elegida, la 32
  };

  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *franja_ = nullptr;   // el fondo del de arriba, de -180 a MESA_FRANJA_ABAJO
  _lv_obj_t *aro_ = nullptr;      // lv_arc: el tramo de arriba (MAIN) y lo lleno (INDICATOR)
  _lv_obj_t *nombre_ = nullptr;   // la 24
  _lv_obj_t *numero_ = nullptr;   // montserrat_foco_96
  _lv_obj_t *pie_ = nullptr;      // la 24
  _lv_obj_t *flecha_ = nullptr;   // lv_line, hacia la elegida
  _lv_obj_t *capsulas_[CAPSULAS_CAMBIO_MAX] = {};
  Tarjeta tarjetas_[JUGADORES_MAX - 1];
  VistaMarcas marcas_;                          // paso 70.8: las del de arriba
  VistaMarcas marcas_tarjeta_[JUGADORES_MAX - 1];   //   y la primera de cada tarjeta
  VistaBoton boton_;              // el botón de abajo (paso 57): abre el menú radial
  // Lo último que se ha pintado, con qué colores y con qué tema (hasta el primer mostrar(), nada).
  PaginaFoco mostrada_ = {};
  ColoresFoco colores_ = {};
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
