// prueba_textos.cpp — Pruebas de ui/textos en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Comprueba la tabla de textos en los dos idiomas: ninguno vacío, UTF-8 válido, filas en
// su sitio (unas de control), que menu, pagina_menu, herramientas, formato_contador y
// pagina_mesa pintan los de la tabla en los dos idiomas (pasos 34.3 a 34.5), que cada
// texto y cada compuesto tiene sus glifos en la fuente con que se pinta y cabe en su
// ancho, y en su búfer con el '\0'. Al final imprime la tabla con los anchos.

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

#include "app/ajustes_pantalla.h"
#include "app/partida.h"
#include "ui/carrusel.h"
#include "ui/formato_contador.h"
#include "ui/herramientas.h"
#include "ui/menu.h"
#include "ui/navegacion.h"
#include "ui/pagina_menu.h"
#include "ui/pagina_mesa.h"
#include "ui/nombre_jugador.h"
#include "ui/radial.h"
#include "ui/selector.h"
#include "ui/textos.h"

#include "medida_fuente.h"
#include "juego_magic.h"
#include "comprobar.h"

static bool igual(const std::string &a, const char *b) { return a == b; }

static const char *tx(Texto t, Idioma i) { return texto(t, i); }
static Texto texto_n(int n) { return static_cast<Texto>(n); }

// --- Los compuestos, armados por piezas como en menu, pagina_menu, herramientas,
// formato_contador y pagina_mesa (textos.h) ---
static std::string cifra(int n) { return std::string(1, static_cast<char>('0' + n)); }
static std::string jn(int j, Idioma i) { return tx(Texto::PrefijoJugador, i) + cifra(j); }
// El Magic del idioma i (paso 63: un juego está en un idioma): los compuestos se miden con
// la placa en el idioma del juego, como se escriben (con la placa en el otro, lo mira
// prueba_juegos_publicados).
static const DefinicionJuego &magic_de(Idioma i) {
  return i == Idioma::En ? juego_magic_en() : juego_magic();
}
static std::string comandante(int j, Idioma i) {
  return std::string(juego_texto(magic_de(i).contadores[MAGIC_COMANDANTE].nombre)) + " " +
         jn(j, i);
}
static std::string jugador(int j, Idioma i) {
  return std::string(tx(Texto::Jugador, i)) + " " + cifra(j);
}
static std::string color_jn(int j, Idioma i) {
  return std::string(tx(Texto::Color, i)) + " " + jn(j, i);
}
// "15 S", "2 MIN" o "NUNCA", de los milisegundos de una opción (0 = nunca).
static std::string tiempo(uint32_t ms, Idioma i) {
  if (ms == 0) return tx(Texto::Nunca, i);
  const uint32_t s = ms / 1000;
  if (s < 60) return std::to_string(s) + " " + tx(Texto::UnidadSegundos, i);
  return std::to_string(s / 60) + " " + tx(Texto::UnidadMinutos, i);
}

// --- UTF-8 ---
// true si t es UTF-8 válido (sin secuencias largas de más ni sustitutos), como lo lee
// LVGL: 1 a 4 bytes por letra.
static bool s_utf8_valido(const char *t) {
  const unsigned char *p = reinterpret_cast<const unsigned char *>(t);
  while (*p != 0) {
    int n = 0;
    uint32_t c = 0;
    if (*p < 0x80) { p++; continue; }
    if ((*p & 0xE0) == 0xC0) { n = 1; c = *p & 0x1F; }
    else if ((*p & 0xF0) == 0xE0) { n = 2; c = *p & 0x0F; }
    else if ((*p & 0xF8) == 0xF0) { n = 3; c = *p & 0x07; }
    else return false;
    p++;
    for (int k = 0; k < n; k++, p++) {
      if ((*p & 0xC0) != 0x80) return false;
      c = (c << 6) | (*p & 0x3F);
    }
    const uint32_t minimo[] = {0, 0x80, 0x800, 0x10000};
    if (c < minimo[n] || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return false;
  }
  return true;
}

// --- La tabla ---
static void prueba_tabla() {
  for (int n = 0; n < TEXTOS; n++) {
    for (Idioma i : IDIOMAS_TODOS) {
      const char *t = tx(texto_n(n), i);
      COMPROBAR(t != nullptr && t[0] != '\0');
      COMPROBAR(s_utf8_valido(t));
      if (t[0] == '\0') std::printf("  vacío: fila %d, idioma %d\n", n, static_cast<int>(i));
    }
  }
  // Filas de control, repartidas por la tabla: si una fila sobra o falta, todas las de
  // detrás se desplazan y alguna de estas falla.
  COMPROBAR(igual(tx(Texto::Continuar, ES), "CONTINUAR"));
  COMPROBAR(igual(tx(Texto::Continuar, EN), "CONTINUE"));
  COMPROBAR(igual(tx(Texto::DispositivoSubtitulo, EN), "SCREEN & LANGUAGE"));
  COMPROBAR(igual(tx(Texto::AvisoMoneda, EN), "TAP TO FLIP"));
  COMPROBAR(igual(tx(Texto::DescartarSubtitulo, EN), "GAME IS DELETED"));
  COMPROBAR(igual(tx(Texto::DescartarSubtitulo, ES), "SE BORRA"));
  COMPROBAR(igual(tx(Texto::Si, EN), "YES"));
  COMPROBAR(igual(tx(Texto::ResumenActivos, ES), "ACTIVOS"));
  COMPROBAR(igual(tx(Texto::ResumenActivo, ES), "ACTIVO"));
  COMPROBAR(igual(tx(Texto::ResumenActivos, EN), "ACTIVE"));
  COMPROBAR(igual(tx(Texto::CorregirSubtitulo, EN), "KEEP PLAYING"));
  COMPROBAR(igual(tx(Texto::PrefijoJugador, EN), "P"));
  COMPROBAR(igual(tx(Texto::Color, EN), "COLOR"));
  COMPROBAR(igual(tx(Texto::DisposicionMesa, EN), "TABLE"));
  COMPROBAR(igual(tx(Texto::DisposicionDosYDos, ES), "DOS Y DOS"));
  COMPROBAR(igual(tx(Texto::DisposicionDosYDos, EN), "2 BY 2"));
  COMPROBAR(igual(tx(Texto::DisposicionSolo, ES), "SOLO"));   // paso 85.2
  COMPROBAR(igual(tx(Texto::DisposicionSolo, EN), "SOLO"));
  COMPROBAR(igual(tx(Texto::ColorFucsia, EN), "FUCHSIA"));
  COMPROBAR(igual(tx(Texto::Idioma, EN), "LANGUAGE"));
  COMPROBAR(igual(tx(Texto::UnidadMinutos, ES), "MIN"));
  COMPROBAR(igual(tx(Texto::SinJuegos, EN), "NO GAMES"));
  COMPROBAR(igual(tx(Texto::SinJuegosWeb, ES), "ORBE.DEIMIAN86.DEV"));
  COMPROBAR(igual(tx(Texto::Juego, EN), "GAME"));
  COMPROBAR(igual(tx(Texto::Guardado, ES), "GUARDADO"));
  COMPROBAR(igual(tx(Texto::Guardado, EN), "SAVED"));
  COMPROBAR(igual(tx(Texto::Cambiando, ES), "CAMBIANDO"));
  COMPROBAR(igual(tx(Texto::Cambiando, EN), "SWITCHING"));
  COMPROBAR(igual(tx(Texto::Cambiar, ES), "CAMBIAR"));
  COMPROBAR(igual(tx(Texto::Cambiar, EN), "SWITCH"));
  COMPROBAR(igual(tx(Texto::BorrarJuego, ES), "BORRAR"));
  COMPROBAR(igual(tx(Texto::BorrarJuego, EN), "DELETE"));
  COMPROBAR(igual(tx(Texto::AvisoPartida, ES), "SE PIERDE LA PARTIDA"));
  COMPROBAR(igual(tx(Texto::AvisoPartida, EN), "GAME WILL BE LOST"));
  COMPROBAR(igual(tx(Texto::Volver, ES), "VOLVER"));
  COMPROBAR(igual(tx(Texto::Volver, EN), "BACK"));
  COMPROBAR(igual(tx(Texto::ConfirmarNo, ES), "¿NO?"));
  COMPROBAR(igual(tx(Texto::ConfirmarNo, EN), "NO?"));
  COMPROBAR(igual(tx(Texto::ConfirmarSi, ES), "¿SÍ?"));
  COMPROBAR(igual(tx(Texto::ConfirmarSi, EN), "YES?"));
  COMPROBAR(igual(tx(Texto::DispositivoSubtitulo, ES), "PANTALLA E IDIOMA"));
  COMPROBAR(igual(tx(Texto::DispositivoSubtitulo, EN), "SCREEN & LANGUAGE"));
  COMPROBAR(igual(tx(Texto::Nadie, ES), "NADIE") && igual(tx(Texto::Nadie, EN), "NO ONE"));
  COMPROBAR(igual(tx(Texto::QuienAtaca, ES), "¿QUIÉN ATACA?"));
  COMPROBAR(igual(tx(Texto::QuienAtaca, EN), "WHO ATTACKS?"));
  COMPROBAR(igual(tx(Texto::Ataca, ES), "ATACA") && igual(tx(Texto::Ataca, EN), "ATTACKS"));
  COMPROBAR(igual(tx(Texto::Nada, ES), "NADA") && igual(tx(Texto::Nada, EN), "NONE"));   // 72.4
  COMPROBAR(igual(tx(Texto::EnEstaPartida, ES), "EN ESTA PARTIDA") &&
            igual(tx(Texto::EnEstaPartida, EN), "THIS GAME"));   // 72.6
  // Scrolls, fases 4 y 5.
  COMPROBAR(igual(tx(Texto::Scrolls, ES), "SCROLLS") && igual(tx(Texto::Scrolls, EN), "SCROLLS"));
  COMPROBAR(igual(tx(Texto::SinScrollsWeb, ES), "CRÉALOS EN LA WEB"));
  COMPROBAR(igual(tx(Texto::Impresora, EN), "PRINTER"));
  COMPROBAR(igual(tx(Texto::TocaBuscar, ES), "TOCA: BUSCAR"));
  COMPROBAR(igual(tx(Texto::TocaSiguiente, ES), "TOCA: SIGUIENTE"));   // paso 84.4
  COMPROBAR(igual(tx(Texto::TocaSiguiente, EN), "TAP: NEXT"));
  COMPROBAR(igual(tx(Texto::FalloNoEncontrada, ES), "NO LA ENCUENTRO"));
  COMPROBAR(igual(tx(Texto::FalloWebConectada, ES), "WEB CONECTADA") &&
            igual(tx(Texto::FalloWebConectada, EN), "WEB CONNECTED"));
  // Los colores se recorren por índice, seguidos.
  COMPROBAR(static_cast<int>(Texto::ColorFucsia) - static_cast<int>(Texto::ColorAzul) + 1 ==
            CONFIG_COLORES);

  // Fuera de rango: idioma desconocido, el español; texto desconocido, "".
  const Idioma raro = static_cast<Idioma>(IDIOMAS);
  const Idioma muy_raro = static_cast<Idioma>(255);
  for (int n = 0; n < TEXTOS; n++) {
    COMPROBAR(tx(texto_n(n), raro) == tx(texto_n(n), ES));
    COMPROBAR(tx(texto_n(n), muy_raro) == tx(texto_n(n), ES));
  }
  COMPROBAR(igual(tx(texto_n(TEXTOS), ES), ""));
  COMPROBAR(igual(tx(static_cast<Texto>(255), EN), ""));

  // Los nombres de los idiomas: endónimos.
  COMPROBAR(igual(idioma_nombre(ES), "ESPAÑOL"));
  COMPROBAR(igual(idioma_nombre(EN), "ENGLISH"));
  COMPROBAR(igual(idioma_nombre(raro), "ESPAÑOL"));
  COMPROBAR(s_utf8_valido(idioma_nombre(ES)));
}

// --- Los menús salen de la tabla, en los dos idiomas (paso 34.3) ---
// menu y pagina_menu ya no tienen literales: aquí se comprueba que cada sitio usa su
// texto (y que los compuestos se arman como dice textos.h), con el idioma que se le pasa.
static void prueba_menus(Idioma i) {
  // Rótulos de las opciones.
  const struct {
    OpcionMenu o;
    Texto t;
  } opciones[] = {
      {OpcionMenu::Continuar, Texto::Continuar},     {OpcionMenu::NuevaPartida, Texto::NuevaPartida},
      {OpcionMenu::Herramientas, Texto::Herramientas}, {OpcionMenu::Formato, Texto::Formato},
      {OpcionMenu::Dispositivo, Texto::Dispositivo}, {OpcionMenu::Seguir, Texto::Seguir},
      {OpcionMenu::Reiniciar, Texto::Reiniciar},     {OpcionMenu::SalirAlMenu, Texto::SalirAlMenu},
      {OpcionMenu::Dado, Texto::Dado},               {OpcionMenu::Moneda, Texto::Moneda},
      {OpcionMenu::Sorteo, Texto::Sorteo},
      {OpcionMenu::Descartar, Texto::Descartar},     {OpcionMenu::Terminar, Texto::Terminar},
      {OpcionMenu::Corregir, Texto::Corregir},
      {OpcionMenu::TurnoAnterior, Texto::TurnoAnterior},   // paso 59
      {OpcionMenu::Contadores, Texto::Contadores},         // paso 72.6
      {OpcionMenu::Scrolls, Texto::Scrolls},               // Scrolls, fases 4 y 5
  };
  for (const auto &x : opciones) COMPROBAR(igual(menu_rotulo(x.o, i), tx(x.t, i)));

  // FORMATO y DISPOSITIVO.
  // Las de los contadores, con su nombre en la definición del juego (paso 37.4).
  const char *formato[] = {tx(Texto::Modo, i), tx(Texto::Jugadores, i), tx(Texto::Contadores, i),
                           tx(Texto::Vista, i), tx(Texto::Turnos, i)};
  static_assert(sizeof formato / sizeof formato[0] == MAGIC_FORMATO_FILAS);
  // Y, desde el paso 70.1, los 4 marcadores (activables), detrás.
  const DefinicionJuego &m = juego_magic();
  const char *contadores[] = {magic_nombre(MAGIC_VIDAS),       magic_nombre(MAGIC_VENENO),
                              magic_nombre(MAGIC_IMPUESTO),    magic_nombre(MAGIC_COMANDANTE),
                              juego_texto(m.marcadores[0].nombre), juego_texto(m.marcadores[1].nombre),
                              juego_texto(m.marcadores[2].nombre), juego_texto(m.marcadores[3].nombre)};
  static_assert(sizeof contadores / sizeof contadores[0] == MAGIC_CONTADORES_AJUSTE);
  COMPROBAR(config_contadores(juego_magic()) == MAGIC_CONTADORES_AJUSTE);
  for (int f = 0; f < MAGIC_CONTADORES_AJUSTE; f++) {
    COMPROBAR(igual(fila_formato_rotulo(juego_magic(), config_contador_fila(juego_magic(), f), i),
                    contadores[f]));
  }
  COMPROBAR(config_filas(juego_magic()) == MAGIC_FORMATO_FILAS);
  for (int f = 0; f < MAGIC_FORMATO_FILAS; f++) {
    COMPROBAR(igual(fila_formato_rotulo(juego_magic(), config_fila(juego_magic(), f), i),
                    formato[f]));
  }
  const Texto ajustes[] = {Texto::Brillo,  Texto::Atenuar,   Texto::Apagar,
                           Texto::Vibracion, Texto::Bateria, Texto::Idioma,
                           Texto::Bluetooth, Texto::Impresora, Texto::Version};
  static_assert(sizeof ajustes / sizeof ajustes[0] == AJUSTES_FILAS);
  for (int f = 0; f < AJUSTES_FILAS; f++) {
    COMPROBAR(igual(fila_ajustes_rotulo(static_cast<AjustePantalla>(f), i), tx(ajustes[f], i)));
  }
  char t_tiempo[MENU_ROTULO_TAM];
  for (int k = 0; k < AJUSTES_ATENUAR_OPCIONES; k++) {
    fila_ajustes_atenuar_texto(k, i, t_tiempo);
    COMPROBAR(igual(tiempo(ajustes_atenuar_ms(k), i), t_tiempo));
  }
  for (int k = 0; k < AJUSTES_APAGAR_OPCIONES; k++) {
    fila_ajustes_apagar_texto(k, i, t_tiempo);
    COMPROBAR(igual(tiempo(ajustes_apagar_ms(k), i), t_tiempo));
  }
  // Una por disposición; UNO (reservada) se ve como FOCO.
  const struct { Disposicion d; Texto t; } vistas[] = {
      {Disposicion::Frente, Texto::DisposicionFrente}, {Disposicion::Uno, Texto::DisposicionFoco},
      {Disposicion::Lista, Texto::DisposicionLista},   {Disposicion::Foco, Texto::DisposicionFoco},
      {Disposicion::Alrededor, Texto::DisposicionMesa},
      {Disposicion::DosYDos, Texto::DisposicionDosYDos},
      {Disposicion::Solo, Texto::DisposicionSolo}};
  static_assert(sizeof vistas / sizeof vistas[0] == DISPOSICIONES, "una por disposición");
  for (const auto &v : vistas) COMPROBAR(igual(fila_formato_vista_texto(v.d, i), tx(v.t, i)));
  for (int c = 0; c < CONFIG_COLORES; c++) {
    COMPROBAR(igual(color_nombre(c, i), tx(texto_n(static_cast<int>(Texto::ColorAzul) + c), i)));
  }
  // SÍ y NO como valor.
  ConfigPartida cfg = magic_commander();
  char valor[MENU_ROTULO_TAM];
  fila_formato_valor(juego_magic(), cfg, FilaMagic::Veneno, i, valor);
  COMPROBAR(igual(valor, tx(Texto::Si, i)));
  cfg.ajustes[MAGIC_COMANDANTE] = false;
  fila_formato_valor(juego_magic(), cfg, FilaMagic::Comandante, i, valor);
  COMPROBAR(igual(valor, tx(Texto::No, i)));
  // TURNOS (paso 59): NO de serie, y SÍ.
  fila_formato_valor(juego_magic(), cfg, FilaMagic::Turnos, i, valor);
  COMPROBAR(igual(valor, tx(Texto::No, i)));
  cfg.turnos = true;
  fila_formato_valor(juego_magic(), cfg, FilaMagic::Turnos, i, valor);
  COMPROBAR(igual(valor, tx(Texto::Si, i)));

  // Subtítulos del menú principal y el resumen de NUEVA PARTIDA.
  const Carrusel c(5, 0);
  const ConfigPartida cmdr = magic_commander();
  COMPROBAR(igual(pagina_principal(juego_magic(), OpcionMenu::Continuar, cmdr, c, i).texto,
                  tx(Texto::ContinuarSubtitulo, i)));
  COMPROBAR(igual(pagina_principal(juego_magic(), OpcionMenu::Herramientas, cmdr, c, i).texto,
                  tx(Texto::HerramientasSubtitulo, i)));
  COMPROBAR(igual(pagina_principal(juego_magic(), OpcionMenu::Formato, cmdr, c, i).texto,
                  tx(Texto::FormatoSubtitulo, i)));
  COMPROBAR(igual(pagina_principal(juego_magic(), OpcionMenu::Dispositivo, cmdr, c, i).texto,
                  tx(Texto::DispositivoSubtitulo, i)));
  // NUEVA PARTIDA (paso 84.3): el nombre del juego y, debajo, el modo.
  {
    const PaginaMenu nueva = pagina_principal(magic_de(i), OpcionMenu::NuevaPartida,
                                              config_commander(magic_de(i)), c, i);
    COMPROBAR(igual(nueva.texto, juego_texto(magic_de(i).nombre)));
    COMPROBAR(igual(nueva.texto2, juego_texto(magic_de(i).presets[0].nombre)));
  }

  COMPROBAR(igual(pagina_herramientas(OpcionMenu::Moneda, TipoDado::D20, 4, c, i).texto,
                  tx(Texto::MonedaSubtitulo, i)));

  // Pausa.
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Seguir, c, i).texto, tx(Texto::SeguirSubtitulo, i)));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Reiniciar, c, i).texto,
                  tx(Texto::ReiniciarSubtitulo, i)));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::SalirAlMenu, c, i).texto,
                  tx(Texto::SalirAlMenuSubtitulo, i)));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Descartar, c, i).texto,
                  tx(Texto::DescartarSubtitulo, i)));
  // Paso 72.6: CONTADORES en la pausa: el rótulo de FORMATO › CONTADORES, el subtítulo nuevo.
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Contadores, c, i).texto, tx(Texto::EnEstaPartida, i)));
  COMPROBAR(igual(pagina_pausa(OpcionMenu::Contadores, c, i).rotulo, tx(Texto::Contadores, i)));

  // Fin de la partida: con cada ganador y con empate.
  ResultadoPartida r;
  r.estado = EstadoPartida::Gana;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    r.ganador = j;
    const PaginaMenu p = pagina_fin(OpcionMenu::Resultado, r, cmdr, c, i);
    COMPROBAR(igual(jugador(j + 1, i), p.rotulo));
    COMPROBAR(igual(p.texto, tx(Texto::GanaSubtitulo, i)));
  }
  r.estado = EstadoPartida::Empate;
  r.ganador = -1;
  const PaginaMenu empate = pagina_fin(OpcionMenu::Resultado, r, cmdr, c, i);
  COMPROBAR(igual(empate.rotulo, tx(Texto::Empate, i)));
  COMPROBAR(igual(empate.texto, tx(Texto::EmpateSubtitulo, i)));
  COMPROBAR(igual(pagina_fin(OpcionMenu::Reiniciar, r, cmdr, c, i).texto,
                  tx(Texto::ReiniciarSubtitulo, i)));
  COMPROBAR(igual(pagina_fin(OpcionMenu::Terminar, r, cmdr, c, i).texto,
                  tx(Texto::TerminarSubtitulo, i)));
  COMPROBAR(igual(pagina_fin(OpcionMenu::Corregir, r, cmdr, c, i).texto,
                  tx(Texto::CorregirSubtitulo, i)));

  // JUGADOR n (paso 62; antes COLOR Jn): Jugador + " " + cifra, sin nombre, y su ficha, "Jn".
  // Dentro (paso 64), NOMBRE y COLOR.
  for (int j = 0; j < JUGADORES_MAX; j++) {
    const PaginaMenu p = pagina_jugador(j, cmdr, Carrusel(5, j + 1), i);
    char esperado[32];
    std::snprintf(esperado, sizeof esperado, "%s %d", tx(Texto::Jugador, i), j + 1);
    COMPROBAR(igual(esperado, p.rotulo) && igual(jn(j + 1, i), p.ficha));
    COMPROBAR(igual(pagina_color_jugador(j, cmdr, Carrusel(2, 1), i).rotulo, tx(Texto::Color, i)));
    COMPROBAR(igual(pagina_nombre_jugador(j, j, "", Carrusel(2, 0), Carrusel(2, 0), i).rotulo,
                    tx(Texto::Nombre, i)));
  }
  COMPROBAR(igual(pagina_cuantos(juego_magic(), cmdr, c, i).rotulo, tx(Texto::Cuantos, i)));
  // "Jn" de los círculos de JUGADORES (antes, COLORES).
  const PaginaMenu colores = pagina_formato(juego_magic(), FilaMagic::GrupoJugadores, cmdr, c, i);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    COMPROBAR(igual(jn(j + 1, i), colores.circulo_rotulo[j]));
  }
}

// --- La tirada, la partida, la mesa y la lista, también (pasos 34.4 y 34.5) ---
// Las imágenes ya giradas de MESA siguen en español (34.6): no salen de la tabla.
static void prueba_partida_y_tirada(Idioma i) {
  const ConfigPartida cmdr = magic_commander();
  // La tirada.
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cara, i), tx(Texto::Cara, i)));
  COMPROBAR(igual(moneda_rotulo(LadoMoneda::Cruz, i), tx(Texto::Cruz, i)));
  const UltimasTiradas ninguna;
  const int siete = 7;
  COMPROBAR(igual(dado_textos(TipoDado::D20, 1, nullptr, ninguna, 0, i).pie, tx(Texto::AvisoDado, i)));
  COMPROBAR(igual(dado_textos(TipoDado::D20, 1, &siete, ninguna, 0, i).pie, tx(Texto::AvisoDado, i)));
  COMPROBAR(igual(moneda_textos(false, LadoMoneda::Cara, ninguna, 0, i).pie, tx(Texto::AvisoMoneda, i)));
  COMPROBAR(igual(moneda_textos(true, LadoMoneda::Cruz, ninguna, 0, i).pie, tx(Texto::Cruz, i)));
  COMPROBAR(igual(moneda_textos(false, LadoMoneda::Cara, ninguna, 0, i).titulo, tx(Texto::Moneda, i)));

  // Los rótulos de la partida y "JUGADOR n".
  char rotulo[FORMATO_ROTULO_TAM];
  formato_contador_rotulo(magic_de(i), Contador{MAGIC_VIDAS}, i, rotulo);
  COMPROBAR(igual(rotulo, juego_texto(magic_de(i).contadores[MAGIC_VIDAS].nombre)));
  formato_contador_rotulo(magic_de(i), Contador{MAGIC_VENENO}, i, rotulo);
  COMPROBAR(igual(rotulo, juego_texto(magic_de(i).contadores[MAGIC_VENENO].nombre)));
  for (int j = 0; j < JUGADORES_MAX; j++) {
    Contador k{MAGIC_COMANDANTE};
    k.rival = j;
    formato_contador_rotulo(magic_de(i), k, i, rotulo);
    COMPROBAR(igual(comandante(j + 1, i), rotulo));
    formato_jugador_rotulo(j, i, rotulo);
    COMPROBAR(igual(jugador(j + 1, i), rotulo));
  }

  // "Jn" y "VIDAS" de la mesa y de la lista.
  const Partida partida(juego_magic(), cmdr);
  const PaginaMesa m = pagina_mesa(partida, Navegacion(juego_magic(), cmdr), i);
  for (int j = 0; j < JUGADORES_MAX; j++) {
    COMPROBAR(igual(jn(j + 1, i), m.sectores[j].rotulo));
    COMPROBAR(igual(m.sectores[j].etiqueta, magic_etiqueta(MAGIC_VIDAS)));
  }
}

// --- Medidas: glifos en su fuente y ancho ---
// Un texto cabe si su fuente tiene todos sus glifos (fuente_ancho da -1 si no, o si el
// UTF-8 no es válido) y no pasa de max px. Los límites son los de hoy:
// - 280: rótulos (Montserrat 32), subtítulos (24) y valores (40) de las páginas
//   (pagina_menu.h, prueba_pagina_menu).
// - 246: el pie de la tirada (24): la cuerda del anillo en su línea (vista_tirada.cpp).
// - 215: el título de la tirada (24), "MONEDA": la cuerda donde empieza su línea.
// - 220: "JUGADOR n" y el rótulo de los contadores de la partida (24; lo que se
//   mide aquí es el avance, mayor o igual que la tinta, así que es más exigente).
// - 36: "Jn" de los círculos de COLORES (14), por dentro del borde (prueba_pagina_menu).
// - "VIDAS" de la mesa y la lista (14): su sitio lo prueba prueba_pagina_mesa con el
//   español; aquí, que en inglés no es más ancho. "Jn" de la mesa y la lista (24): lo
//   prueba prueba_pagina_mesa con los dos idiomas (en FRENTE y LISTA; MESA lleva
//   imágenes ya giradas, aún solo en español).
static int s_ancho(const lv_font_t &f, const char *t) { return fuente_ancho(f, t); }

static bool s_cabe(const lv_font_t &f, const char *t, int max) {
  const int px = s_ancho(f, t);
  if (px <= 0 || px > max) {
    std::printf("  no cabe: \"%s\" %d px (máx. %d)\n", t, px, max);
    return false;
  }
  return true;
}
static bool s_cabe(const lv_font_t &f, const std::string &t, int max) {
  return s_cabe(f, t.c_str(), max);
}

// Un texto de un búfer de n bytes cabe entero: con su '\0' no pasa de n.
static bool s_cabe_en(const std::string &t, size_t n) {
  if (t.size() + 1 > n) {
    std::printf("  no cabe en %zu bytes: \"%s\" (%zu con el '\\0')\n", n, t.c_str(),
                t.size() + 1);
    return false;
  }
  return true;
}

static void prueba_medidas() {
  const Texto rotulos32[] = {
      Texto::Continuar, Texto::NuevaPartida, Texto::Herramientas, Texto::Formato,
      Texto::Dispositivo, Texto::Dado, Texto::Moneda, Texto::Sorteo, Texto::Seguir,
      Texto::Reiniciar,
      Texto::SalirAlMenu, Texto::Descartar, Texto::Terminar,
      Texto::Corregir, Texto::Empate, Texto::Jugadores,
      Texto::Vista, Texto::Colores, Texto::Brillo, Texto::Atenuar,
      Texto::Apagar, Texto::Vibracion, Texto::Bateria, Texto::Idioma, Texto::SinJuegos,
      Texto::Juego, Texto::Guardado,
      Texto::Cambiando,     // la espera del reinicio al cambiar de juego (paso 53.2)
      Texto::BorrarJuego,   // el rótulo de la confirmación del borrado (paso 53.2)
      Texto::Turnos,        // FORMATO › TURNOS (paso 59)
      Texto::TurnoAnterior, // la pausa (paso 59)
      Texto::Contadores,    // la pausa (paso 72.6): su rótulo, en la 32
      Texto::Cuantos,       // FORMATO › JUGADORES › CUÁNTOS (paso 62)
      Texto::Bluetooth,     // DISPOSITIVO y la pregunta de la placa (paso 77)
      Texto::Scrolls,       // HERRAMIENTAS (Scrolls, fases 4 y 5)
      Texto::Impresora,     // DISPOSITIVO (Scrolls, fases 4 y 5)
  };
  const Texto subtitulos24[] = {
      Texto::ContinuarSubtitulo, Texto::HerramientasSubtitulo, Texto::FormatoSubtitulo,
      Texto::DispositivoSubtitulo, Texto::MonedaSubtitulo,
      Texto::SeguirSubtitulo, Texto::ReiniciarSubtitulo, Texto::SalirAlMenuSubtitulo,
      Texto::DescartarSubtitulo, Texto::GanaSubtitulo,
      Texto::EnEstaPartida,   // la pausa, CONTADORES (paso 72.6)
      Texto::EmpateSubtitulo, Texto::TerminarSubtitulo, Texto::CorregirSubtitulo,
      Texto::SinJuegosConecta, Texto::SinJuegosWeb,   // SIN JUEGOS (prueba_pagina_menu)
      // Scrolls, fases 4 y 5: subtítulos, nombres (DetallePagina::Nombre, en 250) y pies.
      Texto::SinScrolls, Texto::SinScrollsWeb, Texto::Buscando, Texto::Conectando,
      Texto::Imprimiendo, Texto::Ninguna, Texto::Copias, Texto::MantenParar, Texto::TocaBuscar,
  };
  const Texto pie24[] = {Texto::AvisoDado, Texto::AvisoMoneda, Texto::Cara, Texto::Cruz};
  // Los rótulos de la partida (los nombres de los contadores, de la definición del juego;
  // el de comandante, con su "Jn", abajo).
  const int partida24[] = {MAGIC_VIDAS, MAGIC_VENENO};
  const Texto valores40[] = {
      Texto::Si, Texto::No, Texto::Nunca, Texto::DisposicionFrente,
      Texto::DisposicionLista, Texto::DisposicionFoco, Texto::DisposicionMesa,
      Texto::DisposicionDosYDos, Texto::DisposicionSolo,
      Texto::ColorAzul, Texto::ColorRosa, Texto::ColorTurquesa, Texto::ColorVioleta,
      Texto::ColorPlata, Texto::ColorArena, Texto::ColorLima, Texto::ColorFucsia,
      Texto::Cambiar, Texto::BorrarJuego, Texto::Volver,   // la pregunta de JUEGO
      Texto::ConfirmarNo, Texto::ConfirmarSi,   // y la confirmación del borrado
      Texto::SorteoPregunta,   // el "?" del centro de QUIÉN EMPIEZA (paso 56)
  };

  // El nombre de los atajos en el centro del menú radial (paso 57, Montserrat 24).
  const Texto radial24[] = {Texto::Dado, Texto::RadialAzar, Texto::RadialMenu,
                            Texto::RadialPasar};   // PASAR, paso 59

  for (Idioma i : IDIOMAS_TODOS) {
    for (Texto t : radial24) {
      COMPROBAR(s_cabe(montserrat_texto_24, tx(t, i), RADIAL_NOMBRE_MAX));
    }
    // Todos los textos de la tabla caben en un rótulo o un valor de menú (MENU_ROTULO_TAM)
    // y los subtítulos, en el texto de una página (PAGINA_TEXTO_TAM).
    for (int n = 0; n < TEXTOS; n++) COMPROBAR(s_cabe_en(tx(texto_n(n), i), PAGINA_TEXTO_TAM));
    for (Texto t : rotulos32) {
      COMPROBAR(s_cabe(montserrat_texto_32, tx(t, i), 280));
      COMPROBAR(s_cabe_en(tx(t, i), MENU_ROTULO_TAM));
    }
    for (Texto t : subtitulos24) COMPROBAR(s_cabe(montserrat_texto_24, tx(t, i), 280));
    for (Texto t : pie24) {
      COMPROBAR(s_cabe(montserrat_texto_24, tx(t, i), 246));
      COMPROBAR(s_cabe_en(tx(t, i), MENU_ROTULO_TAM));
    }
    COMPROBAR(s_cabe(montserrat_texto_24, tx(Texto::Moneda, i), 215));
    COMPROBAR(s_cabe_en(tx(Texto::Moneda, i), MENU_TITULO_TAM));
    for (int k : partida24) {
      COMPROBAR(s_cabe(montserrat_texto_24, magic_nombre(k), 220));
      COMPROBAR(s_cabe_en(magic_nombre(k), FORMATO_ROTULO_TAM));
    }
    for (Texto t : valores40) {
      COMPROBAR(s_cabe(montserrat_texto_40, tx(t, i), 280));
      COMPROBAR(s_cabe_en(tx(t, i), MENU_ROTULO_TAM));
    }
    // El aviso de las preguntas de FORMATO › JUEGO (paso 48.9), en la 14: con sus glifos
    // (solo ASCII) y en los 280 de la etiqueta (dónde queda su tinta lo mide
    // prueba_pagina_menu).
    COMPROBAR(s_cabe(montserrat_texto_14, tx(Texto::AvisoPartida, i), 280));
    // CONECTADA, el aviso de la página BLUETOOTH (paso 77): la 14, solo ASCII, y cabe en el anillo.
    COMPROBAR(s_cabe(montserrat_texto_14, tx(Texto::BluetoothConectada, i), 280));
    // La pregunta de Bluetooth (paso 77, rediseño «C2»): el subtítulo, TOCA PARA y MANTÉN: NO en la
    // 20 (MANTÉN lleva É: la 14 no la tiene) y la acción en la 32, con sus glifos y en los 280 de
    // sus etiquetas (dónde queda su tinta lo mide prueba_pagina_menu).
    for (Texto t : {Texto::ConectarSubtitulo, Texto::ConectarToca, Texto::ConectarMantener}) {
      COMPROBAR(s_cabe(montserrat_texto_20, tx(t, i), 280));
      COMPROBAR(s_cabe_en(tx(t, i), PAGINA_TEXTO_TAM));
    }
    COMPROBAR(s_cabe(montserrat_texto_32, tx(Texto::ConectarAccion, i), 280));
    COMPROBAR(s_cabe_en(tx(Texto::ConectarAccion, i), PAGINA_TEXTO_TAM));
    COMPROBAR(s_cabe(montserrat_texto_40, idioma_nombre(i), 280));
    COMPROBAR(s_cabe_en(idioma_nombre(i), MENU_ROTULO_TAM));

    // Scrolls, fases 4 y 5 (ui/pagina_scrolls y DISPOSITIVO › IMPRESORA). Los avisos con "TOCA:",
    // en la 14 (solo ASCII); los nombres de la detalle Nombre, en sus 250.
    for (Texto t : {Texto::TocaImprimir, Texto::TocaRepetir, Texto::TocaEmpezar,
                    Texto::TocaSiguiente}) {
      COMPROBAR(s_cabe(montserrat_texto_14, tx(t, i), 280));
    }
    for (Texto t : {Texto::Ninguna, Texto::Buscando}) {
      COMPROBAR(s_cabe(montserrat_texto_24, tx(t, i), PAGINA_NOMBRE_ANCHO));
    }
    // Los motivos de un fallo: en el aviso de IMPRESORA (la 14) y en el rótulo de la página del
    // fallo, en alguna de sus tallas (pagina_talla_que_cabe()), y en su búfer.
    for (int n = static_cast<int>(Texto::FalloNoEncontrada);
         n <= static_cast<int>(Texto::FalloWebConectada); n++) {
      const char *t = tx(texto_n(n), i);
      COMPROBAR(s_cabe(montserrat_texto_14, t, 280));
      COMPROBAR(s_cabe(montserrat_texto_20, t, PAGINA_ROTULO_ANCHO));
      COMPROBAR(s_cabe_en(t, PAGINA_ROTULO_TAM));
    }
    // "9 DE 9", el compuesto de IMPRIMIENDO, en la 24.
    COMPROBAR(s_cabe(montserrat_texto_24,
                     std::string("9 ") + tx(Texto::CopiaDe, i) + " 9", 280));

    // NADIE, en la 20 o la 14, con sus glifos, en lo que deja una píldora o un círculo del
    // selector en el cristal (249 px).
    for (const lv_font_t *f : {&montserrat_texto_20, &montserrat_texto_14}) {
      COMPROBAR(s_cabe(*f, tx(Texto::Nadie, i), 249));
    }

    // El selector (paso 69.3): el título en la 24, en lo que deja el cristal a su altura
    // (prueba_selector: 220 px a y −123), y NADIE en un círculo (en la 14 si no cabe en la 20) y
    // "Jn", en la 20, en el hueco de SitioNombre::Selector; en sus búferes.
    COMPROBAR(s_cabe(montserrat_texto_24, tx(Texto::QuienAtaca, i), 220));
    COMPROBAR(s_cabe_en(tx(Texto::QuienAtaca, i), SELECTOR_TITULO_TAM));
    COMPROBAR(s_cabe(montserrat_texto_14, tx(Texto::Nadie, i),
                     nombre_hueco(SitioNombre::Selector, 14, 4)));
    COMPROBAR(s_cabe_en(tx(Texto::Nadie, i), SELECTOR_TEXTO_TAM));
    // NADA (paso 72.4, el selector de un estado): como NADIE, en la 14 en el hueco del selector,
    // y en su búfer.
    COMPROBAR(s_cabe(montserrat_texto_14, tx(Texto::Nada, i),
                     nombre_hueco(SitioNombre::Selector, 14, 4)));
    COMPROBAR(s_cabe(montserrat_texto_20, tx(Texto::Nada, i), 249));
    COMPROBAR(s_cabe_en(tx(Texto::Nada, i), SELECTOR_TEXTO_TAM));
    for (int j = 1; j <= JUGADORES_MAX; j++) {
      COMPROBAR(s_cabe(montserrat_texto_20, jn(j, i), nombre_hueco(SitioNombre::Selector, 20, 4)));
    }

    // La píldora de la cabecera de LISTA (paso 69.4), en la 20 o la 14: "Jn ATACA", con sus
    // glifos, en lo que deja la píldora en el cristal (prueba_medidas_nombres, 195 px) y, con el
    // nombre más largo, en su búfer.
    for (const lv_font_t *f : {&montserrat_texto_20, &montserrat_texto_14}) {
      for (int j = 1; j <= JUGADORES_MAX; j++) {
        COMPROBAR(s_cabe(*f, jn(j, i) + " " + tx(Texto::Ataca, i), 195));
      }
    }
    COMPROBAR(s_cabe_en(std::string(NOMBRE_LETRAS_MAX, 'W') + " " + tx(Texto::Ataca, i),
                        MESA_LISTA_PILDORA_TAM));

    // Compuestos, con todos los jugadores.
    for (int j = 1; j <= JUGADORES_MAX; j++) {
      COMPROBAR(s_cabe(montserrat_texto_24, comandante(j, i), 220));
      COMPROBAR(s_cabe_en(comandante(j, i), FORMATO_ROTULO_TAM));
      COMPROBAR(s_cabe(montserrat_texto_24, jugador(j, i), 220));   // partida
      COMPROBAR(s_cabe(montserrat_texto_32, jugador(j, i), 280));   // fin
      COMPROBAR(s_cabe_en(jugador(j, i), FORMATO_ROTULO_TAM));
      COMPROBAR(s_cabe_en(jugador(j, i), MENU_ROTULO_TAM));
      COMPROBAR(s_cabe(montserrat_texto_32, color_jn(j, i), 280));
      COMPROBAR(s_cabe_en(color_jn(j, i), MENU_ROTULO_TAM));
      // "Jn" en los círculos de COLORES, en la 14 (sin tildes), por dentro del borde.
      COMPROBAR(s_cabe(montserrat_texto_14, jn(j, i), 2 * (PAGINA_CIRCULO_R - PAGINA_CIRCULO_BORDE)));
      COMPROBAR(s_cabe_en(jn(j, i), FORMATO_JN_TAM));
      // "Jn" de la mesa y la lista (24): con sus glifos. "Pn" es 5 px más ancho que "Jn":
      // que cabe en su sector y en su fila lo prueba prueba_pagina_mesa en los dos idiomas.
      COMPROBAR(s_ancho(montserrat_texto_24, jn(j, i).c_str()) > 0);
    }
    // "VIDAS" de la mesa y la lista (14): no más ancho que en español.
    COMPROBAR(s_cabe(montserrat_texto_14, magic_etiqueta(MAGIC_VIDAS),
                     s_ancho(montserrat_texto_14, magic_etiqueta(MAGIC_VIDAS))));
    // Los tiempos de ATENUAR y APAGAR.
    for (int k = 0; k < AJUSTES_ATENUAR_OPCIONES; k++) {
      COMPROBAR(s_cabe(montserrat_texto_40, tiempo(ajustes_atenuar_ms(k), i), 280));
    }
    for (int k = 0; k < AJUSTES_APAGAR_OPCIONES; k++) {
      COMPROBAR(s_cabe(montserrat_texto_40, tiempo(ajustes_apagar_ms(k), i), 280));
    }
  }
  // Los peores casos del plan, medidos.
  COMPROBAR(igual(comandante(4, EN), "COMMANDER P4"));
  COMPROBAR(igual(jugador(4, EN), "PLAYER 4"));
  COMPROBAR(igual(color_jn(4, EN), "COLOR P4"));
}

// La línea "NOMBRE: VALOR" del Serial (fila_formato_linea y fila_ajustes_linea), siempre
// en español, cabe entera en MENU_LINEA_TAM: también las de IDIOMA (paso 34.7), que no
// cabrían en MENU_ROTULO_TAM ("IDIOMA: ESPAÑOL", 17 bytes con el '\0').
static void prueba_lineas_serial() {
  const struct {
    const char *nombre;
    const char *valor;
  } lineas[] = {
      {magic_nombre(MAGIC_COMANDANTE), "SÍ"},
      {tx(Texto::Atenuar, ES), "NUNCA"},
      {tx(Texto::Vista, ES), "FRENTE"},
      {tx(Texto::Idioma, ES), idioma_nombre(ES)},
      {tx(Texto::Idioma, ES), idioma_nombre(EN)},
  };
  for (const auto &l : lineas) {
    const std::string t = std::string(l.nombre) + ": " + l.valor;
    COMPROBAR(s_cabe_en(t, MENU_LINEA_TAM));
  }
  COMPROBAR(std::string(tx(Texto::Idioma, ES)) + ": " + idioma_nombre(ES) == "IDIOMA: ESPAÑOL");
}

// La tabla con sus anchos, para el informe (la fuente principal de cada uno).
static void imprimir_tabla() {
  std::printf("  %-28s %-22s %5s %5s %5s | %-22s %5s %5s %5s\n", "texto", "ES", "24", "32",
              "40", "EN", "24", "32", "40");
  for (int n = 0; n < TEXTOS; n++) {
    const char *es = tx(texto_n(n), ES);
    const char *en = tx(texto_n(n), EN);
    std::printf("  %-28d %-22s %5d %5d %5d | %-22s %5d %5d %5d\n", n, es,
                s_ancho(montserrat_texto_24, es), s_ancho(montserrat_texto_32, es),
                s_ancho(montserrat_texto_40, es), en, s_ancho(montserrat_texto_24, en),
                s_ancho(montserrat_texto_32, en), s_ancho(montserrat_texto_40, en));
  }
  for (Idioma i : IDIOMAS_TODOS) {
    std::printf("  idioma %d: %s (40: %d)\n", static_cast<int>(i), idioma_nombre(i),
                s_ancho(montserrat_texto_40, idioma_nombre(i)));
  }
  for (Idioma i : IDIOMAS_TODOS) {
    const std::string c[] = {juego_texto(magic_de(i).nombre), comandante(4, i), jugador(4, i),
                             color_jn(4, i)};
    std::printf("  compuestos %d: \"%s\" 24:%d | \"%s\" 24:%d | \"%s\" 24:%d 32:%d | "
                "\"%s\" 32:%d\n",
                static_cast<int>(i), c[0].c_str(), s_ancho(montserrat_texto_24, c[0].c_str()),
                c[1].c_str(), s_ancho(montserrat_texto_24, c[1].c_str()), c[2].c_str(),
                s_ancho(montserrat_texto_24, c[2].c_str()),
                s_ancho(montserrat_texto_32, c[2].c_str()), c[3].c_str(),
                s_ancho(montserrat_texto_32, c[3].c_str()));
  }
}

int main(int argc, char **argv) {
  prueba_tabla();
  for (Idioma i : IDIOMAS_TODOS) {
    prueba_menus(i);
    prueba_partida_y_tirada(i);
  }
  prueba_medidas();
  prueba_lineas_serial();
  // Con cualquier argumento ("-v"), la tabla con los anchos.
  if (argc > 1 && argv[1][0] != '\0') imprimir_tabla();
  return comprobar_resumen("prueba_textos");
}
