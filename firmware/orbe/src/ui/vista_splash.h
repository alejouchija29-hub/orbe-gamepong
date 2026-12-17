// vista_splash.h — Pantalla breve de arranque con el logotipo de la tienda.
// Sin <lvgl.h>: solo punteros opacos, igual que el resto de vistas de ui/.

#pragma once

struct _lv_obj_t;
struct Tema;

class VistaSplash {
public:
  bool iniciar();
  void cargar();
  void mostrar(const Tema &tema);
  _lv_obj_t *pantalla() const { return pantalla_; }

private:
  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *logo_ = nullptr;
  _lv_obj_t *subtitulo_ = nullptr;
};
