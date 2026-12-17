// receptor_tactil.cpp — Callbacks de LVGL que solo apuntan qué ha hecho el dedo.
// Todos corren dentro de lvgl_puerto_atender(), es decir, en loop(): no hace falta
// proteger la cola de otra tarea ni de una interrupción.

#include "receptor_tactil.h"

#include <lvgl.h>

// Deslizar en horizontal funciona como pasar página: el dedo hacia la izquierda trae
// al jugador siguiente (Derecha) y hacia la derecha, al anterior (Izquierda).
// En vertical, como una lista del móvil: el dedo hacia arriba trae el contador
// siguiente (Abajo) y hacia abajo, el anterior (Arriba).
// Si alguno resulta raro, basta con poner su constante a false para que la rejilla
// siga al dedo en ese eje.
static constexpr bool RECEPTOR_TACTIL_HORIZONTAL_INVERTIDO = true;
static constexpr bool RECEPTOR_TACTIL_VERTICAL_INVERTIDO = true;

// Dirección de la rejilla según hacia dónde va el dedo (un LV_DIR_* de LVGL), con los
// ejes invertidos o no según las constantes de arriba.
static Direccion s_direccion(lv_dir_t dedo) {
  const Direccion izquierda = RECEPTOR_TACTIL_HORIZONTAL_INVERTIDO ? Direccion::Derecha
                                                                    : Direccion::Izquierda;
  const Direccion derecha = RECEPTOR_TACTIL_HORIZONTAL_INVERTIDO ? Direccion::Izquierda
                                                                  : Direccion::Derecha;
  const Direccion arriba = RECEPTOR_TACTIL_VERTICAL_INVERTIDO ? Direccion::Abajo
                                                              : Direccion::Arriba;
  const Direccion abajo = RECEPTOR_TACTIL_VERTICAL_INVERTIDO ? Direccion::Arriba
                                                             : Direccion::Abajo;
  switch (dedo) {
    case LV_DIR_TOP: return arriba;
    case LV_DIR_BOTTOM: return abajo;
    case LV_DIR_LEFT: return izquierda;
    case LV_DIR_RIGHT: return derecha;
    default: return Direccion::Abajo;   // LVGL siempre da una de las cuatro
  }
}

void ReceptorTactil::escuchar(lv_obj_t *pantalla) {
  if (pantalla == nullptr) return;
  // La pantalla cubre todo el panel y es clicable; los label no lo son, así que un
  // toque sobre el número o el rótulo también le llega a ella.
  lv_obj_add_event_cb(pantalla, al_deslizar, LV_EVENT_GESTURE, this);
  lv_obj_add_event_cb(pantalla, al_tocar, LV_EVENT_SHORT_CLICKED, this);
  lv_obj_add_event_cb(pantalla, al_pulsar_largo, LV_EVENT_LONG_PRESSED, this);
  // El dedo apoyado (paso 53.8). LVGL manda, de un mismo toque: PRESSED al apoyarlo,
  // PRESSING en cada lectura con él apoyado, LONG_PRESSED si pasa el tiempo de la larga
  // y, al levantarlo, RELEASED y luego SHORT_CLICKED (si no hubo larga); con
  // lv_indev_wait_release() (tras un gesto o una larga), ya solo PRESS_LOST al levantarlo
  // (lv_indev.c, indev_proc_press() e indev_proc_release()).
  lv_obj_add_event_cb(pantalla, al_apoyar, LV_EVENT_PRESSED, this);
  lv_obj_add_event_cb(pantalla, al_mover, LV_EVENT_PRESSING, this);
  lv_obj_add_event_cb(pantalla, al_soltar, LV_EVENT_RELEASED, this);
  lv_obj_add_event_cb(pantalla, al_soltar, LV_EVENT_PRESS_LOST, this);
}

int ReceptorTactil::anillo() const {
  return pulsacion_.anillo(lv_tick_get());
}

bool ReceptorTactil::tomar_descarte(Descarte &d, uint32_t &ms) {
  if (descarte_ == Descarte::Ninguno) return false;
  d = descarte_;
  ms = descarte_ms_;
  descarte_ = Descarte::Ninguno;
  return true;
}

// El punto del dedo respecto al centro de la pantalla (+x a la derecha, +y hacia abajo), como
// lo lleva Entrada. El centro sale de la resolución del display del táctil, para no repetir
// aquí el tamaño de la pantalla (que vive en hw/). Para Pulsacion solo cuenta cuánto se mueve:
// le da igual el origen.
static bool s_relativo(int &x, int &y) {
  lv_indev_t *indev = lv_indev_active();
  if (indev == nullptr) return false;
  lv_point_t punto;
  lv_indev_get_point(indev, &punto);
  lv_display_t *display = lv_indev_get_display(indev);
  if (display == nullptr) display = lv_display_get_default();   // pasarle NULL está obsoleto
  x = punto.x - lv_display_get_horizontal_resolution(display) / 2;
  y = punto.y - lv_display_get_vertical_resolution(display) / 2;
  return true;
}

void ReceptorTactil::al_apoyar(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  int x = 0, y = 0;
  s_relativo(x, y);
  receptor->pulsacion_.apoyar(lv_tick_get(), x, y);
  receptor->arrastrando_ = false;   // por si se perdió el soltar de la anterior
}

void ReceptorTactil::seguir(int x, int y) {
  const bool empieza = pulsacion_.mover(x, y);
  if (arrastrando_) {
    arrastre_muestras_++;
    if (x != arrastre_x_ || y != arrastre_y_) encolar_mueve(x, y);
    return;
  }
  if (!empieza || !arrastre_permitido_) return;
  // Paso 58: el dedo acaba de pasar a arrastrado donde se puede apuntar.
  Entrada entrada{TipoEntrada::Arrastre};
  entrada.fase = FaseArrastre::Empieza;
  entrada.x0 = pulsacion_.x0();
  entrada.y0 = pulsacion_.y0();
  entrada.x = x;
  entrada.y = y;
  encolar(entrada);
  arrastrando_ = true;
  arrastre_muestras_ = 1;
  arrastre_x_ = x;
  arrastre_y_ = y;
}

void ReceptorTactil::encolar_mueve(int x, int y) {
  arrastre_x_ = x;
  arrastre_y_ = y;
  if (cuantas_ > 0) {
    Entrada &ultima = cola_[(primero_ + cuantas_ - 1) % RECEPTOR_TACTIL_COLA_TAM];
    if (ultima.tipo == TipoEntrada::Arrastre && ultima.fase == FaseArrastre::Mueve) {
      ultima.x = x;
      ultima.y = y;
      return;
    }
  }
  Entrada entrada{TipoEntrada::Arrastre};
  entrada.fase = FaseArrastre::Mueve;
  entrada.x = x;
  entrada.y = y;
  encolar(entrada);
}

void ReceptorTactil::al_mover(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  int x, y;
  if (s_relativo(x, y)) receptor->seguir(x, y);
}

// LVGL manda RELEASED al levantar el dedo (o PRESS_LOST tras lv_indev_wait_release()): las
// dos llegan aquí. Al soltar, lvgl_puerto le sigue dando el último punto con el dedo apoyado.
void ReceptorTactil::al_soltar(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  receptor->pulsacion_.soltar(lv_tick_get());
  if (!receptor->arrastrando_) return;
  receptor->arrastrando_ = false;
  Entrada entrada{TipoEntrada::Arrastre};
  entrada.fase = FaseArrastre::Suelta;
  entrada.x = receptor->arrastre_x_;
  entrada.y = receptor->arrastre_y_;
  s_relativo(entrada.x, entrada.y);
  // Si la cola está llena, se hace sitio quitando un Mueve del final: el Suelta no se pierde.
  if (receptor->cuantas_ == RECEPTOR_TACTIL_COLA_TAM) {
    const Entrada &ultima =
        receptor->cola_[(receptor->primero_ + receptor->cuantas_ - 1) % RECEPTOR_TACTIL_COLA_TAM];
    if (ultima.tipo == TipoEntrada::Arrastre && ultima.fase == FaseArrastre::Mueve) {
      receptor->cuantas_--;
    }
  }
  receptor->encolar(entrada);
}

void ReceptorTactil::encolar(const Entrada &e) {
  if (cuantas_ == RECEPTOR_TACTIL_COLA_TAM) return;   // llena: mejor perder la nueva
  // El hueco libre está cuantas_ posiciones después de la más antigua, dando la vuelta.
  cola_[(primero_ + cuantas_) % RECEPTOR_TACTIL_COLA_TAM] = e;
  cuantas_++;
}

bool ReceptorTactil::tomar(Entrada &e) {
  if (cuantas_ == 0) return false;
  e = cola_[primero_];
  primero_ = (primero_ + 1) % RECEPTOR_TACTIL_COLA_TAM;
  cuantas_--;
  return true;
}

// Tras el gesto esperamos a que se suelte el dedo: así ese mismo toque no acaba en un
// clic ni en una pulsación larga.
// Paso 58: con el arrastre permitido (o uno en marcha), el gesto no se encola ni corta: el
// dedo sigue (LVGL no manda otro GESTURE en esa pulsación). Si el dedo aún no había pasado a
// arrastrado (una primera lectura que salta más de 50 px), empieza aquí.
void ReceptorTactil::al_deslizar(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  lv_indev_t *indev = lv_indev_active();
  if (indev == nullptr) return;
  if (receptor->arrastre_permitido_ || receptor->arrastrando_) {
    int x, y;
    if (s_relativo(x, y) && !receptor->arrastrando_) receptor->seguir(x, y);
    receptor->pulsacion_.arrastrar();   // ni anillo ni pulsación larga
    return;
  }
  Entrada entrada{TipoEntrada::Deslizar};
  entrada.direccion = s_direccion(lv_indev_get_gesture_dir(indev));
  receptor->encolar(entrada);
  receptor->pulsacion_.arrastrar();   // ni anillo ni pulsación larga (paso 53.8)
  lv_indev_wait_release(indev);
}

// LVGL manda SHORT_CLICKED al soltar si no hubo pulsación larga. Pero también lo manda
// si el dedo se ha arrastrado un poco sin llegar a ser un gesto (un deslizamiento corto
// o lento): lv_indev_get_press_moved() dice si se movió más que el umbral de scroll
// de LVGL (LV_INDEV_DEF_SCROLL_LIMIT, 10 px en lv_conf.h), y entonces no lo contamos
// como toque.
// El toque lleva dónde ha sido, respecto al centro de la pantalla (ver entrada.h). Al
// soltar, lvgl_puerto le sigue dando a LVGL el último punto leído con el dedo apoyado,
// así que lv_indev_get_point() es donde estaba el dedo (y, sin arrastre, donde se apoyó:
// menos de 10 px de diferencia). El centro sale de la resolución del display del táctil,
// para no repetir aquí el tamaño de la pantalla (que vive en hw/).
// Paso 53.8: si el dedo ha estado apoyado PULSACION_UMBRAL_MS o más, tampoco: desde ahí se
// veía el anillo de mantener, y soltar antes de llenarlo es arrepentirse, no tocar. LVGL
// manda RELEASED (al_soltar) antes que SHORT_CLICKED: la duración ya está apuntada.
void ReceptorTactil::al_tocar(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  lv_indev_t *indev = lv_indev_active();
  if (indev == nullptr) return;
  if (lv_indev_get_press_moved(indev)) return;
  if (!receptor->pulsacion_.toque_vale()) {
    receptor->descarte_ = Descarte::ToqueLento;
    receptor->descarte_ms_ = receptor->pulsacion_.duracion();
    return;
  }
  Entrada entrada{TipoEntrada::Toque};
  s_relativo(entrada.x, entrada.y);
  receptor->encolar(entrada);
}

// También esperamos a que se suelte: LVGL ya no mandaría SHORT_CLICKED tras una
// pulsación larga, pero así tampoco manda nada más de ese toque (LONG_PRESSED_REPEAT,
// un gesto si el dedo se mueve antes de soltar…).
// Paso 53.8 (decisión 4): un dedo que se ha arrastrado (Pulsacion::mover(), más de
// PULSACION_ARRASTRE_PX desde donde se apoyó) no es una pulsación larga, aunque LVGL la
// mande: LVGL solo mira el tiempo (la pantalla no se desplaza, así que no hay scroll_obj
// que la pare), y un arrastre lento no llega a gesto. Se espera a que se suelte igual.
// Paso 58: con el arrastre permitido y el dedo arrastrado (un arrastre de más de 1 s), nada:
// ni encolar, ni descarte, ni esperar a que se suelte (el arrastre sigue).
void ReceptorTactil::al_pulsar_largo(lv_event_t *e) {
  ReceptorTactil *receptor = static_cast<ReceptorTactil *>(lv_event_get_user_data(e));
  lv_indev_t *indev = lv_indev_active();
  if (receptor->arrastrando_ ||
      (receptor->arrastre_permitido_ && !receptor->pulsacion_.larga_vale())) {
    return;
  }
  if (receptor->pulsacion_.larga_vale()) {
    receptor->encolar(Entrada{TipoEntrada::PulsacionLarga});
  } else {
    receptor->descarte_ = Descarte::LargaArrastrada;
    receptor->descarte_ms_ = 0;
  }
  if (indev != nullptr) lv_indev_wait_release(indev);
}
