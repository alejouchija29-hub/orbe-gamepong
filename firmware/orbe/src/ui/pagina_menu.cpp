// pagina_menu.cpp — Lo que pinta una opción de un menú a pantalla completa, sin LVGL.
// Las medidas de los textos y de los puntos están en pagina_menu.h.

#include "pagina_menu.h"

#include "nombre_jugador.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

#include "../app/impresora_recordada.h"   // IMPRESORA_NOMBRE_MAX
#include "../app/version.h"     // ORBE_VERSION
#include "aspecto_contador.h"   // aspecto_icono()
#include "herramientas.h"       // dado_rotulo()
#include "mesa.h"               // MESA_BATERIA_ARRIBA
#include "textos.h"

// Los círculos de COLORES y la fila de la paleta quedan por encima de la batería (su
// etiqueta, en lv_layer_top(), empieza justo debajo de MESA_BATERIA_ARRIBA), con 4 px de
// aire, y dentro del hueco del valor y del anillo (ver pagina_menu.h).
static_assert(PAGINA_CIRCULOS_Y + PAGINA_CIRCULO_R <= MESA_BATERIA_ARRIBA - 4,
              "los circulos de COLORES pisan la bateria");
static_assert(PAGINA_PALETA_Y + PAGINA_PALETA_R_ACTUAL <= MESA_BATERIA_ARRIBA - 4,
              "la fila de la paleta pisa la bateria");
static_assert(PAGINA_CIRCULO_PASO % 2 == 0 && PAGINA_PALETA_PASO % 2 == 0,
              "con un paso impar los centros no salen enteros");

// Los "Jn" de los círculos, con strcmp: lo que haya tras el '\0' no cuenta.
static bool s_circulo_rotulos_iguales(const PaginaMenu &a, const PaginaMenu &b) {
  for (int j = 0; j < JUGADORES_MAX; j++) {
    if (strcmp(a.circulo_rotulo[j], b.circulo_rotulo[j]) != 0) return false;
  }
  return true;
}

bool PaginaMenu::operator==(const PaginaMenu &o) const {
  return seccion == o.seccion && jugador == o.jugador && color == o.color && icono == o.icono &&
         strcmp(rotulo, o.rotulo) == 0 &&
         detalle == o.detalle && strcmp(texto, o.texto) == 0 &&
         strcmp(texto2, o.texto2) == 0 && strcmp(aviso, o.aviso) == 0 &&
         strcmp(pie, o.pie) == 0 &&
         nivel == o.nivel &&
         niveles == o.niveles && opciones == o.opciones && seleccion == o.seleccion &&
         circulos == o.circulos &&
         memcmp(circulo_color, o.circulo_color, sizeof circulo_color) == 0 &&
         s_circulo_rotulos_iguales(*this, o) &&
         paleta == o.paleta && paleta_actual == o.paleta_actual &&
         memcmp(paleta_ocupado, o.paleta_ocupado, sizeof paleta_ocupado) == 0 &&
         giro == o.giro && flecha_menos == o.flecha_menos && flecha_mas == o.flecha_mas &&
         pista == o.pista && grafica == o.grafica &&
         strcmp(casillas, o.casillas) == 0 && casilla == o.casilla &&
         strcmp(ficha, o.ficha) == 0 && strcmp(toca, o.toca) == 0 &&
         strcmp(mantener, o.mantener) == 0 && plazo == o.plazo &&
         talla_rotulo == o.talla_rotulo && talla_valor == o.talla_valor &&
         talla_pie == o.talla_pie && progreso == o.progreso;
}

int pagina_talla_que_cabe(const char *t, AnchoTexto ancho, int max_px) {
  if (ancho == nullptr) return PAGINA_TALLAS_ROTULO[0];
  for (int talla : PAGINA_TALLAS_ROTULO) {
    const int px = ancho(t, talla);
    if (px > 0 && px <= max_px) return talla;
  }
  return 14;
}

int pagina_progreso_grados(float progreso) {
  if (!(progreso > 0.0f)) return 0;   // también NaN
  if (progreso >= 1.0f) return PAGINA_PLAZO_GRADOS;
  return static_cast<int>(lroundf(progreso * PAGINA_PLAZO_GRADOS));
}

const char *pagina_fallo_texto(FalloTrabajo f, Idioma i) {
  switch (f) {
    case FalloTrabajo::Ninguno: return "";
    case FalloTrabajo::NoEncontrada: return texto(Texto::FalloNoEncontrada, i);
    case FalloTrabajo::SinPapel: return texto(Texto::FalloSinPapel, i);
    case FalloTrabajo::Cortada: return texto(Texto::FalloCortada, i);
    case FalloTrabajo::SinSeguir: return texto(Texto::FalloSinSeguir, i);
    case FalloTrabajo::Directo: return texto(Texto::FalloDirecto, i);
    case FalloTrabajo::Memoria: return texto(Texto::FalloMemoria, i);
    case FalloTrabajo::Ilegible: return texto(Texto::FalloIlegible, i);
    case FalloTrabajo::WebConectada: return texto(Texto::FalloWebConectada, i);
  }
  return "";
}

void pagina_nombre_impresora(const char *nombre, char (&salida)[PAGINA_TEXTO_TAM]) {
  static_assert(IMPRESORA_NOMBRE_MAX < PAGINA_TEXTO_TAM, "el nombre de la impresora no cabe");
  int n = 0;
  if (nombre != nullptr) {
    for (; n < IMPRESORA_NOMBRE_MAX && nombre[n] != '\0'; n++) {
      char c = nombre[n];
      if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
      salida[n] = c >= 0x20 && c <= 0x5F ? c : '?';
    }
  }
  salida[n] = '\0';
}

void pagina_poner_pista(PaginaMenu &p) {
  p.pista = p.flecha_menos != FlechaGiro::Ninguna;
}

void pagina_pista_punta(int lado, PuntoPista (&p)[3]) {
  constexpr double GRADO = 3.14159265358979323846 / 180.0;
  const double a = (lado == 0 ? PAGINA_PISTA_INICIO : PAGINA_PISTA_FIN) * GRADO;
  // El extremo del arco y la dirección en la que sigue (la tangente, hacia fuera del arco):
  // en el de inicio, hacia donde bajan los grados; en el de fin, hacia donde suben.
  const double tx = PAGINA_PISTA_R * cos(a);
  const double ty = PAGINA_PISTA_R * sin(a);
  const double signo = lado == 0 ? -1.0 : 1.0;
  const double ux = -sin(a) * signo;
  const double uy = cos(a) * signo;
  // Las alas salen del extremo hacia atrás (-u), giradas ±PAGINA_PISTA_ALA_ANGULO.
  const double g = PAGINA_PISTA_ALA_ANGULO * GRADO;
  const double ala1x = -(ux * cos(g) - uy * sin(g));
  const double ala1y = -(ux * sin(g) + uy * cos(g));
  const double ala2x = -(ux * cos(-g) - uy * sin(-g));
  const double ala2y = -(ux * sin(-g) + uy * cos(-g));
  p[0] = {static_cast<int>(lround(tx + PAGINA_PISTA_ALA * ala1x)),
          static_cast<int>(lround(ty + PAGINA_PISTA_ALA * ala1y))};
  p[1] = {static_cast<int>(lround(tx)), static_cast<int>(lround(ty))};
  p[2] = {static_cast<int>(lround(tx + PAGINA_PISTA_ALA * ala2x)),
          static_cast<int>(lround(ty + PAGINA_PISTA_ALA * ala2y))};
}

// La flecha de un lado según lo que haría girar hacia él (paso 53.5): encendida si
// cambiaría algo; si no, el tope, apagada.
static FlechaGiro s_flecha(ResultadoAjuste r) {
  return r == ResultadoAjuste::Cambio ? FlechaGiro::Encendida : FlechaGiro::Apagada;
}

// Las dos flechas de p con lo que darían -1 y +1. Si ninguno de los dos pide nada
// (SinCambio: una fila sin ajuste), sin flechas.
static void s_flechas(PaginaMenu &p, ResultadoAjuste menos, ResultadoAjuste mas) {
  if (menos == ResultadoAjuste::SinCambio && mas == ResultadoAjuste::SinCambio) return;
  p.flecha_menos = s_flecha(menos);
  p.flecha_mas = s_flecha(mas);
}

int pagina_rueda_y(DetallePagina d) {
  switch (d) {
    case DetallePagina::Nombre: return PAGINA_RUEDA_Y_NOMBRE;
    case DetallePagina::Nivel: return PAGINA_SEGMENTOS_Y;
    default: break;
  }
  return PAGINA_RUEDA_Y_VALOR;
}

int pagina_rueda_x(int ancho) {
  if (ancho < 0) ancho = 0;
  const int x = (ancho + 1) / 2 + PAGINA_RUEDA_HUECO + PAGINA_RUEDA_FONDO / 2 +
                PAGINA_RUEDA_TRAZO / 2;
  return x < PAGINA_RUEDA_X ? x : PAGINA_RUEDA_X;
}

// Una página con ese rótulo, un detalle (un subtítulo o un valor) y los puntos de c.
// snprintf recorta y siempre pone el '\0'.
static PaginaMenu s_pagina(const char *rotulo, SeccionMenu seccion, IconoMenu icono,
                           DetallePagina detalle, const char *texto, const Carrusel &c) {
  PaginaMenu p;
  p.seccion = seccion;
  p.icono = icono;
  snprintf(p.rotulo, sizeof p.rotulo, "%s", rotulo);
  p.detalle = detalle;
  snprintf(p.texto, sizeof p.texto, "%s", texto);
  p.opciones = c.opciones();
  p.seleccion = c.seleccion();
  return p;
}

// La de una opción de un menú, con su rótulo en el idioma i y subtítulo.
static PaginaMenu s_pagina(OpcionMenu o, SeccionMenu seccion, IconoMenu icono,
                           const char *subtitulo, const Carrusel &c, Idioma i) {
  return s_pagina(menu_rotulo(o, i), seccion, icono, DetallePagina::Subtitulo, subtitulo, c);
}

// La cifra de un jugador (j en 0..3) como carácter: con %d, GCC no sabe que cabe y avisa
// (-Wformat-truncation). j fuera de rango se acota.
static char s_cifra(int j) {
  return static_cast<char>('1' + std::clamp(j, 0, JUGADORES_MAX - 1));
}

// La inicial del nombre del jugador j de e o, sin nombre, su "Jn" (PrefijoJugador + cifra,
// textos.h): lo que llevan los círculos de JUGADORES y la ficha de cada jugador.
static void s_inicial(const ConfigPartida &e, int j, Idioma i,
                      char (&salida)[PAGINA_CIRCULO_ROTULO_TAM]) {
  if (e.nombres[j][0] != '\0') {
    snprintf(salida, sizeof salida, "%c", e.nombres[j][0]);
  } else {
    snprintf(salida, sizeof salida, "%s%c", texto(Texto::PrefijoJugador, i), s_cifra(j));
  }
}

PaginaMenu pagina_principal(const DefinicionJuego &def, OpcionMenu o,
                            const ConfigPartida &config, const Carrusel &c, Idioma i) {
  switch (o) {
    case OpcionMenu::Continuar:
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Play,
                      texto(Texto::ContinuarSubtitulo, i), c, i);
    case OpcionMenu::NuevaPartida: {
      // Paso 84.3: el juego y, debajo (texto2), el modo del config (o PERSONALIZADO, como
      // FORMATO › MODO); sin modos, solo el juego.
      PaginaMenu p = s_pagina(o, SeccionMenu::NuevaPartida, IconoMenu::Mas,
                              juego_texto(def.nombre), c, i);
      if (def.n_presets > 0) {
        char modo[MENU_ROTULO_TAM];
        fila_formato_valor(def, config, {TipoFilaFormato::Modo}, i, modo);
        snprintf(p.texto2, sizeof p.texto2, "%s", modo);
      }
      return p;
    }
    case OpcionMenu::Herramientas:
      return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::D20,
                      texto(Texto::HerramientasSubtitulo, i), c, i);
    case OpcionMenu::Formato:
      return s_pagina(o, SeccionMenu::Formato, IconoMenu::Cartas,
                      texto(Texto::FormatoSubtitulo, i), c, i);
    case OpcionMenu::Dispositivo:
      return s_pagina(o, SeccionMenu::Dispositivo, IconoMenu::Deslizadores,
                      texto(Texto::DispositivoSubtitulo, i), c, i);
    default:
      break;   // no está en el menú principal
  }
  return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Ninguno, "", c, i);
}

PaginaMenu pagina_herramientas(OpcionMenu o, TipoDado dado, int jugadores, const Carrusel &c,
                               Idioma i, int cuantos, const char *juego, int scrolls,
                               AnchoTexto ancho) {
  switch (o) {
    case OpcionMenu::Dado:
      // El dado elegido, y no "D4 A D20": dice cuál se tirará al entrar (se conserva
      // entre visitas, ver gestor_pantallas.h), sin entrar a mirarlo. "D20" es igual en
      // todos los idiomas.
      char rotulo[8];   // "D20" o "4D20"
      dado_rotulo_n(dado, cuantos, rotulo, sizeof rotulo);
      return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::D6, rotulo, c, i);
    case OpcionMenu::Moneda:
      return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::Moneda,
                      texto(Texto::MonedaSubtitulo, i), c, i);
    case OpcionMenu::Sorteo: {
      // "J1 A J4" ("P1 TO P4"): entre quiénes se sortea, de J1 al último de los que tendrá
      // la ruleta (los de la partida en curso o los de NUEVA PARTIDA; 0.56.1: antes era
      // siempre J4 y confundía con 2 o 3). jugadores se acota a [MESA_JUGADORES_MIN, JUGADORES_MAX].
      char sub[PAGINA_TEXTO_TAM];
      const char *jn = texto(Texto::PrefijoJugador, i);
      snprintf(sub, sizeof sub, "%s%c %s %s%c", jn, s_cifra(0), texto(Texto::SorteoHasta, i), jn,
               s_cifra(std::clamp(jugadores, MESA_JUGADORES_MIN, JUGADORES_MAX) - 1));
      return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::Ruleta, sub, c, i);
    }
    case OpcionMenu::Scrolls: {
      // Scrolls, fases 4 y 5: "MAGIC · 3" si cabe; si no, "3 SCROLLS"; sin ninguno, dos líneas.
      if (scrolls <= 0) {
        PaginaMenu p = s_pagina(o, SeccionMenu::Herramientas, IconoMenu::Scroll,
                                texto(Texto::SinScrolls, i), c, i);
        snprintf(p.texto2, sizeof p.texto2, "%s", texto(Texto::SinScrollsWeb, i));
        return p;
      }
      const int n = scrolls > 999 ? 999 : scrolls;
      char sub[PAGINA_TEXTO_TAM] = "";
      if (juego != nullptr && juego[0] != '\0' && ancho != nullptr) {
        snprintf(sub, sizeof sub, "%s \xC2\xB7 %d", juego, n);
        const int px = ancho(sub, 24);
        if (px <= 0 || px > PAGINA_ROTULO_ANCHO) sub[0] = '\0';
      }
      if (sub[0] == '\0') snprintf(sub, sizeof sub, "%d %s", n, texto(Texto::Scrolls, i));
      return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::Scroll, sub, c, i);
    }
    default:
      break;   // no está en HERRAMIENTAS
  }
  return s_pagina(o, SeccionMenu::Herramientas, IconoMenu::Ninguno, "", c, i);
}

void historial_subtitulo(int cambios, Idioma i, char *buf, size_t tam) {
  if (cambios <= 0) {
    snprintf(buf, tam, "%s", texto(Texto::SinCambios, i));
  } else {
    snprintf(buf, tam, "%d %s", cambios, texto(cambios == 1 ? Texto::CambioUno : Texto::Cambios, i));
  }
}

PaginaMenu pagina_pausa(OpcionMenu o, const Carrusel &c, Idioma i, int jugador, int numero,
                        int cambios) {
  switch (o) {
    case OpcionMenu::TurnoAnterior: {
      // "A J2 (T6)" / "TO P2 (T6)" (paso 59); con cambios que se deshacen (paso 60, decisión
      // 8b), "A J2 · 3 CAMBIOS" / "TO P2 · 3 CHANGES" (como mucho 999).
      char sub[PAGINA_TEXTO_TAM];
      if (cambios > 0) {
        const int n = cambios > 999 ? 999 : cambios;
        snprintf(sub, sizeof sub, "%s %s%c \xC2\xB7 %d %s", texto(Texto::SorteoHasta, i),
                 texto(Texto::PrefijoJugador, i), s_cifra(jugador), n,
                 texto(n == 1 ? Texto::CambioUno : Texto::Cambios, i));
        return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Deshacer, sub, c, i);
      }
      snprintf(sub, sizeof sub, "%s %s%c (T%d)", texto(Texto::SorteoHasta, i),
               texto(Texto::PrefijoJugador, i), s_cifra(jugador),
               (numero < 1 ? 1 : (numero > TURNOS_NUMERO_MAX ? TURNOS_NUMERO_MAX : numero)) % 1000);
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Deshacer, sub, c, i);
    }
    case OpcionMenu::Seguir:
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Play,
                      texto(Texto::SeguirSubtitulo, i), c, i);
    case OpcionMenu::Historial: {
      char sub[PAGINA_TEXTO_TAM];
      historial_subtitulo(cambios, i, sub, sizeof sub);
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Lista, sub, c, i);
    }
    case OpcionMenu::Contadores:
      // Paso 72.6: el icono y la sección de FORMATO › CONTADORES; el rótulo, el mismo
      // (menu_rotulo) y el subtítulo dice que es de esta partida, no de la próxima.
      return s_pagina(o, SeccionMenu::Formato, IconoMenu::Contadores,
                      texto(Texto::EnEstaPartida, i), c, i);
    case OpcionMenu::Reiniciar:
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Reiniciar,
                      texto(Texto::ReiniciarSubtitulo, i), c, i);
    case OpcionMenu::SalirAlMenu:
      // Es verdad: la pausa pide guardar_partida_ya al salir, y el menú queda en
      // CONTINUAR (ver gestor_pantallas.cpp).
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Casa,
                      texto(Texto::SalirAlMenuSubtitulo, i), c, i);
    case OpcionMenu::Descartar:
      // Tampoco engaña: se borra de la flash al momento, sin preguntar (paso 36).
      return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Papelera,
                      texto(Texto::DescartarSubtitulo, i), c, i);
    default:
      break;   // no está en la pausa
  }
  return s_pagina(o, SeccionMenu::Continuar, IconoMenu::Ninguno, "", c, i);
}

PaginaMenu pagina_fin(OpcionMenu o, const ResultadoPartida &r, const ConfigPartida &config,
                      const Carrusel &c, Idioma i, const char *duracion, int cambios,
                      AnchoTexto ancho) {
  const bool gana = r.estado == EstadoPartida::Gana;
  // Con ganador, la sección no se ve (mandan los colores del jugador); se deja Neutro
  // para que una página sin jugador nunca salga de otro color.
  const SeccionMenu seccion = SeccionMenu::Neutro;
  PaginaMenu p;
  switch (o) {
    case OpcionMenu::Resultado:
      if (gana) {
        // "JUGADOR 1" / "PLAYER 1": Jugador + " " + cifra (textos.h).
        // Paso 62: su nombre, si lo tiene y cabe en la 32 (ui/nombre_jugador).
        char rotulo[MENU_ROTULO_TAM];
        snprintf(rotulo, sizeof rotulo, "%s %c", texto(Texto::Jugador, i), s_cifra(r.ganador));
        const NombresVista nombres = nombres_vista(config, SitioNombre::Fin, ancho);
        if (nombres.con_nombre(r.ganador)) {
          snprintf(rotulo, sizeof rotulo, "%s", nombres.nombre[r.ganador]);
        }
        p = s_pagina(rotulo, seccion, IconoMenu::Corona, DetallePagina::Subtitulo,
                     texto(Texto::GanaSubtitulo, i), c);
      } else if (r.estado == EstadoPartida::Pierde) {
        // La partida de uno (paso 85.4): la calavera y "HAS PERDIDO", sin subtítulo (la duración, si
        // la hay, ocupa su sitio).
        p = s_pagina(texto(Texto::Pierde, i), seccion, IconoMenu::Calavera, DetallePagina::Subtitulo,
                     "", c);
      } else if (r.estado == EstadoPartida::Empate) {
        // Por la meta (paso 49), "EMPATE" solo: "NADIE EN PIE" no sería verdad. El
        // rótulo se queda en su sitio, el de las demás páginas del fin: al girar no
        // salta.
        const bool meta = r.causa == CausaFin::Meta;
        const char *sub = meta ? "" : texto(Texto::EmpateSubtitulo, i);
        p = s_pagina(texto(Texto::Empate, i), seccion, IconoMenu::Jugadores,
                     DetallePagina::Subtitulo, sub, c);
      } else {
        p = s_pagina("", seccion, IconoMenu::Jugadores, DetallePagina::Subtitulo, "", c);
      }
      break;
    case OpcionMenu::Reiniciar:
      p = s_pagina(o, seccion, IconoMenu::Reiniciar, texto(Texto::ReiniciarSubtitulo, i), c, i);
      break;
    case OpcionMenu::Terminar:
      p = s_pagina(o, seccion, IconoMenu::Casa, texto(Texto::TerminarSubtitulo, i), c, i);
      break;
    case OpcionMenu::Historial: {
      char sub[PAGINA_TEXTO_TAM];
      historial_subtitulo(cambios, i, sub, sizeof sub);
      p = s_pagina(o, seccion, IconoMenu::Lista, sub, c, i);
      break;
    }
    case OpcionMenu::Corregir:
      p = s_pagina(o, seccion, IconoMenu::Atras, texto(Texto::CorregirSubtitulo, i), c, i);
      break;
    default:
      p = s_pagina(o, seccion, IconoMenu::Ninguno, "", c, i);   // no está en el fin
      break;
  }
  if (gana && r.ganador >= 0 && r.ganador < JUGADORES_MAX) {
    p.jugador = r.ganador;
    p.color = config.colores[r.ganador];
  }
  // La duración (paso 59.10), detrás del subtítulo (o en su sitio, si no lo hay).
  if (duracion != nullptr && duracion[0] != '\0') {
    if (p.texto[0] == '\0') {
      snprintf(p.texto, sizeof p.texto, "%s", duracion);
    } else {
      snprintf(p.texto2, sizeof p.texto2, "%s", duracion);
    }
  }
  return p;
}

IconoMenu icono_bandera(Idioma i) {
  switch (i) {
    case Idioma::Es: return IconoMenu::BanderaEs;
    case Idioma::En: return IconoMenu::BanderaEn;
  }
  return icono_bandera(IDIOMA_DEFECTO);
}

PaginaMenu pagina_sin_juegos(Idioma i) {
  PaginaMenu p =
      s_pagina(texto(Texto::SinJuegos, i), SeccionMenu::Neutro, IconoMenu::Cartas,
               DetallePagina::Subtitulo, texto(Texto::SinJuegosConecta, i), Carrusel(1, 0));
  snprintf(p.texto2, sizeof p.texto2, "%s", texto(Texto::SinJuegosWeb, i));
  return p;
}

PaginaMenu pagina_juego(const char *nombre, const Carrusel &c, const Carrusel &elegido,
                        Idioma i) {
  PaginaMenu p = s_pagina(texto(Texto::Juego, i), SeccionMenu::Formato, IconoMenu::Cartas,
                          DetallePagina::Nombre, nombre != nullptr ? nombre : "", c);
  // Como un valor con tope: lo que haría la rueda en una copia del carrusel.
  Carrusel menos = elegido;
  Carrusel mas = elegido;
  const auto ajuste = [](ResultadoMover m) {
    return m == ResultadoMover::Movido ? ResultadoAjuste::Cambio : ResultadoAjuste::Tope;
  };
  s_flechas(p, ajuste(menos.mover(-1)), ajuste(mas.mover(1)));
  return p;
}

PaginaMenu pagina_recibido(const char *nombre, Idioma i) {
  return s_pagina(texto(Texto::Guardado, i), SeccionMenu::Dispositivo, IconoMenu::Cartas,
                  DetallePagina::Nombre, nombre != nullptr ? nombre : "", Carrusel(1, 0));
}

PaginaMenu pagina_cambiando(const char *nombre, Idioma i) {
  PaginaMenu p = s_pagina(texto(Texto::Cambiando, i), SeccionMenu::Formato,
                          IconoMenu::Reiniciar, DetallePagina::Nombre,
                          nombre != nullptr ? nombre : "", Carrusel(1, 0));
  p.giro = true;
  return p;
}

int pagina_giro_inicio(uint32_t ms) {
  const uint32_t fase = ms % PAGINA_GIRO_VUELTA_MS;
  const int avance = static_cast<int>(fase * 360 / PAGINA_GIRO_VUELTA_MS);
  return (270 - PAGINA_GIRO_TRAMO / 2 + avance) % 360;
}

PaginaMenu pagina_pregunta(RespuestaJuego r, const char *nombre, bool aviso,
                           const Carrusel &c, Idioma i) {
  Texto respuesta = Texto::Volver;
  IconoMenu icono = IconoMenu::Cartas;
  bool sin_vuelta = aviso;   // coral (la sección Herramientas) si no tiene vuelta atrás
  switch (r) {
    case RespuestaJuego::Volver: break;
    case RespuestaJuego::Cambiar:
      respuesta = Texto::Cambiar;
      icono = IconoMenu::Reiniciar;
      break;
    case RespuestaJuego::Borrar:
      respuesta = Texto::BorrarJuego;
      icono = IconoMenu::Papelera;
      sin_vuelta = true;
      break;
  }
  const SeccionMenu seccion = sin_vuelta ? SeccionMenu::Herramientas : SeccionMenu::Formato;
  PaginaMenu p = s_pagina(texto(Texto::Juego, i), seccion, icono, DetallePagina::Pregunta,
                          texto(respuesta, i), c);
  snprintf(p.texto2, sizeof p.texto2, "%s", nombre != nullptr ? nombre : "");
  if (aviso) snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::AvisoPartida, i));
  return p;
}

PaginaMenu pagina_conectar(Idioma i) {
  const Carrusel sin_puntos(1, 0, false);   // una sola página: la vista no pinta puntos
  PaginaMenu p = s_pagina(texto(Texto::Bluetooth, i), SeccionMenu::Dispositivo,
                          IconoMenu::Bluetooth, DetallePagina::Conectar,
                          texto(Texto::ConectarAccion, i), sin_puntos);
  snprintf(p.texto2, sizeof p.texto2, "%s", texto(Texto::ConectarSubtitulo, i));
  snprintf(p.toca, sizeof p.toca, "%s", texto(Texto::ConectarToca, i));
  snprintf(p.mantener, sizeof p.mantener, "%s", texto(Texto::ConectarMantener, i));
  p.plazo = true;
  return p;   // sin flechas ni pista
}

int pagina_plazo_grados(float restante) {
  // !(restante > 0) también recoge un NaN: vacío antes que un ángulo sin sentido.
  if (!(restante > 0.0f)) return 0;
  if (restante >= 1.0f) return PAGINA_PLAZO_GRADOS;
  return static_cast<int>(lroundf(restante * PAGINA_PLAZO_GRADOS));
}

PaginaMenu pagina_confirmacion(const char *nombre, bool aviso, const Carrusel &c,
                               Idioma i) {
  const Texto respuesta =
      c.seleccion() == PAGINA_CONFIRMACION_SI ? Texto::ConfirmarSi : Texto::ConfirmarNo;
  PaginaMenu p = s_pagina(texto(Texto::BorrarJuego, i), SeccionMenu::Herramientas,
                          IconoMenu::Papelera, DetallePagina::Pregunta, texto(respuesta, i),
                          c);
  snprintf(p.texto2, sizeof p.texto2, "%s", nombre != nullptr ? nombre : "");
  if (aviso) snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::AvisoPartida, i));
  return p;
}

ColoresSeccion pagina_colores(const Tema &t, const PaginaMenu &p) {
  if (p.color >= 0) return tema_color(t, p.color);
  return tema_seccion(t, p.seccion);
}

ColoresFlechas pagina_colores_flechas(const Tema &t, const PaginaMenu &p) {
  const ColoresSeccion c = pagina_colores(t, p);
  return {c.acento, tema_mezcla(c.acento, c.fondo, t.opa_punto_inactivo),
          tema_mezcla(c.acento, c.fondo, t.opa_secundario)};
}

PaginaMenu pagina_formato(const DefinicionJuego &def, FilaFormato f,
                          const ConfigPartida &config, const Carrusel &c, Idioma i) {
  IconoMenu icono = IconoMenu::Ninguno;
  switch (f.tipo) {
    case TipoFilaFormato::Jugadores: icono = IconoMenu::Jugadores; break;
    case TipoFilaFormato::Contador:
      // El de su contador en la definición, por su nombre (ui/aspecto_contador).
      if (f.contador >= 0 && f.contador < def.n_contadores && f.contador < CONTADORES_MAX) {
        aspecto_icono(def.contadores[f.contador].icono, icono);
      }
      break;
    case TipoFilaFormato::Marcador:
      // Paso 70.1: el de su marcador; un estado no tiene, y lleva el de su primer valor.
      if (f.marcador >= 0 && f.marcador < def.n_marcadores && f.marcador < MARCADORES_MAX) {
        const DefMarcador &m = def.marcadores[f.marcador];
        aspecto_icono(m.tipo == TipoMarcador::Estado ? m.valores[0].icono : m.icono, icono);
      }
      break;
    case TipoFilaFormato::Vista: icono = IconoMenu::Rejilla; break;
    case TipoFilaFormato::GrupoJugadores: icono = IconoMenu::Jugadores; break;   // paso 62
    // Sin el nombre (no lo sabe la config): la página de verdad es pagina_juego().
    case TipoFilaFormato::Juego: icono = IconoMenu::Cartas; break;
    case TipoFilaFormato::Turnos: icono = IconoMenu::Reloj; break;   // paso 59
    case TipoFilaFormato::Modo: icono = IconoMenu::Varita; break;   // paso 65
    case TipoFilaFormato::Contadores: {
      // Sin valor: un resumen en el subtítulo (paso 39). Dentro está cada uno.
      char resumen[MENU_RESUMEN_TAM];
      fila_formato_contadores_resumen(def, config, i, resumen);
      return s_pagina(fila_formato_rotulo(def, f, i), SeccionMenu::Formato,
                      IconoMenu::Contadores, DetallePagina::Subtitulo, resumen, c);
    }
  }
  char valor[MENU_ROTULO_TAM];
  fila_formato_valor(def, config, f, i, valor);
  if (f.tipo != TipoFilaFormato::GrupoJugadores) {
    // MODO (paso 65) lleva el nombre del modo en la 24, como el de un juego: "COMMANDER" no
    // cabe en la 40 entre las flechas.
    const DetallePagina detalle =
        f.tipo == TipoFilaFormato::Modo ? DetallePagina::Nombre : DetallePagina::Valor;
    PaginaMenu p = s_pagina(fila_formato_rotulo(def, f, i), SeccionMenu::Formato, icono,
                            detalle, valor, c);
    ConfigPartida menos = config;
    ConfigPartida mas = config;
    s_flechas(p, config_sumar(def, menos, f, -1), config_sumar(def, mas, f, 1));
    return p;
  }
  // JUGADORES (paso 62; hasta entonces, COLORES): un círculo por jugador que juega, en su
  // color y con la inicial de su nombre o, sin él, su "Jn" (PrefijoJugador + cifra, textos.h;
  // valor queda "").
  PaginaMenu p = s_pagina(fila_formato_rotulo(def, f, i), SeccionMenu::Formato, icono,
                          DetallePagina::Circulos, valor, c);
  const ConfigPartida e = config_normalizada_comun(config);
  p.circulos = e.jugadores;
  for (int j = 0; j < p.circulos; j++) {
    p.circulo_color[j] = static_cast<int8_t>(e.colores[j]);
    s_inicial(e, j, i, p.circulo_rotulo[j]);
  }
  return p;
}

// "NOMBRE J2" / "NAME P2" (la recreativa): Nombre + " " + PrefijoJugador + cifra (textos.h).
static void s_rotulo_nombre(int j, Idioma i, char (&rotulo)[MENU_ROTULO_TAM]) {
  snprintf(rotulo, sizeof rotulo, "%s %s%c", texto(Texto::Nombre, i),
           texto(Texto::PrefijoJugador, i), s_cifra(std::clamp(j, 0, JUGADORES_MAX - 1)));
}

PaginaMenu pagina_nombre_jugador(int j, int color, const char *opcion, const Carrusel &sel,
                                 const Carrusel &c, Idioma i) {
  const char *valor = opcion == nullptr    ? texto(Texto::NombreNuevo, i)
                      : opcion[0] == '\0' ? texto(Texto::SinNombre, i)
                                           : opcion;
  PaginaMenu p = s_pagina(texto(Texto::Nombre, i), SeccionMenu::Formato, IconoMenu::Lapiz,
                          DetallePagina::Nombre, valor, c);
  p.jugador = std::clamp(j, 0, JUGADORES_MAX - 1);
  p.color = std::clamp(color, 0, CONFIG_COLORES - 1);
  // Como un valor con tope: lo que haría la rueda en una copia del carrusel.
  Carrusel menos = sel;
  Carrusel mas = sel;
  const auto ajuste = [](ResultadoMover m) {
    return m == ResultadoMover::Movido ? ResultadoAjuste::Cambio : ResultadoAjuste::Tope;
  };
  s_flechas(p, ajuste(menos.mover(-1)), ajuste(mas.mover(1)));
  return p;
}

PaginaMenu pagina_escribir(int j, int color, const char *casillas, int activa, bool repetido,
                           Idioma i) {
  char rotulo[MENU_ROTULO_TAM];
  s_rotulo_nombre(j, i, rotulo);
  PaginaMenu p = s_pagina(rotulo, SeccionMenu::Formato, IconoMenu::Jugadores,
                          DetallePagina::Casillas, texto(Texto::Ok, i), Carrusel(1, 0));
  p.jugador = std::clamp(j, 0, JUGADORES_MAX - 1);
  p.color = std::clamp(color, 0, CONFIG_COLORES - 1);
  snprintf(p.casillas, sizeof p.casillas, "%s", casillas != nullptr ? casillas : "");
  p.casilla = std::clamp(activa, 0, PAGINA_CASILLA_OK);
  if (repetido) snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::Repetido, i));
  return p;
}

int pagina_casilla_x(int i) {
  i = std::clamp(i, 0, NOMBRE_LETRAS_MAX - 1);
  return (2 * i - (NOMBRE_LETRAS_MAX - 1)) * PAGINA_CASILLA_PASO / 2;
}

PaginaMenu pagina_nueva_partida(const DefinicionJuego &def, FilaFormato f,
                                const ConfigPartida &config, const Carrusel &c, Idioma i) {
  // La misma página que en FORMATO (rótulo, icono, valor y flechas), en el oro de NUEVA PARTIDA
  // y con lo que hace tocar: en la última, empezar; en las demás, pasar a la siguiente (84.4).
  PaginaMenu p = pagina_formato(def, f, config, c, i);
  p.seccion = SeccionMenu::NuevaPartida;
  const bool ultima = c.seleccion() >= c.opciones() - 1;
  snprintf(p.aviso, sizeof p.aviso, "%s",
           texto(ultima ? Texto::TocaEmpezar : Texto::TocaSiguiente, i));
  // Sin puntos (0.84.1): en el resto de la placa dicen que se puede deslizar, y aquí se avanza
  // tocando. Con una sola opción, la vista no los pinta.
  p.opciones = 1;
  p.seleccion = 0;
  return p;
}

PaginaMenu pagina_cuantos(const DefinicionJuego &def, const ConfigPartida &edicion,
                          const Carrusel &c, Idioma i) {
  PaginaMenu p = pagina_formato(def, {TipoFilaFormato::Jugadores}, edicion, c, i);
  snprintf(p.rotulo, sizeof p.rotulo, "%s", texto(Texto::Cuantos, i));
  return p;
}

PaginaMenu pagina_jugador(int j, const ConfigPartida &edicion, const Carrusel &c, Idioma i) {
  const ConfigPartida e = config_normalizada_comun(edicion);
  j = std::clamp(j, 0, e.jugadores - 1);
  const int color = e.colores[j];
  // Su nombre o, sin él, "JUGADOR 1".."JUGADOR 4" ("PLAYER 1" en inglés): Jugador + " " +
  // cifra (textos.h).
  char rotulo[MENU_ROTULO_TAM];
  if (e.nombres[j][0] != '\0') {
    snprintf(rotulo, sizeof rotulo, "%s", e.nombres[j]);
  } else {
    snprintf(rotulo, sizeof rotulo, "%s %c", texto(Texto::Jugador, i), s_cifra(j));
  }
  PaginaMenu p = s_pagina(rotulo, SeccionMenu::Formato, IconoMenu::Ninguno,
                          DetallePagina::Subtitulo, color_nombre(color, i), c);
  p.jugador = j;
  p.color = color;
  s_inicial(e, j, i, p.ficha);
  return p;
}

PaginaMenu pagina_color_jugador(int j, const ConfigPartida &edicion, const Carrusel &c,
                                Idioma i) {
  const ConfigPartida e = config_normalizada_comun(edicion);
  j = std::clamp(j, 0, e.jugadores - 1);
  const int color = e.colores[j];
  PaginaMenu p = s_pagina(texto(Texto::Color, i), SeccionMenu::Formato, IconoMenu::Paleta,
                          DetallePagina::Valor, color_nombre(color, i), c);
  p.jugador = j;
  p.color = color;
  p.paleta = true;
  p.paleta_actual = static_cast<int8_t>(color);
  for (int k = 0; k < e.jugadores; k++) {
    if (k != j) p.paleta_ocupado[e.colores[k]] = true;
  }
  // Siempre encendidas (la paleta da la vuelta), pero se pregunta igual a la rueda.
  ConfigPartida menos = e;
  ConfigPartida mas = e;
  s_flechas(p, config_color_sumar(menos, j, -1), config_color_sumar(mas, j, 1));
  return p;
}

PaginaMenu pagina_ajustes(AjustePantalla f, const AjustesPantalla &ajustes, const Carrusel &c,
                          Idioma i, const char *ble_nombre, bool ble_conectada) {
  IconoMenu icono = IconoMenu::Ninguno;
  switch (f) {
    case AjustePantalla::Brillo: icono = IconoMenu::Sol; break;
    case AjustePantalla::Atenuar: icono = IconoMenu::Luna; break;
    case AjustePantalla::Apagar: icono = IconoMenu::Encendido; break;
    case AjustePantalla::Vibracion: icono = IconoMenu::Vibracion; break;   // paso 82.1
    case AjustePantalla::Bateria: icono = IconoMenu::Bateria; break;
    case AjustePantalla::Idioma:
      icono = icono_bandera(ajustes_normalizados(ajustes).idioma);
      break;
    case AjustePantalla::Bluetooth:
      icono = ble_conectada && ajustes.bluetooth ? IconoMenu::BluetoothConectada
                                                 : IconoMenu::Bluetooth;
      break;
    case AjustePantalla::Impresora:
      return pagina_impresora(nullptr, false, FalloTrabajo::Ninguno, c, i);
    case AjustePantalla::Version: return pagina_version(nullptr, 0, c, i);
  }
  char valor[MENU_ROTULO_TAM];
  fila_ajustes_valor(ajustes, f, i, valor);
  AjustesPantalla menos = ajustes;
  AjustesPantalla mas = ajustes;
  const ResultadoAjuste r_menos = ajustes_sumar(menos, f, -1);
  const ResultadoAjuste r_mas = ajustes_sumar(mas, f, 1);
  if (f != AjustePantalla::Brillo) {
    PaginaMenu p = s_pagina(fila_ajustes_rotulo(f, i), SeccionMenu::Dispositivo, icono,
                            DetallePagina::Valor, valor, c);
    s_flechas(p, r_menos, r_mas);
    if (f == AjustePantalla::Bluetooth && ajustes.bluetooth) {
      // El nombre para elegirla en el selector del ordenador y, si ya hay alguien, CONECTADA.
      if (ble_nombre != nullptr) snprintf(p.pie, sizeof p.pie, "%s", ble_nombre);
      if (ble_conectada) snprintf(p.aviso, sizeof p.aviso, "%s", texto(Texto::BluetoothConectada, i));
    }
    return p;
  }
  // BRILLO: la barra, con el número en el texto (ver pagina_menu.h). Los niveles salen
  // del rango del brillo, y se cuentan desde el mínimo: si un día empezase en 0, el 0
  // no llenaría ninguno y habría un segmento más.
  PaginaMenu p = s_pagina(fila_ajustes_rotulo(f, i), SeccionMenu::Dispositivo, icono,
                          DetallePagina::Nivel, valor, c);
  p.niveles = AJUSTES_BRILLO_MAX - AJUSTES_BRILLO_MIN + 1;
  p.nivel = ajustes_normalizados(ajustes).brillo - AJUSTES_BRILLO_MIN + 1;
  s_flechas(p, r_menos, r_mas);
  return p;
}

PaginaMenu pagina_version(const char *juego, int version, const Carrusel &c, Idioma i) {
  char orbe[PAGINA_TEXTO_TAM];
  snprintf(orbe, sizeof orbe, "%s %s", texto(Texto::VersionOrbe, i), ORBE_VERSION);
  PaginaMenu p = s_pagina(texto(Texto::Version, i), SeccionMenu::Dispositivo, IconoMenu::Info,
                          DetallePagina::Subtitulo, orbe, c);
  if (juego != nullptr && juego[0] != '\0') {
    snprintf(p.texto2, sizeof p.texto2, "%s %s%d", juego, texto(Texto::VersionJuego, i),
             version);
  }
  return p;   // sin flechas: la rueda no cambia nada
}

PaginaMenu pagina_impresora(const char *nombre, bool buscando, FalloTrabajo fallo,
                            const Carrusel &c, Idioma i) {
  char valor[PAGINA_TEXTO_TAM];
  pagina_nombre_impresora(nombre, valor);
  if (buscando) {
    snprintf(valor, sizeof valor, "%s", texto(Texto::Buscando, i));
  } else if (valor[0] == '\0') {
    snprintf(valor, sizeof valor, "%s", texto(Texto::Ninguna, i));
  }
  PaginaMenu p = s_pagina(texto(Texto::Impresora, i), SeccionMenu::Dispositivo,
                          IconoMenu::Impresora, DetallePagina::Nombre, valor, c);
  if (buscando) {
    p.giro = true;
  } else {
    snprintf(p.pie, sizeof p.pie, "%s", texto(Texto::TocaBuscar, i));
    snprintf(p.aviso, sizeof p.aviso, "%s", pagina_fallo_texto(fallo, i));
  }
  return p;   // sin flechas: la rueda no cambia nada
}

int pagina_segmento_x(int i, int n) {
  n = std::clamp(n, 1, PAGINA_NIVELES_MAX);
  i = std::clamp(i, 0, n - 1);
  // (2i - (n - 1)) × paso / 2: el grupo queda centrado, exacto con paso par.
  return (2 * i - (n - 1)) * (PAGINA_SEGMENTO_ANCHO + PAGINA_SEGMENTO_HUECO) / 2;
}

int pagina_circulo_x(int i, int n) {
  n = std::clamp(n, 1, JUGADORES_MAX);
  i = std::clamp(i, 0, n - 1);
  return (2 * i - (n - 1)) * PAGINA_CIRCULO_PASO / 2;   // como pagina_segmento_x()
}

ColoresCirculo colores_circulo(const Tema &t, int color) {
  const ColoresJugador cj = tema_color(t, color);
  return {cj.fondo, cj.acento, cj.acento};
}

int pagina_paleta_x(int i) {
  i = std::clamp(i, 0, CONFIG_COLORES - 1);
  return (2 * i - (CONFIG_COLORES - 1)) * PAGINA_PALETA_PASO / 2;
}

int pagina_paleta_r(bool actual, bool ocupado) {
  if (actual) return PAGINA_PALETA_R_ACTUAL;
  return ocupado ? PAGINA_PALETA_R_OCUPADO : PAGINA_PALETA_R;
}

ColoresPaleta colores_paleta(const Tema &t, int i, bool actual, bool ocupado) {
  ColoresPaleta cp;
  cp.relleno = tema_color(t, i).acento;
  cp.relleno_opa = !actual && ocupado ? t.opa_punto_inactivo : 255;
  cp.borde = t.texto;
  cp.borde_ancho = actual ? PAGINA_PALETA_BORDE_ACTUAL : 0;
  return cp;
}

int pagina_puntos_alto(int n) {
  n = std::max(n, 1);
  return PAGINA_PUNTO_ACTIVO + (n - 1) * (PAGINA_PUNTO + PAGINA_PUNTO_HUECO);
}

int pagina_punto_y(int i, int n, int seleccion) {
  n = std::max(n, 1);
  i = std::clamp(i, 0, n - 1);
  seleccion = std::clamp(seleccion, 0, n - 1);
  // Se baja desde el borde de arriba de la columna sumando los puntos de antes de i,
  // cada uno con su hueco; luego, media altura del propio i.
  int y = -pagina_puntos_alto(n) / 2;
  for (int j = 0; j < i; j++) {
    y += (j == seleccion ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO) + PAGINA_PUNTO_HUECO;
  }
  return y + (i == seleccion ? PAGINA_PUNTO_ACTIVO : PAGINA_PUNTO) / 2;
}

// Las columnas tienen al menos los 5 puntos de la ventana (vista_pagina y vista_tirada).
static_assert(MENU_OPCIONES_MAX >= PAGINA_PUNTOS_VENTANA, "la ventana no cabe en las páginas");
static_assert(DADO_TIPOS >= PAGINA_PUNTOS_VENTANA, "la ventana no cabe en la tirada");

int pagina_puntos_visibles(int n) { return std::clamp(n, 1, PAGINA_PUNTOS_VENTANA); }

int pagina_puntos_primero(int n, int seleccion) {
  n = std::max(n, 1);
  if (n <= PAGINA_PUNTOS_VENTANA) return 0;
  seleccion = std::clamp(seleccion, 0, n - 1);
  return std::clamp(seleccion - PAGINA_PUNTOS_VENTANA / 2, 0, n - PAGINA_PUNTOS_VENTANA);
}

PuntoColumna pagina_punto(int j, int n, int seleccion) {
  n = std::max(n, 1);
  seleccion = std::clamp(seleccion, 0, n - 1);
  const int k = pagina_puntos_visibles(n);
  const int primero = pagina_puntos_primero(n, seleccion);
  j = std::clamp(j, 0, k - 1);
  PuntoColumna p;
  p.indice = primero + j;
  p.activo = p.indice == seleccion;
  p.y = pagina_punto_y(j, k, seleccion - primero);
  // Un extremo de la ventana con más opciones detrás (nunca el elegido: va en el medio mientras
  // queda algo detrás de un extremo).
  p.borde = !p.activo && ((j == 0 && primero > 0) || (j == k - 1 && primero + k < n));
  if (p.activo) {
    p.alto = PAGINA_PUNTO_ACTIVO;
  } else if (p.borde) {
    p.ancho = PAGINA_PUNTO_BORDE;
    p.alto = PAGINA_PUNTO_BORDE;
  }
  return p;
}

uint8_t pagina_punto_opa(const PuntoColumna &p, uint8_t opa_inactivo) {
  if (p.activo) return 255;
  if (p.borde) return static_cast<uint8_t>(opa_inactivo * PAGINA_PUNTO_BORDE_OPA / 100);
  return opa_inactivo;
}
