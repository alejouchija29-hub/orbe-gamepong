// prueba_menu.cpp — Pruebas de ui/menu en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "app/partida.h"   // VIDAS_MAX
#include "ui/menu.h"
#include "ui/textos.h"

#include "juego_magic.h"
#include "comprobar.h"

// Los textos de ATENUAR y APAGAR, que se escriben en un búfer.
static const char *atenuar(int k, Idioma i) {
  static char t[MENU_ROTULO_TAM];
  fila_ajustes_atenuar_texto(k, i, t);
  return t;
}
static const char *apagar(int k, Idioma i) {
  static char t[MENU_ROTULO_TAM];
  fila_ajustes_apagar_texto(k, i, t);
  return t;
}

// El menú principal, con CONTINUAR (el más largo).
static const OpcionMenu s_principal[] = {
  OpcionMenu::Continuar,
  OpcionMenu::NuevaPartida,
  OpcionMenu::Herramientas,
  OpcionMenu::Formato,
  OpcionMenu::Dispositivo,
};
static constexpr int s_principal_n = sizeof s_principal / sizeof s_principal[0];

static void prueba_rotulos() {
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Continuar, ES), "CONTINUAR"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::NuevaPartida, ES), "NUEVA PARTIDA"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Herramientas, ES), "HERRAMIENTAS"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Formato, ES), "FORMATO"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Contadores, ES), "CONTADORES"));   // paso 72.6
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Dispositivo, ES), "DISPOSITIVO"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Seguir, ES), "SEGUIR"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Reiniciar, ES), "REINICIAR"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::SalirAlMenu, ES), "SALIR AL MENÚ"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Dado, ES), "DADO"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Moneda, ES), "MONEDA"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Sorteo, ES), "QUIÉN EMPIEZA"));   // paso 56
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Scrolls, ES), "SCROLLS"));   // Scrolls, fases 4 y 5
  // La pausa y el fin de la partida (paso 26). Resultado no tiene rótulo propio: lo pone
  // pagina_fin() ("JUGADOR n" o "EMPATE").
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Descartar, ES), "DESCARTAR"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Resultado, ES), ""));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Terminar, ES), "TERMINAR"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Corregir, ES), "CORREGIR"));

  // En inglés (paso 34), de la misma tabla (ui/textos).
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Continuar, EN), "CONTINUE"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::NuevaPartida, EN), "NEW GAME"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Herramientas, EN), "TOOLS"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Formato, EN), "FORMAT"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Dispositivo, EN), "DEVICE"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Seguir, EN), "RESUME"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Reiniciar, EN), "RESTART"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::SalirAlMenu, EN), "EXIT TO MENU"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Dado, EN), "DICE"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Moneda, EN), "COIN"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Sorteo, EN), "WHO STARTS"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Scrolls, EN), "SCROLLS"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Descartar, EN), "DISCARD"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Resultado, EN), ""));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Terminar, EN), "FINISH"));
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Corregir, EN), "CORRECT"));
  // Un idioma desconocido da el de serie (ui/textos); una opción desconocida, "".
  COMPROBAR(igual(menu_rotulo(OpcionMenu::Seguir, static_cast<Idioma>(IDIOMAS)), "SEGUIR"));
  COMPROBAR(igual(menu_rotulo(static_cast<OpcionMenu>(99), EN), ""));

  // Todos caben enteros en un rótulo de PaginaMenu (con su '\0'), en los dos idiomas.
  for (Idioma idioma : IDIOMAS_TODOS) {
    for (int i = static_cast<int>(OpcionMenu::Continuar);
         i <= static_cast<int>(OpcionMenu::Scrolls); i++) {
      COMPROBAR(std::strlen(menu_rotulo(static_cast<OpcionMenu>(i), idioma)) < MENU_ROTULO_TAM);
    }
  }
  COMPROBAR(s_principal_n == 5);
  COMPROBAR(s_principal_n <= MENU_OPCIONES_MAX);
}

// FORMATO: la config de la partida, una fila por FilaFormato, en su orden.
static void prueba_formato() {
  char serie[MENU_LINEA_TAM];   // las líneas del Serial
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Jugadores, ES), "JUGADORES"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Vidas, ES), "VIDAS"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Veneno, ES), "VENENO"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Comandante, ES), "COMANDANTE"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Vista, ES), "VISTA"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::GrupoJugadores, ES), "JUGADORES"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Contadores, ES), "CONTADORES"));
  const FilaFormato fuera_es = config_fila(juego_magic(), MAGIC_FORMATO_FILAS);
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), fuera_es, ES), ""));
  COMPROBAR(MAGIC_FORMATO_FILAS == 5);   // con TURNOS (59), sin COLORES (62), con MODO (65)
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Turnos, ES), "TURNOS"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Turnos, EN), "TURNS"));
  COMPROBAR(MAGIC_FORMATO_FILAS == config_filas(juego_magic()));
  COMPROBAR(MAGIC_FORMATO_FILAS <= MENU_OPCIONES_MAX);

  const ConfigPartida cmdr = magic_commander();
  char texto[MENU_ROTULO_TAM];
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Jugadores, ES, texto);
  COMPROBAR(igual(texto, "4"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Vidas, ES, texto);
  COMPROBAR(igual(texto, "40"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Veneno, ES, texto);
  COMPROBAR(igual(texto, "SÍ"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Comandante, ES, texto);
  COMPROBAR(igual(texto, "SÍ"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Vista, ES, texto);
  COMPROBAR(igual(texto, "FRENTE"));   // la de serie
  fila_formato_valor(juego_magic(), cmdr, config_fila(juego_magic(), MAGIC_FORMATO_FILAS), ES,
                     texto);
  COMPROBAR(igual(texto, ""));   // fuera de rango: sin valor

  // Las líneas del Serial: "NOMBRE: VALOR".
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Jugadores, serie);
  COMPROBAR(igual(serie, "JUGADORES: 4"));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Vidas, serie);
  COMPROBAR(igual(serie, "VIDAS: 40"));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Veneno, serie);
  COMPROBAR(igual(serie, "VENENO: SÍ"));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Comandante, serie);
  COMPROBAR(igual(serie, "COMANDANTE: SÍ"));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Vista, serie);
  COMPROBAR(igual(serie, "VISTA: FRENTE"));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Turnos, serie);
  COMPROBAR(igual(serie, "TURNOS: NO"));
  // MODO (paso 65): el nombre del modo que coincide, en el idioma del juego, o PERSONALIZADO.
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Modo, ES), "MODO"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Modo, EN), "MODE"));
  // El modo COMMANDER de verdad (con el impuesto, paso 65; magic_commander() es la de antes).
  const ConfigPartida modo_cmdr = config_commander(juego_magic());
  fila_formato_valor(juego_magic(), modo_cmdr, FilaMagic::Modo, ES, texto);
  COMPROBAR(igual(texto, "COMMANDER"));
  fila_formato_valor(juego_magic(), magic_estandar(), FilaMagic::Modo, EN, texto);
  COMPROBAR(igual(texto, "ESTANDAR"));   // el del juego, aunque la placa vaya en inglés
  ConfigPartida treinta = cmdr;
  treinta.ajustes[MAGIC_VIDAS] = 30;
  fila_formato_valor(juego_magic(), treinta, FilaMagic::Modo, ES, texto);
  COMPROBAR(igual(texto, "PERSONALIZADO"));
  fila_formato_valor(juego_magic(), treinta, FilaMagic::Modo, EN, texto);
  COMPROBAR(igual(texto, "CUSTOM"));
  fila_formato_linea(juego_magic(), modo_cmdr, FilaMagic::Modo, serie);
  COMPROBAR(igual(serie, "MODO: COMMANDER"));
  // JUGADORES (el grupo, paso 62; antes COLORES) no tiene valor de texto (su página pinta los
  // círculos): la línea es su nombre.
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::GrupoJugadores, ES, texto);
  COMPROBAR(igual(texto, ""));
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::GrupoJugadores, serie);
  COMPROBAR(igual(serie, "JUGADORES"));

  // El nombre de cada color de la paleta, en su orden; uno fuera de rango se acota.
  {
    const char *const nombres[] = {"AZUL",  "ROSA",  "TURQUESA", "VIOLETA",
                                   "PLATA", "ARENA", "LIMA",     "FUCSIA"};
    static_assert(sizeof nombres / sizeof nombres[0] == CONFIG_COLORES, "uno por color");
    for (int i = 0; i < CONFIG_COLORES; i++) COMPROBAR(igual(color_nombre(i, ES), nombres[i]));
    COMPROBAR(igual(color_nombre(-1, ES), "AZUL"));
    COMPROBAR(igual(color_nombre(CONFIG_COLORES, ES), "FUCSIA"));
    COMPROBAR(igual(color_nombre(1000, ES), "FUCSIA"));
    // Todos distintos y caben en el valor de una página (y en MENU_ROTULO_TAM).
    for (int i = 0; i < CONFIG_COLORES; i++) {
      COMPROBAR(std::strlen(color_nombre(i, ES)) < MENU_ROTULO_TAM);
      for (int k = 0; k < i; k++) COMPROBAR(!igual(color_nombre(i, ES), color_nombre(k, ES)));
    }
  }

  // VISTA: un nombre por disposición, en su orden; una desconocida se acota.
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Frente, ES), "FRENTE"));
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Uno, ES), "FOCO"));   // reservada (paso 72)
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Lista, ES), "LISTA"));
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Foco, ES), "FOCO"));
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Alrededor, ES), "MESA"));
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::DosYDos, ES), "DOS Y DOS"));
  COMPROBAR(igual(fila_formato_vista_texto(Disposicion::Solo, ES), "SOLO"));   // paso 85.2
  COMPROBAR(igual(fila_formato_vista_texto(static_cast<Disposicion>(DISPOSICIONES), ES), "DOS Y DOS"));
  ConfigPartida alrededor = cmdr;
  alrededor.disposicion = Disposicion::Alrededor;
  fila_formato_valor(juego_magic(), alrededor, FilaMagic::Vista, ES, texto);
  COMPROBAR(igual(texto, "MESA"));
  fila_formato_linea(juego_magic(), alrededor, FilaMagic::Vista, serie);
  COMPROBAR(igual(serie, "VISTA: MESA"));
  ConfigPartida uno = cmdr;
  uno.disposicion = Disposicion::Uno;
  fila_formato_valor(juego_magic(), uno, FilaMagic::Vista, ES, texto);
  COMPROBAR(igual(texto, "FOCO"));   // UNO, reservada (paso 72), se ve como FOCO
  fila_formato_linea(juego_magic(), uno, FilaMagic::Vista, serie);
  COMPROBAR(igual(serie, "VISTA: FOCO"));

  // Los más largos caben enteros, sin recortar: "COMANDANTE: NO" y "VIDAS: 999".
  ConfigPartida c = cmdr;
  c.ajustes[MAGIC_COMANDANTE] = false;
  c.ajustes[MAGIC_VENENO] = false;
  c.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  fila_formato_linea(juego_magic(), c, FilaMagic::Comandante, serie);
  COMPROBAR(igual(serie, "COMANDANTE: NO"));
  COMPROBAR(std::strlen(serie) < MENU_ROTULO_TAM);   // 15 bytes con el '\0'
  fila_formato_linea(juego_magic(), c, FilaMagic::Vidas, serie);
  COMPROBAR(igual(serie, "VIDAS: 999"));
  fila_formato_linea(juego_magic(), c, FilaMagic::Veneno, serie);
  COMPROBAR(igual(serie, "VENENO: NO"));
  fila_formato_valor(juego_magic(), c, FilaMagic::Vidas, ES, texto);
  COMPROBAR(igual(texto, "999"));
  fila_formato_valor(juego_magic(), c, FilaMagic::Comandante, ES, texto);
  COMPROBAR(igual(texto, "NO"));

  // Siguen a la config: Estándar (2 jugadores, 20 vidas, sin comandante).
  fila_formato_linea(juego_magic(), magic_estandar(), FilaMagic::Jugadores, serie);
  COMPROBAR(igual(serie, "JUGADORES: 2"));
  fila_formato_linea(juego_magic(), magic_estandar(), FilaMagic::Vidas, serie);
  COMPROBAR(igual(serie, "VIDAS: 20"));
  fila_formato_linea(juego_magic(), magic_estandar(), FilaMagic::Comandante, serie);
  COMPROBAR(igual(serie, "COMANDANTE: NO"));

  // En inglés (paso 34): rótulos, valores, colores y disposiciones; los números, igual. Los
  // de los contadores son los del juego (paso 63): con el Magic en inglés, "LIFE"; con el
  // español, "VIDAS" también con la placa en inglés.
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Jugadores, EN), "PLAYERS"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic_en(), FilaMagic::Vidas, EN), "LIFE"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic_en(), FilaMagic::Veneno, EN), "POISON"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic_en(), FilaMagic::Comandante, EN), "COMMANDER"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Vidas, EN), "VIDAS"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic_en(), FilaMagic::Vidas, ES), "LIFE"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Vista, EN), "LAYOUT"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::GrupoJugadores, EN), "PLAYERS"));
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), FilaMagic::Contadores, EN), "COUNTERS"));
  const FilaFormato fuera_en = config_fila(juego_magic(), MAGIC_FORMATO_FILAS);
  COMPROBAR(igual(fila_formato_rotulo(juego_magic(), fuera_en, EN), ""));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Vidas, EN, texto);
  COMPROBAR(igual(texto, "40"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Veneno, EN, texto);
  COMPROBAR(igual(texto, "YES"));
  fila_formato_valor(juego_magic(), c, FilaMagic::Comandante, EN, texto);
  COMPROBAR(igual(texto, "NO"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::Vista, EN, texto);
  COMPROBAR(igual(texto, "SPLIT"));
  fila_formato_valor(juego_magic(), cmdr, FilaMagic::GrupoJugadores, EN, texto);
  COMPROBAR(igual(texto, ""));
  {
    const char *const nombres[] = {"SPLIT", "FOCUS" /* UNO, reservada */, "LIST", "FOCUS",
                                   "TABLE", "2 BY 2", "SOLO"};
    static_assert(sizeof nombres / sizeof nombres[0] == DISPOSICIONES, "una por disposición");
    for (int d = 0; d < DISPOSICIONES; d++) {
      COMPROBAR(igual(fila_formato_vista_texto(static_cast<Disposicion>(d), EN), nombres[d]));
    }
    COMPROBAR(igual(fila_formato_vista_texto(static_cast<Disposicion>(99), EN), "2 BY 2"));
  }
  {
    const char *const nombres[] = {"BLUE",   "PINK", "TURQUOISE", "VIOLET",
                                   "SILVER", "SAND", "LIME",      "FUCHSIA"};
    static_assert(sizeof nombres / sizeof nombres[0] == CONFIG_COLORES, "uno por color");
    for (int i = 0; i < CONFIG_COLORES; i++) {
      COMPROBAR(igual(color_nombre(i, EN), nombres[i]));
      for (int k = 0; k < i; k++) COMPROBAR(!igual(color_nombre(i, EN), color_nombre(k, EN)));
    }
    COMPROBAR(igual(color_nombre(-1, EN), "BLUE"));
    COMPROBAR(igual(color_nombre(1000, EN), "FUCHSIA"));
  }
  // Las líneas del Serial no tienen idioma: siempre en español.
  fila_formato_linea(juego_magic(), cmdr, FilaMagic::Vista, serie);
  COMPROBAR(igual(serie, "VISTA: FRENTE"));
}

// DISPOSITIVO: una fila por AjustePantalla, en su orden.
static void prueba_ajustes() {
  char serie[MENU_LINEA_TAM];   // las líneas del Serial
  COMPROBAR(AJUSTES_FILAS == 9);   // paso 77: con BLUETOOTH; Scrolls: con IMPRESORA; 82.1: VIBRACIÓN
  COMPROBAR(AJUSTES_FILAS <= MENU_OPCIONES_MAX);
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Brillo, ES), "BRILLO"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Atenuar, ES), "ATENUAR"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Apagar, ES), "APAGAR"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Bateria, ES), "BATERÍA"));

  const AjustesPantalla defecto;   // brillo 4, 30 S, 2 MIN, SÍ
  char texto[MENU_ROTULO_TAM];
  fila_ajustes_valor(defecto, AjustePantalla::Brillo, ES, texto);
  COMPROBAR(igual(texto, "4"));
  fila_ajustes_valor(defecto, AjustePantalla::Atenuar, ES, texto);
  COMPROBAR(igual(texto, "30 S"));
  fila_ajustes_valor(defecto, AjustePantalla::Apagar, ES, texto);
  COMPROBAR(igual(texto, "2 MIN"));
  fila_ajustes_valor(defecto, AjustePantalla::Bateria, ES, texto);
  COMPROBAR(igual(texto, "SÍ"));

  fila_ajustes_linea(defecto, AjustePantalla::Brillo, serie);
  COMPROBAR(igual(serie, "BRILLO: 4"));
  AjustesPantalla a;
  a.brillo = AJUSTES_BRILLO_MAX;
  fila_ajustes_linea(a, AjustePantalla::Brillo, serie);
  COMPROBAR(igual(serie, "BRILLO: 5"));
  a.brillo = AJUSTES_BRILLO_MIN;
  fila_ajustes_valor(a, AjustePantalla::Brillo, ES, texto);
  COMPROBAR(igual(texto, "1"));

  // En inglés (paso 34).
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Brillo, EN), "BRIGHTNESS"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Atenuar, EN), "DIM"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Apagar, EN), "SLEEP"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Bateria, EN), "BATTERY"));
  COMPROBAR(igual(fila_ajustes_rotulo(static_cast<AjustePantalla>(AJUSTES_FILAS), EN), ""));
  fila_ajustes_valor(defecto, AjustePantalla::Brillo, EN, texto);
  COMPROBAR(igual(texto, "4"));
  fila_ajustes_valor(defecto, AjustePantalla::Atenuar, EN, texto);
  COMPROBAR(igual(texto, "30 S"));
  fila_ajustes_valor(defecto, AjustePantalla::Apagar, EN, texto);
  COMPROBAR(igual(texto, "2 MIN"));
  fila_ajustes_valor(defecto, AjustePantalla::Bateria, EN, texto);
  COMPROBAR(igual(texto, "YES"));
  // La línea del Serial, en español aunque se pida la página en inglés.
  fila_ajustes_linea(defecto, AjustePantalla::Bateria, serie);
  COMPROBAR(igual(serie, "BATERÍA: SÍ"));

  // VERSIÓN (paso 60.1), la última: no es un ajuste, sin valor; su
  // línea del Serial, solo el nombre.
  COMPROBAR(static_cast<int>(AjustePantalla::Version) == AJUSTES_FILAS - 1);
  COMPROBAR(AJUSTES_FILAS == 9);
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Version, ES), "VERSIÓN"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Version, EN), "VERSION"));
  fila_ajustes_valor(defecto, AjustePantalla::Version, ES, texto);
  COMPROBAR(igual(texto, ""));
  fila_ajustes_valor(defecto, AjustePantalla::Version, EN, texto);
  COMPROBAR(igual(texto, ""));
  fila_ajustes_linea(defecto, AjustePantalla::Version, serie);
  COMPROBAR(igual(serie, "VERSIÓN"));

  // IMPRESORA (Scrolls, fases 4 y 5), la penúltima: tampoco es un ajuste, sin valor; su línea del
  // Serial, solo el nombre (la impresora la dice su página, pagina_impresora()).
  COMPROBAR(static_cast<int>(AjustePantalla::Impresora) == AJUSTES_FILAS - 2);
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Impresora, ES), "IMPRESORA"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Impresora, EN), "PRINTER"));
  fila_ajustes_valor(defecto, AjustePantalla::Impresora, ES, texto);
  COMPROBAR(igual(texto, ""));
  fila_ajustes_linea(defecto, AjustePantalla::Impresora, serie);
  COMPROBAR(igual(serie, "IMPRESORA"));
}

// BLUETOOTH (paso 77): la antepenúltima fila de DISPOSITIVO (detrás, IMPRESORA y VERSIÓN), SÍ o NO, de serie NO.
static void prueba_bluetooth() {
  char texto[MENU_ROTULO_TAM];
  char serie[MENU_LINEA_TAM];
  COMPROBAR(static_cast<int>(AjustePantalla::Bluetooth) == AJUSTES_FILAS - 3);
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Bluetooth, ES), "BLUETOOTH"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Bluetooth, EN), "BLUETOOTH"));
  AjustesPantalla a;
  fila_ajustes_valor(a, AjustePantalla::Bluetooth, ES, texto);
  COMPROBAR(igual(texto, "NO"));
  fila_ajustes_linea(a, AjustePantalla::Bluetooth, serie);
  COMPROBAR(igual(serie, "BLUETOOTH: NO"));
  a.bluetooth = true;
  fila_ajustes_valor(a, AjustePantalla::Bluetooth, ES, texto);
  COMPROBAR(igual(texto, "SÍ"));
  fila_ajustes_valor(a, AjustePantalla::Bluetooth, EN, texto);
  COMPROBAR(igual(texto, "YES"));
  fila_ajustes_linea(a, AjustePantalla::Bluetooth, serie);
  COMPROBAR(igual(serie, "BLUETOOTH: SÍ"));
}

// VIBRACIÓN (paso 82.1): la cuarta fila de DISPOSITIVO, tras APAGAR y antes de BATERÍA (así sigue
// antes de BLUETOOTH, y la cuenta que salta BLUETOOTH e IMPRESORA sin BLE no cambia). SÍ o NO, de
// serie SÍ. Sus bytes caben en los dos idiomas (lo que mide en píxeles, prueba_textos y
// prueba_pagina_menu).
static void prueba_vibracion() {
  char texto[MENU_ROTULO_TAM];
  char serie[MENU_LINEA_TAM];
  COMPROBAR(static_cast<int>(AjustePantalla::Vibracion) == static_cast<int>(AjustePantalla::Apagar) + 1);
  COMPROBAR(static_cast<int>(AjustePantalla::Bateria) == static_cast<int>(AjustePantalla::Vibracion) + 1);
  COMPROBAR(static_cast<int>(AjustePantalla::Vibracion) < static_cast<int>(AjustePantalla::Bluetooth));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Vibracion, ES), "VIBRACIÓN"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Vibracion, EN), "VIBRATION"));
  for (Idioma i : IDIOMAS_TODOS) {
    COMPROBAR(std::strlen(fila_ajustes_rotulo(AjustePantalla::Vibracion, i)) < MENU_ROTULO_TAM);
  }
  AjustesPantalla a;   // de serie, SÍ
  COMPROBAR(a.vibracion);
  fila_ajustes_valor(a, AjustePantalla::Vibracion, ES, texto);
  COMPROBAR(igual(texto, "SÍ"));
  fila_ajustes_valor(a, AjustePantalla::Vibracion, EN, texto);
  COMPROBAR(igual(texto, "YES"));
  fila_ajustes_linea(a, AjustePantalla::Vibracion, serie);
  COMPROBAR(igual(serie, "VIBRACIÓN: SÍ"));
  a.vibracion = false;
  fila_ajustes_valor(a, AjustePantalla::Vibracion, ES, texto);
  COMPROBAR(igual(texto, "NO"));
  fila_ajustes_valor(a, AjustePantalla::Vibracion, EN, texto);
  COMPROBAR(igual(texto, "NO"));
  fila_ajustes_linea(a, AjustePantalla::Vibracion, serie);
  COMPROBAR(igual(serie, "VIBRACIÓN: NO"));
}

// IDIOMA (paso 34): la cuarta por el final de DISPOSITIVO (detrás, BLUETOOTH, IMPRESORA y VERSIÓN). Su valor es el nombre del idioma en
// ese mismo idioma, igual con la pantalla en cualquiera.
static void prueba_idioma() {
  char texto[MENU_ROTULO_TAM];
  char serie[MENU_LINEA_TAM];
  COMPROBAR(static_cast<int>(AjustePantalla::Idioma) == AJUSTES_FILAS - 4);   // y BLUETOOTH detrás
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Idioma, ES), "IDIOMA"));
  COMPROBAR(igual(fila_ajustes_rotulo(AjustePantalla::Idioma, EN), "LANGUAGE"));
  AjustesPantalla a;   // español de serie
  for (Idioma pantalla : IDIOMAS_TODOS) {
    a.idioma = Idioma::Es;
    fila_ajustes_valor(a, AjustePantalla::Idioma, pantalla, texto);
    COMPROBAR(igual(texto, "ESPAÑOL"));
    a.idioma = Idioma::En;
    fila_ajustes_valor(a, AjustePantalla::Idioma, pantalla, texto);
    COMPROBAR(igual(texto, "ENGLISH"));
  }
  // Uno desconocido: el de serie.
  a.idioma = static_cast<Idioma>(IDIOMAS);
  fila_ajustes_valor(a, AjustePantalla::Idioma, EN, texto);
  COMPROBAR(igual(texto, "ESPAÑOL"));
  // Las líneas del Serial, enteras.
  a.idioma = Idioma::En;
  fila_ajustes_linea(a, AjustePantalla::Idioma, serie);
  COMPROBAR(igual(serie, "IDIOMA: ENGLISH"));
  a.idioma = Idioma::Es;
  fila_ajustes_linea(a, AjustePantalla::Idioma, serie);
  COMPROBAR(igual(serie, "IDIOMA: ESPAÑOL"));
}

// Lo que dice un texto de tiempo en milisegundos: "15 S" son 15000, "2 MIN" 120000 y
// "NUNCA" o "NEVER" 0 (como en TiemposInactividad). -1 si no se entiende.
static long s_ms_de_texto(const char *texto) {
  if (igual(texto, "NUNCA") || igual(texto, "NEVER")) return 0;
  int n = 0;
  char unidad[4] = "";
  if (std::sscanf(texto, "%d %3s", &n, unidad) != 2) return -1;
  if (igual(unidad, "S")) return n * 1000L;
  if (igual(unidad, "MIN")) return n * 60000L;
  return -1;
}

// ATENUAR y APAGAR en DISPOSITIVO: los textos de sus opciones y sus filas.
static void prueba_tiempos() {
  char serie[MENU_LINEA_TAM];   // las líneas del Serial
  // Cada texto dice lo mismo que los milisegundos de su opción (ajustes_*_ms): si un día
  // se cambia una tabla y no la otra, falla aquí. Y caben en un rótulo con su fila.
  AjustesPantalla a;
  for (Idioma idioma : IDIOMAS_TODOS) {
    for (int i = 0; i < AJUSTES_ATENUAR_OPCIONES; i++) {
      COMPROBAR(s_ms_de_texto(atenuar(i, idioma)) == (long)ajustes_atenuar_ms(i));
    }
    for (int i = 0; i < AJUSTES_APAGAR_OPCIONES; i++) {
      COMPROBAR(s_ms_de_texto(apagar(i, idioma)) == (long)ajustes_apagar_ms(i));
    }
  }
  for (int i = 0; i < AJUSTES_ATENUAR_OPCIONES; i++) {
    a.atenuar = i;
    fila_ajustes_linea(a, AjustePantalla::Atenuar, serie);
    COMPROBAR(std::strlen("ATENUAR: ") + std::strlen(atenuar(i, ES)) ==
              std::strlen(serie));   // entero, sin recortar
  }
  for (int i = 0; i < AJUSTES_APAGAR_OPCIONES; i++) {
    a.apagar = i;
    fila_ajustes_linea(a, AjustePantalla::Apagar, serie);
    COMPROBAR(std::strlen("APAGAR: ") + std::strlen(apagar(i, ES)) ==
              std::strlen(serie));
  }

  // Los textos, uno a uno, y los índices fuera de rango se acotan.
  COMPROBAR(igual(atenuar(0, ES), "15 S"));
  COMPROBAR(igual(atenuar(1, ES), "30 S"));
  COMPROBAR(igual(atenuar(2, ES), "1 MIN"));
  COMPROBAR(igual(atenuar(3, ES), "NUNCA"));
  COMPROBAR(igual(atenuar(-5, ES), "15 S"));
  COMPROBAR(igual(atenuar(99, ES), "NUNCA"));
  COMPROBAR(igual(apagar(0, ES), "1 MIN"));
  COMPROBAR(igual(apagar(1, ES), "2 MIN"));
  COMPROBAR(igual(apagar(2, ES), "5 MIN"));
  COMPROBAR(igual(apagar(3, ES), "10 MIN"));
  COMPROBAR(igual(apagar(4, ES), "NUNCA"));
  COMPROBAR(igual(apagar(-1, ES), "1 MIN"));
  COMPROBAR(igual(apagar(5, ES), "NUNCA"));
  // En inglés, solo cambia "NUNCA": las unidades son las mismas (ui/textos).
  COMPROBAR(igual(atenuar(0, EN), "15 S"));
  COMPROBAR(igual(atenuar(2, EN), "1 MIN"));
  COMPROBAR(igual(atenuar(3, EN), "NEVER"));
  COMPROBAR(igual(apagar(3, EN), "10 MIN"));
  COMPROBAR(igual(apagar(4, EN), "NEVER"));

  // Por defecto (30 S y 2 MIN), en una línea.
  const AjustesPantalla defecto;
  fila_ajustes_linea(defecto, AjustePantalla::Atenuar, serie);
  COMPROBAR(igual(serie, "ATENUAR: 30 S"));
  fila_ajustes_linea(defecto, AjustePantalla::Apagar, serie);
  COMPROBAR(igual(serie, "APAGAR: 2 MIN"));

  // Los más largos caben enteros: "ATENUAR: NUNCA" son 15 bytes con el '\0'.
  a = defecto;
  a.atenuar = AJUSTES_ATENUAR_OPCIONES - 1;
  a.apagar = AJUSTES_APAGAR_OPCIONES - 1;
  fila_ajustes_linea(a, AjustePantalla::Atenuar, serie);
  COMPROBAR(igual(serie, "ATENUAR: NUNCA"));
  COMPROBAR(std::strlen(serie) + 1 == 15);
  COMPROBAR(std::strlen(serie) < MENU_ROTULO_TAM);
  fila_ajustes_linea(a, AjustePantalla::Apagar, serie);
  COMPROBAR(igual(serie, "APAGAR: NUNCA"));
  a.apagar = 3;
  fila_ajustes_linea(a, AjustePantalla::Apagar, serie);
  COMPROBAR(igual(serie, "APAGAR: 10 MIN"));

  // Valores sueltos, para las páginas: en los extremos de sus listas.
  char texto[MENU_ROTULO_TAM];
  a = defecto;
  a.atenuar = 0;
  fila_ajustes_valor(a, AjustePantalla::Atenuar, ES, texto);
  COMPROBAR(igual(texto, "15 S"));
  a.atenuar = AJUSTES_ATENUAR_OPCIONES - 1;
  fila_ajustes_valor(a, AjustePantalla::Atenuar, ES, texto);
  COMPROBAR(igual(texto, "NUNCA"));
  a.apagar = 0;
  fila_ajustes_valor(a, AjustePantalla::Apagar, ES, texto);
  COMPROBAR(igual(texto, "1 MIN"));
  a.apagar = 3;
  fila_ajustes_valor(a, AjustePantalla::Apagar, ES, texto);
  COMPROBAR(igual(texto, "10 MIN"));
  a.apagar = AJUSTES_APAGAR_OPCIONES - 1;
  fila_ajustes_valor(a, AjustePantalla::Apagar, ES, texto);
  COMPROBAR(igual(texto, "NUNCA"));
}

// BATERÍA en DISPOSITIVO: la última fila, un sí/no.
static void prueba_bateria() {
  char serie[MENU_LINEA_TAM];   // las líneas del Serial
  AjustesPantalla a;   // SÍ por defecto
  char linea[MENU_ROTULO_TAM];
  fila_ajustes_linea(a, AjustePantalla::Bateria, serie);
  COMPROBAR(igual(serie, "BATERÍA: SÍ"));
  a.bateria_porcentaje = false;
  fila_ajustes_linea(a, AjustePantalla::Bateria, serie);
  COMPROBAR(igual(serie, "BATERÍA: NO"));
  COMPROBAR(std::strlen(serie) + 1 == 13);   // la Í ocupa 2 bytes
  fila_ajustes_valor(a, AjustePantalla::Bateria, ES, linea);
  COMPROBAR(igual(linea, "NO"));
}

// true si t es UTF-8 válido: un recorte de snprintf a mitad de una letra con tilde (2
// bytes) dejaría su primer byte suelto.
static bool s_utf8_valido(const char *t) {
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(t); *p != 0;) {
    int extra = 0;
    if (*p < 0x80) extra = 0;
    else if ((*p & 0xE0) == 0xC0) extra = 1;
    else if ((*p & 0xF0) == 0xE0) extra = 2;
    else if ((*p & 0xF8) == 0xF0) extra = 3;
    else return false;
    p++;
    for (int i = 0; i < extra; i++, p++) {
      if ((*p & 0xC0) != 0x80) return false;
    }
  }
  return true;
}

// Un texto de un búfer de n bytes cabe entero: con su '\0' no pasa de n y es UTF-8 válido.
// Con tildes (paso 33) cada letra acentuada ocupa 2 bytes.
static bool s_cabe_en(const char *t, size_t n) {
  return std::strlen(t) + 1 <= n && s_utf8_valido(t);
}

// La línea del Serial ("NOMBRE: VALOR", o solo el nombre) salió entera: es la que se
// esperaba, sin recortar.
// Todas las filas de FORMATO de Magic, también las de dentro de CONTADORES.
static const FilaFormato s_filas_todas[] = {
    FilaMagic::Jugadores, FilaMagic::Contadores, FilaMagic::Vidas,  FilaMagic::Veneno,
    FilaMagic::Comandante, FilaMagic::Vista,     FilaMagic::GrupoJugadores};

static bool s_linea_entera(const char *linea, const char *nombre, const char *valor) {
  char esperada[64];
  if (valor[0] == '\0') {
    std::snprintf(esperada, sizeof esperada, "%s", nombre);
  } else {
    std::snprintf(esperada, sizeof esperada, "%s: %s", nombre, valor);
  }
  return igual(linea, esperada) && s_cabe_en(linea, MENU_LINEA_TAM);
}

// Ningún texto de los menús se recorta en MENU_ROTULO_TAM, con todas las opciones, filas
// y valores (en los dos idiomas), ni las líneas del Serial (en español) en MENU_LINEA_TAM.
// Los rótulos más largos, "SALIR AL MENÚ" y "ATENUAR: NUNCA", ocupan 15 bytes con el
// '\0'; la línea más larga, "IDIOMA: ESPAÑOL", 17.
static void prueba_bytes() {
  char serie[MENU_LINEA_TAM];   // las líneas del Serial
  COMPROBAR(std::strlen(menu_rotulo(OpcionMenu::SalirAlMenu, ES)) + 1 == 15);
  COMPROBAR(std::strlen(texto(Texto::Si, ES)) + 1 == 4);
  char valor[MENU_ROTULO_TAM];
  // Rótulos y valores de las páginas, en los dos idiomas (paso 34). Un valor recortado
  // sería distinto del texto del que sale: se compara con él (o, en ATENUAR y APAGAR, se
  // lee de vuelta).
  for (Idioma idioma : IDIOMAS_TODOS) {
    for (int i = static_cast<int>(OpcionMenu::Continuar);
         i <= static_cast<int>(OpcionMenu::Corregir); i++) {
      COMPROBAR(s_cabe_en(menu_rotulo(static_cast<OpcionMenu>(i), idioma), MENU_ROTULO_TAM));
    }
    for (int k = 0; k < CONFIG_COLORES; k++) {
      COMPROBAR(s_cabe_en(color_nombre(k, idioma), MENU_ROTULO_TAM));
    }
    const char *si_no[] = {texto(Texto::No, idioma), texto(Texto::Si, idioma)};
    ConfigPartida c = magic_commander();
    for (bool si : {true, false}) {
      c.ajustes[MAGIC_VENENO] = si;
      c.ajustes[MAGIC_COMANDANTE] = si;
      c.ajustes[MAGIC_VIDAS] = si ? VIDAS_MAX : 1;
      for (int d = 0; d < DISPOSICIONES; d++) {
        c.disposicion = static_cast<Disposicion>(d);
        COMPROBAR(s_cabe_en(fila_formato_vista_texto(c.disposicion, idioma), MENU_ROTULO_TAM));
        for (const FilaFormato a : s_filas_todas) {
          COMPROBAR(s_cabe_en(fila_formato_rotulo(juego_magic(), a, idioma), MENU_ROTULO_TAM));
          fila_formato_valor(juego_magic(), c, a, idioma, valor);
          COMPROBAR(s_cabe_en(valor, MENU_ROTULO_TAM));
          if (a == FilaMagic::Veneno || a == FilaMagic::Comandante) {
            COMPROBAR(igual(valor, si_no[si]));
          } else if (a == FilaMagic::Vista) {
            COMPROBAR(igual(valor, fila_formato_vista_texto(c.disposicion, idioma)));
          }
        }
      }
    }
    AjustesPantalla a;
    for (int k = 0; k < 2 * IDIOMAS; k++) {
      const bool si = k % 2 == 0;
      a.bateria_porcentaje = si;
      a.vibracion = si;
      a.idioma = static_cast<Idioma>(k / 2);
      for (int at = 0; at < AJUSTES_ATENUAR_OPCIONES; at++) {
        a.atenuar = at;
        for (int ap = 0; ap < AJUSTES_APAGAR_OPCIONES; ap++) {
          a.apagar = ap;
          for (int f = 0; f < AJUSTES_FILAS; f++) {
            const AjustePantalla p = static_cast<AjustePantalla>(f);
            COMPROBAR(s_cabe_en(fila_ajustes_rotulo(p, idioma), MENU_ROTULO_TAM));
            fila_ajustes_valor(a, p, idioma, valor);
            COMPROBAR(s_cabe_en(valor, MENU_ROTULO_TAM));
            if (p == AjustePantalla::Atenuar) {
              COMPROBAR(s_ms_de_texto(valor) == (long)ajustes_atenuar_ms(at));
            } else if (p == AjustePantalla::Apagar) {
              COMPROBAR(s_ms_de_texto(valor) == (long)ajustes_apagar_ms(ap));
            } else if (p == AjustePantalla::Bateria || p == AjustePantalla::Vibracion) {
              COMPROBAR(igual(valor, si_no[si]));
            } else if (p == AjustePantalla::Idioma) {
              COMPROBAR(igual(valor, idioma_nombre(a.idioma)));
            }
          }
        }
      }
    }
  }
  // Las líneas del Serial, solo en español (no llevan idioma).
  ConfigPartida c = magic_commander();
  for (bool si : {true, false}) {
    c.ajustes[MAGIC_VENENO] = si;
    c.ajustes[MAGIC_COMANDANTE] = si;
    c.ajustes[MAGIC_VIDAS] = si ? VIDAS_MAX : 1;
    for (int d = 0; d < DISPOSICIONES; d++) {
      c.disposicion = static_cast<Disposicion>(d);
      for (const FilaFormato a : s_filas_todas) {
        if (a == FilaMagic::Contadores) continue;
        fila_formato_valor(juego_magic(), c, a, ES, valor);
        fila_formato_linea(juego_magic(), c, a, serie);
        COMPROBAR(s_linea_entera(serie, fila_formato_rotulo(juego_magic(), a, ES), valor));
      }
      char resumen[MENU_RESUMEN_TAM];
      fila_formato_contadores_resumen(juego_magic(), c, ES, resumen);
      COMPROBAR(s_cabe_en(resumen, MENU_RESUMEN_TAM));
      fila_formato_linea(juego_magic(), c, FilaMagic::Contadores, serie);
      COMPROBAR(s_linea_entera(serie, "CONTADORES", resumen));
    }
  }
  c.ajustes[MAGIC_COMANDANTE] = true;
  fila_formato_linea(juego_magic(), c, FilaMagic::Comandante, serie);
  COMPROBAR(std::strlen(serie) + 1 == 16);   // "COMANDANTE: SÍ"
  AjustesPantalla a;
  for (int k = 0; k < 2 * IDIOMAS; k++) {
    const bool si = k % 2 == 0;
    a.bateria_porcentaje = si;
    a.idioma = static_cast<Idioma>(k / 2);
    for (int at = 0; at < AJUSTES_ATENUAR_OPCIONES; at++) {
      a.atenuar = at;
      for (int ap = 0; ap < AJUSTES_APAGAR_OPCIONES; ap++) {
        a.apagar = ap;
        for (int f = 0; f < AJUSTES_FILAS; f++) {
          const AjustePantalla p = static_cast<AjustePantalla>(f);
          fila_ajustes_valor(a, p, ES, valor);
          fila_ajustes_linea(a, p, serie);
          COMPROBAR(s_linea_entera(serie, fila_ajustes_rotulo(p, ES), valor));
        }
      }
    }
  }
  // La más larga, "IDIOMA: ESPAÑOL" (la Ñ, 2 bytes): 17 con el '\0', entera en
  // MENU_LINEA_TAM (en MENU_ROTULO_TAM no cabría).
  a.idioma = Idioma::Es;
  fila_ajustes_linea(a, AjustePantalla::Idioma, serie);
  COMPROBAR(igual(serie, "IDIOMA: ESPAÑOL"));
  COMPROBAR(std::strlen(serie) + 1 == 17 && 17 > MENU_ROTULO_TAM);
  // Un recorte se ve: más largo que el búfer no cabe, ni uno cortado a mitad de la Ú.
  COMPROBAR(!s_cabe_en("SALIR AL MENÚ: SÍ", MENU_ROTULO_TAM));
  COMPROBAR(!s_utf8_valido("SALIR AL MEN\xC3"));
}

// El resumen de CONTADORES (paso 39), y que cabe con los CONTADORES_MAX.
static void prueba_contadores_resumen() {
  char r[MENU_RESUMEN_TAM];
  fila_formato_contadores_resumen(juego_magic(), magic_commander(), ES, r);
  COMPROBAR(igual(r, "40 / 2 ACTIVOS"));
  fila_formato_contadores_resumen(juego_magic(), magic_commander(), EN, r);
  COMPROBAR(igual(r, "40 / 2 ACTIVE"));
  ConfigPartida uno = magic_commander();
  uno.ajustes[MAGIC_VENENO] = 0;
  fila_formato_contadores_resumen(juego_magic(), uno, ES, r);
  COMPROBAR(igual(r, "40 / 1 ACTIVO"));
  fila_formato_contadores_resumen(juego_magic(), uno, EN, r);
  COMPROBAR(igual(r, "40 / 1 ACTIVE"));
  uno.ajustes[MAGIC_COMANDANTE] = 0;
  fila_formato_contadores_resumen(juego_magic(), uno, ES, r);
  COMPROBAR(igual(r, "40 / 0 ACTIVOS"));
  char v[MENU_ROTULO_TAM];
  fila_formato_valor(juego_magic(), magic_commander(), FilaMagic::Contadores, ES, v);
  COMPROBAR(igual(v, ""));   // no lleva valor: el resumen
  char serie[MENU_LINEA_TAM];
  fila_formato_linea(juego_magic(), magic_commander(), FilaMagic::Contadores, serie);
  COMPROBAR(igual(serie, "CONTADORES: 40 / 2 ACTIVOS"));
  // Con los CONTADORES_MAX, el más largo, en los dos idiomas: VIDAS y 5 activables.
  DefinicionJuego d = juego_magic();
  d.n_contadores = CONTADORES_MAX;
  ConfigPartida c = magic_commander();
  c.ajustes[MAGIC_VIDAS] = VIDAS_MAX;
  for (int k = 0; k < CONTADORES_MAX; k++) {
    if (k == MAGIC_VIDAS) continue;
    d.contadores[k] = juego_magic().contadores[MAGIC_VENENO];
    c.ajustes[k] = 1;
  }
  fila_formato_contadores_resumen(d, c, ES, r);
  COMPROBAR(igual(r, "999 / 5 ACTIVOS") && s_cabe_en(r, MENU_RESUMEN_TAM));
  fila_formato_contadores_resumen(d, c, EN, r);
  COMPROBAR(igual(r, "999 / 5 ACTIVE") && s_cabe_en(r, MENU_RESUMEN_TAM));
  fila_formato_linea(d, c, FilaMagic::Contadores, serie);
  COMPROBAR(igual(serie, "CONTADORES: 999 / 5 ACTIVOS") && s_cabe_en(serie, MENU_LINEA_TAM));
  // Sin activables, solo el principal; sin ajuste en el principal, solo los activos.
  d = juego_magic();
  d.n_contadores = 1;
  d.n_marcadores = 0;   // (paso 70.1: los de Magic son activables)
  fila_formato_contadores_resumen(d, c, ES, r);
  COMPROBAR(igual(r, "999"));
  d = juego_magic();
  d.contadores[MAGIC_VIDAS].ajuste = {};
  fila_formato_contadores_resumen(d, magic_commander(), ES, r);
  COMPROBAR(igual(r, "2 ACTIVOS"));
}

// Paso 70.1: los marcadores activables en CONTADORES, en el orden común, con su nombre y SÍ/NO,
// y en «N ACTIVOS».
static void prueba_marcadores_formato() {
  DefinicionJuego d = juego_magic();
  for (int m = 0; m < d.n_marcadores; m++) d.marcadores[m].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  d.marcadores[1].ajuste = {};   // la iniciativa, sin ajuste: no sale
  COMPROBAR(config_contadores(d) == 4 + 3);
  const FilaFormato monarca{TipoFilaFormato::Marcador, -1, 0};
  const FilaFormato dia{TipoFilaFormato::Marcador, -1, 2};
  COMPROBAR(config_contador_fila(d, 3) == FilaMagic::Comandante);
  COMPROBAR(config_contador_fila(d, 4) == monarca && config_contador_fila(d, 5) == dia);
  COMPROBAR(config_contador_fila(d, 7) == (FilaFormato{TipoFilaFormato::Contador, -1}));
  // Paso 72.6: las de la pausa, sin VIDAS (Inicio): los contadores Activable y los marcadores con
  // ajuste, en el mismo orden común (7 en Magic; la iniciativa, sin ajuste en esta copia, no sale).
  COMPROBAR(config_activables(juego_magic()) == 3 + 4);
  COMPROBAR(config_activables(d) == 3 + 3);
  COMPROBAR(config_activable_fila(juego_magic(), 0) == FilaMagic::Veneno);
  COMPROBAR(config_activable_fila(juego_magic(), 1) == FilaMagic::Impuesto);
  COMPROBAR(config_activable_fila(juego_magic(), 2) == FilaMagic::Comandante);
  COMPROBAR(config_activable_fila(juego_magic(), 3) == monarca);
  COMPROBAR(config_activable_fila(d, 3) == monarca && config_activable_fila(d, 4) == dia);
  COMPROBAR(config_activable_fila(d, 6) == (FilaFormato{TipoFilaFormato::Contador, -1}));
  COMPROBAR(config_activable_fila(d, -1) == (FilaFormato{TipoFilaFormato::Contador, -1}));
  // Con "order", el suyo: el monarca detrás de las vidas.
  DefinicionJuego o = d;
  const ElementoJuego orden[] = {{TipoElemento::Contador, MAGIC_VIDAS}, {TipoElemento::Marcador, 0},
                                 {TipoElemento::Contador, MAGIC_VENENO},
                                 {TipoElemento::Contador, MAGIC_IMPUESTO},
                                 {TipoElemento::Contador, MAGIC_COMANDANTE},
                                 {TipoElemento::Marcador, 1}, {TipoElemento::Marcador, 2},
                                 {TipoElemento::Marcador, 3}};
  for (const ElementoJuego &e : orden) o.orden[o.n_orden++] = e;
  COMPROBAR(config_contador_fila(o, 0) == FilaMagic::Vidas && config_contador_fila(o, 1) == monarca);
  COMPROBAR(config_contador_fila(o, 2) == FilaMagic::Veneno);
  COMPROBAR(config_activable_fila(o, 0) == monarca && config_activable_fila(o, 1) == FilaMagic::Veneno);
  // El rótulo, el valor y la línea del Serial.
  ConfigPartida c = magic_commander();
  char v[MENU_ROTULO_TAM];
  COMPROBAR(igual(fila_formato_rotulo(d, monarca, ES), "MONARCA"));
  fila_formato_valor(d, c, monarca, ES, v);
  COMPROBAR(igual(v, "NO"));
  COMPROBAR(config_sumar(d, c, monarca, 1) == ResultadoAjuste::Cambio && c.marcadores == 0x01);
  COMPROBAR(config_sumar(d, c, monarca, 1) == ResultadoAjuste::Tope);
  fila_formato_valor(d, c, monarca, EN, v);
  COMPROBAR(igual(v, "YES"));
  char serie[MENU_LINEA_TAM];
  fila_formato_linea(d, c, monarca, serie);
  COMPROBAR(igual(serie, "MONARCA: SÍ"));
  char r[MENU_RESUMEN_TAM];
  fila_formato_contadores_resumen(d, c, ES, r);
  COMPROBAR(igual(r, "40 / 3 ACTIVOS"));
  // Sin ajuste (la iniciativa), nada.
  const FilaFormato iniciativa{TipoFilaFormato::Marcador, -1, 1};
  COMPROBAR(config_sumar(d, c, iniciativa, 1) == ResultadoAjuste::SinCambio);
  fila_formato_valor(d, c, iniciativa, ES, v);
  COMPROBAR(igual(v, ""));
  // Un juego solo con marcadores activables: FORMATO lleva CONTADORES con ellos (o, con uno solo,
  // ese directamente).
  DefinicionJuego m = d;
  for (int k = 0; k < m.n_contadores; k++) m.contadores[k].ajuste = {};
  m.n_presets = 0;
  COMPROBAR(config_contadores(m) == 3 && config_fila(m, 1) == FilaMagic::Contadores);
  m.marcadores[2].ajuste = {};
  m.marcadores[3].ajuste = {};
  COMPROBAR(config_contadores(m) == 1 && config_fila(m, 1) == monarca);
}

int main() {
  prueba_marcadores_formato();
  prueba_contadores_resumen();
  prueba_rotulos();
  prueba_formato();
  prueba_ajustes();
  prueba_idioma();
  prueba_bluetooth();
  prueba_vibracion();
  prueba_tiempos();
  prueba_bateria();
  prueba_bytes();

  return comprobar_resumen("prueba_menu");
}
