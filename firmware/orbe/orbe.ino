// orbe.ino — Orbe: contador de vidas, veneno y daño de comandante con la rueda.
// Al arrancar se ve el menú principal (NUEVA PARTIDA, HERRAMIENTAS, FORMATO,
// DISPOSITIVO), una página a pantalla completa por opción: la rueda o deslizar el dedo
// arriba/abajo eligen una y un toque corto entra. NUEVA PARTIDA dice con qué se jugará
// (el modo, "COMMANDER", o "4 JUG / 40 VIDAS" sin modos) y un toque abre sus páginas, MODO y
// JUGADORES (paso 82.2), donde otro toque la empieza. Eso se cambia en FORMATO: JUGADORES,
// VIDAS, VENENO, IMPUESTO y COMANDANTE, una página cada uno (deslizando), que la rueda cambia; un
// toque o una pulsación larga vuelven al menú y guardan lo cambiado. En la partida, la rueda ajusta el
// contador elegido del jugador elegido (src/ui/navegacion): cada paso suma o resta
// uno; un valor letal se pone en rojo. Mientras se gira, debajo del rótulo sale cuánto
// ha cambiado en esos giros ("−7", en una cápsula verde al subir y roja al bajar; en FRENTE,
// en el sitio de la etiqueta; en MESA, en el centro; en LISTA, en el del título), hasta 2,5 s
// después del último o hasta otra entrada. Con VISTA: FRENTE, se ven todos los jugadores a
// la vez, cada uno en su sector del círculo (la mesa, src/ui/vista_mesa), y tocar un sector
// elige a ese jugador; con MESA, igual, con los sectores alrededor de la mesa (cada uno
// hacia su jugador); con LISTA, una fila por jugador (src/ui/vista_lista) y tocar una fila
// lo elige. Igual en VENENO y COMANDANTE; en COMANDANTE, el jugador es quien recibe y enseña
// sus vidas, los demás lo que le han hecho, y tocar a uno cambia de rival. El daño de comandante también resta vidas. Una pulsación larga
// (1 s) abre la pausa: SEGUIR, REINICIAR, SALIR AL MENÚ o DESCARTAR (la partida se borra,
// sin preguntar). Con una partida a medias, el
// menú ofrece CONTINUAR, y NUEVA PARTIDA empieza otra sin preguntar. Cuando queda un
// jugador en pie (o ninguno), la partida acaba: 1,2 s después del último giro (para que se
// vea el número en rojo y se pueda corregir con la rueda, src/ui/espera) vibra largo
// y sale el fin de la partida, con quién gana en sus colores (o EMPATE), y REINICIAR, TERMINAR (se borra y al menú) o
// CORREGIR (un error al sumar: se vuelve a la partida y se sigue); en quién gana, un
// toque o una pulsación larga hacen lo mismo que TERMINAR. Los primeros 1,2 s del fin no
// hace nada ninguna entrada (para que el dedo que aún estaba en la pantalla no lo cierre). La partida y
// la configuración se guardan en la flash (NVS, src/hw/almacen): al encender, si había
// una partida a medias, el menú sale en CONTINUAR con ella tal cual (una ya terminada se
// borra). Los giros se guardan 5 s después del último (src/app/guardado_diferido);
// empezarla, abrir la pausa, volver al menú y llegar al fin, al momento. DISPOSITIVO cambia los de la pantalla (brillo, atenuar, apagar y si se
// ve la batería): deslizar elige el ajuste, la rueda lo cambia (el brillo y la batería
// se ven al momento) y un toque vuelve al menú y guarda lo que haya cambiado. HERRAMIENTAS ofrece DADO y MONEDA: en DADO la rueda elige el
// dado (D4..D20, empieza en D20) y un toque lo tira; en MONEDA un toque la lanza. Debajo
// sale, en el dado, la tirada anterior ("ANTES: 17") y, en la moneda, el lado que ha
// salido ("CRUZ"; mientras gira, nada); cada visita empieza sin tiradas. Una pulsación larga vuelve atrás. El azar sale
// de esp_random() (src/hw/aleatorio) y las tiradas no se guardan en la flash. El dado y
// la moneda se pintan con su propia vista (src/ui/vista_tirada), en el coral de
// HERRAMIENTAS. Al tirar hay una animación de ~0,6 s (src/ui/animacion_tirada): salen
// valores falsos con un clic cada uno y al final el resultado, también en coral, con
// un doble toque. El dado rueda (su silueta, en fotogramas girados de antemano) y la
// moneda gira (se estrecha y cambia de cara) y salta; los dos frenan, con un cometa que
// recorre el anillo y un destello al caer (src/ui/pose_tirada). Tocar
// a mitad vuelve a tirar, sin pasar a "ANTES" el resultado que no se ha llegado a ver.
// Si nadie toca la rueda ni la pantalla, a los 30 s la luz se atenúa y a los 2 min se
// apaga (src/ui/inactividad), también en mitad de la partida. Atenuada, todo funciona
// igual; apagada, el primer giro o toque solo la enciende: no cambia vidas ni tira nada.
// Mientras está apagada, la CPU baja de 240 a 80 MHz para gastar menos y, en batería y
// sin nada a medias, la placa duerme (light sleep, src/hw/sueno) hasta que gire la rueda
// (el primer paso solo enciende) o pase un minuto (lee la batería y vuelve a dormir);
// dormida suelta el bus USB, y el ordenador no la ve hasta que se enciende la pantalla.
// El brillo, esos dos tiempos, BATERÍA (si se ve la batería) e IDIOMA (español o inglés)
// son ajustes de la pantalla (src/app/ajustes_pantalla) que se guardan en la flash con su
// propia clave y se aplican al arrancar; por defecto, brillo 4 de 5, atenuar a los 30 s,
// apagar a los 2 min, con % y en español.
// Cada 2 s (con la pantalla apagada, cada minuto) se lee la tensión de la batería (src/hw/bateria) y si hay un ordenador al
// otro lado del USB (src/hw/usb, por los SOF); src/app/bateria decide con eso si hay
// USB, el % que queda y si hay que avisar de batería baja, y se escribe por el Serial
// ("Bateria: 4031 mV (media 4030) BAT 93% N4 datos NO"). Con USB el ADC ve la del USB
// (~4,5 V), no la de la batería: entonces no hay %. Con un ordenador es USB al momento;
// con un cargador, o el USB-C girado (los datos van al ESP32 secundario), lo dice la
// tensión. Abajo, en todas las pantallas, se ve (src/ui/vista_bateria) un icono con el
// nivel y el %; en la partida, solo el icono, y con USB, el símbolo USB. Con BATERÍA:
// NO, el % solo sale con la batería crítica (src/ui/formato_bateria). Los avisos vibran:
// la batería baja, una larga (solo con BATERÍA: SÍ); la crítica, dos (siempre).
// Cada paso vibra con un clic; los topes y los valores letales, con un doble toque; el
// fin de la partida y la batería baja, con una vibración larga, y la batería crítica,
// con dos. Todo pasa por vibrar(), que mira DISPOSITIVO › VIBRACIÓN (paso 82.1): con NO no
// vibra nada, salvo la batería crítica.
// El .ino solo orquesta: qué hace cada entrada en cada pantalla lo decide
// src/ui/gestor_pantallas, el dibujo está en las vistas de src/ui y el hardware en src/hw.
// La pantalla la dibuja LVGL (src/hw/lvgl_puerto conecta LVGL con el panel). Lo que
// LVGL detecta en el táctil lo encola src/ui/receptor_tactil y aquí se recoge.
// El juego (paso 48.5): el firmware no lleva ninguno dentro. Al arrancar lee el catálogo
// de LittleFS (src/app/catalogo_juegos), elige el activo (el de la clave "juego" de la
// NVS o, si no vale, el primero que valga) y lo lee entero a s_juego, con el que se juega
// hasta reiniciar. La config y la partida guardadas son de un juego (su huella, clave
// "huella"): con otro, se empieza con la config de serie y sin partida. Si no hay ningún
// juego que valga (paso 48.6), la placa enseña SIN JUEGOS y solo atiende la luz, la
// batería y las órdenes del Serial; al recibir el primero que vale, se reinicia con él.

#include <Arduino.h>
#include <algorithm>   // std::sort: la lista de history.list
#include <new>      // placement new: el JuegoCargado de trabajo y el protocolo, en la PSRAM
#include <lvgl.h>   // solo para lv_mem_monitor(): el resto de lv_* está en src/
#include "src/app/ajustes_pantalla.h"
#include "src/app/bateria.h"
#include "src/app/carpeta_scrolls.h"
#include "src/app/catalogo_juegos.h"
#include "src/app/crc32.h"
#include "src/app/enlace_ble.h"
#include "src/app/guardado.h"
#include "src/app/guardado_diferido.h"
#include "src/app/guardado_marcadores.h"
#include "src/app/marcadores.h"
#include "src/app/historial.h"
#include "src/app/impresora.h"
#include "src/app/impresora_recordada.h"
#include "src/app/juego_json.h"
#include "src/app/juego_validar.h"
#include "src/app/log.h"
#include "src/app/nombres.h"
#include "src/app/protocolo.h"
#include "src/app/partida.h"
#include "src/app/recepcion_juego.h"
#include "src/app/registro_partidas.h"
#include "src/app/scrolls.h"
#include "src/app/scrolls_campos.h"
#include "src/app/trabajo_impresion.h"
#include "src/app/transporte.h"
#include "src/app/version.h"
#include "src/hw/aleatorio.h"
#include "src/hw/almacen.h"
#include "src/hw/almacen_juegos.h"
#include "src/hw/ble.h"
#include "src/hw/ble_central.h"
#include "src/hw/ble_pila.h"
#include "src/hw/bateria.h"
#include "src/hw/haptica.h"
#include "src/hw/lvgl_puerto.h"
#include "src/hw/memoria.h"
#include "src/hw/placa.h"
#include "src/hw/pantalla.h"
#include "src/hw/psram.h"
#include "src/hw/retroiluminacion.h"
#include "src/hw/rueda.h"
#include "src/hw/sueno.h"
#include "src/hw/tactil.h"
#include "src/hw/usb.h"
#include "src/ui/animacion_ruleta.h"
#include "src/ui/animacion_tirada.h"
#include "src/ui/aspecto_contador.h"
#include "src/ui/centro_mesa.h"
#include "src/ui/etiquetas_mesa.h"
#include "src/ui/iconos_centro.h"
#include "src/ui/iconos_marcas.h"
#include "src/ui/marcas_mesa.h"
#include "src/ui/iconos_radial.h"
#include "src/ui/espera.h"
#include "src/ui/formato_bateria.h"
#include "src/ui/formato_contador.h"
#include "src/ui/formato_turno.h"
#include "src/ui/gestor_pantallas.h"
#include "src/ui/herramientas.h"
#include "src/ui/inactividad.h"
#include "src/ui/mesa.h"
#include "src/ui/nombres_mesa.h"
#include "src/ui/pagina_historial.h"
#include "src/ui/pagina_mesa.h"
#include "src/ui/pagina_radial.h"
#include "src/ui/pagina_ruleta.h"
#include "src/ui/pose_tirada.h"
#include "src/ui/receptor_tactil.h"
#include "src/ui/sueno.h"
#include "src/ui/texto_a8.h"
#include "src/ui/tema.h"
#include "src/ui/vista_bateria.h"
#include "src/ui/vista_mantener.h"
#include "src/ui/vista_fuente_a8.h"
#include "src/ui/vista_fuentes_impresion.h"
#include "src/ui/linea_impresa.h"
#include "src/ui/vista_fuentes.h"
#include "src/ui/vista_historial.h"
#include "src/ui/vista_foco.h"
#include "src/ui/vista_lista.h"
#include "src/ui/vista_mesa.h"
#include "src/ui/vista_arrastre.h"
#include "src/ui/vista_pagina.h"
#include "src/ui/vista_splash.h"
#include "src/recursos/juego_inicial.h"
#include "src/ui/vista_radial.h"
#include "src/ui/vista_selector.h"
#include "src/ui/vista_aviso.h"
#include "src/ui/aviso_marcador.h"
#include "src/ui/vista_ruleta.h"
#include "src/ui/vista_tirada.h"
#include "src/app/duelo_yugioh.h"
#include "src/app/sonido_config.h"
#include "src/hw/audio.h"
#include "src/ui/gestor_yugioh.h"
#include "src/ui/vista_yugioh.h"

// El juego con el que se juega (paso 48.5): el activo del catálogo, leído de su fichero
// de LittleFS en setup() (cargar_juego_activo()). Estático y para siempre: el gestor, la
// partida y lo guardado apuntan a su definición y a sus cadenas (JuegoCargado no se
// copia). Ocupa algo más de 8 KB. Hasta leerlo, y en SIN JUEGOS, es una definición
// vacía (DefinicionJuego{}, sin contadores): el gestor la aguanta
// (prueba_gestor_pantallas), pero en SIN JUEGOS no se le pasa ninguna entrada. Va antes
// que el gestor: en un mismo fichero, los estáticos se construyen en el orden en que se
// escriben.
static JuegoCargado s_juego;
// Una definición vacía para dejar s_juego como al nacer (s_juego.def = s_juego_vacio).
// Copiada de una estática y no de un temporal (= DefinicionJuego{}): con el temporal, el
// GCC del core 3.3.12 se rompe al compilar ("internal compiler error" en gimplify.cc).
static const DefinicionJuego s_juego_vacio;
// Sin ningún juego que valga (paso 48.6): solo se ve SIN JUEGOS; la rueda y el táctil
// solo encienden la luz, y nada se guarda. Lo decide cargar_juego_activo().
static bool s_sin_juegos = true;
// Se construye antes de setup() (como todo estático), cuando aún no se ha leído la
// flash: nace con la definición vacía de s_juego y en setup() se sustituye por uno con
// el juego y la config guardada (gestor = GestorPantallas(s_juego.def, config,
// aleatorio_u32)). Copiar el gestor entero es barato (unos cientos de bytes) y así no
// hace falta un puntero ni crearlo con new.
// aleatorio_u32 es la fuente del dado y la moneda: hay que pasarla en los dos sitios.
// Sin ella (nullptr) el dado da siempre 1 y la moneda siempre CARA.
static GestorPantallas gestor(s_juego.def, config_de_serie(s_juego.def), aleatorio_u32);
// Cuándo toca guardar la partida tras girar la rueda (ver src/app/guardado_diferido).
static GuardadoDiferido diferido;
// El historial de la partida (paso 60, app/historial): sus eventos, en la PSRAM
// (iniciar_historial()); el gestor lo apunta (usar_historial(), tras crearlo) y aquí se lleva a
// LittleFS (vaciar_historial()) y se cuenta por el Serial (informar_historial()).
static Historial s_historial;
// La mesa: la partida en FRENTE, MESA y DOS Y DOS, con todos los jugadores a la vez, cada uno en
// su sector y en cualquier contador (src/ui/vista_mesa; en MESA, con los textos en imágenes ya
// giradas hacia cada jugador, src/recursos/mesa). LISTA y FOCO tienen su propia vista
// (vista_de_partida()).
static VistaMesa vista_mesa;
// La línea de apuntar arrastrando (paso 58), encima de la mesa, en su misma pantalla.
static VistaArrastre vista_arrastre;
// Paso 68.a: la misma línea en LISTA y en FOCO, cada una en la pantalla de su vista.
static VistaArrastre vista_arrastre_lista;
static VistaArrastre vista_arrastre_foco;
// FOCO (paso 69.6): la franja del de arriba y las tarjetas de los demás (src/ui/vista_foco).
static VistaFoco vista_foco;
// La lista: la partida en LISTA y en VIDAS, con una fila por jugador y el anillo partido
// en un tramo por jugador que se vacía con sus vidas (src/ui/vista_lista).
static VistaLista vista_lista;
// Todos los menús a pantalla completa: el principal, HERRAMIENTAS, FORMATO, DISPOSITIVO,
// la pausa y el fin de la partida. Una página por opción, con el color
// de su sección o, en el fin, el del ganador (gestor.pagina()). Una vista para todos: solo cambia lo que pinta, y así se ahorra la
// memoria de LVGL de más pantallas.
static VistaPagina vista_pagina;
// Pantalla breve de bienvenida con el logotipo de la tienda (~1,8 s al arrancar en frío).
static VistaSplash vista_splash;
static constexpr uint32_t SPLASH_MS = 1800;
static bool s_en_splash = false;
static uint32_t s_splash_desde = 0;

// Modo raíz All-in-One Game Pong (Hub, Magic/Multijuego y Yu-Gi-Oh! TCG) + Audio PCM5100A.
enum class ModoRaiz : uint8_t { Hub = 0, Magic = 1, Yugioh = 2 };
static ModoRaiz s_modo = ModoRaiz::Hub;
static HubGamePong s_hub(0);
static GestorYugioh s_yugioh(aleatorio_u32);
static VistaYugioh vista_yugioh;
static ConfigSonido s_sonido;
static GuardadoDiferido diferido_ygo;
static Espera espera_audio_magic(650);
static bool s_audio_magic_pendiente = false;
static bool s_audio_magic_malo = false;
static constexpr const char *ALMACEN_CLAVE_SONIDO = "sonido_gp";
static constexpr const char *ALMACEN_CLAVE_MODO_GP = "modo_gp";
static constexpr const char *ALMACEN_CLAVE_YUGIOH = "yugioh_gp";
// Estado de subida USB @GPAUDIO de archivos WAV personalizados.
static bool s_gp_subiendo = false;
// Los colores de la interfaz (src/ui/tema). Solo hay el oscuro; un modo claro sería
// apuntar aquí a otro Tema.
static const Tema &tema = tema_oscuro();
// El dado y la moneda no son carruseles: arriba qué se tira, en el centro lo que ha
// salido y debajo las últimas tiradas (gestor.textos_tirada()). Una vista para los dos.
static VistaTirada vista_tirada;
// QUIÉN EMPIEZA (paso 56): la ruleta, con su propia pantalla (gestor.sorteo()).
static VistaRuleta vista_ruleta;
// HISTORIAL (paso 60): su pantalla, y lo que el pie dice "TURNO" / "TIEMPO" tras tocar.
static VistaHistorial vista_historial;
static Espera espera_historial(HISTORIAL_MODO_MS);
// El indicador de batería (icono y %) encima de todas las pantallas (capa superior de
// LVGL). Se repinta en mostrar_bateria().
static VistaBateria vista_bateria;
// El menú radial (paso 57): en lv_layer_top(), encima de la partida; se crea antes que la
// batería y el anillo de mantener, que se pintan encima de él.
static VistaRadial vista_radial;
static VistaSelector vista_selector;   // paso 69.3
static VistaAviso vista_aviso;         // paso 70.4: el aviso de un marcador, en lv_layer_top()
// El anillo de mantener (paso 53.8), también en la capa superior: se llena mientras el
// dedo se mantiene apoyado (receptor.anillo()). Se repinta en atender_mantener().
static VistaMantener vista_mantener;
// Si hay USB, el % de la batería y los avisos de batería baja, a partir de las lecturas
// (ver atender_bateria()).
static MedidorBateria medidor_bateria;
// Qué fotograma de la animación del dado o la moneda toca (ver atender_animacion()).
// Solo lleva el tiempo: el resultado ya lo ha decidido el gestor al tocar.
static AnimacionTirada animacion;
// El giro de QUIÉN EMPIEZA (paso 56): como la del dado, pero de jugador en jugador.
static AnimacionRuleta animacion_ruleta;
// Cuándo enseñar el fin de la partida tras el giro que la acaba (ver atender_fin()).
// Solo lleva el tiempo: si la partida ha acabado lo decide el gestor (fin_pendiente).
static Espera espera_fin(ESPERA_FIN_MS);
// Cuándo desbloquear el fin de la partida tras llegar a él (ver atender_bloqueo_fin()).
// Solo lleva el tiempo: el bloqueo lo aplica el gestor (fin_bloqueado).
static Espera bloqueo_fin(FIN_BLOQUEO_MS);
// Cuándo olvidar el cambio acumulado de la rueda (ver atender_cambio()). Solo lleva el
// tiempo: cuánto es y cuándo se olvida por otra entrada lo decide el gestor (cambio()).
static Espera espera_cambio(CAMBIO_ACUMULADO_MS);
// Lo que se espera desde guardar el primer juego que vale en SIN JUEGOS hasta reiniciar
// (paso 48.6): lo justo para que la respuesta ("ORBE VALE …") salga por el USB antes de
// que el reinicio lo corte (el Serial no espera, setup()). Sin delay(): lo mira
// atender_reinicio() en cada vuelta, y
// mientras está pendiente no se duerme.
// La misma espera vale para reiniciar tras cambiar de juego en FORMATO › JUEGO o tras
// borrar el activo (pasos 48.9 y 48.10): da tiempo a que vibre la respuesta y salga el Serial.
// Mientras está pendiente no se atiende ninguna entrada (aplicar()).
// (REINICIO_ESPERA_MS, en ui/gestor_pantallas.h: allí se prueba que se ve girar CAMBIANDO.)
static Espera espera_reinicio(REINICIO_ESPERA_MS);
// Lo que dice el Serial al reiniciar cuando acaba espera_reinicio (pedir_reinicio()).
static const char *s_motivo_reinicio = "Juego: se reinicia";
// Cuánto se ve GUARDADO al recibir un juego (paso 48.7; ver atender_recibido()). Solo
// lleva el tiempo: de dónde se viene y adónde se vuelve lo sabe el gestor.
static Espera espera_recibido(RECIBIDO_MS);
// El juego recibido sustituye al activo con otra huella (paso 48.7): al cerrar GUARDADO
// (por tiempo o con un toque) se reinicia para jugar con él. Lo apunta
// guardar_recibido().
static bool s_reiniciar_tras_recibido = false;
// Cuándo empezó a girar el tramo de CAMBIANDO (millis(); ver atender_giro()).
static uint32_t s_giro_desde = 0;
static ReceptorTactil receptor;
// Cuándo atenuar y apagar la luz por no usar la placa (ver atender_luz()).
static Inactividad inactividad;
// Cuándo puede dormir la placa (light sleep, src/ui/sueno) y cuánto ha dormido; dormir de
// verdad es src/hw/sueno (ver atender_sueno()).
static Sueno sueno;

// Ajustes de la pantalla: el brillo y cuándo se atenúa y se apaga (src/app/
// ajustes_pantalla). Nacen con los de por defecto y cargar_guardado() los sustituye por
// los de la flash; aplicar_ajustes() los pone en marcha. Se cambian en DISPOSITIVO: el
// gestor lleva su copia y, al salir con cambios, se copian aquí (guardar_ajustes).
// Mientras se gira BRILLO, solo el brillo se adelanta aquí (vista previa, ver aplicar()).
static AjustesPantalla ajustes;

// 1 = tiempos cortos para probar la inactividad sin esperar: atenúa a los 5 s y apaga a
// los 10 s, digan lo que digan los ajustes guardados (aplicar_ajustes() los pisa cada
// vez, también al salir de DISPOSITIVO, así que siempre gana). Solo para probar en la
// placa: dejarlo siempre en 0.
#define INACTIVIDAD_PRUEBA_RAPIDA 0

// La frecuencia de la CPU (PLACA_CPU_MHZ_NORMAL y _APAGADA) la dice la placa: hw/placa.h.

// La pila de loopTask (setup() y loop()) es de 12 KB: hw/pila_loop.cpp.

// Cuánto se deja asentar el ADC antes de la ráfaga de lecturas con la pantalla apagada
// (ver atender_bateria()): recién despierto del light sleep, las primeras lecturas salen
// bajas. 20 ms, como en las pruebas de la rama del registro. Cada cuánto se lee lo dice
// sueno_intervalo_bateria() (src/ui/sueno).
#define BATERIA_ASIENTO_MS 20

static bool lvgl_listo = false;   // LVGL arrancado: loop() puede llamar a lv_*
static bool listo = false;        // todo arrancado: loop() puede leer la rueda
// Cómo está el panel (solo lo cambian aplicar_luz() y atender_luz()). Con la pantalla
// apagada se duerme (DISPOFF y SLPIN, paso 43.3b); al despertar, tras SLPOUT pide
// PANTALLA_SLPOUT_MS antes de DISPON: mientras tanto está Saliendo, con la luz aún a 0.
// ATENUADA no lo toca: solo baja la luz. Aquí, antes de la primera función: el IDE pone
// ahí los prototipos que genera.
enum class EstadoPanel { Encendido, Dormido, Saliendo };
static EstadoPanel s_estado_panel = EstadoPanel::Encendido;
// La espera tras SLPOUT, sin delay(): atender_luz() la mira en cada vuelta.
static Espera espera_panel(PANTALLA_SLPOUT_MS);
// Cuándo se mandó el último SLPOUT (millis()), para decir por el Serial cuánto ha
// tardado en volver la luz.
static uint32_t s_slpout_ms = 0;
// Cuándo se leyó la batería por última vez (millis()), para atender_bateria().
static uint32_t s_bateria_ultima = 0;
// El asiento del ADC antes de una ráfaga (pantalla apagada y en batería), sin delay():
// atender_bateria() la mira en cada vuelta, y mientras está pendiente no se duerme.
static Espera espera_adc(BATERIA_ASIENTO_MS);
// Cuándo se apagó la pantalla (millis()), para atender_sueno(): no se duerme hasta
// SUENO_TRAS_APAGAR_MS después. Lo apunta aplicar_luz().
static uint32_t s_apagada_desde = 0;
// El último motivo escrito por el Serial (atender_sueno() solo escribe si cambia).
// NoListo al arrancar: el primero que se calcule con todo listo ya es distinto.
static MotivoDespierta s_sueno_motivo = MotivoDespierta::NoListo;
// El bus USB está suelto (usb_soltar_bus()): se suelta al dormir por primera vez y se
// vuelve a él en cuanto deja de poder estar suelto (pantalla encendida o USB). Entre
// sueño y sueño (cada despertar por tiempo) sigue suelto: así el ordenador no ve un
// enchufar y desenchufar cada minuto.
static bool s_usb_suelto = false;
// El Bluetooth (paso 77; hw/ble, app/enlace_ble; la lógica, en atender_ble()): el ajuste con
// antirrebote, la fase de la conexión (apagado, libre, preguntando, aceptada), el nombre
// "ORBE-XXXX", y lo que sabe el .ino del enlace: si hay alguien enlazado (físicamente, aceptado o
// no), de qué enlace (una reconexión rápida lo cambia), el último MTU apuntado en el log y que se
// ha perdido (atender_protocolo() limpia lo suyo). s_directo_ble: el directo está en marcha y
// contesta por BLE (lo apunta atender_protocolo(), para que el plazo de inactividad no lo corte).
static AjusteBle s_ajuste_ble;
static EnlaceBle s_enlace;
static char s_ble_nombre[BLE_NOMBRE_TAM] = "";
static bool s_ble_enlazado = false;
static uint32_t s_ble_conexiones = 0;
static uint16_t s_ble_mtu_visto = 0;
static bool s_ble_perdido = false;
static bool s_directo_ble = false;
// Scrolls (fases 4 y 5): el trabajo de la impresora (imprimir un scroll o buscar una impresora;
// app/trabajo_impresion, lo lleva atender_impresora()). Mientras está ocupado (de cortar la web a
// soltar la impresora), la placa no se anuncia (atender_ble()) ni duerme (atender_sueno()).
static TrabajoImpresion s_trabajo;
// Si la háptica estaba en reposo la última vez que se miró (atender_haptica() solo escribe
// por el Serial cuando cambia).
static bool s_haptica_reposo = false;
// Fallos de lectura del táctil ya escritos por el Serial (ver vigilar_tactil()).
static uint32_t s_tactil_fallos = 0;
// Las pantallas de LVGL (una por vista) y cuál se ve ahora (ver cargar_vista()). Aquí,
// antes de la primera función: el IDE pone ahí los prototipos que genera, y el de
// vista_de_partida() ya nombra este tipo.
enum class VistaCargada { Ninguna, Splash, Mesa, Lista, Foco, Pagina, Tirada, Ruleta, Historial, Yugioh };
static VistaCargada s_vista_cargada = VistaCargada::Ninguna;

// Escribe la celda actual de la rejilla, p. ej. "JUGADOR 2 VENENO: 0", entre prefijo y
// sufijo, con los mismos textos que la pantalla (formato_jugador_rotulo y formato_contador_rotulo).
static void imprimir_celda(const char *prefijo, const char *sufijo = "") {
  const Navegacion &nav = gestor.navegacion();
  char jugador[FORMATO_ROTULO_TAM];
  char rotulo[FORMATO_ROTULO_TAM];
  formato_jugador_rotulo(nav.jugador(), Idioma::Es, jugador);   // Serial
  formato_contador_rotulo(gestor.partida().definicion(), nav.contador(), Idioma::Es, rotulo);
  log_info("partida", "%s%s %s: %d%s", prefijo, jugador, rotulo,
           gestor.partida().valor(nav.jugador(), nav.contador()), sufijo);
}

// Escribe quién ataca ahora en la fila (paso 69.3), tras prefijo: "atacante J3", "atacante J2
// (del turno)" o "atacante NADIE".
static void imprimir_atacante(const char *prefijo) {
  const GestorPantallas::Atacante a = gestor.atacante();
  if (a.o < 0) {
    log_info("partida", "%satacante NADIE", prefijo);
  } else {
    log_info("partida", "%satacante J%d%s", prefijo, a.o + 1, a.por_turno ? " (del turno)" : "");
  }
}

// Qué vista de LVGL pinta la partida, según partida_vista() (src/ui/mesa, lo mismo que
// mira el gestor al tocar): con la mesa, la mesa (FRENTE, MESA, que es
// Disposicion::Alrededor, y DOS Y DOS: las tres en VistaMesa) o la lista (LISTA), según la disposición
// de la partida en curso; con el foco (FOCO, paso 69.6), vista_foco.
static VistaCargada vista_de_partida() {
  const ConfigPartida &c = gestor.partida().config();
  switch (partida_vista(c)) {
    case ModoPartida::Mesa:
      // FRENTE, MESA (Alrededor) y DOS Y DOS van en VistaMesa; LISTA, en la suya.
      return c.disposicion == Disposicion::Lista ? VistaCargada::Lista : VistaCargada::Mesa;
    case ModoPartida::Foco: break;
  }
  return VistaCargada::Foco;
}

// Hace que se vea la vista de la pantalla actual (sin animación). Desde loop() o setup().
// La partida tiene tres, según la disposición: la mesa (FRENTE o MESA), la lista (LISTA) y el
// foco (vista_foco: FOCO, paso 69.6); el dado y la moneda comparten vista_tirada, QUIÉN
// EMPIEZA tiene vista_ruleta (paso 56), y todos los menús
// (el principal, HERRAMIENTAS, FORMATO, COLORES, DISPOSITIVO, la pausa y el fin de la
// partida), vista_pagina.
// Se llama en cada entrada, no solo cuando el gestor cambia de pantalla. Se recuerda cuál
// está cargada y solo se llama a lv_screen_load() cuando cambia (cargar otra vez la misma
// la repintaría entera). Sin default: si un día
// hay otra Pantalla, el compilador avisa (-Wswitch).
static void cargar_vista() {
  VistaCargada v = VistaCargada::Pagina;
  if (s_en_splash) {
    v = VistaCargada::Splash;
  } else if (s_modo == ModoRaiz::Hub) {
    v = VistaCargada::Pagina;
  } else if (s_modo == ModoRaiz::Yugioh) {
    switch (s_yugioh.pantalla()) {
      case PantallaYgo::MenuModo:
      case PantallaYgo::ConfirmarReset: v = VistaCargada::Pagina; break;
      case PantallaYgo::Moneda:
      case PantallaYgo::DadoD6: v = VistaCargada::Tirada; break;
      case PantallaYgo::LpDual:
      case PantallaYgo::Reloj:
      case PantallaYgo::Historial:
      case PantallaYgo::Contadores: v = VistaCargada::Yugioh; break;
    }
  } else {
    // SIN JUEGOS es una página más (vista_pagina), y el gestor se queda en el menú.
    switch (s_sin_juegos ? Pantalla::MenuPrincipal : gestor.pantalla()) {
      case Pantalla::Partida:
      case Pantalla::Radial:   // el menú radial va encima de la partida (vista_radial)
      case Pantalla::Selector:   // y el selector (paso 69.3, vista_selector)
        v = vista_de_partida();
        break;
      case Pantalla::Dado:
      case Pantalla::Moneda: v = VistaCargada::Tirada; break;
      case Pantalla::Sorteo: v = VistaCargada::Ruleta; break;
      case Pantalla::MenuPrincipal:
      case Pantalla::Herramientas:
      case Pantalla::Formato:
      case Pantalla::Contadores:
      case Pantalla::Jugadores:
      case Pantalla::Dispositivo:
      case Pantalla::Pausa:
      case Pantalla::FinPartida:
      case Pantalla::Recibido:
      case Pantalla::Pregunta:
      case Pantalla::Confirmacion:
      case Pantalla::Jugador:
      case Pantalla::Escribir:
      case Pantalla::Conectar:   // la pregunta de Bluetooth (paso 77): una página más
      case Pantalla::Scrolls:    // Scrolls (fases 4 y 5): la lista, las copias,
      case Pantalla::Imprimiendo:   // IMPRIMIENDO y el fallo, páginas también
      case Pantalla::NuevaPartida:  // paso 82.2: MODO y JUGADORES, páginas como las de FORMATO
      case Pantalla::Cambiando: v = VistaCargada::Pagina; break;
      case Pantalla::Historial: v = VistaCargada::Historial; break;
    }
  }
  if (v == s_vista_cargada) return;
  switch (v) {
    case VistaCargada::Splash: vista_splash.cargar(); break;
    case VistaCargada::Mesa: vista_mesa.cargar(); break;
    case VistaCargada::Lista: vista_lista.cargar(); break;
    case VistaCargada::Foco: vista_foco.cargar(); break;
    case VistaCargada::Tirada: vista_tirada.cargar(); break;
    case VistaCargada::Ruleta: vista_ruleta.cargar(); break;
    case VistaCargada::Historial: vista_historial.cargar(); break;
    case VistaCargada::Yugioh: vista_yugioh.cargar(); break;
    case VistaCargada::Pagina:
    case VistaCargada::Ninguna: vista_pagina.cargar(); break;
  }
  s_vista_cargada = v;
}

// La fase del aviso de la batería crítica en el botón de la partida (paso 57, centro_alerta):
// la lleva atender_alerta().
static bool s_alerta = false;

// El "Tn" del botón al cambiar el turno (paso 59.7): TURNO_ROTULO_MS, con una Espera.
static Espera espera_turno(TURNO_ROTULO_MS);

// El aviso de un marcador (paso 70.4, ui/aviso_marcador): AVISO_MARCADOR_MS tras cambiar un
// estado; de cuál (Reaccion::marcador).
static Espera espera_aviso(AVISO_MARCADOR_MS);
static int s_aviso_marcador = -1;
// El estado que enseña el botón (paso 70.4, centro_estado): con dos con valor, cambia cada
// CENTRO_ESTADO_MS; atender_estado() repinta al cambiar.
static int s_estado_centro = -1;

// El estado a la vista en el centro c y el botón b (paso 70.4): el de centro_estado() ahora. (Sin
// plantillas: el IDE de Arduino no sabe generar sus prototipos.)
static void poner_estado_centro(CentroMesa &c, BotonPartida &b) {
  s_estado_centro = centro_estado(s_juego.def, gestor.marcadores(), millis());
  centro_poner_estado(c, b, s_juego.def, gestor.marcadores(), s_estado_centro);
}

// El ancho de un texto en la Montserrat de esa talla (14, 24, 32 o 40; otra, la 24), como lo
// pinta LVGL: si el nombre del centro del menú radial cabe (ui/pagina_radial) y, desde el paso
// 62, los nombres de los jugadores (la recreativa y dónde salen: ui/nombre_jugador).
static int ancho_radial(const char *t, int talla) {
  const lv_font_t &fuente = talla == 14   ? montserrat_texto_14
                            : talla == 20 ? montserrat_texto_20   // la píldora de LISTA (69.4) y el selector
                            : talla == 32 ? montserrat_texto_32
                            : talla == 40 ? montserrat_texto_40
                                          : montserrat_texto_24;
  FuenteA8Lvgl f(fuente);
  return texto_a8_avance(f, t);
}

// La línea del arrastre (paso 58) en la vista v, si hay uno en marcha (con el radial, no).
static void mostrar_arrastre(VistaArrastre &v) {
  const PoseArrastre p =
      gestor.pantalla() == Pantalla::Partida
          ? pose_arrastre(gestor.partida().config(), gestor.arrastre(), gestor.arrastre_contador())
          : PoseArrastre{};
  v.mostrar(p, colores_arrastre(p, gestor.partida().definicion(), tema));
}

// Pinta la partida (en su vista: la mesa, la lista o la celda). La llaman la partida y el menú
// radial (paso 57), que va encima de ella.
static void mostrar_partida() {
  // Con el menú radial abierto no parpadea nada: su centro ya enseña la batería en rojo.
  const bool alerta = s_alerta && gestor.pantalla() == Pantalla::Partida;
  // El turno (paso 59): el aro en el color del que juega y, un rato, "Tn" en el botón.
  IndicadorTurno turno;
  turno.color = gestor.turno_color();
  turno.numero = gestor.turnos().numero();
  turno.rotulo = turno.color >= 0 && espera_turno.pendiente();
  // Qué se pinta (textos, tono y puntos) lo deciden pagina_mesa() y pagina_foco(),
  // sin LVGL; los colores, el tema. Solo a la que se ve (la misma que cargar_vista()).
  // La mesa y la lista pintan la misma PaginaMesa, cada una a su manera.
  switch (vista_de_partida()) {
    case VistaCargada::Mesa: {
      // Con el cambio acumulado: sus cápsulas (una, o dos en la pareja de COMANDANTE,
      // paso 54), cada una en el sector de su jugador.
      // Con los nombres (paso 62: ancho_radial los mide, "todos o ninguno").
      PaginaMesa x = pagina_mesa(gestor.partida(), gestor.navegacion(), gestor.idioma(),
                                 gestor.capsulas(), alerta, turno, ancho_radial,
                                 gestor.atacante());
      poner_estado_centro(x.centro, x.boton);   // paso 70.4
      vista_mesa.mostrar(x, tema);
      // Paso 70.7: las marcas de cada jugador, en el borde de su sector.
      {
        MarcasJugadorMesa marcas[JUGADORES_MAX];
        TonoContador tonos[MARCADORES_MAX];
        marcas_de_mesa(gestor.partida(), gestor.marcadores(), marcas, tonos);
        vista_mesa.mostrar_marcas(marcas, tonos, tema);
      }
      mostrar_arrastre(vista_arrastre);
      break;
    }
    case VistaCargada::Lista:
      // Paso 68.a: con el atacante (la fila de quien ataca) y la línea del arrastre.
    {
      PaginaMesa x = pagina_mesa(gestor.partida(), gestor.navegacion(), gestor.idioma(),
                                 gestor.capsulas(), alerta, turno, ancho_radial,
                                 gestor.atacante());
      poner_estado_centro(x.centro, x.boton);   // paso 70.4
      pagina_mesa_poner_marcas(x, gestor.partida(), gestor.marcadores(), ancho_radial);   // 70.8
      vista_lista.mostrar(x, tema);
    }
      mostrar_arrastre(vista_arrastre_lista);
      break;
    case VistaCargada::Foco:
      // FOCO (paso 69.6): con el de arriba y la línea del arrastre.
    {
      PaginaFoco x = pagina_foco(gestor.partida(), gestor.navegacion(), gestor.arriba(),
                                 gestor.idioma(), gestor.capsulas(), alerta, turno, ancho_radial);
      CentroMesa sin_centro;   // FOCO no tiene centro: solo el botón
      poner_estado_centro(sin_centro, x.boton);   // paso 70.4
      pagina_foco_poner_marcas(x, gestor.partida(), gestor.marcadores(), ancho_radial);   // 70.8
      vista_foco.mostrar(x, tema);
    }
      mostrar_arrastre(vista_arrastre_foco);
      break;
    default: break;   // vista_de_partida() solo da MESA, LISTA o FOCO
  }
  // El aviso de un marcador (paso 70.4), encima de la partida, mientras dura su espera.
  const bool aviso = espera_aviso.pendiente() && gestor.pantalla() == Pantalla::Partida;
  vista_aviso.mostrar(aviso ? aviso_marcador(s_juego.def, gestor.marcadores(), s_aviso_marcador,
                                             gestor.partida().config().disposicion)
                            : AvisoMarcador{},
                      tema);
}

// Pasa a la vista de la pantalla actual lo que tiene que pintar. Solo a la que se ve:
// las otras, al volver a ellas, comparan con lo último que pintaron y se ponen al día.
static void mostrar_vista() {
  if (s_modo != ModoRaiz::Magic) {
    vista_radial.ocultar();
    vista_selector.ocultar();
    vista_aviso.ocultar();
  }
  if (s_modo == ModoRaiz::Hub) {
    vista_pagina.poner_marca(!s_en_splash);
    vista_pagina.mostrar(s_hub.pagina(s_sonido), tema);
    vista_pagina.mostrar_grafica(GraficaPartida{}, tema);
    return;
  }
  if (s_modo == ModoRaiz::Yugioh) {
    switch (s_yugioh.pantalla()) {
      case PantallaYgo::MenuModo:
      case PantallaYgo::ConfirmarReset:
        vista_pagina.poner_marca(s_yugioh.pantalla() == PantallaYgo::MenuModo);
        vista_pagina.mostrar(s_yugioh.pagina(), tema);
        vista_pagina.mostrar_grafica(GraficaPartida{}, tema);
        break;
      case PantallaYgo::Moneda: {
        const uint32_t ahora = millis();
        const TextosTirada final = s_yugioh.textos_tirada(animacion.activa());
        vista_tirada.mostrar(tirada_fotograma(final, animacion.fotograma(ahora)), tema);
        vista_tirada.mostrar_pose(pose_moneda(animacion, ahora, s_yugioh.moneda_resultado()), tema);
        break;
      }
      case PantallaYgo::DadoD6: {
        const uint32_t ahora = millis();
        const TextosTirada final = s_yugioh.textos_tirada(animacion.activa());
        vista_tirada.mostrar(tirada_fotograma(final, animacion.fotograma(ahora)), tema);
        vista_tirada.mostrar_pose(pose_dado(animacion, ahora, s_yugioh.dado_actual()), tema);
        break;
      }
      case PantallaYgo::LpDual:
      case PantallaYgo::Reloj:
      case PantallaYgo::Historial:
      case PantallaYgo::Contadores:
        vista_yugioh.mostrar(s_yugioh.estado_vista(), tema);
        break;
    }
    return;
  }
  // SIN JUEGOS (paso 48.6): la única página, en el idioma de los ajustes.
  if (s_sin_juegos) {
    vista_pagina.poner_marca(!s_en_splash);
    vista_pagina.mostrar(pagina_sin_juegos(ajustes.idioma), tema);
    return;
  }
  // El menú radial (paso 57), en lv_layer_top(): solo en su pantalla.
  if (gestor.pantalla() != Pantalla::Radial) vista_radial.ocultar();
  // El selector (paso 69.3), lo mismo.
  if (gestor.pantalla() != Pantalla::Selector) vista_selector.ocultar();
  if (gestor.pantalla() != Pantalla::Partida) vista_aviso.ocultar();   // paso 70.4
  switch (gestor.pantalla()) {
    case Pantalla::Selector:
      // Encima de la partida, que se sigue viendo (y pintando) debajo.
      mostrar_partida();
      vista_selector.mostrar(pagina_selector(gestor.selector(), gestor.selector_proposito(),
                                             gestor.partida().config(), gestor.idioma(),
                                             ancho_radial, gestor.selector_titulo()),
                             tema);
      break;
    case Pantalla::Radial:
      // Encima de la partida, que se sigue viendo (y pintando) debajo.
      mostrar_partida();
      vista_radial.mostrar(pagina_radial(gestor.radial(), gestor.radial_marca(),
                                         gestor.partida(), gestor.navegacion(), gestor.idioma(),
                                         medidor_bateria.estado(), ancho_radial, &gestor.turnos(),
                                         gestor.ahora(), &gestor.marcadores(),
                                         s_enlace.atiende()),
                           tema);
      break;
    case Pantalla::Partida:
      mostrar_partida();
      break;
    case Pantalla::Dado: {
      // Durante la animación, el fotograma que toque; si no hay (fotograma() da -1),
      // tirada_fotograma() devuelve los textos finales tal cual. Y la pose del dado
      // (src/ui/pose_tirada): en qué muesca de su giro va, el cometa del anillo y el
      // destello del remate. Con el mismo ahora para los dos.
      const uint32_t ahora = millis();
      const TextosTirada final = gestor.textos_tirada();
      vista_tirada.mostrar(tirada_fotograma(final, animacion.fotograma(ahora)), tema);
      vista_tirada.mostrar_pose(pose_dado(animacion, ahora, final.dado), tema);
      break;
    }
    case Pantalla::Moneda: {
      // Igual que el dado, con la pose de la moneda: cuánto ha girado y saltado y qué
      // cara enseña, además del cometa y el destello. Con el mismo ahora para los dos,
      // para que la cara y los textos casen.
      const uint32_t ahora = millis();
      const TextosTirada final = gestor.textos_tirada();
      vista_tirada.mostrar(tirada_fotograma(final, animacion.fotograma(ahora)), tema);
      vista_tirada.mostrar_pose(pose_moneda(animacion, ahora, final.cara), tema);
      break;
    }
    case Pantalla::Sorteo: {
      // QUIÉN EMPIEZA (paso 56): a quién apunta en este instante (pose_ruleta: girando, el
      // paso de la animación; si no, el elegido) y, con ello, qué y de qué color
      // (pagina_ruleta), con los colores de los jugadores del sorteo.
      const Sorteo &s = gestor.sorteo();
      vista_ruleta.mostrar(pagina_ruleta(s, pose_ruleta(animacion_ruleta, millis(), s),
                                         gestor.sorteo_config(), gestor.idioma(),
                                         ancho_radial, gestor.sorteo_modo()),
                           tema);
      break;
    }
    case Pantalla::MenuPrincipal:
    case Pantalla::Herramientas:
    case Pantalla::Formato:
    case Pantalla::Contadores:
    case Pantalla::Jugadores:
    case Pantalla::Dispositivo:
    case Pantalla::Pausa:
    case Pantalla::FinPartida:
    case Pantalla::Recibido:
    case Pantalla::Pregunta:
    case Pantalla::Confirmacion:
    case Pantalla::Jugador:
    case Pantalla::Escribir:
    case Pantalla::Conectar:
    case Pantalla::Scrolls:
    case Pantalla::Imprimiendo:
    case Pantalla::NuevaPartida:
    case Pantalla::Cambiando:
      vista_pagina.poner_marca(gestor.pantalla() == Pantalla::MenuPrincipal);
      vista_pagina.mostrar(gestor.pagina(), tema);
      // La mini gráfica de RESULTADO (paso 60.9): la oculta en las demás páginas.
      vista_pagina.mostrar_grafica(gestor.pantalla() == Pantalla::FinPartida
                                       ? gestor.grafica(ancho_radial)
                                       : GraficaPartida{},
                                   tema);
      break;
    case Pantalla::Historial:
      // Paso 60: las filas, con los anchos de la placa (los del radial).
      vista_historial.mostrar(
          pagina_historial(gestor.historial(), gestor.partida(), gestor.historial_resumen(),
                           gestor.historial_seleccion(), gestor.historial_tiempo(),
                           espera_historial.pendiente(), gestor.idioma(), ancho_radial),
          tema);
      break;
  }
}

static void mostrar_bateria();

static void cerrar_splash() {
  if (!s_en_splash) return;
  s_en_splash = false;
  cargar_vista();
  mostrar_vista();
  mostrar_bateria();
}

// Repinta el indicador de batería: en la partida y en el menú radial, nada (paso 55; los avisos
// vibran igual; en el radial, la de su centro, que repinta mostrar_vista()), icono
// y % en las demás. Con BATERÍA en NO no se ve nada, salvo la batería crítica. El ajuste se lee de la copia
// en edición del gestor: así la batería aparece o se va al girar en DISPOSITIVO, y no se lee
// ajustes, que al salir se copia más tarde (tras pintar, con guardar_ajustes). Fuera de
// DISPOSITIVO la copia es igual a gestor.ajustes().
// --- El historial (paso 60) ---

static void historial_al_cerrar(void *ctx);
static void vaciar_historial();

// El búfer de los eventos, en la PSRAM (16 KB); sin PSRAM no se apunta nada.
static void iniciar_historial() {
  const size_t bytes = sizeof(Evento) * HISTORIAL_EVENTOS_MAX;
  Evento *ev = static_cast<Evento *>(psram_pedir(bytes));
  s_historial.usar_bufer(ev, ev != nullptr ? HISTORIAL_EVENTOS_MAX : 0);
  s_historial.al_cerrar(historial_al_cerrar, nullptr);
  if (ev != nullptr) {
    log_info("historial", "%u eventos (%u bytes de PSRAM)", (unsigned)HISTORIAL_EVENTOS_MAX,
             (unsigned)bytes);
  } else {
    log_warn("historial", "sin PSRAM; no se apunta nada");
  }
}

// Lo que ya se ha contado por el Serial: de qué historial (su serie) y cuántos eventos.
static uint32_t s_historial_serie = 0;
static int s_historial_contados = 0;
static bool s_historial_lleno = false;

// Cuenta por el Serial los eventos nuevos ("Historial: J1 VIDAS -5 = 35, T3, 3:10"), una vez en
// cada vuelta de loop(). Lo deshecho por TURNO ATRÁS, también.
static void informar_historial() {
  const Historial &h = s_historial;
  if (h.serie() != s_historial_serie) {
    s_historial_serie = h.serie();
    s_historial_contados = 0;
    s_historial_lleno = false;
  }
  const int n = h.eventos();
  if (n < s_historial_contados) {
    log_info("historial", "TURNO ATRAS quita %d eventos (quedan %d)",
             s_historial_contados - n, n);
    s_historial_contados = n;
  }
  char t[128];
  while (s_historial_contados < n) {
    const int k = historial_texto(h, s_historial_contados, s_juego.def, t, sizeof t);
    if (k <= 0) break;
    log_info("historial", "%s", t);
    s_historial_contados += k;
  }
  if (h.lleno() && !s_historial_lleno) {
    s_historial_lleno = true;
    log_info("historial", "lleno (%d eventos); no se apuntan mas cambios", n);
  }
}

// Lo de la NVS (app/registro_partidas): la placa, el último número y la activa.
static EstadoRegistro s_registro;

static void leer_registro() {
  uint8_t b[REGISTRO_TAM];
  if (!almacen_leer(ALMACEN_CLAVE_HISTORIAL, b, sizeof b) ||
      !registro_decodificar(b, sizeof b, s_registro)) {
    s_registro = EstadoRegistro{};
  }
}

static void guardar_registro() {
  uint8_t b[REGISTRO_TAM];
  registro_codificar(s_registro, b);
  if (!almacen_escribir(ALMACEN_CLAVE_HISTORIAL, b, sizeof b)) {
    log_error("historial", "fallo al escribir el registro en la flash");
  }
}

// Las partidas que hay en /partidas (sus números), hasta max. Los temporales sueltos (un corte
// a mitad de reescribir uno) se borran si borrar_tmp.
static constexpr int PARTIDAS_LISTA_MAX = 32;
static int listar_partidas(uint32_t *ns, int max, bool borrar_tmp = false) {
  static char nombres[PARTIDAS_LISTA_MAX][ALMACEN_JUEGOS_NOMBRE_TAM];
  const int n = juegos_fs_listar_en(ALMACEN_PARTIDAS_CARPETA, nombres, PARTIDAS_LISTA_MAX);
  int k = 0;
  for (int i = 0; i < n; i++) {
    uint32_t num = 0;
    if (registro_numero(nombres[i], num)) {
      if (k < max) ns[k++] = num;
    } else if (borrar_tmp && registro_es_temporal(nombres[i])) {
      char ruta[REGISTRO_RUTA_TAM + ALMACEN_JUEGOS_NOMBRE_TAM];
      snprintf(ruta, sizeof ruta, "%s/%s", ALMACEN_PARTIDAS_CARPETA, nombres[i]);
      juegos_fs_borrar(ruta);
      log_info("partidas", "borrado %s (un corte a medias)", ruta);
    }
  }
  return k;
}

static bool ruta_partida(uint32_t n, char (&ruta)[REGISTRO_RUTA_TAM], bool temporal = false) {
  return registro_ruta(ALMACEN_PARTIDAS_CARPETA, n, temporal, ruta, sizeof ruta);
}

static void borrar_partida_fichero(uint32_t n, const char *motivo) {
  char ruta[REGISTRO_RUTA_TAM];
  if (!ruta_partida(n, ruta)) return;
  const bool ok = juegos_fs_borrar(ruta);
  log_info("historial", "%s %s%s", motivo, ruta, ok ? "" : " (no estaba)");
}

// Deja REGISTRO_ESPACIO_MIN libres como poco, borrando las más viejas (nunca activa).
static bool hacer_sitio(uint32_t activa) {
  for (int intento = 0; intento <= PARTIDAS_LISTA_MAX; intento++) {
    InfoJuegosFs info;
    if (!juegos_fs_info(info)) return false;
    if (info.total - info.usados >= REGISTRO_ESPACIO_MIN) return true;
    uint32_t ns[PARTIDAS_LISTA_MAX];
    const int n = listar_partidas(ns, PARTIDAS_LISTA_MAX);
    const uint32_t v = registro_mas_viejo(ns, n, activa);
    if (v == 0) return false;
    borrar_partida_fichero(v, "sin sitio: se borra");
  }
  return false;
}

// Lo que escribe un historial a trozos (una línea cada vez): la cabecera, los eventos de
// [i, fin) y el cierre (TrozoFs de hw/almacen_juegos).
struct EscritorHistorial {
  const Historial *h = nullptr;
  bool cabecera = false;
  int i = 0;
  int fin = 0;
  bool cierre = false;
  char buf[HISTORIAL_CABECERA_MAX] = {};
};
static EscritorHistorial s_escritor;

static size_t trozo_historial(void *ctx, const char *&datos) {
  EscritorHistorial &w = *static_cast<EscritorHistorial *>(ctx);
  datos = w.buf;
  for (;;) {
    size_t n = 0;
    if (w.cabecera) {
      w.cabecera = false;
      n = historial_linea_cabecera(w.h->cabecera(), w.buf, sizeof w.buf);
    } else if (w.i < w.fin) {
      n = historial_linea_evento(w.h->evento(w.i++), w.buf, sizeof w.buf);
    } else if (w.cierre) {
      w.cierre = false;
      n = historial_linea_cierre(w.h->cierre(), w.buf, sizeof w.buf);
    } else {
      return 0;
    }
    if (n > 0) return n;   // una que no cabe (no pasa: prueba_historial) no se escribe
  }
}

// Lleva el historial a la flash (paso 60.3), en los momentos en que se guarda la partida
// (guardar_partida(), borrar_partida()) y al cerrarse (historial_al_cerrar()): el fichero
// nuevo solo si hay algo (un Cambio, un PASAR o un Valor: decisión 7), entero con .tmp y
// renombrar (nuevo, o tras TURNO ATRÁS), o añadiendo lo nuevo al final. Cerrado, con su
// cierre, y se olvida; DESCARTADA, se borra.
static void vaciar_historial() {
  Historial &h = s_historial;
  if (!h.disponible() || (!h.activo() && !h.cerrado())) return;
  informar_historial();   // lo que quede por contar, antes de olvidarlo
  const bool cerrado = h.cerrado();
  if (cerrado && h.cierre().estado == EstadoCierre::Descartada) {
    if (h.cabecera().n != 0) borrar_partida_fichero(h.cabecera().n, "descartada: se borra");
    s_registro.activa = 0;
    guardar_registro();
    h.olvidar();
    return;
  }
  bool entero = h.reescribir();
  if (h.cabecera().n == 0) {
    if (!h.con_algo()) {
      if (cerrado) h.olvidar();
      return;
    }
    // Uno nuevo: su número, la placa (al azar la primera vez) y hueco entre los 20.
    uint32_t ns[PARTIDAS_LISTA_MAX];
    const int n = listar_partidas(ns, PARTIDAS_LISTA_MAX);
    const uint32_t nuevo = registro_siguiente(s_registro, ns, n);
    if (nuevo == 0) {
      log_info("historial", "no quedan numeros de partida");
      return;
    }
    if (s_registro.uid == 0) s_registro.uid = aleatorio_u32() | 1u;
    uint32_t borrar[PARTIDAS_LISTA_MAX];
    const int b = registro_a_borrar(ns, n, s_registro.activa, HISTORIAL_PARTIDAS_MAX, true, borrar);
    for (int k = 0; k < b; k++) borrar_partida_fichero(borrar[k], "rota: se borra");
    h.poner_numero(nuevo, s_registro.uid);
    s_registro.ultimo = nuevo;
    entero = true;
  }
  if (!hacer_sitio(h.cabecera().n)) {
    log_info("historial", "sin sitio en LittleFS; no se escribe");
    return;
  }
  char ruta[REGISTRO_RUTA_TAM];
  char tmp[REGISTRO_RUTA_TAM];
  if (!ruta_partida(h.cabecera().n, ruta) || !ruta_partida(h.cabecera().n, tmp, true)) return;
  s_escritor.h = &h;
  s_escritor.cabecera = entero;
  s_escritor.i = entero ? 0 : h.escritos();
  s_escritor.fin = h.eventos();
  s_escritor.cierre = cerrado;
  const int nuevos = s_escritor.fin - s_escritor.i;
  bool ok = true;
  size_t bytes = 0;
  if (entero) {
    ok = juegos_fs_guardar_por_partes(tmp, ruta, trozo_historial, &s_escritor, bytes);
  } else if (nuevos > 0 || cerrado) {
    ok = juegos_fs_anadir_por_partes(ruta, trozo_historial, &s_escritor, bytes);
  }
  if (!ok) {
    log_error("historial", "fallo al escribir %s", ruta);
    return;
  }
  h.marcar_escritos(h.eventos());
  if (bytes > 0) {
    size_t total = 0;
    juegos_fs_tam(ruta, total);
    log_info("historial", "%s%d eventos%s -> %s (%u bytes)", entero ? "" : "+", nuevos,
             cerrado ? " y el cierre" : "", ruta, (unsigned)total);
  }
  s_registro.activa = cerrado ? 0 : h.cabecera().n;
  guardar_registro();
  if (cerrado) h.olvidar();
}

// Lo que avisa el historial al cerrarse (Historial::al_cerrar): se lleva a la flash ya.
static void historial_al_cerrar(void *) {
  vaciar_historial();
}

// Sin partida que continuar (no hay, no vale, ya acabó o es de otro juego): su fichero, si lo
// había, se queda sin cierre (SIN ACABAR en PARTIDAS?) y deja de ser el activo.
static void olvidar_activa() {
  if (s_registro.activa == 0) return;
  log_info("historial", "la partida %lu se queda sin acabar", (unsigned long)s_registro.activa);
  s_registro.activa = 0;
  guardar_registro();
}

// Continuar tras reiniciar (paso 60.4): lee el fichero de la activa y, si es de esta misma
// partida (historial_cabecera_casa), sigue en él; si no (no lo hay, no casa, o la partida es de
// la 0.59), empieza otro. Luego un Reanuda y un Valor por cada casilla que no casa con lo
// apuntado (lo que se cambió y no llegó a la flash: menos de 5 s de giros). Paso 71: y un
// Marcador por cada marcador cuyo estado (el de su clave, ya en el gestor con cargar_marcadores())
// no casa con lo que dicen los eventos, para que quien lea el fichero llegue a lo mismo.
static void reanudar_historial(const Partida &p, const EstadoTurnos &t) {
  Historial &h = s_historial;
  if (!h.disponible()) return;
  bool leido = false;
  int leidos = 0;
  char ruta[REGISTRO_RUTA_TAM];
  size_t total = 0;
  if (s_registro.activa != 0 && ruta_partida(s_registro.activa, ruta) &&
      juegos_fs_tam(ruta, total) && total <= HISTORIAL_FICHERO_MAX) {
    char *datos = static_cast<char *>(psram_pedir(total + 1));
    size_t bytes = 0;
    if (datos != nullptr && juegos_fs_leer(ruta, datos, total, bytes) == LecturaJuego::Bien) {
      const LecturaHistorial r = historial_leer(datos, bytes, &s_juego.def, h);
      leido = r.cabecera && !r.cierre && h.cabecera().n == s_registro.activa &&
              historial_cabecera_casa(h.cabecera(), p);
      leidos = r.eventos;
      if (r.resto) log_info("historial", "%s cortado tras %d eventos", ruta, r.eventos);
    }
    psram_soltar(datos);
  }
  if (!leido) {
    if (s_registro.activa != 0) {
      log_info("historial", "la partida %lu no casa con la guardada; se empieza otra",
               (unsigned long)s_registro.activa);
    }
    olvidar_activa();
    h.empezar(historial_cabecera(p));
    leidos = 0;
  }
  const int turno = t.juega != TURNOS_NINGUNO ? t.numero : 0;
  const int antes = h.eventos();
  const int corregidos = historial_reanudar(h, p, t.partida_s, turno);
  const int marcas = historial_marcadores(h, p.definicion(), gestor.marcadores(), t.partida_s, turno);
  // Lo leído no se vuelve a contar por el Serial: desde el Reanuda.
  s_historial_serie = h.serie();
  s_historial_contados = antes;
  if (leido) {
    log_info("historial", "reanuda %08lu (%d eventos, %d valores y %d marcadores corregidos)",
             (unsigned long)s_registro.activa, leidos, corregidos, marcas);
  } else {
    log_info("historial", "nuevo para la partida guardada (%d valores, %d marcadores)",
             corregidos, marcas);
  }
}

// Al arrancar (paso 60.3): "PARTIDAS: 7 ficheros, 23456 bytes; activa 31". Borra los temporales
// sueltos y, si la activa ya no está, la olvida.
static Historial s_lector_arranque;   // sin búfer: solo para mirar cabeceras

// Si la cabecera del fichero de la partida n no es del formato de esta versión (o no se puede
// leer): se deja donde está (paso 76), solo se cuenta. Solo lee la primera línea.
static bool partida_de_otro_formato(const char *ruta) {
  static char cab[HISTORIAL_CABECERA_MAX];
  size_t leidos = 0, total = 0;
  if (juegos_fs_leer_desde(ruta, 0, cab, sizeof cab, leidos, total) != LecturaJuego::Bien) {
    return false;   // no se sabe
  }
  size_t fin = 0;
  while (fin < leidos && cab[fin] != '\n') fin++;
  if (fin >= leidos) return true;   // sin una primera línea entera
  return !historial_leer(cab, fin + 1, nullptr, s_lector_arranque).cabecera;
}

static void informar_partidas() {
  leer_registro();
  uint32_t ns[PARTIDAS_LISTA_MAX];
  int n = listar_partidas(ns, PARTIDAS_LISTA_MAX, true);
  // Paso 76: no se borra ninguna por ser de otro formato (la 0.75 borraba las que no leía): se
  // quedan, history.list las lista con su "format" y se van con el tope de HISTORIAL_PARTIDAS_MAX.
  size_t total = 0;
  bool activa = false;
  int otro_formato = 0;
  for (int i = 0; i < n; i++) {
    char ruta[REGISTRO_RUTA_TAM];
    size_t b = 0;
    if (ruta_partida(ns[i], ruta) && juegos_fs_tam(ruta, b)) total += b;
    if (ns[i] == s_registro.activa) activa = true;
  }
  if (s_registro.activa != 0 && !activa) {
    s_registro.activa = 0;
    guardar_registro();
  }
  // Cuántas no son del formato de esta versión (solo para el log: su primera línea).
  for (int i = 0; i < n; i++) {
    char ruta[REGISTRO_RUTA_TAM];
    if (ruta_partida(ns[i], ruta) && partida_de_otro_formato(ruta)) otro_formato++;
  }
  if (s_registro.activa != 0) {
    log_info("partidas", "%d ficheros (%d de otro formato), %u bytes; activa %lu", n, otro_formato,
             (unsigned)total, (unsigned long)s_registro.activa);
  } else {
    log_info("partidas", "%d ficheros (%d de otro formato), %u bytes; sin activa", n,
             otro_formato, (unsigned)total);
  }
}

static void mostrar_bateria() {
  if (!lvgl_listo) return;
  if (s_modo == ModoRaiz::Hub) {
    vista_bateria.mostrar(medidor_bateria.estado(), s_en_splash,
                          !s_en_splash && gestor.ajustes_en_edicion().bateria_porcentaje, tema);
    return;
  }
  if (s_modo == ModoRaiz::Yugioh) {
    const PantallaYgo py = s_yugioh.pantalla();
    const bool oculta = s_en_splash || py == PantallaYgo::LpDual || py == PantallaYgo::Contadores;
    vista_bateria.mostrar(medidor_bateria.estado(), oculta,
                          !oculta && gestor.ajustes_en_edicion().bateria_porcentaje, tema);
    return;
  }
  // En la partida y en el menú radial (paso 57: su centro enseña la batería), abajo nada.
  // En DADO, MONEDA y QUIÉN EMPIEZA (paso 74.1), solo la crítica: sin %, formato_bateria()
  // enseña únicamente el aviso (bateria_en_pantalla()).
  const Pantalla p = gestor.pantalla();
  const BateriaPantalla b = bateria_en_pantalla(p);
  const bool oculta = s_en_splash || b == BateriaPantalla::Oculta;
  vista_bateria.mostrar(medidor_bateria.estado(), oculta,
                        !s_en_splash && b == BateriaPantalla::Completa &&
                            gestor.ajustes_en_edicion().bateria_porcentaje,
                        tema);
  // La del centro del menú radial, si está abierto (solo repinta si cambia).
  if (!s_sin_juegos && p == Pantalla::Radial) mostrar_vista();
}

// Escribe los n bytes en la clave de la flash y lo cuenta por el Serial con su nombre
// ("partida", "config" o "ajustes"), para ver cuándo se escribe de verdad.
// almacen_escribir() no escribe si lo que hay ya es igual: "sin cambios". Las líneas,
// las mismas que antes de unirlas (paso 35): las que eran println acaban en "\r\n".
static void guardar_clave(const char *clave, const char *nombre, const uint8_t *bytes,
                          size_t n) {
  if (!almacen_escribir(clave, bytes, n)) {
    log_error("guardado", "%s, fallo al escribir en la flash", nombre);
  } else if (almacen_escribio()) {
    log_info("guardado", "%s (%u bytes)", nombre, (unsigned)n);
  } else {
    log_info("guardado", "%s sin cambios", nombre);
  }
}

// Guarda la huella del juego activo (paso 48.5): la config y la partida que se acaban de
// guardar son de él (formato en app/guardado.h). Casi siempre es la que ya había, y
// entonces almacen_escribir() no escribe nada; por eso no se cuenta por el Serial.
static void guardar_huella() {
  uint8_t bytes[GUARDADO_HUELLA_TAM];
  guardado_codificar_huella(s_juego.def.huella, bytes);
  if (!almacen_escribir(ALMACEN_CLAVE_HUELLA, bytes, sizeof bytes)) {
    log_error("guardado", "huella, fallo al escribir en la flash");
  } else if (almacen_escribio()) {
    log_info("guardado", "huella %08lx", (unsigned long)s_juego.def.huella);
  }
}

// Escribe "T7 J3, 12:04" (con turno) o "12:04" (sin él): el turno y la duración de la
// partida, para el Serial (paso 59).
static void texto_turno(const EstadoTurnos &t, char (&buf)[32]) {
  char d[FORMATO_DURACION_TAM];
  formato_duracion(t.partida_s * 1000u, d);
  if (t.juega == TURNOS_NINGUNO) {
    snprintf(buf, sizeof buf, "%s", d);
  } else {
    snprintf(buf, sizeof buf, "T%d J%d, %s", t.numero, t.juega + 1, d);
  }
}

// Guarda la partida en curso en la flash (si no hay, no hace nada) y lo cuenta por el
// Serial (guardar_clave()), con la huella de su juego. Con ella, su turno y su duración (paso
// 59): "Guardado: turno y duracion T7 J3, 12:04".
static void guardar_partida() {
  vaciar_historial();   // paso 60: el historial, con cada guardado
  if (!gestor.partida_en_curso()) return;
  uint8_t bytes[GUARDADO_PARTIDA_MAX];
  const EstadoTurnos t = gestor.turnos_estado();
  const size_t n = guardado_codificar_partida(gestor.partida(), t, bytes, sizeof(bytes));
  guardar_clave(ALMACEN_CLAVE_PARTIDA, "partida", bytes, n);
  // Paso 70: los marcadores, en su clave, con la partida (casi siempre iguales: no se escribe).
  uint8_t marcas[GUARDADO_MARCADORES_TAM];
  guardado_codificar_marcadores(gestor.marcadores(), marcas);
  guardar_clave(ALMACEN_CLAVE_MARCADORES, "marcadores", marcas, sizeof marcas);
  guardar_huella();
  char turno[32];
  texto_turno(t, turno);
  log_info("guardado", "turno y duracion %s", turno);
}

// Borra la partida de la flash (descartada o terminada) y lo cuenta por el Serial, como
// guardar_clave(). Sin ella, al encender el menú no ofrece CONTINUAR.
static void borrar_partida() {
  vaciar_historial();   // paso 60 (ya cerrado: lo lleva el aviso del cierre)
  if (!almacen_borrar(ALMACEN_CLAVE_PARTIDA)) {
    log_error("guardado", "partida, fallo al borrar de la flash");
  } else if (almacen_escribio()) {
    log_info("guardado", "partida borrada");
  } else {
    log_info("guardado", "no habia partida");
  }
  // Paso 70: los marcadores van con ella.
  if (!almacen_borrar(ALMACEN_CLAVE_MARCADORES)) {
    log_error("guardado", "marcadores, fallo al borrar de la flash");
  }
}

// "JUGADOR 2 GANA", "JUGADOR 2 GANA (en la meta)", "EMPATE (nadie en pie)", "EMPATE
// (varios en la meta)" o "PIERDE" (la partida de uno), para el Serial.
static void imprimir_resultado(const char *prefijo, const ResultadoPartida &r,
                               const char *sufijo = "") {
  const bool meta = r.causa == CausaFin::Meta;
  if (r.estado == EstadoPartida::Gana) {
    char jugador[FORMATO_ROTULO_TAM];
    formato_jugador_rotulo(r.ganador, Idioma::Es, jugador);
    log_info("partida", "%s%s GANA%s%s", prefijo, jugador, meta ? " (en la meta)" : "",
             sufijo);
  } else if (r.estado == EstadoPartida::Pierde) {   // paso 85.3: la partida de uno
    log_info("partida", "%sPIERDE%s", prefijo, sufijo);
  } else {
    log_info("partida", "%sEMPATE (%s)%s", prefijo,
             meta ? "varios en la meta" : "nadie en pie", sufijo);
  }
}

// Guarda c como configuración de NUEVA PARTIDA en la flash y lo cuenta por el Serial,
// como guardar_partida() (también con la huella).
static void guardar_config(const ConfigPartida &c) {
  uint8_t bytes[GUARDADO_CONFIG_MAX];
  const size_t n = guardado_codificar_config(s_juego.def, c, bytes, sizeof(bytes));
  guardar_clave(ALMACEN_CLAVE_CONFIG, "config", bytes, n);
  guardar_huella();
}

// Los nombres de los jugadores (paso 62, app/nombres): escribe en buf "J1 ANA, J2 -, J3 -,
// J4 -" con los 4 de nombres, o "ninguno" si no hay ninguno.
static void texto_nombres(const char (&nombres)[JUGADORES_MAX][NOMBRE_TAM], char (&buf)[64]) {
  bool alguno = false;
  for (int j = 0; j < JUGADORES_MAX; j++) alguno = alguno || nombres[j][0] != '\0';
  if (!alguno) {
    snprintf(buf, sizeof buf, "ninguno");
    return;
  }
  size_t n = 0;
  for (int j = 0; j < JUGADORES_MAX && n < sizeof buf; j++) {
    n += snprintf(buf + n, sizeof buf - n, "%sJ%d %s", j > 0 ? ", " : "", j + 1,
                  nombres[j][0] != '\0' ? nombres[j] : "-");
  }
}

// "Nombres: J1 ANA, J2 LUIS, J3 -, J4 - (FORMATO); partida J1 ANA, J2 LUIS; de siempre 3"
// (o "Nombres: ninguno ..."), para el Serial: al arrancar y al guardarlos.
static void imprimir_nombres() {
  char config[64];
  texto_nombres(gestor.config().nombres, config);
  log_info("nombres", "%s (FORMATO)", config);
  if (gestor.partida_en_curso()) {
    char partida[64];
    texto_nombres(gestor.partida().config().nombres, partida);
    log_info("partida", "; partida %s", partida);
  }
  log_info("partida", "; de siempre %d", nombres_recientes_cuantos(gestor.recientes()));
}

// Guarda los nombres (paso 62) en su clave: los de NUEVA PARTIDA, los de la partida en curso
// (sin ella, vacíos) y los de siempre. Solo escribe si algo ha cambiado (almacen_escribir).
static void guardar_nombres() {
  NombresGuardados g;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    nombre_copiar(g.config[j], gestor.config().nombres[j]);
    if (gestor.partida_en_curso()) nombre_copiar(g.partida[j], gestor.partida().config().nombres[j]);
  }
  g.recientes = gestor.recientes();
  uint8_t bytes[NOMBRES_GUARDADO_TAM];
  nombres_codificar(g, bytes);
  guardar_clave(ALMACEN_CLAVE_NOMBRES, "nombres", bytes, sizeof bytes);
  imprimir_nombres();
}

// Lee los nombres de su clave (paso 62). Si no hay o no valen (otra versión, datos dañados),
// sin nombres: no se borra nada, la próxima vez que se guarden se escriben bien.
static NombresGuardados leer_nombres() {
  NombresGuardados g;
  uint8_t bytes[NOMBRES_GUARDADO_TAM];
  if (!almacen_leer(ALMACEN_CLAVE_NOMBRES, bytes, sizeof bytes)) {
    log_info("nombres", "no hay");
  } else if (!nombres_decodificar(bytes, sizeof bytes, g)) {
    g = NombresGuardados{};
    log_warn("nombres", "no valen (otra version o datos dañados); se ignoran");
  }
  return g;
}

// Con cuántas vidas empieza una partida con c: el inicio del contador principal.
static int vidas_inicio(const ConfigPartida &c) {
  return config_contador_inicio(s_juego.def, c, juego_principal(s_juego.def));
}

static void guardar_sonido() {
  uint8_t bytes[4];
  sonido_config_serializar(s_sonido, bytes);
  guardar_clave(ALMACEN_CLAVE_SONIDO, "sonido", bytes, sizeof bytes);
}

static void cargar_sonido() {
  uint8_t bytes[4];
  if (almacen_leer(ALMACEN_CLAVE_SONIDO, bytes, sizeof bytes) &&
      sonido_config_deserializar(bytes, sizeof bytes, s_sonido)) {
    log_info("sonido", "vol %u, clic %s", (unsigned)s_sonido.volumen,
             s_sonido.clic_dial ? "SI" : "NO");
  } else {
    s_sonido = ConfigSonido{};
  }
  audio_configurar(s_sonido);
}

static void guardar_modo_gp(int opcion) {
  const uint8_t v = (opcion == 1) ? 1u : 0u;
  guardar_clave(ALMACEN_CLAVE_MODO_GP, "modo_gp", &v, 1);
}

static int cargar_modo_gp() {
  uint8_t v = 0;
  if (almacen_leer(ALMACEN_CLAVE_MODO_GP, &v, 1) && v <= 1) return static_cast<int>(v);
  return 0;
}

static void guardar_yugioh() {
  uint8_t bytes[YGO_GUARDADO_TAM];
  s_yugioh.duelo().serializar(bytes);
  guardar_clave(ALMACEN_CLAVE_YUGIOH, "yugioh", bytes, sizeof bytes);
}

static void cargar_yugioh(uint32_t ahora_ms) {
  uint8_t bytes[YGO_GUARDADO_TAM];
  if (almacen_leer(ALMACEN_CLAVE_YUGIOH, bytes, sizeof bytes) &&
      s_yugioh.duelo().deserializar(bytes, sizeof bytes, ahora_ms)) {
    log_info("yugioh", "duelo %ld/%ld LP (%u-%u)", static_cast<long>(s_yugioh.duelo().lp(0)),
             static_cast<long>(s_yugioh.duelo().lp(1)),
             (unsigned)s_yugioh.duelo().victorias(0), (unsigned)s_yugioh.duelo().victorias(1));
  }
}

// Guarda los ajustes de la pantalla en la flash y lo cuenta por el Serial, como
// guardar_config(). Tienen su propia clave: cambiarlos no reescribe la config.
static void guardar_ajustes(const AjustesPantalla &a) {
  uint8_t bytes[GUARDADO_AJUSTES_TAM];
  guardado_codificar_ajustes(a, bytes);
  guardar_clave(ALMACEN_CLAVE_AJUSTES, "ajustes", bytes, sizeof(bytes));
}

// Lee de la flash los ajustes de la pantalla y los deja en ajustes. Como con la config:
// si no hay o no valen, los de por defecto, y se escriben. Si están en un formato
// anterior (v1, de antes de poder ocultar el % de la batería; v2, de antes del idioma;
// v3, de antes del byte 6 del paso 53.6, sin uso desde el 60.1; v4, de antes de BLUETOOTH, paso
// 77; v5, de antes de VIBRACIÓN, paso 82.1), se migran y se reescriben ya en el actual en este
// mismo arranque, para no perder lo que eligió el usuario. Solo los lee: ponerlos en marcha es cosa de aplicar_ajustes().
static void cargar_ajustes() {
  // almacen_leer() exige el tamaño exacto: primero se prueba con el del formato actual (8 bytes,
  // la v6) y, si no, con el de la v5 (que mide lo mismo que la v4: la versión sale del primer
  // byte), la v3, la v2 y la v1, en el mismo búfer (caben: ver guardado.h).
  uint8_t bytes[GUARDADO_AJUSTES_TAM];
  bool leidos = false;
  int version_leida = 0;   // la versión de lo leído, si se ha leído
  if (almacen_leer(ALMACEN_CLAVE_AJUSTES, bytes, GUARDADO_AJUSTES_TAM)) {
    leidos = guardado_decodificar_ajustes(bytes, GUARDADO_AJUSTES_TAM, ajustes);
    version_leida = bytes[0];
  } else if (almacen_leer(ALMACEN_CLAVE_AJUSTES, bytes, GUARDADO_AJUSTES_V5_TAM)) {
    leidos = guardado_decodificar_ajustes(bytes, GUARDADO_AJUSTES_V5_TAM, ajustes);
    version_leida = bytes[0];   // la v5 o la v4: miden lo mismo
  } else if (almacen_leer(ALMACEN_CLAVE_AJUSTES, bytes, GUARDADO_AJUSTES_V3_TAM)) {
    leidos = guardado_decodificar_ajustes(bytes, GUARDADO_AJUSTES_V3_TAM, ajustes);
    version_leida = GUARDADO_AJUSTES_V3;
  } else if (almacen_leer(ALMACEN_CLAVE_AJUSTES, bytes, GUARDADO_AJUSTES_V2_TAM)) {
    leidos = guardado_decodificar_ajustes(bytes, GUARDADO_AJUSTES_V2_TAM, ajustes);
    version_leida = GUARDADO_AJUSTES_V2;
  } else if (almacen_leer(ALMACEN_CLAVE_AJUSTES, bytes, GUARDADO_AJUSTES_V1_TAM)) {
    leidos = guardado_decodificar_ajustes(bytes, GUARDADO_AJUSTES_V1_TAM, ajustes);
    version_leida = GUARDADO_AJUSTES_V1;
  }

  if (leidos) {
    // Números a secas: los rótulos (30 S, 2 MIN, NUNCA) son cosa del menú. 0 = nunca.
    const TiemposPantalla t = ajustes_tiempos(ajustes);
    log_info("ajustes", "brillo %d (PWM %u), atenuar %lu ms, apagar %lu ms, "
             "porcentaje %s, idioma %s, bluetooth %s, vibracion %s",
             ajustes.brillo, ajustes_brillo_pwm(ajustes.brillo),
             (unsigned long)t.atenuar_ms, (unsigned long)t.apagar_ms,
             ajustes.bateria_porcentaje ? "SI" : "NO",
             ajustes.idioma == Idioma::En ? "EN" : "ES",
             ajustes.bluetooth ? "SI" : "NO", ajustes.vibracion ? "SI" : "NO");
    if (version_leida != GUARDADO_AJUSTES_VERSION) {
      log_info("ajustes", "v%d -> v%d", version_leida, (int)GUARDADO_AJUSTES_VERSION);
      guardar_ajustes(ajustes);
    }
  } else {
    ajustes = AjustesPantalla{};
    log_warn("ajustes", "no hay o no valen; se usan los de por defecto");
    guardar_ajustes(ajustes);
  }
}

// Brillo (PWM, 0-255) de la retroiluminación para un estado de la luz, según los
// ajustes. Apagada es 0; atenuada, el nivel más bajo (~10 %: se ve, pero gasta poco).
static uint8_t brillo_luz(EstadoLuz estado) {
  switch (estado) {
    case EstadoLuz::Encendida: return ajustes_brillo_pwm(ajustes.brillo);
    case EstadoLuz::Atenuada: return ajustes_brillo_atenuado(ajustes);
    default: return 0;
  }
}

static void aplicar_luz();   // más abajo, junto a atender_luz()

// Pone en marcha los ajustes: pasa los tiempos a la inactividad y, si ya está todo
// arrancado, vuelve a poner la luz del estado actual (por si ha cambiado el brillo).
// En setup() se llama antes de encender la luz, así que ahí basta con los tiempos: la
// luz se enciende ya con brillo_luz(). La copia a TiemposInactividad es porque app/ no
// puede usar el struct de ui/ (ver ajustes_pantalla.h).
// La prueba rápida se pone aquí y no en setup(): si solo se pusiera al arrancar, guardar
// unos ajustes en DISPOSITIVO volvería a los tiempos de verdad a mitad de la prueba.
static void aplicar_ajustes() {
#if INACTIVIDAD_PRUEBA_RAPIDA
  inactividad.cambiar_tiempos({5000, 10000});
#else
  const TiemposPantalla t = ajustes_tiempos(ajustes);
  inactividad.cambiar_tiempos({t.atenuar_ms, t.apagar_ms});
#endif
  if (listo) aplicar_luz();
}

// Si la config y la partida guardadas son del juego activo (paso 48.5): la huella
// guardada (o, si no la hay, la de antes del paso 48.5, GUARDADO_HUELLA_ANTERIOR) tiene
// que ser la suya. Si no lo son, sus bytes no se pueden leer con esta definición: se empieza
// con la config de serie y sin partida. Si lo son y no había huella (una placa que viene
// de la 0.47), se apunta ya, para no depender más de la anterior.
static bool guardado_del_juego() {
  uint8_t bytes[GUARDADO_HUELLA_TAM];
  const bool hay = almacen_leer(ALMACEN_CLAVE_HUELLA, bytes, sizeof bytes);
  const uint32_t guardada =
      hay ? guardado_decodificar_huella(bytes) : GUARDADO_HUELLA_ANTERIOR;
  if (!guardado_es_del_juego(hay, guardada, s_juego.def.huella)) {
    log_info("guardado", "de otro juego (huella %08lx%s, el activo %08lx): config de "
             "serie y sin partida",
             (unsigned long)guardada, hay ? "" : ", la de antes del paso 48",
             (unsigned long)s_juego.def.huella);
    return false;
  }
  if (!hay) guardar_huella();
  return true;
}

// Lee de la flash la configuración de NUEVA PARTIDA, los ajustes de la pantalla y la
// partida que hubiera, y deja el gestor y ajustes con ellos. Antes de mostrar nada (y
// de encender la luz): así la primera pantalla ya es la buena, y con su brillo. La NVS
// ya está abierta (cargar_juego_activo()).
// En SIN JUEGOS solo los ajustes (el idioma y el brillo de esa página): la config y la
// partida se dejan como están, sin leerlas ni borrarlas, por si vuelve su juego.
static void cargar_guardado() {
  cargar_ajustes();
  if (s_sin_juegos) {
    gestor.cargar_ajustes(ajustes);   // la batería mira el % en la copia del gestor
    return;
  }

  // El tamaño de lo guardado sale de la definición del juego (app/guardado).
  const DefinicionJuego &juego = s_juego.def;
  const bool del_juego = guardado_del_juego();
  ConfigPartida config = config_de_serie(juego);
  uint8_t bytes_config[GUARDADO_CONFIG_MAX];
  // almacen_leer() exige el tamaño exacto: se prueba cada versión de la config, de la v5 a la más
  // vieja que se migra (app/guardado, paso 76), una por tamaño distinto; las anteriores se leen
  // con lo que no tienen (la v4, TURNOS en NO) y se escriben en la actual al guardar FORMATO.
  size_t tam_config = 0;
  bool config_leida = false;
  if (del_juego) {
    size_t probado = 0;
    for (int v = GUARDADO_VERSION; v >= GUARDADO_CONFIG_DESDE && !config_leida; v--) {
      const size_t t = guardado_config_tam_version(juego, static_cast<uint8_t>(v));
      if (t == 0 || t == probado) continue;
      probado = t;
      config_leida = almacen_leer(ALMACEN_CLAVE_CONFIG, bytes_config, t);
      if (config_leida) tam_config = t;
    }
  }
  if (config_leida && guardado_decodificar_config(juego, bytes_config, tam_config, config)) {
    if (tam_config != guardado_config_tam(juego)) {
      log_info("config", "v%d -> v%d", (int)bytes_config[0], (int)GUARDADO_VERSION);
    }
    log_info("config", "%d jugadores, %d vidas, vista %s, turnos %s",
             config.jugadores, vidas_inicio(config),
             fila_formato_vista_texto(config.disposicion, Idioma::Es),
             config.turnos ? "SI" : "NO");
  } else {
    // No hay (primer arranque), es de otra versión o de otro juego: la de serie del
    // juego, y se escribe (con la huella) para que la próxima vez ya esté (si ya es
    // igual, almacen_escribir() no hace nada).
    config = config_de_serie(juego);
    log_warn("config", "no hay o no vale; se usa la de serie del juego");
    guardar_config(config);
  }
  // Los nombres (paso 62): de su clave, no de la config (de la placa, no del juego: valen
  // también con la config de serie o tras cambiar de juego).
  const NombresGuardados nombres = leer_nombres();
  for (int j = 0; j < JUGADORES_MAX; j++) nombre_copiar(config.nombres[j], nombres.config[j]);
  config = config_normalizada(juego, config);
  // Paso 72.3: UNO ya no se elige; una config guardada con él pasa a FOCO (y se escribe).
  if (config_sin_uno(config)) {
    log_info("config", "UNO ya no esta; pasa a FOCO");
    guardar_config(config);
  }
  gestor = GestorPantallas(juego, config, aleatorio_u32);   // ¡con la fuente! (ver arriba)
  // Después de crear el gestor (como usar_historial() en setup()): los de siempre.
  gestor.poner_recientes(nombres.recientes);
  gestor.usar_ble(PLACA_TIENE_BLE);   // sin BLE (el P4), DISPOSITIVO sin BLUETOOTH ni IMPRESORA

  // Después de "gestor = GestorPantallas(...)": esa línea crea un gestor nuevo, con los
  // ajustes por defecto, y pisaría unos cargados antes (como pasaría con la fuente).
  gestor.cargar_ajustes(ajustes);

  if (!del_juego) {
    olvidar_activa();   // paso 60
    borrar_partida();   // de otro juego: no se puede leer
    imprimir_nombres();
    return;
  }
  uint8_t bytes_partida[GUARDADO_PARTIDA_MAX];
  // Como la config: la v5 y, si no, la v4 (sin turno y con la duración a 0).
  size_t tam_partida = guardado_partida_tam(juego);
  bool partida_leida = almacen_leer(ALMACEN_CLAVE_PARTIDA, bytes_partida, tam_partida);
  if (!partida_leida) {
    tam_partida = guardado_partida_v4_tam(juego);
    partida_leida = almacen_leer(ALMACEN_CLAVE_PARTIDA, bytes_partida, tam_partida);
  }
  Partida partida(juego);
  EstadoTurnos turno;
  if (!partida_leida) {
    olvidar_activa();   // paso 60
    log_info("partida", "no hay");
  } else if (!guardado_decodificar_partida(bytes_partida, tam_partida, partida, turno)) {
    // Se deja en la flash: la próxima partida la sobrescribe.
    log_warn("partida", "no vale (otra versión o datos dañados); se ignora");
    olvidar_activa();   // paso 60
  } else if (partida_resultado(partida).estado != EstadoPartida::EnCurso) {
    // Ya había acabado (se apagó en el fin, o tras CORREGIR sin resucitar a nadie): no
    // se ofrece CONTINUAR con ella, se borra.
    imprimir_resultado("Partida guardada: terminada (", partida_resultado(partida),
                       "); se borra");
    olvidar_activa();   // paso 60
    borrar_partida();
  } else {
    partida.poner_nombres(nombres.partida);   // paso 62: no van en sus bytes
    // Paso 72.3: lo mismo con la vista de la partida; el siguiente guardado ya escribe FOCO.
    if (partida.config().disposicion == Disposicion::Uno) {
      partida.poner_disposicion(Disposicion::Foco);
      log_info("partida", "UNO ya no esta; pasa a FOCO");
    }
    gestor.cargar_partida(partida, turno);
    // Paso 70: los marcadores, de su clave, después de cargar_partida() (que los vacía). Si no
    // hay o no valen para el juego, vacíos: no se borra nada, el próximo guardado los escribe.
    {
      uint8_t marcas[GUARDADO_MARCADORES_TAM];
      EstadoMarcadores e;
      const bool leidos = almacen_leer(ALMACEN_CLAVE_MARCADORES, marcas, sizeof marcas) &&
                          guardado_decodificar_marcadores(juego, marcas, sizeof marcas, e);
      if (leidos) gestor.cargar_marcadores(e);
      if (juego.n_marcadores > 0) {
        log_info("marcadores", "%s", leidos ? "leidos" : "no hay o no valen; vacios");
      }
    }
    reanudar_historial(partida, turno);   // paso 60.4
    if (tam_partida != guardado_partida_tam(juego)) {
      log_info("partida", "v%d -> v%d", (int)bytes_partida[0],
               (int)GUARDADO_VERSION);
    }
    char t[32];
    texto_turno(turno, t);
    log_info("partida", "%d jugadores, %d vidas de inicio; J1 con %d vidas; %s",
             partida.jugadores(), vidas_inicio(partida.config()),
             partida.valor(0, partida.principal()), t);
  }
  imprimir_nombres();
}

// Escribe por el Serial si la definición del juego vale (paso 37): juego_validar (las
// reglas) y aspecto_validar (que existen su icono y su tono), y lo devuelve. El catálogo
// ya lo ha mirado al arrancar; se vuelve a mirar con lo que se ha leído de verdad, por si
// el fichero ha cambiado entre medias.
static bool informar_juego(const DefinicionJuego &def) {
  const ErrorJuego e = juego_validar(def);
  const ErrorAspecto a = aspecto_validar(def);
  if (e.vale() && a.vale()) {
    // Paso 70: también cuántos marcadores tiene.
    log_info("juego", "%s v%d vale (%d contadores, %d presets, %d marcadores, huella %08lx)",
             def.id, def.version, def.n_contadores, def.n_presets, def.n_marcadores,
             (unsigned long)def.huella);
  } else if (!e.vale()) {
    log_warn("juego", "%s NO VALE: %s (contador %d, preset %d, marcador %d)",
             def.id != nullptr ? def.id : "?", juego_regla_texto(e.regla), e.contador,
             e.preset, e.marcador);
  } else {
    log_warn("juego", "%s NO VALE: %s (contador %d, marcador %d)", def.id,
             aspecto_regla_texto(a.regla), a.contador, a.marcador);
  }
  return e.vale() && a.vale();
}

// Monta el sistema de ficheros de los juegos (paso 48.1) y escribe por el Serial cuánto
// ha tardado y si ha formateado (la primera vez con este firmware: la NVS no se toca).
// También la memoria libre después de montar, para tenerla medida antes de cargar juegos
// desde la flash. Si falla, el catálogo sale vacío y la placa, en SIN JUEGOS.
static void iniciar_juegos_fs() {
  const InicioJuegosFs r = juegos_fs_iniciar();
  if (r.formateado) {
    log_info("littlefs", "formateado en %lu ms (primera vez)",
             (unsigned long)r.ms_formatear);
  }
  if (!r.montado) {
    log_error("littlefs", "fallo al montar (%lu ms%s); se sigue sin juegos",
              (unsigned long)(r.ms_montar + r.ms_formatear),
              r.ms_formatear > 0 ? ", también al formatear" : "");
  } else {
    InfoJuegosFs info;
    juegos_fs_info(info);
    log_info("littlefs", "montado en %lu ms, %u de %u bytes usados, %s %s, %s %s, %s %s",
             (unsigned long)r.ms_montar, (unsigned)info.usados, (unsigned)info.total,
             ALMACEN_JUEGOS_CARPETA, r.carpeta ? "lista" : "NO SE PUDO CREAR",
             ALMACEN_PARTIDAS_CARPETA, r.partidas ? "lista" : "NO SE PUDO CREAR",
             ALMACEN_SCROLLS_CARPETA, r.scrolls ? "lista" : "NO SE PUDO CREAR");
  }
  log_info("memoria", "heap libre %lu, bloque mayor %lu, PSRAM libre %lu",
           (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap(),
           (unsigned long)ESP.getFreePsram());
}

// Si LittleFS está montado y no hay ningún juego en /juegos, siembra Magic en español de serie
// para que el dispositivo arranque listo para usar en el primer encendido.
static void sembrar_juego_inicial() {
  char nombres[JUEGOS_MAX][ALMACEN_JUEGOS_NOMBRE_TAM];
  if (juegos_fs_listar(nombres, JUEGOS_MAX) != 0) return;
  char ruta[CATALOGO_RUTA_TAM], ruta_tmp[CATALOGO_RUTA_TAM];
  if (!catalogo_ruta("magic", false, ruta, sizeof ruta) ||
      !catalogo_ruta("magic", true, ruta_tmp, sizeof ruta_tmp)) {
    return;
  }
  if (juegos_fs_guardar(ruta_tmp, ruta, JUEGO_INICIAL_MAGIC, sizeof(JUEGO_INICIAL_MAGIC) - 1)) {
    log_info("juego", "Magic sembrado de serie (%u bytes)",
             (unsigned)(sizeof(JUEGO_INICIAL_MAGIC) - 1));
  } else {
    log_warn("juego", "no se pudo sembrar Magic inicial");
  }
}

// Los juegos de LittleFS (paso 48.3): uno por fichero /juegos/<id>.json, cada uno leído
// y validado una vez al arrancar. De ahí sale el activo (paso 48.5,
// cargar_juego_activo()); se lista con "JUEGOS?" y se cambia por el Serial (paso 48.4:
// "JUEGO", "T" y "BORRAR").
static CatalogoJuegos s_catalogo;

// Lo que dice aspecto_validar (ui/aspecto_contador) con la forma que pide el catálogo,
// que no sabe de ui/: el nombre de la regla, o nullptr si vale.
static const char *validar_aspecto(const DefinicionJuego &def, int &contador,
                                   int &marcador) {
  const ErrorAspecto a = aspecto_validar(def);
  contador = a.contador;
  marcador = a.marcador;
  return a.vale() ? nullptr : aspecto_regla_nombre(a.regla);
}

// Un JuegoCargado de trabajo, en la PSRAM: ocupa más de 8 KB, y solo hace falta mientras
// se lee un JSON (no en la pila de loop(), de 8 KB, ni estático para siempre). nullptr si
// no hay memoria. Se suelta con soltar_juego_cargado().
static JuegoCargado *pedir_juego_cargado() {
  void *p = psram_pedir(sizeof(JuegoCargado));
  return p != nullptr ? new (p) JuegoCargado() : nullptr;
}

static void soltar_juego_cargado(JuegoCargado *j) {
  if (j == nullptr) return;
  j->~JuegoCargado();
  psram_soltar(j);
}

// El id del juego que se está jugando (el de s_juego), o nullptr en SIN JUEGOS ("-" en
// "JUEGOS?"). Es el que se leyó al arrancar: si luego se borra o se sustituye su fichero,
// se sigue jugando con la copia de la RAM hasta reiniciar.
static const char *id_activo() { return s_sin_juegos ? nullptr : s_juego.def.id; }

// Escribe el catálogo por el Serial, con las mismas líneas que "JUEGOS?" pero sin el
// "ORBE " delante: al arrancar nadie lo ha pedido, y la web solo lee las que lo llevan.
static void imprimir_catalogo() {
  log_info("catalogo", "%d de %d juegos, activo %s", s_catalogo.n, JUEGOS_MAX,
           id_activo() != nullptr ? id_activo() : "-");
  char linea[112];
  for (int i = 0; i < s_catalogo.n; i++) {
    if (catalogo_linea(s_catalogo.entradas[i], linea, sizeof linea)) {
      log_info("catalogo", "%s", linea);
    }
  }
}

// Ficheros de la carpeta que se miran al arrancar: los JUEGOS_MAX juegos y lo que haya
// además (temporales de una escritura cortada, ficheros de otros).
static constexpr int CATALOGO_LISTA_MAX = 32;

// La entrada de un fichero que no se ha podido leer entero.
static EntradaCatalogo entrada_sin_leer(const char *id, size_t bytes, const char *fallo) {
  EntradaCatalogo e;
  snprintf(e.id, sizeof e.id, "%s", id);
  e.bytes = (uint32_t)bytes;
  snprintf(e.fallo, sizeof e.fallo, "%s", fallo);
  return e;
}

// Construye el catálogo con lo que hay en /juegos: borra los temporales (*.tmp, de un
// guardado que se cortó: el bueno sigue entero, juegos_fs_guardar) y lee y valida cada
// <id>.json. Los demás ficheros no se tocan. Todo lo grande (la lista, el JSON y la
// definición de trabajo) va en la PSRAM y se suelta al acabar. true si el catálogo tiene todos los
// juegos de la carpeta (0.78.0: solo entonces se borran al arrancar los scrolls sin juego).
static bool construir_catalogo() {
  s_catalogo = CatalogoJuegos{};
  bool completo = false;
  auto *nombres = static_cast<char (*)[ALMACEN_JUEGOS_NOMBRE_TAM]>(
      psram_pedir(CATALOGO_LISTA_MAX * ALMACEN_JUEGOS_NOMBRE_TAM));
  char *json = static_cast<char *>(psram_pedir(JUEGO_JSON_MAX));
  JuegoCargado *trabajo = pedir_juego_cargado();
  const int n = nombres != nullptr ? juegos_fs_listar(nombres, CATALOGO_LISTA_MAX) : -1;
  if (json == nullptr || trabajo == nullptr || nombres == nullptr) {
    log_warn("catalogo", "sin memoria (PSRAM); se sigue sin juegos");
  } else if (n < 0) {
    log_error("catalogo", "no se puede leer la carpeta; se sigue sin juegos");
  } else {
    completo = n < CATALOGO_LISTA_MAX;   // con la lista llena, puede que falte alguno
    for (int k = 0; k < n; k++) {
      const char *nombre = nombres[k];
      char ruta[CATALOGO_RUTA_TAM + ALMACEN_JUEGOS_NOMBRE_TAM];
      char id[JUEGO_ID_MAX + 1];
      if (catalogo_es_temporal(nombre)) {
        snprintf(ruta, sizeof ruta, "%s/%s", ALMACEN_JUEGOS_CARPETA, nombre);
        log_info("catalogo", "%s es de un guardado cortado: %s", nombre,
                 juegos_fs_borrar(ruta) ? "borrado" : "NO SE PUDO BORRAR");
        continue;
      }
      if (!catalogo_id_de_fichero(nombre, id)) {
        log_info("catalogo", "%s no es de ningun juego; se deja", nombre);
        continue;
      }
      if (s_catalogo.n >= JUEGOS_MAX) {
        log_warn("catalogo", "%s no cabe (ya hay %d); se ignora", nombre,
                 JUEGOS_MAX);
        completo = false;
        continue;
      }
      catalogo_ruta(id, false, ruta, sizeof ruta);
      size_t bytes = 0;
      EntradaCatalogo e;
      DetalleFallo detalle;
      switch (juegos_fs_leer(ruta, json, JUEGO_JSON_MAX, bytes)) {
        case LecturaJuego::Bien:
          catalogo_evaluar(json, bytes, id, validar_aspecto, *trabajo, e, detalle);
          break;
        case LecturaJuego::Grande: e = entrada_sin_leer(id, bytes, "TooBig"); break;
        case LecturaJuego::Fallo:  e = entrada_sin_leer(id, bytes, "Read"); break;
      }
      catalogo_poner(s_catalogo, e);
    }
  }
  soltar_juego_cargado(trabajo);
  psram_soltar(json);
  psram_soltar(nombres);
  imprimir_catalogo();
  return completo;
}

// Elige el juego activo y lo lee entero a s_juego (paso 48.5): el de la clave "juego" de
// la NVS si está en el catálogo y vale; si no, el primero que vale
// (catalogo_elegir_activo, por id). Si no vale ninguno, o el fichero ya no se puede leer
// o no vale (cambiado entre medias), SIN JUEGOS (s_sin_juegos, paso 48.6). Si el activo no es el guardado, se
// guarda: así sigue siendo el mismo aunque luego llegue otro que vaya antes por id.
// Abre también la NVS (almacen_iniciar): la primera que la usa.
static void cargar_juego_activo() {
  if (!almacen_iniciar()) {
    log_error("almacen", "almacen_iniciar: fallo (NVS); se juega sin guardar");
  }
  uint8_t bytes[GUARDADO_JUEGO_TAM];
  char guardado[GUARDADO_JUEGO_TAM] = "";
  const bool hay_guardado = almacen_leer(ALMACEN_CLAVE_JUEGO, bytes, sizeof bytes) &&
                            guardado_decodificar_juego(bytes, sizeof bytes, guardado);
  const int i = catalogo_elegir_activo(s_catalogo, hay_guardado ? guardado : nullptr);
  s_sin_juegos = true;
  s_juego.def = s_juego_vacio;
  if (i < 0) {
    log_info("juego", "no hay ninguno que valga: SIN JUEGOS");
    return;
  }

  const char *id = s_catalogo.entradas[i].id;
  char ruta[CATALOGO_RUTA_TAM];
  char *json = static_cast<char *>(psram_pedir(JUEGO_JSON_MAX));
  size_t n = 0;
  bool leido = false;
  if (json == nullptr) {
    log_warn("juego", "sin memoria (PSRAM) para leerlo: SIN JUEGOS");
  } else if (!catalogo_ruta(id, false, ruta, sizeof ruta) ||
             juegos_fs_leer(ruta, json, JUEGO_JSON_MAX, n) != LecturaJuego::Bien) {
    log_error("juego", "no se puede leer %s: SIN JUEGOS", id);
  } else {
    const ErrorForma f = juego_leer_json(json, n, s_juego);
    if (!f.vale()) {
      log_warn("juego", "%s no vale: %s (en \"%s\"): SIN JUEGOS", id,
               forma_motivo_texto(f.motivo), f.ruta);
    } else {
      leido = informar_juego(s_juego.def);
    }
  }
  psram_soltar(json);
  if (!leido) {
    s_juego.def = s_juego_vacio;   // lo leído a medias no se usa
    return;
  }
  s_sin_juegos = false;
  const bool es_el_guardado = hay_guardado && strcmp(guardado, s_juego.def.id) == 0;
  log_info("juego", "activo %s (%s)", s_juego.def.id,
           es_el_guardado ? "el guardado" : "el primero que vale");
  if (!es_el_guardado) {
    uint8_t activo[GUARDADO_JUEGO_TAM];
    if (guardado_codificar_juego(s_juego.def.id, activo)) {
      guardar_clave(ALMACEN_CLAVE_JUEGO, "juego", activo, sizeof activo);
    }
  }
}

// Las etiquetas de MESA del juego activo (paso 50.3): "VIDAS" bajo el número, girada
// hacia su jugador. Las compone y gira la placa al arrancar (ui/etiquetas_mesa), porque
// con los juegos en LittleFS no se sabe cuáles habrá; cambiar de juego ya reinicia, así
// que se hacen una vez y para siempre. Todo en la PSRAM: el trabajo (componer y girar un
// texto) se suelta al acabar; las imágenes se quedan mientras dure (s_etiquetas_mesa
// apunta a ellas y vista_mesa, también). La línea "MESA:" se queda siempre (paso 50,
// decisión D8): con Magic tiene que decir lo mismo que prueba_etiquetas_mesa en el PC,
// menos el tiempo. Sin juego, sin PSRAM o si algo falla, MESA va sin etiquetas, como en
// el paso 48.
static EtiquetasMesa s_etiquetas_mesa;

static void preparar_etiquetas_mesa() {
  if (s_sin_juegos) return;
  const unsigned long t0 = micros();
  FuenteA8Lvgl fuente(montserrat_texto_14);
  const size_t n_trabajo = etiquetas_mesa_trabajo(s_juego.def, fuente);
  uint8_t *trabajo = static_cast<uint8_t *>(psram_pedir(n_trabajo));
  const size_t n = trabajo != nullptr
                       ? etiquetas_mesa_bytes(s_juego.def, fuente, trabajo, n_trabajo) : 0;
  uint8_t *bufer = n > 0 ? static_cast<uint8_t *>(psram_pedir(n)) : nullptr;
  const bool ok = bufer != nullptr &&
                  etiquetas_mesa_generar(s_juego.def, fuente, trabajo, n_trabajo, bufer, n,
                                         s_etiquetas_mesa);
  psram_soltar(trabajo);
  if (!ok) {
    psram_soltar(bufer);
    log_info("mesa", "sin etiquetas (trabajo %u bytes, imágenes %u bytes)",
             (unsigned)n_trabajo, (unsigned)n);
    return;
  }
  vista_mesa.preparar_etiquetas(&s_etiquetas_mesa);
  const unsigned long us = micros() - t0;
  log_info("mesa", "%d etiquetas, %d imágenes, %u bytes, crc %08lx, %lu.%lu ms",
           s_etiquetas_mesa.textos, s_etiquetas_mesa.imagenes,
           (unsigned)s_etiquetas_mesa.bytes, (unsigned long)s_etiquetas_mesa.crc,
           us / 1000, (us / 100) % 10);
  // Una etiqueta que no cabe en el cristal no se ve (ui/pose_mesa, paso 55: tinta más allá
  // de r 164; hasta el 54, la muy alta en J1, por la batería), y en DOS Y DOS con 4, una muy
  // ancha para su cuadrante (decisión D9): se dice una vez, aquí, con el texto.
  // Con el idioma de serie: la etiqueta es la misma en los dos (paso 63), y "Jn", que es lo
  // que cambia con el idioma, no entra en si se ve.
  const Idioma idioma = IDIOMA_DEFECTO;
  for (int c = 0; c < s_juego.def.n_contadores && c < CONTADORES_MAX; c++) {
    const EtiquetaMesa *e = etiquetas_mesa_de(s_etiquetas_mesa, c);
    if (e == nullptr) continue;
    const char *texto = juego_texto(s_juego.def.contadores[c].etiqueta_mesa);
    for (int n = MESA_JUGADORES_MIN; n <= JUGADORES_MAX; n++) {
      bool cabe = true;
      for (int j = 0; j < n; j++) cabe = cabe && pose_mesa(n, j, "0", idioma, e).etiqueta.visible;
      if (!cabe) log_warn("mesa", "\"%s\" no cabe en MESA con %d: no se verá", texto, n);
    }
    bool cabe = true;
    for (int j = 0; j < 4; j++) {
      cabe = cabe && pose_mesa_en(Disposicion::DosYDos, 4, j, "0", idioma, e).etiqueta.visible;
    }
    if (!cabe) log_warn("mesa", "\"%s\" no cabe en DOS Y DOS con 4: no se verá", texto);
  }
}

// Los nombres de MESA y DOS Y DOS (paso 62, ui/nombres_mesa): las imágenes de la partida en curso,
// en un búfer fijo de la PSRAM que se pide una vez (preparar_nombres_mesa(), en setup()) y se
// rellena con cada partida (regenerar_nombres_mesa(): al arrancar y al empezar una). Sin PSRAM
// o si algo falla, "Jn". La línea "NOMBRES:" dice lo que ha salido (con el mismo CRC que
// prueba_nombres_mesa en el PC para los mismos nombres).
static NombresMesa s_nombres_mesa;
static uint8_t *s_nombres_trabajo = nullptr;
static uint8_t *s_nombres_bufer = nullptr;

static void regenerar_nombres_mesa() {
  if (s_sin_juegos) return;
  const ConfigPartida &c = gestor.partida().config();
  const unsigned long t0 = micros();
  FuenteA8Lvgl f14(montserrat_texto_14);
  FuenteA8Lvgl f24(montserrat_texto_24);
  const bool ok = nombres_mesa_generar(c, f14, f24, ancho_radial, s_nombres_trabajo,
                                       NOMBRES_MESA_TRABAJO, s_nombres_bufer, NOMBRES_MESA_BUFER,
                                       s_nombres_mesa);
  vista_mesa.preparar_nombres(&s_nombres_mesa);
  const unsigned long us = micros() - t0;
  if (c.disposicion != Disposicion::Alrededor && c.disposicion != Disposicion::DosYDos) return;
  if (!ok) {
    log_warn("nombres", "no caben o sin PSRAM (bufer %s): \"Jn\"",
             s_nombres_bufer != nullptr ? "si" : "no");
  } else if (s_nombres_mesa.talla == 0) {
    log_warn("nombres", "\"Jn\" (sin nombres o alguno no cabe)");
  } else {
    log_info("nombres", "talla %d, %d imágenes, %u bytes, crc %08lx, %lu.%lu ms",
             s_nombres_mesa.talla, s_nombres_mesa.imagenes, (unsigned)s_nombres_mesa.bytes,
             (unsigned long)s_nombres_mesa.crc, us / 1000, (us / 100) % 10);
  }
}

static void preparar_nombres_mesa() {
  if (s_sin_juegos) return;
  s_nombres_trabajo = static_cast<uint8_t *>(psram_pedir(NOMBRES_MESA_TRABAJO));
  s_nombres_bufer = static_cast<uint8_t *>(psram_pedir(NOMBRES_MESA_BUFER));
  if (s_nombres_trabajo == nullptr || s_nombres_bufer == nullptr) {
    psram_soltar(s_nombres_trabajo);
    psram_soltar(s_nombres_bufer);
    s_nombres_trabajo = s_nombres_bufer = nullptr;
  }
  regenerar_nombres_mesa();
}

// Los iconos del centro de la mesa (paso 55): el de cada contador del juego activo, girado a
// los giros de MESA (ui/iconos_centro). Como las etiquetas: al arrancar, en la PSRAM (el
// trabajo se suelta al acabar; las imágenes se quedan, s_iconos_centro y vista_mesa apuntan
// a ellas), con su línea "CENTRO:" en el Serial, que con Magic tiene que decir lo mismo que
// prueba_iconos_centro en el PC, menos el tiempo. Sin juego, sin PSRAM o si algo falla, el
// centro va sin icono (el círculo vacío).
static IconosCentro s_iconos_centro;

static void preparar_iconos_centro() {
  if (s_sin_juegos) return;
  const unsigned long t0 = micros();
  const size_t n_trabajo = iconos_centro_trabajo();
  uint8_t *trabajo = static_cast<uint8_t *>(psram_pedir(n_trabajo));
  const size_t n = trabajo != nullptr ? iconos_centro_bytes(s_juego.def, trabajo, n_trabajo) : 0;
  uint8_t *bufer = n > 0 ? static_cast<uint8_t *>(psram_pedir(n)) : nullptr;
  const bool ok = bufer != nullptr &&
                  iconos_centro_generar(s_juego.def, trabajo, n_trabajo, bufer, n,
                                        s_iconos_centro);
  psram_soltar(trabajo);
  if (!ok) {
    psram_soltar(bufer);
    log_info("centro", "sin iconos (trabajo %u bytes, imágenes %u bytes)",
             (unsigned)n_trabajo, (unsigned)n);
    return;
  }
  vista_mesa.preparar_iconos(&s_iconos_centro);
  const unsigned long us = micros() - t0;
  log_info("centro", "%d iconos, %d imágenes, %u bytes, crc %08lx, %lu.%lu ms",
           s_iconos_centro.iconos, s_iconos_centro.imagenes,
           (unsigned)s_iconos_centro.bytes, (unsigned long)s_iconos_centro.crc,
           us / 1000, (us / 100) % 10);
}

// Las marcas de los jugadores en la mesa (paso 70.7, ui/iconos_marcas): las del juego activo ya
// giradas, en la PSRAM, como los iconos del centro, con su línea "MARCAS:" (la de
// prueba_iconos_centro en el PC, menos el tiempo). Y las lv_image de la mesa, las justas para el
// juego (por jugador, las marcas y los sí/no que tiene). Sin marcadores, nada; sin PSRAM, sin
// marcas en la mesa.
static IconosMarcas s_iconos_marcas;

static void preparar_iconos_marcas() {
  if (s_sin_juegos) return;
  const int por_jugador = iconos_marcas_por_jugador(s_juego.def);
  if (por_jugador == 0) return;
  const unsigned long t0 = micros();
  const size_t n_trabajo = iconos_marcas_trabajo();
  uint8_t *trabajo = static_cast<uint8_t *>(psram_pedir(n_trabajo));
  const size_t n = trabajo != nullptr ? iconos_marcas_bytes(s_juego.def, trabajo, n_trabajo) : 0;
  uint8_t *bufer = n > 0 ? static_cast<uint8_t *>(psram_pedir(n)) : nullptr;
  const bool ok = bufer != nullptr &&
                  iconos_marcas_generar(s_juego.def, trabajo, n_trabajo, bufer, n, s_iconos_marcas);
  psram_soltar(trabajo);
  if (!ok) {
    psram_soltar(bufer);
    log_info("marcas", "sin iconos (trabajo %u bytes, imágenes %u bytes)",
             (unsigned)n_trabajo, (unsigned)n);
    return;
  }
  if (!vista_mesa.preparar_marcas(&s_iconos_marcas, por_jugador)) {
    log_warn("marcas", "vista_mesa sin memoria de LVGL para sus imágenes");
  }

  const unsigned long us = micros() - t0;
  log_info("marcas", "%d iconos, %d imágenes, %u bytes, crc %08lx, %d por jugador, %lu.%lu ms",
           s_iconos_marcas.iconos, s_iconos_marcas.imagenes, (unsigned)s_iconos_marcas.bytes,
           (unsigned long)s_iconos_marcas.crc, por_jugador, us / 1000, (us / 100) % 10);
}

// Las marcas de LISTA y FOCO (paso 70.8): los iconos de la flash, derechos (no piden PSRAM);
// las lv_image justas para el juego activo. Tras crear las tres vistas.
static void preparar_marcas_vistas() {
  if (s_sin_juegos) return;
  const int por_jugador = iconos_marcas_por_jugador(s_juego.def);
  if (por_jugador == 0) return;
  if (!vista_lista.preparar_marcas(por_jugador) || !vista_foco.preparar_marcas(por_jugador)) {
    log_warn("marcas", "LISTA o FOCO sin memoria de LVGL para sus imágenes");
  }
}

// El aviso de la batería crítica del centro de la mesa girado a los giros de MESA (paso 57,
// ui/iconos_radial) y los búferes con los que la mesa compone y gira "Tn" (paso 59.7). Como los
// iconos del centro: al arrancar, en la PSRAM, con su línea "RADIAL:" en el Serial (la misma que
// prueba_iconos_radial en el PC, menos el tiempo). El menú radial va siempre derecho (retoque del
// paso 59): sus iconos, de la flash tal cual, y sus textos, etiquetas; no pide nada aquí. Sin
// juego, sin PSRAM o si algo falla, el aviso y "Tn", derechos.
static IconosRadial s_iconos_radial;

static void preparar_iconos_radial() {
  if (s_sin_juegos) return;
  const unsigned long t0 = micros();
  const size_t n_trabajo = iconos_radial_trabajo();
  uint8_t *trabajo = static_cast<uint8_t *>(psram_pedir(n_trabajo));
  const size_t n = trabajo != nullptr ? iconos_radial_bytes(trabajo, n_trabajo) : 0;
  uint8_t *bufer = n > 0 ? static_cast<uint8_t *>(psram_pedir(n)) : nullptr;
  const bool ok = bufer != nullptr &&
                  iconos_radial_generar(trabajo, n_trabajo, bufer, n, s_iconos_radial);
  psram_soltar(trabajo);
  if (ok) {
    vista_mesa.preparar_alerta(&s_iconos_radial);
  } else {
    psram_soltar(bufer);
    log_info("radial", "sin aviso girado (trabajo %u bytes, imágenes %u bytes)",
             (unsigned)n_trabajo, (unsigned)n);
  }
  // "Tn" girado en el centro de la mesa (paso 59.7): su búfer de trabajo y el de su imagen se
  // quedan (la vista los reusa cada vez).
  const size_t n_rotulo = vista_mesa_rotulo_trabajo();
  const size_t n_rotulo_img = vista_mesa_rotulo_imagen();
  uint8_t *rotulo = static_cast<uint8_t *>(psram_pedir(n_rotulo));
  uint8_t *img_rotulo = static_cast<uint8_t *>(psram_pedir(n_rotulo_img));
  if (rotulo != nullptr && img_rotulo != nullptr) {
    vista_mesa.preparar_rotulo(rotulo, n_rotulo, img_rotulo, n_rotulo_img);
  } else {
    psram_soltar(rotulo);
    psram_soltar(img_rotulo);
    log_info("radial", "sin búferes para \"Tn\" girado (derecho)");
  }
  if (!ok) return;
  const unsigned long us = micros() - t0;
  log_info("radial", "%d iconos, %d imágenes, %u bytes, crc %08lx, %lu.%lu ms (\"Tn\" %u + %u bytes)",
           s_iconos_radial.iconos, s_iconos_radial.imagenes,
           (unsigned)s_iconos_radial.bytes, (unsigned long)s_iconos_radial.crc,
           us / 1000, (us / 100) % 10, (unsigned)n_rotulo, (unsigned)n_rotulo_img);
}

// La RAM interna (la que pide NimBLE y los búferes de dibujo) y la PSRAM, para el log (paso 77):
// libre, el bloque mayor (lo que de verdad se puede pedir de una vez) y el mínimo que ha
// llegado a quedar libre desde el arranque. Se escribe al arrancar, al encender y apagar el BLE,
// al enlazar y desenlazar, tras guardar un juego recibido y, con alguien enlazado, cada minuto.
static void log_memoria(const char *donde) {
  const MemoriaLibre m = memoria_leer();
  log_info("memoria", "%s: interna libre %u, bloque mayor %u, minima %u; PSRAM libre %u", donde,
           (unsigned)m.interna, (unsigned)m.bloque_mayor, (unsigned)m.minima, (unsigned)m.psram);
}

// El log de cómo han arrancado la háptica y el táctil (lo de cada chip lo dice su *_describir()).
// Aparte y sin inline: el texto va en su pila, que se libera al volver, y no en la de setup(), que
// ya va justa (catalogo_evaluar() baja muy hondo leyendo el JSON: 160 bytes más la desbordaban).
static void __attribute__((noinline)) log_haptica(bool ok) {
  char descripcion[160];
  haptica_describir(descripcion, sizeof(descripcion));
  if (ok) {
    log_info("haptica", "haptica_iniciar: OK (%s)", descripcion);
  } else {
    log_error("haptica", "haptica_iniciar: fallo (%s; %s); seguimos sin vibración",
              haptica_error(), descripcion);
  }
}

static void __attribute__((noinline)) log_tactil() {
  char descripcion[160];
  tactil_describir(descripcion, sizeof(descripcion));
  log_info("tactil", "tactil_iniciar: OK (%s)", descripcion);
}

static void __attribute__((noinline)) log_bateria() {
  char descripcion[200];
  bateria_describir(descripcion, sizeof(descripcion));
  // El motivo del reinicio del chip (esp_reset_reason: 1 encendido, 3 software, 4 pánico, 5-7 perros, 9 tensión baja…).
  log_info("bateria", "%s; reinicio del chip %d", descripcion, (int)esp_reset_reason());
}

static void __attribute__((noinline)) log_pantalla() {
  char descripcion[160];
  pantalla_describir(descripcion, sizeof(descripcion));
  log_info("pantalla", "pantalla_iniciar: OK (%s)", descripcion);
}

void setup() {
  // Lo primero: el búfer de las líneas de log (app/log.h: 4 KB de la PSRAM, que sobra; sin ella,
  // del montón), antes de que nada escriba una. Sin él no se guarda nada (log.start no manda nada).
  char *bufer_log = static_cast<char *>(psram_pedir(LOG_BUFER_TAM));
  if (bufer_log == nullptr) bufer_log = static_cast<char *>(malloc(LOG_BUFER_TAM));
  log_iniciar(bufer_log, bufer_log != nullptr ? LOG_BUFER_TAM : 0);
  // Búferes: una petición de hasta PROTOCOLO_LINEA_MAX (512) bytes cabe entera aunque loop()
  // tarde en leerla, y la línea más larga que sale (PROTOCOLO_SALIDA_MAX: history.list) cabe de
  // una vez (sacar_salida()). Sin esperas al escribir (hw/usb.h).
  usb_serie_iniciar(1024, PROTOCOLO_SALIDA_MAX + 2048);
  // Igual que en diagnostico: esperamos hasta 5 s a que el PC abra el puerto. Salvo si
  // el reinicio lo ha pedido la propia placa (ESP.restart(): cambiar o borrar el juego
  // activo, recibir el primero): el USB no se vuelve a enumerar, lo escrito se queda en
  // el búfer igual y, sin nadie leyendo, serían 5 s de pantalla negra (paso 53.2).
  unsigned long inicio = millis();
  const bool reinicio_propio = esp_reset_reason() == ESP_RST_SW;
  while (!reinicio_propio && !Serial && millis() - inicio < 5000) {
    delay(10);
  }
  log_info("placa", "Orbe %s", ORBE_VERSION);
  log_info("cpu", "%lu MHz (APB %lu MHz)", (unsigned long)getCpuFrequencyMhz(),
           (unsigned long)(getApbFrequency() / 1000000));
#ifdef PIN_DAC_MUTE
  pinMode(PIN_DAC_MUTE, OUTPUT);
  digitalWrite(PIN_DAC_MUTE, LOW);
#endif

  // Lo primero, antes que la pantalla: la vista que se carga depende del juego (o de que
  // no haya ninguno) y de si había partida, y el brillo con el que se enciende la luz, de
  // los ajustes guardados.
  iniciar_juegos_fs();
  if (!audio_iniciar()) log_warn("audio", "audio_iniciar: fallo");
  sembrar_juego_inicial();
  limpiar_scrolls(construir_catalogo());   // 0.78.0: los de juegos que ya no están, fuera
  cargar_juego_activo();
  iniciar_historial();
  iniciar_protocolo();   // paso 66, también en la PSRAM
  informar_partidas();
  cargar_guardado();
  cargar_sonido();
  cargar_yugioh(millis());
  s_hub.elegir_inicio(cargar_modo_gp());
  s_modo = (reinicio_propio || s_sin_juegos) ? ModoRaiz::Magic : ModoRaiz::Hub;
  // Después de crear el gestor (cargar_guardado() lo crea otra vez: paso 60, el puntero se
  // pierde con él).
  gestor.usar_historial(&s_historial);
  gestor.usar_ble(PLACA_TIENE_BLE);   // también el de SIN JUEGOS (el de arriba, de serie)
  // Paso 62: cómo mide la recreativa (las letras que no caben se saltan).
  gestor.usar_ancho(ancho_radial);
  // Después de crear el gestor (cargar_guardado()): los juegos de FORMATO › JUEGO.
  gestor.cargar_catalogo(s_catalogo);
  // Y lo de los Scrolls (fases 4 y 5): los del juego activo y la impresora recordada.
  recargar_scrolls(false);
  cargar_impresora();
  aplicar_ajustes();   // aún no está listo: solo los tiempos (la luz, más abajo)

  // También antes que la pantalla: la batería se lee en loop() aunque algo falle luego.
  bateria_iniciar();
  log_bateria();
  // Lo que ha quedado libre de la pila de loopTask en lo más hondo hasta aquí (leer el juego activo
  // y el catálogo, recursivo): va justa (plan_placa_p4, P2), así se ve el margen en cada placa.
  log_info("memoria", "pila de loop: minimo libre %u bytes",
           (unsigned)uxTaskGetStackHighWaterMark(nullptr) * (unsigned)sizeof(StackType_t));

  esp_err_t err = pantalla_iniciar();
  if (err == ESP_OK) log_pantalla();
  if (err != ESP_OK) {
    log_error("pantalla", "pantalla_iniciar: %s. No arrancó; no seguimos.", esp_err_to_name(err));
    return;
  }

  if (!lvgl_puerto_iniciar()) {
    log_error("lvgl", "lvgl_puerto_iniciar: fallo (sin memoria o sin pantalla de LVGL)");
    log_error("lvgl", "No arrancó; no seguimos.");
    return;
  }
  log_info("lvgl", "lvgl_puerto_iniciar: OK");
  lvgl_listo = true;

  // Seguimos aunque falle alguna vista: la rueda y el Serial pueden funcionar.
  if (!vista_foco.iniciar()) log_error("vista", "vista_foco.iniciar: fallo (LVGL sin memoria)");
  // Paso 68.a (69.6: en la de FOCO): justo después, encima de todo lo del foco.
  if (!vista_arrastre_foco.iniciar(vista_foco.pantalla())) {
    log_error("vista", "vista_arrastre_foco.iniciar: fallo (LVGL sin memoria)");
  }
  if (!vista_mesa.iniciar()) log_error("vista", "vista_mesa.iniciar: fallo (LVGL sin memoria)");
  // Justo después: así la línea del arrastre va encima de todo lo de la mesa (paso 58).
  if (!vista_arrastre.iniciar(vista_mesa.pantalla())) {
    log_error("vista", "vista_arrastre.iniciar: fallo (LVGL sin memoria)");
  }
  preparar_etiquetas_mesa();
  preparar_nombres_mesa();   // paso 62
  preparar_iconos_centro();
  preparar_iconos_marcas();   // paso 70.7: en el borde, donde no llega la línea del arrastre
  if (!vista_lista.iniciar()) log_error("vista", "vista_lista.iniciar: fallo (LVGL sin memoria)");
  // Paso 68.a: justo después, encima de todo lo de la lista.
  if (!vista_arrastre_lista.iniciar(vista_lista.pantalla())) {
    log_error("vista", "vista_arrastre_lista.iniciar: fallo (LVGL sin memoria)");
  }
  preparar_marcas_vistas();   // paso 70.8: LISTA y FOCO ya existen
  if (!vista_splash.iniciar()) log_error("vista", "vista_splash.iniciar: fallo (LVGL sin memoria)");
  if (!vista_pagina.iniciar()) log_error("vista", "vista_pagina.iniciar: fallo (LVGL sin memoria)");
  if (!vista_tirada.iniciar()) log_error("vista", "vista_tirada.iniciar: fallo (LVGL sin memoria)");
  if (!vista_ruleta.iniciar()) log_error("vista", "vista_ruleta.iniciar: fallo (LVGL sin memoria)");
  if (!vista_historial.iniciar()) {
    log_error("vista", "vista_historial.iniciar: fallo (LVGL sin memoria)");
  }
  if (!vista_yugioh.iniciar()) {
    log_error("vista", "vista_yugioh.iniciar: fallo (LVGL sin memoria)");
  } else {
    uint8_t *ygo_trab = static_cast<uint8_t *>(psram_pedir(6464));
    uint8_t *ygo_orig = static_cast<uint8_t *>(psram_pedir(16320));
    uint8_t *ygo_dest = static_cast<uint8_t *>(psram_pedir(16320));
    if (ygo_trab != nullptr && ygo_orig != nullptr && ygo_dest != nullptr) {
      vista_yugioh.preparar_giro_j2(ygo_trab, 6464, ygo_orig, 16320, ygo_dest, 16320);
    }
  }
  // Antes que la batería y el anillo de mantener (van encima de él en lv_layer_top()).
  if (!vista_radial.iniciar()) log_error("vista", "vista_radial.iniciar: fallo (LVGL sin memoria)");
  // Paso 69.3: tras el radial y, como él, antes de la batería y el anillo de mantener.
  if (!vista_selector.iniciar()) {
    log_error("vista", "vista_selector.iniciar: fallo (LVGL sin memoria)");
  }
  // Paso 70.4: el aviso de un marcador, encima de la partida y bajo la batería y el anillo.
  if (!vista_aviso.iniciar()) log_error("vista", "vista_aviso.iniciar: fallo (LVGL sin memoria)");
  preparar_iconos_radial();
  if (!vista_bateria.iniciar()) log_error("vista", "vista_bateria.iniciar: fallo (LVGL sin memoria)");
  if (!vista_mantener.iniciar()) log_error("vista", "vista_mantener.iniciar: fallo (LVGL sin memoria)");
  // El anillo de mantener se llena hasta la pulsación larga (paso 53.8).
  receptor.fijar_larga_ms(lvgl_puerto_pulsacion_larga_ms());
  // El receptor escucha el táctil en todas las pantallas de las vistas: sea cual sea la que se vea,
  // lo que haga el dedo llega a la misma cola. cargar_vista() hace que se vea la de la
  // pantalla actual (el menú principal), antes del primer fotograma.
  receptor.escuchar(vista_mesa.pantalla());
  receptor.escuchar(vista_lista.pantalla());
  receptor.escuchar(vista_foco.pantalla());
  receptor.escuchar(vista_pagina.pantalla());
  receptor.escuchar(vista_tirada.pantalla());
  receptor.escuchar(vista_ruleta.pantalla());
  receptor.escuchar(vista_historial.pantalla());
  receptor.escuchar(vista_yugioh.pantalla());
  if (!reinicio_propio && vista_splash.pantalla() != nullptr) {
    s_en_splash = true;
    vista_splash.mostrar(tema);
  }
  cargar_vista();
  mostrar_vista();
  mostrar_bateria();   // aún sin lecturas: vacío hasta que el medidor sepa algo

  // Cuánto de la memoria propia de LVGL (LV_MEM_SIZE en lv_conf.h, con el malloc
  // integrado de LVGL) gastan ya las pantallas (la partida, la mesa, la lista, las
  // páginas de los menús y la tirada). Sirve para saber cuánto margen queda antes de
  // añadir más. "Mayor libre" es
  // el trozo más grande que se podría pedir de una vez: si es mucho menor que lo libre,
  // la memoria está fragmentada.
  lv_mem_monitor_t mem;
  lv_mem_monitor(&mem);
  log_info("memoria", "%u de %u bytes usados (%u%%), mayor libre %u, fragmentación %u%%",
           (unsigned)(mem.total_size - mem.free_size), (unsigned)mem.total_size,
           mem.used_pct, (unsigned)mem.free_biggest_size, mem.frag_pct);
  // El glifo más grande que se dibuja (una cifra de la Montserrat 96 del número de arriba de
  // FOCO, 70 px de tinta) necesita un búfer A8 de una vez en esta memoria; si no lo hay, LVGL
  // no la pinta y no avisa (paso 58.1: con la 150 de UNO solo se veía el "1"). Era 12 KB por
  // la de 150 (unos 10 KB por cifra); desde el paso 73 la mayor es la de 96: el "4" de
  // montserrat_foco_96 mide 62 × 68 px, unos 4,2 KB. 8 KB es el doble, con margen.
  constexpr size_t MEMORIA_LVGL_HUECO_MIN = 8 * 1024;
  if (mem.free_biggest_size < MEMORIA_LVGL_HUECO_MIN) {
    log_warn("memoria", "el mayor hueco libre (%u) no llega a %u: los números "
             "grandes pueden no verse. Subir LV_MEM_SIZE en lv_conf.h",
             (unsigned)mem.free_biggest_size, (unsigned)MEMORIA_LVGL_HUECO_MIN);
  }

  // Primero pintamos el primer fotograma entero y luego encendemos la luz,
  // así no se ve la basura que trae la memoria del panel al arrancar.
  lvgl_puerto_refrescar_ya();
  err = lvgl_puerto_tomar_error();
  if (err != ESP_OK) log_info("pantalla", "pantalla_dibujar: %s", esp_err_to_name(err));
  if (!retroiluminacion_iniciar()) {
    log_error("luz", "retroiluminacion_iniciar: fallo");   // seguimos: el resto puede funcionar
  }
  // Directamente al brillo guardado (no a 255 y luego bajarlo: se vería un destello).
  retroiluminacion_brillo(brillo_luz(EstadoLuz::Encendida));
  if (s_en_splash) s_splash_desde = millis();
  log_info("luz", "Retroiluminación encendida (PWM %u)", brillo_luz(EstadoLuz::Encendida));

  // Háptica: si falla, seguimos sin vibración (no es imprescindible).
  // haptica_iniciar() arranca el bus I2C y, si algo falla, dice en qué paso.
  log_haptica(haptica_iniciar());

  // Táctil: se registra como puntero de LVGL, que lo lee solo en lvgl_puerto_atender().
  // Si falla, seguimos sin táctil: la rueda basta para jugar.
  if (tactil_iniciar()) {
    log_tactil();
    if (!lvgl_puerto_registrar_tactil()) {
      log_error("lvgl", "lvgl_puerto_registrar_tactil: fallo; seguimos sin táctil");
    }
  } else {
    log_error("tactil", "tactil_iniciar: fallo (%s); seguimos sin táctil", tactil_error());
  }

  err = rueda_iniciar();
  log_info("rueda", "rueda_iniciar: %s", esp_err_to_name(err));
  if (err != ESP_OK) {
    log_error("rueda", "No arrancó; no seguimos.");
    return;
  }

  if (s_sin_juegos) {
    log_info("pantalla", "SIN JUEGOS");
  } else {
    log_info("pantalla", "%s", pantalla_nombre(gestor.pantalla()));
    // Opción inicial: CONTINUAR si había partida guardada; si no, NUEVA PARTIDA.
    log_info("menu", "%s", gestor.pagina().rotulo);
  }

  // La inactividad empieza a contar ahora, cuando ya se ve el menú: no desde que se
  // enchufó la placa (la espera al Serial puede llevarse 5 s). Los tiempos ya están
  // puestos (aplicar_ajustes(), que también pone los de la prueba rápida).
#if INACTIVIDAD_PRUEBA_RAPIDA
  log_info("inactividad", "PRUEBA RAPIDA (atenua a los 5 s, apaga a los 10 s)");
#endif
  log_memoria("arrancada");
  // El BLE (paso 77), lo último: así se queda con lo que dejan la pantalla y LVGL, y la línea de
  // después dice cuánto ha costado. Solo con el ajuste en SÍ (de serie, NO) y con un juego (en SIN
  // JUEGOS no hay gestor que pregunte). Anunciarse, y todo lo demás, lo hace atender_ble().
  ble_nombre(s_ble_nombre);
  gestor.poner_ble(s_ble_nombre, false);
  const bool con_ble = !s_sin_juegos && ajustes.bluetooth;
  s_ajuste_ble.iniciar(con_ble);
  if (con_ble) {
    const bool ok = ble_encender(s_ble_nombre);
    s_enlace.encendido(ok);
    if (ok) {
      log_info("ble", "%s encendido (MTU pedido 517)", s_ble_nombre);
    } else {
      log_error("ble", "no arranco");
    }
  } else {
    log_info("ble", "apagado (%s)", s_sin_juegos ? "SIN JUEGOS" : "el ajuste esta en NO");
  }
  log_memoria("con BLE");
  inactividad.reiniciar(millis());
  listo = true;
}

// true en las pantallas con un carrusel en el que se elige algo (la rueda lo mueve):
// gestor.pagina().rotulo es su opción elegida. FORMATO, COLORES y DISPOSITIVO también
// son carruseles, pero no menús: la rueda cambia el ajuste (imprimir_ajuste).
static bool es_menu(Pantalla p) {
  return p == Pantalla::MenuPrincipal || p == Pantalla::Pausa ||
         p == Pantalla::Herramientas || p == Pantalla::FinPartida;
}

// Escribe el dado elegido, p. ej. "Dado: D12" o "Dado: 3D6".
static void imprimir_dado() {
  char rotulo[8];
  dado_rotulo_n(gestor.dado(), gestor.dados(), rotulo, sizeof rotulo);
  log_info("dado", "%s", rotulo);
}

// Escribe lo que acaba de salir: "Dado D20: 17" o "Moneda: CARA".
static void imprimir_tirada() {
  if (gestor.pantalla() == Pantalla::Moneda) {
    log_info("moneda", "%s", moneda_rotulo(gestor.moneda(), Idioma::Es));
  } else {
    char rotulo[8];
    dado_rotulo_n(gestor.dado(), gestor.dados(), rotulo, sizeof rotulo);
    log_info("partida", "Dado %s: %d", rotulo, gestor.dado_resultado());   // con varios, el total
  }
}

// Escribe la página elegida en FORMATO, COLORES o DISPOSITIVO, p. ej. "Ajuste: VIDAS:
// 41", "Ajuste: BRILLO: 3", "Ajuste: ATENUAR: 1 MIN" o "Ajuste: COLOR J2: ROSA", con
// sufijo. En la página COLORES de FORMATO, los de todos los que juegan: "Ajuste: COLORES:
// AZUL ROSA TURQUESA" (no caben en MENU_ROTULO_TAM: van en su propio búfer).
// Siempre en español, como todo el Serial, aunque la pantalla vaya en otro idioma.
static void imprimir_ajuste(const char *sufijo = "") {
  const ConfigPartida &edicion = gestor.config_en_edicion();
  if (gestor.pantalla() == Pantalla::Jugadores || gestor.pantalla() == Pantalla::Jugador) {
    // Paso 62: CUÁNTOS ("Ajuste: JUGADORES: 3") o el color de un jugador ("Ajuste: COLOR J2:
    // ROSA", con su nombre detrás si lo tiene): el de su página de JUGADORES o, dentro de él
    // (paso 64), el de COLOR.
    const int j = gestor.pantalla() == Pantalla::Jugador ? gestor.nombre_jugador()
                                                         : gestor.jugador_formato();
    if (j < 0) {
      log_info("ajuste", "JUGADORES: %d%s", edicion.jugadores, sufijo);
      return;
    }
    log_info("ajuste", "COLOR J%d%s%s: %s%s", j + 1, edicion.nombres[j][0] ? " " : "",
             edicion.nombres[j], color_nombre(edicion.colores[j], Idioma::Es), sufijo);
    return;
  }
  if (gestor.pantalla() == Pantalla::Formato &&
      gestor.fila_formato().tipo == TipoFilaFormato::GrupoJugadores) {
    // "TURQUESA " (9) por jugador, como mucho 36 con el '\0': de sobra en 48.
    char colores[48] = "";
    size_t usado = 0;
    for (int j = 0; j < edicion.jugadores && usado < sizeof colores; j++) {
      usado += snprintf(colores + usado, sizeof colores - usado, "%s%s", j > 0 ? " " : "",
                        color_nombre(edicion.colores[j], Idioma::Es));
    }
    log_info("ajuste", "%s: %s%s",
             fila_formato_rotulo(gestor.partida().definicion(), gestor.fila_formato(),
                                 Idioma::Es),
             colores, sufijo);
    return;
  }
  if (gestor.pantalla() == Pantalla::Formato &&
      gestor.fila_formato().tipo == TipoFilaFormato::Juego) {
    // "Ajuste: JUEGO: MAGIC (magic)": el elegido con la rueda (el nombre, en español).
    log_info("ajuste", "JUEGO: %s (%s)%s",
             gestor.juego_nombre(gestor.juego_elegido()),
             gestor.juego_id(gestor.juego_elegido()), sufijo);
    return;
  }
  char linea[MENU_LINEA_TAM];
  if (gestor.pantalla() == Pantalla::NuevaPartida) {
    // Paso 82.2: "Ajuste: MODO: ESTANDAR" o "Ajuste: JUGADORES: 3".
    fila_formato_linea(gestor.partida().definicion(), gestor.config_en_edicion(),
                       gestor.fila_nueva_partida(), linea);
  } else if (gestor.pantalla() == Pantalla::Formato) {
    fila_formato_linea(gestor.partida().definicion(), gestor.config_en_edicion(),
                       gestor.fila_formato(), linea);
  } else if (gestor.pantalla() == Pantalla::Contadores) {
    fila_formato_linea(gestor.partida().definicion(), gestor.config_en_edicion(),
                       gestor.fila_contador(), linea);
  } else {
    fila_ajustes_linea(gestor.ajustes_en_edicion(), gestor.fila_ajustes(), linea);
  }
  log_info("ajuste", "%s%s", linea, sufijo);
}

// NOMBRE (dentro de un jugador, paso 64) y la recreativa (paso 62), para el Serial: "Nombre J2:
// ANA" (o SIN NOMBRE, NUEVO) y "Escribir J2: [ANA    ] casilla 4" (o "en OK"), con sufijo.
static void imprimir_nombre(const char *sufijo = "") {
  const int j = gestor.nombre_jugador() + 1;
  if (gestor.pantalla() == Pantalla::Jugador) {
    const char *o = gestor.nombre_opcion();
    log_info("partida", "Nombre J%d: %s%s", j,
             o == nullptr ? "NUEVO" : o[0] == '\0' ? "SIN NOMBRE" : o, sufijo);
    return;
  }
  const EscribirNombre &w = gestor.escribir();
  if (w.en_ok()) {
    log_info("partida", "Escribir J%d: [%s] en OK%s", j, w.casillas(), sufijo);
  } else {
    log_info("partida", "Escribir J%d: [%s] casilla %d%s", j, w.casillas(), w.activa() + 1, sufijo);
  }
}

// Escribe la pregunta de FORMATO › JUEGO y su respuesta elegida (paso 53.2), p. ej.
// "Pregunta: JUEGO CATAN (catan): VOLVER" o "Pregunta: JUEGO CATAN (catan): CAMBIAR, SE
// PIERDE LA PARTIDA", con sufijo. En español, como todo el Serial.
static void imprimir_pregunta(const char *sufijo = "") {
  const char *respuesta = "VOLVER";
  if (gestor.respuesta() == RespuestaJuego::Cambiar) respuesta = "CAMBIAR";
  if (gestor.respuesta() == RespuestaJuego::Borrar) respuesta = "BORRAR";
  log_info("pregunta", "JUEGO %s (%s): %s%s%s",
           gestor.juego_preguntado_nombre(), gestor.juego_preguntado(),
           respuesta, gestor.pregunta_con_aviso() ? ", SE PIERDE LA PARTIDA" : "",
           sufijo);
}

// Escribe la confirmación del borrado y su respuesta elegida (paso 53.2), p. ej.
// "Confirmar: BORRAR CATAN (catan): NO" o, con el activo y una partida en curso,
// "Confirmar: BORRAR MAGIC (magic): SI, SE PIERDE LA PARTIDA", con sufijo. Sin "¿" ni
// tildes, como el resto del Serial.
static void imprimir_confirmacion(const char *sufijo = "") {
  log_info("confirmar", "BORRAR %s (%s): %s%s%s",
           gestor.juego_preguntado_nombre(), gestor.juego_preguntado(),
           gestor.confirmacion_si() ? "SI" : "NO",
           gestor.confirmacion_con_aviso() ? ", SE PIERDE LA PARTIDA" : "", sufijo);
}

// true en las pantallas en las que la rueda cambia un ajuste (imprimir_ajuste).
static bool es_de_ajustes(Pantalla p) {
  return p == Pantalla::Formato || p == Pantalla::Contadores || p == Pantalla::Jugadores ||
         p == Pantalla::Dispositivo || p == Pantalla::NuevaPartida ||
         (p == Pantalla::Jugador && gestor.jugador_en_color());
}

// Cuenta por el Serial un giro de la rueda en la partida: el valor nuevo de la celda (o
// el tope) y, si es letal o llega a la meta, de quién y por qué. La celda no cambia al
// girar: es la de antes.
static void informar_rueda(const Entrada &e, const Reaccion &r) {
  const int j = gestor.navegacion().jugador();
  const Contador c = gestor.navegacion().contador();
  const int ahora = gestor.partida().valor(j, c);
  if (r.partida_cambiada) {
    // El comandante también resta vidas: las contamos, aunque no se vean.
    char sufijo[40];
    const Partida &p = gestor.partida();
    if (p.definicion().contadores[c.indice].efecto.tipo == TipoEfecto::RestarDe) {
      snprintf(sufijo, sizeof(sufijo), " (%+d), vidas %d", e.pasos, p.valor(j, p.principal()));
    } else {
      snprintf(sufijo, sizeof(sufijo), " (%+d)", e.pasos);
    }
    imprimir_celda("", sufijo);
  } else if (r.suma == ResultadoSuma::Tope) {
    imprimir_celda("Tope: ");
  }

  if (r.suma == ResultadoSuma::Letal) {
    // Con comandante, lo letal puede ser el propio contador o las vidas que resta.
    char jugador[FORMATO_ROTULO_TAM];
    char contador[FORMATO_ROTULO_TAM];
    formato_jugador_rotulo(j, Idioma::Es, jugador);
    const Partida &p = gestor.partida();
    const Contador letal =
        contador_es_letal(p.definicion().contadores[c.indice], ahora) ? c : p.principal();
    formato_contador_rotulo(p.definicion(), letal, Idioma::Es, contador);
    log_info("partida", "¡%s letal (%s)!", jugador, contador);
  }

  // La meta (paso 49). Si es el extremo del rango, llegar a ella da Tope (Tope va antes
  // que Meta): también cuenta si el giro ha cambiado el valor y lo deja en la meta.
  const Partida &p = gestor.partida();
  const bool tope_en_meta = r.suma == ResultadoSuma::Tope && r.partida_cambiada &&
                            contador_en_meta(p.definicion().contadores[c.indice], ahora);
  if (r.suma == ResultadoSuma::Meta || tope_en_meta) {
    // Con un efecto, la meta puede ser la del otro contador (el principal).
    char jugador[FORMATO_ROTULO_TAM];
    char contador[FORMATO_ROTULO_TAM];
    formato_jugador_rotulo(j, Idioma::Es, jugador);
    const Contador meta =
        contador_en_meta(p.definicion().contadores[c.indice], ahora) ? c : p.principal();
    formato_contador_rotulo(p.definicion(), meta, Idioma::Es, contador);
    log_info("partida", "%s en la meta (%s)", jugador, contador);
  }
}

// La marcada del menú radial (paso 57), en español, para el Serial: el nombre del contador o del
// atajo. Se apunta al entrar en aplicar() (s_radial_ejecutado) para decir qué ejecuta el centro.
static char s_radial_ejecutado[PAGINA_RADIAL_NOMBRE_TAM] = "";
static void nombre_radial(char *nombre) {
  const ListaRadial &l = gestor.radial();
  const int k = gestor.radial_marca();
  if (k < 0 || k >= l.n) {
    nombre[0] = '\0';
    return;
  }
  radial_nombre(gestor.partida().definicion(), l.op[k], Idioma::Es, nullptr, nombre);   // Serial
}
static void imprimir_radial(const char *prefijo) {
  char nombre[PAGINA_RADIAL_NOMBRE_TAM];
  nombre_radial(nombre);
  log_info("partida", "%s%s", prefijo, nombre);
}

// Apuntar arrastrando (paso 58): si había un arrastre en marcha antes de la entrada (lo apunta
// aplicar()) y cuándo empezó el último, para contarlo por el Serial con sus muestras y sus ms
// (para medir en la placa). Ninguna línea por cada Mueve: solo al empezar, al engancharse y al
// soltar.
static bool s_arrastre_antes = false;
static uint32_t s_arrastre_desde_ms = 0;

static void informar_arrastre(const Entrada &e, const Reaccion &r) {
  const Arrastre &a = gestor.arrastre();
  switch (e.fase) {
    case FaseArrastre::Empieza:
      s_arrastre_desde_ms = millis();
      if (!a.activo()) {
        log_info("arrastre", "nada (centro, raya o eliminado)");
        return;
      }
      log_info("arrastre", "desde J%d", a.origen() + 1);
      if (a.candidato() >= 0) log_info("arrastre", "hacia J%d", a.candidato() + 1);
      return;
    case FaseArrastre::Mueve:
      if (r.vibracion == Vibracion::Clic) log_info("arrastre", "hacia J%d", a.candidato() + 1);
      return;
    case FaseArrastre::Suelta: {
      if (!s_arrastre_antes) return;   // no había empezado (o lo canceló otra pantalla)
      const int muestras = receptor.arrastre_muestras();
      const unsigned long ms = (unsigned long)(millis() - s_arrastre_desde_ms);
      if (a.candidato() < 0) {
        log_info("arrastre", "cancelado (%d muestras, %lu ms)", muestras, ms);
        return;
      }
      log_info("arrastre", "J%d -> J%d%s (%d muestras, %lu ms)", a.origen() + 1,
               a.candidato() + 1,
               r.vibracion == Vibracion::Ninguna ? ", la misma pareja" : "", muestras, ms);
      imprimir_celda("Arrastre: ");   // "Arrastre: JUGADOR 3 COMANDANTE J2: 0"
      return;
    }
  }
}

// Paso 72.6: CONTADORES de la pausa ha cambiado algo (r.activables_cambiados): el directo tiene que
// recibir el "state" (enabled, markers y marks nuevos) después de los eventos de esa vuelta;
// atender_directo() lo manda y baja la bandera. Va aquí, antes de ejecutar().
static bool s_directo_foto_pendiente = false;

// Cuenta por el Serial cómo han quedado los activables de la partida (paso 72.6): "Contadores en la
// partida: VENENO SI, MONARCA NO".
static void informar_activables() {
  const DefinicionJuego &def = s_juego.def;
  const ConfigPartida &c = gestor.partida().config();
  char t[160] = "";
  size_t n = 0;
  for (int i = 0; i < config_activables(def); i++) {
    const FilaFormato f = config_activable_fila(def, i);
    const bool si = f.tipo == TipoFilaFormato::Marcador ? config_marcador_activo(def, c, f.marcador)
                                                        : config_contador_activo(def, c, f.contador);
    const int k = snprintf(t + n, sizeof t - n, "%s%s %s", n > 0 ? ", " : "",
                           fila_formato_rotulo(def, f, Idioma::Es), si ? "SI" : "NO");
    if (k < 0 || (size_t)k >= sizeof t - n) break;
    n += (size_t)k;
  }
  log_info("partida", "Contadores en la partida: %s", t);
}

// Cuenta por el Serial un marcador que ha cambiado (paso 70, r.marcador): "Marcador: DIA Y
// NOCHE = NOCHE" (un estado, o "= -" sin valor), "Marcador: MONARCA = J2" (una marca, o "= -"
// sin dueño) o "Marcador: BENDICION = J1 J3" (un sí/no, o "= -" sin nadie).
static void informar_marcador(int m) {
  const DefinicionJuego &def = s_juego.def;
  if (m < 0 || m >= def.n_marcadores) return;
  const DefMarcador &dm = def.marcadores[m];
  const EstadoMarcadores &e = gestor.marcadores();
  char t[24] = "-";
  switch (dm.tipo) {
    case TipoMarcador::Estado: {
      const int v = marcadores_valor(def, e, m);
      if (v >= 0) snprintf(t, sizeof t, "%s", juego_texto(dm.valores[v].nombre));
      break;
    }
    case TipoMarcador::Marca: {
      const int j = marcadores_dueno(def, e, m);
      if (j >= 0) snprintf(t, sizeof t, "J%d", j + 1);
      break;
    }
    case TipoMarcador::SiNo: {
      size_t n = 0;
      for (int j = 0; j < JUGADORES_MAX; j++) {
        if (!marcadores_tiene(def, e, m, j)) continue;
        const int k = snprintf(t + n, sizeof t - n, "%sJ%d", n > 0 ? " " : "", j + 1);
        if (k > 0) n += (size_t)k;
      }
      break;
    }
  }
  log_info("marcador", "%s = %s", juego_texto(dm.nombre), t);
}

// Cuenta por el Serial qué ha hecho la entrada e, que ha dado la reacción r, estando
// antes en la pantalla antes.
static void informar(const Entrada &e, const Reaccion &r, Pantalla antes) {
  // Dónde ha sido el toque, respecto al centro (+x a la derecha, +y hacia abajo): para
  // comprobar en la placa los signos y que no hay giro ni desfase.
  if (e.tipo == TipoEntrada::Toque) log_info("partida", "TOQUE x=%d y=%d", e.x, e.y);
  const Pantalla p = gestor.pantalla();
  if (r.pantalla_cambiada) {
    // DESCARTAR (en la pausa) y TERMINAR (en el fin): el borrado lo cuenta
    // borrar_partida(), después.
    if (r.borrar_partida) {
      log_info("partida", "%s", antes == Pantalla::Pausa ? "Partida descartada" : "Fin: partida terminada");
    }
    const PaginaMenu pagina = gestor.pagina();
    log_info("pantalla", "%s", pantalla_nombre(p));
    if (p == Pantalla::Partida) {
      // partida_cambiada al llegar es que se ha empezado de cero: REINICIAR desde la
      // pausa o el fin, o NUEVA PARTIDA. Si no, es SEGUIR, CONTINUAR o CORREGIR.
      // PASAR y TURNO ANTERIOR (paso 59) también la cambian (el turno): esos, no.
      if (r.partida_cambiada && !r.turno) {
        const bool reinicio = antes == Pantalla::Pausa || antes == Pantalla::FinPartida;
        log_info("partida", "%s: %d vidas", reinicio ? "Reinicio" : "Nueva partida",
                 vidas_inicio(gestor.partida().config()));
      } else if (antes == Pantalla::FinPartida) {
        log_info("fin", "corregido, se sigue jugando");
      }
      imprimir_celda("");   // "JUGADOR 1 VIDAS: 40"
    } else if (p == Pantalla::Pregunta) {
      imprimir_pregunta();   // "Pregunta: JUEGO CATAN (catan): CAMBIAR"
    } else if (p == Pantalla::Confirmacion) {
      imprimir_confirmacion();   // "Confirmar: BORRAR CATAN (catan): NO"
    } else if (es_menu(p)) {
      log_info("menu", "%s", pagina.rotulo);
    } else if (es_de_ajustes(p)) {
      imprimir_ajuste();   // "Ajuste: JUGADORES: 4" o "Ajuste: BRILLO: 4"
    } else if (p == Pantalla::Dado) {
      imprimir_dado();     // "Dado: D20"
    } else if (p == Pantalla::Sorteo) {
      // Con TURNOS (paso 59), NUEVA PARTIDA, REINICIAR y CONTINUAR sin turno llegan a la ruleta
      // de quién empieza.
      if (r.partida_cambiada) {
        const bool reinicio = antes == Pantalla::Pausa || antes == Pantalla::FinPartida;
        log_info("partida", "%s: %d vidas", reinicio ? "Reinicio" : "Nueva partida",
                 vidas_inicio(gestor.partida().config()));
      }
      log_info("sorteo", "%d jugadores%s", gestor.sorteo().jugadores(),
               gestor.sorteo_de_turno() ? " (quien empieza la partida)" : "");
    } else if (p == Pantalla::Radial) {
      imprimir_radial("Radial: ");   // "Radial: VIDAS"
    } else if (p == Pantalla::Selector) {
      log_info("selector", "quien ataca a J%d (%d opciones)",
               gestor.navegacion().jugador() + 1, gestor.selector().n);
    } else if (p == Pantalla::Historial) {
      log_info("historial", "%d filas%s", gestor.historial_total(),
               gestor.historial_resumen() ? " (con el resumen)" : "");
    } else if ((p == Pantalla::Jugador && !gestor.jugador_en_color()) || p == Pantalla::Escribir) {
      imprimir_nombre();   // "Nombre J2: ANA" o "Escribir J2: [ANA    ] casilla 4"
    } else if (p == Pantalla::Scrolls || p == Pantalla::Imprimiendo) {
      log_info("scrolls", "%s: %s", pagina.rotulo, pagina.texto);   // "TRES: 25 MM"
    }
    if (antes == Pantalla::Selector && p == Pantalla::Partida) {
      imprimir_atacante(e.tipo == TipoEntrada::Toque ? "Selector: " : "Selector: cerrado, ");
    }
    if (antes == Pantalla::Radial && (p == Pantalla::Partida || p == Pantalla::Dado ||
                                      p == Pantalla::Sorteo || p == Pantalla::Pausa) &&
        e.tipo == TipoEntrada::Toque) {
      // Lo ha ejecutado el centro: "Radial: ejecuta VENENO" (y la celda, si es un contador).
      log_info("radial", "ejecuta %s", s_radial_ejecutado);
    }
    return;
  }
  if (p == Pantalla::Historial) {
    // Paso 60: la rueda y deslizar mueven la fila (Doble en las puntas); tocar, turno o tiempo.
    if (r.historial_modo) {
      log_info("historial", "la izquierda dice el %s",
               gestor.historial_tiempo() ? "tiempo" : "turno");
    } else if (r.vibracion != Vibracion::Ninguna) {
      log_info("historial", "fila %d de %d%s", gestor.historial_seleccion() + 1,
               gestor.historial_total(), r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }
  if ((p == Pantalla::Jugador && !gestor.jugador_en_color()) || p == Pantalla::Escribir) {
    // Paso 62: la opción o la letra (Doble: el tope de NOMBRE, o ninguna otra letra cabe), la
    // casilla al tocar o mantener, y REPETIDO.
    if (gestor.nombre_repetido()) {
      log_info("escribir", "REPETIDO (otro jugador ya se llama asi)");
    } else if (r.vibracion != Vibracion::Ninguna) {
      imprimir_nombre(r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }
  if (p == Pantalla::Radial) {
    // PASAR sin nadie más en pie (paso 59): Doble y se queda.
    if (e.tipo == TipoEntrada::Toque && r.vibracion == Vibracion::Doble) {
      log_info("turno", "nadie a quien pasar");
      return;
    }
    // La rueda o tocar una opción mueven la marca: "Radial: DADO".
    if (r.vibracion != Vibracion::Ninguna) imprimir_radial("Radial: ");
    return;
  }

  // La tirada se cuenta al final de la animación, cuando se ve (atender_animacion()).
  if (r.tirada) return;
  if (p == Pantalla::Dado) {
    // La rueda o deslizar cambian de dado; con tope (paso 53.4): del D20 no se pasa al D4.
    if (r.vibracion != Vibracion::Ninguna) {
      char rotulo[8];
      dado_rotulo_n(gestor.dado(), gestor.dados(), rotulo, sizeof rotulo);
      log_info("dado", "%s%s", rotulo, r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }
  if (p == Pantalla::Moneda) return;   // aquí solo hace algo el toque (la tirada)
  if (p == Pantalla::Scrolls) {
    // Scrolls (fases 4 y 5): el elegido, abrirlo o volver a la lista, y las copias.
    if (r.vibracion != Vibracion::Ninguna) {
      const PaginaMenu pagina = gestor.pagina();
      log_info("scrolls", "%s: %s%s", pagina.rotulo, pagina.texto,
               r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }
  if (p == Pantalla::Sorteo) {
    // El sorteo se cuenta al parar el giro (atender_animacion_ruleta()); aquí, lo elegido a
    // mano (la rueda o tocar a otro) y la confirmación: "Sorteo: J2 a mano", "Sorteo: J2
    // confirmado".
    if (r.sorteo || r.sorteo_cerrado || r.vibracion == Vibracion::Ninguna) return;
    const Sorteo &s = gestor.sorteo();
    if (e.tipo == TipoEntrada::Toque && s.estado() == EstadoSorteo::Confirmado) {
      log_info("sorteo", "J%d confirmado", s.elegido() + 1);
    } else {
      log_info("sorteo", "J%d a mano%s", s.elegido() + 1,
               r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }

  if (es_de_ajustes(p)) {
    // Tocar en FORMATO › JUEGO con un solo juego (paso 53.2): no se puede borrar (el
    // gestor da un tope y se queda donde está, sin abrir la pregunta).
    if (e.tipo == TipoEntrada::Toque && p == Pantalla::Formato &&
        gestor.fila_formato().tipo == TipoFilaFormato::Juego) {
      log_error("juego", "solo hay uno; no se puede borrar desde la placa");
      return;
    }
    // Deslizar cambia de página y la rueda cambia el ajuste (Doble es un tope: de la
    // página o del valor; desde el paso 53.4 las páginas tampoco dan la vuelta).
    if (r.vibracion != Vibracion::Ninguna) {
      imprimir_ajuste(r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }

  if (p == Pantalla::Pregunta || p == Pantalla::Confirmacion) {
    // La rueda o deslizar recorren CAMBIAR, BORRAR y VOLVER, o NO y SÍ (con tope).
    // CAMBIAR y SÍ, al tocar, los cuentan cambiar_de_juego() y borrar_juego_en_placa().
    if (e.tipo == TipoEntrada::Rueda || e.tipo == TipoEntrada::Deslizar) {
      if (r.vibracion != Vibracion::Ninguna) {
        const char *sufijo = r.vibracion == Vibracion::Doble ? " (tope)" : "";
        if (p == Pantalla::Pregunta) {
          imprimir_pregunta(sufijo);
        } else {
          imprimir_confirmacion(sufijo);
        }
      }
    }
    return;
  }

  if (es_menu(p)) {
    // Con Doble se ha llegado a un extremo (puede que tras moverse algo): desde el paso
    // 53.4 ningún menú da la vuelta.
    if (r.vibracion != Vibracion::Ninguna) {
      log_info("menu", "%s%s", gestor.pagina().rotulo,
               r.vibracion == Vibracion::Doble ? " (tope)" : "");
    }
    return;
  }
  if (p != Pantalla::Partida) return;

  if (e.tipo == TipoEntrada::Arrastre) {
    informar_arrastre(e, r);
    return;
  }
  if (e.tipo == TipoEntrada::Toque) {
    // En la mesa, tocar a otro jugador lo elige (con Clic): "Toque: JUGADOR 3 VIDAS: 40".
    // Si no ha elegido a nadie, ya basta con la línea "TOQUE x= y=" de arriba.
    if (r.vibracion != Vibracion::Ninguna) imprimir_celda("Toque: ");
    return;
  }
  if (e.tipo == TipoEntrada::Deslizar) {
    // En la partida, deslizar no hace nada (paso 57.13; desde el 73, en ninguna vista).
    log_info("deslizar", "nada en esta vista");
    return;
  }
  if (e.tipo != TipoEntrada::Rueda) return;
  informar_rueda(e, r);
  // El giro que deja la partida acabada (o la cambia sin que deje de estarlo) empieza la
  // espera del fin; uno que vuelve a dejar dos en pie, la quita.
  if (r.fin_pendiente) log_info("fin", "en espera");
  if (r.fin_cancelado) log_info("fin", "cancelado");
}

// Cuenta por el Serial un cambio de turno (paso 59; r.turno), según de dónde viene: de la
// ruleta, "Turno: empieza J2 (T1)"; de PASAR (el menú radial), "Turno: T7 J3 (turno anterior
// 1:52, partida 12:04)"; de TURNO ANTERIOR (la pausa), "Turno: anterior -> J2 (T6)".
static void informar_turno(Pantalla antes) {
  const Turnos &t = gestor.turnos();
  const uint32_t ahora = gestor.ahora();
  if (antes == Pantalla::Sorteo) {
    log_info("turno", "empieza J%d (T%d)", t.juega() + 1, t.numero());
  } else if (antes == Pantalla::Pausa) {
    log_info("turno", "anterior -> J%d (T%d)", t.juega() + 1, t.numero());
  } else {
    char anterior[FORMATO_DURACION_TAM];
    char partida[FORMATO_DURACION_TAM];
    formato_duracion(t.anterior_ms(), anterior);
    formato_duracion(t.partida_ms(ahora), partida);
    log_info("turno", "T%d J%d (turno anterior %s, partida %s)", t.numero(), t.juega() + 1,
             anterior, partida);
  }
}

// Cuenta por el Serial la llegada al fin de la partida al acabar la espera, que no viene
// de ninguna Entrada (ver atender_fin()): la pantalla y quién gana.
static void informar_fin() {
  log_info("pantalla", "%s", pantalla_nombre(gestor.pantalla()));
  imprimir_resultado("Fin: ", partida_resultado(gestor.partida()));
  // Paso 59.10: los turnos y lo que ha durado ("Fin: 12 turnos, 34:12" o "Fin: 34:12").
  const Turnos &t = gestor.turnos();
  char d[FORMATO_DURACION_TAM];
  formato_duracion(t.partida_ms(gestor.ahora()), d);
  if (gestor.turno_color() >= 0) {
    log_info("fin", "%d turnos, %s", t.numero(), d);
  } else {
    log_info("fin", "%s", d);
  }
}

// La única puerta de la vibración (paso 82.1): todo lo que vibra pasa por aquí, y aquí se mira
// DISPOSITIVO › VIBRACIÓN. Con NO, nada. Se mira el ajuste en edición (no el guardado) para que el
// cambio se note ya en la propia fila: al pasar a SÍ, el gestor pide el clic del giro y aquí ya
// vale SÍ, así que vibra; al pasar a NO, ya vale NO y el clic no suena. La única que no pasa por
// aquí es la alerta de la batería crítica (haptica_alerta(), en leer_bateria()): se da siempre,
// como su aviso en pantalla con BATERÍA: NO. pruebas/ejecutar.sh falla si haptica_clic(),
// haptica_doble() o haptica_larga() se llaman fuera de esta función.
static void vibrar(Vibracion v) {
  if (!gestor.ajustes_en_edicion().vibracion) return;
  switch (v) {
    case Vibracion::Clic: haptica_clic(); break;
    case Vibracion::Doble: haptica_doble(); break;
    case Vibracion::Larga: haptica_larga(); break;
    case Vibracion::Ninguna: break;
  }
}

static void vibrar_ygo(VibracionYgo v) {
  switch (v) {
    case VibracionYgo::Clic: vibrar(Vibracion::Clic); break;
    case VibracionYgo::Doble: vibrar(Vibracion::Doble); break;
    case VibracionYgo::Larga: vibrar(Vibracion::Larga); break;
    case VibracionYgo::Ninguna: break;
  }
}

static void sonar_ygo(SonidoCueYgo s) {
  switch (s) {
    case SonidoCueYgo::ClicDial: audio_reproducir(SonidoId::DialClic); break;
    case SonidoCueYgo::BajadaLp: audio_reproducir(SonidoId::YugiohBajar); break;
    case SonidoCueYgo::CeroLp: audio_reproducir(SonidoId::YugiohCero); break;
    case SonidoCueYgo::CurarLp: audio_reproducir(SonidoId::MagicCura); break;
    case SonidoCueYgo::MonedaDado:
    case SonidoCueYgo::Alerta: audio_reproducir(SonidoId::MonedaDado); break;
    case SonidoCueYgo::Ninguno: break;
  }
}

static void flush_audio_magic() {
  if (!s_audio_magic_pendiente) return;
  audio_reproducir(s_audio_magic_malo ? SonidoId::MagicDano : SonidoId::MagicCura);
  s_audio_magic_pendiente = false;
  espera_audio_magic.cancelar();
}

static void aplicar_hub(const Entrada &e) {
  const ReaccionHub r = s_hub.atender(e, s_sonido);
  if (r.sonido_cambiado) {
    audio_configurar(s_sonido);
    guardar_sonido();
  }
  vibrar_ygo(r.vibracion);
  sonar_ygo(r.sonido);
  if (r.accion == AccionHub::AbrirMagic) {
    guardar_modo_gp(0);
    s_modo = ModoRaiz::Magic;
    cargar_vista();
    mostrar_bateria();
    mostrar_vista();
    return;
  }
  if (r.accion == AccionHub::AbrirYugioh) {
    guardar_modo_gp(1);
    s_modo = ModoRaiz::Yugioh;
    s_yugioh.volver_a_lp();
    cargar_vista();
    mostrar_bateria();
    mostrar_vista();
    return;
  }
  if (r.repintar) mostrar_vista();
}

static void ejecutar_yugioh(const ReaccionYgo &r) {
  if (r.cancelar_animacion) animacion.cancelar();
  if (r.animar_tirada) animacion.empezar(millis(), RitmoTirada::Frenando);
  vibrar_ygo(r.vibracion);
  sonar_ygo(r.sonido);
  if (r.accion == AccionYgo::IrAlHub) {
    animacion.cancelar();
    if (diferido_ygo.pendiente()) {
      diferido_ygo.cancelar();
      guardar_yugioh();
    }
    s_hub.elegir_inicio(1);
    s_modo = ModoRaiz::Hub;
    cargar_vista();
    mostrar_bateria();
    mostrar_vista();
    return;
  }
  if (r.pantalla_cambiada) {
    cargar_vista();
    mostrar_bateria();
  }
  if (r.repintar || r.pantalla_cambiada) mostrar_vista();
  if (r.guardar_ya) {
    diferido_ygo.cancelar();
    guardar_yugioh();
  } else if (r.guardar_diferido) {
    diferido_ygo.marcar(millis());
  }
}

static void ejecutar(const Reaccion &r, Pantalla antes, const Entrada *e);
static void responder_ble(RespuestaBle respuesta);
static void directo_tirada();
static void directo_sorteo(int elegido);

// Lo que hace cualquier entrada, venga de la rueda o del táctil: el gestor decide qué
// pasa y aquí se traduce a vibración, pantalla y Serial. Siempre desde loop(): llama a
// lv_* (a través de las vistas).
static void reiniciar_para_jugar(const char *motivo);
static void cambiar_de_juego();
static void borrar_juego_en_placa();

static void aplicar(const Entrada &e) {
  if (s_modo == ModoRaiz::Hub) {
    aplicar_hub(e);
    return;
  }
  if (s_modo == ModoRaiz::Yugioh) {
    ejecutar_yugioh(s_yugioh.atender(e, millis()));
    return;
  }
  // Ya se va a reiniciar con otro juego (pasos 48.9 y 48.10): lo que llegue en esos
  // REINICIO_ESPERA_MS no cambia nada (la pregunta se queda en CAMBIAR o BORRAR hasta el
  // reinicio).
  if (espera_reinicio.pendiente()) return;
  // Viendo GUARDADO de un juego que sustituye al activo: el toque que lo cierra reinicia
  // ya (volver un instante a la partida de antes no sirve: se descarta al arrancar).
  if (s_reiniciar_tras_recibido && gestor.pantalla() == Pantalla::Recibido &&
      (e.tipo == TipoEntrada::Toque || e.tipo == TipoEntrada::PulsacionLarga)) {
    reiniciar_para_jugar("Juego: se reinicia para jugar con el recibido (toque)");
    return;
  }
  if (!s_sin_juegos && gestor.pantalla() == Pantalla::MenuPrincipal &&
      e.tipo == TipoEntrada::PulsacionLarga) {
    flush_audio_magic();
    s_hub.elegir_inicio(0);
    s_modo = ModoRaiz::Hub;
    vibrar(Vibracion::Doble);
    cargar_vista();
    mostrar_bateria();
    mostrar_vista();
    return;
  }
  if (s_audio_magic_pendiente && e.tipo != TipoEntrada::Rueda) flush_audio_magic();
  gestor.tic(millis());   // paso 59: el "ahora" de lo que haga la entrada
  const Pantalla antes = gestor.pantalla();   // para el Serial: de dónde se viene
  const TipoDado dado_antes = gestor.dado();  // para saber si se ha cambiado de dado
  const int dados_antes = gestor.dados();     // o de cuántos a la vez (paso 74.2)
  if (antes == Pantalla::Radial) nombre_radial(s_radial_ejecutado);   // lo que ejecutaría
  s_arrastre_antes = gestor.arrastre().activo();   // para el Serial (paso 58)
  const Reaccion r = gestor.atender(e);
  if (e.tipo == TipoEntrada::Rueda && r.vibracion == Vibracion::Clic) {
    audio_reproducir(SonidoId::DialClic);
  }

  // Una tirada empieza la animación (o la vuelve a empezar, si se toca a mitad: el
  // resultado nuevo ya está decidido). Salir de la pantalla o cambiar de dado la cancela:
  // si no, loop() seguiría dando clics, y el doble toque y el repintado llegarían tarde,
  // con otra pantalla. Lo demás (p. ej. pasar los seis dados de golpe con la rueda, que
  // deja el mismo) la deja seguir.
  if (r.tirada) {
    // El dado rueda y la moneda gira, y los dos frenan (ver animacion_tirada.h).
    animacion.empezar(millis(), RitmoTirada::Frenando);
    audio_reproducir(SonidoId::MonedaDado);
    directo_tirada();   // el directo lo sabe ya, sin esperar a que caiga
  } else if (r.pantalla_cambiada || gestor.dado() != dado_antes || gestor.dados() != dados_antes) {
    animacion.cancelar();
  }
  // El giro de QUIÉN EMPIEZA (paso 56), igual: lo empieza tocar el centro (el elegido ya
  // está decidido) y lo corta salir de la pantalla (mantener).
  if (r.sorteo) {
    const Sorteo &s = gestor.sorteo();
    animacion_ruleta.empezar(millis(), s.jugadores(), s.desde(), s.elegido(), s.mascara());
    directo_sorteo(s.elegido());
  } else if (r.pantalla_cambiada) {
    animacion_ruleta.cancelar();
  }

  // La espera del fin: la empieza (o la reinicia) el giro que deja la partida acabada y la
  // quita el que vuelve a dejar dos en pie. Si el gestor ya no espera (por lo que sea),
  // tampoco aquí: que no se quede colgada.
  if (r.fin_pendiente) {
    espera_fin.empezar(millis());
  } else if (r.fin_cancelado || !gestor.fin_pendiente()) {
    espera_fin.cancelar();
  }

  // El cambio acumulado: cada giro en la partida (también contra un tope) vuelve a contar
  // CAMBIO_ACUMULADO_MS. Si el gestor ya no tiene cambio (otra entrada lo ha olvidado, o los
  // giros se anulan), no hay nada que olvidar.
  if (r.cambio_acumulado) {
    espera_cambio.empezar(millis());
    if (gestor.cambio() != 0) {
      const int idx = gestor.navegacion().contador().indice;
      const DefinicionJuego &def = gestor.partida().definicion();
      s_audio_magic_malo = (idx >= 0 && idx < def.n_contadores)
                               ? formato_cambio_malo(def.contadores[idx], gestor.cambio())
                               : (gestor.cambio() < 0);
      s_audio_magic_pendiente = true;
      espera_audio_magic.empezar(millis());
    } else {
      s_audio_magic_pendiente = false;
      espera_audio_magic.cancelar();
    }
  }
  // Paso 70.6: las cápsulas de una marca también cuentan CAMBIO_ACUMULADO_MS.
  if (gestor.cambio() == 0 && !gestor.capsulas_marca()) {
    espera_cambio.cancelar();
    s_audio_magic_pendiente = false;
    espera_audio_magic.cancelar();
  }

  ejecutar(r, antes, &e);
}

// Lo que pide una Reaccion, venga de una entrada (e) o de acabar la espera del fin (e es
// nullptr): vibración, pantalla, batería, Serial y guardado. antes es la pantalla de
// antes, para el Serial.
static void ejecutar(const Reaccion &r, Pantalla antes, const Entrada *e) {
  // "Tn" en el botón (paso 59.7): antes de pintar, para que salga ya en este fotograma. Fuera de
  // la partida (y del menú radial, que va encima de ella) no se ve: se quita.
  // El modo del pie de HISTORIAL (paso 60), antes de pintar.
  if (r.historial_modo) {
    espera_historial.empezar(millis());
  } else if (r.pantalla_cambiada) {
    espera_historial.cancelar();
  }
  // El aviso de un marcador (paso 70.4), antes de pintar.
  if (r.aviso_marcador) {
    s_aviso_marcador = r.marcador;
    espera_aviso.empezar(millis());
  } else if (r.pantalla_cambiada && gestor.pantalla() != Pantalla::Partida) {
    espera_aviso.cancelar();
  }
  if (r.activables_cambiados) s_directo_foto_pendiente = true;   // paso 72.6: ver atender_directo()
  if (r.turno) {
    espera_turno.empezar(millis());
  } else if (r.pantalla_cambiada && gestor.pantalla() != Pantalla::Partida &&
             gestor.pantalla() != Pantalla::Radial && gestor.pantalla() != Pantalla::Selector) {
    espera_turno.cancelar();
  }
  // Primero vibramos y luego cambiamos la pantalla: LVGL la repinta después, en
  // lvgl_puerto_atender(), y así el toque coincide con el giro.
  vibrar(r.vibracion);

  // Al llegar al fin de la partida, la rueda podría estar girando aún (cada giro reinicia
  // la espera, pero entre vuelta y vuelta de loop() pueden entrar pasos): esos pasos se
  // tiran, como al despertar la pantalla, para que no muevan el carrusel del fin nada
  // más verlo.
  // Y empieza la cuenta del bloqueo: el gestor no hace nada en el fin hasta que acabe
  // (atender_bloqueo_fin()).
  if (r.pantalla_cambiada && gestor.pantalla() == Pantalla::FinPartida) {
    const int descartados = rueda_tomar_pasos();
    if (descartados != 0) {
      log_info("rueda", "fin de la partida (%+d descartados)", descartados);
    }
    bloqueo_fin.empezar(millis());
  }

  // Vista previa del brillo: se adelanta a ajustes solo el brillo de la copia del gestor
  // y, si la luz está encendida, se pone ya. Se copia a ajustes (y no solo al PWM) porque
  // brillo_luz() lee de ahí: si luego la luz se atenúa y se vuelve a encender, sale con el
  // brillo que se está viendo y no con el de antes. Con la pantalla apagada no llega aquí
  // ningún giro (solo la despierta), y uno con la luz atenuada ya cuenta como encendida
  // (inactividad.actividad()). Al salir, ajustes queda bien sin hacer nada más: o el
  // gestor pide guardar_ajustes (y se copian enteros) o la copia es igual a lo guardado,
  // también en el brillo.
  if (r.luz_cambiada) {
    ajustes.brillo = gestor.ajustes_en_edicion().brillo;
    // Con el panel aún saliendo de SLPIN, no: la luz la pone aplicar_luz() al acabar.
    if (inactividad.estado() == EstadoLuz::Encendida &&
        s_estado_panel == EstadoPanel::Encendido) {
      retroiluminacion_brillo(brillo_luz(EstadoLuz::Encendida));
    }
  }

  // Los nombres de MESA y DOS Y DOS de la partida que empieza (paso 62), antes de pintarla.
  if (r.guardar_nombres) regenerar_nombres_mesa();
  // En cada entrada, no solo al cambiar de pantalla (ver cargar_vista()). Si no cambia,
  // no hace nada.
  cargar_vista();
  // En cada entrada: al entrar o salir de la partida, o al girar BATERÍA. La vista no
  // toca la etiqueta si no cambia nada de lo que se ve.
  mostrar_bateria();
  // La vista solo repinta lo que haya cambiado (en un tope puede no cambiar nada).
  mostrar_vista();
  if (e != nullptr) {
    informar(*e, r, antes);
    if (r.turno) informar_turno(antes);
    if (r.marcador >= 0) informar_marcador(r.marcador);   // paso 70
    if (r.activables_cambiados) informar_activables();   // paso 72.6
  } else if (gestor.pantalla() == Pantalla::FinPartida) {
    informar_fin();
  } else if (r.pantalla_cambiada) {
    // Sin entrada y no es el fin: GUARDADO, al llegar o al cerrarse por tiempo.
    log_info("pantalla", "%s", pantalla_nombre(gestor.pantalla()));
  }

  // Después de pintar y contarlo: escribir en la flash tarda unos milisegundos y así no
  // retrasa lo que se ve. Si toca guardar ya, lo pendiente de la rueda va incluido.
  if (r.guardar_partida_ya) {
    guardar_partida();
    diferido.cancelar();
  } else if (r.partida_cambiada) {
    diferido.marcar(millis());   // se guarda 5 s después del último cambio
  }
  // Descartada o terminada: ya no hay partida en curso (guardar_partida() no haría nada),
  // y lo que la rueda tuviera pendiente tampoco se guarda.
  if (r.borrar_partida) {
    diferido.cancelar();
    borrar_partida();
  }
  // La config se cambia poco y solo se pide guardarla al salir de FORMATO: ya.
  if (r.guardar_config) guardar_config(gestor.config());
  // Los nombres (paso 62), en su clave: al salir de FORMATO si han cambiado y al empezar una
  // partida (los suyos y los de siempre).
  if (r.guardar_nombres) guardar_nombres();
  // Igual con los ajustes de la pantalla, en su clave: se guardan y se ponen en marcha
  // (los tiempos de la inactividad y la luz del estado actual).
  if (r.guardar_ajustes) {
    ajustes = gestor.ajustes();
    guardar_ajustes(ajustes);
    aplicar_ajustes();
  }
  // La respuesta a «¿CONECTAR?» (paso 77): acepta o corta el enlace, con la pantalla ya vuelta.
  if (r.ble_respuesta != RespuestaBle::Ninguna) responder_ble(r.ble_respuesta);
  // Scrolls (fases 4 y 5): imprimir, parar o buscar la impresora (atender_impresora() lo lleva).
  if (r.parar_impresion) parar_impresion();
  if (r.imprimir >= 0) empezar_impresion(r.imprimir, r.copias, r.valores);
  if (r.buscar_impresora) buscar_impresora();
  // CAMBIAR o BORRAR en la pregunta de FORMATO › JUEGO (pasos 48.9, 48.10 y 53.2): lo
  // último, con la pantalla ya pintada y contada.
  if (r.cambiar_juego) cambiar_de_juego();
  if (r.borrar_juego) borrar_juego_en_placa();
}

// Al acabar la espera del fin (1,2 s sin giros que cambien nada desde el que acabó la
// partida), pide al gestor que lo enseñe y hace lo que diga: vibración larga, la página
// del fin, el Serial y guardar la partida. No espera nunca: compara con millis().
// La espera no se cancela al atenuar o apagar la luz: empieza con un giro, que cuenta
// como actividad, y lo menos que tarda en atenuarse (ATENUAR: 15 S) es mucho más que la
// espera. Si aun así se apagase antes, se enseña igual: LVGL pinta el fin aunque no se
// vea y al despertar ya está ahí.
static void atender_fin() {
  if (!espera_fin.toca(millis())) return;
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.confirmar_fin();
  // Sin cambio de pantalla, el gestor ya no esperaba (no debería pasar): nada que hacer.
  if (!r.pantalla_cambiada) return;
  ejecutar(r, antes, nullptr);
}

// Olvida el cambio acumulado CAMBIO_ACUMULADO_MS después del último giro y repinta la
// partida sin él. No espera nunca: compara con millis().
// Quita el modo del pie de HISTORIAL (paso 60) HISTORIAL_MODO_MS después de tocar.
static void atender_historial_modo() {
  if (!espera_historial.toca(millis())) return;
  if (s_modo == ModoRaiz::Magic && gestor.pantalla() == Pantalla::Historial) mostrar_vista();
}

static void atender_cambio() {
  if (!espera_cambio.toca(millis())) return;
  gestor.olvidar_cambio();
  if (s_modo == ModoRaiz::Magic &&
      (gestor.pantalla() == Pantalla::Partida || gestor.pantalla() == Pantalla::Radial ||
       gestor.pantalla() == Pantalla::Selector)) {
    mostrar_vista();
  }
}

static void atender_audio_magic() {
  if (!espera_audio_magic.toca(millis())) return;
  flush_audio_magic();
}

static void atender_yugioh_tic() {
  const uint32_t ahora = millis();
  if (s_modo != ModoRaiz::Yugioh) {
    if (s_yugioh.duelo().reloj_corriendo()) {
      const EventoRelojYgo ev = s_yugioh.duelo().reloj_tic(ahora);
      if (ev.aviso_cero) {
        vibrar_ygo(VibracionYgo::Larga);
        sonar_ygo(SonidoCueYgo::Alerta);
        diferido_ygo.cancelar();
        guardar_yugioh();
      } else if (ev.aviso_5min) {
        vibrar_ygo(VibracionYgo::Larga);
        sonar_ygo(SonidoCueYgo::Alerta);
      }
    }
    return;
  }
  const ReaccionYgo r = s_yugioh.tic(ahora);
  if (r.sonido != SonidoCueYgo::Ninguno || r.vibracion != VibracionYgo::Ninguna || r.repintar ||
      r.guardar_ya || r.guardar_diferido) {
    ejecutar_yugioh(r);
  }
}

// Desbloquea el fin de la partida FIN_BLOQUEO_MS después de llegar a él: hasta entonces
// el gestor no hace nada con ninguna entrada (fin_bloqueado()), para que un toque o una
// pulsación larga que ya estaban en marcha no terminen la partida en RESULTADO. No espera
// nunca: compara con millis(). Nada que pintar: la página es la misma.
static void atender_bloqueo_fin() {
  if (!bloqueo_fin.toca(millis())) return;
  gestor.desbloquear_fin();
  log_info("fin", "listo");
}

// Cierra GUARDADO RECIBIDO_MS después de enseñarlo (paso 48.7) y vuelve a la pantalla de
// antes, o reinicia si el juego recibido sustituye al activo. La espera del fin que se
// hubiera aplazado (fin_pendiente) vuelve a empezar, como en aplicar(). No espera nunca:
// compara con millis().
static void atender_recibido() {
  if (!espera_recibido.toca(millis())) return;
  if (s_modo != ModoRaiz::Magic) return;
  if (s_reiniciar_tras_recibido) {
    reiniciar_para_jugar("Juego: se reinicia para jugar con el recibido");
    return;
  }
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.cerrar_recibido();
  if (!r.pantalla_cambiada) return;
  if (r.fin_pendiente) espera_fin.empezar(millis());
  ejecutar(r, antes, nullptr);
}

// Repinta el menú radial cuando cambia el segundo del turno (paso 59.8: "T7 · 2:14" avanza). Solo
// con el radial abierto y la luz encendida (apagada, no se ve, y así no la despierta).
static uint32_t s_turno_segundo = 0xFFFFFFFFu;
static void atender_reloj_radial() {
  if (s_modo != ModoRaiz::Magic || s_sin_juegos || gestor.pantalla() != Pantalla::Radial ||
      !gestor.turnos().empezado() || inactividad.estado() == EstadoLuz::Apagada) {
    return;
  }
  const uint32_t s = gestor.turnos().turno_ms(gestor.ahora()) / 1000u;
  if (s == s_turno_segundo) return;
  s_turno_segundo = s;
  mostrar_vista();
}

// Paso 70.4: quita el aviso de un marcador AVISO_MARCADOR_MS después de enseñarlo, y repinta el
// botón cuando le toca enseñar otro estado (con dos con valor, cada CENTRO_ESTADO_MS).
static void atender_estado() {
  if (s_modo != ModoRaiz::Magic || s_sin_juegos || gestor.pantalla() != Pantalla::Partida ||
      inactividad.estado() == EstadoLuz::Apagada) {
    espera_aviso.toca(millis());
    return;
  }
  const bool fin_aviso = espera_aviso.toca(millis());
  const bool otro = centro_estado(s_juego.def, gestor.marcadores(), millis()) != s_estado_centro;
  if (fin_aviso || otro) mostrar_vista();
}

// Quita "Tn" del botón TURNO_ROTULO_MS después de enseñarlo (paso 59.7) y vuelve a pintar el icono
// (o la alternancia de la batería crítica). No espera nunca: compara con millis().
static void atender_turno() {
  if (!espera_turno.toca(millis())) return;
  if (s_modo == ModoRaiz::Magic && !s_sin_juegos &&
      (gestor.pantalla() == Pantalla::Partida || gestor.pantalla() == Pantalla::Radial ||
       gestor.pantalla() == Pantalla::Selector)) {
    mostrar_vista();
  }
}

// El aviso de la batería crítica en el botón de la partida (paso 57): el icono del botón (el
// centro de la mesa o el de abajo) alterna cada CENTRO_ALERTA_MS con la batería vacía mientras
// dure la crítica sin USB (centro_alerta(), con millis(), como el tramo de CAMBIANDO). Solo
// repinta al cambiar de fase, y solo la partida (el icono: una caja de 26 px). Con la pantalla
// apagada, nada (no se ve, y así no la despierta ni impide dormir). La vibración no es de aquí:
// la da leer_bateria() una vez al cruzar el umbral (haptica_alerta(), paso 36).
static void atender_alerta() {
  const bool alerta = inactividad.estado() != EstadoLuz::Apagada &&
                      centro_alerta(medidor_bateria.estado(), millis());
  if (alerta == s_alerta) return;
  s_alerta = alerta;
  if (s_modo == ModoRaiz::Magic && !s_sin_juegos && gestor.pantalla() == Pantalla::Partida) {
    mostrar_vista();
  }
}

// Lleva la animación del dado o la moneda: en cada fotograma nuevo pinta el valor falso
// y da un clic (el "traqueteo"); al acabar, pinta el resultado, da el doble toque y lo
// cuenta por el Serial. No espera nunca: si no toca nada, vuelve enseguida, y loop()
// sigue atendiendo la rueda y el táctil mientras tanto.
static void atender_animacion() {
  const uint32_t ahora = millis();
  if (s_modo == ModoRaiz::Yugioh) {
    if (s_yugioh.pantalla() != PantallaYgo::Moneda &&
        s_yugioh.pantalla() != PantallaYgo::DadoD6) {
      return;
    }
    if (animacion.termina(ahora)) {
      mostrar_vista();
      vibrar_ygo(VibracionYgo::Doble);
    } else if (animacion.fotograma_nuevo(ahora)) {
      mostrar_vista();
      vibrar_ygo(VibracionYgo::Clic);
    } else if (animacion.termina_remate(ahora)) {
      mostrar_vista();
    } else if (animacion.activa() || animacion.rematando()) {
      mostrar_vista();
    }
    return;
  }
  if (s_modo != ModoRaiz::Magic) return;
  if (animacion.termina(ahora)) {
    // Desde ahora se ve: entra en el pie (las últimas) y, si se vuelve a tocar, queda ahí. Si
    // se vuelve a tocar antes de llegar aquí, la nueva la sustituye (el gestor lo explica).
    gestor.tirada_vista();
    mostrar_vista();    // ya no está activa: pinta los textos finales
    vibrar(Vibracion::Doble);
    imprimir_tirada();  // "Dado D20: 17" o "Moneda: CARA"
  } else if (animacion.fotograma_nuevo(ahora)) {
    mostrar_vista();    // el fotograma que toca
    vibrar(Vibracion::Clic);
  } else if (animacion.termina_remate(ahora)) {
    mostrar_vista();    // se acaba el remate: todo en reposo
  } else if ((gestor.pantalla() == Pantalla::Dado || gestor.pantalla() == Pantalla::Moneda) &&
             (animacion.activa() || animacion.rematando())) {
    // Entre clic y clic el dado sigue rodando y la moneda girando: su pose cambia en cada
    // vuelta. La vista solo toca lo que cambie, y LVGL lo repinta a su ritmo (cada 33 ms).
    mostrar_vista();
  }
}

// Lleva el giro de QUIÉN EMPIEZA (paso 56), como atender_animacion() el dado: en cada paso
// nuevo pinta al indicado y da un clic; al parar en el elegido avisa al gestor
// (sorteo_visto(): Girando -> Propuesto), lo pinta con el destello (el disco del elegido, con las
// rayas solo durante el remate: lo decide pose_ruleta()), da el doble toque y lo cuenta
// ("Sorteo: J3 (de 4)"); al acabar el remate, lo pinta en reposo (sin rayas, con el anillo entero).
static void atender_animacion_ruleta() {
  if (s_modo != ModoRaiz::Magic) return;
  const uint32_t ahora = millis();
  if (animacion_ruleta.termina(ahora)) {
    gestor.sorteo_visto();
    mostrar_vista();
    vibrar(Vibracion::Doble);
    const Sorteo &s = gestor.sorteo();
    log_info("sorteo", "J%d (de %d)", s.elegido() + 1, s.jugadores());
  } else if (animacion_ruleta.fotograma_nuevo(ahora)) {
    mostrar_vista();
    vibrar(Vibracion::Clic);
  } else if (animacion_ruleta.termina_remate(ahora)) {
    mostrar_vista();
  }
}

// Recoge los pasos de la rueda y los aplica como una Entrada.
static void atender_rueda() {
  // El esp_timer cuenta los pasos en segundo plano; aquí solo los recogemos.
  int pasos = rueda_tomar_pasos();
  if (pasos == 0) return;
  // Con la pantalla apagada, girar solo la despierta: esos pasos se tiran, porque no se
  // ve qué contador se estaba cambiando. Atenuada, el giro cuenta normal.
  if (!inactividad.actividad(millis())) {
    log_info("rueda", "despierta la pantalla (%+d descartados)", pasos);
    return;
  }
  if (s_en_splash) {
    cerrar_splash();
    return;
  }
  // En SIN JUEGOS no hay nada que mover: el giro solo cuenta como actividad (la luz).
  if (s_modo == ModoRaiz::Magic && s_sin_juegos) return;
  Entrada e{TipoEntrada::Rueda};
  e.pasos = pasos;
  aplicar(e);
}

// Recoge lo que el receptor ha apuntado del táctil y lo aplica.
static void atender_tactil() {
  Entrada e;
  // Un dedo apoyado (aunque LVGL no lo haya visto) es actividad: mantenerlo también
  // cuenta, así que la pantalla no se apaga mientras se está tocando.
  const bool toque = lvgl_puerto_tomar_toque();
  if (toque && !inactividad.actividad(millis())) {
    // Estaba apagada: este toque solo la despierta. lvgl_puerto ya se lo ha ocultado a
    // LVGL (táctil dormido), así que el receptor no debería tener nada; por si acaso,
    // se vacía sin atenderlo.
    log_info("toque", "despierta la pantalla");
    while (receptor.tomar(e)) {}
    return;
  }
  if (s_en_splash) {
    if (toque) cerrar_splash();
    while (receptor.tomar(e)) {}
    return;
  }
  // LVGL detecta los gestos y las pulsaciones en lvgl_puerto_atender() y el receptor
  // las encola; aquí solo las recogemos, de la más antigua a la más nueva. En SIN JUEGOS
  // se tiran: el toque ya ha contado como actividad, y no hay nada que tocar.
  while (receptor.tomar(e)) {
    if (s_modo != ModoRaiz::Magic || !s_sin_juegos) aplicar(e);
  }
  // Lo que el receptor ha tirado (paso 53.8): para ajustar el umbral con toques de verdad.
  Descarte d;
  uint32_t ms = 0;
  if (receptor.tomar_descarte(d, ms)) {
    if (d == Descarte::ToqueLento) {
      log_info("toque", "%lu ms, no cuenta (umbral %lu ms)", (unsigned long)ms,
               (unsigned long)PULSACION_UMBRAL_MS);
    } else {
      log_info("pulsacion", "dedo arrastrado, no cuenta");
    }
  }
}

// Pone la retroiluminación como diga la inactividad y, con la pantalla apagada, apaga
// también la imagen del panel (DISPOFF) y lo duerme (SLPIN, paso 43.3b: gasta aún
// menos), duerme el táctil para que el toque que la despierte no llegue a LVGL y pide el
// reposo de la háptica (STANDBY del DRV2605L, paso 43.3a: entra en atender_haptica(),
// cuando el motor ya no suena). Mientras el panel duerme, LVGL sigue pintando pero no le
// manda nada (lvgl_puerto_panel_dormido()); al despertar se repinta todo.
// Despertar va en dos vueltas, sin delay(): esta manda SLPOUT y empieza espera_panel
// (el panel pide PANTALLA_SLPOUT_MS); cuando acaba, atender_luz() la vuelve a llamar y
// entonces se repinta todo, DISPON y luz.
// El orden evita destellos: al apagar, primero la luz y luego el panel; al encender,
// primero el panel (con la imagen ya entera) y luego la luz. ATENUADA no toca el panel.
// Solo se llama cuando cambia el estado de la luz (o con los ajustes nuevos, o al acabar
// la espera), y cada rama mira cómo está el panel: nunca recibe dos veces el mismo
// comando seguido.
static void aplicar_luz() {
  const EstadoLuz estado = inactividad.estado();
  const bool apagada = estado == EstadoLuz::Apagada;
  const uint32_t ahora = millis();
  esp_err_t err = ESP_OK;
  const char *panel = "";   // lo que se ha hecho con el panel, para el Serial
  bool poner_luz = true;
  if (apagada) {
    retroiluminacion_brillo(0);
    if (s_estado_panel != EstadoPanel::Dormido) {
      s_apagada_desde = ahora;   // para atender_sueno()
      // Saliendo: se ha vuelto a apagar antes de acabar la espera. En la práctica no
      // pasa (apagar va muchos segundos después de la última actividad, que es la que
      // la ha despertado); si pasara, el SLPIN iría antes de los 120 ms tras SLPOUT.
      espera_panel.cancelar();
      err = pantalla_encender(false);   // DISPOFF
      const esp_err_t err_sueno = pantalla_dormir(true);   // SLPIN
      if (err == ESP_OK) err = err_sueno;
      // Aunque falle: al despertar se reintenta SLPOUT y DISPON.
      s_estado_panel = EstadoPanel::Dormido;
      lvgl_puerto_panel_dormido(true);
      haptica_reposo(true);
      panel = " (panel dormido, haptica reposo pedido)";
    }
    // Sin nada que ver, la CPU baja a PLACA_CPU_MHZ_APAGADA (gasta menos). Al final, cuando
    // ya no queda nada que mandar al panel.
    setCpuFrequencyMhz(PLACA_CPU_MHZ_APAGADA);
  } else if (s_estado_panel == EstadoPanel::Dormido) {
    // Antes que el panel y la luz: el repintado de después ya va a toda velocidad.
    setCpuFrequencyMhz(PLACA_CPU_MHZ_NORMAL);
    // Paso 59.11 (decisión 9c): de lo que ha estado apagada, más de 10 min seguidos no cuenta en
    // el reloj de la partida ni en el del turno.
    const uint32_t apagada_ms = ahora - s_apagada_desde;
    gestor.tic(ahora);
    gestor.pantalla_apagada(apagada_ms);
    if (apagada_ms > TURNOS_APAGADA_MAX_MS && gestor.turnos().corriendo()) {
      log_info("turno", "%lu s apagada; no cuentan %lu", (unsigned long)(apagada_ms / 1000),
               (unsigned long)((apagada_ms - TURNOS_APAGADA_MAX_MS) / 1000));
    }
    // Despierta ya el DRV2605L: el clic del giro que viene suena como siempre.
    haptica_reposo(false);
    err = pantalla_dormir(false);   // SLPOUT
    s_slpout_ms = ahora;
    espera_panel.empezar(ahora);
    s_estado_panel = EstadoPanel::Saliendo;
    poner_luz = false;   // aún no: el panel no está listo
    panel = " (panel saliendo)";
  } else if (s_estado_panel == EstadoPanel::Saliendo) {
    if (espera_panel.pendiente()) {
      // Otra llamada antes de acabar la espera (p. ej. ajustes nuevos): la luz sigue a 0.
      poner_luz = false;
      panel = " (panel saliendo)";
    } else {
      // Ya han pasado los PANTALLA_SLPOUT_MS: se repinta todo (lo pintado mientras
      // dormía no se le mandó), DISPON y luego la luz, para que no se vea nada a medias.
      lvgl_puerto_panel_dormido(false);
      lvgl_puerto_invalidar_todo();
      lvgl_puerto_refrescar_ya();
      err = pantalla_encender(true);   // DISPON
      s_estado_panel = EstadoPanel::Encendido;
      panel = " (panel on)";
    }
  }
  if (poner_luz) retroiluminacion_brillo(brillo_luz(estado));
  lvgl_puerto_tactil_dormido(apagada);
  char tras[32] = "";
  if (s_estado_panel == EstadoPanel::Encendido && panel[0] != '\0') {
    snprintf(tras, sizeof(tras), ", luz %lu ms tras SLPOUT",
             (unsigned long)(millis() - s_slpout_ms));
  }
  log_info("luz", "%s (t=%lu ms, CPU %lu MHz%s)%s%s%s", estado_luz_nombre(estado),
           (unsigned long)millis(), (unsigned long)getCpuFrequencyMhz(), tras, panel,
           err != ESP_OK ? " error " : "", err != ESP_OK ? esp_err_to_name(err) : "");
}

// Mira si ha cambiado el estado de la luz (por tiempo o porque una entrada la ha
// despertado) y, si es así, lo aplica. Una vez por vuelta, después de la rueda y el
// táctil: si acaban de despertarla, se manda ya el SLPOUT. Y, si el panel está saliendo
// de SLPIN y ya ha pasado su espera, vuelve a llamar a aplicar_luz() para acabar de
// encenderlo (repintar, DISPON y luz).
static void atender_luz() {
  const uint32_t ahora = millis();
  if (s_trabajo.mantiene_luz()) inactividad.actividad(ahora);   // Scrolls: IMPRIMIENDO se ve entero
  if (inactividad.actualizar(ahora)) aplicar_luz();
  if (s_estado_panel == EstadoPanel::Saliendo && espera_panel.toca(ahora)) aplicar_luz();
}

// La última lectura de la batería (leer_bateria()), para imprimir_bateria().
static uint32_t s_bateria_mv = 0;
static bool s_bateria_datos = false;
static uint32_t s_bateria_veces = 0;   // 0 hasta la primera; 1, o BATERIA_VENTANA tras una ráfaga

// Escribe por el Serial una línea con la última lectura y lo que ha decidido
// medidor_bateria. La llaman leer_bateria(), cuando cambia algo, y la orden "BATERIA?".
static void imprimir_bateria() {
  const EstadoBateria &e = medidor_bateria.estado();
  // Lo que sale después de la fuente: "93% N4" con %, nada con USB y "---" sin decidir.
  char detalle[24];
  if (e.usb) {
    detalle[0] = '\0';
  } else if (e.conocido) {
    snprintf(detalle, sizeof(detalle), "%u%% N%u%s", (unsigned)e.porcentaje,
             (unsigned)e.nivel, e.critica ? " CRITICA" : (e.baja ? " BAJA" : ""));
  } else {
    snprintf(detalle, sizeof(detalle), "---");
  }
  // Y, si ya ha dormido alguna vez, cuánto: veces, segundos dormida en total, cuántas
  // despertó la rueda y rechazos ("sueno 12x 734s r3 rech0"). Mientras duerme el bus USB está
  // suelto y no se ve; es lo primero que se lee al volver a enchufar.
  char cuentas[48] = "";
  if (sueno.veces() > 0 || sueno.rechazos() > 0) {
    snprintf(cuentas, sizeof(cuentas), " sueno %lux %lus r%lu rech%lu",
             (unsigned long)sueno.veces(), (unsigned long)(sueno.ms_dormida() / 1000),
             (unsigned long)sueno.por_rueda(), (unsigned long)sueno.rechazos());
  }
  // Una sola línea también tras la ráfaga: el mV es el de la última y "x8" dice que es una ráfaga
  // (de cuántas lecturas).
  char marca[16] = "";
  if (s_bateria_veces > 1) {
    snprintf(marca, sizeof(marca), " x%lu", (unsigned long)s_bateria_veces);
  }
  log_info("bateria", "%lu mV (media %lu%s) %s%s%s datos %s%s",
           (unsigned long)s_bateria_mv, (unsigned long)e.media_mv, marca,
           fuente_bateria_nombre(medidor_bateria.fuente()), detalle[0] != '\0' ? " " : "",
           detalle, s_bateria_datos ? "SI" : "NO", cuentas);
}

// Lee la batería y, si cambia algo, escribe por el Serial lo que ha decidido
// medidor_bateria (imprimir_bateria()). Sin delay():
// compara con millis(), así que vale igual con la pantalla apagada y la CPU a 80 MHz (el
// ADC, los SOF y millis() no dependen de la frecuencia de la CPU). Cada cuánto, lo dice
// sueno_intervalo_bateria() (paso 43.5):
// - encendida, atenuada o sin batería (USB o sin decidir): una lectura cada 2 s;
// - apagada y en batería, cada 60 s, y además al despertar por tiempo (atender_sueno()
//   pide la lectura; así va con el temporizador del sueño, que despierta cada
//   SUENO_DESPERTAR_MS). Primero BATERIA_ASIENTO_MS de asiento (espera_adc), luego la media
//   se vacía (la de hace un minuto ya no vale: la batería ha seguido bajando) y se llena
//   con una ráfaga de BATERIA_VENTANA lecturas seguidas, en esta misma vuelta: así la
//   placa está despierta lo menos posible (repartirlas en vueltas la tendría ~40 ms más
//   sin hacer nada) y la ventana es de ahora. Juntas promedian el ruido igual; lo que no
//   se ve es la tendencia, que entre lectura y lectura (60 s) ya da el medidor.
// Si cambia algo de lo que se ve (USB, el % o el nivel), repinta el indicador (también
// con la pantalla apagada: LVGL lo repinta igual, solo que no se ve).
static void leer_bateria(uint32_t ahora, bool rafaga) {
  s_bateria_ultima = ahora;
  if (rafaga) medidor_bateria.vaciar_media();
  const uint32_t veces = rafaga ? BATERIA_VENTANA : 1;
  uint32_t mv = 0;
  bool datos = false;
  bool repintar = false;
  for (uint32_t k = 0; k < veces; k++) {
    mv = bateria_leer_mv();
    datos = usb_hay_ordenador();
    if (medidor_bateria.nueva_lectura(mv, datos)) repintar = true;
    // El sueño apunta si algo apunta a USB (la tensión, los SOF o el medidor), con la
    // fuente ya decidida con esta misma lectura. Con el bus suelto no hay SOF: manda la
    // tensión (un cargador, o un puerto que dé más de BATERIA_USB_MV).
    sueno.lectura(ahora, mv, datos, medidor_bateria.fuente());
  }
  if (repintar) mostrar_bateria();
  s_bateria_mv = mv;
  s_bateria_datos = datos;
  s_bateria_veces = veces;
  const EstadoBateria &e = medidor_bateria.estado();
  const AvisoBateria aviso = medidor_bateria.tomar_aviso();
  // La línea del Serial, solo si cambia algo de lo que se ve, tras la ráfaga del sueño o
  // con un aviso (paso 48.1): cada 2 s tapaba lo que se escribe en el monitor. Para verla
  // cuando se quiera, battery.get (app/protocolo).
  if (repintar || rafaga || aviso != AvisoBateria::Ninguno) imprimir_bateria();

  // El aviso se ve en pantalla por el color (vista_bateria), sale por el Serial y vibra
  // (paso 36): la baja, una larga, solo con BATERÍA: SÍ (y VIBRACIÓN: SÍ, por vibrar()); la
  // crítica, dos (haptica_alerta()), siempre, también con VIBRACIÓN: NO (paso 82.1). Lo decide
  // bateria_vibracion() (src/ui/formato_bateria), con el ajuste en edición, como mostrar_bateria(). No enciende la pantalla: se nota en la mano, y si se
  // quiere ver el %, basta tocar. Cada aviso llega una vez (tomar_aviso()).
  if (aviso != AvisoBateria::Ninguno) {
    log_info("bateria", "aviso %s", aviso_bateria_nombre(aviso));
  }
  switch (bateria_vibracion(aviso, e, gestor.ajustes_en_edicion().bateria_porcentaje)) {
    case VibracionBateria::Baja:
      vibrar(Vibracion::Larga);
      log_info("bateria", "vibra (baja)");
      break;
    case VibracionBateria::Critica:
      haptica_alerta();
      log_info("bateria", "vibra (critica)");
      break;
    case VibracionBateria::Ninguna: break;
  }
}

// Desde loop(), en cada vuelta: si toca leer la batería (ver leer_bateria()). Con la
// pantalla apagada y en batería, primero el asiento del ADC y luego la ráfaga.
static void atender_bateria() {
  const uint32_t ahora = millis();
  if (espera_adc.pendiente()) {
    if (espera_adc.toca(ahora)) leer_bateria(ahora, true);
    return;
  }
  const bool apagada = inactividad.estado() == EstadoLuz::Apagada;
  const FuenteBateria fuente = medidor_bateria.fuente();
  const uint32_t intervalo = sueno_intervalo_bateria(apagada, fuente);
  if (ahora - s_bateria_ultima < intervalo) return;
  if (intervalo == SUENO_BATERIA_APAGADA_MS) {
    espera_adc.empezar(ahora);   // la ráfaga, en cuanto pase el asiento
  } else {
    leer_bateria(ahora, false);
  }
}

// Deja que la háptica entre en reposo si está pedido (hw/haptica decide cuándo: con el
// motor parado) y escribe por el Serial cuando entra o sale ("Haptica: reposo",
// "Haptica: activa"). Sale al encender la pantalla o, apagada, para un aviso de la batería
// (luego vuelve a entrar sola).
static void atender_haptica() {
  haptica_atender();
  const bool reposo = haptica_en_reposo();
  if (reposo == s_haptica_reposo) return;
  s_haptica_reposo = reposo;
  log_info("haptica", "%s (t=%lu ms)", reposo ? "reposo" : "activa",
           (unsigned long)millis());
}

// Duerme la placa (light sleep, paso 43.2) cuando sueno.motivo() dice que nadie lo puede
// notar: pantalla apagada desde hace un rato, en batería, nada a medias y la rueda quieta.
// El motivo sale por el Serial solo cuando cambia ("Sueno: no (LUZ)", "Sueno: podria").
// Dormida, la CPU se para hasta que gire la rueda o pasen SUENO_DESPERTAR_MS; vuelve
// aquí mismo, y la siguiente vuelta de loop() sigue como siempre:
// - por la rueda: no se toca la inactividad aquí. El muestreador de hw/rueda cuenta el
//   paso al soltar el contacto, y atender_rueda() lo tira y enciende la pantalla por el
//   camino de siempre ("Rueda: despierta la pantalla"): girar un paso enciende sin
//   cambiar nada, como con la pantalla apagada sin dormir.
// - por tiempo: lee la batería (atender_bateria(), tras el asiento del ADC) y vuelve a
//   dormir, si nada ha cambiado.
// Antes del primer sueño se suelta el bus USB (hw/usb.h: dormido seguiría enumerado y
// el ordenador lo daría por colgado); se vuelve a él aquí, en la primera vuelta en que
// ya no puede estar suelto (la pantalla se enciende o el medidor ve USB por la tensión).
static void atender_sueno() {
  const uint32_t ahora = millis();
  CondicionesSueno c;
  c.listo = listo;
  c.apagada = inactividad.estado() == EstadoLuz::Apagada;
  c.apagada_desde_ms = s_apagada_desde;
  c.guardado_pendiente = diferido.pendiente() || diferido_ygo.pendiente();
  // Cualquier cuenta atrás o la animación de la tirada: dormida no avanzarían. También
  // el panel saliendo de SLPIN (falta acabar de encenderlo, atender_luz()) y el asiento
  // del ADC antes de leer la batería (atender_bateria()).
  c.espera_pendiente = espera_fin.pendiente() || bloqueo_fin.pendiente() ||
                       espera_cambio.pendiente() || espera_audio_magic.pendiente() ||
                       animacion.activa() || animacion.rematando() ||
                       animacion_ruleta.activa() || animacion_ruleta.rematando() ||
                       s_estado_panel == EstadoPanel::Saliendo ||
                       espera_adc.pendiente() || espera_reinicio.pendiente() ||
                       espera_recibido.pendiente() || espera_turno.pendiente() ||
                       espera_aviso.pendiente() ||   // paso 70.4
                       (s_modo == ModoRaiz::Yugioh && s_yugioh.necesita_despertar_luz()) ||
                       s_gp_subiendo ||
                       s_trabajo.ocupado();   // Scrolls: con la impresora a medias
  // Enlazada (aceptada o no: mientras se pregunta también) no duerme (paso 77). Sin enlace, sí:
  // y dormida no se anuncia (atender_ble(): s_usb_suelto).
  c.bluetooth = s_ble_enlazado;
  // Con el motor sonando o audio I2S activo, no dormir (STANDBY / PIN_DAC_MUTE).
  c.vibrando = haptica_ocupada() || audio_ocupado();
  // Se despierta por nivel bajo: con una línea ya baja despertaría al momento, y un paso
  // contado sin recoger se quedaría ahí hasta el próximo despertar.
  c.rueda_en_reposo = rueda_en_reposo();
  c.fuente = medidor_bateria.fuente();
  // El % ya calculado (no con USB: entonces "conocido" es por el USB, no por el %).
  const EstadoBateria &e = medidor_bateria.estado();
  c.porcentaje_conocido = e.conocido && !e.usb;

  if (s_usb_suelto && !Sueno::bus_puede_quedar_suelto(c)) {
    // El ordenador, si lo hay, la vuelve a enumerar; el HWCDC del core se recupera solo.
    // Esta línea puede perderse: el puerto aún no está abierto.
    usb_volver_bus();
    s_usb_suelto = false;
    log_info("sueno", "USB de vuelta al bus");
  }

  const MotivoDespierta m = sueno.motivo(c, ahora);
  if (m != s_sueno_motivo) {
    s_sueno_motivo = m;
    if (m == MotivoDespierta::Ninguno) {
      log_info("sueno", "podria");
    } else {
      log_info("sueno", "no (%s)", sueno_motivo_nombre(m));
    }
  }
  if (m != MotivoDespierta::Ninguno) return;

  if (!s_usb_suelto) {
    // Lo último que se ve por el Serial hasta despertar del todo: con el bus suelto se
    // pierde lo que se escriba (y esta misma línea, si no ha salido aún).
    log_info("sueno", "a dormir (t=%lu ms, USB suelto)", (unsigned long)ahora);
    usb_soltar_bus();
    s_usb_suelto = true;
  }
  const Despertar d = sueno_dormir(SUENO_DESPERTAR_MS);
  // millis() ya va con lo dormido sumado.
  const uint32_t despierta = millis();
  sueno.dormida(despierta, d.causa == CausaDespertar::Rueda,
                d.causa == CausaDespertar::Rechazado, d.dormido_ms);
  // Por tiempo: a eso ha despertado, a leer la batería (el asiento empieza ya; la
  // ráfaga, en atender_bateria(), y hasta entonces no se vuelve a dormir). Por la rueda,
  // no: se enciende la pantalla y vuelven las lecturas de cada 2 s.
  if (d.causa == CausaDespertar::Tiempo) espera_adc.empezar(despierta);
}

// Escribe por el Serial los fallos de lectura del táctil (tactil_fallos()) solo cuando
// la cuenta cambia, no en cada vuelta de loop(): con el auto-sueño desactivado no
// debería fallar nunca, así que una línea aquí avisa de un problema en el I2C que
// comparten el táctil y la háptica. El Serial no espera (setTxTimeoutMs(0)).
static void vigilar_tactil() {
  const uint32_t fallos = tactil_fallos();
  if (fallos == s_tactil_fallos) return;
  s_tactil_fallos = fallos;
  log_error("tactil", "%lu fallos I2C", (unsigned long)fallos);
}

// Reinicia la placa con LittleFS desmontado antes: al arrancar, cargar_juego_activo()
// encuentra el juego nuevo. Lo que la rueda tuviera pendiente de la partida no se
// guarda: es del juego de antes y al arrancar se descarta (guardado_del_juego()).
static void reiniciar_para_jugar(const char *motivo) {
  log_info("partida", "%s", motivo);
  juegos_fs_cerrar();
  ESP.restart();
}

// Pide reiniciar REINICIO_ESPERA_MS después (ver espera_reinicio), con motivo para el
// Serial (una cadena que viva siempre: un literal).
static void pedir_reinicio(const char *motivo) {
  s_motivo_reinicio = motivo;
  espera_reinicio.empezar(millis());
}

// Reinicia REINICIO_ESPERA_MS después de pedirlo (pedir_reinicio(): guardar_recibido(),
// en SIN JUEGOS, y arrancar_con()).
static void atender_reinicio() {
  if (!espera_reinicio.toca(millis())) return;
  reiniciar_para_jugar(s_motivo_reinicio);
}

// GUARDADO (paso 48.7): enseña que el juego e ha llegado y vale, desde cualquier
// pantalla. Recibir un juego cuenta como actividad: si la pantalla estaba atenuada o
// apagada, se enciende (atender_luz(), en esta misma vuelta) para que se vea; sin eso,
// GUARDADO pasaría a oscuras y no serviría de nada. La animación de una tirada se corta,
// como al cambiar de pantalla con el dedo.
static void mostrar_recibido(const EntradaCatalogo &e) {
  if (s_sin_juegos) return;   // ahí no hay gestor que pinte: se reinicia (paso 48.6)
  inactividad.actividad(millis());
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.mostrar_recibido(e);
  animacion.cancelar();
  animacion_ruleta.cancelar();   // el gestor ya da el sorteo por visto
  espera_recibido.empezar(millis());   // otro juego mientras se ve: cuenta de nuevo
  ejecutar(r, antes, nullptr);
}

// games.chunk ha juntado el JSON entero y su CRC cuadra (app/protocolo): se lee, se valida,
// se decide qué hacer según el catálogo y, si toca, se guarda. Bloquea unas decenas de ms
// (leer 8 KB y escribir la flash): solo pasa al mandar un juego, con la placa enchufada al
// PC. Lo que se contesta lo escribe el protocolo; lo de después (GUARDADO, reiniciar), en
// tras_recibido().
static FalloOrbe guardar_recibido(const char *json, size_t bytes, EntradaCatalogo &e,
                                  DetalleFallo &detalle, Recepcion &decision) {
  JuegoCargado *trabajo = pedir_juego_cargado();
  if (trabajo == nullptr) return FalloOrbe::Memoria;
  catalogo_evaluar(json, bytes, nullptr, validar_aspecto, *trabajo, e, detalle);
  const int version = trabajo->def.version;
  soltar_juego_cargado(trabajo);

  decision = Recepcion::Nuevo;
  if (!e.vale()) {
    if (!detalle.forma.vale()) {
      log_warn("juego", "no vale: %s (en \"%s\")",
               forma_motivo_texto(detalle.forma.motivo), detalle.forma.ruta);
    } else {
      log_warn("juego", "%s no vale: %s (contador %d, preset %d, marcador %d)",
               e.id[0] != '\0' ? e.id : "?", e.fallo, detalle.contador,
               detalle.preset, detalle.marcador);
    }
  } else {
    decision = catalogo_decidir(s_catalogo, e.id, e.huella);
    char ruta[CATALOGO_RUTA_TAM], ruta_tmp[CATALOGO_RUTA_TAM];
    if (decision == Recepcion::Lleno) {
      log_info("juego", "%s v%d vale, pero ya hay %d juegos: no se guarda", e.id,
               version, JUEGOS_MAX);
    } else if (decision == Recepcion::Igual) {
      log_info("juego", "%s v%d ya estaba igual (huella %08lx): no se escribe", e.id,
               version, (unsigned long)e.huella);
    } else if (!catalogo_ruta(e.id, false, ruta, sizeof ruta) ||
               !catalogo_ruta(e.id, true, ruta_tmp, sizeof ruta_tmp) ||
               !juegos_fs_guardar(ruta_tmp, ruta, json, bytes)) {
      log_error("juego", "%s vale, pero no se ha podido guardar", e.id);
      return FalloOrbe::Flash;
    } else {
      catalogo_poner(s_catalogo, e);
      gestor.cargar_catalogo(s_catalogo);   // FORMATO › JUEGO ya lo ofrece
      log_info("juego", "%s v%d guardado en %s (%lu bytes, huella %08lx)", e.id,
               version, ruta, (unsigned long)e.bytes, (unsigned long)e.huella);
    }
  }
  return FalloOrbe::Ninguno;
}

// Tras contestar un juego que vale y no es Lleno (el protocolo solo llama entonces).
static void tras_recibido(const EntradaCatalogo &e, Recepcion decision) {
  if (!e.vale() || decision == Recepcion::Lleno) return;   // nada guardado: sin GUARDADO
  const bool reiniciar =
      catalogo_reiniciar_al_recibir(s_sin_juegos, id_activo(), e.id, decision);
  if (s_sin_juegos) {
    // El primero que vale: se reinicia para jugar con él (paso 48.6), sin GUARDADO.
    if (reiniciar) {
      log_info("juego", "%s es el primero que vale; reinicio en %lu ms", e.id,
               (unsigned long)REINICIO_ESPERA_MS);
      pedir_reinicio("Juego: se reinicia para jugar con el recibido");
    }
    return;
  }
  // El activo con otra huella (paso 48.7): el que se juega es la copia de s_juego, que
  // no cambia hasta reiniciar. Se enseña GUARDADO y, al cerrarlo, se reinicia; su config
  // y su partida no valdrán al arrancar con el nuevo (guardado_del_juego()).
  if (reiniciar) {
    log_info("juego", "sustituye al activo (huella %08lx -> %08lx); reinicio al "
             "cerrar GUARDADO",
             (unsigned long)s_juego.def.huella, (unsigned long)e.huella);
    s_reiniciar_tras_recibido = true;
  }
  // NUEVO, SUSTITUIDO o IGUAL: GUARDADO, aunque no se haya escrito nada (IGUAL): quien lo
  // manda ve que ha llegado, que es lo que espera.
  mostrar_recibido(e);
}

// --- Los scrolls (Scrolls, fase 3; 0.78.0; app/scrolls, app/carpeta_scrolls) ---
// Cada juego tiene su carpeta /scrolls/<juego>/ con un <id>.bin por scroll: la cabecera de 32
// bytes y la imagen empaquetada (PackBits). Se escriben enteros en <id>.tmp y se renombran
// (juegos_fs_guardar_por_partes: un corte deja el viejo o el nuevo). Lo que llega por el protocolo
// (scrolls.send y scrolls.chunk) ya trae el CRC comprobado; aquí se desempaqueta otra vez en la
// PSRAM, se decide (nuevo, sustituye, igual o lleno), se mira lo libre de verdad y se escribe.
// Borrar un juego borra su carpeta, y al arrancar se borran las de juegos que ya no están y los
// temporales sueltos. Todo lo grande (la lista, los nombres, la imagen) va en la PSRAM: la RAM
// interna no crece.

// Ficheros que se listan de la carpeta de un juego: sus 16 y algún temporal o fichero ajeno.
static constexpr int SCROLLS_FICHEROS_MAX = SCROLLS_MAX + 8;
// Carpetas de /scrolls que se miran al arrancar (8 juegos, y sobra para las huérfanas).
static constexpr int SCROLLS_CARPETAS_MAX = 32;

using NombreFs = char[ALMACEN_JUEGOS_NOMBRE_TAM];

static ListaScrolls *pedir_lista_scrolls() {
  void *p = psram_pedir(sizeof(ListaScrolls));
  return p != nullptr ? new (p) ListaScrolls() : nullptr;
}

// Los scrolls de la carpeta del juego, con la ficha que sale de su cabecera (sin ordenar). Sin
// carpeta (aún ninguno), la lista vacía. Ninguno o Memoria.
static FalloOrbe leer_scrolls(const char *juego, ListaScrolls &l) {
  l = ListaScrolls{};
  char carpeta[SCROLLS_RUTA_TAM];
  if (!scrolls_ruta_carpeta(juego, carpeta, sizeof carpeta)) return FalloOrbe::NoExiste;
  auto *nombres = static_cast<NombreFs *>(psram_pedir(SCROLLS_FICHEROS_MAX * sizeof(NombreFs)));
  if (nombres == nullptr) return FalloOrbe::Memoria;
  const int n = juegos_fs_listar_en(carpeta, nombres, SCROLLS_FICHEROS_MAX);
  for (int i = 0; i < n && l.n < SCROLLS_MAX; i++) {
    char id[SCROLL_ID_MAX + 1];
    char ruta[SCROLLS_RUTA_TAM];
    if (scrolls_fichero(nombres[i], id) != FicheroScroll::Scroll ||
        !scrolls_ruta(juego, id, false, ruta, sizeof ruta)) {
      continue;
    }
    // La cabecera y, en un v2 (0.83.0), u16 M y cuántos campos (SCROLL_FICHA_LEER).
    uint8_t cab[SCROLL_FICHA_LEER];
    size_t leidos = 0, total = 0;
    if (juegos_fs_leer_desde(ruta, 0, reinterpret_cast<char *>(cab), sizeof cab, leidos, total) !=
        LecturaJuego::Bien) {
      log_warn("scrolls", "no se puede leer %s", ruta);
      continue;
    }
    scrolls_ficha(id, cab, leidos, (uint32_t)total, l.s[l.n++]);
  }
  psram_soltar(nombres);
  return FalloOrbe::Ninguno;
}

// La flash, para el log: lo que ocupa el juego y lo que queda libre.
static void log_uso_scrolls(const char *juego, const ListaScrolls &l) {
  InfoJuegosFs info;
  juegos_fs_info(info);
  log_info("scrolls", "%s: %d de %d, %lu de %d bytes; flash %u de %u usados", juego, l.n,
           SCROLLS_MAX, (unsigned long)scrolls_ocupan(l), SCROLLS_JUEGO_BYTES_MAX,
           (unsigned)info.usados, (unsigned)info.total);
}

// Ha llegado el scroll id del juego entero (CRC y forma ya comprobados por el protocolo).
static FalloOrbe guardar_scroll(const char *juego, const char *id, const CabeceraScroll &c,
                                const uint8_t *datos, size_t n, DecisionScroll &decision) {
  decision = DecisionScroll::Lleno;
  char ruta[SCROLLS_RUTA_TAM], tmp[SCROLLS_RUTA_TAM], carpeta[SCROLLS_RUTA_TAM];
  if (!scrolls_ruta(juego, id, false, ruta, sizeof ruta) ||
      !scrolls_ruta(juego, id, true, tmp, sizeof tmp) ||
      !scrolls_ruta_carpeta(juego, carpeta, sizeof carpeta)) {
    return FalloOrbe::NoExiste;
  }
  // Desempaquetada en la PSRAM: tiene que dar justo alto × 48 bytes (en un v2, 0.83.0, la imagen
  // base, tras la META, que ya ha validado el protocolo).
  const uint8_t *meta = nullptr, *imagen = nullptr;
  size_t m = 0, ni = 0;
  if (!scroll_partes(datos, n, c.version, meta, m, imagen, ni)) {
    log_warn("scrolls", "%s/%s sin META: no se guarda", juego, id);
    return FalloOrbe::NoVale;
  }
  const size_t tam = (size_t)c.alto * SCROLL_BYTES_FILA;
  uint8_t *bits = static_cast<uint8_t *>(psram_pedir(tam > 0 ? tam : 1));
  if (bits == nullptr) return FalloOrbe::Memoria;
  const size_t salen = scroll_desempaquetar(imagen, ni, bits, tam);
  psram_soltar(bits);
  if (salen != tam || tam == 0) {
    log_warn("scrolls", "%s/%s no da %u filas: no se guarda", juego, id, (unsigned)c.alto);
    return FalloOrbe::NoVale;
  }
  ListaScrolls *l = pedir_lista_scrolls();
  if (l == nullptr) return FalloOrbe::Memoria;
  bool refrescar_scrolls = false;
  FalloOrbe f = leer_scrolls(juego, *l);
  if (f == FalloOrbe::Ninguno) {
    decision = scroll_decidir(*l, id, c, (uint32_t)n);
    const uint32_t fichero = SCROLL_CABECERA_TAM + (uint32_t)n;
    InfoJuegosFs info;
    if (decision == DecisionScroll::Lleno) {
      log_warn("scrolls", "%s/%s no cabe en el juego (%d scrolls, %lu bytes)", juego, id, l->n,
               (unsigned long)scrolls_ocupan(*l));
    } else if (decision == DecisionScroll::Igual) {
      log_info("scrolls", "%s/%s igual: no se escribe", juego, id);
    } else if (!juegos_fs_info(info)) {
      f = FalloOrbe::Flash;
    } else if (!scrolls_cabe_en_flash(info.total, info.usados, fichero, REGISTRO_ESPACIO_MIN)) {
      log_warn("scrolls", "%s/%s no cabe en la flash (%u libres, hacen falta %lu + %u)", juego, id,
               (unsigned)(info.total - info.usados), (unsigned long)scroll_ocupa(fichero),
               (unsigned)REGISTRO_ESPACIO_MIN);
      decision = DecisionScroll::Lleno;
    } else if (!juegos_fs_crear_carpeta(carpeta)) {
      log_error("scrolls", "no se puede crear %s", carpeta);
      f = FalloOrbe::Flash;
    } else {
      EscritorScroll w;
      scrolls_escritor(w, c, datos, n);
      size_t escritos = 0;
      const uint32_t t0 = millis();
      if (!juegos_fs_guardar_por_partes(tmp, ruta, scrolls_escritor_trozo, &w, escritos)) {
        log_error("scrolls", "fallo al escribir %s", ruta);
        f = FalloOrbe::Flash;
      } else {
        log_info("scrolls", "%s/%s %s: %s, %u filas, %u bytes, crc %08lx, en %lu ms", juego, id,
                 decision == DecisionScroll::Nuevo ? "guardado" : "sustituido", c.nombre,
                 (unsigned)c.alto, (unsigned)escritos, (unsigned long)c.crc,
                 (unsigned long)(millis() - t0));
        leer_scrolls(juego, *l);
        log_uso_scrolls(juego, *l);
        refrescar_scrolls = true;
      }
    }
  }
  psram_soltar(l);
  // Scrolls (fases 4 y 5): si es del juego activo, la lista del gestor (HERRAMIENTAS › SCROLLS).
  const char *activo = id_activo();
  if (refrescar_scrolls && activo != nullptr && strcmp(activo, juego) == 0) recargar_scrolls(true);
  return f;
}

// scrolls.delete: su fichero (la carpeta se queda, aunque esté vacía).
static FalloOrbe borrar_scroll(const char *juego, const char *id) {
  char ruta[SCROLLS_RUTA_TAM];
  size_t bytes = 0;
  if (!scrolls_ruta(juego, id, false, ruta, sizeof ruta) || !juegos_fs_tam(ruta, bytes)) {
    return FalloOrbe::NoExiste;
  }
  if (!juegos_fs_borrar(ruta)) {
    log_error("scrolls", "no se ha podido borrar %s", ruta);
    return FalloOrbe::Flash;
  }
  log_info("scrolls", "%s/%s borrado (%u bytes)", juego, id, (unsigned)bytes);
  const char *activo = id_activo();
  if (activo != nullptr && strcmp(activo, juego) == 0) recargar_scrolls(true);
  return FalloOrbe::Ninguno;
}

// Borrar un juego (por el protocolo o en la placa) borra sus scrolls: la carpeta entera.
static void borrar_scrolls_del_juego(const char *juego) {
  char carpeta[SCROLLS_RUTA_TAM];
  if (!scrolls_ruta_carpeta(juego, carpeta, sizeof carpeta)) return;
  if (juegos_fs_borrar_carpeta(carpeta)) {
    log_info("scrolls", "%s borrada con su juego", carpeta);
  } else {
    log_error("scrolls", "no se ha podido borrar %s", carpeta);
  }
}

// Al arrancar, tras el catálogo (y solo si el catálogo tiene todos los juegos de la carpeta): las
// carpetas de juegos que ya no están se borran, y en las demás, los temporales sueltos (un corte a
// mitad de guardar uno). Luego, lo que hay.
static void limpiar_scrolls(bool catalogo_completo) {
  auto *carpetas = static_cast<NombreFs *>(psram_pedir(SCROLLS_CARPETAS_MAX * sizeof(NombreFs)));
  auto *nombres = static_cast<NombreFs *>(psram_pedir(SCROLLS_FICHEROS_MAX * sizeof(NombreFs)));
  ListaScrolls *l = pedir_lista_scrolls();
  const int n = carpetas != nullptr
                    ? juegos_fs_listar_carpetas_en(ALMACEN_SCROLLS_CARPETA, carpetas,
                                                   SCROLLS_CARPETAS_MAX)
                    : -1;
  if (carpetas == nullptr || nombres == nullptr || l == nullptr) {
    log_warn("scrolls", "sin memoria (PSRAM) para mirarlos");
  } else if (n < 0) {
    log_error("scrolls", "no se puede leer %s", ALMACEN_SCROLLS_CARPETA);
  } else {
    int juegos = 0, scrolls = 0, huerfanas = 0, temporales = 0;
    uint32_t ocupan = 0;
    for (int i = 0; i < n; i++) {
      char carpeta[SCROLLS_RUTA_TAM];
      const char *juego = carpetas[i];
      if (!scrolls_ruta_carpeta(juego, carpeta, sizeof carpeta)) {
        log_info("scrolls", "%s/%s no es de ningun juego; se deja", ALMACEN_SCROLLS_CARPETA, juego);
        continue;
      }
      if (catalogo_buscar(s_catalogo, juego) < 0) {
        if (!catalogo_completo) continue;
        const bool ok = juegos_fs_borrar_carpeta(carpeta);
        log_info("scrolls", "%s sin juego: %s", carpeta, ok ? "borrada" : "NO SE PUDO BORRAR");
        huerfanas++;
        continue;
      }
      const int k = juegos_fs_listar_en(carpeta, nombres, SCROLLS_FICHEROS_MAX);
      for (int j = 0; j < k; j++) {
        char id[SCROLL_ID_MAX + 1];
        if (scrolls_fichero(nombres[j], id) != FicheroScroll::Temporal) continue;
        char ruta[SCROLLS_RUTA_TAM + ALMACEN_JUEGOS_NOMBRE_TAM];
        snprintf(ruta, sizeof ruta, "%s/%s", carpeta, nombres[j]);
        log_info("scrolls", "%s es de un guardado cortado: %s", ruta,
                 juegos_fs_borrar(ruta) ? "borrado" : "NO SE PUDO BORRAR");
        temporales++;
      }
      if (leer_scrolls(juego, *l) == FalloOrbe::Ninguno && l->n > 0) {
        juegos++;
        scrolls += l->n;
        ocupan += scrolls_ocupan(*l);
      }
    }
    log_info("scrolls", "%d scrolls de %d juegos, %lu bytes; borradas %d carpetas sin juego y "
             "%d temporales%s",
             scrolls, juegos, (unsigned long)ocupan, huerfanas, temporales,
             catalogo_completo ? "" : " (catalogo incompleto: no se borra ninguna carpeta)");
  }
  psram_soltar(l);
  psram_soltar(nombres);
  psram_soltar(carpetas);
}

// games.delete: su fichero y su entrada del catálogo. Se puede borrar el último, y también
// el activo: se sigue jugando con su copia de la RAM (s_juego) hasta reiniciar, y al
// reiniciar se juega con otro o, si no queda ninguno, SIN JUEGOS.
static FalloOrbe borrar_juego(const char *id) {
  char ruta[CATALOGO_RUTA_TAM];
  if (catalogo_buscar(s_catalogo, id) < 0 ||
      !catalogo_ruta(id, false, ruta, sizeof ruta)) {
    return FalloOrbe::NoExiste;
  }
  if (!juegos_fs_borrar(ruta)) {
    log_error("juego", "no se ha podido borrar %s", ruta);
    return FalloOrbe::Flash;
  }
  catalogo_quitar(s_catalogo, id);
  borrar_scrolls_del_juego(id);   // 0.78.0
  gestor.cargar_catalogo(s_catalogo);   // sin pantalla: solo el Serial (paso 48.7)
  // Pero si se ve FORMATO › JUEGO, con el nombre de otro elegido: ahora, el activo.
  if (!s_sin_juegos) mostrar_vista();
  log_info("juego", "%s borrado (quedan %d)", id, s_catalogo.n);
  return FalloOrbe::Ninguno;
}

// Vuelve de la pregunta de FORMATO › JUEGO sin hacer nada: la respuesta no se ha podido
// cumplir.
static void volver_de_pregunta() {
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.cancelar_pregunta();
  if (r.pantalla_cambiada) ejecutar(r, antes, nullptr);
}

// Deja la placa lista para arrancar con el juego id y pide el reinicio (pasos 48.9 y
// 48.10): lo apunta en la clave "juego" y borra la partida, que es del de antes (decisión
// D3: una sola partida). La config no hace falta borrarla: al arrancar, la huella no es
// la del nuevo y se empieza con la de serie (guardado_del_juego()). Lo que la rueda
// tuviera pendiente no se guarda. Con id nullptr (no queda ninguno que valga) no apunta nada: al
// arrancar, el primero que valga o SIN JUEGOS. Si no se puede apuntar, no se reinicia
// (arrancaría con el de antes, ya sin partida): vuelve de la pregunta.
static void arrancar_con(const char *id, const char *motivo) {
  diferido.cancelar();
  if (id != nullptr) {
    uint8_t activo[GUARDADO_JUEGO_TAM];
    if (!guardado_codificar_juego(id, activo) ||
        !almacen_escribir(ALMACEN_CLAVE_JUEGO, activo, sizeof activo)) {
      log_error("guardado", "juego %s, fallo al escribir en la flash; no se cambia",
                id);
      volver_de_pregunta();
      return;
    }
    log_info("guardado", "juego %s", id);
  }
  // CAMBIANDO (paso 53.2), con el nombre del siguiente y el tramo que gira: así se ve que
  // la placa está en ello hasta el reinicio (atender_giro() lo mueve).
  const int k = id != nullptr ? catalogo_buscar(s_catalogo, id) : -1;
  if (gestor.mostrar_cambiando(k >= 0 ? &s_catalogo.entradas[k] : nullptr).pantalla_cambiada) {
    s_giro_desde = millis();
    cargar_vista();
    mostrar_vista();
    log_info("pantalla", "CAMBIANDO");
  }
  borrar_partida();
  log_info("juego", "reinicio en %lu ms", (unsigned long)REINICIO_ESPERA_MS);
  pedir_reinicio(motivo);
}

// Mueve el tramo que gira en CAMBIANDO (paso 53.2) en cada vuelta, con millis(): sin
// lv_anim, así que no hay nada que borrar (de CAMBIANDO no se sale: se reinicia).
// El anillo de mantener (paso 53.8): lo que diga el receptor del dedo apoyado. Cada
// vuelta: la vista solo toca el arco si cambia un grado.
static void atender_mantener() {
  vista_mantener.mostrar(receptor.anillo(), tema);
}

// También el de IMPRIMIENDO hasta que conecta y el de DISPOSITIVO › IMPRESORA buscando (Scrolls,
// fases 4 y 5): girar() no hace nada si la página que se ve no lo lleva.
static void atender_giro() {
  if (s_modo != ModoRaiz::Magic || s_sin_juegos) return;
  const Pantalla p = gestor.pantalla();
  if (p != Pantalla::Cambiando && p != Pantalla::Imprimiendo && p != Pantalla::Dispositivo) return;
  vista_pagina.girar(millis() - s_giro_desde);
}

// El anillo de la pregunta de Bluetooth (Pantalla::Conectar) se vacía en el plazo para contestar:
// lo que queda lo dice la política (EnlaceBle::fraccion_restante(), contado desde el enlace, como
// el corte), y la vista solo repinta al cambiar de grado. Como el giro, sin lv_anim: nada que
// borrar al salir (la página siguiente no lleva plazo y el anillo vuelve a ser el de siempre).
static void atender_plazo_ble() {
  if (s_modo != ModoRaiz::Magic || s_sin_juegos || gestor.pantalla() != Pantalla::Conectar) return;
  vista_pagina.plazo(s_enlace.fraccion_restante(millis()));
}

// CAMBIAR en la pregunta (paso 48.9): si el preguntado sigue en el catálogo y vale (pudo borrarse
// o cambiar por el USB mientras se veía la pregunta), se arranca con él.
static void cambiar_de_juego() {
  const char *id = gestor.juego_preguntado();
  const int i = catalogo_buscar(s_catalogo, id);
  if (i < 0 || !s_catalogo.entradas[i].vale()) {
    log_warn("juego", "%s ya no esta o no vale; no se cambia", id);
    volver_de_pregunta();
    return;
  }
  log_info("juego", "cambia de %s a %s%s", s_juego.def.id, id,
           gestor.partida_en_curso() ? " (se pierde la partida)" : "");
  arrancar_con(id, "Juego: se reinicia para jugar con el elegido");
}

// SÍ al confirmar BORRAR (pasos 48.10 y 53.2): su fichero y su entrada del catálogo,
// como "BORRAR <id>" por el USB (borrar_juego()). Si no era el activo, el gestor ya ha vuelto a FORMATO › JUEGO:
// se repinta con la lista nueva. Si lo era, se arranca con el siguiente del catálogo (por
// id, dando la vuelta: catalogo_siguiente_tras_borrar), y se pierde la partida. Si ya no
// estaba (borrado por el USB mientras tanto), se sigue igual, como si se acabase de
// borrar.
static void borrar_juego_en_placa() {
  char id[JUEGO_ID_MAX + 1];
  snprintf(id, sizeof id, "%s", gestor.juego_preguntado());
  const bool activo = gestor.juego_preguntado_es_activo();
  const bool estaba = catalogo_buscar(s_catalogo, id) >= 0;
  // El que se jugará después, antes de quitarlo (catalogo_quitar() mueve las entradas).
  // Si el activo ya no estaba en el catálogo, el primero que valga.
  char siguiente[JUEGO_ID_MAX + 1] = "";
  if (activo) {
    const int k = estaba ? catalogo_siguiente_tras_borrar(s_catalogo, id, id)
                         : catalogo_elegir_activo(s_catalogo, nullptr);
    if (k >= 0) snprintf(siguiente, sizeof siguiente, "%s", s_catalogo.entradas[k].id);
  }
  if (estaba) {
    char ruta[CATALOGO_RUTA_TAM];
    if (!catalogo_ruta(id, false, ruta, sizeof ruta) || !juegos_fs_borrar(ruta)) {
      log_error("juego", "no se ha podido borrar %s", id);
      volver_de_pregunta();   // borrando el activo; si no, ya se está en FORMATO
      return;
    }
    catalogo_quitar(s_catalogo, id);
  } else {
    log_info("juego", "%s ya no estaba en la placa", id);
  }
  borrar_scrolls_del_juego(id);   // 0.78.0 (también si ya no estaba: su carpeta, si queda)
  gestor.cargar_catalogo(s_catalogo);
  log_info("juego", "%s borrado en la placa (quedan %d)", id, s_catalogo.n);
  if (!activo) {
    mostrar_vista();   // FORMATO › JUEGO, con el activo elegido
    imprimir_ajuste();
    return;
  }
  log_info("juego", "era el activo; sigue %s%s",
           siguiente[0] != '\0' ? siguiente : "-",
           gestor.partida_en_curso() ? " (se pierde la partida)" : "");
  arrancar_con(siguiente[0] != '\0' ? siguiente : nullptr,
               "Juego: se reinicia para jugar con el siguiente");
}

// --- El Bluetooth (paso 77; hw/ble, app/enlace_ble) ---
// Fuera del trozo vigilado del protocolo: aquí se decide si el BLE está encendido, anunciándose o
// enlazado, cuándo se pregunta «¿CONECTAR?» y cuándo se corta, y se apunta en el log. Lo que toca
// al protocolo (qué se lee, por dónde se contesta) está debajo, en atender_protocolo(), que
// recoge lo que aquí se apunta (s_ble_perdido, s_enlace) y a su vez apunta s_directo_ble.

// Enciende (si) o apaga el BLE de verdad: el ajuste BLUETOOTH, ya con antirrebote. El primer
// encendido bloquea unos 250 ms (BLEDevice::init()), y por eso se llama desde aquí y no en cada giro.
static void aplicar_bluetooth(bool si) {
  if (si) {
    const uint32_t t0 = millis();
    ble_nombre(s_ble_nombre);
    const bool ok = ble_encender(s_ble_nombre);
    if (ok) {
      log_info("ble", "%s encendido en %lu ms", s_ble_nombre, (unsigned long)(millis() - t0));
    } else {
      log_error("ble", "no arranco");
    }
    s_enlace.encendido(ok);
    log_memoria("BLE encendido");
  } else {
    // Calla (sin anuncio y cortando el enlace, si lo hay) sin parar la librería: la memoria vuelve
    // al reiniciar (hw/ble.h, el porqué).
    ble_apagar();
    s_enlace.encendido(false);
    log_info("ble", "apagado (la memoria vuelve al reiniciar)");
    log_memoria("BLE apagado");
  }
  // Aunque haya fallado, no se reintenta hasta que el ajuste cambie: cada intento bloquea.
  s_ajuste_ble.aplicado();
}

// Cierra la pregunta «¿CONECTAR?» sin respuesta (el plazo, o el otro se ha ido).
static void cerrar_conectar() {
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.cerrar_conectar();
  if (r.fin_pendiente) espera_fin.empezar(millis());
  if (!r.pantalla_cambiada) return;
  ejecutar(r, antes, nullptr);
}

// Enseña la pregunta «¿CONECTAR?»: enciende la pantalla (aunque esté apagada), corta lo que
// anime y vibra Doble (lo hace el gestor).
static void preguntar_conectar(uint32_t ahora) {
  inactividad.actividad(ahora);
  const Pantalla antes = gestor.pantalla();
  // Si se veía GUARDADO, la pregunta lo sustituye: su espera ya no tiene a qué volver.
  if (antes == Pantalla::Recibido) espera_recibido.cancelar();
  const Reaccion r = gestor.mostrar_conectar();
  animacion.cancelar();
  animacion_ruleta.cancelar();   // el gestor ya da el sorteo por visto
  ejecutar(r, antes, nullptr);
}

// Lo que ha contestado quien tenía delante la pregunta (ejecutar(), al atender el toque).
static void responder_ble(RespuestaBle respuesta) {
  const uint32_t ahora = millis();
  if (respuesta == RespuestaBle::Aceptar) {
    s_enlace.aceptar(ahora);
    log_info("ble", "aceptada");
  } else if (respuesta == RespuestaBle::Rechazar) {
    s_enlace.rechazar(ahora);
    ble_desconectar();   // lo que llegó mientras se preguntaba se tira
    ble_vaciar();
    log_info("ble", "rechazada (sin anunciarse %lu s)", (unsigned long)(BLE_ESPERA_TRAS_NO_MS / 1000));
  }
}

static void atender_ble() {
  const uint32_t ahora = millis();
  // 1. El ajuste de DISPOSITIVO (en edición, para que se vea al girar) con antirrebote. En SIN
  // JUEGOS no hay gestor que pregunte: sin Bluetooth.
  if (listo) {
    s_ajuste_ble.querer(!s_sin_juegos && gestor.ajustes_en_edicion().bluetooth, ahora);
    if (s_ajuste_ble.toca(ahora)) aplicar_bluetooth(s_ajuste_ble.quiere());
  }

  // 2. El enlace: lo que ha pasado desde la vuelta anterior.
  const EstadoBle e = ble_estado();
  if (s_ble_enlazado && (!e.enlazado || e.conexiones != s_ble_conexiones)) {
    const CuentasBle k = ble_cuentas();
    log_info("ble", "desenlazado (recibidos %lu, enviados %lu, perdidos %lu, llenos %lu)",
             (unsigned long)k.recibidos, (unsigned long)k.enviados, (unsigned long)k.perdidos,
             (unsigned long)k.llenos);
    s_ble_enlazado = false;
    s_ble_perdido = true;
    s_ble_mtu_visto = 0;
    s_enlace.desenlazada();
    log_memoria("desenlazado");
    cerrar_conectar();   // si se estaba preguntando, ya no hay a quién
  }
  if (e.enlazado && !s_ble_enlazado) {
    s_ble_enlazado = true;
    s_ble_conexiones = e.conexiones;
    s_enlace.enlazada(e.conexiones, ahora);
    log_info("ble", "enlazado");
    log_memoria("enlazado");
  }
  if (e.enlazado && e.mtu != s_ble_mtu_visto) {
    s_ble_mtu_visto = e.mtu;
    log_info("ble", "MTU %u", (unsigned)e.mtu);
  }

  // 3. La política: preguntar, o cortar (plazo, inactividad, o no se puede preguntar ahora).
  // CAMBIANDO, un reinicio pendiente y SIN JUEGOS rechazan sin preguntar.
  const bool puede_preguntar = listo && !s_sin_juegos && !espera_reinicio.pendiente() &&
                               !s_reiniciar_tras_recibido &&
                               gestor.pantalla() != Pantalla::Cambiando;
  const TicBle t = s_enlace.tic(ahora, puede_preguntar, s_directo_ble);
  if (t.accion == AccionBle::Preguntar) {
    log_info("ble", "pregunta (plazo %lu s)", (unsigned long)(BLE_PREGUNTA_MS / 1000));
    preguntar_conectar(ahora);
  } else if (t.accion == AccionBle::Cortar) {
    const char *motivo = t.motivo == MotivoCorte::Plazo      ? "sin contestar"
                         : t.motivo == MotivoCorte::Inactiva ? "sin peticiones"
                                                             : "ahora no";
    log_info("ble", "se corta el enlace (%s)", motivo);
    ble_desconectar();
    ble_vaciar();
    cerrar_conectar();
  }

  // 4. Anunciarse: con el ajuste en SÍ, sin nadie enlazado, fuera del ciclo de sueño (dormida no
  // puede, ui/sueno.h) y pasada la espera tras un NO.
  if (ble_encendido()) {
    // Mientras imprime o busca la impresora (Scrolls), tampoco: la web no se cruza con ella.
    ble_anunciar(ble_anunciar_ahora(true, e.enlazado, s_usb_suelto) &&
                 s_enlace.fase() == FaseBle::Libre && s_enlace.puede_anunciar(ahora) &&
                 !s_trabajo.ocupado());
  }

  // 5. Lo que enseña la página BLUETOOTH (el nombre y CONECTADA, que es «aceptada»).
  if (gestor.poner_ble(s_ble_nombre, s_enlace.atiende())) mostrar_vista();
  // Y el símbolo de Bluetooth del radial (F5): se repinta al cambiar «aceptada».
  static bool s_bt_visto = false;
  if (s_enlace.atiende() != s_bt_visto) {
    s_bt_visto = s_enlace.atiende();
    if (gestor.pantalla() == Pantalla::Radial) mostrar_vista();
  }

  // 6. Con alguien enlazado, la memoria cada minuto (sin él no hace falta: no cambia).
  static uint32_t s_memoria_ms = 0;
  if (s_ble_enlazado && ahora - s_memoria_ms >= 60000) {
    s_memoria_ms = ahora;
    log_memoria("enlazado, minuto");
  }
}

// --- La impresora (Scrolls, fases 4 y 5; app/trabajo_impresion, app/impresora, hw/ble_central) ---
// HERRAMIENTAS › SCROLLS imprime un scroll del juego activo de 1 a 9 veces, y DISPOSITIVO ›
// IMPRESORA busca una impresora y la recuerda (clave "impresora", app/impresora_recordada). Qué
// toca y cuándo se rinde lo decide TrabajoImpresion (probado en el PC); aquí se hace cada
// AccionTrabajo, se le cuenta lo que pasó y se lleva el envío (EnvioImpresora), con sus logs
// («impresora»). Las reglas, en trabajo_impresion.h: con el directo por BLE no se imprime; con la
// web enlazada se corta; sin impresora recordada, se busca TRABAJO_BUSCAR_S y se recuerda la de
// mejor señal (impresora_elegir()); con BLUETOOTH en NO se arranca la pila igual (su RAM no vuelve
// hasta reiniciar). Lo grande (el fichero, la imagen y la secuencia) va en la PSRAM y se suelta al
// acabar. El gestor se entera con poner_impresion() (IMPRIMIENDO) y poner_impresora()
// (DISPOSITIVO › IMPRESORA), en cada vuelta: solo repinta si algo cambia.

static ListaScrolls *s_scrolls = nullptr;      // los del juego activo, ordenados (en la PSRAM)
static ImpresoraRecordada s_recordada;         // la de la clave "impresora"
static bool s_hay_recordada = false;
static EncontradaBle s_encontrada;             // la elegida en la última búsqueda (Recordar)
static char s_imprime_id[SCROLL_ID_MAX + 1] = "";   // el scroll del trabajo
static uint8_t s_imprime_copias = 1;
static uint8_t *s_secuencia = nullptr;         // la secuencia de la imagen, en la PSRAM
static size_t s_secuencia_n = 0;
// Los campos (0.83.0): los de cada scroll de s_scrolls (en su orden; n 0 sin campos), para las
// páginas del gestor; y, del que se imprime con campos, su META, la imagen base, la de la copia,
// el trabajo A8 de una línea y el búfer de un glifo (todo en la PSRAM, reservado al armar: una
// copia ya no puede fallar por memoria). s_meta es nullptr en uno sin campos.
static CamposScroll *s_campos = nullptr;
static MetaScroll *s_meta = nullptr;
static uint8_t *s_base = nullptr;
static uint8_t *s_copia = nullptr;
static uint8_t *s_a8 = nullptr;
static uint8_t *s_glifo = nullptr;
static uint16_t s_imprime_alto = 0;
static size_t s_secuencia_tam = 0;
static int32_t s_imprime_valores[SCROLL_CAMPOS_MAX] = {};   // los elegidos en la placa
static char s_valor_copia[sizeof EstadoImpresion{}.valor] = "";   // lo sorteado, para IMPRIMIENDO
// Una línea compuesta en A8 (glifos de hasta FUENTE_IMPRESION_LADO de alto): tres anchos de papel.
static constexpr size_t IMPRESION_A8_TAM = (size_t)3 * SCROLL_ANCHO * FUENTE_IMPRESION_LADO;
static constexpr size_t IMPRESION_GLIFO_TAM =
    (size_t)FUENTE_IMPRESION_LADO * FUENTE_IMPRESION_LADO + LV_DRAW_BUF_ALIGN;
static EnvioImpresora s_envio;
static bool s_buscando_imp = false;            // hay una búsqueda de hw/ble_central en marcha
static bool s_conectando = false;              // hay un intento de conexión en marcha
static bool s_copia_en_marcha = false;         // EnvioImpresora lleva una copia
static size_t s_trozo = 0;
static EstadoCentral s_central_visto = EstadoCentral::Libre;   // el último que fue al log
static int s_avisos_otros = 0;                 // los «otro» ya escritos (solo los 5 primeros)
static uint32_t s_trabajo_desde = 0;           // para el log: cuándo empezó el trabajo
static uint32_t s_fase_desde = 0;              // y la fase de conectar o enviar
static FalloTrabajo s_fallo_busqueda = FalloTrabajo::Ninguno;   // el de la última búsqueda
static FinTrabajo s_fin_visto = FinTrabajo::Ninguno;   // el último fin que fue al log
static FaseTrabajo s_fase_vista = FaseTrabajo::Quieta;

// 0.83.0: los campos de cada scroll de s_scrolls con campos (los de su META, leída del fichero; uno
// que no se lee se queda sin campos: se imprime con lo que diga al armar), en s_campos.
static void leer_campos_scrolls(const char *juego) {
  if (s_campos == nullptr) {
    void *p = psram_pedir(SCROLLS_MAX * sizeof(CamposScroll));
    if (p == nullptr) {
      log_warn("scrolls", "sin PSRAM para los campos");
      return;
    }
    s_campos = new (p) CamposScroll[SCROLLS_MAX]();
  }
  for (int k = 0; k < SCROLLS_MAX; k++) s_campos[k] = CamposScroll{};
  bool alguno = false;
  for (int k = 0; k < s_scrolls->n; k++) alguno = alguno || s_scrolls->s[k].campos > 0;
  if (!alguno) return;
  auto *meta = static_cast<uint8_t *>(psram_pedir(2 + SCROLL_META_MAX));
  void *pm = psram_pedir(sizeof(MetaScroll));
  MetaScroll *m = pm != nullptr ? new (pm) MetaScroll() : nullptr;
  for (int k = 0; meta != nullptr && m != nullptr && k < s_scrolls->n; k++) {
    const FichaScroll &f = s_scrolls->s[k];
    if (!f.vale || f.campos == 0) continue;
    char ruta[SCROLLS_RUTA_TAM];
    size_t leidos = 0, total = 0;
    if (!scrolls_ruta(juego, f.id, false, ruta, sizeof ruta) ||
        juegos_fs_leer_desde(ruta, SCROLL_CABECERA_TAM, reinterpret_cast<char *>(meta),
                             2 + SCROLL_META_MAX, leidos, total) != LecturaJuego::Bien ||
        leidos < 3) {
      log_warn("scrolls", "no se lee la META de %s", ruta);
      continue;
    }
    const size_t n = (size_t)meta[0] | (size_t)meta[1] << 8;
    if (n == 0 || 2 + n > leidos || !campos_meta_leer(meta + 2, n, f.cab.alto, m)) {
      log_warn("scrolls", "%s: la META no vale", ruta);
      continue;
    }
    s_campos[k] = m->campos;
  }
  psram_soltar(pm);
  psram_soltar(meta);
}

// Lee los scrolls del juego activo (ordenados) y se los da al gestor. pintar: ya hay pantalla (en
// setup(), aún no): si el gestor cambia de pantalla o la página, se pinta.
static void recargar_scrolls(bool pintar) {
  const char *juego = id_activo();
  if (juego == nullptr) return;
  if (s_scrolls == nullptr) s_scrolls = pedir_lista_scrolls();
  if (s_scrolls == nullptr) {
    log_warn("scrolls", "sin PSRAM para la lista");
    return;
  }
  if (leer_scrolls(juego, *s_scrolls) == FalloOrbe::Ninguno) {
    scrolls_ordenar(*s_scrolls);
  } else {
    *s_scrolls = ListaScrolls{};
  }
  leer_campos_scrolls(juego);
  const Pantalla antes = gestor.pantalla();
  const Reaccion r = gestor.poner_scrolls(s_scrolls, s_campos);
  if (!pintar) return;
  if (r.pantalla_cambiada) {
    ejecutar(r, antes, nullptr);
  } else if (r.pagina_cambiada) {
    mostrar_vista();
  }
}

// El nombre de la recordada, para DISPOSITIVO › IMPRESORA: el anunciado o, si no anunciaba
// ninguno, los tres últimos bytes de su dirección ("10:25:CC"). "" sin ninguna.
static void nombre_recordada(char (&n)[IMPRESORA_NOMBRE_TAM]) {
  n[0] = '\0';
  if (!s_hay_recordada) return;
  if (s_recordada.nombre[0] != '\0') {
    snprintf(n, sizeof n, "%s", s_recordada.nombre);
  } else {
    snprintf(n, sizeof n, "%02X:%02X:%02X", s_recordada.mac[3], s_recordada.mac[4],
             s_recordada.mac[5]);
  }
}

// Al arrancar: la impresora recordada, si la hay y vale.
static void cargar_impresora() {
  uint8_t b[IMPRESORA_RECORDADA_TAM];
  s_hay_recordada = almacen_leer(ALMACEN_CLAVE_IMPRESORA, b, sizeof b) &&
                    impresora_recordada_decodificar(b, sizeof b, s_recordada);
  if (s_hay_recordada) {
    log_info("impresora", "recordada %s (%02x:%02x:%02x:%02x:%02x:%02x, tipo %u)",
             s_recordada.nombre[0] ? s_recordada.nombre : "(sin nombre)", s_recordada.mac[0],
             s_recordada.mac[1], s_recordada.mac[2], s_recordada.mac[3], s_recordada.mac[4],
             s_recordada.mac[5], (unsigned)s_recordada.tipo);
  } else {
    log_info("impresora", "ninguna recordada");
  }
  char n[IMPRESORA_NOMBRE_TAM];
  nombre_recordada(n);
  gestor.poner_impresora(n, false, FalloTrabajo::Ninguno);
}

// Recordar la encontrada (la sustituye entera: no hay «olvidar»).
static void recordar_impresora() {
  ImpresoraRecordada r;
  uint8_t b[IMPRESORA_RECORDADA_TAM];
  if (!impresora_recordada_desde(s_encontrada.mac, s_encontrada.tipo, s_encontrada.nombre, r) ||
      !impresora_recordada_codificar(r, b)) {
    log_error("impresora", "la encontrada no vale para recordarla");
    return;
  }
  s_recordada = r;
  s_hay_recordada = true;
  if (!almacen_escribir(ALMACEN_CLAVE_IMPRESORA, b, sizeof b)) {
    log_error("impresora", "fallo al escribir la recordada en la flash (vale hasta reiniciar)");
    return;
  }
  log_info("impresora", "recordada %s", r.nombre[0] ? r.nombre : "(sin nombre)");
}

static const char *impresora_paso_nombre(PasoCentral p) {
  switch (p) {
    case PasoCentral::Ninguno: return "ninguno";
    case PasoCentral::Pila: return "pila";
    case PasoCentral::Previa: return "previa";
    case PasoCentral::Conectar: return "conectar";
    case PasoCentral::Servicio: return "servicio";
    case PasoCentral::Caracteristicas: return "caracteristicas";
    case PasoCentral::Descriptor: return "descriptor";
    case PasoCentral::Suscribir: return "suscribir";
    case PasoCentral::Mtu: return "mtu";
    case PasoCentral::Plazo: return "plazo";
  }
  return "?";
}

static const char *impresora_estado_nombre(EstadoCentral e) {
  switch (e) {
    case EstadoCentral::Libre: return "libre";
    case EstadoCentral::Previa: return "previa";
    case EstadoCentral::Conectando: return "conectando";
    case EstadoCentral::Descubriendo: return "descubriendo";
    case EstadoCentral::Suscribiendo: return "suscribiendo";
    case EstadoCentral::Mtu: return "mtu";
    case EstadoCentral::Lista: return "lista";
    case EstadoCentral::Cerrando: return "cerrando";
    case EstadoCentral::Fallo: return "fallo";
    case EstadoCentral::Cortada: return "cortada";
  }
  return "?";
}

// Suelta todo lo del trabajo de imprimir (la secuencia y, con campos, lo de componer).
static void soltar_impresion() {
  psram_soltar(s_secuencia);
  s_secuencia = nullptr;
  s_secuencia_n = 0;
  s_secuencia_tam = 0;
  psram_soltar(s_meta);
  psram_soltar(s_base);
  psram_soltar(s_copia);
  psram_soltar(s_a8);
  psram_soltar(s_glifo);
  s_meta = nullptr;
  s_base = s_copia = s_a8 = s_glifo = nullptr;
  s_imprime_alto = 0;
  s_valor_copia[0] = '\0';
}

// Armar: el scroll s_imprime_id del juego activo, leído entero a la PSRAM, comprobado (cabecera y
// CRC), desempaquetado y convertido en la secuencia de la impresora (s_secuencia, en la PSRAM; la
// energía, la media: la única confirmada en la X6h). Ninguno, Memoria o Ilegible.
static FalloTrabajo armar_impresion() {
  const char *juego = id_activo();
  char ruta[SCROLLS_RUTA_TAM];
  size_t total = 0;
  if (juego == nullptr || !scrolls_ruta(juego, s_imprime_id, false, ruta, sizeof ruta) ||
      !juegos_fs_tam(ruta, total) || total <= SCROLL_CABECERA_TAM ||
      total > SCROLL_CABECERA_TAM + SCROLL_V2_DATOS_MAX) {
    log_error("impresora", "%s/%s no esta o no mide lo que debe", juego != nullptr ? juego : "-",
              s_imprime_id);
    return FalloTrabajo::Ilegible;
  }
  uint8_t *fichero = static_cast<uint8_t *>(psram_pedir(total));
  if (fichero == nullptr) {
    log_error("impresora", "sin PSRAM para %s/%s", juego, s_imprime_id);
    return FalloTrabajo::Memoria;
  }
  size_t leidos = 0;
  CabeceraScroll c;
  FalloTrabajo f = FalloTrabajo::Ilegible;
  if (juegos_fs_leer(ruta, reinterpret_cast<char *>(fichero), total, leidos) !=
          LecturaJuego::Bien ||
      leidos != total || scroll_cabecera_leer(fichero, leidos, c) != LecturaCabecera::Bien) {
    log_error("impresora", "no se puede leer %s/%s", juego, s_imprime_id);
  } else {
    const uint8_t *datos = fichero + SCROLL_CABECERA_TAM;
    const size_t n = total - SCROLL_CABECERA_TAM;
    const uint8_t *meta = nullptr, *imagen = nullptr;
    size_t m = 0, ni = 0;
    const bool partes = scroll_partes(datos, n, c.version, meta, m, imagen, ni);
    const bool con_campos = partes && m > 0;
    const size_t tam = (size_t)c.alto * IMPRESORA_BYTES_FILA;
    uint8_t *bits = static_cast<uint8_t *>(psram_pedir(tam > 0 ? tam : 1));
    s_secuencia_tam = impresora_secuencia_tam(c.alto);
    s_secuencia = static_cast<uint8_t *>(psram_pedir(s_secuencia_tam));
    bool memoria = bits == nullptr || s_secuencia == nullptr;
    if (con_campos && !memoria) {
      // 0.83.0: lo de componer cada copia, reservado ya.
      void *pm = psram_pedir(sizeof(MetaScroll));
      s_meta = pm != nullptr ? new (pm) MetaScroll() : nullptr;
      s_copia = static_cast<uint8_t *>(psram_pedir(tam));
      s_a8 = static_cast<uint8_t *>(psram_pedir(IMPRESION_A8_TAM));
      s_glifo = static_cast<uint8_t *>(psram_pedir(IMPRESION_GLIFO_TAM));
      memoria = s_meta == nullptr || s_copia == nullptr || s_a8 == nullptr || s_glifo == nullptr;
    }
    if (memoria) {
      log_error("impresora", "sin PSRAM para la imagen (%u bytes%s)",
                (unsigned)(tam + s_secuencia_tam), con_campos ? ", con campos" : "");
      f = FalloTrabajo::Memoria;
    } else if (crc32_sumar(0, datos, n) != c.crc) {
      log_error("impresora", "%s/%s con el CRC mal", juego, s_imprime_id);
    } else if (!partes || scroll_desempaquetar(imagen, ni, bits, tam) != tam) {
      log_error("impresora", "%s/%s no da %u filas", juego, s_imprime_id, (unsigned)c.alto);
    } else if (con_campos && !campos_meta_leer(meta, m, c.alto, s_meta)) {
      log_error("impresora", "%s/%s con la META mal", juego, s_imprime_id);
    } else if (con_campos) {
      // La secuencia, en cada copia (EmpezarCopia), con sus valores.
      s_base = bits;
      bits = nullptr;
      s_imprime_alto = c.alto;
      f = FalloTrabajo::Ninguno;
      log_info("impresora", "scroll %s/%s (%s, %u filas) con %u campos y %u lineas", juego,
               s_imprime_id, c.nombre, (unsigned)c.alto, (unsigned)s_meta->campos.n,
               (unsigned)s_meta->n_lineas);
    } else {
      s_secuencia_n = impresora_secuencia(bits, c.alto, IMPRESORA_ENERGIA_MEDIA, s_secuencia,
                                          s_secuencia_tam);
      if (s_secuencia_n > 0) {
        f = FalloTrabajo::Ninguno;
        log_info("impresora", "scroll %s/%s (%s, %u filas): %u bytes", juego, s_imprime_id,
                 c.nombre, (unsigned)c.alto, (unsigned)s_secuencia_n);
      }
    }
    psram_soltar(bits);
  }
  psram_soltar(fichero);
  if (f != FalloTrabajo::Ninguno) soltar_impresion();
  return f;
}

// 0.83.0: la copia de un scroll con campos: la base, con cada línea escrita con los valores de
// esta copia (los elegidos y los sorteados ahora), y su secuencia. Lo sorteado, en s_valor_copia.
static void componer_copia() {
  const uint32_t t0 = millis();
  int32_t v[SCROLL_CAMPOS_MAX] = {};
  const CamposScroll &cs = s_meta->campos;
  campos_valores_copia(cs, s_imprime_valores, aleatorio_u32, v);
  const size_t tam = (size_t)s_imprime_alto * IMPRESORA_BYTES_FILA;
  memcpy(s_copia, s_base, tam);
  FuenteA8Grande fuente(s_glifo, IMPRESION_GLIFO_TAM, FUENTE_IMPRESION_LADO);
  int mal = 0;
  for (int i = 0; i < s_meta->n_lineas; i++) {
    const LineaCampo &l = s_meta->lineas[i];
    char linea[SCROLL_LINEA_RESUELTA_TAM];
    const lv_font_t *f = fuente_impresion(l.talla, l.negrita != 0);
    if (f == nullptr || !campos_resolver(l.texto, cs, v, linea, sizeof linea)) {
      mal++;
      continue;
    }
    fuente.usar(*f);
    if (!linea_imprimir(fuente, linea, l.cx, l.y_base, s_copia, s_imprime_alto, s_a8,
                        IMPRESION_A8_TAM)) {
      mal++;
    }
  }
  s_secuencia_n = impresora_secuencia(s_copia, s_imprime_alto, IMPRESORA_ENERGIA_MEDIA,
                                      s_secuencia, s_secuencia_tam);
  // Lo sorteado, para IMPRIMIENDO y el log.
  s_valor_copia[0] = '\0';
  char valores_log[64] = "";
  size_t o = 0;
  for (int k = 0; k < cs.n; k++) {
    char t[SCROLL_VALOR_TAM];
    campo_formato(cs.c[k], v[k], t);
    o += snprintf(valores_log + o, o < sizeof valores_log ? sizeof valores_log - o : 0, "%s{%u}=%ld",
                  k > 0 ? " " : "", (unsigned)cs.c[k].id, (long)v[k]);
    if (o >= sizeof valores_log) o = sizeof valores_log - 1;
    if (!cs.c[k].azar) continue;
    const size_t u = strlen(s_valor_copia);
    snprintf(s_valor_copia + u, sizeof s_valor_copia - u, "%s%s", u > 0 ? " \xC2\xB7 " : "", t);
  }
  if (mal > 0) log_warn("impresora", "%d lineas sin escribir", mal);
  log_info("impresora", "copia compuesta en %lu ms: %s, %u bytes", (unsigned long)(millis() - t0),
           valores_log, (unsigned)s_secuencia_n);
}

// Lo que se ha pasado al ir de antes a despues (de Conectando a Lista; puede saltarse alguno en una
// vuelta), al log, con lo medido.
static void impresora_log_pasos(EstadoCentral antes, EstadoCentral despues, const InfoCentral &i) {
  const auto paso = [&](EstadoCentral e) { return antes < e && e <= despues; };
  if (despues > EstadoCentral::Lista) return;
  if (despues == EstadoCentral::Previa) {
    log_warn("impresora", "ya habia conexion con ella: se espera a que caiga (red de seguridad)");
  }
  if (paso(EstadoCentral::Descubriendo)) {
    log_info("impresora", "conectada en %lu ms (h=%u)", (unsigned long)i.conectar_ms, (unsigned)i.conn);
  }
  if (paso(EstadoCentral::Suscribiendo)) {
    log_info("impresora", "descubierta en %lu ms (AE01 h=0x%04x, AE02 h=0x%04x, CCCD h=0x%04x)",
             (unsigned long)i.descubrir_ms, (unsigned)i.h_datos, (unsigned)i.h_avisos,
             (unsigned)i.h_cccd);
  }
  if (paso(EstadoCentral::Mtu)) {
    log_info("impresora", "suscrita en %lu ms", (unsigned long)i.suscribir_ms);
  }
  if (paso(EstadoCentral::Lista)) {
    log_info("impresora", "MTU %u (%s) en %lu ms", (unsigned)i.mtu,
             i.mtu_pedido ? "lo pidio la placa" : "lo inicio la impresora", (unsigned long)i.mtu_ms);
  }
}

// Mientras conecta: la máquina de hw/ble_central, sus pasos al log y, al quedar lista o fallar,
// conectada().
static void impresora_conectando(uint32_t ahora) {
  const EstadoCentral e = ble_central_atender(ahora);
  if (e == s_central_visto) return;
  const InfoCentral i = ble_central_info();
  impresora_log_pasos(s_central_visto, e, i);
  s_central_visto = e;
  if (e == EstadoCentral::Fallo) {
    log_error("impresora", "no conecta: fallo en %s (estado %s), codigo %d (0x%x, %s) tras %lu ms",
              impresora_paso_nombre(i.fallo_en), impresora_estado_nombre(i.fallo_estado), i.codigo,
              (unsigned)i.codigo, ble_central_codigo_texto(i.codigo),
              (unsigned long)(ahora - s_fase_desde));
  } else if (e == EstadoCentral::Cortada || e == EstadoCentral::Libre ||
             e == EstadoCentral::Cerrando) {
    log_error("impresora", "no conecta: %s (motivo 0x%x, %s)", impresora_estado_nombre(e),
              (unsigned)i.codigo, ble_central_codigo_texto(i.codigo));
  } else if (e != EstadoCentral::Lista) {
    return;   // sigue en ello
  }
  s_conectando = false;
  if (e != EstadoCentral::Lista) {
    s_trabajo.conectada(false);
    return;
  }
  log_info("impresora", "lista en %lu ms", (unsigned long)(ahora - s_fase_desde));
  if (i.h_datos == 0 || i.h_avisos == 0 || i.h_cccd == 0) {
    log_warn("impresora", "lista sin AE01/AE02: no es una impresora de las que se conocen");
    s_trabajo.conectada(false);
    return;
  }
  log_memoria("impresora conectada");
  s_trabajo.conectada(true);
}

// Cuando acaba la búsqueda: la de mejor señal de las vistas (o ninguna), busqueda().
static void impresora_buscando() {
  const EstadoBusqueda b = ble_central_busqueda();
  if (b == EstadoBusqueda::Buscando) return;
  EncontradaBle vistas[CANDIDATAS_MAX];
  const int n = ble_central_candidatas(vistas, CANDIDATAS_MAX);
  const int resultados = ble_central_parar_busqueda();
  s_buscando_imp = false;
  CandidataImpresora c[CANDIDATAS_MAX];
  for (int i = 0; i < n; i++) {
    memcpy(c[i].mac, vistas[i].mac, 6);
    c[i].tipo = vistas[i].tipo;
    c[i].rssi = vistas[i].rssi;
    log_info("impresora", "vista %s %02x:%02x:%02x:%02x:%02x:%02x tipo %u rssi %d servicio %s",
             vistas[i].nombre[0] ? vistas[i].nombre : "(sin nombre)", vistas[i].mac[0],
             vistas[i].mac[1], vistas[i].mac[2], vistas[i].mac[3], vistas[i].mac[4],
             vistas[i].mac[5], (unsigned)vistas[i].tipo, vistas[i].rssi,
             vistas[i].con_servicio ? "si" : "no");
  }
  const int k = impresora_elegir(c, n);
  log_info("impresora", "buscada: %d impresoras de %d aparatos%s", n, resultados,
           k >= 0 ? "" : ", ninguna vale");
  log_memoria("impresora busqueda");
  if (k >= 0) s_encontrada = vistas[k];
  s_trabajo.busqueda(k >= 0);
}

// Mientras manda una copia: los avisos de AE02, como mucho una escritura por vuelta y, en cada
// vuelta, envio() con lo que toca (que mueve el progreso o acaba la copia).
static void impresora_enviando(uint32_t ahora) {
  uint8_t b[20];
  size_t n;
  while ((n = ble_central_aviso(b, sizeof(b))) > 0) {
    const AvisoImpresora a = impresora_aviso(b, n);
    if (a.tipo == AvisoImpresora::Tipo::Estado && !s_envio.estado_visto()) {
      log_info("impresora", "estado 0x%02x", a.valor);
    } else if (a.tipo == AvisoImpresora::Tipo::Otro && s_avisos_otros < 5) {
      s_avisos_otros++;
      char hex[3 * 20 + 1] = "";
      for (size_t i = 0; i < n; i++) snprintf(hex + 3 * i, 4, "%02x ", b[i]);
      log_info("impresora", "aviso otro: %s", hex);
    }
    s_envio.aviso(a, ahora);
  }
  if (!ble_central_conectada()) s_envio.cortada();

  const PasoImpresora p = s_envio.siguiente(ahora, ble_central_mtu());
  if (p.tipo == PasoImpresora::Tipo::Escribir) {
    const EscrituraBle r = ble_central_escribir(s_secuencia + p.desde, p.n);
    if (r == EscrituraBle::Hecho) {
      s_envio.escrito(p.n, ahora);
    } else if (r == EscrituraBle::Lleno) {
      s_envio.lleno();
    } else if (r == EscrituraBle::Cortado) {
      s_envio.cortada();
    } else {
      log_warn("impresora", "escritura con error %d", ble_central_ultimo_error());
      s_envio.fallo();
    }
  } else if (p.tipo != PasoImpresora::Tipo::Esperar) {
    // La copia ha acabado (bien o no).
    s_copia_en_marcha = false;
    if (!s_envio.estado_visto()) log_info("impresora", "estado sin respuesta");
    log_info("impresora", "copia %u de %u: %u de %u bytes en %lu ms, %lu escrituras, trozo %u, "
             "paradas %lu, llenos %lu, avisos perdidos %lu%s%s",
             (unsigned)s_trabajo.copia(), (unsigned)s_trabajo.copias(),
             (unsigned)s_envio.enviados(), (unsigned)s_envio.total(),
             (unsigned long)(ahora - s_fase_desde), (unsigned long)s_envio.escrituras(),
             (unsigned)s_trozo, (unsigned long)s_envio.paradas(), (unsigned long)s_envio.llenos(),
             (unsigned long)ble_central_avisos_perdidos(),
             p.tipo == PasoImpresora::Tipo::Error ? ", error " : "",
             p.tipo == PasoImpresora::Tipo::Error ? impresora_motivo_nombre(p.motivo) : "");
  }
  s_trabajo.envio(p, s_envio.enviados(), s_envio.total());
}

// Hace la acción a que pide el trabajo.
static void impresora_hacer(AccionTrabajo a, uint32_t ahora) {
  switch (a) {
    case AccionTrabajo::Nada: return;
    case AccionTrabajo::CortarWeb:
      if (s_ble_enlazado) {
        // La web se corta (lo verá ella) y atender_ble() dirá «desenlazado».
        log_info("impresora", "se corta el enlace con la web");
        ble_desconectar();
        ble_vaciar();
      }
      return;
    case AccionTrabajo::IniciarPila: {
      const bool ya = ble_pila_iniciada();
      const bool ok = ble_pila_iniciar(s_ble_nombre);
      if (!ok) {
        log_error("impresora", "la pila BLE no arranca");
      } else if (!ya) {
        log_info("impresora", "pila iniciada en %lu ms", (unsigned long)(millis() - ahora));
        log_memoria("impresora pila");
      }
      s_trabajo.pila(ok);
      return;
    }
    case AccionTrabajo::Buscar:
      if (!ble_central_buscar(TRABAJO_BUSCAR_S, IMPRESORA_SERVICIO_UUID, impresora_nombre_valido)) {
        log_error("impresora", "no empieza a buscar");
        s_trabajo.busqueda(false);
        return;
      }
      s_buscando_imp = true;
      log_info("impresora", "busca %lu s", (unsigned long)TRABAJO_BUSCAR_S);
      return;
    case AccionTrabajo::Recordar: {
      recordar_impresora();
      return;
    }
    case AccionTrabajo::Conectar: {
      const UuidsCentral u = {IMPRESORA_SERVICIO_16, IMPRESORA_DATOS_16, IMPRESORA_AVISOS_16};
      if (!s_hay_recordada) {
        s_trabajo.conectada(false);
        return;
      }
      log_info("impresora", "conecta a %02x:%02x:%02x:%02x:%02x:%02x", s_recordada.mac[0],
               s_recordada.mac[1], s_recordada.mac[2], s_recordada.mac[3], s_recordada.mac[4],
               s_recordada.mac[5]);
      if (!ble_central_empezar(s_recordada.mac, s_recordada.tipo, u, TRABAJO_CONECTAR_MS,
                               TRABAJO_GATT_MS, ahora)) {
        log_error("impresora", "no empieza a conectar: el central sigue ocupado (%s)",
                  impresora_estado_nombre(ble_central_info().estado));
        s_trabajo.conectada(false);
        return;
      }
      s_conectando = true;
      s_central_visto = EstadoCentral::Libre;
      s_fase_desde = ahora;
      return;
    }
    case AccionTrabajo::Armar:
      s_trabajo.armada(armar_impresion());
      return;
    case AccionTrabajo::EmpezarCopia:
      if (s_meta != nullptr) componer_copia();   // 0.83.0: cada copia, con sus valores
      s_envio.empezar(s_secuencia_n, ahora);
      s_copia_en_marcha = true;
      s_avisos_otros = 0;
      s_fase_desde = ahora;
      s_trozo = EnvioImpresora::trozo(ble_central_mtu());
      log_info("impresora", "copia %u de %u, trozo %u", (unsigned)s_trabajo.copia(),
               (unsigned)s_trabajo.copias(), (unsigned)s_trozo);
      return;
    case AccionTrabajo::Soltar:
      if (s_buscando_imp) ble_central_parar_busqueda();
      ble_central_desconectar();
      s_buscando_imp = false;
      s_conectando = false;
      s_copia_en_marcha = false;
      soltar_impresion();
      return;
  }
}

// Lo que piden el gestor (ejecutar()): imprimir el scroll indice (de s_scrolls) copias veces, parar
// o buscar una impresora. Un trabajo en marcha (buscar, que sigue al salir de DISPOSITIVO) se para:
// el nuevo empieza al acabar de soltar.
static void empezar_impresion(int indice, int copias, const int32_t *valores) {
  if (s_scrolls == nullptr || indice < 0 || indice >= s_scrolls->n) return;
  snprintf(s_imprime_id, sizeof s_imprime_id, "%s", s_scrolls->s[indice].id);
  for (int k = 0; k < SCROLL_CAMPOS_MAX; k++) s_imprime_valores[k] = valores[k];
  s_imprime_copias = (uint8_t)(copias < 1 ? 1 : copias > TRABAJO_COPIAS_MAX ? TRABAJO_COPIAS_MAX
                                                                              : copias);
  const uint32_t ahora = millis();
  if (!s_trabajo.imprimir(s_imprime_copias, s_hay_recordada, s_directo_ble, ahora)) {
    s_trabajo.parar();
    s_trabajo.imprimir(s_imprime_copias, s_hay_recordada, s_directo_ble, ahora);
  }
  s_trabajo_desde = ahora;
  log_info("impresora", "imprimir %s, %u %s%s%s", s_imprime_id, (unsigned)s_imprime_copias,
           s_imprime_copias == 1 ? "copia" : "copias",
           s_hay_recordada ? "" : " (sin recordada: busca)", s_directo_ble ? " (directo por BLE)" : "");
  log_memoria("impresora antes");
}

static void parar_impresion() {
  log_info("impresora", "parada");
  s_trabajo.parar();
}

static void buscar_impresora() {
  const uint32_t ahora = millis();
  if (!s_trabajo.buscar(s_directo_ble, ahora)) {
    s_trabajo.parar();
    s_trabajo.buscar(s_directo_ble, ahora);
  }
  s_trabajo_desde = ahora;
  log_info("impresora", "buscar%s", s_directo_ble ? " (directo por BLE)" : "");
  log_memoria("impresora antes");
}

// Cuenta al gestor cómo va: IMPRIMIENDO y DISPOSITIVO › IMPRESORA.
static void impresora_al_gestor() {
  if (!listo || s_sin_juegos) return;
  // IMPRIMIENDO. Con uno pedido durante Cerrando, fin() y fallo() aún son los del anterior: lo que
  // se ve es lo del nuevo, que aún no ha empezado.
  const bool pend = s_trabajo.pendiente();
  if (pend ? s_trabajo.tipo_pendiente() == TipoTrabajo::Imprimir
           : s_trabajo.tipo() == TipoTrabajo::Imprimir) {
    EstadoImpresion e;
    e.copias = s_imprime_copias;
    if (!pend) {
      e.fase = s_trabajo.fase();
      e.fin = s_trabajo.fin();
      e.fallo = s_trabajo.fallo();
      e.copia = s_trabajo.copia();
      e.copias = s_trabajo.copias();
      e.progreso = s_trabajo.progreso();
      snprintf(e.valor, sizeof e.valor, "%s", s_valor_copia);
    }
    const Pantalla antes = gestor.pantalla();
    const Reaccion r = gestor.poner_impresion(e);
    if (r.pantalla_cambiada || r.pagina_cambiada || r.vibracion != Vibracion::Ninguna) {
      ejecutar(r, antes, nullptr);
    }
  }
  // DISPOSITIVO › IMPRESORA.
  bool buscando = false;
  if (pend) {
    buscando = s_trabajo.tipo_pendiente() == TipoTrabajo::Buscar;
  } else if (s_trabajo.tipo() == TipoTrabajo::Buscar) {
    buscando = s_trabajo.ocupado() && s_trabajo.fin() == FinTrabajo::Ninguno;
    s_fallo_busqueda = s_trabajo.fallo();
  }
  char n[IMPRESORA_NOMBRE_TAM];
  nombre_recordada(n);
  if (gestor.poner_impresora(n, buscando, s_fallo_busqueda)) mostrar_vista();
}

static void atender_impresora() {
  char evento[64];
  while (ble_central_evento(evento, sizeof(evento))) log_info("impresora", "gap: %s", evento);
  const uint32_t ahora = millis();
  // La máquina del central, en cada vuelta (no cuesta nada): así ve los cortes al enviar y al
  // cerrar. Conectando la atiende impresora_conectando(), que además lo apunta en el log.
  if (!s_conectando && ble_pila_iniciada()) ble_central_atender(ahora);

  // 1. Lo que toca (como mucho una acción por vuelta).
  const bool web_suelta = !s_ble_enlazado && !ble_anunciando();
  impresora_hacer(s_trabajo.tic(web_suelta, ble_central_ocupada(), ahora), ahora);

  // 2. Lo que está en marcha.
  if (s_buscando_imp) impresora_buscando();
  if (s_conectando) impresora_conectando(ahora);
  if (s_copia_en_marcha) impresora_enviando(ahora);

  // 3. El log: la fase y cómo acaba.
  if (s_trabajo.fase() != s_fase_vista) {
    s_fase_vista = s_trabajo.fase();
    if (s_fase_vista == FaseTrabajo::Quieta) {
      const InfoCentral i = ble_central_info();
      if (i.motivo_corte != 0) {
        log_info("impresora", "cortado: motivo 0x%x (%s)", (unsigned)i.motivo_corte,
                 ble_central_codigo_texto(i.motivo_corte));
      }
      log_memoria("impresora suelta");
      log_info("impresora", "total %lu ms", (unsigned long)(ahora - s_trabajo_desde));
    }
  }
  if (s_trabajo.fin() != s_fin_visto) {
    s_fin_visto = s_trabajo.fin();
    if (s_fin_visto == FinTrabajo::Hecho) {
      log_info("impresora", "%s hecho", s_trabajo.tipo() == TipoTrabajo::Buscar ? "buscar" : "imprimir");
    } else if (s_fin_visto == FinTrabajo::Parado) {
      log_info("impresora", "parado");
    } else if (s_fin_visto == FinTrabajo::Fallo) {
      log_warn("impresora", "fallo: %s", trabajo_fallo_nombre(s_trabajo.fallo()));
    }
  }

  // 4. Al gestor.
  impresora_al_gestor();
}

// --- El protocolo del USB (paso 66; app/protocolo, docs/protocol.md) ---
// JSON-RPC 2.0 por líneas. app/protocolo lee las peticiones y escribe las respuestas; aquí
// está lo que solo sabe el .ino (PlacaOrbe: la flash, el gestor, la batería) y lo que lleva
// las líneas al Serial y los eventos al directo.

static Historial s_lector;   // sin búfer: para las fichas (la cabecera, el cierre y los últimos)

// La ficha de la partida n para history.list: lee el fichero entero (a la PSRAM) para su CRC,
// su cabecera y su cierre. La de la partida que se juega sale EN CURSO, con su reloj.
static bool ficha_partida(uint32_t n, FichaPartida &f) {
  char ruta[REGISTRO_RUTA_TAM];
  size_t total = 0;
  if (!ruta_partida(n, ruta) || !juegos_fs_tam(ruta, total)) return false;
  const size_t tam = total < HISTORIAL_FICHERO_MAX ? total : HISTORIAL_FICHERO_MAX;
  char *datos = static_cast<char *>(psram_pedir(tam + 1));
  if (datos == nullptr) return false;
  size_t leidos = 0;
  LecturaJuego r = juegos_fs_leer(ruta, datos, tam, leidos);
  if (r == LecturaJuego::Grande) r = juegos_fs_leer_desde(ruta, 0, datos, tam, leidos, total);
  const bool ok = r == LecturaJuego::Bien && protocolo_ficha(n, datos, leidos, s_lector, f);
  psram_soltar(datos);
  if (!ok) return false;
  f.bytes = (uint32_t)total;
  if (f.estado == EstadoFichero::SinAcabar && n == s_registro.activa &&
      gestor.partida_en_curso()) {
    f.estado = EstadoFichero::EnCurso;
    const EstadoTurnos t = gestor.turnos_estado();
    f.dur_s = t.partida_s;
    f.turnos = t.juega != TURNOS_NINGUNO ? t.numero : 0;
  }
  return true;
}

// games.read (paso 76): hasta max bytes del JSON del juego id desde offset, valga o no.
static FalloOrbe leer_juego(const char *id, uint32_t offset, char *datos, size_t max,
                            size_t &leidos, uint32_t &total) {
  char ruta[CATALOGO_RUTA_TAM];
  size_t t = 0;
  if (catalogo_buscar(s_catalogo, id) < 0 || !catalogo_ruta(id, false, ruta, sizeof ruta) ||
      !juegos_fs_tam(ruta, t)) {
    return FalloOrbe::NoExiste;
  }
  total = (uint32_t)t;
  if (offset > t) return FalloOrbe::Offset;
  leidos = 0;
  if (offset == t) return FalloOrbe::Ninguno;
  if (juegos_fs_leer_desde(ruta, offset, datos, max, leidos, t) != LecturaJuego::Bien) {
    return FalloOrbe::Flash;
  }
  return FalloOrbe::Ninguno;
}

// history.read: hasta max bytes del fichero n desde offset.
static FalloOrbe leer_partida(uint32_t n, uint32_t offset, char *datos, size_t max,
                              size_t &leidos, uint32_t &total) {
  char ruta[REGISTRO_RUTA_TAM];
  size_t t = 0;
  if (!ruta_partida(n, ruta) || !juegos_fs_tam(ruta, t)) return FalloOrbe::NoExiste;
  total = (uint32_t)t;
  if (offset > t) return FalloOrbe::Offset;
  leidos = 0;
  if (offset == t) return FalloOrbe::Ninguno;
  if (juegos_fs_leer_desde(ruta, offset, datos, max, leidos, t) != LecturaJuego::Bien) {
    return FalloOrbe::Flash;
  }
  return FalloOrbe::Ninguno;
}

// history.forget: borra el fichero (no el de la partida en curso).
static FalloOrbe olvidar_partida(uint32_t n) {
  char ruta[REGISTRO_RUTA_TAM];
  size_t total = 0;
  if (!ruta_partida(n, ruta) || !juegos_fs_tam(ruta, total)) return FalloOrbe::NoExiste;
  if (n == s_registro.activa || n == s_historial.cabecera().n) return FalloOrbe::Activa;
  if (!juegos_fs_borrar(ruta)) return FalloOrbe::Flash;
  log_info("historial", "olvidada %s", ruta);
  return FalloOrbe::Ninguno;
}

// En qué pantalla está la placa, para el directo.
static PantallaDirecto pantalla_directo() {
  // La pregunta de Bluetooth (y GUARDADO) tapan la pantalla de debajo: al directo se le cuenta
  // esa, no «menú» (paso 77: con una partida en marcha, el overlay no salta).
  switch (gestor.pantalla_de_fondo()) {
    case Pantalla::Partida:
    case Pantalla::Radial:
    case Pantalla::Selector: return PantallaDirecto::Partida;   // paso 69.3: encima de ella
    case Pantalla::Pausa:
    case Pantalla::Historial: return PantallaDirecto::Pausa;
    case Pantalla::FinPartida: return PantallaDirecto::Fin;
    case Pantalla::Herramientas:
    case Pantalla::Dado:
    case Pantalla::Moneda:
    case Pantalla::Sorteo: return PantallaDirecto::Herramientas;
    default: return PantallaDirecto::Menu;
  }
}

// Lo que tiene elegido el dial en la partida (en un contador por rival, el jugador es la
// víctima y el rival quien ataca, como en un "change"; en uno atribuible, paso 68, el atacante
// que se apuntaría ahora).
static SelDirecto sel_directo() {
  const Navegacion &nav = gestor.navegacion();
  const GestorPantallas::Atacante a = gestor.atacante();
  return SelDirecto{nav.jugador(), nav.contador().indice, a.o, a.por_turno};
}

class PlacaOrbe : public PlacaProtocolo {
public:
  const CatalogoJuegos &catalogo() override { return s_catalogo; }
  const char *juego_activo() override { return id_activo(); }
  bool partida_en_curso() override { return !s_sin_juegos && gestor.partida_en_curso(); }
  char *pedir_bufer(size_t bytes) override {
    return static_cast<char *>(psram_pedir(bytes));
  }
  void soltar_bufer(char *b) override { psram_soltar(b); }
  FalloOrbe guardar_juego(const char *json, size_t n, EntradaCatalogo &e, DetalleFallo &d,
                          Recepcion &decision) override {
    return guardar_recibido(json, n, e, d, decision);
  }
  void juego_recibido(const EntradaCatalogo &e, Recepcion decision) override {
    tras_recibido(e, decision);
  }
  FalloOrbe borrar_juego(const char *id) override { return ::borrar_juego(id); }
  FalloOrbe leer_juego(const char *id, uint32_t offset, char *datos, size_t max, size_t &leidos,
                       uint32_t &total) override {
    return ::leer_juego(id, offset, datos, max, leidos, total);
  }
  void historial_al_dia() override { vaciar_historial(); }
  int partidas(uint32_t *lista, int max) override {
    const int n = listar_partidas(lista, max);
    std::sort(lista, lista + n);
    return n;
  }
  uint32_t partida_activa() override { return s_registro.activa; }
  bool ficha_partida(uint32_t n, FichaPartida &f) override { return ::ficha_partida(n, f); }
  FalloOrbe leer_partida(uint32_t n, uint32_t offset, char *datos, size_t max, size_t &leidos,
                         uint32_t &total) override {
    return ::leer_partida(n, offset, datos, max, leidos, total);
  }
  FalloOrbe olvidar_partida(uint32_t n) override { return ::olvidar_partida(n); }
  bool bateria(EstadoBateria &e, uint32_t &mv) override {
    if (s_bateria_veces == 0) return false;
    e = medidor_bateria.estado();
    mv = s_bateria_mv;
    return true;
  }
  void nombres(char (&config)[NOMBRES_JUGADORES][NOMBRE_TAM],
               NombresRecientes &recientes) override {
    if (s_sin_juegos) {
      memset(config, 0, sizeof config);
      recientes = NombresRecientes{};
      return;
    }
    for (int j = 0; j < NOMBRES_JUGADORES; j++) {
      nombre_copiar(config[j], gestor.config_en_edicion().nombres[j]);
    }
    recientes = gestor.recientes();
  }
  bool nombre_cabe(const char *nombre) override {
    return EscribirNombre::cabe(nombre, ancho_radial);
  }
  void poner_nombre(int p, const char *nombre) override {
    if (s_sin_juegos) return;
    gestor.poner_nombre(p, nombre);
    guardar_nombres();
    // Si se ve FORMATO › JUGADORES o un jugador, con el nombre nuevo.
    if (gestor.pantalla() == Pantalla::Jugadores || gestor.pantalla() == Pantalla::Jugador) {
      mostrar_vista();
    }
  }
  void colores(uint8_t (&config)[NOMBRES_JUGADORES]) override {
    for (int j = 0; j < NOMBRES_JUGADORES; j++) {
      config[j] = s_sin_juegos ? static_cast<uint8_t>(j)
                               : gestor.config_nueva_en_edicion().colores[j];
    }
  }
  void poner_color(int p, int color) override {
    if (s_sin_juegos || !gestor.poner_color(p, color)) return;
    guardar_config(gestor.config());
    // Si se ve FORMATO › JUGADORES, un jugador o la recreativa, con el color nuevo.
    if (gestor.pantalla() == Pantalla::Jugadores || gestor.pantalla() == Pantalla::Jugador ||
        gestor.pantalla() == Pantalla::Escribir) {
      mostrar_vista();
    }
  }
  // La capacidad (paso 77; el ajuste, aparte): la de la placa (hw/placa.h).
  bool tiene_ble() override { return PLACA_TIENE_BLE; }
  const char *modelo() override { return PLACA_MODELO; }
  // 0.78.0: guarda scrolls y los imprime. La impresora va por BLE: sin él (el P4), sin "print"
  // (ni la web ni el instalador le mandan scrolls).
  bool tiene_impresora() override { return PLACA_TIENE_BLE; }
  FalloOrbe scrolls(const char *juego, ListaScrolls &l) override {
    return leer_scrolls(juego, l);
  }
  FalloOrbe guardar_scroll(const char *juego, const char *id, const CabeceraScroll &c,
                           const uint8_t *datos, size_t n, DecisionScroll &decision) override {
    return ::guardar_scroll(juego, id, c, datos, n, decision);
  }
  FalloOrbe borrar_scroll(const char *juego, const char *id) override {
    return ::borrar_scroll(juego, id);
  }
  bool foto(FotoDirecto &f) override {
    if (s_sin_juegos) return false;
    f.partida = &gestor.partida();
    const EstadoTurnos t = gestor.turnos_estado();
    f.turnos = gestor.partida().config().turnos ? t : EstadoTurnos{};
    f.partida_s = t.partida_s;
    f.pantalla = pantalla_directo();
    if (f.pantalla == PantallaDirecto::Fin) f.fin = partida_resultado(gestor.partida());
    f.sel = sel_directo();
    f.marcas = &gestor.marcadores();   // paso 71
    return true;
  }
};

static PlacaOrbe s_placa_protocolo;
// Unos 24 KB (sus búferes: la cola de salida, la línea que se escribe y history.list): en la
// PSRAM (iniciar_protocolo(), en setup()), como el historial; sin ella, en el montón.
static Protocolo *s_protocolo = nullptr;

static void iniciar_protocolo() {
  void *m = psram_pedir(sizeof(Protocolo));
  s_protocolo = m != nullptr ? new (m) Protocolo(s_placa_protocolo)
                             : new Protocolo(s_placa_protocolo);
  log_info("protocolo", "%u bytes (%s)", (unsigned)sizeof(Protocolo),
           m != nullptr ? "PSRAM" : "montón");
}

// Lo que el directo ya ha contado: de qué historial (su serie) y cuántos eventos, la pantalla
// y lo elegido.
static uint32_t s_directo_serie = 0;
static int s_directo_eventos = 0;
static PantallaDirecto s_directo_pantalla = PantallaDirecto::Menu;
static SelDirecto s_directo_sel;

// En cada vuelta: los eventos nuevos del historial, y si han cambiado la pantalla o lo elegido.
// Fuera del directo también se lleva la cuenta, para que al empezar no salga lo de antes.
static void atender_directo() {
  if (s_sin_juegos || s_protocolo == nullptr) return;
  const Historial &h = s_historial;
  const int n = h.eventos();
  if (h.serie() != s_directo_serie || n < s_directo_eventos) {
    // Otra partida (NUEVA PARTIDA, REINICIAR) o TURNO ATRÁS: la foto entera, que ya lleva la
    // pantalla y lo elegido (no se repiten detrás).
    s_directo_serie = h.serie();
    s_directo_eventos = n;
    s_directo_pantalla = pantalla_directo();
    s_directo_sel = sel_directo();
    s_protocolo->evento_foto();
    s_directo_foto_pendiente = false;   // esta ya lleva lo de los activables
  }
  while (s_directo_eventos < n) s_protocolo->evento(h.evento(s_directo_eventos++));
  if (s_directo_foto_pendiente) {
    // Paso 72.6: los activables han cambiado en la pausa (enabled, markers y marks): el "state"
    // nuevo, después de los eventos de esa vuelta (el apagado y su vuelta a su inicio).
    s_directo_foto_pendiente = false;
    s_directo_pantalla = pantalla_directo();
    s_directo_sel = sel_directo();
    s_protocolo->evento_foto();
  }
  const PantallaDirecto p = pantalla_directo();
  if (p != s_directo_pantalla) {
    s_directo_pantalla = p;
    s_protocolo->evento_pantalla(p);
  }
  if (p == PantallaDirecto::Partida) {
    const SelDirecto sel = sel_directo();
    if (!(sel == s_directo_sel)) {
      s_directo_sel = sel;
      s_protocolo->evento_sel(sel);
    }
  }
}

// Por dónde sale lo que escribe el protocolo y de dónde se lee (paso 77): lo decide
// app/transporte; aquí solo se mueven los bytes. s_ble_hecho es lo que se lleva mandado por BLE
// de la línea de delante (una línea va en varios trozos y vueltas).
static Transporte s_transporte;
static size_t s_ble_hecho = 0;

// Por BLE: la línea de delante en trozos de MTU − 3, como mucho BLE_TROZOS_VUELTA por vuelta y
// parando en cuanto NimBLE no acepte uno (se sigue en la vuelta siguiente, sin esperar). Las
// líneas no se mezclan: hasta acabar una no empieza la siguiente.
static constexpr int BLE_TROZOS_VUELTA = 16;

// Saca las líneas de la cola, cada una entera por el transporte que toca (s_transporte), solo
// si cabe: por el Serial, en su búfer de salida (PROTOCOLO_SALIDA_MAX, setup()), para que no se
// mezclen con las de depuración, que se escriben enteras con printf; por BLE, a trozos. Si nadie
// lee, se quedan en la cola (y los eventos del directo se pierden). Una línea para el BLE sin
// nadie suscrito se tira en vez de atascar la cola.
static void sacar_salida() {
  ColaSalida &c = s_protocolo->salida();
  int trozos = 0;
  for (size_t n; (n = c.siguiente(nullptr, 0)) > 0;) {
    if (s_transporte.via_salida(s_ble_hecho) == Via::Ble) {
      if (!ble_estado().suscrito) {
        c.quitar();
        s_ble_hecho = 0;
        continue;
      }
      if (trozos >= BLE_TROZOS_VUELTA) return;
      const uint8_t *p = nullptr;
      const size_t k = c.trozo(s_ble_hecho, p);
      const size_t m = ble_escribir(p, k);
      if (m == 0) return;
      trozos++;
      s_ble_hecho += m;
      if (s_ble_hecho >= n) {
        c.quitar();
        s_ble_hecho = 0;
      }
    } else {
      if ((size_t)Serial.availableForWrite() < n) return;
      const uint8_t *p = nullptr;
      for (size_t hecho = 0, k; (k = c.trozo(hecho, p)) > 0; hecho += k) Serial.write(p, k);
      c.quitar();
    }
  }
}

// Lo que llega por el Serial (el único sitio que lo lee). Como mucho PROTOCOLO_BYTES_VUELTA
// bytes por vuelta: sin esperar a nada, y una ráfaga de basura no frena la rueda ni la
// pantalla (lo que sobre se lee en la vuelta siguiente). Dormida la placa no llega nada (el
// USB está suelto, src/hw/usb.h): es lo esperado.
static constexpr int PROTOCOLO_BYTES_VUELTA = 256;

// Una tirada o un sorteo, para el directo (desde ejecutar_entrada, al tocar).
static void directo_tirada() {
  if (s_protocolo == nullptr) return;
  if (gestor.pantalla() == Pantalla::Moneda) {
    s_protocolo->evento_moneda(gestor.moneda() == LadoMoneda::Cara);
  } else {
    // Con varios dados (paso 74.8): v es el total y rolls, el de cada uno.
    int valores[DADOS_MAX];
    const int n = gestor.dados();
    for (int i = 0; i < DADOS_MAX; i++) valores[i] = gestor.dado_valor(i);
    s_protocolo->evento_dado(dado_caras(gestor.dado()), n, valores);
  }
}

static void directo_sorteo(int elegido) {
  if (s_protocolo != nullptr) s_protocolo->evento_sorteo(elegido);
}

static constexpr size_t GP_LINEA_MAX = 768;
static char s_gp_linea[GP_LINEA_MAX];
static size_t s_gp_len = 0;
static bool s_gp_modo_linea = false;
static bool s_gp_linea_determinada = false;
static bool s_gp_desborde = false;

static uint8_t *s_gp_wav_buf = nullptr;
static size_t s_gp_wav_esperado = 0;
static size_t s_gp_wav_recibido = 0;
static SonidoId s_gp_wav_id = SonidoId::DialClic;

static void gp_cancelar_subida() {
  if (s_gp_wav_buf != nullptr) {
    psram_soltar(s_gp_wav_buf);
    s_gp_wav_buf = nullptr;
  }
  s_gp_wav_esperado = 0;
  s_gp_wav_recibido = 0;
  s_gp_subiendo = false;
}

static void gp_responder(const char *msg) {
  if (msg == nullptr) return;
  Serial.write(reinterpret_cast<const uint8_t *>(msg), strlen(msg));
  Serial.write('\n');
}

static void atender_comando_gpaudio(const char *linea) {
  if (linea == nullptr) return;
  if (strncmp(linea, "@GPAUDIO ", 9) != 0) {
    gp_responder("@GPAUDIO ERR CMD");
    return;
  }
  const char *arg = linea + 9;
  while (*arg == ' ') arg++;

  if (strcmp(arg, "INFO") == 0) {
    char out[256];
    snprintf(out, sizeof out,
             "@GPAUDIO OK INFO {\"vol\":%u,\"clic\":%u,\"slots\":{"
             "\"dial_clic\":%u,\"magic_dano\":%u,\"magic_cura\":%u,"
             "\"yugioh_bajar\":%u,\"yugioh_cero\":%u,\"moneda_dado\":%u}}",
             (unsigned)s_sonido.volumen, s_sonido.clic_dial ? 1u : 0u,
             audio_personalizado(SonidoId::DialClic) ? 1u : 0u,
             audio_personalizado(SonidoId::MagicDano) ? 1u : 0u,
             audio_personalizado(SonidoId::MagicCura) ? 1u : 0u,
             audio_personalizado(SonidoId::YugiohBajar) ? 1u : 0u,
             audio_personalizado(SonidoId::YugiohCero) ? 1u : 0u,
             audio_personalizado(SonidoId::MonedaDado) ? 1u : 0u);
    gp_responder(out);
    return;
  }

  if (strncmp(arg, "CONFIG ", 7) == 0) {
    unsigned vol = 0, clic = 0;
    if (sscanf(arg + 7, " %u %u", &vol, &clic) == 2 && vol <= 3u) {
      s_sonido.volumen = static_cast<uint8_t>(vol);
      s_sonido.clic_dial = (clic != 0u);
      audio_configurar(s_sonido);
      guardar_sonido();
      if (s_modo == ModoRaiz::Hub) mostrar_vista();
      gp_responder("@GPAUDIO OK CONFIG");
    } else {
      gp_responder("@GPAUDIO ERR CONFIG");
    }
    return;
  }

  if (strncmp(arg, "TEST ", 5) == 0) {
    char slug[24] = "";
    if (sscanf(arg + 5, " %23s", slug) == 1) {
      SonidoId id;
      if (sonido_por_slug(slug, id)) {
        audio_reproducir(id);
        gp_responder("@GPAUDIO OK TEST");
      } else {
        gp_responder("@GPAUDIO ERR SLUG");
      }
    } else {
      gp_responder("@GPAUDIO ERR TEST");
    }
    return;
  }

  if (strncmp(arg, "BEGIN ", 6) == 0) {
    char slug[24] = "";
    unsigned long bytes = 0;
    if (sscanf(arg + 6, " %23s %lu", slug, &bytes) != 2 || bytes == 0 ||
        bytes > SONIDO_WAV_MAX) {
      gp_responder("@GPAUDIO ERR BEGIN");
      return;
    }
    SonidoId id;
    if (!sonido_por_slug(slug, id)) {
      gp_responder("@GPAUDIO ERR SLUG");
      return;
    }
    gp_cancelar_subida();
    s_gp_wav_buf = static_cast<uint8_t *>(psram_pedir(static_cast<size_t>(bytes)));
    if (s_gp_wav_buf == nullptr) {
      gp_responder("@GPAUDIO ERR MEM");
      return;
    }
    s_gp_wav_id = id;
    s_gp_wav_esperado = static_cast<size_t>(bytes);
    s_gp_wav_recibido = 0;
    s_gp_subiendo = true;
    gp_responder("@GPAUDIO OK BEGIN");
    return;
  }

  if (strncmp(arg, "CHUNK ", 6) == 0) {
    if (!s_gp_subiendo || s_gp_wav_buf == nullptr) {
      gp_responder("@GPAUDIO ERR STATE");
      return;
    }
    const char *b64 = arg + 6;
    while (*b64 == ' ') b64++;
    size_t escritos = 0;
    const size_t queda = s_gp_wav_esperado - s_gp_wav_recibido;
    if (!sonido_base64_decodificar(b64, strlen(b64), s_gp_wav_buf + s_gp_wav_recibido, queda,
                                   escritos)) {
      gp_cancelar_subida();
      gp_responder("@GPAUDIO ERR CHUNK");
      return;
    }
    s_gp_wav_recibido += escritos;
    char out[48];
    snprintf(out, sizeof out, "@GPAUDIO OK CHUNK %u", (unsigned)s_gp_wav_recibido);
    gp_responder(out);
    return;
  }

  if (strcmp(arg, "COMMIT") == 0) {
    if (!s_gp_subiendo || s_gp_wav_buf == nullptr || s_gp_wav_recibido != s_gp_wav_esperado) {
      gp_cancelar_subida();
      gp_responder("@GPAUDIO ERR COMMIT");
      return;
    }
    const SonidoId id_guardado = s_gp_wav_id;
    const bool ok = audio_guardar_personalizado(id_guardado, s_gp_wav_buf, s_gp_wav_recibido);
    gp_cancelar_subida();
    if (ok) audio_reproducir(id_guardado);
    gp_responder(ok ? "@GPAUDIO OK COMMIT" : "@GPAUDIO ERR WAV");
    return;
  }

  if (strncmp(arg, "RESET ", 6) == 0) {
    char slug[24] = "";
    if (sscanf(arg + 6, " %23s", slug) != 1) {
      gp_responder("@GPAUDIO ERR RESET");
      return;
    }
    if (strcmp(slug, "ALL") == 0) {
      for (int i = 0; i < SONIDOS_TOTAL; i++) {
        audio_restaurar_fabrica(static_cast<SonidoId>(i));
      }
      gp_responder("@GPAUDIO OK RESET");
      return;
    }
    SonidoId id;
    if (!sonido_por_slug(slug, id)) {
      gp_responder("@GPAUDIO ERR SLUG");
      return;
    }
    gp_responder(audio_restaurar_fabrica(id) ? "@GPAUDIO OK RESET" : "@GPAUDIO ERR RESET");
    return;
  }

  gp_responder("@GPAUDIO ERR CMD");
}

static void atender_protocolo() {
  if (s_protocolo == nullptr) return;
  const uint32_t ahora = millis();
  if (s_ble_perdido) {
    // El BLE se ha ido (atender_ble()): fuera lo suyo a medias, y todo vuelve al USB.
    s_ble_perdido = false;
    const Transporte::Perdida p = s_transporte.perdido_ble();
    if (p.entrada_a_medias) s_protocolo->descartar_linea();
    if (p.salida_suya && s_ble_hecho > 0) s_protocolo->salida().quitar();
    s_ble_hecho = 0;
    if (p.era_el_ultimo) s_protocolo->parar_directo();   // el que miraba el directo se ha ido
  }
  // Una línea a medias que lleva 2 s sin bytes no bloquea al otro transporte: se descarta.
  Via caducada;
  if (s_transporte.caduca(ahora, caducada)) {
    s_protocolo->descartar_linea();
    log_warn(caducada == Via::Ble ? "ble" : "usb", "linea a medias sin bytes %lu ms: descartada",
             (unsigned long)TRANSPORTE_LINEA_MS);
  }
  // Un transporte solo lee si el otro no tiene una línea a medias (lo que sobra se queda en su
  // búfer: el del Serial, el anillo del BLE). Las líneas que empiezan con '@' van al gestor
  // USB @GPAUDIO sin ensuciar el protocolo JSON-RPC.
  const int presupuesto = (s_gp_subiendo || s_gp_modo_linea) ? 1024 : PROTOCOLO_BYTES_VUELTA;
  for (int i = 0; i < presupuesto && s_transporte.acepta(Via::Usb) && Serial.available() > 0; i++) {
    const int c = Serial.read();
    if (c < 0) break;
    if (!s_gp_linea_determinada) {
      if (c == '\r' || c == '\n') {
        s_transporte.byte(Via::Usb, (char)c, ahora);
        s_protocolo->recibir((char)c, ahora);
      } else if (c == '@') {
        s_gp_linea_determinada = true;
        s_gp_modo_linea = true;
        s_gp_desborde = false;
        s_gp_len = 0;
        s_gp_linea[s_gp_len++] = '@';
      } else {
        s_gp_linea_determinada = true;
        s_gp_modo_linea = false;
        s_transporte.byte(Via::Usb, (char)c, ahora);
        s_protocolo->recibir((char)c, ahora);
      }
    } else if (s_gp_modo_linea) {
      if (c == '\n') {
        s_gp_linea[s_gp_len] = '\0';
        if (s_gp_desborde) {
          gp_cancelar_subida();
          gp_responder("@GPAUDIO ERR OVERFLOW");
        } else {
          atender_comando_gpaudio(s_gp_linea);
        }
        s_gp_len = 0;
        s_gp_modo_linea = false;
        s_gp_linea_determinada = false;
        s_gp_desborde = false;
      } else if (c != '\r') {
        if (s_gp_len + 1 < GP_LINEA_MAX) {
          s_gp_linea[s_gp_len++] = static_cast<char>(c);
        } else {
          s_gp_desborde = true;
        }
      }
    } else {
      s_transporte.byte(Via::Usb, (char)c, ahora);
      s_protocolo->recibir((char)c, ahora);
      if (c == '\n') s_gp_linea_determinada = false;
    }
  }
  // El BLE solo se atiende aceptado: hasta entonces lo que llega se queda en el anillo (retiene()).
  for (int i = 0; i < PROTOCOLO_BYTES_VUELTA && s_enlace.atiende() && s_transporte.acepta(Via::Ble);
       i++) {
    const int c = ble_ver();
    if (c < 0) break;
    ble_leer();
    s_transporte.byte(Via::Ble, (char)c, ahora);
    s_protocolo->recibir((char)c, ahora);
    if (c == '\n') s_enlace.linea(ahora);   // una línea completa: la cuenta de inactividad
  }
  s_protocolo->atender(ahora);
  // Para atender_ble(): con el directo en marcha y contestando por BLE, no se corta por inactividad.
  s_directo_ble = s_protocolo->directo() && s_transporte.ultimo() == Via::Ble;
  atender_directo();
  sacar_salida();
}

void loop() {
  // Paso 59: el tiempo del gestor (los relojes de la partida y del turno), antes de nada.
  gestor.tic(millis());
  if (listo) atender_rueda();

  // LVGL se atiende en cada vuelta, haya girado la rueda o no: así repinta lo
  // que haya cambiado, lee el táctil y lleva sus temporizadores.
  if (lvgl_listo) {
    // Paso 58: el receptor solo manda arrastres (y deja de cortar el dedo) donde el gestor
    // los atiende: en una fila por rival de FRENTE, MESA o DOS Y DOS. Antes de que LVGL lea
    // el táctil.
    receptor.permitir_arrastre(listo && s_modo == ModoRaiz::Magic && !s_sin_juegos &&
                               gestor.arrastre_posible());
    lvgl_puerto_atender();
    esp_err_t err = lvgl_puerto_tomar_error();
    if (err != ESP_OK) log_info("pantalla", "pantalla_dibujar: %s", esp_err_to_name(err));
  }
  if (listo) atender_tactil();
  if (listo && s_en_splash && millis() - s_splash_desde >= SPLASH_MS) cerrar_splash();
  if (listo && !s_en_splash) atender_mantener();
  if (listo) vigilar_tactil();
  // Después de las entradas: si la luz se apaga aquí, el táctil queda dormido antes de
  // la próxima lectura de LVGL (en la próxima vuelta), y el toque que la despierte ya
  // no le llega.
  if (listo) atender_luz();
  // Después de la rueda: si un giro acaba de cambiar algo, ya ha reiniciado la espera.
  if (listo) atender_fin();
  if (listo) atender_bloqueo_fin();
  if (listo) atender_recibido();
  if (listo) atender_cambio();
  if (listo) atender_audio_magic();
  if (listo) atender_historial_modo();
  // Después del táctil: si se acaba de tocar, el primer fotograma y su clic salen ya.
  if (listo) atender_animacion();
  if (listo) atender_animacion_ruleta();
  if (listo) atender_giro();
  if (listo) atender_plazo_ble();   // el anillo de «CONECTAR» (paso 77)
  if (listo) atender_alerta();
  if (listo) atender_turno();
  if (listo) atender_estado();   // paso 70.4
  if (listo) atender_reloj_radial();
  if (listo) atender_yugioh_tic();
  // La rueda lleva 5 s quieta tras un cambio: se guarda una vez toda la ráfaga.
  if (diferido.toca(millis())) guardar_partida();
  if (diferido_ygo.toca(millis())) guardar_yugioh();
  if (listo) informar_historial();   // paso 60
  // Tampoco depende de listo: la versión se puede pedir aunque falle la pantalla.
  atender_ble();         // paso 77: antes del protocolo, que recoge lo que apunta
  atender_impresora();   // Scrolls (fases 4 y 5): tras el BLE, que ve el corte de la web
  atender_protocolo();   // paso 66
  atender_reinicio();
  // No depende de listo: aunque la pantalla o la rueda no arranquen, se sigue leyendo.
  atender_bateria();
  // Después de la batería (puede haber pedido una vibración) y antes del sueño: el
  // reposo de la háptica entra en esta misma vuelta si ya no suena nada.
  atender_haptica();
  // Al final, con todo lo de esta vuelta ya hecho (también la lectura de la batería).
  atender_sueno();
  delay(5);
}
