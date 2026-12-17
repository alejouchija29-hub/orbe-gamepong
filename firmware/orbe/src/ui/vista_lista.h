// vista_lista.h — Cómo se ve la lista: la partida en LISTA, con una fila por jugador de
// arriba abajo y el anillo repartido en un tramo por jugador que mide el contador de la
// fila (pasos 29 y 38). Qué se pinta lo decide ui/pagina_mesa (PaginaMesa, colores_fila y
// lista_textos y, en un contador por rival, lista_textos_rivales) y dónde,
// ui/mesa (mesa_fila, mesa_tramo, mesa_tramo_hasta y sus _rival), sin LVGL;
// la vista solo lo copia a sus objetos.
// Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace
// receptor_tactil, y a quién se ha tocado lo decide el gestor con mesa_jugador_en()).
// Como vista_mesa.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include "vista_marcas.h"

#include "../app/config_partida.h"
#include "mesa.h"
#include "pagina_mesa.h"
#include "tema.h"
#include "vista_boton.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaLista {
public:
  // Crea su propia pantalla de LVGL, el título y los objetos de los 4 jugadores
  // (JUGADORES_MAX), sin mostrarla todavía (ver cargar()). Cambiar de número de
  // jugadores solo los recoloca y oculta los que sobran: no se crea ni se borra nada
  // después. Llamar tras lvgl_puerto_iniciar(). Devuelve false si LVGL no puede
  // crearlos (sin memoria).
  bool iniciar();
  // Paso 70.8: crea las imágenes de las marcas (las que puede llevar un jugador del juego activo).
  // Una vez, en setup(), tras iniciar(). Sin llamarla, sin marcas.
  bool preparar_marcas(int por_jugador);

  // Pinta p (con la disposición que traiga: se pinta como lista) con los colores de t.
  // Solo toca lo que haya cambiado desde lo último que pintó: con otro número de
  // jugadores u otro tema, todo; si no, en cada fila solo lo suyo que cambie (al girar
  // la rueda, el número y lo lleno de su tramo; al elegir a otro, la píldora y el número
  // de los dos). t debe vivir mientras exista la vista (tema_oscuro() vive siempre): se
  // guarda su dirección para comparar.
  void mostrar(const PaginaMesa &p, const Tema &t);

  // La pantalla de LVGL de la lista (nullptr si iniciar() no pudo crearla), para que el
  // .ino la pase a ReceptorTactil::escuchar().
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Hace de la pantalla de la lista la que se ve (en el siguiente lvgl_puerto_atender()).
  void cargar();

private:
  // Lo que depende solo del número de jugadores y de si hay pareja: el tamaño y el sitio de
  // cada píldora y
  // de sus textos, la fuente del número y los ángulos de cada tramo (el entero y lo
  // lleno); y oculta lo de los jugadores que no juegan.
  void colocar(int jugadores, bool pareja);
  // Las cápsulas del cambio acumulado (lista_capsulas(), paso 54): la del título y la de una
  // fila, que oculta su "Jn" (solo lo que cambie, o todo).
  void mostrar_capsulas(const PaginaMesa &p, const Tema &t, bool todo);
  // La píldora "ANA ATACA" (paso 69.4) y lo que se ve arriba: ella, el título o la cápsula del
  // título; en la pareja (paso 69.5), ella y, encima, el rótulo o la cápsula (solo lo que
  // cambie, o todo).
  void mostrar_pildora(const PaginaMesa &p, const Tema &t, bool todo);
  // Los colores, los textos y lo que se ve del hueco k: s es el jugador que tiene ahora y m, el
  // que tenía (solo lo que cambie, o todo).
  void mostrar_fila(int k, const SectorMesa &s, const SectorMesa &m, const Tema &t, bool todo);

  // Lo de cada hueco de la lista (de un jugador o, en un contador por rival, de un rival).
  struct Objetos {
    _lv_obj_t *pildora = nullptr;   // lv_obj con radio de círculo y borde (solo el elegido)
    _lv_obj_t *rotulo = nullptr;    // "Jn", Montserrat 24, a la izquierda
    _lv_obj_t *numero = nullptr;    // vidas, en la fuente de su talla, a la derecha
    _lv_obj_t *tramo = nullptr;     // lv_arc: el tramo entero (MAIN) y lo lleno (INDICATOR)
  };

  _lv_obj_t *pantalla_ = nullptr;
  VistaMarcas marcas_[JUGADORES_MAX];   // paso 70.8: las de cada fila (preparar_marcas)
  VistaBoton boton_;   // el botón de abajo (paso 57): abre el menú radial
  _lv_obj_t *titulo_ = nullptr;     // "VIDAS", Montserrat 14
  // La píldora de la cabecera (paso 69.4): "ANA ATACA", la 20 o la 14, en lugar del título.
  _lv_obj_t *pildora_ = nullptr;
  _lv_obj_t *pildora_texto_ = nullptr;
  ColoresPildora colores_pildora_ = {};
  bool titulo_oculto_ = false;      // lo que se ha puesto (para tocar solo lo que cambie)
  bool pildora_oculta_ = true;
  _lv_obj_t *cambio_ = nullptr;     // la cápsula del cambio acumulado, en su sitio (paso 38)
  _lv_obj_t *cambio_fila_ = nullptr;   // la de una fila: la de la víctima (pasos 54 y 69.4)
  Objetos filas_[JUGADORES_MAX];
  TramoMesa tramos_[JUGADORES_MAX] = {};   // los de mesa_tramo(), para mesa_tramo_hasta()
  // Lo último que se ha pintado, con qué colores y con qué tema. Hasta el primer
  // mostrar() no hay nada (pintado_ false): esa vez se pinta todo.
  PaginaMesa mostrada_ = {};
  ColoresFila colores_[JUGADORES_MAX] = {};
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
