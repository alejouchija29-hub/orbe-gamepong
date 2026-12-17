// prueba_juego_validar.cpp — Pruebas de juego_validar (app/juego_validar) y de
// aspecto_validar (ui/aspecto_contador) en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.
//
// Parte de la definición de Magic (que vale) y rompe una cosa cada vez: al menos un caso
// inválido por regla, con la regla y el índice (contador o preset) que tiene que dar; y
// algún caso límite que sí vale.

#include "app/juego.h"
#include "app/juego_validar.h"
#include "juego_magic.h"
#include "ui/aspecto_contador.h"

#include <string>

#include "comprobar.h"
#include "medida_fuente.h"

// Una copia de Magic, que se puede tocar.
static DefinicionJuego magic() { return juego_magic(); }

static constexpr int VIDAS = 0, VENENO = 1, IMPUESTO = 2, COMANDANTE = 3;

// def da exactamente esa regla en ese contador y preset.
static bool da(const DefinicionJuego &def, ReglaJuego regla, int contador = -1,
               int preset = -1, int marcador = -1) {
  const ErrorJuego e = juego_validar(def);
  if (e.regla != regla || e.contador != contador || e.preset != preset ||
      e.marcador != marcador) {
    std::printf("  da: regla %s, contador %d, preset %d, marcador %d\n",
                juego_regla_texto(e.regla), e.contador, e.preset, e.marcador);
    return false;
  }
  return true;
}

static void prueba_vale() {
  COMPROBAR(da(magic(), ReglaJuego::Ninguna));
  COMPROBAR(juego_validar(magic()).vale());
  // Sin presets también vale.
  DefinicionJuego d = magic();
  d.n_presets = 0;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  // Un contador sin letal ni ajuste ni nombre_uno.
  d = magic();
  d.contadores[VENENO].letal = CuandoLetal::Nunca;
  d.contadores[VENENO].ajuste = {};
  for (PresetJuego &p : d.presets) {   // sin "poison": "life", "tax" y "commander"
    p.valores[1] = p.valores[2];
    p.valores[2] = p.valores[3];
    p.n_valores = 3;
  }
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  // Un solo contador (el principal).
  d = magic();
  d.n_contadores = 1;
  d.n_presets = 0;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
}

static void prueba_juego() {
  DefinicionJuego d = magic();
  d.id = "";
  COMPROBAR(da(d, ReglaJuego::IdVacio));
  d.id = nullptr;
  COMPROBAR(da(d, ReglaJuego::IdVacio));

  // El id (paso 48.3): solo [a-z0-9_] y hasta JUEGO_ID_MAX bytes, porque es el nombre de
  // su fichero en la placa. Después de IdVacio: vacío sigue siendo IdVacio.
  static_assert(JUEGO_ID_MAX == 15, "revisar los casos del id");
  for (const char *id : {"Magic", "mi juego", "mi-juego", "magic.json", "magia\xc3\xb1",
                         "../magic", "abcdefghijklmnop"}) {
    d = magic();
    d.id = id;
    COMPROBAR(da(d, ReglaJuego::IdForma));
  }
  for (const char *id : {"a", "magic_2", "0", "abcdefghijklmno"}) {
    d = magic();
    d.id = id;
    COMPROBAR(da(d, ReglaJuego::Ninguna));
  }
  COMPROBAR(juego_id_valido("magic"));
  COMPROBAR(!juego_id_valido(nullptr) && !juego_id_valido(""));

  d = magic();
  d.nombre.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::NombreJuego));
  // Vacío, largo (más de JUEGO_NOMBRE_MAX) o con algo fuera de ASCII 0x20-0x5F.
  static_assert(JUEGO_NOMBRE_MAX == 10, "revisar los casos del nombre");
  for (const char *nombre :
       {"", "ABCDEFGHIJK", "Magic", "MAGIA\xc3\x91", "A|B", "A\tB"}) {
    d = magic();
    d.nombre.t = nombre;
    COMPROBAR(da(d, ReglaJuego::NombreJuego));
  }
  for (const char *nombre : {"A", "ABCDEFGHIJ", "WWWWWWWWWW", "7 MARES!", "_[A]_"}) {
    d = magic();
    d.nombre.t = nombre;
    COMPROBAR(da(d, ReglaJuego::Ninguna));
  }

  d = magic();
  d.jugadores.minimo = 0;
  COMPROBAR(da(d, ReglaJuego::Jugadores));
  // Desde el formato 9 (paso 85.2) un juego puede ser de 1 jugador: de 1 a 4, o solo de 1.
  d = magic();
  d.jugadores.minimo = 1;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.jugadores = {1, 1, 1};
  d.n_presets = 0;   // sus modos (de 2 a 4) ya no caben: sin ellos
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.jugadores = {1, 4, 0};   // de serie por debajo del mínimo
  COMPROBAR(da(d, ReglaJuego::Jugadores));
  d.jugadores = {1, 4, 1};
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d = magic();
  d.jugadores.maximo = 5;
  COMPROBAR(da(d, ReglaJuego::Jugadores));
  d = magic();
  d.jugadores.de_serie = 5;
  COMPROBAR(da(d, ReglaJuego::Jugadores));
  d = magic();
  d.jugadores.minimo = 4;
  d.jugadores.maximo = 3;
  COMPROBAR(da(d, ReglaJuego::Jugadores));

  d = magic();
  d.n_contadores = 0;
  COMPROBAR(da(d, ReglaJuego::NumContadores));
  d.n_contadores = CONTADORES_MAX + 1;
  COMPROBAR(da(d, ReglaJuego::NumContadores));
}

static void prueba_contadores() {
  DefinicionJuego d = magic();
  d.contadores[VENENO].id = "life";
  COMPROBAR(da(d, ReglaJuego::IdContador, VENENO));
  d.contadores[VENENO].id = "";
  COMPROBAR(da(d, ReglaJuego::IdContador, VENENO));
  d.contadores[VENENO].id = "players";
  COMPROBAR(da(d, ReglaJuego::IdContador, VENENO));
  d.contadores[VENENO].id = "name";   // también es una clave de los modos (paso 65)
  COMPROBAR(da(d, ReglaJuego::IdContador, VENENO));

  d = magic();
  d.contadores[VIDAS].principal = false;
  COMPROBAR(da(d, ReglaJuego::Principal));
  d = magic();
  d.contadores[VENENO].principal = true;
  COMPROBAR(da(d, ReglaJuego::Principal));

  d = magic();
  d.contadores[VIDAS].por_rival = true;
  COMPROBAR(da(d, ReglaJuego::PrincipalRaro, VIDAS));
  d = magic();
  d.contadores[VIDAS].ajuste = {.tipo = TipoAjuste::Activable, .de_serie = 1};
  COMPROBAR(da(d, ReglaJuego::PrincipalRaro, VIDAS));

  // Textos: vacío, que falte, demasiado largo, minúsculas, tilde (UTF-8).
  d = magic();
  d.contadores[VENENO].nombre.t = "";
  COMPROBAR(da(d, ReglaJuego::Texto, VENENO));
  d = magic();
  d.contadores[VENENO].nombre.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::Texto, VENENO));
  d = magic();
  d.contadores[VENENO].nombre.t = "VENENOVENENOV";   // 13 bytes
  COMPROBAR(da(d, ReglaJuego::Texto, VENENO));
  d.contadores[VENENO].nombre.t = "VENENOVENENO";    // 12: vale
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d = magic();
  d.contadores[VENENO].etiqueta_mesa.t = "Poison";
  COMPROBAR(da(d, ReglaJuego::Texto, VENENO));
  d = magic();
  d.contadores[VENENO].etiqueta_mesa.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::Texto, VENENO));
  d = magic();
  d.contadores[VIDAS].nombre_uno.t = "VIDA\xC3\x91";   // Ñ: no la tiene la 14
  COMPROBAR(da(d, ReglaJuego::Texto, VIDAS));
  // El singular es opcional (nullptr: sin él), pero vacío no vale.
  d = magic();
  d.contadores[VIDAS].nombre_uno.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.contadores[VIDAS].nombre_uno.t = "";
  COMPROBAR(da(d, ReglaJuego::Texto, VIDAS));

  d = magic();
  d.contadores[COMANDANTE].icono = "";
  COMPROBAR(da(d, ReglaJuego::IconoTono, COMANDANTE));
  d = magic();
  d.contadores[COMANDANTE].tono = nullptr;
  COMPROBAR(da(d, ReglaJuego::IconoTono, COMANDANTE));

  d = magic();
  d.contadores[VENENO].minimo = 100;   // > max
  COMPROBAR(da(d, ReglaJuego::Rango, VENENO));
  d = magic();
  d.contadores[VENENO].inicio = 100;
  COMPROBAR(da(d, ReglaJuego::Rango, VENENO));
  d = magic();
  d.contadores[VIDAS].maximo = 1000;   // no cabe en 3 caracteres
  COMPROBAR(da(d, ReglaJuego::Rango, VIDAS));
  d = magic();
  d.contadores[VIDAS].minimo = -100;
  COMPROBAR(da(d, ReglaJuego::Rango, VIDAS));

  d = magic();
  d.contadores[VENENO].paso_rueda = 0;
  COMPROBAR(da(d, ReglaJuego::PasoRueda, VENENO));
  d.contadores[VENENO].paso_rueda = 100;
  COMPROBAR(da(d, ReglaJuego::PasoRueda, VENENO));

  d = magic();
  d.contadores[VENENO].umbral = 100;
  COMPROBAR(da(d, ReglaJuego::Letal, VENENO));

  d = magic();
  d.contadores[VENENO].umbral = 0;   // >= 0 con inicio 0: empieza perdido
  COMPROBAR(da(d, ReglaJuego::InicioLetal, VENENO));
}

static void prueba_ajustes_y_efectos() {
  DefinicionJuego d = magic();
  d.contadores[VIDAS].ajuste.minimo = 0;   // 0 vidas es letal
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, VIDAS));
  d = magic();
  d.contadores[VIDAS].ajuste.maximo = 1000;   // fuera del rango del contador
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, VIDAS));
  d = magic();
  d.contadores[VIDAS].ajuste.paso = 0;
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, VIDAS));
  d = magic();
  d.contadores[VIDAS].ajuste.de_serie = 20;   // distinto del inicio (40)
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, VIDAS));

  d = magic();
  d.contadores[VENENO].ajuste.de_serie = 2;
  COMPROBAR(da(d, ReglaJuego::AjusteActivable, VENENO));

  d = magic();
  d.contadores[COMANDANTE].efecto.contador = "mana";
  COMPROBAR(da(d, ReglaJuego::Efecto, COMANDANTE));
  // Subir es malo: solo sin letal, que si no ya lo decide él.
  d = magic();
  d.contadores[VENENO].subir_es_malo = true;
  COMPROBAR(da(d, ReglaJuego::SubirMalo, VENENO));
  d.contadores[VENENO].letal = CuandoLetal::Nunca;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d = magic();
  d.contadores[COMANDANTE].efecto.contador = "commander";   // él mismo
  COMPROBAR(da(d, ReglaJuego::Efecto, COMANDANTE));
  d = magic();
  d.contadores[VENENO].efecto = {.tipo = TipoEfecto::RestarDe, .contador = "commander"};
  COMPROBAR(da(d, ReglaJuego::Efecto, VENENO));   // a uno por rival
  d = magic();
  d.contadores[VENENO].efecto = {.tipo = TipoEfecto::RestarDe, .contador = "life"};
  d.contadores[COMANDANTE].efecto.contador = "poison";   // poison ya tiene efecto
  COMPROBAR(da(d, ReglaJuego::Efecto, COMANDANTE));
}

// La meta (paso 49): las reglas Meta, InicioMeta, MetaRara y FinGanar, y lo que añade a
// AjusteInicio y SubirMalo. Sobre Magic, con una meta en el impuesto (0..20, sin letal,
// activable) o en las vidas (el principal también puede tenerla).
static DefinicionJuego magic_con_meta(int contador, CuandoLetal cuando, int meta) {
  DefinicionJuego d = magic();
  d.ganar = FinGanar::CualquierMeta;
  d.contadores[contador].gana = cuando;
  d.contadores[contador].meta = meta;
  d.contadores[contador].subir_es_malo = false;
  return d;
}

// Los juegos de prueba de pruebas/juegos/, leídos una vez.
static const DefinicionJuego &carrera() {
  static JuegoCargado s;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/carrera.json", s);
  leido = true;
  return s.def;
}
static const DefinicionJuego &premios() {
  static JuegoCargado s;
  static bool leido = false;
  if (!leido) juego_de_fichero("pruebas/juegos/premios.json", s);
  leido = true;
  return s.def;
}

static void prueba_meta() {
  // Los que valen: los dos juegos de prueba, una meta en el impuesto y otra en el
  // principal (sin letal; por debajo, lejos del inicio y de los inicios elegibles).
  COMPROBAR(da(carrera(), ReglaJuego::Ninguna));
  COMPROBAR(aspecto_validar(carrera()).vale());
  COMPROBAR(da(premios(), ReglaJuego::Ninguna));
  COMPROBAR(aspecto_validar(premios()).vale());
  constexpr CuandoLetal MAS = CuandoLetal::IgualOMas, MENOS = CuandoLetal::IgualOMenos;
  COMPROBAR(da(magic_con_meta(IMPUESTO, MAS, 10), ReglaJuego::Ninguna));
  COMPROBAR(da(magic_con_meta(IMPUESTO, MAS, 20), ReglaJuego::Ninguna));
  DefinicionJuego d = magic_con_meta(VIDAS, MENOS, -50);
  d.contadores[VIDAS].letal = CuandoLetal::Nunca;
  COMPROBAR(da(d, ReglaJuego::Ninguna));

  // Meta: fuera del rango (0..20).
  COMPROBAR(da(magic_con_meta(IMPUESTO, MAS, 21), ReglaJuego::Meta, IMPUESTO));
  COMPROBAR(da(magic_con_meta(IMPUESTO, MENOS, -1), ReglaJuego::Meta, IMPUESTO));
  // InicioMeta: empieza en 0, ya en la meta.
  COMPROBAR(da(magic_con_meta(IMPUESTO, MAS, 0), ReglaJuego::InicioMeta, IMPUESTO));
  COMPROBAR(da(magic_con_meta(IMPUESTO, MENOS, 5), ReglaJuego::InicioMeta, IMPUESTO));
  {
    // Premios con start 0 (y su ajuste igual): también empezaría ganado.
    d = premios();
    d.contadores[0].inicio = 0;
    d.contadores[0].ajuste.de_serie = 0;
    COMPROBAR(da(d, ReglaJuego::InicioMeta, 0));
  }
  // MetaRara: meta y letal en el mismo contador (el veneno), o meta en uno por rival.
  COMPROBAR(da(magic_con_meta(VENENO, MAS, 5), ReglaJuego::MetaRara, VENENO));
  d = magic_con_meta(COMANDANTE, MAS, 15);
  d.contadores[COMANDANTE].letal = CuandoLetal::Nunca;
  COMPROBAR(da(d, ReglaJuego::MetaRara, COMANDANTE));
  // AjusteInicio: un inicio que se puede elegir en FORMATO, en la meta. Las vidas sin
  // letal, con meta >= 100: el ajuste llega a 999. Con el ajuste hasta 99, vale.
  d = magic_con_meta(VIDAS, MAS, 100);
  d.contadores[VIDAS].letal = CuandoLetal::Nunca;
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, VIDAS));
  d.contadores[VIDAS].ajuste.maximo = 99;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  // Y premios con el ajuste desde 0 (empezar con 0 premios es haber ganado).
  d = premios();
  d.contadores[0].ajuste.minimo = 0;
  COMPROBAR(da(d, ReglaJuego::AjusteInicio, 0));
  // SubirMalo: rising_is_bad con meta (como con letal: ya lo decide ella).
  d = magic_con_meta(IMPUESTO, MAS, 10);
  d.contadores[IMPUESTO].subir_es_malo = true;
  COMPROBAR(da(d, ReglaJuego::SubirMalo, IMPUESTO));
  // FinGanar: una meta sin "end.win"; y "end.win" sin ninguna meta. Va con el juego, no
  // con un contador.
  d = magic_con_meta(IMPUESTO, MAS, 10);
  d.ganar = FinGanar::Nunca;
  COMPROBAR(da(d, ReglaJuego::FinGanar));
  d = magic();
  d.ganar = FinGanar::CualquierMeta;
  COMPROBAR(da(d, ReglaJuego::FinGanar));
  d = carrera();
  d.ganar = FinGanar::Nunca;
  COMPROBAR(da(d, ReglaJuego::FinGanar));
}

static void prueba_presets() {
  DefinicionJuego d = magic();
  d.n_presets = PRESETS_MAX + 1;
  COMPROBAR(da(d, ReglaJuego::NumPresets));

  d = magic();
  d.presets[1].id = "commander";
  COMPROBAR(da(d, ReglaJuego::IdPreset, -1, 1));
  d.presets[1].id = "";
  COMPROBAR(da(d, ReglaJuego::IdPreset, -1, 1));

  // El nombre (paso 65): de 1 a JUEGO_NOMBRE_MAX bytes de 0x20 a 0x5F y sin repetir.
  d = magic();
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.presets[1].nombre.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::NombrePreset, -1, 1));
  d.presets[1].nombre.t = "";
  COMPROBAR(da(d, ReglaJuego::NombrePreset, -1, 1));
  d.presets[1].nombre.t = "COMMANDER";   // el del otro
  COMPROBAR(da(d, ReglaJuego::NombrePreset, -1, 1));
  d.presets[1].nombre.t = "ESTANDARES";   // 10: cabe
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.presets[1].nombre.t = "ESTANDARESX";   // 11
  COMPROBAR(da(d, ReglaJuego::NombrePreset, -1, 1));
  d.presets[1].nombre.t = "estandar";   // minúsculas: fuera de 0x20-0x5F
  COMPROBAR(da(d, ReglaJuego::NombrePreset, -1, 1));

  d = magic();
  d.presets[0].jugadores = 5;
  COMPROBAR(da(d, ReglaJuego::PresetJugadores, -1, 0));

  d = magic();
  d.presets[0].valores[0].contador = "mana";
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));
  d = magic();
  d.presets[0].valores[1].contador = "life";   // repetido
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));
  d = magic();
  d.presets[0].valores[0].valor = 0;   // fuera del ajuste de VIDAS (1..999)
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));
  d = magic();
  d.presets[1].valores[2].valor = 2;   // ni SÍ ni NO
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 1));
  d = magic();
  d.contadores[VENENO].ajuste = {};   // sin ajuste, pero el preset lo lleva
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));

  d = magic();
  d.presets[1].n_valores = 3;   // sin "commander"
  COMPROBAR(da(d, ReglaJuego::PresetIncompleto, -1, 1));
}

// Paso 68: atribuible (en Magic, VIDAS y VENENO); no con por rival, que ya lo es.
static void prueba_atribuible() {
  DefinicionJuego d = magic();
  COMPROBAR(d.contadores[VIDAS].atribuible && d.contadores[VENENO].atribuible);
  COMPROBAR(!d.contadores[IMPUESTO].atribuible && !d.contadores[COMANDANTE].atribuible);
  d.contadores[IMPUESTO].atribuible = true;   // sin letal: vale (lo malo es subir)
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.contadores[COMANDANTE].atribuible = true;
  COMPROBAR(da(d, ReglaJuego::Atribuible, COMANDANTE));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::Atribuible), "Attributable"));
}

// Desde el paso 73 no hay tope de filas (ReglaJuego::Filas y JUEGO_FILAS_MAX se borraron): con
// 6 contadores, dos por rival y 4 jugadores salen 10 filas y vale (NumContadores sigue limitando
// los contadores, no las filas).
static void prueba_filas() {
  static_assert(CONTADORES_MAX == 6, "revisar los casos");
  DefinicionJuego d = magic();
  d.n_presets = 0;
  d.n_marcadores = 0;   // paso 70: con 6 contadores no caben los 4 de Magic (RadialSlots)
  d.n_contadores = 6;   // VIDAS, VENENO, IMPUESTO, COMANDANTE (por rival: 3 filas) y dos más
  static const char *const IDS[] = {"c4", "c5"};
  for (int c = 4; c < 6; c++) {
    d.contadores[c] = d.contadores[VENENO];
    d.contadores[c].id = IDS[c - 4];
  }
  COMPROBAR(da(d, ReglaJuego::Ninguna));   // 8 filas con 4 jugadores
  d.contadores[4].por_rival = true;   // 10 filas con 4 jugadores
  d.contadores[4].atribuible = false; // (la copia de VENENO lo es: con por rival, no vale)
  COMPROBAR(d.jugadores.maximo == 4);
  COMPROBAR(da(d, ReglaJuego::Ninguna));
}

// Cualquier nombre que pase la regla (de 1 a JUEGO_NOMBRE_MAX bytes de 0x20 a 0x5F)
// cabe en los 280 px de una página del menú con la Montserrat 24 (pagina_menu.h), con
// el peor kerning entre cada par de letras; y con uno más ya no cabría con "W".
static void prueba_nombre_cabe() {
  constexpr int ANCHO = 280;
  int peor_par = 0;    // lo más que avanza una letra seguida de otra
  int peor_sola = 0;   // lo más que avanza la última (sin kerning)
  for (uint32_t a = 0x20; a <= 0x5F; a++) {
    const int sola = fuente_avance(montserrat_texto_24, a, 0);
    COMPROBAR(sola >= 0);   // la fuente tiene todas
    if (sola > peor_sola) peor_sola = sola;
    for (uint32_t b = 0x20; b <= 0x5F; b++) {
      const int par = fuente_avance(montserrat_texto_24, a, b);
      if (par > peor_par) peor_par = par;
    }
  }
  COMPROBAR((JUEGO_NOMBRE_MAX - 1) * peor_par + peor_sola <= ANCHO);
  const std::string w(JUEGO_NOMBRE_MAX + 1, 'W');
  COMPROBAR(fuente_ancho(montserrat_texto_24, w.c_str()) > ANCHO);
  const std::string w10(JUEGO_NOMBRE_MAX, 'W');
  COMPROBAR(fuente_ancho(montserrat_texto_24, w10.c_str()) <= ANCHO);
}

static void prueba_textos_reglas() {
  // Cada regla tiene su texto y su nombre (una palabra, sin espacios: lo lee una máquina
  // en el Serial), sin "?".
  for (int r = 0; r <= static_cast<int>(ReglaJuego::Formato); r++) {
    COMPROBAR(!igual(juego_regla_texto(static_cast<ReglaJuego>(r)), "?"));
    const char *nombre = juego_regla_nombre(static_cast<ReglaJuego>(r));
    COMPROBAR(!igual(nombre, "?") && std::strchr(nombre, ' ') == nullptr);
    COMPROBAR(std::strlen(nombre) < 20);   // CATALOGO_FALLO_TAM
  }
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::IdForma), "IdInvalid"));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::PresetIncompleto), "PresetIncomplete"));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::FinGanar), "EndWin"));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::MetaRara), "WinningConflict"));
  for (int r = 0; r <= static_cast<int>(ReglaAspecto::TonoDesconocido); r++) {
    const char *nombre = aspecto_regla_nombre(static_cast<ReglaAspecto>(r));
    COMPROBAR(!igual(nombre, "?") && std::strchr(nombre, ' ') == nullptr);
  }
  COMPROBAR(igual(juego_regla_texto(ReglaJuego::Ninguna), "vale"));
  for (int r = 0; r <= static_cast<int>(ReglaAspecto::TonoDesconocido); r++) {
    COMPROBAR(!igual(aspecto_regla_texto(static_cast<ReglaAspecto>(r)), "?"));
  }
}

// Los marcadores (paso 70): Magic sin los suyos y con los de prueba (una marca que suma al
// impuesto, un estado de dos valores y un sí/no), y una regla rota cada vez.
static DefinicionJuego con_marcadores() {
  DefinicionJuego d = magic();
  d.n_marcadores = 3;
  DefMarcador &a = d.marcadores[0];
  a = DefMarcador{};
  a.id = "monarch";
  a.tipo = TipoMarcador::Marca;
  a.nombre.t = "MONARCA";
  a.icono = "star";
  a.tono = "gold";
  a.suma = {"tax", 2};
  DefMarcador &b = d.marcadores[1];
  b = DefMarcador{};
  b.id = "daynight";
  b.tipo = TipoMarcador::Estado;
  b.nombre.t = "DIA Y NOCHE";
  b.valores[0] = {{"DIA"}, "sun", "gold"};
  b.valores[1] = {{"NOCHE"}, "moon", "lilac"};
  b.n_valores = 2;
  DefMarcador &c = d.marcadores[2];
  c = DefMarcador{};
  c.id = "blessing";
  c.tipo = TipoMarcador::SiNo;
  c.nombre.t = "BENDICION";
  c.icono = "gem";
  c.tono = "mint";
  return d;
}

static void prueba_marcadores() {
  COMPROBAR(da(con_marcadores(), ReglaJuego::Ninguna));
  DefinicionJuego d = magic();
  d.n_marcadores = 0;
  COMPROBAR(da(d, ReglaJuego::Ninguna));

  // MarkerCount: más de MARCADORES_MAX (o un número negativo).
  d = con_marcadores();
  d.n_marcadores = MARCADORES_MAX + 1;
  COMPROBAR(da(d, ReglaJuego::NumMarcadores));
  d.n_marcadores = -1;
  COMPROBAR(da(d, ReglaJuego::NumMarcadores));
  // RadialSlots: 4 contadores + 4 marcadores, justo; 5 + 4, no.
  d = con_marcadores();
  d.marcadores[3] = d.marcadores[2];
  d.marcadores[3].id = "other";
  d.n_marcadores = 4;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.contadores[4] = d.contadores[VENENO];
  d.contadores[4].id = "c4";
  d.n_contadores = 5;
  d.n_presets = 0;
  COMPROBAR(da(d, ReglaJuego::HuecosRadial));
  // MarkerId: vacío, repetido o el de un contador.
  d = con_marcadores();
  d.marcadores[1].id = "";
  COMPROBAR(da(d, ReglaJuego::IdMarcador, -1, -1, 1));
  d.marcadores[1].id = nullptr;
  COMPROBAR(da(d, ReglaJuego::IdMarcador, -1, -1, 1));
  d.marcadores[1].id = "monarch";
  COMPROBAR(da(d, ReglaJuego::IdMarcador, -1, -1, 1));
  d.marcadores[1].id = "poison";
  COMPROBAR(da(d, ReglaJuego::IdMarcador, -1, -1, 1));
  // MarkerText: el nombre, y el de cada valor, como un texto de contador.
  d = con_marcadores();
  d.marcadores[2].nombre.t = "";
  COMPROBAR(da(d, ReglaJuego::TextoMarcador, -1, -1, 2));
  d.marcadores[2].nombre.t = "bendicion";   // minúsculas: fuera de 0x20-0x5F
  COMPROBAR(da(d, ReglaJuego::TextoMarcador, -1, -1, 2));
  d.marcadores[2].nombre.t = "ABCDEFGHIJKLM";   // 13 bytes
  COMPROBAR(da(d, ReglaJuego::TextoMarcador, -1, -1, 2));
  d = con_marcadores();
  d.marcadores[1].valores[1].nombre.t = nullptr;
  COMPROBAR(da(d, ReglaJuego::TextoMarcador, -1, -1, 1));
  // MarkerLook: icono o tono vacío (en un estado, los de cada valor).
  d = con_marcadores();
  d.marcadores[0].icono = "";
  COMPROBAR(da(d, ReglaJuego::AspectoMarcador, -1, -1, 0));
  d = con_marcadores();
  d.marcadores[1].valores[0].tono = nullptr;
  COMPROBAR(da(d, ReglaJuego::AspectoMarcador, -1, -1, 1));
  // StateValues: de 1 a MARCADOR_VALORES_MAX en un estado; ninguno en lo demás.
  d = con_marcadores();
  d.marcadores[1].n_valores = 0;
  COMPROBAR(da(d, ReglaJuego::ValoresEstado, -1, -1, 1));
  d.marcadores[1].n_valores = MARCADOR_VALORES_MAX + 1;
  COMPROBAR(da(d, ReglaJuego::ValoresEstado, -1, -1, 1));
  d = con_marcadores();
  d.marcadores[2].n_valores = 1;
  d.marcadores[2].valores[0] = {{"X"}, "sun", "gold"};
  COMPROBAR(da(d, ReglaJuego::ValoresEstado, -1, -1, 2));
  // MarkerAdds: solo en una marca, a un contador que existe y no es por rival, valor >= 1, y
  // el inicio más alto con todo lo que suman, dentro del rango.
  d = con_marcadores();
  d.marcadores[2].suma = {"tax", 1};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 2));
  d = con_marcadores();
  d.marcadores[0].suma = {"gold", 1};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));
  d.marcadores[0].suma = {"commander", 1};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));
  d.marcadores[0].suma = {"tax", 0};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));
  d.marcadores[0].suma = {"tax", IMPUESTO_MAX};   // impuesto 0..20, de 0: justo
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.marcadores[0].suma = {"tax", IMPUESTO_MAX + 1};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));
  // Dos marcas al mismo contador: cuenta la suma de las dos.
  d = con_marcadores();
  d.marcadores[0].suma = {"tax", 10};
  d.marcadores[3] = d.marcadores[0];
  d.marcadores[3].id = "other";
  d.n_marcadores = 4;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.marcadores[3].suma.valor = 11;
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));
  // Las vidas se ajustan hasta 999 en FORMATO: cuenta ese inicio, no el de serie (40).
  d = con_marcadores();
  d.marcadores[0].suma = {"life", 1};
  COMPROBAR(da(d, ReglaJuego::SumaMarcador, -1, -1, 0));

  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::NumMarcadores), "MarkerCount"));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::HuecosRadial), "RadialSlots"));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::SumaMarcador), "MarkerAdds"));

  // El aspecto: los nombres de S_ICONOS y S_TONOS, también en cada valor.
  COMPROBAR(aspecto_validar(con_marcadores()).vale());
  d = con_marcadores();
  d.marcadores[0].icono = "unicorn";
  ErrorAspecto e = aspecto_validar(d);
  COMPROBAR(e.regla == ReglaAspecto::IconoDesconocido && e.marcador == 0 && e.contador == -1);
  d = con_marcadores();
  d.marcadores[1].valores[1].tono = "rainbow";
  e = aspecto_validar(d);
  COMPROBAR(e.regla == ReglaAspecto::TonoDesconocido && e.marcador == 1);
  d = con_marcadores();
  d.marcadores[2].tono = "rainbow";
  e = aspecto_validar(d);
  COMPROBAR(e.regla == ReglaAspecto::TonoDesconocido && e.marcador == 2);
}

static void prueba_aspecto() {
  IconoMenu icono = IconoMenu::Ninguno;
  COMPROBAR(aspecto_icono("heart", icono) && icono == IconoMenu::Corazon);
  COMPROBAR(aspecto_icono("drop", icono) && icono == IconoMenu::Gota);
  COMPROBAR(aspecto_icono("pip", icono) && icono == IconoMenu::Impuesto);
  COMPROBAR(aspecto_icono("crown", icono) && icono == IconoMenu::Corona);
  COMPROBAR(aspecto_icono("skull", icono) && icono == IconoMenu::Calavera);
  COMPROBAR(aspecto_icono("sun", icono) && icono == IconoMenu::Sol);
  COMPROBAR(aspecto_icono("die", icono) && icono == IconoMenu::Dado);
  COMPROBAR(aspecto_icono("crown", icono) && icono == IconoMenu::Corona);
  COMPROBAR(!aspecto_icono("unicorn", icono) && icono == IconoMenu::Corona);   // sin tocar
  COMPROBAR(!aspecto_icono(nullptr, icono));
  TonoContador tono = TonoContador::Letal;
  COMPROBAR(aspecto_tono("neutral", tono) && tono == TonoContador::Vidas);
  COMPROBAR(aspecto_tono("poison", tono) && tono == TonoContador::Veneno);
  COMPROBAR(aspecto_tono("tax", tono) && tono == TonoContador::Impuesto);
  COMPROBAR(aspecto_tono("commander", tono) && tono == TonoContador::Comandante);
  COMPROBAR(!aspecto_tono("lethal", tono) && tono == TonoContador::Comandante);
  COMPROBAR(!aspecto_tono(nullptr, tono));
  COMPROBAR(aspecto_tono("sky", tono) && tono == TonoContador::Cielo);
  COMPROBAR(aspecto_tono("sand", tono) && tono == TonoContador::Arena);

  // Los 52 iconos y los 12 tonos del catálogo de la web (pasos 44 y 79): cada nombre se resuelve
  // y da un valor distinto de los demás (y ninguno, Ninguno ni Letal).
  COMPROBAR(aspecto_icono_nombre(-1) == nullptr && aspecto_icono_nombre(ASPECTO_ICONOS) == nullptr);
  COMPROBAR(aspecto_tono_nombre(-1) == nullptr && aspecto_tono_nombre(ASPECTO_TONOS) == nullptr);
  IconoMenu iconos[ASPECTO_ICONOS];
  for (int i = 0; i < ASPECTO_ICONOS; i++) {
    COMPROBAR(aspecto_icono_nombre(i) != nullptr);
    iconos[i] = IconoMenu::Ninguno;
    COMPROBAR(aspecto_icono(aspecto_icono_nombre(i), iconos[i]));
    COMPROBAR(iconos[i] != IconoMenu::Ninguno);
    for (int k = 0; k < i; k++) {
      COMPROBAR(iconos[k] != iconos[i] && !igual(aspecto_icono_nombre(k), aspecto_icono_nombre(i)));
    }
  }
  TonoContador tonos[ASPECTO_TONOS];
  for (int i = 0; i < ASPECTO_TONOS; i++) {
    COMPROBAR(aspecto_tono_nombre(i) != nullptr);
    tonos[i] = TonoContador::Letal;
    COMPROBAR(aspecto_tono(aspecto_tono_nombre(i), tonos[i]));
    COMPROBAR(tonos[i] != TonoContador::Letal);
    for (int k = 0; k < i; k++) {
      COMPROBAR(tonos[k] != tonos[i] && !igual(aspecto_tono_nombre(k), aspecto_tono_nombre(i)));
    }
  }

  COMPROBAR(aspecto_validar(magic()).vale());
  DefinicionJuego d = magic();
  d.contadores[VENENO].icono = "unicorn";
  ErrorAspecto e = aspecto_validar(d);
  COMPROBAR(e.regla == ReglaAspecto::IconoDesconocido && e.contador == VENENO);
  d = magic();
  d.contadores[COMANDANTE].tono = "rainbow";
  e = aspecto_validar(d);
  COMPROBAR(e.regla == ReglaAspecto::TonoDesconocido && e.contador == COMANDANTE);
}

// Paso 70.1 (formato 7): el ajuste de un marcador (solo SÍ/NO), los marcadores en los modos y el
// orden común.
static void prueba_ajuste_y_orden() {
  // El ajuste: sin él o Activable con 0/1; Inicio, nunca (ToggleDefault).
  DefinicionJuego d = con_marcadores();
  d.marcadores[1].ajuste = {TipoAjuste::Activable, 0, 0, 1, 1};
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.marcadores[1].ajuste.de_serie = 2;
  COMPROBAR(da(d, ReglaJuego::AjusteActivable, -1, -1, 1));
  d.marcadores[1].ajuste = {TipoAjuste::Inicio, 0, 1, 1, 0};
  COMPROBAR(da(d, ReglaJuego::AjusteActivable, -1, -1, 1));

  // Los modos: un marcador con ajuste, por su id, con 0/1. Opcional (no es PresetIncomplete).
  d = con_marcadores();
  d.marcadores[0].ajuste = {TipoAjuste::Activable, 0, 0, 1, 0};
  PresetJuego &p = d.presets[0];
  p.valores[p.n_valores++] = {"monarch", 1};
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  p.valores[p.n_valores - 1].valor = 2;   // ni SÍ ni NO
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));
  p.valores[p.n_valores - 1] = {"daynight", 1};   // sin ajuste
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));
  p.valores[p.n_valores - 1] = {"monarch", 0};
  p.valores[p.n_valores++] = {"monarch", 1};   // repetido
  COMPROBAR(da(d, ReglaJuego::PresetValor, -1, 0));

  // El orden: cada contador y marcador una vez, el principal el primero.
  d = con_marcadores();
  const ElementoJuego vidas{TipoElemento::Contador, VIDAS};
  const ElementoJuego orden[] = {vidas,
                                 {TipoElemento::Marcador, 0},
                                 {TipoElemento::Contador, VENENO},
                                 {TipoElemento::Marcador, 2},
                                 {TipoElemento::Contador, IMPUESTO},
                                 {TipoElemento::Contador, COMANDANTE},
                                 {TipoElemento::Marcador, 1}};
  for (const ElementoJuego &e : orden) d.orden[d.n_orden++] = e;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  DefinicionJuego mal = d;
  mal.n_orden--;   // sin el estado
  COMPROBAR(da(mal, ReglaJuego::OrdenIds));
  mal = d;
  mal.orden[6] = {TipoElemento::Marcador, 0};   // el monarca, dos veces
  COMPROBAR(da(mal, ReglaJuego::OrdenIds));
  mal = d;
  mal.orden[6] = {TipoElemento::Contador, -1};   // un id que no es de nadie
  COMPROBAR(da(mal, ReglaJuego::OrdenIds));
  mal = d;
  mal.orden[0] = d.orden[2];   // VENENO el primero
  mal.orden[2] = vidas;
  COMPROBAR(da(mal, ReglaJuego::OrdenIds));
  mal = d;
  mal.orden[0] = d.orden[1];   // un marcador el primero
  mal.orden[1] = vidas;
  COMPROBAR(da(mal, ReglaJuego::OrdenIds));

  // Sin "order", el de serie: los contadores y luego los marcadores.
  ElementoJuego out[JUEGO_ORDEN_MAX];
  const DefinicionJuego serie = con_marcadores();
  COMPROBAR(juego_orden(serie, out) == 7);
  COMPROBAR(out[0] == vidas && out[3] == (ElementoJuego{TipoElemento::Contador, COMANDANTE}));
  COMPROBAR(out[4] == (ElementoJuego{TipoElemento::Marcador, 0}));
  COMPROBAR(out[6] == (ElementoJuego{TipoElemento::Marcador, 2}));
  COMPROBAR(juego_orden(d, out) == 7 && out[1] == (ElementoJuego{TipoElemento::Marcador, 0}));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::OrdenIds), "OrderIds"));
}

// El formato (paso 76): uno mayor que el de la placa no vale, y es la primera regla que se mira
// (aunque haya otra rota); el mismo, uno menor o una definición que no viene de un JSON (0) valen.
static void prueba_formato() {
  DefinicionJuego d = magic();
  COMPROBAR(juego_formato_actual() == 9);   // el de la placa (paso 85.2)
  COMPROBAR(d.formato == 8 && da(d, ReglaJuego::Ninguna));   // el JSON de prueba sigue en 8
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.formato = juego_formato_actual() - 1;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d.formato = 0;
  COMPROBAR(da(d, ReglaJuego::Ninguna));
  d = magic();
  d.formato = juego_formato_actual() + 1;
  COMPROBAR(da(d, ReglaJuego::Formato));
  d.id = "";   // otra regla rota: Formato va antes
  COMPROBAR(da(d, ReglaJuego::Formato));
  COMPROBAR(igual(juego_regla_nombre(ReglaJuego::Formato), "Format"));
}

int main() {
  prueba_formato();
  prueba_vale();
  prueba_juego();
  prueba_contadores();
  prueba_ajustes_y_efectos();
  prueba_meta();
  prueba_presets();
  prueba_filas();
  prueba_atribuible();
  prueba_nombre_cabe();
  prueba_textos_reglas();
  prueba_aspecto();
  prueba_marcadores();
  prueba_ajuste_y_orden();
  return comprobar_resumen("prueba_juego_validar");
}
