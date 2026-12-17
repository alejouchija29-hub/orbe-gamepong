// vista_historial.h — Cómo se ve la pantalla HISTORIAL (paso 60): el título arriba, cinco filas
// (ui/pagina_historial: la columna del turno o el tiempo, el círculo del jugador, el cambio y el
// detalle), la marca de la elegida (una píldora en el fondo y el acento de su jugador), el pie
// ("12 / 87") y la barrita de posición a la derecha. Pinta lo que diga la PaginaHistorial, con
// los colores del Tema y los de la paleta de la partida; no sabe de eventos.
// Su propia pantalla de LVGL, creada una vez en setup() (unos 40 objetos), sin nada clicable:
// el dedo llega a la pantalla, donde escucha receptor_tactil. La cabecera no incluye <lvgl.h>.

#pragma once

#include "pagina_historial.h"
#include "tema.h"

struct _lv_obj_t;

class VistaHistorial {
public:
  bool iniciar();
  void mostrar(const PaginaHistorial &p, const Tema &t);
  void cargar();
  _lv_obj_t *pantalla() const { return pantalla_; }

private:
  struct Fila {
    _lv_obj_t *izq = nullptr;
    _lv_obj_t *circulo = nullptr;
    _lv_obj_t *circulo_texto = nullptr;
    _lv_obj_t *numero = nullptr;
    _lv_obj_t *trozo[HISTORIAL_TROZOS] = {};
  };
  void mostrar_fila(int k, const FilaHistorial &f, const Tema &t, bool todo);

  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *titulo_ = nullptr;
  _lv_obj_t *pie_ = nullptr;
  _lv_obj_t *marca_ = nullptr;
  _lv_obj_t *barra_ = nullptr;
  _lv_obj_t *barra_tramo_ = nullptr;
  Fila filas_[HISTORIAL_FILAS];
  PaginaHistorial mostrada_;
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
