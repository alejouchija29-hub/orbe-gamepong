// textos.h — Todos los textos que se ven en la pantalla, en cada idioma (paso 34), sin
// LVGL. Una tabla con una fila por texto y una columna por idioma (app/idioma.h): qué
// dice cada cosa en español y en inglés está aquí y solo aquí. Los textos que solo van al
// Serial (pantalla_nombre, estado_luz_nombre, fuente_bateria_nombre, aviso_bateria_nombre
// y las líneas del .ino) no están: el Serial sigue en español.
// No depende de nada: se prueba en el PC (pruebas/prueba_textos.cpp).
//
// Los textos van en mayúsculas y en UTF-8, como los de menu.h: las fuentes de los textos
// (montserrat_texto_24/32/40, paso 33) tienen Á, É, Í, Ó, Ú, Ü, Ñ, ¿ y ¡; la 14, no.
// Cada letra con tilde ocupa 2 bytes.
//
// Sin formatos de printf: los compuestos se arman por piezas donde se usan, siempre con
// el mismo orden en los dos idiomas:
// - "JUGADOR 2" / "PLAYER 2": Jugador + " " + cifra.
// - "COLOR J1" / "COLOR P1": Color + " " + PrefijoJugador + cifra.
// - "J1" / "P1" (mesa, lista y círculos de COLORES): PrefijoJugador + cifra.
// Los nombres de los contadores ("VIDAS", "COMANDANTE J3"…) no están aquí: salen de la
// definición del juego (juegos/<idioma>/magic.json, paso 37), en el idioma del juego (paso 63).
// - "15 S", "2 MIN": n + " " + UnidadSegundos o UnidadMinutos (iguales en los dos).
// - "ANA ATACA" / "ANA ATTACKS", "J3 ATACA" / "P3 ATTACKS" (la píldora de LISTA, paso 69.4):
//   el nombre o PrefijoJugador + cifra + " " + Ataca.
//
// menu, pagina_menu, herramientas, formato_contador y pagina_mesa sacan de aquí todos sus
// textos (pasos 34.3 a 34.5), en el idioma que se les pasa. Las imágenes ya giradas de
// MESA llevan su propia copia del prefijo de "Jn" (generar_iconos.py, paso 34.6), que
// prueba_pose_mesa compara con esta tabla; su "VIDAS" es el table_label del juego.

#pragma once

#include <stdint.h>
#include "../app/idioma.h"

// Un texto de la pantalla. Solo se añaden filas (en cualquier sitio: el número no se
// guarda), y cada una con su texto en todos los idiomas (S_TEXTOS en textos.cpp; un
// static_assert vigila que haya tantas filas como textos).
// Los colores se recorren por índice: van seguidos y en el orden de la paleta,
// Texto(ColorAzul + c). Las disposiciones, no (UNO, reservada desde el paso 72, no tiene texto
// y se ve como FOCO): fila_formato_vista_texto() las elige con un switch.
enum class Texto : uint8_t {
  // Menú principal (rótulos, Montserrat 32).
  Continuar,
  NuevaPartida,
  Herramientas,
  Formato,
  Dispositivo,
  // Subtítulos del menú principal (Montserrat 24).
  ContinuarSubtitulo,           // "PARTIDA A MEDIAS"
  HerramientasSubtitulo,        // "DADOS Y SORTEOS" (hasta el 0.56.1, "DADO Y MONEDA")
  FormatoSubtitulo,             // "JUGADORES Y VIDAS"
  DispositivoSubtitulo,         // "PANTALLA E IDIOMA"
  // Pieza del resumen de NUEVA PARTIDA (subtítulo): "4 JUG / 40 VIDAS" (las vidas, de
  // la definición del juego).
  // HERRAMIENTAS (rótulos) y su subtítulo de MONEDA. "MONEDA" es también el título de la
  // pantalla de tirada (Montserrat 24).
  Dado,
  Moneda,
  MonedaSubtitulo,              // "CARA O CRUZ"
  // QUIÉN EMPIEZA (paso 56): el rótulo (Montserrat 32), la pieza de su subtítulo "J1 A Jn"
  // (PrefijoJugador + cifra, Hasta, PrefijoJugador + cifra; Montserrat 24) y lo que se ve en
  // el centro de la ruleta antes de sortear (Montserrat 40).
  Sorteo,                       // "QUIÉN EMPIEZA"
  SorteoHasta,                  // "A" (de "J1 A J4", o J2/J3: los de la ruleta)
  SorteoPregunta,               // "?"
  // La tirada (pie, Montserrat 24). El aviso es el mismo en español; en inglés, cada uno
  // con su verbo.
  AvisoDado,                    // "TOCA PARA TIRAR"
  AvisoMoneda,                  // "TOCA PARA TIRAR"
  Total,                        // "TOTAL" (bajo la suma de varios dados, paso 74.4; la 14)
  Cara,
  Cruz,
  // Pausa (rótulos y subtítulos).
  Seguir,
  Reiniciar,
  SalirAlMenu,
  Descartar,
  SeguirSubtitulo,              // "A LA PARTIDA"
  ReiniciarSubtitulo,           // "DESDE CERO" (también en el fin)
  SalirAlMenuSubtitulo,         // "SE GUARDA"
  DescartarSubtitulo,           // "SE BORRA"
  TurnoAnterior,                // "TURNO ATRÁS" (paso 59: "TURNO ANTERIOR" no cabe en la 32);
                                // su subtítulo, "A J2 (T6)": SorteoHasta + " " + "Jn (Tn)"
  // Valor de VENENO, COMANDANTE y BATERÍA (Montserrat 40).
  No,
  Si,
  // Fin de la partida.
  Terminar,
  Corregir,
  Empate,
  Pierde,                       // "HAS PERDIDO" (paso 85.4: el fin de la partida de uno)
  GanaSubtitulo,                // "GANA LA PARTIDA"
  EmpateSubtitulo,              // "NADIE EN PIE"
  TerminarSubtitulo,            // "VOLVER AL MENÚ"
  CorregirSubtitulo,            // "SEGUIR JUGANDO"
  // Jugadores: "JUGADOR n" (fin, Montserrat 32; partida, 24) y el prefijo de "Jn".
  Jugador,
  PrefijoJugador,               // "J"
  // FORMATO (rótulos; los de los contadores salen de la definición del juego).
  Jugadores,
  Vista,
  Colores,
  Contadores,                   // "CONTADORES" (la página con los contadores dentro)
  ResumenActivos,               // "ACTIVOS" (de "40 / 2 ACTIVOS", su resumen)
  ResumenActivo,                // "ACTIVO" (con 1)
  Color,                        // "COLOR" (dentro de cada jugador, paso 64)
  Turnos,                       // "TURNOS" (paso 59: la página de FORMATO y "12 TURNOS · 34:12")
  // FORMATO › JUGADORES (paso 62): la página del número (rótulo, Montserrat 32), la de elegir
  // el nombre (dentro de cada jugador, paso 64: "NOMBRE", Montserrat 32; las opciones
  // SinNombre y NombreNuevo, Montserrat 24) y la recreativa ("NOMBRE J2": Nombre + " " +
  // PrefijoJugador + cifra, Montserrat 32; OK, Montserrat 24; Repetido, el aviso, Montserrat
  // 14: solo ASCII).
  Cuantos,                      // "CUÁNTOS"
  Nombre,                       // "NOMBRE" (y "NOMBRE J2" en la recreativa)
  SinNombre,                    // "SIN NOMBRE"
  NombreNuevo,                  // "NUEVO" (escribir uno en la recreativa)
  Ok,                           // "OK" (igual en los dos)
  Repetido,                     // "REPETIDO" (otro jugador ya se llama así)
  // FORMATO › MODO (paso 65): el rótulo (Montserrat 32) y, si la config no es la de ningún
  // modo, su valor (Montserrat 24, como el nombre de un modo).
  Modo,                         // "MODO"
  Personalizado,                // "PERSONALIZADO"
  // Valores de VISTA (Montserrat 40), en el orden de Disposicion.
  DisposicionFrente,
  DisposicionLista,
  DisposicionFoco,
  DisposicionMesa,              // Disposicion::Alrededor
  DisposicionDosYDos,           // Disposicion::DosYDos (paso 51)
  DisposicionSolo,              // Disposicion::Solo (paso 85.2)
  // Nombres de los colores (valor de COLOR de cada jugador, Montserrat 40), en el orden de
  // Tema::paleta.
  ColorAzul,
  ColorRosa,
  ColorTurquesa,
  ColorVioleta,
  ColorPlata,
  ColorArena,
  ColorLima,
  ColorFucsia,
  // DISPOSITIVO (rótulos).
  Brillo,
  Atenuar,
  Apagar,
  Vibracion,   // "VIBRACIÓN" / "VIBRATION" (paso 82.1)
  Bateria,
  Idioma,
  Version,                      // "VERSIÓN" (paso 60.1)
  // Las dos líneas de VERSIÓN (paso 60.1, Montserrat 24): "ORBE 0.60.1" (VersionOrbe + " "
  // + ORBE_VERSION) y "MAGIC V2" (el nombre del juego + " " + VersionJuego + su versión).
  VersionOrbe,                  // "ORBE" (igual en los dos: es el nombre)
  VersionJuego,                 // "V"
  // Valores de ATENUAR y APAGAR (Montserrat 40): "NUNCA" y las unidades de "15 S" y
  // "2 MIN".
  Nunca,
  UnidadSegundos,               // "S"
  UnidadMinutos,                // "MIN"
  // SIN JUEGOS (paso 48.6): la placa no tiene ningún juego que valga. El rótulo
  // (Montserrat 32) y, debajo, dos líneas (Montserrat 24) que dicen dónde conseguir uno.
  SinJuegos,                    // "SIN JUEGOS"
  SinJuegosConecta,             // "CONÉCTALA EN"
  SinJuegosWeb,                 // "ORBE.DEIMIAN86.DEV" (igual en los dos)
  // Juegos (pasos 48.7 y 48.8), rótulos (Montserrat 32): la página de FORMATO que elige
  // el juego y la que sale al recibir uno por el USB. El nombre del juego va debajo, en
  // la Montserrat 24 (lo da su JSON, no esta tabla).
  Juego,                        // "JUEGO"
  Guardado,                     // "GUARDADO"
  // La pregunta de FORMATO › JUEGO (paso 53.2): su rótulo es Juego, con el nombre del
  // juego debajo (Montserrat 24, de su JSON); las respuestas CAMBIAR, BORRAR y VOLVER,
  // de valor (Montserrat 40), y el aviso de la partida en curso (Montserrat 14: solo
  // ASCII de 0x20 a 0x5F, sin tildes). Al confirmar el borrado, BorrarJuego es el rótulo
  // (Montserrat 32) y las respuestas, en forma de pregunta, ConfirmarNo y ConfirmarSi
  // (Montserrat 40: en inglés, sin "¿").
  Cambiar,                      // "CAMBIAR"
  BorrarJuego,                  // "BORRAR"
  Volver,                       // "VOLVER"
  AvisoPartida,                 // "SE PIERDE LA PARTIDA"
  ConfirmarNo,                  // "¿NO?"
  ConfirmarSi,                  // "¿SÍ?"
  // La espera mientras la placa reinicia con otro juego (tras CAMBIAR, o tras borrar el
  // activo): rótulo (Montserrat 32), con el nombre del juego con el que arranca debajo.
  Cambiando,                    // "CAMBIANDO"
  // El menú radial (paso 57): el nombre de los atajos en su centro (Montserrat 24, hasta
  // RADIAL_NOMBRE_MAX px). DADO es Texto::Dado.
  RadialAzar,                   // "AL AZAR" (la ruleta de QUIÉN EMPIEZA con los de la partida)
  RadialMenu,                   // "MENÚ" (la pausa)
  RadialPasar,                  // "PASAR" (paso 59: el turno, al siguiente)
  // El historial (paso 60): el rótulo de la pausa y del fin (Montserrat 32) y el título de su
  // pantalla (14); "87 CAMBIOS" (n + " " + Cambios, o CambioUno con 1) o SinCambios, el
  // subtítulo (24), también en TURNO ATRÁS ("A J2 · 3 CAMBIOS"); y el pie que dice un momento
  // qué enseña la columna de la izquierda (14).
  Historial,                    // "HISTORIAL"
  Cambios,                      // "CAMBIOS"
  CambioUno,                    // "CAMBIO"
  SinCambios,                   // "SIN CAMBIOS"
  HistorialTurno,               // "TURNO" (el pie: la columna dice "T7")
  HistorialTiempo,              // "TIEMPO" (el pie: la columna dice "12:04")
  // Las filas del historial que no son cambios (Montserrat 14: solo ASCII). Con un jugador:
  // el texto y "Jn", en el orden que dice texto_jugador_delante() ("TURNO DE J3", "P3 TURN").
  FilaTurno,                    // "TURNO DE" (un PASAR)
  FilaEmpieza,                  // "EMPIEZA"
  FilaFuera,                    // "FUERA" (también el resumen del fin: "FUERA T23")
  FilaVuelve,                   // "VUELVE"
  FilaGana,                     // "GANA" (también el resumen del fin)
  FilaReanuda,                  // "SE REANUDA"
  // El pie de la mini gráfica de RESULTADO (paso 60.9, Montserrat 14): el nombre del
  // contador principal + " " + uno de estos ("VIDAS POR TURNO").
  GraficaTurno,                 // "POR TURNO"
  GraficaTiempo,                // "EN EL TIEMPO"
  // Quién ataca sin atacante (Montserrat 20 o 14: solo ASCII).
  Nadie,                        // "NADIE" (también en el selector, paso 69.3)
  // El título del selector a pantalla completa (paso 69.3, ui/selector; Montserrat 24).
  QuienAtaca,                   // "¿QUIÉN ATACA?"
  // La píldora de la cabecera de LISTA (paso 69.4, Montserrat 20 o 14: solo ASCII): quién
  // ataca en un contador atribuible, el nombre o "Jn" + " " + Ataca ("ANA ATACA", "P3 ATTACKS").
  Ataca,                        // "ATACA"
  // El selector de un estado (paso 72.4, Montserrat 20 o 14): sin valor, como NADIE en una marca.
  Nada,                         // "NADA" / "NONE"
  // La pausa, CONTADORES (paso 72.6): su subtítulo (Montserrat 24); el rótulo es Contadores.
  EnEstaPartida,                // "EN ESTA PARTIDA" / "THIS GAME"
  // El rótulo del disco del centro de AL AZAR (paso 74.6, Montserrat 14: solo ASCII); en QUIÉN
  // EMPIEZA y en los turnos es FilaEmpieza ("EMPIEZA").
  SorteoLeToca,                 // "LE TOCA" / "PICKED"
  // BLUETOOTH (paso 77): el rótulo de la fila de DISPOSITIVO y de la pregunta de la placa
  // (Montserrat 32; es marca: igual en los dos idiomas); CONECTADA en la 14 (solo ASCII), el aviso
  // de la página cuando hay un ordenador aceptado; y la pregunta (ui/gestor_pantallas,
  // Pantalla::Conectar, rediseñada tras el paso 77: ya no es «¿CONECTAR?», dice qué hacer): el
  // subtítulo ("UN ORDENADOR" / "A COMPUTER"), "TOCA PARA" / "TAP TO", la acción en grande
  // ("CONECTAR" / "CONNECT", en la 32) y "MANTÉN: NO" / "HOLD: NO"; las tres pequeñas, en la 20
  // (lleva É; la 14 no). El nombre "ORBE-XXXX" no está aquí: lo da hw/ble en ASCII y vale en
  // cualquier fuente.
  Bluetooth,                    // "BLUETOOTH"
  BluetoothConectada,           // "CONECTADA" / "CONNECTED"
  ConectarSubtitulo,            // "UN ORDENADOR" / "A COMPUTER"
  ConectarToca,                 // "TOCA PARA" / "TAP TO"
  ConectarAccion,               // "CONECTAR" / "CONNECT"
  ConectarMantener,             // "MANTÉN: NO" / "HOLD: NO"
  // Scrolls (fases 4 y 5): HERRAMIENTAS › SCROLLS, sus páginas y DISPOSITIVO › IMPRESORA
  // (ui/pagina_scrolls y pagina_menu). Los rótulos, en la 32 (el nombre de un scroll o el motivo
  // de un fallo bajan a la 24, la 20 o la 14 si no caben: pagina_talla_que_cabe()); los
  // subtítulos y pies, en la 24; los avisos con "TOCA:", en la 14 (solo ASCII). "2 DE 3": la
  // copia + " " + CopiaDe + " " + las copias.
  Scrolls,                      // "SCROLLS" (igual en los dos: es el nombre)
  SinScrolls,                   // "SIN SCROLLS" / "NO SCROLLS" (subtítulo de HERRAMIENTAS)
  SinScrollsWeb,                // "CRÉALOS EN LA WEB" / "CREATE ON THE WEB" (su segunda línea)
  Copias,                       // "COPIAS" / "COPIES" (bajo el número, en la página del scroll)
  TocaImprimir,                 // "TOCA: IMPRIMIR" / "TAP: PRINT" (la 14)
  TocaEmpezar,                  // "TOCA: EMPEZAR" / "TAP: START" (la 14; paso 82.2, la última
                                // página de NUEVA PARTIDA)
  TocaSiguiente,                // "TOCA: SIGUIENTE" / "TAP: NEXT" (la 14; paso 84.4, las demás)
  Buscando,                     // "BUSCANDO" / "SEARCHING"
  Conectando,                   // "CONECTANDO" / "CONNECTING"
  Imprimiendo,                  // "IMPRIMIENDO" / "PRINTING"
  CopiaDe,                      // "DE" / "OF" (de "2 DE 3")
  MantenParar,                  // "MANTÉN: PARAR" / "HOLD: STOP" (la 24)
  TocaRepetir,                  // "TOCA: REPETIR" / "TAP: RETRY" (la 14)
  Impresora,                    // "IMPRESORA" / "PRINTER" (la fila de DISPOSITIVO)
  Ninguna,                      // "NINGUNA" / "NONE" (sin impresora recordada)
  TocaBuscar,                   // "TOCA: BUSCAR" / "TAP: SEARCH" (la 24)
  Campo,                        // "CAMPO" / "FIELD" (0.83.0: el pie de la página de un campo sin
                                // nombre, "CAMPO 1")
  // Los motivos de un fallo (FalloTrabajo, app/trabajo_impresion), en su orden y seguidos: el
  // rótulo de la página del fallo y el aviso de IMPRESORA (la 14: solo ASCII).
  FalloNoEncontrada,            // "NO LA ENCUENTRO" / "NOT FOUND"
  FalloSinPapel,                // "SIN PAPEL" / "NO PAPER"
  FalloCortada,                 // "SE HA CORTADO" / "DISCONNECTED"
  FalloSinSeguir,               // "NO RESPONDE" / "NOT RESPONDING"
  FalloDirecto,                 // "DIRECTO POR BLUETOOTH" / "LIVE OVER BLUETOOTH"
  FalloMemoria,                 // "SIN MEMORIA" / "OUT OF MEMORY"
  FalloIlegible,                // "ILEGIBLE" / "UNREADABLE"
  FalloWebConectada,            // "WEB CONECTADA" / "WEB CONNECTED"
};
constexpr int TEXTOS = static_cast<int>(Texto::FalloWebConectada) + 1;

// La excepción al "mismo orden" (paso 60): en las filas del historial con un jugador, si "Jn"
// va delante del texto en el idioma i ("P3 TURN", "J4 FUERA") o detrás ("TURNO DE J3",
// "GANA J1"). Con cualquier otro texto, false.
bool texto_jugador_delante(Texto t, Idioma i);

// El texto t en el idioma i. Un idioma desconocido (fuera de 0..IDIOMAS - 1) da el
// español, el de serie, como ajustes_normalizados(); un texto desconocido da "": así
// nunca se lee fuera de la tabla, y "" cabe en cualquier búfer y se pinta con cualquier
// fuente (no se ve, en vez de enseñar otro texto que no toca).
const char *texto(Texto t, Idioma i);

// El nombre de un idioma en ese mismo idioma (endónimo), el valor de IDIOMA: "ESPAÑOL" o
// "ENGLISH". Es el mismo en los dos idiomas: así se encuentra el propio aunque no se
// entienda el de la pantalla. Uno desconocido da el del de serie.
const char *idioma_nombre(Idioma i);
