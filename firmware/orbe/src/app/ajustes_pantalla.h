// ajustes_pantalla.h — Ajustes de la pantalla que elige el usuario: el brillo y cuándo
// se atenúa y se apaga sola. Se cambian en el menú (ajustes_sumar) y se guardan en la
// flash con su propia clave (ver guardado.h).
// No depende de Arduino ni de ESP-IDF: así se puede probar en el PC (pruebas/).
//
// Los tiempos no se guardan en milisegundos sino como un índice en una lista cerrada
// (15 S, 30 S, 1 MIN, NUNCA…): la rueda salta de una opción a la siguiente, cada
// opción cabe en un byte y no hay valores raros que validar.
//
// bateria_porcentaje dice si se ve la batería (icono y %). Con NO no se ve nada, salvo
// el aviso de batería crítica (ver formato_bateria.h). El nombre viene de cuando solo
// ocultaba el %; se queda así para no tocar el guardado.
//
// idioma es el de los textos (app/idioma.h). Se guarda con el resto desde la versión 3
// de los ajustes; se elige en DISPOSITIVO desde el paso 34.
//
// Del paso 53.6 al 60 hubo un ajuste para quitar el arco "gira el borde"; desde el
// paso 60.1 el arco sale siempre y su sitio en el menú es VERSIÓN, una fila que no es un
// ajuste (AjustePantalla::Version). En el guardado su byte se queda (ver guardado.h).
//
// IMPRESORA (Scrolls, fases 4 y 5), antes de VERSIÓN, tampoco es un ajuste: enseña la impresora
// recordada (su propia clave, app/impresora_recordada) y tocar busca otra. No toca los bytes de
// los ajustes.
//
// bluetooth (paso 77, ajustes v5) dice si la placa se anuncia por Bluetooth LE (hw/ble). De serie,
// NO: es un radio que nadie ha pedido y cuesta RAM. Se elige en DISPOSITIVO › BLUETOOTH; que se
// encienda o apague la radio de verdad lo decide el .ino con AjusteBle (app/enlace_ble.h), con
// antirrebote.
//
// vibracion (paso 82.1, ajustes v6) dice si la placa vibra. De serie, SÍ. Con NO no vibra nada
// (ni la rueda, ni los topes, ni el dado), salvo la alerta de batería crítica, que se da siempre
// (como hace BATERÍA en NO con su aviso). Quién lo mira: la puerta vibrar() del .ino.

#pragma once

#include <stdint.h>

#include "config_partida.h"   // ResultadoAjuste
#include "idioma.h"

// Brillo en niveles, de menos a más. Cada nivel tiene su PWM (ajustes_brillo_pwm).
constexpr int AJUSTES_BRILLO_MIN = 1;
constexpr int AJUSTES_BRILLO_MAX = 5;
constexpr int AJUSTES_BRILLO_DEFECTO = 4;
// Nivel de la pantalla atenuada (ver ajustes_brillo_atenuado).
constexpr int AJUSTES_BRILLO_ATENUADO = AJUSTES_BRILLO_MIN;

// Opciones de ATENUAR: 15 S, 30 S, 1 MIN, NUNCA (índices 0..3).
constexpr int AJUSTES_ATENUAR_OPCIONES = 4;
constexpr int AJUSTES_ATENUAR_DEFECTO = 1;   // 30 S

// Opciones de APAGAR: 1 MIN, 2 MIN, 5 MIN, 10 MIN, NUNCA (índices 0..4).
constexpr int AJUSTES_APAGAR_OPCIONES = 5;
constexpr int AJUSTES_APAGAR_DEFECTO = 1;    // 2 MIN

// Si se ve la batería (SÍ) o solo el aviso de batería crítica (NO).
constexpr bool AJUSTES_BATERIA_PORCENTAJE_DEFECTO = true;   // SÍ

// El Bluetooth (paso 77): de serie, apagado.
constexpr bool AJUSTES_BLUETOOTH_DEFECTO = false;   // NO

// La vibración (paso 82.1): de serie, encendida (como siempre había sido).
constexpr bool AJUSTES_VIBRACION_DEFECTO = true;   // SÍ

struct AjustesPantalla {
  int brillo = AJUSTES_BRILLO_DEFECTO;    // AJUSTES_BRILLO_MIN..AJUSTES_BRILLO_MAX
  int atenuar = AJUSTES_ATENUAR_DEFECTO;  // índice, 0..AJUSTES_ATENUAR_OPCIONES - 1
  int apagar = AJUSTES_APAGAR_DEFECTO;    // índice, 0..AJUSTES_APAGAR_OPCIONES - 1
  bool bateria_porcentaje = AJUSTES_BATERIA_PORCENTAJE_DEFECTO;   // true = se ve la
                                                                  // batería
  Idioma idioma = IDIOMA_DEFECTO;
  bool bluetooth = AJUSTES_BLUETOOTH_DEFECTO;   // true = la placa se anuncia por BLE (paso 77)
  bool vibracion = AJUSTES_VIBRACION_DEFECTO;   // true = la placa vibra (paso 82.1)

  bool operator==(const AjustesPantalla &) const = default;   // campo a campo
};

// Las filas de DISPOSITIVO, en el orden en que salen en el menú.
// Idioma, desde el paso 34; Bluetooth, desde el 77. La última, Version (paso 60.1, en el sitio de
// la del arco del 53.6), no es un ajuste: solo enseña la versión de Orbe y la del juego
// (ui/pagina_menu.h). Version es siempre la última: lo nuevo va delante. El número de la fila
// no se guarda en ningún sitio (se guardan los campos de AjustesPantalla), así que mover Version
// no rompe nada guardado.
// Impresora (Scrolls, fases 4 y 5), tampoco un ajuste, va justo antes de Version.
// Vibracion (paso 82.1) va tras Apagar y antes de Bateria: así sigue antes de Bluetooth, y la
// cuenta del gestor que salta BLUETOOTH e IMPRESORA en las placas sin BLE (desde Bluetooth en
// adelante) no cambia.
enum class AjustePantalla {
  Brillo, Atenuar, Apagar, Vibracion, Bateria, Idioma, Bluetooth, Impresora, Version
};

// Devuelve a con cada campo dentro de su rango (acotado; el idioma, si no es uno de los
// que hay, pasa al de serie: entre idiomas no hay "el más cercano").
AjustesPantalla ajustes_normalizados(AjustesPantalla a);

// Cambia el ajuste cual de a con pasos de la rueda (+ = más brillo o más tiempo), de 1
// en 1 y saturando en los extremos, como los números de config_sumar: Tope si choca con
// un límite, aunque se haya movido algo por el camino. NUNCA es la última opción de
// cada lista (la de "más tiempo"). En VIBRACIÓN, BATERÍA y BLUETOOTH, + = SÍ y - = NO, como VENENO en
// config_sumar (Tope si ya estaba). En IDIOMA, de uno en uno por el orden de Idioma,
// con tope en el primero y el último (no da la vuelta: con dos, como un sí/no). En
// IMPRESORA y VERSIÓN, que no son ajustes, SinCambio siempre (girar no vibra, como en COLORES).
// Antes normaliza a.
ResultadoAjuste ajustes_sumar(AjustesPantalla &a, AjustePantalla cual, int pasos);

// PWM de la retroiluminación (0..255) para un nivel de brillo (se acota a su rango).
uint8_t ajustes_brillo_pwm(int nivel);

// PWM de la pantalla atenuada: el del nivel AJUSTES_BRILLO_ATENUADO, o el del brillo
// elegido si fuese menor (con el mínimo en 1, ahora siempre es el del nivel 1).
uint8_t ajustes_brillo_atenuado(const AjustesPantalla &a);

// Milisegundos de cada opción (el índice se acota). 0 = nunca.
uint32_t ajustes_atenuar_ms(int indice);
uint32_t ajustes_apagar_ms(int indice);

// Los dos tiempos de unos ajustes, en milisegundos (0 = nunca).
// Es un struct propio y no TiemposInactividad (ui/inactividad.h) porque app/ no puede
// depender de ui/: el .ino copia estos dos números en un TiemposInactividad.
struct TiemposPantalla {
  uint32_t atenuar_ms;
  uint32_t apagar_ms;
};
TiemposPantalla ajustes_tiempos(const AjustesPantalla &a);
