// vista_tirada.h — Cómo se ve una pantalla de tirada (herramientas.h), DADO o MONEDA:
// arriba qué se tira ("D20", "3D6" o "MONEDA"), en el centro lo que ha salido (en DADO
// la silueta del dado con el número dentro, con la columna de puntos a la derecha; con varios
// dados a la vez (paso 74), sus contornos en una fila, cada uno con su número, y debajo el
// total; en MONEDA la moneda, con la corona o el escudo con la cruz) y debajo, en DADO las
// últimas tiradas (o, sin ninguna, qué hacer) y en MONEDA el lado que ha salido con sus 6
// últimas en fichas. Desde el paso 19 va en el estilo de los menús, con los colores de la
// sección HERRAMIENTAS (coral): su fondo y, en su acento, el anillo, el dado y la
// moneda (sin tirar, mientras gira y con el resultado). Sin icono.
// Pinta lo que diga el TextosTirada que recibe (es_moneda dice qué dibujar): qué texto
// va en cada sitio lo decide herramientas, no la vista; los colores, el Tema. Una sola
// vista para las dos ahorra la memoria de LVGL de otra pantalla.
// Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace
// receptor_tactil). Como vista_foco.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include "herramientas.h"
#include "pose_tirada.h"
#include "tema.h"
#include "ultimas_tiradas.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaTirada {
public:
  // Crea su propia pantalla de LVGL y sus objetos, sin mostrarla todavía (ver cargar()).
  // Llamar tras lvgl_puerto_iniciar(). Devuelve false si LVGL no puede crearlos (sin
  // memoria).
  bool iniciar();

  // Pinta t con los colores de tema. Solo cambia las etiquetas, la moneda y los puntos
  // que hayan cambiado (al pasar de dado a moneda o al revés, o con otro tema, todo);
  // LVGL lo repinta en el siguiente lvgl_puerto_atender(). tema debe vivir mientras
  // exista la vista (tema_oscuro() vive siempre): se guarda su dirección para comparar.
  void mostrar(const TextosTirada &t, const Tema &tema);

  // Pone la moneda o el dado (según el último mostrar()) en la pose p (pose_tirada.h):
  // de la moneda, su cara, lo estrecha que se ve al girar y cuánto ha saltado; del
  // dado, en qué muesca de su giro va; de los dos, el cometa y el destello del anillo.
  // Siempre después de mostrar(), que no pone ni la cara de la moneda ni la silueta del
  // dado: las pone esta. Solo cambia lo que sea distinto de la última pose pintada (todo
  // tras un mostrar() que lo haya repintado todo).
  void mostrar_pose(const PoseTirada &p, const Tema &tema);

  // La pantalla de LVGL de la tirada (nullptr si iniciar() no pudo crearla), para que
  // el .ino la pase a ReceptorTactil::escuchar().
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Hace de la pantalla de la tirada la que se ve (si ya lo es, no hace nada). Se ve en
  // el siguiente lvgl_puerto_atender() (o lvgl_puerto_refrescar_ya()).
  void cargar();

private:
  _lv_obj_t *pantalla_ = nullptr;
  _lv_obj_t *anillo_ = nullptr;
  _lv_obj_t *marca_agua_ = nullptr;
  _lv_obj_t *titulo_ = nullptr;
  _lv_obj_t *resultado_ = nullptr;
  // La silueta del dado (debajo de resultado_). Solo se ve con el dado.
  _lv_obj_t *dado_ = nullptr;
  _lv_obj_t *pie_ = nullptr;
  // La moneda: la imagen de una de sus caras. Solo se ve con la moneda; con el dado se
  // ve resultado_.
  _lv_obj_t *moneda_ = nullptr;
  // Varios dados a la vez (paso 74.4): el contorno y el número de cada uno, el total con su
  // "TOTAL" y las cajas del pie de las últimas del dado. Solo se ven con 2 o más dados (el pie,
  // con cualquiera); con uno, el de siempre (dado_ y resultado_).
  _lv_obj_t *lineas_[DADOS_MAX] = {};
  _lv_obj_t *numeros_[DADOS_MAX] = {};
  _lv_obj_t *total_ = nullptr;
  _lv_obj_t *total_rotulo_ = nullptr;
  _lv_obj_t *ultimas_[ULTIMAS_DADO] = {};
  // Las últimas de la moneda, una ficha redonda cada una (paso 74.5).
  _lv_obj_t *fichas_[ULTIMAS_MAX] = {};
  // Un punto por tipo de dado; se crean todos en iniciar() (con la moneda, que trae una
  // sola opción, se ocultan).
  _lv_obj_t *puntos_[DADO_TIPOS] = {};
  // Lo último que se ha pintado, y con qué tema. Hasta el primer mostrar() no hay nada
  // (pintado_ false): esa vez se pinta todo.
  TextosTirada mostrados_ = {};
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
  // La última pose pintada; con pose_pintada_ false, la próxima se pinta entera.
  PoseTirada pose_ = {};
  bool pose_pintada_ = false;
  // El dado cuya silueta se ha pintado: al cambiarlo con la rueda, otro fotograma.
  TipoDado dado_pintado_ = DADO_POR_DEFECTO;
};
