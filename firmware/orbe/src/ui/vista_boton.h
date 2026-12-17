// vista_boton.h — El botón de abajo de LISTA y FOCO (paso 57): abre el menú radial. Un
// aro sin relleno (paso 69.9: el fondo de la pantalla se ve dentro; hasta el 69.8, un disco
// negro como el centro de la mesa), de PARTIDA_BOTON_RADIO px en (0, PARTIDA_BOTON_DY) (ui/mesa),
// con el icono de la fila a 32 px (paso 69: src/recursos/boton, derecho, de la flash) o, en la
// fase de la alerta de la batería crítica, la batería vacía, también a 32. Qué y de qué color,
// ui/centro_mesa (BotonPartida, colores_boton); aquí solo se pinta. Lo crean y lo enseñan
// vista_foco (FOCO, paso 69.6) y vista_lista (LISTA), en su pantalla,
// encima de todo; no es clicable (el toque lo decide el gestor con partida_boton_en()). La
// cabecera no incluye <lvgl.h>.
// Aquí se preparan también los descriptores del aviso del centro de la mesa (vista_mesa), que
// sigue a 26 px como los iconos del centro: vista_centro_alerta().

#pragma once

#include "centro_mesa.h"
#include "tema.h"

struct _lv_obj_t;

class VistaBoton {
public:
  // Crea el círculo y su icono en padre, ocultos. false sin memoria.
  bool crear(_lv_obj_t *padre);
  // Pinta b con los colores de t (solo lo que cambia, o todo).
  void mostrar(const BotonPartida &b, const Tema &t, bool todo);

private:
  _lv_obj_t *circulo_ = nullptr;
  _lv_obj_t *icono_ = nullptr;
  _lv_obj_t *rotulo_ = nullptr;   // paso 59.7: "Tn" (o, desde T100, "100"), en la 14, derecho
  char rotulo_texto_[FORMATO_TURNO_NUMERO_TAM] = "";
  BotonPartida mostrado_ = {};
  ColoresCentro colores_ = {};
};

// La imagen A8 de la flash del aviso del centro de la mesa (la batería vacía, 26 px, de
// src/recursos/radial), sin girar: su lv_image_dsc_t, como lo toma lv_image_set_src(). Los del
// botón (32 px) son de la vista y no salen de aquí.
const void *vista_centro_alerta();
// El icono k del botón (32 px, src/recursos/boton), como lo toma lv_image_set_src(); nullptr fuera
// de rango. Paso 70.4: lo usa también el aviso de un marcador (ui/vista_aviso).
const void *vista_boton_icono(int k);
