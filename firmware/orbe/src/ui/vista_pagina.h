// vista_pagina.h — Cómo se ve una página de menú a pantalla completa (pagina_menu.h):
// el fondo y un anillo abierto abajo del color de su sección, un icono grande, el
// rótulo, un detalle debajo (un subtítulo, en grande y en el acento el valor de un
// ajuste, una barra de niveles: el BRILLO, los círculos de JUGADORES; en JUGADOR n, la
// fila de la paleta bajo el valor; o las casillas de la recreativa, paso 62) y, a la derecha,
// la columna de puntos. Es
// el rediseño de los menús del paso 18: la usan todos (el principal, HERRAMIENTAS,
// FORMATO, DISPOSITIVO, la pausa, el fin de la partida, este en los colores del
// ganador, las preguntas de FORMATO › JUEGO y la de Bluetooth, con el anillo de plazo).
// Pinta lo que diga la PaginaMenu que recibe, con los colores del Tema; no sabe de qué
// menú es. Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace
// receptor_tactil). Como vista_foco.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include "menu.h"
#include "grafica_partida.h"
#include "pagina_menu.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaPagina {
public:
  // Crea su propia pantalla de LVGL y sus objetos, sin mostrarla todavía (ver cargar()).
  // Llamar tras lvgl_puerto_iniciar(). Devuelve false si LVGL no puede crearlos (sin
  // memoria).
  bool iniciar();

  // Pinta p con los colores de t. Solo toca lo que haya cambiado desde lo último que
  // pintó (el fondo y el anillo si cambia la sección, el icono, los textos, los puntos);
  // LVGL lo repinta en el siguiente lvgl_puerto_atender(). t debe vivir mientras exista
  // la vista (tema_oscuro() vive siempre): se guarda su dirección para comparar.
  void mostrar(const PaginaMenu &p, const Tema &t);

  // La pantalla de LVGL de las páginas (nullptr si iniciar() no pudo crearla), para que
  // el .ino la pase a ReceptorTactil::escuchar().
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Mueve el tramo que gira (CAMBIANDO, PaginaMenu::giro) a donde toca ms milisegundos
  // después de empezar a girar (pagina_giro_inicio()). Sin giro en la página que se ve,
  // no hace nada. Desde loop(), en cada vuelta: no es una lv_anim, así que no hay nada
  // que borrar al cambiar de pantalla (en CAMBIANDO no se cambia: se reinicia).
  void girar(uint32_t ms);

  // El anillo como plazo (la pregunta de Bluetooth, PaginaMenu::plazo): deja en el acento los
  // grados que tocan a restante (0..1, lo que queda del plazo: EnlaceBle::fraccion_restante()) con
  // pagina_plazo_grados(); el resto, atenuado. Sin plazo en la página que se ve, no hace nada.
  // Desde loop(), en cada vuelta: solo toca el arco si cambia un grado (uno cada 100 ms).
  void plazo(float restante);

  // La mini gráfica de RESULTADO (paso 60.9): la pinta si la página que se ve la lleva
  // (PaginaMenu::grafica) y g la tiene; si no, la oculta. Tras mostrar().
  void mostrar_grafica(const GraficaPartida &g, const Tema &t);

  // Hace de la pantalla de las páginas la que se ve (si ya lo es, no hace nada). Se ve
  // en el siguiente lvgl_puerto_atender() (o lvgl_puerto_refrescar_ya()).
  void cargar();
  // Enseña u oculta el distintivo discreto de marca (solo en menú principal).
  void poner_marca(bool visible);

private:
  // Pinta los colores de la página (pagina_colores(): fondo, anillo, icono y valor) y,
  // con todo, los de los textos; mostrar() la llama al cambiar de sección, de jugador o
  // de tema.
  void mostrar_colores(const PaginaMenu &p, const Tema &t, bool todo);
  void mostrar_puntos(int opciones, int seleccion, const Tema &t);
  // La barra de niveles: visible solo si p es un Nivel.
  void mostrar_nivel(const PaginaMenu &p, const Tema &t);
  // Los círculos de COLORES: visibles solo si p es de Circulos (los p.circulos primeros).
  void mostrar_circulos(const PaginaMenu &p, const Tema &t);
  // La fila de la paleta (COLOR de cada jugador): visible solo si p.paleta.
  void mostrar_paleta(const PaginaMenu &p, const Tema &t);
  // La ficha del jugador (paso 64), en el hueco del icono.
  void mostrar_ficha(const PaginaMenu &p, const Tema &t);
  // La recreativa (paso 62): las casillas, la barra de la activa y OK, visibles solo si p es de
  // Casillas.
  void mostrar_casillas(const PaginaMenu &p, const Tema &t);
  // Las flechas ‹ › del valor (paso 53.5): visibles si p las lleva, en su acento, a la
  // altura de su detalle (pagina_rueda_y()) y a 16 px de su texto (pagina_rueda_x()),
  // opacas o atenuadas.
  void mostrar_flechas(const PaginaMenu &p, const Tema &t);
  // La pista "gira el borde" (paso 53.7): visible si p.pista, en su acento.
  void mostrar_pista(const PaginaMenu &p, const Tema &t);
  // Pone el icono, el rótulo y el detalle a su altura: subidos PAGINA_DOS_LINEAS_SUBIR
  // si p lleva dos líneas de subtítulo, en su sitio si no.
  void colocar(const PaginaMenu &p);

  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *anillo_ = nullptr;
  _lv_obj_t *giro_ = nullptr;      // el tramo que gira (CAMBIANDO), sobre el anillo
  int giro_inicio_ = -1;           // dónde está (grados de LVGL; -1: aún sin poner)
  _lv_obj_t *icono_ = nullptr;
  _lv_obj_t *marca_menu_ = nullptr;
  _lv_obj_t *rotulo_ = nullptr;
  _lv_obj_t *detalle_ = nullptr;   // subtítulo (Montserrat 24)
  _lv_obj_t *detalle2_ = nullptr;  // su segunda línea (SIN JUEGOS: PaginaMenu::texto2)
  _lv_obj_t *valor_ = nullptr;     // valor de un ajuste (Montserrat 40, en el acento)
  _lv_obj_t *nombre_ = nullptr;    // nombre de un juego (Montserrat 24, en el acento;
                                   // DetallePagina::Nombre, pasos 48.7 y 48.8)
  // Una Pregunta (pasos 48.9 y 48.10): el nombre del juego (Montserrat 24, en el color
  // del texto) y el aviso (Montserrat 14, semitransparente). La respuesta va en valor_,
  // más abajo que la de un ajuste.
  _lv_obj_t *pregunta_ = nullptr;
  _lv_obj_t *aviso_ = nullptr;
  // La pregunta de Bluetooth (DetallePagina::Conectar, rediseño «C2»): el subtítulo (Montserrat 20,
  // semitransparente), TOCA PARA (20), la acción (32, en el acento) y MANTÉN: NO (20,
  // semitransparente). El plazo, en el indicador de anillo_; plazo_grados_, lo pintado (-1: nada).
  _lv_obj_t *conectar_subtitulo_ = nullptr;
  _lv_obj_t *conectar_toca_ = nullptr;
  _lv_obj_t *conectar_accion_ = nullptr;
  _lv_obj_t *conectar_mantener_ = nullptr;
  int plazo_grados_ = -1;
  // Se crean todos en iniciar() y se ocultan los que sobran.
  _lv_obj_t *segmentos_[PAGINA_NIVELES_MAX] = {};   // la barra de niveles
  _lv_obj_t *circulos_[JUGADORES_MAX] = {};         // COLORES, cada uno con "Jn" dentro
  _lv_obj_t *paleta_[CONFIG_COLORES] = {};          // la fila de la paleta (COLOR de cada jugador)
  _lv_obj_t *ficha_ = nullptr;   // la ficha del jugador (paso 64), con su inicial dentro
  // La recreativa (paso 62): una etiqueta por casilla (Montserrat 32), la barra bajo la activa
  // y OK (Montserrat 24).
  _lv_obj_t *casillas_[NOMBRE_LETRAS_MAX] = {};
  _lv_obj_t *barra_ = nullptr;
  _lv_obj_t *ok_ = nullptr;
  _lv_obj_t *flechas_[2] = {};   // las del valor (paso 53.5): la de restar y la de sumar
  int32_t flechas_x_ = -1;       // dónde están: el centro x de la de sumar (-1: sin poner)
  _lv_obj_t *pista_ = nullptr;           // el arco "gira el borde" (paso 53.7)
  _lv_obj_t *pista_puntas_[2] = {};      // y sus dos puntas de flecha (lv_line)
  // La mini gráfica de RESULTADO (paso 60.9): la corona pequeña (40 px, la del menú radial),
  // una lv_line por jugador, la base y el pie.
  _lv_obj_t *icono_chico_ = nullptr;
  _lv_obj_t *lineas_[JUGADORES_MAX] = {};
  _lv_obj_t *base_ = nullptr;
  _lv_obj_t *pie_grafica_ = nullptr;
  GraficaPartida grafica_;
  bool grafica_pintada_ = false;
  _lv_obj_t *puntos_[MENU_OPCIONES_MAX] = {};
  // Lo último que se ha pintado, y con qué tema. Hasta el primer mostrar() no hay nada
  // (pintado_ false): esa vez se pinta todo.
  PaginaMenu mostrada_ = {};
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
};
