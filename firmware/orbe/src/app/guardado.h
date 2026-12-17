// guardado.h — Convierte la configuración, la partida y los ajustes de la pantalla a
// bytes y de vuelta, para que otro módulo los guarde en la flash (NVS) y sobrevivan a
// un apagado.
// Aquí no se toca la flash: solo se traduce a bytes. No depende de Arduino ni de
// ESP-IDF: así se puede probar en el PC (pruebas/).
//
// Por qué un formato propio y no copiar el struct tal cual (memcpy): el compilador
// puede meter relleno entre campos y el orden de los bytes de un int depende de la
// CPU. Si un día cambia el struct, el compilador o la placa, unos bytes copiados a
// pelo se leerían mal sin avisar. Escribiendo campo a campo y byte a byte, el formato
// queda fijado aquí y las pruebas lo comprueban byte por byte.
//
// Todos los números van en little-endian (el byte bajo primero). El primer byte de
// cada clave es la versión de su formato: si un día cambia, se sube y los datos viejos
// se rechazan en vez de leerse mal; salvo los ajustes, cuyas versiones anteriores se siguen
// leyendo y se migran (ver más abajo) para no perder lo que eligió el usuario. Cada
// clave lleva su propia versión
// (GUARDADO_VERSION para la configuración y la partida, GUARDADO_AJUSTES_VERSION para
// los ajustes): así, añadir o cambiar los ajustes no invalida la configuración ni la
// partida que el usuario ya tiene guardadas, y al revés.
//
// Sin CRC ni suma de control propia: NVS ya guarda cada entrada con su CRC32 y no
// devuelve datos dañados. Aun así, decodificar valida cada campo, por si los bytes
// son de otra versión del firmware o de otra cosa.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "ajustes_pantalla.h"
#include "config_partida.h"
#include "partida.h"
#include "turnos.h"

// La 2 añadió la disposición (VISTA) al final de la configuración, la 3, el color de
// cada jugador (paso 32), la 4, el impuesto de comandante (paso 42), y la 5, TURNOS (paso
// 59: un byte al final de la configuración y, en la partida, además, el bloque del turno).
// Las anteriores a la 3 no se migran: se rechazan como cualquier otra versión desconocida
// (solo había un dispositivo de pruebas): al arrancar se empieza con la config de serie y
// sin partida guardada. La 4 sí se migra (la config y la partida: ver más abajo).
constexpr uint8_t GUARDADO_VERSION = 5;          // configuración y partida
constexpr uint8_t GUARDADO_AJUSTES_VERSION = 6;  // ajustes de la pantalla (3: idioma;
                                                 // 4: el byte 6, paso 53.6; 5: el byte 6 es
                                                 // BLUETOOTH, paso 77; 6: el byte 7,
                                                 // VIBRACIÓN, paso 82.1)

// La configuración v3 de Magic sí se sigue leyendo (paso 42), para no perder lo elegido en
// FORMATO (jugadores, vidas, VISTA, colores): mide lo mismo que la v4 y solo cambia el
// byte de los activables (bit 0 veneno y bit 1 comandante, que pasa al bit 2), con el
// impuesto en NO. Solo al leer: lo guardado sigue en v3 hasta que se guarda FORMATO, sin
// escribir en la flash porque sí. La partida v3 no se migra: mide 38 bytes, no 42, y una
// partida a medias justo al grabar el firmware es un caso raro y que dura poco.
// Desde la v5, la v3 de Magic mide lo que la v4 (guardado_config_v4_tam): pasa por la v4.
constexpr uint8_t GUARDADO_CONFIG_V3 = 3;
constexpr size_t GUARDADO_CONFIG_V3_TAM = 10;
constexpr size_t GUARDADO_CONFIG_V3_BITS = 4;   // el byte de los activables

// --- Configuración y partida: un formato que sale de la definición del juego ---
// Desde el paso 37.3, qué bytes lleva la configuración y la partida lo dice la
// definición del juego (app/juego.h), no este fichero: cada contador con ajuste ocupa
// su sitio en la configuración, y cada contador, su sitio en el bloque de jugador. Con la
// de Magic sale la versión 5, de 11 y 55 bytes (prueba_guardado lo comprueba byte a byte).
// Cambiar en el JSON los contadores,
// su orden, sus ajustes o un rango (de caber en 0..255 a no caber) cambia lo que se guarda,
// pero no hay que subir GUARDADO_VERSION: cambia la huella del juego y, al arrancar, lo
// guardado con la anterior se descarta (paso 48.5; docs/development.md, «What is saved»).
// GUARDADO_VERSION solo sube si cambia cómo escribe este fichero la configuración o la
// partida (como en el paso 59).
// El paso 70.1 tampoco la sube, aunque los bits de los marcadores activables entran en el byte
// de los activables (y un juego que no tenía ninguno, como Catán, gana ese byte): darle "setting"
// a un marcador cambia el JSON y con él la huella, así que lo guardado antes se descarta y se
// arranca con config_de_serie. Con Magic siguen siendo 11 y 55 bytes (ya tenía el byte).
//
// Configuración (en Magic, 11 bytes):
//   bytes  campo
//   1      versión        GUARDADO_VERSION (5)
//   1      jugadores      JUGADORES_MIN..JUGADORES_MAX (y los del juego)
//   2 × n  inicios        uno por contador con ajuste Inicio, en el orden de la
//                         definición: su valor, sin signo, little-endian, en el rango del
//                         ajuste (Magic: las vidas, 1..999)
//   1      activables     solo si hay alguno con ajuste Activable: un bit por cada uno,
//                         en orden desde el bit 0 (Magic: bit 0 veneno, bit 1
//                         impuesto, bit 2 comandante) y, detrás, desde el paso 70.1, uno
//                         por cada marcador activable, en su orden (Magic: bits 3 a 6, el
//                         monarca, la iniciativa, el día y la noche y la bendición); los
//                         demás bits a 0
//   1      disposicion    0..DISPOSICIONES - 1 (el número de Disposicion)
//   4      colores        J1..J4, 0..CONFIG_COLORES - 1 (índice de la paleta), los 4
//                         distintos entre sí (también los de los que no juegan: son los
//                         que tendrán si entran)
//   1      turnos         0x01 = SÍ, 0x00 = NO (paso 59; cualquier otro se rechaza)
// En Magic: 0 versión, 1 jugadores, 2-3 vidas de inicio, 4 banderas, 5 disposición, 6-9
// colores, 10 turnos.
//
// Partida (en Magic, 55 bytes): la versión, la configuración igual que arriba sin su
// versión (con ella Partida se construye igual), JUGADORES_MAX bloques de jugador y el
// bloque del turno (paso 59).
// Bloque de jugador: cada contador en el orden de la definición, en 1 byte (u8) si su
// rango cabe en 0..255 y en 2 (con signo, complemento a 2, little-endian) si no; los de
// por rival, JUGADORES_MAX casillas seguidas (la del rival 0, 1, …). En Magic, 8 bytes:
//   0    2      vidas          -99..999
//   2    1      veneno         0..99 (0 si el veneno está desactivado)
//   3    1      impuesto       0..20 (0 si el impuesto está desactivado)
//   4    4      comandante     0..99 por rival 0..3
// Bloque del turno (GUARDADO_TURNO_TAM, 12 bytes; app/turnos, EstadoTurnos):
//   0    1      empezó         0..jugadores - 1, o 0xFF sin turno
//   1    1      juega          0..jugadores - 1, o 0xFF sin turno
//   2    2      número         1..TURNOS_NUMERO_MAX (u16 LE); 0 sin turno
//   4    4      partida_s      lo que lleva la partida, en s (u32 LE): cualquiera
//   8    4      turno_s        lo que lleva el turno, en s (u32 LE); 0 sin turno
// Sin TURNOS, o con TURNOS y la ruleta aún sin confirmar, la única forma es sin turno (0xFF,
// 0xFF, 0, la duración, 0): turnos_valido(). Lo de TURNO ANTERIOR no se guarda (decisión 8b).
// En Magic: 0 versión, 1-10 configuración, 11-18 jugador 0, 19-26 jugador 1, 27-34
// jugador 2, 35-42 jugador 3, 43-54 el turno.
// Lo que la partida no usa va a 0: el bloque entero de los jugadores que no juegan, la
// casilla propia de un contador por rival, la de los rivales que no juegan y los
// contadores desactivados. Así cada partida tiene una sola forma de escribirse.
// Se guardan siempre los 4 jugadores para que el tamaño sea fijo para cada juego (solo
// unos bytes de más por jugador que falte) y no cambie con la configuración.

constexpr size_t GUARDADO_TURNO_TAM = 12;

// Lo más que puede ocupar cada una, con cualquier definición (los búferes).
constexpr size_t GUARDADO_CONFIG_MAX = 1 + 1 + 2 * CONTADORES_MAX + 1 + 1 + JUGADORES_MAX + 1;
constexpr size_t GUARDADO_PARTIDA_MAX = GUARDADO_CONFIG_MAX +
                                        JUGADORES_MAX * (2 * CONTADORES_MAX * JUGADORES_MAX) +
                                        GUARDADO_TURNO_TAM;

// Lo que ocupan con la definición def (Magic: 11 y 55).
size_t guardado_config_tam(const DefinicionJuego &def);
size_t guardado_partida_tam(const DefinicionJuego &def);

// Lo que ocupaban en la v4 (paso 59: la v5 añade el byte de TURNOS a la configuración y, a la
// partida, ese byte y el bloque del turno; Magic: 10 y 42). almacen_leer() exige el tamaño
// exacto: el .ino prueba primero el de la v5 y luego este. Una config v4 (y la v3 de Magic)
// se lee con TURNOS en NO; una partida v4, con TURNOS en NO, sin turno y con la duración a 0.
// Solo al leer: se escriben en la v5 la próxima vez que se guardan.
size_t guardado_config_v4_tam(const DefinicionJuego &def);
size_t guardado_partida_v4_tam(const DefinicionJuego &def);

// Escribe c, con el formato de def, en bytes (capacidad bytes como mucho) y devuelve
// cuántos ha escrito (guardado_config_tam(def)), o 0 sin escribir nada si bytes es nulo o
// no cabe. Si c trae valores fuera de rango, se guarda normalizada (ver
// config_normalizada), igual que la usaría Partida: lo escrito siempre se puede leer.
size_t guardado_codificar_config(const DefinicionJuego &def, const ConfigPartida &c,
                                 uint8_t *bytes, size_t capacidad);

// La versión más antigua de la configuración que se sigue leyendo, migrándola (paso 76): la tabla
// de versiones está en guardado.cpp. Con GUARDADO_VERSION, el rango que recorre el .ino.
constexpr uint8_t GUARDADO_CONFIG_DESDE = 3;

// Los bytes que mide la configuración guardada con la versión v para def, o 0 si esa versión no
// se lee (más nueva que GUARDADO_VERSION, anterior a GUARDADO_CONFIG_DESDE, o la v3 de otro juego
// que no es Magic). almacen_leer() exige el tamaño exacto: el .ino prueba cada versión de la más
// nueva a la más vieja (una por tamaño distinto) y pasa lo leído a guardado_decodificar_config().
size_t guardado_config_tam_version(const DefinicionJuego &def, uint8_t version);

// Lee una configuración con el formato de def de bytes (tam bytes): la v5 (tam es
// guardado_config_tam(def)), la v4 o la v3 de Magic (guardado_config_v4_tam(def)). Devuelve
// false, sin tocar salida, si bytes es nulo, si tam y la versión no casan con una de ellas,
// si algún campo se sale de su rango, si hay bits de más en los activables, si dos
// jugadores llevan el mismo color o si TURNOS no es ni SÍ ni NO.
bool guardado_decodificar_config(const DefinicionJuego &def, const uint8_t *bytes,
                                 size_t tam, ConfigPartida &salida);

// Escribe p y su turno t, con el formato de su definición, en bytes y devuelve cuántos ha
// escrito (guardado_partida_tam), o 0 sin escribir nada si bytes es nulo, si no cabe o si t
// no vale para p (turnos_valido).
size_t guardado_codificar_partida(const Partida &p, const EstadoTurnos &t, uint8_t *bytes,
                                  size_t capacidad);
// Lo mismo sin turno y con la duración a 0 (EstadoTurnos{}): para las pruebas.
size_t guardado_codificar_partida(const Partida &p, uint8_t *bytes, size_t capacidad);

// Lee una partida de bytes y deja en salida una igual a la que se guardó, con la
// definición de salida (la que se le dio al construirla, que da el formato), y su turno en
// turno: la v5 (tam es guardado_partida_tam) o la v4 (guardado_partida_v4_tam: TURNOS en NO,
// sin turno y la duración a 0). Devuelve false, sin tocar salida ni turno, si bytes es nulo,
// si tam y la versión no casan con una de ellas, si algún campo se sale de su rango, si algo
// que la partida no usa no está a 0 o si el turno no vale (turnos_valido).
bool guardado_decodificar_partida(const uint8_t *bytes, size_t tam, Partida &salida,
                                  EstadoTurnos &turno);
// Lo mismo sin mirar el turno (para las pruebas).
bool guardado_decodificar_partida(const uint8_t *bytes, size_t tam, Partida &salida);

// Ajustes de la pantalla (8 bytes), con su propia versión:
//   off  bytes  campo                rango
//   0    1      versión              GUARDADO_AJUSTES_VERSION (6)
//   1    1      brillo               AJUSTES_BRILLO_MIN..AJUSTES_BRILLO_MAX
//   2    1      atenuar              índice, 0..AJUSTES_ATENUAR_OPCIONES - 1
//   3    1      apagar               índice, 0..AJUSTES_APAGAR_OPCIONES - 1
//   4    1      bateria_porcentaje   0x01 = SÍ, 0x00 = NO (cualquier otro se rechaza)
//   5    1      idioma               Idioma, 0..IDIOMAS - 1 (app/idioma.h)
//   6    1      bluetooth            0x01 = SÍ, 0x00 = NO (cualquier otro se rechaza; paso 77)
//   7    1      vibracion            0x01 = SÍ, 0x00 = NO (cualquier otro se rechaza; paso 82.1)
// Se guardan los índices y no los milisegundos: si un día cambia lo que vale una
// opción (p. ej. 15 S pasa a 20 S), los datos guardados siguen sirviendo.
// Sin bytes de reserva: lo que venga se añade con otra versión y su migración.
// El byte 6 fue la AYUDA en la v4 (pasos 53.6 a 60: SÍ o NO, si se veía el arco "gira el
// borde"; desde el 60.1 sin uso, siempre 0x01). La v4 y la v5 miden lo mismo (7 bytes) y se
// distinguen por el byte de versión; en la v4 el byte 6 no se reutilizaba, y la v5 lo usa para
// BLUETOOTH. Una v4 se lee con BLUETOOTH en NO (su byte 6 se valida y se descarta). Una placa
// con una versión anterior del firmware (0.76 o antes) no sabe leer la v5: vuelve a los ajustes
// de serie (brillo, idioma…) y los escribe en la suya.
// La v6 (paso 82.1) añade el byte 7, VIBRACIÓN, y mide 8 bytes. Una v5 se lee con VIBRACIÓN en SÍ
// (la de serie: hasta ahora siempre vibraba). Igual que con la v5, una placa que vuelva a un
// firmware anterior (0.81 o antes) no sabe leer la v6 y vuelve a todos los ajustes de serie.
constexpr size_t GUARDADO_AJUSTES_TAM = 8;

// Versión 5 de los ajustes (7 bytes: los bytes 0-6 de arriba, con la versión a 5, sin
// VIBRACIÓN). Ya no se escribe: solo se lee para migrarla a la 6, con VIBRACIÓN en SÍ.
constexpr uint8_t GUARDADO_AJUSTES_V5 = 5;
constexpr size_t GUARDADO_AJUSTES_V5_TAM = 7;
static_assert(GUARDADO_AJUSTES_V5_TAM <= GUARDADO_AJUSTES_TAM,
              "el búfer de la versión actual tiene que servir para leer la v5");

// Versión 4 de los ajustes (7 bytes: los de arriba con la versión a 4 y el byte 6 sin uso).
// Ya no se escribe: solo se lee para migrarla a la 6, con BLUETOOTH en NO (y VIBRACIÓN en SÍ).
// Mide lo mismo que la v5: las distingue el byte de versión.
constexpr uint8_t GUARDADO_AJUSTES_V4 = 4;
constexpr size_t GUARDADO_AJUSTES_V4_TAM = 7;
static_assert(GUARDADO_AJUSTES_V4_TAM <= GUARDADO_AJUSTES_TAM,
              "el búfer de la versión actual tiene que servir para leer la v4");

// Versión 3 de los ajustes (6 bytes: los bytes 0-5 de arriba, con la versión a 3, sin
// el byte 6). Ya no se escribe: solo se lee para migrarla a la 6.
constexpr uint8_t GUARDADO_AJUSTES_V3 = 3;
constexpr size_t GUARDADO_AJUSTES_V3_TAM = 6;
static_assert(GUARDADO_AJUSTES_V3_TAM <= GUARDADO_AJUSTES_TAM,
              "el búfer de la versión actual tiene que servir para leer la v3");

// Versión 2 de los ajustes (5 bytes: los bytes 0-4 de arriba, con la versión a 2, sin
// idioma). Ya no se escribe: solo se lee para migrarla a la 6.
constexpr uint8_t GUARDADO_AJUSTES_V2 = 2;
constexpr size_t GUARDADO_AJUSTES_V2_TAM = 5;
static_assert(GUARDADO_AJUSTES_V2_TAM <= GUARDADO_AJUSTES_TAM,
              "el búfer de la versión actual tiene que servir para leer la v2");

// Versión 1 de los ajustes (4 bytes: los bytes 0-3 de arriba, con la versión a 1). Ya
// no se escribe: solo se lee para migrarla a la 6.
constexpr uint8_t GUARDADO_AJUSTES_V1 = 1;
constexpr size_t GUARDADO_AJUSTES_V1_TAM = 4;
static_assert(GUARDADO_AJUSTES_V1_TAM <= GUARDADO_AJUSTES_TAM,
              "el búfer de la versión actual tiene que servir para leer la v1");

// Escribe a en bytes, siempre en la versión actual. Si a trae valores fuera de rango,
// se guarda normalizada (ver ajustes_normalizados): lo escrito siempre se puede leer.
void guardado_codificar_ajustes(const AjustesPantalla &a,
                                uint8_t (&bytes)[GUARDADO_AJUSTES_TAM]);

// Lee unos ajustes de bytes (tam bytes). Acepta seis formatos (en todos, lo que la versión no
// tenía se queda con su valor de serie: VIBRACIÓN en SÍ en todas las anteriores a la 6):
//   - la versión actual: tam == GUARDADO_AJUSTES_TAM y versión GUARDADO_AJUSTES_VERSION;
//   - la v5: tam == GUARDADO_AJUSTES_V5_TAM y versión GUARDADO_AJUSTES_V5. Se migra: todo lo
//     guardado y VIBRACIÓN en SÍ;
//   - la v4: tam == GUARDADO_AJUSTES_V4_TAM y versión GUARDADO_AJUSTES_V4. Se migra: todo lo
//     guardado y BLUETOOTH en NO;
//   - la v3: tam == GUARDADO_AJUSTES_V3_TAM y versión GUARDADO_AJUSTES_V3. Se migra:
//     todo lo guardado;
//   - la v2: tam == GUARDADO_AJUSTES_V2_TAM y versión GUARDADO_AJUSTES_V2. Se migra:
//     brillo, atenuar, apagar y bateria_porcentaje los guardados, y el idioma (que la
//     v2 no tenía) el de serie;
//   - la v1: tam == GUARDADO_AJUSTES_V1_TAM y versión GUARDADO_AJUSTES_V1. Se migra en
//     vez de rechazarse: brillo, atenuar y apagar los guardados, y lo que la v1 no
//     tenía (bateria_porcentaje e idioma) con su valor de serie.
// Devuelve false, sin tocar salida, si bytes es nulo, si el tamaño y la versión no son
// una de esas seis parejas o si algún campo se sale de su rango.
bool guardado_decodificar_ajustes(const uint8_t *bytes, size_t tam, AjustesPantalla &salida);

// --- El juego activo y la huella de lo guardado (paso 48.5) ---
// Desde el paso 48.5 la placa no lleva ningún juego dentro: juega con uno de LittleFS
// (app/catalogo_juegos). Dos claves más, cada una en la suya (lo nuevo, en su propia
// clave: la config, la partida y los ajustes no cambian de formato ni de versión):
// - "juego": el id del juego activo, GUARDADO_JUEGO_TAM bytes, el id y el resto a 0
//   (de tamaño fijo, como todo lo que lee almacen_leer()). Si falta o no vale, se juega
//   el primero que valga del catálogo (catalogo_elegir_activo).
// - "huella": la huella (DefinicionJuego::huella) del juego al que pertenecen la config y
//   la partida guardadas, 4 bytes en little-endian. Sus bytes salen de la definición:
//   con otro juego (u otra versión del mismo, que puede cambiar sus contadores) no se
//   pueden leer, así que al arrancar con otra huella se empieza con la config de serie y
//   sin partida. Se escribe con cada config y cada partida.
constexpr size_t GUARDADO_JUEGO_TAM = JUEGO_ID_MAX + 1;
constexpr size_t GUARDADO_HUELLA_TAM = 4;

// La huella que se da por supuesta si no hay clave "huella": la de magic.json v2, el
// único juego hasta la 0.47 (compilado dentro del firmware). Así una placa que viene de
// la 0.47 y recibe ese mismo magic.json conserva su config y su partida. Desde el paso 63
// (FORMATO 3) ese fichero ya no vale y ningún juego tiene esa huella: una placa tan vieja
// empieza con la config de serie, como cualquiera que cambia de juego.
constexpr uint32_t GUARDADO_HUELLA_ANTERIOR = 0x55806E33u;

// Escribe el id (juego_id_valido) en bytes, con ceros detrás. false, sin escribir nada,
// si id no vale.
bool guardado_codificar_juego(const char *id, uint8_t (&bytes)[GUARDADO_JUEGO_TAM]);

// Lee un id de bytes (tam bytes) en id (de GUARDADO_JUEGO_TAM bytes). false, con id
// vacío, si tam no es GUARDADO_JUEGO_TAM, si no acaba en '\0', si detrás del id hay
// algo que no es 0 o si no vale (juego_id_valido).
bool guardado_decodificar_juego(const uint8_t *bytes, size_t tam,
                                char (&id)[GUARDADO_JUEGO_TAM]);

void guardado_codificar_huella(uint32_t huella, uint8_t (&bytes)[GUARDADO_HUELLA_TAM]);
uint32_t guardado_decodificar_huella(const uint8_t (&bytes)[GUARDADO_HUELLA_TAM]);

// Si la config y la partida guardadas son del juego activo, de huella activa: la huella
// guardada si la hay (hay_huella) o, si no, GUARDADO_HUELLA_ANTERIOR, tiene que ser esa.
bool guardado_es_del_juego(bool hay_huella, uint32_t guardada, uint32_t activa);
