// gestor_pantallas.h — Qué pantalla se ve y qué hace en ella cada Entrada, sin LVGL.
// Es el "cerebro" de la interfaz: recibe lo que ha hecho el usuario (entrada.h), cambia
// el estado (la partida, la celda de la rejilla, la opción del menú o la pantalla) y
// devuelve una Reaccion que dice qué ha pasado. El .ino traduce esa Reaccion a
// vibración, a Serial y a la vista que toque; así toda la lógica se prueba en el PC.
// No depende de nada: se prueba en el PC (pruebas/).

#pragma once

#include <stdint.h>

#include "../app/ajustes_pantalla.h"
#include "../app/aleatorio.h"
#include "../app/catalogo_juegos.h"
#include "../app/config_partida.h"
#include "../app/historial.h"
#include "../app/impresora_recordada.h"
#include "../app/idioma.h"
#include "../app/marcadores.h"
#include "../app/partida.h"
#include "../app/scrolls.h"
#include "../app/scrolls_campos.h"
#include "../app/tirada.h"
#include "../app/trabajo_impresion.h"
#include "../app/turnos.h"
#include "arrastre.h"
#include "capsulas_cambio.h"
#include "capsulas_marcador.h"
#include "carrusel.h"
#include "entrada.h"
#include "escribir_nombre.h"
#include "grafica_partida.h"
#include "herramientas.h"
#include "menu.h"
#include "navegacion.h"
#include "pagina_menu.h"
#include "radial.h"
#include "selector.h"
#include "sorteo.h"
#include "ultimas_tiradas.h"

enum class Pantalla {
  MenuPrincipal,   // carrusel: (CONTINUAR,) NUEVA PARTIDA, HERRAMIENTAS, FORMATO,
                   // DISPOSITIVO; tocar NUEVA PARTIDA abre sus páginas (NuevaPartida, paso 82.2)
  Partida,         // el contador elegido de cada jugador; con FRENTE, MESA, DOS Y DOS
                   // o LISTA, la mesa en todas las filas (paso 38); con FOCO, el foco: tocar a un jugador lo
                   // elige (ui/mesa)
  Radial,          // el menú radial (paso 57), encima de la partida: se abre tocando su
                   // botón (el centro de la mesa o el de abajo) y lleva los contadores y
                   // los atajos DADO, AL AZAR y MENÚ (ui/radial)
  Herramientas,    // carrusel "HERRAMIENTAS": DADO, MONEDA, QUIÉN EMPIEZA, SCROLLS
  Formato,         // carrusel "FORMATO": el juego (JUEGO, paso 48.8) y la config de
                   // NUEVA PARTIDA (JUGADORES, CONTADORES, VISTA, TURNOS), un ajuste
                   // por página
  Contadores,      // carrusel de CONTADORES (se entra con un toque en su página de
                   // FORMATO): los contadores con ajuste, uno por página (VIDAS, VENENO…).
                   // Paso 72.6: también desde la pausa (contadores_en_partida()), con solo los
                   // activables de la partida en curso; mantener los aplica y vuelve a la pausa
  Jugadores,       // carrusel de FORMATO › JUGADORES (paso 62; hasta entonces COLORES, con
                   // COLOR J1..Jn): CUÁNTOS y una página por jugador que juega, con su
                   // ficha, su nombre (o "JUGADOR n") y su color; un toque entra en él
  Dispositivo,     // carrusel "DISPOSITIVO": BRILLO, ATENUAR, APAGAR, BATERÍA, IDIOMA,
                   // BLUETOOTH (paso 77), IMPRESORA (Scrolls, fases 4 y 5: tocar busca), VERSIÓN
  Pausa,           // carrusel de la pausa: SEGUIR, (TURNO ATRÁS,) HISTORIAL, SALIR AL MENÚ,
                   // DESCARTAR, REINICIAR
  FinPartida,      // carrusel del fin de la partida (queda uno en pie o ninguno, o
                   // alguno ha llegado a la meta):
                   // RESULTADO, HISTORIAL, REINICIAR, TERMINAR, CORREGIR
  Dado,            // tira un dado (D4..D20, se elige con la rueda)
  Moneda,          // lanza una moneda
  Sorteo,          // QUIÉN EMPIEZA (paso 56): la ruleta (ui/sorteo, ui/pagina_ruleta)
  Recibido,        // GUARDADO (paso 48.7): ha llegado un juego por el USB; se ve
                   // RECIBIDO_MS (o hasta un toque) y se vuelve a la de antes
  Pregunta,        // la de FORMATO › JUEGO (paso 53.2): CAMBIAR (si no es el activo),
                   // BORRAR o VOLVER, con la primera elegida al llegar
  Confirmacion,    // confirmar el borrado (paso 53.2), tras BORRAR en Pregunta: NO o SÍ,
                   // con NO elegido al llegar
  Cambiando,       // CAMBIANDO (paso 53.2): la placa va a reiniciar con otro juego (tras
                   // CAMBIAR, o tras borrar el activo); no atiende nada
  Historial,       // HISTORIAL (paso 60), desde la pausa o el fin: los eventos de la partida
                   // (ui/pagina_historial; en el fin, con el resumen delante)
  Jugador,         // dentro de un jugador de FORMATO › JUGADORES (paso 64; en el 62, NOMBRE Jn
                   // suelto): NOMBRE (el actual, los de siempre, SIN NOMBRE y NUEVO, la
                   // recreativa; se pone con un toque) y COLOR (la rueda lo cambia)
  Escribir,        // la recreativa (paso 62, ui/escribir_nombre): un nombre nuevo, letra a
                   // letra
  Selector,        // el selector a pantalla completa (paso 69.3, ui/selector), encima de la
                   // partida, como el radial: en UNO, tocar la píldora (en LISTA, desde el
                   // paso 69.4, la cabecera) con dos o más rivales en pie abre "¿QUIÉN
                   // ATACA?"; en LISTA·COMANDANTE (paso 69.5), con tres o más en pie, sin
                   // NADIE
  Conectar,        // la pregunta de Bluetooth (paso 77, mostrar_conectar()): un ordenador se ha
                   // enlazado y la placa pregunta ("TOCA PARA CONECTAR", "MANTÉN: NO"); tocar
                   // acepta y mantener rechaza;
                   // encima de cualquier pantalla, como GUARDADO, y vuelve a la de antes
  Scrolls,         // los scrolls del juego activo (Scrolls, fases 4 y 5; HERRAMIENTAS › SCROLLS al
                   // tocar): la lista (girar elige, tocar abre) y, abierto uno
                   // (scroll_abierto()), sus páginas: COPIAS (girar elige de 1 a
                   // TRABAJO_COPIAS_MAX) y, desde la 0.83.0, una por cada campo que se elige en la
                   // placa (girar cambia su valor; los «al azar» no tienen); deslizar cambia de
                   // página y tocar imprime desde cualquiera; mantener vuelve atrás (del scroll a
                   // la lista, de la lista a HERRAMIENTAS) y nunca borra (ui/pagina_scrolls)
  Imprimiendo,     // IMPRIMIENDO (Scrolls, fases 4 y 5): lo que diga poner_impresion(); mantener
                   // para y vuelve a las copias; tocar no hace nada. Con un fallo, su página:
                   // tocar repite y mantener vuelve a las copias
  NuevaPartida,    // las páginas de NUEVA PARTIDA (paso 82.2; tocar NUEVA PARTIDA en el menú):
                   // MODO (si el juego trae modos) y JUGADORES, sobre la misma config que
                   // FORMATO; girar cambia el valor, deslizar cambia de página, tocar empieza y
                   // mantener guarda lo cambiado y vuelve al menú
};

// Cómo va el trabajo de la impresora, para IMPRIMIENDO (lo copia el .ino de su TrabajoImpresion,
// app/trabajo_impresion, en cada vuelta: poner_impresion()). progreso, de 0 a 1.
struct EstadoImpresion {
  FaseTrabajo fase = FaseTrabajo::Preparando;
  FinTrabajo fin = FinTrabajo::Ninguno;
  FalloTrabajo fallo = FalloTrabajo::Ninguno;
  int copia = 1;
  int copias = 1;
  float progreso = 0.0f;
  // Lo sorteado para la copia que sale (0.83.0; UTF-8 del papel, los campos al azar juntos con
  // " · "; "" sin ellos): IMPRIMIENDO lo enseña ("2 DE 3 · 700").
  char valor[2 * SCROLL_VALOR_TAM + 8] = "";
};

// Las páginas de dentro de un jugador de FORMATO › JUGADORES (paso 64): NOMBRE y COLOR.
constexpr int JUGADOR_PAGINA_NOMBRE = 0;
constexpr int JUGADOR_PAGINA_COLOR = 1;
constexpr int JUGADOR_PAGINAS = 2;

// Nombre de la pantalla para el Serial: "MENU PRINCIPAL", "PARTIDA", "FIN DE PARTIDA"…
// ("" si no existe). Es el nombre de la pantalla, no lo que pone en ella.
const char *pantalla_nombre(Pantalla p);

// Cómo se ve la batería en cada pantalla (paso 74.1), para VistaBateria::mostrar():
// - Completa: abajo, icono y % (según el ajuste BATERÍA), como en los menús.
// - SoloCritica: abajo, pero solo la batería crítica (en rojo, con su %); ni el icono normal,
//   ni el USB, ni el ámbar, aunque el ajuste diga SÍ. DADO, MONEDA y QUIÉN EMPIEZA: abajo van
//   el pie y las fichas, y la batería no debe distraer de la tirada (el aviso de que se va a
//   apagar sí se ve, de +142 a +159).
// - Oculta: nada (la partida, el menú radial y el selector: la batería va en el centro del
//   radial, ver formato_bateria()).
enum class BateriaPantalla { Completa, SoloCritica, Oculta };
BateriaPantalla bateria_en_pantalla(Pantalla p);

// Qué ha contestado quien tiene delante la pregunta de Bluetooth (Pantalla::Conectar).
enum class RespuestaBle { Ninguna, Aceptar, Rechazar };

// Cómo debe vibrar el motor. El gestor no sabe de motores: solo lo pide, y el .ino
// llama a haptica_clic(), haptica_doble() o haptica_larga().
enum class Vibracion {
  Ninguna,
  Clic,    // un paso, un movimiento o entrar en una pantalla
  Doble,   // un tope (de un valor, de la rejilla o de un menú: desde el paso 53.4
           // ninguno da la vuelta), un valor letal, abrir la pausa, empezar la partida de
           // cero o descartarla
  Larga,   // el fin de la partida (al enseñarlo, tras la espera: confirmar_fin())
};
// La tirada del dado o la moneda no pide vibración (Ninguna, con tirada): la da el .ino
// con la animación (ui/animacion_tirada), un clic por fotograma y un doble toque al final.

// Lo que ha pasado al atender una Entrada.
// Guardar la partida en la flash tiene dos ritmos: lo que cambia poco a poco (la rueda)
// se guarda cuando lleva un rato sin cambiar (app/guardado_diferido), y lo que cambia
// de golpe o sale de la partida se guarda ya (guardar_partida_ya), por si se apaga
// justo después. La configuración de NUEVA PARTIDA se guarda al salir de FORMATO y los
// ajustes de la pantalla, al salir de DISPOSITIVO, cada uno solo si ha cambiado
// (guardar_config y guardar_ajustes, con claves distintas en la flash). Las tiradas del
// dado y la moneda no se guardan: viven en la RAM y se pierden al apagar. Una partida
// descartada (DESCARTAR, en la pausa) o terminada (TERMINAR, en el fin) se borra de la flash
// (borrar_partida): al encender, el menú ya no ofrece CONTINUAR.
struct Reaccion {
  Vibracion vibracion = Vibracion::Ninguna;
  bool pantalla_cambiada = false;   // hay que cargar la vista de la nueva pantalla
  bool partida_cambiada = false;    // algún valor de la partida es distinto (rueda o
                                    // de cero: NUEVA PARTIDA o REINICIAR); con un tope
                                    // puede seguir igual
  bool guardar_partida_ya = false;  // guardarla ahora, sin esperar: al empezarla de
                                    // cero (NUEVA PARTIDA o REINICIAR), al abrir la
                                    // pausa, con SALIR AL MENÚ y al llegar al fin
  bool borrar_partida = false;      // borrarla de la flash ya: ya no hay partida en
                                    // curso (DESCARTAR o TERMINAR)
  bool guardar_config = false;      // guardar config() ya: se ha salido de FORMATO (o de
                                    // NUEVA PARTIDA, paso 82.2, también al empezar) con
                                    // algún ajuste de la partida cambiado
  bool guardar_ajustes = false;     // guardar ajustes() ya (y ponerlos en marcha): se ha
                                    // salido de DISPOSITIVO con alguno cambiado
  bool guardar_nombres = false;     // paso 62: guardar los nombres ya (la clave "nombres":
                                    // los de config(), los de partida() y recientes()): al
                                    // salir de FORMATO con alguno cambiado (o un nombre nuevo
                                    // en los de siempre) y al empezar una partida
  bool bluetooth_cambiado = false;  // paso 77: la rueda ha cambiado BLUETOOTH en edición: el .ino
                                    // lo aplica con antirrebote (AjusteBle, app/enlace_ble), sin
                                    // esperar a salir de DISPOSITIVO
  RespuestaBle ble_respuesta = RespuestaBle::Ninguna;   // paso 77: en Conectar, tocar = Aceptar
                                    // y mantener = Rechazar; el .ino acepta el enlace o lo corta
                                    // (la pantalla ya ha vuelto a la de antes: cerrar_conectar())
  bool luz_cambiada = false;        // la rueda ha cambiado el BRILLO en edición: el .ino
                                    // lo pone ya en la luz (vista previa), aunque aún no
                                    // se haya guardado
  ResultadoSuma suma = ResultadoSuma::SinCambio;   // solo con la rueda en la partida
  bool tirada = false;              // se ha tirado el dado o lanzado la moneda (hay un
                                    // resultado nuevo, aunque pueda ser igual al de antes):
                                    // el .ino lo anima, y vibracion es Ninguna
  bool sorteo = false;              // se ha tocado el centro de QUIÉN EMPIEZA (paso 56): el
                                    // elegido ya está decidido (sorteo().elegido()) y el .ino
                                    // anima el giro (ui/animacion_ruleta) y al pararlo llama
                                    // a sorteo_visto(); vibracion es Ninguna, como tirada
  bool sorteo_cerrado = false;      // un toque en una ficha o la rueda con el resultado ya
                                    // dado (paso 74.6): no cambia nada, vibracion es Doble
  bool fin_pendiente = false;       // un giro deja la partida acabada (uno en pie,
                                    // ninguno o en la meta): el .ino empieza la
                                    // espera del fin (o la reinicia, si ya estaba) y
                                    // al acabarla llama a confirmar_fin() (ver
                                    // ui/espera)
  bool fin_cancelado = false;       // había espera y un giro la quita (la partida
                                    // vuelve a seguir): el .ino la cancela
  bool cambiar_juego = false;       // CAMBIAR en la pregunta (paso 48.9; 53.2): el .ino
                                    // apunta en la flash el juego preguntado
                                    // (juego_preguntado()), borra la partida y reinicia
                                    // para jugar con él
  bool borrar_juego = false;        // SÍ al confirmar BORRAR (paso 48.10; 53.2): el .ino
                                    // borra el fichero del juego preguntado y vuelve a
                                    // cargar el catálogo; si era el activo, cambia al
                                    // siguiente (y reinicia), como cambiar_juego
  bool cambio_acumulado = false;    // un giro de la rueda en la partida (aunque choque con
                                    // un tope): el .ino vuelve a empezar la cuenta de
                                    // CAMBIO_ACUMULADO_MS, tras la que llama a
                                    // olvidar_cambio() (ver cambio())
  bool historial_modo = false;      // paso 60: tocar en HISTORIAL ha cambiado la columna de la
                                    // izquierda (turno o tiempo): el .ino enseña el modo en el
                                    // pie HISTORIAL_MODO_MS
  bool turno = false;               // paso 59: el turno ha cambiado (empieza el T1, PASAR o
                                    // TURNO ANTERIOR): el .ino enseña "Tn" en el botón
                                    // TURNO_ROTULO_MS y lo cuenta por el Serial
  int marcador = -1;                // paso 70: el marcador que ha cambiado (su índice en la
                                    // definición; -1, ninguno): el .ino lo cuenta por el Serial
                                    // ("Marcador: DIA Y NOCHE = NOCHE"). Va con partida_cambiada:
                                    // se guarda con la partida (el diferido)
  bool activables_cambiados = false;   // paso 72.6: se ha salido de CONTADORES (en la pausa) con algo
                                    // encendido o apagado: el .ino manda el "state" al directo
                                    // (enabled, markers y marks nuevos) tras los eventos de esa
                                    // vuelta, y lo cuenta por el Serial. Va con partida_cambiada,
                                    // guardar_partida_ya y guardar_config
  bool aviso_marcador = false;      // paso 70.4: enseñar el aviso de ese marcador (ui/
                                    // aviso_marcador) AVISO_MARCADOR_MS; solo un estado que
                                    // pasa a otro valor (quitarlo no avisa)
  // Scrolls, fases 4 y 5. imprimir: el índice (en la lista de poner_scrolls()) del scroll que hay
  // que imprimir copias veces (tocar en sus copias, o REPETIR tras un fallo); -1, nada. El .ino
  // empieza el trabajo (TrabajoImpresion::imprimir) y le cuenta cómo va con poner_impresion().
  int imprimir = -1;
  int copias = 0;
  // Los valores elegidos de sus campos (0.83.0), por el orden de sus campos (CamposScroll::c); los
  // de un campo al azar no cuentan (los sortea cada copia).
  int32_t valores[SCROLL_CAMPOS_MAX] = {};
  bool parar_impresion = false;     // mantener en IMPRIMIENDO: el .ino para el trabajo
  bool buscar_impresora = false;    // tocar en DISPOSITIVO › IMPRESORA: buscar una y recordarla
  bool pagina_cambiada = false;     // poner_impresion() o poner_scrolls(): la página que se ve
                                    // ha cambiado sin cambiar de pantalla (repintarla)
};

// Lo que se ve "Tn" en el botón al cambiar el turno (paso 59.7), en ms.
constexpr uint32_t TURNO_ROTULO_MS = 1000;

// Lo que dura el bloqueo del fin de la partida al llegar (ver fin_bloqueado()), en ms.
// Lo que importa es el toque (paso 53.3): uno que se suelta al llegar terminaría la
// partida en RESULTADO sin haber visto quién gana. Y es más que lo que tarda en saltar la
// pulsación larga (1000 ms, LVGL_PUERTO_PULSACION_LARGA_MS en hw/lvgl_puerto.cpp): una
// larga con el dedo ya apoyado al llegar al fin (o apoyado hasta 200 ms después) salta
// dentro del bloqueo y no hace nada, en vez de volver a la partida (CORREGIR) sin querer. Es lo mismo que la espera del fin (ESPERA_FIN_MS), pero no tiene
// por qué serlo: cada uno por su motivo.
constexpr uint32_t FIN_BLOQUEO_MS = 1200;

// Lo que se ve el cambio acumulado de la rueda tras el último giro (ver cambio()), en ms.
constexpr uint32_t CAMBIO_ACUMULADO_MS = 2500;

// Lo que se ve GUARDADO al recibir un juego (paso 48.7), en ms: lo cuenta el .ino con una
// Espera y luego llama a cerrar_recibido(). Lo justo para leer el nombre sin hacer nada.
constexpr uint32_t RECIBIDO_MS = 2000;

// Lo que espera el .ino desde que pide reiniciar hasta reiniciar (pasos 48.6, 48.9, 48.10;
// en la placa, espera_reinicio): lo justo para que la respuesta salga por el USB y vibre
// la confirmación y, al cambiar de juego (paso 53.2), para que se vea CAMBIANDO con el
// tramo girando. Medido en la placa: el primer fotograma de CAMBIANDO tarda unos 50 ms y
// luego LVGL repinta cada 33 ms (LV_DEF_REFR_PERIOD; ~28 FPS con el tramo), así que en
// 300 ms hay ~7 fotogramas en que el tramo se mueve: ~90°, más que su largo
// (prueba_gestor_pantallas lo comprueba). Cada ms de más es un ms más tarde la partida
// nueva; lo que tarda de verdad es el arranque.
constexpr uint32_t REINICIO_ESPERA_MS = 300;

// Un juego que se puede elegir en FORMATO › JUEGO (paso 48.8): lo que hace falta para
// nombrarlo, sin su definición (esa solo la tiene el .ino, y solo la del activo).
struct JuegoElegible {
  char id[JUEGO_ID_MAX + 1] = {};
  char nombre[JUEGO_NOMBRE_MAX + 1] = {};   // en el idioma del juego (paso 63)
};

class GestorPantallas {
public:
  // Empieza en el menú principal con NUEVA PARTIDA elegida, sin partida en curso, y con
  // una partida nueva con config (normalizada, ver config_normalizada), en J1 VIDAS.
  // config es la de NUEVA PARTIDA: cada partida nueva se empieza con ella (o con lo que
  // se cambie en FORMATO).
  // fuente da el azar del dado y la moneda: en la placa, aleatorio_u32 (hw/aleatorio);
  // en las pruebas, una conocida. Con nullptr el dado da siempre 1 y la moneda CARA
  // (ver app/tirada.h): si en la placa todo sale 1, es que no se ha pasado.
  // def es la definición del juego (app/juego.h, paso 37), la de todas sus partidas: tiene
  // que vivir más que el gestor (la de juegos/ es estática).
  GestorPantallas(const DefinicionJuego &def, const ConfigPartida &config,
                  FuenteAleatoria fuente = nullptr);
  // Con la configuración de serie del juego (config_de_serie).
  explicit GestorPantallas(const DefinicionJuego &def);

  // Pone p como partida en curso (la que se guardó antes de apagar), en J1 VIDAS, y deja
  // el menú principal en CONTINUAR. Se llama en setup(), antes de mostrar nada. La
  // config de NUEVA PARTIDA no cambia: p trae la suya, con la que sigue (y REINICIAR la
  // reinicia con ella). t es su turno y su duración (paso 59), parados hasta CONTINUAR.
  void cargar_partida(const Partida &p, const EstadoTurnos &t = {});

  // El tiempo (paso 59): el .ino llama a tic(millis()) en cada vuelta de loop(), antes de
  // atender nada. Con él corren (o se paran) los relojes de la partida y del turno, y es el
  // "ahora" de todo lo que el gestor hace con ellos (PASAR, guardar…). En las pruebas, 0 si no
  // se llama.
  void tic(uint32_t ahora);
  uint32_t ahora() const { return ahora_; }
  // Los turnos y los relojes de la partida en curso (app/turnos), y lo que se guarda de ellos.
  const Turnos &turnos() const { return turnos_; }
  // La pantalla ha estado apagada ms seguidos (paso 59.11, decisión 9c): de eso, lo que pase de
  // TURNOS_APAGADA_MAX_MS no cuenta en los relojes (se ha dejado la partida sobre la mesa). El
  // .ino la llama al encenderla, tras tic().
  void pantalla_apagada(uint32_t ms) {
    if (ms > TURNOS_APAGADA_MAX_MS) turnos_.descontar(ms - TURNOS_APAGADA_MAX_MS, ahora_);
  }
  EstadoTurnos turnos_estado() const { return turnos_.estado(ahora_); }
  // El color (índice de la paleta, de la partida) del que juega, para el aro del botón (paso
  // 59.6); -1 sin TURNOS o sin turno.
  int turno_color() const {
    if (!partida_.config().turnos || !turnos_.empezado()) return -1;
    return partida_.config().colores[turnos_.juega()];
  }

  // Pone a (normalizados) como ajustes de la pantalla: los que se ven al entrar en
  // DISPOSITIVO. Se llama en setup(), tras leerlos de la flash. Va aparte del
  // constructor porque el gestor solo los guarda y los cambia: ponerlos en la luz y en
  // la inactividad es cosa del .ino.
  void cargar_ajustes(const AjustesPantalla &a);

  // Hace lo que toque con e en la pantalla actual (ver la tabla en gestor_pantallas.cpp).
  Reaccion atender(const Entrada &e);

  // Los juegos que se pueden elegir en FORMATO › JUEGO (paso 48.8): los que valen de c,
  // en su orden (por id); hasta llamarla, solo el activo. El activo (el de la definición
  // del gestor) siempre está: si no viene en c (se ha borrado por el USB, y se sigue
  // jugando con la copia de la RAM), se añade en su sitio con los nombres de la
  // definición. Lo elegido vuelve al activo. Se llama en setup() y cada vez que cambia el
  // catálogo (un juego recibido o borrado). El gestor no sabe de ficheros: el .ino le
  // pasa el catálogo.
  void cargar_catalogo(const CatalogoJuegos &c);
  int juegos() const { return n_juegos_; }
  int juego_activo() const { return juego_activo_; }
  // El elegido con la rueda en FORMATO › JUEGO (fuera de esa página, el activo).
  int juego_elegido() const { return juego_elegido_.seleccion(); }
  // true si en FORMATO › JUEGO hay elegido uno que no es el activo: la pregunta ofrece
  // CAMBIAR a él (paso 48.9).
  bool juego_cambiado() const { return juego_elegido() != juego_activo_; }
  // Id y nombre del juego k de la lista; "" si no existe. El nombre es el del juego, en su
  // idioma: no cambia con el de la placa (paso 63).
  const char *juego_id(int k) const;
  const char *juego_nombre(int k) const;

  // GUARDADO (paso 48.7): ha llegado por el USB el juego e (y vale; se ha guardado o ya
  // estaba igual). Va a Recibido, con el nombre de e, y apunta de dónde se viene para
  // volver: desde cualquier pantalla (el menú, FORMATO, la partida…), sin tocar nada de
  // ella (la partida, lo editado en FORMATO o DISPOSITIVO y las selecciones, igual).
  // Si ya se estaba en Recibido, solo cambia el nombre (y se vuelve a la de antes). El
  // .ino empieza la espera de RECIBIDO_MS y al acabarla llama a cerrar_recibido(); un
  // toque o una pulsación larga vuelven antes (atender()). Vibra con Clic.
  Reaccion mostrar_recibido(const EntradaCatalogo &e);
  // Vuelve de Recibido a la pantalla de antes (fuera de Recibido, Reaccion vacía). Si era
  // la partida con la espera del fin en marcha, pide empezarla otra vez (fin_pendiente):
  // mientras se veía GUARDADO, confirmar_fin() no ha hecho nada.
  Reaccion cerrar_recibido();

  // La pregunta de Bluetooth (paso 77): un ordenador se ha enlazado y la placa pregunta si
  // conectar. Va a Conectar desde cualquier pantalla (como GUARDADO, sin tocar nada de la de
  // antes: la partida, lo editado, las selecciones) y apunta de dónde se viene. Ya preguntando,
  // no hace nada. La tirada y el sorteo que se estuvieran animando se dan por vistos. Vibra con
  // Doble, para que se note sin mirar. Desde CAMBIANDO no hace nada (la placa va a reiniciar: el
  // .ino ni pregunta). Los relojes de los turnos no se tocan: con Conectar siguen como estaban.
  // Si se estaba en GUARDADO, la vuelta es la pantalla de antes de GUARDADO (el .ino cancela su
  // espera); y un juego recibido por USB mientras se pregunta abre GUARDADO encima, que devuelve
  // a la pregunta.
  Reaccion mostrar_conectar();
  // Sale de Conectar a la pantalla de antes sin respuesta (el plazo ha vencido o el ordenador se
  // ha ido); fuera de Conectar, Reaccion vacía. Si era la partida con la espera del fin en
  // marcha, la pide otra vez (fin_pendiente), como cerrar_recibido().
  Reaccion cerrar_conectar();
  // La pantalla que hay debajo de lo que tapa: la de antes de Conectar o de GUARDADO si se ve
  // alguna de las dos, y si no pantalla(). Para el directo (con una partida en marcha, el
  // overlay no salta a «menú» por una pregunta).
  Pantalla pantalla_de_fondo() const;
  // El nombre "ORBE-XXXX" y si hay un ordenador aceptado, para la página BLUETOOTH de
  // DISPOSITIVO (el .ino los pone al arrancar y cada vez que cambian). true si hay que repintar
  // (se ve esa página y algo ha cambiado).
  bool poner_ble(const char *nombre, bool conectada);

  // Si la placa tiene Bluetooth (PLACA_TIENE_BLE; de serie, sí). Sin él, DISPOSITIVO no lleva
  // BLUETOOTH ni IMPRESORA (que va por BLE): VERSIÓN sigue a IDIOMA. El .ino lo pone tras crear
  // el gestor, como poner_recientes(). Vuelve a BRILLO si se ve DISPOSITIVO.
  void usar_ble(bool tiene);

  // Los scrolls del juego activo (Scrolls, fases 4 y 5), ordenados (scrolls_ordenar()): para
  // HERRAMIENTAS › SCROLLS ("MAGIC · 3") y la lista. Va por puntero (la lista vive en el .ino, en
  // la PSRAM; nullptr, ninguno) y el .ino la vuelve a poner cada vez que cambia (al arrancar, al
  // llegar o borrarse uno del juego activo, al entrar en la lista). Como usar_historial(), hay que
  // volver a llamarla tras crear el gestor otra vez. Si se está en la lista o en las copias y ya
  // no queda ninguno, vuelve a HERRAMIENTAS; si quedan menos, el elegido se acota. La Reaccion
  // dice si ha cambiado de pantalla o hay que repintar la página.
  // campos (0.83.0): los de cada scroll de la lista, en su mismo orden (campos[k], los de l->s[k];
  // n 0 sin campos); nullptr, ninguno con campos. Vive también en el .ino.
  Reaccion poner_scrolls(const ListaScrolls *l, const CamposScroll *campos = nullptr);
  int scrolls() const { return scrolls_ != nullptr ? scrolls_->n : 0; }
  // El scroll elegido en la lista (0 el primero; fuera de ella, el último elegido), si está
  // abierto (en sus copias) y cuántas copias tiene elegidas.
  int scroll_elegido() const { return scroll_sel_.seleccion(); }
  bool scroll_abierto() const { return scroll_abierto_; }
  int copias() const { return copias_.seleccion() + 1; }
  // 0.83.0: la página del scroll abierto (0, COPIAS; luego, una por campo que se elige) y cuántas
  // tiene; el valor elegido de su campo k (por el orden de CamposScroll::c). Lo elegido se recuerda
  // por id y CRC del scroll hasta apagar (o crear el gestor otra vez); empieza en el «empieza en».
  int pagina_scroll() const { return pagina_scroll_.seleccion(); }
  int paginas_scroll() const { return pagina_scroll_.opciones(); }
  int32_t valor_elegido(int k) const { return k >= 0 && k < SCROLL_CAMPOS_MAX ? valores_[k] : 0; }
  // El que se está imprimiendo (copiado al tocar: la lista puede cambiar mientras tanto).
  const FichaScroll &scroll_impreso() const { return impreso_; }
  // IMPRIMIENDO: cómo va el trabajo (lo copia el .ino de su TrabajoImpresion en cada vuelta). Solo
  // cuenta en IMPRIMIENDO (o con GUARDADO encima): al acabar bien vuelve a las copias (Clic); con
  // un fallo se queda y enseña su página (Doble, para que se note). Lo de antes de tocar (o de
  // REPETIR), Preparando. pagina_cambiada si cambia lo que se ve.
  Reaccion poner_impresion(const EstadoImpresion &e);
  const EstadoImpresion &impresion() const { return impresion_; }
  // DISPOSITIVO › IMPRESORA: el nombre de la recordada ("" o nullptr, ninguna), si está buscando y
  // el motivo del fallo de la última búsqueda. true si hay que repintar (se ve esa página, o
  // IMPRIMIENDO con un fallo, que lleva el nombre, y algo ha cambiado).
  bool poner_impresora(const char *nombre, bool buscando, FalloTrabajo fallo);

  // La pregunta de FORMATO › JUEGO (paso 53.2): de qué juego (su id y su nombre, copiados
  // al preguntar: si el catálogo cambia mientras tanto, la pregunta sigue siendo del
  // mismo), si ese juego era el activo, cuántas respuestas tiene (CAMBIAR, BORRAR y
  // VOLVER; sin CAMBIAR si era el activo) y cuál está elegida. Fuera de Pregunta (y de
  // Confirmacion), lo de la última.
  const char *juego_preguntado() const { return preguntado_.id; }
  const char *juego_preguntado_nombre() const { return preguntado_.nombre; }
  bool juego_preguntado_es_activo() const { return preguntado_activo_; }
  int respuestas() const { return respuesta_.opciones(); }
  RespuestaJuego respuesta() const { return respuestas_[respuesta_.seleccion()]; }
  // true si la respuesta elegida pierde la partida en curso (y la pregunta lo avisa):
  // CAMBIAR de juego con una partida en curso. Borrar el activo lo avisa la confirmación.
  bool pregunta_con_aviso() const {
    return en_curso_ && respuesta() == RespuestaJuego::Cambiar;
  }
  // La confirmación del borrado (Confirmacion, paso 53.2): si está elegido SÍ, y si lleva
  // el aviso (se borra el activo con una partida en curso, que se perdería; con NO o con
  // SÍ elegido: lo que avisa es la pregunta).
  bool confirmacion_si() const { return confirmacion_.seleccion() == PAGINA_CONFIRMACION_SI; }
  bool confirmacion_con_aviso() const { return en_curso_ && preguntado_activo_; }
  // El .ino no ha podido hacer lo que pedía la respuesta (el juego ya no está, o la flash
  // ha fallado): vuelve de Pregunta o de Confirmacion a FORMATO › JUEGO, con el activo
  // elegido. En las demás, Reaccion vacía.
  Reaccion cancelar_pregunta();
  // CAMBIANDO (paso 53.2): el .ino ya ha apuntado en la flash el juego siguiente (e; nullptr
  // si no queda ninguno que valga) y va a reiniciar. Va a Cambiando desde Pregunta o
  // Confirmacion, con el nombre de e, y ahí se queda: no atiende ninguna entrada ni
  // GUARDADO (mostrar_recibido) hasta el reinicio. Desde otra pantalla no hace nada
  // (Reaccion vacía): solo se llega confirmando. No vibra: ya vibró (Doble) al confirmar.
  Reaccion mostrar_cambiando(const EntradaCatalogo *e);

  // Enseña el fin de la partida tras la espera (el .ino la lleva con una Espera): va a
  // FinPartida (en RESULTADO), con Vibracion::Larga y guardar_partida_ya, y apunta
  // el resultado (partida_resultado()) para no volver a avisar con el mismo tras
  // CORREGIR. Solo con
  // fin_pendiente() y en la partida; si no, no hace nada (Reaccion vacía).
  Reaccion confirmar_fin();

  // Al llegar al fin de la partida (confirmar_fin()) se queda bloqueado: ninguna entrada
  // hace nada (ni la rueda) hasta que el .ino llama a desbloquear_fin(), FIN_BLOQUEO_MS
  // después (lo cuenta con una Espera, ui/espera). Así, un toque o una pulsación larga
  // que estaban en marcha al saltar (el dedo aún en la pantalla) no terminan la partida
  // en RESULTADO (el toque) ni vuelven a ella (la larga, CORREGIR) sin haber visto quién
  // gana. Fuera del fin, desbloquear_fin() no hace nada.
  bool fin_bloqueado() const { return fin_bloqueado_; }
  void desbloquear_fin();

  // true desde el giro que deja la partida acabada hasta confirmar_fin() o hasta que
  // otro giro la deja otra vez en curso. Mientras tanto, en la partida, deslizar, tocar y
  // la pulsación larga no hacen nada: solo la rueda, que puede corregir.
  bool fin_pendiente() const { return fin_pendiente_; }

  // Cambio acumulado de la rueda en la celda de la partida (paso 36): lo que ha cambiado
  // de verdad el contador (después − antes, acotado por los topes) en los giros seguidos,
  // para leer "−7" en vez de restar de cabeza. Vale para cualquier contador. Un
  // giro contra un tope no lo cambia, pero pide reiniciar la cuenta (cambio_acumulado).
  // Se olvida (vuelve a 0) con cualquier entrada que no sea la rueda, al cambiar de
  // pantalla, al empezar o cargar una partida y con olvidar_cambio(), que llama el .ino
  // CAMBIO_ACUMULADO_MS después del último giro.
  int cambio() const { return cambio_; }
  // Lo mismo en el contador al que resta el de la celda (paso 54): con un efecto RestarDe
  // (DefContador::efecto, del JSON), lo que de verdad ha cambiado ese otro contador del
  // mismo jugador en esos giros (después − antes; en Magic, las vidas que pierde la víctima
  // con el daño de comandante, que pueden ser menos si saturan en su tope). Sin efecto, 0.
  // Se olvida con cambio(), en los mismos sitios.
  int cambio_efecto() const { return cambio_efecto_; }
  // Las cápsulas que se pintan con esos dos (ui/capsulas_cambio, paso 54). Paso 70.6: tras pasar
  // una marca que suma, las de lo que ha sumado y restado (ui/capsulas_marcador), hasta
  // olvidar_cambio() o el siguiente giro de la rueda.
  CapsulasCambio capsulas() const {
    if (capsulas_marca_.n > 0) return capsulas_marca_;
    return capsulas_cambio(partida_, nav_, cambio_, cambio_efecto_);
  }
  // Paso 70.6: hay cápsulas de una marca a la vista (el .ino mantiene la cuenta de
  // CAMBIO_ACUMULADO_MS aunque cambio() sea 0).
  bool capsulas_marca() const { return capsulas_marca_.n > 0; }
  // Lo olvida y, con él, cierra el grupo de giros (paso 60: cerrar_cambio(), lo apunta en el
  // historial); y las cápsulas de una marca (paso 70.6).
  void olvidar_cambio() {
    cerrar_cambio();
    capsulas_marca_ = {};
  }

  // El historial de la partida (paso 60, app/historial): el gestor apunta en él cada grupo de
  // giros, quién empieza, PASAR, quién cae y vuelve, el fin, CORREGIR, y lo cierra al empezar
  // otra partida, al terminarla y al descartarla. Va por puntero (vive en el .ino, con su
  // búfer en la PSRAM): sin él (nullptr, o sin búfer), todo igual que en el 59. Ojo: el .ino
  // crea el gestor otra vez al arrancar (gestor = GestorPantallas(...)); hay que volver a
  // llamarla después.
  void usar_historial(Historial *h) { historial_ = h; }
  // Los de siempre (paso 62, app/nombres): los nombres que ofrece NOMBRE, el más reciente
  // primero. Se apuntan al confirmar uno en la recreativa y al empezar una partida (los de sus
  // jugadores). Los pone el .ino al arrancar, leídos de la clave "nombres"; como
  // usar_historial(), hay que volver a llamarla tras crear el gestor otra vez.
  void poner_recientes(const NombresRecientes &r) { recientes_ = r; }
  const NombresRecientes &recientes() const { return recientes_; }
  // Paso 66 (names.set, por el USB): el nombre del jugador j (0 = J1) de NUEVA PARTIDA, en
  // config() y en la copia en edición ("" lo quita), y si no es "", el primero de los de
  // siempre. Quien llama ya ha mirado que vale, que cabe y que no lo lleva otro; luego guarda
  // los nombres y repinta.
  void poner_nombre(int j, const char *nombre);
  // Paso 75 (colors.set, por el USB): el color (índice de la paleta) del jugador j (0 = J1) de
  // NUEVA PARTIDA, en config() y en la copia en edición; si lo lleva otro, se intercambian.
  // false con un jugador o un color fuera de rango. Quien llama guarda la config y repinta.
  // No toca la partida en curso.
  bool poner_color(int j, int color);
  // La config de NUEVA PARTIDA en edición (la de FORMATO; fuera de FORMATO, igual a config()):
  // no la copia de la partida en curso que se edita en CONTADORES desde la pausa.
  const ConfigPartida &config_nueva_en_edicion() const { return edicion_; }
  // Cómo se mide un texto (paso 62, decisión D2): la recreativa se salta las letras que no
  // caben en NOMBRE_ANCHO_MAX px de la 14. En la placa, la Montserrat real; sin ella (nullptr,
  // las pruebas que no la pasan), todo cabe. Como poner_recientes(), tras crear el gestor.
  void usar_ancho(AnchoTexto ancho) { ancho_ = ancho; }
  // NOMBRE (dentro del jugador, paso 64) y la recreativa (paso 62): de qué jugador (0 = J1), la opción elegida en NOMBRE
  // (un nombre, "" SIN NOMBRE, nullptr NUEVO), la recreativa y si su OK ha chocado con el
  // nombre de otro (REPETIDO, hasta la siguiente entrada).
  int nombre_jugador() const { return nombre_jugador_; }
  // Dentro de un jugador (Pantalla::Jugador, paso 64): true en COLOR, false en NOMBRE.
  bool jugador_en_color() const { return jugador_.seleccion() == JUGADOR_PAGINA_COLOR; }
  const char *nombre_opcion() const;
  const EscribirNombre &escribir() const { return escribir_; }
  bool nombre_repetido() const { return repetido_; }
  const Historial *historial() const { return historial_; }
  // Los cambios hechos desde el último PASAR (los que deshace TURNO ATRÁS, paso 60, decisión
  // 8b): el subtítulo "A J2 · 3 CAMBIOS" de la pausa.
  int cambios_turno() const { return cambios_turno_; }
  // La pantalla HISTORIAL (paso 60): la fila elegida (0 la de arriba), si la columna de la
  // izquierda dice el tiempo (si no, el turno), si lleva el resumen (desde el fin) y cuántas
  // filas tiene.
  int historial_seleccion() const { return historial_sel_.seleccion(); }
  bool historial_tiempo() const { return historial_tiempo_; }
  bool historial_resumen() const { return volver_historial_ == Pantalla::FinPartida; }
  int historial_total() const;
  // La mini gráfica de RESULTADO (paso 60.9, ui/grafica_partida), con los anchos de ancho (el
  // pie); sin ella, hay en false.
  GraficaPartida grafica(int (*ancho)(const char *, int)) const;

  Pantalla pantalla() const { return pantalla_; }
  const Partida &partida() const { return partida_; }
  const Navegacion &navegacion() const { return nav_; }
  // Config con la que empieza NUEVA PARTIDA (normalizada). Puede no ser la de partida():
  // una partida cargada trae la suya. Es la que hay que guardar con guardar_config.
  const ConfigPartida &config() const { return config_; }

  // Ajustes de la pantalla (normalizados): los de cargar_ajustes() o los que se
  // dejaron al salir de DISPOSITIVO. Son los que hay que guardar con guardar_ajustes.
  const AjustesPantalla &ajustes() const { return ajustes_; }

  // Las copias que se están cambiando: la config en FORMATO y en NUEVA PARTIDA (pasa a config()
  // al salir o al empezar)
  // y los ajustes en DISPOSITIVO (pasan a ajustes()). Para las páginas, el Serial y, la
  // de los ajustes, la vista previa del brillo (luz_cambiada) y del % de la batería.
  // Fuera de su pantalla (la config: fuera de FORMATO y JUGADORES, que la cambian las dos)
  // son iguales a config() y ajustes().
  // La que se está editando: la de FORMATO o, en CONTADORES desde la pausa (paso 72.6), la copia
  // de la partida en curso.
  const ConfigPartida &config_en_edicion() const {
    return contadores_partida_ && pantalla_ == Pantalla::Contadores ? edicion_partida_ : edicion_;
  }
  const AjustesPantalla &ajustes_en_edicion() const { return edicion_ajustes_; }
  // Idioma de los textos (paso 34): el de los ajustes en edición, como el % de la batería,
  // para que cambiarlo en DISPOSITIVO se vea al momento (fuera de DISPOSITIVO es el de
  // ajustes()). Las páginas de pagina() ya van en él; el .ino lo pasa a lo demás.
  Idioma idioma() const { return edicion_ajustes_.idioma; }
  // Fila elegida en FORMATO y en DISPOSITIVO (fuera de ellas, la última que se eligió).
  // La primera de FORMATO es JUEGO (paso 48.8): las de la config van detrás, corridas
  // una.
  FilaFormato fila_formato() const {
    if (formato_.seleccion() == 0) return {TipoFilaFormato::Juego};
    return config_fila(partida_.definicion(), formato_.seleccion() - 1);
  }
  AjustePantalla fila_ajustes() const {
    const int i = filas_ajustes_.seleccion();
    // Sin BLE se saltan BLUETOOTH e IMPRESORA (usar_ble()).
    const int saltar = !tiene_ble_ && i >= static_cast<int>(AjustePantalla::Bluetooth) ? 2 : 0;
    return static_cast<AjustePantalla>(i + saltar);
  }
  // Fila elegida en CONTADORES (fuera de ella, la última que se eligió).
  // Desde la pausa (paso 72.6), solo las activables (config_activable_fila).
  FilaFormato fila_contador() const {
    return contadores_partida_ ? config_activable_fila(partida_.definicion(), contadores_.seleccion())
                               : config_contador_fila(partida_.definicion(), contadores_.seleccion());
  }
  // La página elegida en NUEVA PARTIDA (paso 82.2): MODO (si el juego trae modos) o JUGADORES
  // (la fila Jugadores, el número). Fuera de ella, la última que se eligió.
  // Cuántas páginas tiene NUEVA PARTIDA con el juego activo (paso 84.4): MODO si trae modos y
  // JUGADORES si se elige cuántos juegan (config_elige_jugadores); 0, 1 o 2.
  int paginas_nueva_partida() const {
    const DefinicionJuego &def = partida_.definicion();
    return (def.n_presets > 0 ? 1 : 0) + (config_elige_jugadores(def) ? 1 : 0);
  }
  FilaFormato fila_nueva_partida() const {
    if (partida_.definicion().n_presets > 0 && nueva_.seleccion() == 0) {
      return {TipoFilaFormato::Modo};
    }
    return {TipoFilaFormato::Jugadores};
  }
  // true si CONTADORES se ha abierto desde la pausa (paso 72.6) y no desde FORMATO.
  bool contadores_en_partida() const { return contadores_partida_; }
  // Página elegida en FORMATO › JUGADORES (paso 62): -1 en CUÁNTOS y, en las de cada uno, el
  // jugador (0 = J1). Fuera de ella, la última que se eligió.
  int jugador_formato() const { return jugadores_.seleccion() - 1; }

  // true desde que se empieza una partida: el menú principal ofrece CONTINUAR. También
  // tras cargar_partida(). La quitan DESCARTAR (en la pausa) y TERMINAR, en el fin; NUEVA
  // PARTIDA la cambia por otra sin preguntar.
  bool partida_en_curso() const { return en_curso_; }

  // En las pantallas DADO y MONEDA. El dado elegido y cuántos a la vez (paso 74.2) se
  // conservan en la RAM al salir y volver (no en la flash); las tiradas no: entrar desde
  // HERRAMIENTAS las borra (paso 36). dado_resultado() es el total de la tirada del dado (0 si
  // no hay) y dado_valor(i), el de cada dado (de 0 a dados() - 1). Cambiar de dado o de cuántos
  // borra la tirada y las últimas. moneda() solo vale si moneda_lanzada(). Las últimas tiradas
  // (ultimas()) son las totales del dado o, en la moneda, 1 = CARA y 0 = CRUZ; la que está
  // rodando aún no se enseña (ver tirada_vista()).
  TipoDado dado() const { return dado_tipo(dados_.seleccion()); }
  int dados() const { return cuantos_.seleccion() + 1; }
  int dado_resultado() const { return dado_resultado_; }
  int dado_valor(int i) const { return i >= 0 && i < DADOS_MAX ? resultados_[i] : 0; }
  bool moneda_lanzada() const { return moneda_lanzada_; }
  LadoMoneda moneda() const { return moneda_; }
  const UltimasTiradas &ultimas() const { return ultimas_; }

  // Textos de la pantalla DADO o MONEDA (en las demás, los de DADO), para VistaTirada,
  // en idioma().
  TextosTirada textos_tirada() const;

  // Avisa de que el resultado de la última tirada ya se ve en la pantalla: el .ino la
  // llama al acabar la animación. Hasta entonces el pie no enseña la tirada en curso (textos_tirada)
  // y volver a tocar tira otra vez cambiando esa, sin sumar al pie un resultado que nadie ha
  // visto. Al salir de la pantalla (o cambiar de dado o de cuántos) ya no queda nada por ver sin
  // llamarla: lo sabe el gestor.
  void tirada_vista() { tirada_por_ver_ = false; }

  // QUIÉN EMPIEZA (paso 56). El sorteo (ui/sorteo), que empieza de cero en cada visita ("?"),
  // con los jugadores de la partida en curso o, sin ella, los de NUEVA PARTIDA; y la config
  // de esos mismos jugadores, para sus colores (sorteo_config()). sorteo_visto(): el .ino
  // avisa de que el giro ya ha parado en el elegido (Girando -> Propuesto).
  const Sorteo &sorteo() const { return sorteo_; }
  const ConfigPartida &sorteo_config() const { return en_curso_ ? partida_.config() : config_; }
  void sorteo_visto() { sorteo_.visto(); }
  // true si la ruleta es la de quién empieza la partida con TURNOS (paso 59): la abren NUEVA
  // PARTIDA, REINICIAR y CONTINUAR sin turno, y confirmar pone el T1 (no es HERRAMIENTAS ni AL
  // AZAR).
  bool sorteo_de_turno() const { return sorteo_turno_; }
  // Quién ha abierto la ruleta (paso 74.6): el rótulo del disco y el "T1" de la que se ve.
  ModoSorteo sorteo_modo() const {
    return sorteo_turno_ ? ModoSorteo::Turnos
           : volver_sorteo_ == Pantalla::Partida ? ModoSorteo::AlAzar : ModoSorteo::QuienEmpieza;
  }

  // Quién hace lo que se apunte ahora en la fila (paso 68): o, el jugador (-1: nadie), y
  // por_turno si se ha deducido del turno. En uno por rival, el rival de la fila; en uno
  // atribuible, el elegido (Navegacion::atacante), nadie (NADIE) o, de serie, el que juega
  // si sigue en pie y no es la víctima (con TURNOS); en los demás, nadie.
  using Atacante = AtacanteFila;
  Atacante atacante() const;

  // Apuntar arrastrando (paso 58): si ahora se puede (en la partida, con FRENTE, MESA o DOS Y
  // DOS, en una fila de un contador por rival o, desde el paso 68, atribuible, y sin la espera
  // del fin; paso 68.a: también en FOCO, y en LISTA solo en uno atribuible). El .ino se lo dice
  // al receptor en cada vuelta (ReceptorTactil::permitir_arrastre): donde no, el táctil se porta
  // como en el paso 57. El arrastre en curso (ui/arrastre) y su contador, para pintar la
  // línea (pose_arrastre) y contarlo por el Serial.
  bool arrastre_posible() const;
  // FOCO (paso 69.6): el de arriba (el de la franja, ui/pagina_foco). Lo ponen empezar y
  // CONTINUAR (el que juega, o J1 sin TURNOS), PASAR, TURNO ATRÁS, tocar una tarjeta y el
  // arrastre (su origen). No se guarda. Sin víctima, la navegación está en él
  // (navegacion().jugador() == arriba()); con ella, la navegación es la víctima y atacante() es
  // él, elegido. En uno por rival, el rival de la fila (quien ataca).
  int arriba() const { return arriba_; }
  const Arrastre &arrastre() const { return arrastre_; }
  int arrastre_contador() const { return arrastre_contador_; }

  // Los marcadores de la partida en curso (paso 70, app/marcadores): quién tiene cada marca, el
  // valor de cada estado y quién tiene cada sí/no. Se vacían al empezar una partida (NUEVA
  // PARTIDA y REINICIAR); TURNO ATRÁS los deja como estaban al PASAR. No van en los bytes de la
  // partida: el .ino los guarda en su clave ("marcadores") con ella y, al arrancar, los vuelve a
  // poner con cargar_marcadores() tras cargar_partida() (si no valen para el juego, vacíos).
  const EstadoMarcadores &marcadores() const { return marcas_; }
  void cargar_marcadores(const EstadoMarcadores &e) {
    // Con la config de la partida (paso 70.1): un marcador inactivo con algo no vale.
    if (marcadores_validos(partida_.definicion(), partida_.config(), e)) {
      marcas_ = e;
    } else {
      marcadores_reiniciar(partida_.definicion(), marcas_);
    }
    marcas_instantanea_ = marcas_;
  }

  // El menú radial (paso 57): sus opciones (las de la partida en curso, al abrirlo) y la
  // marcada. Fuera de Radial, las de la última vez.
  const ListaRadial &radial() const { return radial_; }
  int radial_marca() const { return radial_marca_.seleccion(); }

  // El selector a pantalla completa (paso 69.3): para qué se ha abierto y sus opciones, con la
  // partida de ahora (con Atacante, selector_atacante() con la víctima de la fila y atacante()).
  PropositoSelector selector_proposito() const { return selector_proposito_; }
  ListaSelector selector() const;
  // Paso 70.5: el título del selector de un marcador (su nombre; con Atacante, nullptr).
  const char *selector_titulo() const;

  // Página a pantalla completa de la opción elegida (rediseño de los menús, paso 18), con
  // sus textos en idioma(): en el menú principal (con la config de NUEVA PARTIDA en el
  // resumen), en HERRAMIENTAS (con el dado elegido), en FORMATO (con la config en
  // edición) y en DISPOSITIVO (con los ajustes en edición), en JUGADORES (CUÁNTOS o el
  // jugador elegido, en su color de la config en edición), en la pausa y en el fin de la partida
  // (con su resultado, en los colores del ganador). En FORMATO › JUEGO, pagina_juego()
  // con el elegido; en Recibido, pagina_recibido() con el juego recibido; en Pregunta,
  // pagina_pregunta() con el preguntado (y su aviso, pregunta_con_aviso()); en
  // Confirmacion, pagina_confirmacion() (con confirmacion_con_aviso()). En la
  // partida,
  // el dado y la moneda (que tienen sus vistas), la del menú principal.
  // Las que llevan flechas llevan además la pista "gira el borde" (paso 53.7), siempre
  // desde el paso 60.1 (pagina_poner_pista()).
  PaginaMenu pagina() const;

private:
  // pagina() sin la pista "gira el borde".
  PaginaMenu pagina_sin_pista() const;
  Reaccion atender_menu(const Entrada &e);
  Reaccion atender_partida(const Entrada &e);
  Reaccion atender_herramientas(const Entrada &e);
  Reaccion atender_dado(const Entrada &e);
  Reaccion atender_moneda(const Entrada &e);
  Reaccion atender_sorteo(const Entrada &e);
  Reaccion atender_radial(const Entrada &e);
  // Paso 70: tocar el centro del radial con el marcador m marcado (su selector: un estado, sus valores
  // y NADA, desde el paso 72.4; una marca o un sí/no, a quién).
  void atender_marcador_radial(int m, Reaccion &r);
  // Paso 70.5 y 70.6: la marca m pasa a j (-1, a nadie). Si suma (Catán), antes cierra el cambio
  // de la rueda, resta lo suyo al que la pierde y lo suma al que la gana (lo que de verdad cambia,
  // por si satura), con un Cambio de historial por cada lado, sus cápsulas y comprobar_fin(). false
  // si ya la tenía j.
  bool pasar_marca(int m, int j, Reaccion &r);
  // El selector (paso 69.3): ver la tabla de gestor_pantallas.cpp.
  Reaccion atender_selector(const Entrada &e);
  // Abre el selector para p, encima de la partida (Clic).
  void abrir_selector(PropositoSelector p, Reaccion &r);
  // UNO (paso 69.3) y la cabecera de LISTA (paso 69.4): un toque en la píldora de un contador
  // atribuible. Con un solo rival en pie (paso 69.4; en el 69.3, con 2 jugadores) alterna ese
  // rival y NADIE, sin selector; con dos o más, abre el selector. false si no hace nada (no es
  // atribuible, o no queda ningún rival en pie y ya es NADIE).
  bool tocar_pildora(Reaccion &r);
  // La cabecera de LISTA en un contador por rival (paso 69.5: la píldora de quien ataca). Con
  // tres o más en pie, el selector sin NADIE (PropositoSelector::AtacanteRival: cualquiera en
  // pie, también la víctima); si no, la pareja al revés (quien ataca pasa a ser la víctima).
  void tocar_cabecera_rival(Reaccion &r);
  // La víctima que se le da a quien ataca cuando no hay otra (paso 69.5: al elegir de atacante a
  // la víctima en el selector, y al entrar en un contador por rival en el turno de la víctima):
  // la primera en pie que no es él; si no queda ninguna, la primera que no es él; -1 si no hay.
  int primera_victima(int atacante) const;
  // Al entrar en un contador por rival desde el radial (paso 69.5, en LISTA y UNO; FOCO, desde el
  // 69.6, lo hace con el de arriba: foco_ajustar): con TURNOS empezados, si la víctima de la navegación es el que
  // juega y no hay atacante elegido, la pareja que toca: el que juega ataca (atacante) a la
  // primera en pie que no es él (victima). false si no toca: entonces, rival_de_serie().
  bool pareja_del_turno(int &victima, int &atacante) const;
  // FOCO (paso 69.6): la víctima elegida (-1 sin ella; en uno por rival, la de la fila).
  int foco_victima() const;
  // Sube a j arriba (tocar su tarjeta): sin víctima; en uno por rival (paso 69.7), j ataca a la
  // misma víctima o, si era ella, a la primera en pie que no es él. Clic.
  void subir_arriba(int j, Reaccion &r);
  // Un toque en FOCO en (x, y): una tarjeta sube arriba; la franja, con víctima, la suelta.
  void tocar_foco(int x, int y, Reaccion &r);
  // Tras cambiar de contador desde el radial en FOCO: en uno por rival, el de arriba ataca (a la
  // víctima que hubiera, si sigue en pie, o a la primera en pie); en uno sin atacante, o
  // viniendo de uno por rival (arriba se queda quien atacaba), sin víctima.
  void foco_ajustar(bool venia_de_rival);
  // Un arrastre en la partida (paso 58): ver la tabla de gestor_pantallas.cpp.
  void atender_arrastre(const Entrada &e, Reaccion &r);
  // Los jugadores de la partida en curso que siguen en pie (bit j: Jj+1): AL AZAR y el
  // arrastre.
  uint8_t en_juego() const;
  // Abre el menú radial desde la partida, con la marca en el contador de la fila (Clic).
  void abrir_radial(Reaccion &r);
  // Abre la pausa en SEGUIR (Doble y guardar_partida_ya): mantener en la partida y MENÚ.
  void abrir_pausa(Reaccion &r);
  // Entra en DADO sin tiradas (con el dado de la otra vez); mantener vuelve a volver
  // (HERRAMIENTAS o, desde el menú radial, la partida).
  void ir_a_dado(Pantalla volver, Reaccion &r);
  // Paso 80: entra en la lista de SCROLLS (en el primero, sin abrir); mantener en ella vuelve a
  // volver (HERRAMIENTAS, en SCROLLS, o, desde el menú radial, la partida): volver_de_scrolls().
  void ir_a_scrolls(Pantalla volver, Reaccion &r);
  void volver_de_scrolls(Reaccion &r);
  // Entra en QUIÉN EMPIEZA, en "?", con los jugadores de sorteo_config(); mantener vuelve a
  // volver (HERRAMIENTAS o, desde AL AZAR del menú radial, la partida: entonces solo entran en
  // el sorteo los que siguen en pie, y confirmar vuelve a ella).
  void ir_a_sorteo(Pantalla volver, Reaccion &r);
  // La ruleta de quién empieza (paso 59), con todos los de la partida, en "?".
  void ir_a_sorteo_turno(Reaccion &r);
  // Con TURNOS, quién empieza (paso 85.4): con 2 o más, la ruleta; con 1 jugador no hay a quién
  // sortear: empieza el 0 y se pasa a la partida.
  void ir_a_quien_empieza(Reaccion &r);
  // HERRAMIENTAS (paso 85.4): DADO, MONEDA, QUIÉN EMPIEZA y SCROLLS, pero QUIÉN EMPIEZA no sale
  // con 1 jugador (sorteo_config()): el carrusel tiene 4 o 3 opciones. herramienta() es la que
  // da el índice i del carrusel con su tamaño actual; herramientas_poner() lo rehace (al entrar y
  // al volver) con o elegida, o la primera si ya no está.
  OpcionMenu herramienta(int i) const;
  void herramientas_poner(OpcionMenu o);
  // Empieza el turno de j (T1) y va a la partida, en su VIDAS (r.turno y guardar ya).
  void empezar_turno(int j, Reaccion &r);
  // Pone en marcha o para los relojes (app/turnos) según la pantalla (decisión 9: corren en la
  // partida, el menú radial, la pausa y las herramientas abiertas desde él; no en el menú, el
  // fin ni la ruleta de quién empieza; GUARDADO no los toca).
  void actualizar_reloj();
  Reaccion atender_pausa(const Entrada &e);
  // HISTORIAL (paso 60): entra desde volver (la pausa o el fin), en la fila de arriba.
  void abrir_historial(Pantalla volver, Reaccion &r);
  Reaccion atender_historial(const Entrada &e);
  Reaccion atender_fin(const Entrada &e);
  Reaccion atender_formato(const Entrada &e);
  // Paso 82.2: las páginas de NUEVA PARTIDA (ver la tabla de gestor_pantallas.cpp).
  Reaccion atender_nueva_partida(const Entrada &e);
  // Empieza la partida con edicion_ (paso 84.4: desde la última página de NUEVA PARTIDA o, si no
  // tiene ninguna, desde el menú).
  void empezar_nueva(Reaccion &r);
  // Pasa a config_ lo editado en edicion_ y pide guardarlo si ha cambiado (sin los nombres, que
  // van en su clave): lo comparten FORMATO y NUEVA PARTIDA al salir.
  void aplicar_edicion(Reaccion &r);
  Reaccion atender_contadores(const Entrada &e);
  // Paso 72.6: arma las opciones de la pausa y deja elegida elegida (SEGUIR si no está).
  void armar_pausa(OpcionMenu elegida);
  // Paso 72.6: aplica a la partida en curso los activables de edicion_partida_ (al salir de
  // CONTADORES): apunta lo que se apaga, lo pone a su inicio y rehace la rejilla; ver el .cpp.
  void aplicar_activables(Reaccion &r);
  Reaccion atender_jugadores(const Entrada &e);
  Reaccion atender_jugador(const Entrada &e);
  Reaccion atender_escribir(const Entrada &e);
  // Las opciones de NOMBRE del jugador nombre_jugador_, con la elegida en su nombre actual (o
  // en SIN NOMBRE si no tiene).
  void preparar_nombres();
  // Entra en el jugador j (paso 64) por su página p (0 NOMBRE, 1 COLOR), con preparar_nombres().
  void abrir_jugador(int j, int p, Reaccion &r);
  // Vuelve de dentro del jugador a su página de FORMATO › JUGADORES.
  void volver_a_jugador(Reaccion &r);
  // true si otro jugador que juega (no j) ya se llama n.
  bool nombre_de_otro(int j, const char *n) const;
  Reaccion atender_ajustes(const Entrada &e);
  Reaccion atender_recibido(const Entrada &e);
  Reaccion atender_conectar(const Entrada &e);
  Reaccion atender_scrolls(const Entrada &e);
  Reaccion atender_imprimiendo(const Entrada &e);
  // Tocar en las copias o REPETIR: pide imprimir el elegido y va (o se queda) en IMPRIMIENDO, con
  // el trabajo en Preparando.
  void pedir_impresion(Reaccion &r);
  // 0.83.0: los campos del scroll k (nullptr sin campos), cuál de ellos va en la página pg (1..; -1
  // si ninguno), poner las páginas y los valores del abierto (los recordados o los de inicio) y
  // recordar los de ahora.
  const CamposScroll *campos_de(int k) const;
  int campo_de_pagina(const CamposScroll &cs, int pg) const;
  void abrir_campos();
  void recordar_valores();
  Reaccion atender_pregunta(const Entrada &e);
  Reaccion atender_confirmacion(const Entrada &e);

  // Va a Pregunta sobre el juego k de la lista (copia su id y nombre): CAMBIAR, BORRAR y
  // VOLVER, en CAMBIAR; si k es el activo, sin CAMBIAR, en BORRAR.
  void preguntar(int k, Reaccion &r);

  // Tras un cambio de la rueda en la partida, con partida_resultado(): si ha acabado (uno
  // o ninguno en pie, o alguno en la meta, paso 49) y no se ha avisado ya con ese mismo
  // resultado (aviso_), pide la espera del fin (fin_pendiente; la pantalla no cambia: el
  // fin lo enseña confirmar_fin()). Si sigue en curso, olvida el aviso y quita la espera
  // si la había (fin_cancelado). La vibración es la del giro (Clic, o Doble con letal o
  // meta).
  void comprobar_fin(Reaccion &r);

  // Da la partida por acabada (DESCARTAR y TERMINAR): ya no hay partida en curso, el menú
  // pierde CONTINUAR y queda en NUEVA PARTIDA (lo más probable después), va a él y pide
  // borrarla de la flash (borrar_partida), para que al apagar no vuelva. Sin vibrar: cada
  // llamada elige cómo. como (paso 60): cómo se cierra su historial (DESCARTADA con
  // DESCARTAR, ACABADA con TERMINAR).
  void terminar_partida(Reaccion &r, EstadoCierre como);

  // Paso 60: cierra el grupo de giros de la rueda (cambio()): lo apunta en el historial (un
  // Cambio, su Efecto y quién ha caído o vuelto desde que empezó) y lo olvida. Es el único
  // sitio que olvida el cambio acumulado: se llama con cualquier entrada que no sea la rueda,
  // al cambiar de pantalla, al empezar o cargar una partida y con olvidar_cambio().
  void cerrar_cambio();
  // Al entrar en un contador por rival desde el radial (paso 68): el rival que se elige, el
  // atacante elegido o, si no hay, el que juega (si no es la víctima); -1, el primero.
  int rival_de_serie() const;
  // Apunta un evento de tipo t (con el momento de ahora: el reloj de la partida y el turno).
  void apuntar(Evento e);
  Evento evento_ahora(TipoEvento t) const;
  // Paso 71: apunta que el marcador m ha cambiado (un Marcador, app/historial.h): j, el dueño
  // nuevo de una marca o el jugador de un sí/no (-1: nadie); de, el dueño de antes de una marca
  // (-1: nadie); v, el valor de un estado (-1: quitado), 1/0 en un sí/no o -1 en una marca.
  // Antes cierra el grupo de giros abierto (cerrar_cambio()): si no, saldría detrás de la marca
  // con un t menor, y el lector del historial corta si el tiempo baja.
  void apuntar_marcador(int m, int j, int de, int v);
  // Cierra el historial de la partida en curso, si está activo, como e.
  void cerrar_historial(EstadoCierre e);

  // Entra en FORMATO, en JUEGO (con el activo elegido), con la config de NUEVA PARTIDA en
  // edición.
  void ir_a_formato(Reaccion &r);

  // Busca el activo (el juego de la definición) en juegos_ y, si no está, lo añade en su
  // sitio con los nombres de la definición; lo elegido vuelve a él.
  void poner_activo();

  // Cambia a p y lo apunta en r.
  void ir_a(Pantalla p, Reaccion &r);

  // Opción elegida ahora en el menú principal.
  OpcionMenu opcion_menu() const;

  // Rehace el carrusel del menú principal con las opciones que tocan (con o sin
  // CONTINUAR) y elige o. Si o no está entre ellas, elige la primera.
  void elegir_en_menu(OpcionMenu o);

  // Empieza la partida de cero, vuelve a J1 VIDAS, la marca en curso, va a ella y pide
  // guardarla ya (sin vibrar: cada llamada elige cómo) y olvida el aviso del fin
  // (aviso_) y su espera (fin_pendiente_). Con nueva, es una partida nueva
  // con config_ (NUEVA PARTIDA); si no, se reinicia la que hay con su propia config
  // (REINICIAR).
  void empezar_partida(Reaccion &r, bool nueva);

  // En este orden: nav_ se construye con la config de partida_, así que partida_ tiene
  // que ir antes (los miembros se construyen en el orden en que se declaran).
  Pantalla pantalla_ = Pantalla::MenuPrincipal;
  ConfigPartida config_;    // la de NUEVA PARTIDA
  Partida partida_;
  Navegacion nav_;
  bool en_curso_ = false;
  Carrusel menu_;           // selección del menú principal: se conserva al volver a él
  Carrusel pausa_;          // se vuelve a SEGUIR cada vez que se abre la pausa; con tope
  Carrusel fin_;            // se vuelve a RESULTADO cada vez que se llega al fin; con tope
  // El resultado (partida_resultado()) de la última vez que se enseñó el fin
  // (confirmar_fin()); EnCurso si no se ha enseñado o luego la partida volvió a seguir.
  // Tras CORREGIR, seguir sumando con el mismo resultado no vuelve a esperar ni a
  // enseñarlo; si cambia (resucita uno y vuelve a caer, cae el último, otro llega a la
  // meta o gana otro) sí. Hasta el paso 49 era cuántos quedaban en pie: ahora, en Magic,
  // también avisa si con los mismos en pie cambia el ganador.
  ResultadoPartida aviso_;
  // true mientras se espera para enseñar el fin (ver fin_pendiente()).
  bool fin_pendiente_ = false;
  // true desde confirmar_fin() hasta desbloquear_fin() (ver fin_bloqueado()).
  bool fin_bloqueado_ = false;
  // Cambio acumulado de la rueda en la celda (ver cambio()).
  int cambio_ = 0;
  int cambio_efecto_ = 0;   // el de su efecto (ver cambio_efecto())
  // El grupo de giros en curso (paso 60): de qué celda, a qué contador va su efecto (-1 sin
  // él), quién seguía en pie al empezar y el momento del último giro.
  struct GrupoCambio {
    bool activo = false;
    int jugador = 0;
    Contador contador;
    int destino = -1;
    uint8_t en_pie = 0;
    uint32_t t_s = 0;
    int turno = 0;
    Atacante atacante;    // paso 68: quién lo hace, al empezar el grupo
    bool nadie = false;   // NADIE estaba puesto: al cerrar, vuelve a lo deducido (D3)
  };
  GrupoCambio grupo_;
  Historial *historial_ = nullptr;
  // Los de siempre (paso 62, ver recientes()) y si han cambiado desde el último guardar_nombres.
  NombresRecientes recientes_;
  bool recientes_cambiados_ = false;
  AnchoTexto ancho_ = nullptr;
  // Dentro de un jugador (paso 64): la página (0 NOMBRE, 1 COLOR, con tope). NOMBRE (paso 62):
  // las opciones (un nombre; "" SIN NOMBRE; NUEVO, la última, aparte) y la elegida (con tope);
  // la recreativa y su aviso.
  Carrusel jugador_{JUGADOR_PAGINAS, 0, false};
  static constexpr int NOMBRE_OPCIONES_MAX = 1 + NOMBRES_RECIENTES + 2;
  char nombre_opciones_[NOMBRE_OPCIONES_MAX][NOMBRE_TAM] = {};
  int n_nombre_opciones_ = 0;   // sin contar NUEVO
  Carrusel nombre_sel_{1, 0, false};
  int nombre_jugador_ = 0;
  EscribirNombre escribir_;
  bool repetido_ = false;
  // TURNO ATRÁS (paso 60, decisión 8b): los contadores de todos al PASAR (un nivel; no se
  // guarda) y los cambios apuntados desde entonces.
  EstadoJugador instantanea_[JUGADORES_MAX] = {};
  int cambios_turno_ = 0;
  // Los marcadores (paso 70, ver marcadores()) y su foto al PASAR, para TURNO ATRÁS.
  EstadoMarcadores marcas_;
  EstadoMarcadores marcas_instantanea_;
  // HISTORIAL (paso 60): la fila elegida (con tope), turno o tiempo, y adónde vuelve.
  Carrusel historial_sel_{1, 0, false};
  bool historial_tiempo_ = false;
  Pantalla volver_historial_ = Pantalla::Pausa;
  // FORMATO y DISPOSITIVO. Se cambian copias y no config_ ni ajustes_ directamente: así,
  // al salir, se sabe si algo ha cambiado (y solo entonces se gasta una escritura en la
  // flash). Cada una por su lado: cambiar el brillo no reescribe la config.
  Carrusel formato_;        // fila de FORMATO: se vuelve a JUEGO cada vez que se entra
  Carrusel nueva_{1, 0, false};   // página de NUEVA PARTIDA (paso 82.2): se vuelve a la primera
                                  // cada vez que se entra; con tope
  ConfigPartida edicion_;   // copia de config_ al entrar, con los cambios de la rueda
                            // (también los de JUGADORES, que vuelve a FORMATO sin guardar)
  Carrusel contadores_;     // fila de CONTADORES: se vuelve a la primera cada vez que se entra
  Carrusel jugadores_;      // página de FORMATO › JUGADORES (paso 62): 0 CUÁNTOS y 1..n cada
                            // jugador; se vuelve a CUÁNTOS cada vez que se entra
  Carrusel filas_ajustes_;  // fila de DISPOSITIVO: se vuelve a BRILLO al entrar
  AjustesPantalla ajustes_;          // los de la pantalla (cargar_ajustes)
  AjustesPantalla edicion_ajustes_;  // copia de ajustes_ al entrar, como edicion_
  // HERRAMIENTAS. El dado elegido se conserva entre visitas (en la RAM): si se vuelve a
  // tirar, lo normal es querer el mismo. Las tiradas se borran al entrar (paso 36).
  FuenteAleatoria fuente_;
  Carrusel herramientas_;   // DADO o MONEDA
  Carrusel dados_;          // tipo de dado, en el orden de TipoDado (D20 al empezar)
  Carrusel cuantos_;        // cuántos dados a la vez menos uno (paso 74.2: 1 al empezar, tope
                            // en 1 y DADOS_MAX; deslizar a los lados, izquierda = uno más)
  int dado_resultado_ = 0;  // el total de la tirada; 0: aún no se ha tirado
  int resultados_[DADOS_MAX] = {};   // el de cada dado de la última tirada
  UltimasTiradas ultimas_;  // las del pie (dado) o las fichas (moneda), con la que rueda
  bool moneda_lanzada_ = false;
  LadoMoneda moneda_ = LadoMoneda::Cara;
  // true desde un toque hasta tirada_vista() o hasta salir: la última tirada aún no se
  // ha visto (se está animando). Basta uno para el dado y la moneda: solo hay una
  // pantalla de tirada a la vez y salir de ella lo pone a false.
  bool tirada_por_ver_ = false;
  // Apuntar arrastrando (paso 58): el arrastre en curso y su contador por rival (el de la
  // fila al empezar).
  Arrastre arrastre_;
  int arrastre_contador_ = -1;
  uint32_t arrastre_desde_ = 0;   // ahora_ al empezar (paso 69.6, D10)
  int arriba_ = 0;                // FOCO (paso 69.6): ver arriba()
  // QUIÉN EMPIEZA (paso 56): el sorteo y adónde vuelve mantener.
  Sorteo sorteo_;
  Pantalla volver_sorteo_ = Pantalla::Herramientas;
  // DADO (paso 57): adónde vuelve mantener (HERRAMIENTAS o, desde el menú radial, la partida).
  Pantalla volver_dado_ = Pantalla::Herramientas;
  // El menú radial (paso 57): sus opciones y la marcada (con vuelta: sin tope, decisión del
  // autor; cada paso, Clic).
  ListaRadial radial_;
  Carrusel radial_marca_{1, 0, true};
  // El selector (paso 69.3): para qué se ha abierto (sus opciones salen de la partida).
  PropositoSelector selector_proposito_ = PropositoSelector::Atacante;
  int selector_marcador_ = -1;   // paso 70.5: con Marca, SiNo o Estado (72.4), de qué marcador
  CapsulasCambio capsulas_marca_;   // paso 70.6: ver capsulas()
  // Los turnos (paso 59): el turno y los relojes de la partida en curso, y el último tic().
  Turnos turnos_;
  uint32_t ahora_ = 0;
  bool sorteo_turno_ = false;   // la ruleta es la de quién empieza (sorteo_de_turno())
  bool pausa_con_anterior_ = false;   // la pausa lleva TURNO ATRÁS (al abrirla)
  // Las opciones de la pausa (paso 72.6): se arman al abrirla (armar_pausa), según haya TURNO
  // ATRÁS y contadores activables. Con todo, 7.
  static constexpr int PAUSA_OPCIONES_MAX = 7;
  static_assert(PAUSA_OPCIONES_MAX <= MENU_OPCIONES_MAX, "la pausa no cabe");
  OpcionMenu pausa_ops_[PAUSA_OPCIONES_MAX] = {};
  int pausa_n_ = 0;
  // CONTADORES desde la pausa (paso 72.6): la copia de la config de la partida que edita la rueda
  // (los activables) y que aplicar_activables() pone al salir.
  bool contadores_partida_ = false;
  ConfigPartida edicion_partida_;
  // FORMATO › JUEGO (paso 48.8): los juegos que valen (cargar_catalogo()), cuál es el
  // activo y cuál se ha elegido con la rueda (con tope: es un valor, no un menú; vuelve
  // al activo al entrar en FORMATO, al deslizar a otra fila y al salir).
  JuegoElegible juegos_[JUEGOS_MAX];
  int n_juegos_ = 0;
  int juego_activo_ = 0;
  Carrusel juego_elegido_{1, 0, false};
  // GUARDADO (paso 48.7): el nombre del juego recibido y la pantalla a la que se vuelve.
  char recibido_nombre_[JUEGO_NOMBRE_MAX + 1] = {};
  // El nombre del juego con el que se reinicia (CAMBIANDO).
  char cambiando_nombre_[JUEGO_NOMBRE_MAX + 1] = {};
  Pantalla antes_recibido_ = Pantalla::MenuPrincipal;
  // La pregunta de Bluetooth (paso 77): la pantalla a la que se vuelve; y lo que enseña la
  // página BLUETOOTH de DISPOSITIVO (el nombre, "ORBE-XXXX", y si hay alguien aceptado).
  Pantalla antes_conectar_ = Pantalla::MenuPrincipal;
  char ble_nombre_[16] = {};
  bool ble_conectada_ = false;
  bool tiene_ble_ = true;   // usar_ble(); cuántas filas tiene DISPOSITIVO: ajustes_filas()
  int ajustes_filas() const { return tiene_ble_ ? AJUSTES_FILAS : AJUSTES_FILAS - 2; }
  // Scrolls (fases 4 y 5): la lista del .ino (poner_scrolls()), el elegido (con tope), si está
  // abierto, sus copias (de 1 a TRABAJO_COPIAS_MAX, con tope), el que se imprime y cómo va; y lo
  // que enseña DISPOSITIVO › IMPRESORA.
  const ListaScrolls *scrolls_ = nullptr;
  Carrusel scroll_sel_{1, 0, false};
  bool scroll_abierto_ = false;
  // Paso 80: adónde vuelve mantener en la lista (HERRAMIENTAS o, desde el menú radial, la partida).
  Pantalla volver_scrolls_ = Pantalla::Herramientas;
  Carrusel copias_{TRABAJO_COPIAS_MAX, 0, false};
  // 0.83.0: los campos de cada scroll (poner_scrolls()), la página del abierto, los valores
  // elegidos de sus campos y lo recordado de los últimos (id y CRC; el más viejo se sustituye).
  const CamposScroll *campos_ = nullptr;
  Carrusel pagina_scroll_{1, 0, false};
  int32_t valores_[SCROLL_CAMPOS_MAX] = {};
  struct ValoresRecordados {
    char id[SCROLL_ID_MAX + 1] = "";
    uint32_t crc = 0;
    int32_t v[SCROLL_CAMPOS_MAX] = {};
  };
  ValoresRecordados recordados_[SCROLLS_MAX];
  int recordado_sig_ = 0;
  FichaScroll impreso_;
  int impreso_indice_ = 0;
  EstadoImpresion impresion_;
  char imp_nombre_[IMPRESORA_NOMBRE_TAM] = {};
  bool imp_buscando_ = false;
  FalloTrabajo imp_fallo_ = FalloTrabajo::Ninguno;
  // La pregunta de FORMATO › JUEGO (paso 53.2): de qué juego, si era el activo, sus
  // respuestas y la elegida (con tope: dar la vuelta sin querer, de CAMBIAR, dejaría
  // elegida VOLVER). Y la confirmación del borrado: NO o SÍ, también con tope (de NO, la
  // vuelta dejaría elegido SÍ).
  JuegoElegible preguntado_;
  bool preguntado_activo_ = false;
  RespuestaJuego respuestas_[PAGINA_PREGUNTA_RESPUESTAS_MAX] = {RespuestaJuego::Volver};
  Carrusel respuesta_{1, 0, false};
  Carrusel confirmacion_{PAGINA_CONFIRMACION_OPCIONES, 0, false};
};
