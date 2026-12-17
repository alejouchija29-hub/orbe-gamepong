// vista_mesa.h — Cómo se ve la mesa: la partida en FRENTE (paso 28), en MESA
// (Disposicion::Alrededor, paso 31) o en DOS Y DOS (paso 51, imágenes como MESA), con todos los jugadores a la vez, cada uno en su
// sector del círculo, con el contador de la fila (paso 38). Qué se pinta lo decide ui/pagina_mesa (PaginaMesa,
// colores_sector y, en FRENTE, mesa_textos) y dónde, ui/mesa (asientos, rectángulos y
// arcos) y, en MESA, ui/pose_mesa (cada imagen de los textos ya girados), sin LVGL; la
// vista solo lo copia a sus objetos. En FRENTE los textos son etiquetas; en MESA,
// imágenes A8 de src/recursos/mesa (girar una etiqueta al dibujar costaría demasiado).
// Pinta con LVGL en su propia pantalla; no escucha el táctil (eso lo hace
// receptor_tactil, y a quién se ha tocado lo decide el gestor con mesa_jugador_en()).
// Como vista_foco.h, la cabecera no incluye <lvgl.h>.

#pragma once

#include "../app/config_partida.h"
#include "etiquetas_mesa.h"
#include "nombres_mesa.h"
#include "iconos_centro.h"
#include "iconos_radial.h"
#include "iconos_marcas.h"
#include "marcas_mesa.h"
#include "pagina_mesa.h"
#include "pose_mesa.h"
#include "tema.h"

struct _lv_obj_t;     // lv_obj_t de LVGL 9.6 (typedef struct _lv_obj_t lv_obj_t)

class VistaMesa {
public:
  // Crea su propia pantalla de LVGL y los objetos de los 4 jugadores (JUGADORES_MAX),
  // sin mostrarla todavía (ver cargar()). Cambiar de número de jugadores solo los
  // recoloca y oculta los que sobran: no se crea ni se borra nada después. Llamar tras
  // lvgl_puerto_iniciar(). Devuelve false si LVGL no puede crearlos (sin memoria).
  bool iniciar();

  // Pinta p con los colores de t. Solo toca lo que haya cambiado desde lo último que
  // pintó: con otra disposición, otro número de jugadores u otro tema, todo; si no, en
  // cada sector solo lo suyo que cambie (al girar la rueda, el texto de un número; al
  // elegir a otro, el número, VIDAS y el arco de los dos). t debe vivir mientras exista
  // la vista (tema_oscuro() vive siempre): se guarda su dirección para comparar.
  void mostrar(const PaginaMesa &p, const Tema &t);

  // La pantalla de LVGL de la mesa (nullptr si iniciar() no pudo crearla), para que el
  // .ino la pase a ReceptorTactil::escuchar().
  _lv_obj_t *pantalla() const { return pantalla_; }

  // Hace de la pantalla de la mesa la que se ve (en el siguiente lvgl_puerto_atender()).
  void cargar();

  // Las etiquetas de MESA del juego (paso 50.3, ui/etiquetas_mesa: "VIDAS" girada hacia
  // cada jugador), que tienen que vivir mientras exista la vista. Les prepara sus
  // descriptores de imagen de LVGL (sin copiar los píxeles). Sin llamarla (o con nullptr),
  // MESA va sin etiquetas. Una vez, al arrancar, antes del primer mostrar().
  void preparar_etiquetas(const EtiquetasMesa *e);

  // Los nombres de MESA y DOS Y DOS de la partida (paso 62, ui/nombres_mesa), que tienen que vivir
  // mientras exista la vista. Como preparar_etiquetas(), pero se vuelve a llamar cada vez que el
  // .ino los regenera (al empezar una partida): repinta la mesa entera la próxima vez. Sin
  // llamarla (o con nullptr), "Jn".
  void preparar_nombres(const NombresMesa *n);

  // Los iconos del centro del juego (paso 55, ui/iconos_centro: el de cada contador, girado),
  // que tienen que vivir mientras exista la vista. Como preparar_etiquetas(): sin llamarla (o
  // con nullptr), el círculo del centro va vacío. Una vez, al arrancar, antes del primer
  // mostrar().
  void preparar_iconos(const IconosCentro *e);

  // El aviso de la batería crítica del centro (paso 57) ya girado (ui/iconos_radial). Sin
  // llamarla (o con nullptr), derecho (el de la flash) en todos los giros.
  void preparar_alerta(const IconosRadial *e);

  // Los búferes de la PSRAM con los que compone y gira "Tn" (paso 59.7) en MESA y DOS Y DOS: el
  // de trabajo (vista_mesa_rotulo_trabajo() bytes) y uno para la imagen (de
  // vista_mesa_rotulo_imagen()). Sin ellos, "Tn" derecho.
  void preparar_rotulo(uint8_t *trabajo, size_t n_trabajo, uint8_t *imagen, size_t n_imagen);

  // Las marcas de los jugadores (paso 70.7): sus iconos ya girados (ui/iconos_marcas) y cuántas
  // puede llevar cada jugador (iconos_marcas_por_jugador del juego activo). Crea ahí, una vez, las
  // lv_image que hacen falta (JUGADORES_MAX × por_jugador, nunca más de JUGADORES_MAX ×
  // MARCADORES_MAX), ocultas. Una vez, en setup(), tras iniciar(). Sin llamarla, sin marcas.
  bool preparar_marcas(const IconosMarcas *e, int por_jugador);
  // Pinta las marcas de cada jugador (m: marcas_mesa() de cada uno, y tonos[k] el tono del marcador
  // k) con los colores de t; las que sobran, ocultas. Solo lo que cambie.
  void mostrar_marcas(const MarcasJugadorMesa (&m)[JUGADORES_MAX],
                      const TonoContador (&tonos)[MARCADORES_MAX], const Tema &t);

private:
  // Lo que depende solo de la disposición y del número de jugadores: el fondo de cada
  // sector (rectángulo o cuña), las rayas, los arcos, la fuente y el sitio de los
  // textos; y oculta lo de los jugadores que no juegan.
  void colocar(Disposicion d, int jugadores);
  // Los colores, los textos y lo que se ve del sector i (solo lo que cambie, o todo).
  void mostrar_sector(int i, const SectorMesa &s, const Tema &t, bool todo);

  // Los textos de MESA y DOS Y DOS: las imágenes de pose_mesa_en(), solo las que cambien.
  void mostrar_imagenes(int i, const SectorMesa &s, const SectorMesa &m, bool todo);

  // Las cápsulas de MESA y DOS Y DOS (hasta CAPSULAS_CAMBIO_MAX, paso 54): la línea y las
  // imágenes de pose_capsula_en() de cada una, solo lo que cambie.
  void mostrar_capsulas(const PaginaMesa &p, const Tema &t, bool todo);

  // El centro de la mesa (paso 55, ui/centro_mesa): el círculo, el icono y, en la pareja, la
  // punta y la muesca; solo lo que cambie.
  void mostrar_centro(const CentroMesa &c, const Tema &t, bool todo);
  // La imagen del icono del centro (la de su contador o, con la alerta, la del aviso) en el giro
  // de índice gi, y dónde va su centro.
  const void *icono_centro(const CentroMesa &c, int gi, int &dx, int &dy) const;

  // Paso 70.7: las marcas (preparar_marcas, mostrar_marcas).
  const IconosMarcas *marcas_ = nullptr;
  int marcas_por_jugador_ = 0;
  _lv_obj_t *marcas_img_[JUGADORES_MAX][MARCADORES_MAX] = {};
  MarcaMesa marcas_vistas_[JUGADORES_MAX][MARCADORES_MAX] = {};
  bool marcas_visibles_[JUGADORES_MAX][MARCADORES_MAX] = {};
  uint32_t marcas_color_[JUGADORES_MAX][MARCADORES_MAX] = {};

  // Lo de cada jugador.
  struct Objetos {
    _lv_obj_t *fondo = nullptr;     // lv_arc: rectángulo o cuña (vista_anillo_sector_*)
    // FRENTE: etiquetas (ocultas en MESA).
    _lv_obj_t *numero = nullptr;    // vidas, en la fuente de su talla
    _lv_obj_t *rotulo = nullptr;    // "Jn", Montserrat 24
    _lv_obj_t *etiqueta = nullptr;  // "VIDAS", Montserrat 14 (el elegido y la víctima)
    _lv_obj_t *cambio = nullptr;    // el cambio acumulado, Montserrat 24 (solo el
                                    // elegido, en el sitio de "VIDAS", paso 36)
    // MESA: imágenes A8 ya giradas (ocultas en FRENTE).
    _lv_obj_t *numero_img[POSE_MESA_CIFRAS] = {};   // un glifo cada una
    _lv_obj_t *rotulo_img = nullptr;                // "Jn"
    _lv_obj_t *etiqueta_img = nullptr;              // "VIDAS" (el elegido y la víctima;
                                                    // generadas en la placa, paso 50)
    _lv_obj_t *arco = nullptr;      // un tramo (mesa_arco; dos hasta el paso 55)
    TramoMesa arco_tramo = {};      // sus ángulos (mesa_arco), para mesa_tramo_hasta()
  };

  _lv_obj_t *pantalla_ = nullptr;
  Objetos jugadores_[JUGADORES_MAX];
  _lv_obj_t *rayas_[JUGADORES_MAX] = {};   // una por sector, en su a1 (lv_line)
  // El centro de la mesa (paso 55): el círculo (lv_obj con su fondo y su borde), lo que se ve
  // ahora y con qué colores.
  _lv_obj_t *centro_ = nullptr;
  _lv_obj_t *centro_icono_ = nullptr;   // lv_image A8 teñida (el de su giro)
  _lv_obj_t *rotulo_ = nullptr;         // paso 59.7: "Tn" derecho (etiqueta, en la 24 o la 14)
  _lv_obj_t *rotulo_img_ = nullptr;     //   y girado (imagen compuesta al vuelo)
  char rotulo_texto_[FORMATO_TURNO_NUMERO_TAM] = "";   // el de la etiqueta (texto estático)
  uint8_t *rotulo_trabajo_ = nullptr;
  size_t rotulo_n_trabajo_ = 0;
  uint8_t *rotulo_imagen_ = nullptr;
  size_t rotulo_n_imagen_ = 0;
  _lv_obj_t *centro_punta_ = nullptr;   // lv_image A8 teñida (la de su ángulo)
  _lv_obj_t *centro_muesca_ = nullptr;  // lv_line, en el rectángulo justo de sus puntos
  CentroMesa centro_mostrado_ = {};
  ColoresCentro centro_colores_ = {};
  // Las cápsulas del cambio acumulado de MESA y DOS Y DOS, cada una en el sector de su jugador
  // y orientada hacia él: la línea gruesa de su fondo (lv_line) y las imágenes del signo y las
  // cifras (paso 40; dos desde el paso 54, la de quien ataca y la de la víctima).
  _lv_obj_t *capsula_linea_[CAPSULAS_CAMBIO_MAX] = {};
  _lv_obj_t *capsula_glifos_[CAPSULAS_CAMBIO_MAX][POSE_CAPSULA_GLIFOS] = {};
  PoseCapsulaMesa capsula_pose_[CAPSULAS_CAMBIO_MAX] = {};   // lo que enseña cada una
  bool capsula_malo_[CAPSULAS_CAMBIO_MAX] = {};               // y su color
  // Lo último que se ha pintado, con qué colores y con qué tema. Hasta el primer
  // mostrar() no hay nada (pintado_ false): esa vez se pinta todo.
  PaginaMesa mostrada_ = {};
  ColoresSector colores_[JUGADORES_MAX] = {};
  // En MESA, lo que enseñan las imágenes de cada jugador (para tocar solo lo que cambie).
  PoseSectorMesa poses_[JUGADORES_MAX] = {};
  bool mostrada_imagenes_ = false;    // la mesa que ha colocado colocar(): con imágenes
                                      // (MESA o DOS Y DOS) o no…
  Disposicion mostrada_disposicion_ = Disposicion::Frente;   // …cuál…
  int mostrada_jugadores_ = 0;        // …y con cuántos
  // El idioma de las imágenes de "Jn" y "VIDAS" que se pintan ahora y si acaba de cambiar
  // (mostrar() los pone antes de pintar los sectores, como los de arriba): con otro
  // idioma, mostrar_imagenes() recalcula las poses y cambia las imágenes.
  Idioma idioma_ = IDIOMA_DEFECTO;
  bool idioma_cambiado_ = false;
  const Tema *tema_ = nullptr;
  bool pintado_ = false;
  // Las de preparar_etiquetas() (nullptr: ninguna).
  const EtiquetasMesa *etiquetas_ = nullptr;
  // Los de preparar_nombres() (nullptr: ninguno, "Jn").
  const NombresMesa *nombres_ = nullptr;
  // Los de preparar_iconos() (nullptr: ninguno).
  const IconosCentro *iconos_ = nullptr;
  // Los de preparar_alerta() (nullptr: ninguno).
  const IconosRadial *alerta_ = nullptr;
};

// Los bytes de los búferes de preparar_rotulo() (ver arriba).
size_t vista_mesa_rotulo_trabajo();
size_t vista_mesa_rotulo_imagen();
