// prueba_escribir_nombre.cpp — Pruebas de ui/escribir_nombre (la recreativa, paso 62) y de su
// página (pagina_escribir, pagina_nombre_jugador) en el PC: las letras y su vuelta, saltarse
// las que no caben en 106 px de la Montserrat 14 (con sus tablas reales: pruebas/medida_fuente),
// avanzar hasta OK y volver, el nombre recortado; y que las casillas, OK y el aviso caben donde
// van (dentro del anillo y por encima de la batería) con los glifos de su fuente.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "medida_fuente.h"
#include "ui/escribir_nombre.h"
#include "ui/pagina_menu.h"
#include "ui/textos.h"

#include "comprobar.h"

// Con los glifos de su fuente: fuente_ancho() da -1 si falta alguno.
static bool medir_glifos(const lv_font_t &f, const char *t) { return fuente_ancho(f, t) > 0; }

// La medida de la placa (ancho_radial del .ino) con las tablas de las fuentes.
static int s_ancho(const char *t, int talla) {
  const lv_font_t &f = talla == 14   ? montserrat_texto_14
                       : talla == 32 ? montserrat_texto_32
                       : talla == 40 ? montserrat_texto_40
                                     : montserrat_texto_24;
  return fuente_ancho(f, t);
}

static void prueba_letras() {
  COMPROBAR(escribir_letra(0) == 'A' && escribir_letra(25) == 'Z');
  COMPROBAR(escribir_letra(26) == '0' && escribir_letra(35) == '9');
  COMPROBAR(escribir_letra(36) == ' ');
  COMPROBAR(escribir_letra(37) == 'A' && escribir_letra(-1) == ' ');   // la vuelta
  for (int i = 0; i < ESCRIBIR_LETRAS; i++) {
    COMPROBAR(escribir_indice(escribir_letra(i)) == i);
    COMPROBAR(nombre_caracter_valido(escribir_letra(i)));
  }
  COMPROBAR(escribir_indice('a') == -1 && escribir_indice('_') == -1);
}

static void prueba_girar() {
  EscribirNombre e;
  e.empezar();
  COMPROBAR(igual(e.casillas(), "       ") && e.activa() == 0 && !e.en_ok());
  // Desde el espacio: +1 a la A, −1 al 9 (la vuelta).
  COMPROBAR(e.girar(1, s_ancho) == ResultadoAjuste::Cambio && e.casillas()[0] == 'A');
  COMPROBAR(e.girar(-1, s_ancho) == ResultadoAjuste::Cambio && e.casillas()[0] == ' ');
  COMPROBAR(e.girar(-1, s_ancho) == ResultadoAjuste::Cambio && e.casillas()[0] == '9');
  COMPROBAR(e.girar(2, s_ancho) == ResultadoAjuste::Cambio && e.casillas()[0] == 'A');
  COMPROBAR(e.girar(0, s_ancho) == ResultadoAjuste::SinCambio);
  // Una vuelta entera deja la misma (SinCambio: no ha cambiado).
  COMPROBAR(e.girar(ESCRIBIR_LETRAS, s_ancho) == ResultadoAjuste::SinCambio);
  COMPROBAR(e.casillas()[0] == 'A');
  // Sin medir, todo cabe.
  COMPROBAR(e.girar(22, nullptr) == ResultadoAjuste::Cambio && e.casillas()[0] == 'W');

  // Avanzar hasta OK y volver sin borrar.
  for (int i = 1; i < NOMBRE_LETRAS_MAX; i++) {
    COMPROBAR(e.avanzar() && e.activa() == i);
  }
  COMPROBAR(e.avanzar() && e.en_ok() && e.activa() == ESCRIBIR_OK);
  COMPROBAR(!e.avanzar());
  COMPROBAR(e.girar(1, s_ancho) == ResultadoAjuste::SinCambio);   // en OK, nada
  COMPROBAR(e.retroceder() && e.activa() == NOMBRE_LETRAS_MAX - 1);
  for (int i = NOMBRE_LETRAS_MAX - 2; i >= 0; i--) COMPROBAR(e.retroceder() && e.activa() == i);
  COMPROBAR(!e.retroceder());
  COMPROBAR(e.casillas()[0] == 'W');
  char n[NOMBRE_TAM];
  e.nombre(n);
  COMPROBAR(igual(n, "W"));

  // Empezar con un nombre: sus letras, en la primera casilla.
  e.empezar("ANA");
  COMPROBAR(igual(e.casillas(), "ANA    ") && e.activa() == 0);
  e.nombre(n);
  COMPROBAR(igual(n, "ANA"));
  // Con espacios por medio y en las puntas, recortado.
  e.empezar();
  e.avanzar();
  e.girar(1, s_ancho);   // " A     "
  e.avanzar();
  e.avanzar();
  e.girar(2, s_ancho);   // " A B   "
  e.nombre(n);
  COMPROBAR(igual(n, "A B"));
}

// Saltarse lo que no cabe (decisión D2): con seis W, la séptima no puede ser W (106 px es el
// tope: "WWWWWWG" mide 106) y la rueda se la salta.
static void prueba_no_cabe() {
  COMPROBAR(s_ancho("WWWWWWG", 14) <= NOMBRE_ANCHO_MAX);
  COMPROBAR(s_ancho("WWWWWWW", 14) > NOMBRE_ANCHO_MAX);
  EscribirNombre e;
  e.empezar("WWWWWWV");
  for (int i = 0; i < NOMBRE_LETRAS_MAX - 1; i++) e.avanzar();
  COMPROBAR(e.casillas()[6] == 'V');
  COMPROBAR(e.girar(1, s_ancho) == ResultadoAjuste::Cambio);
  COMPROBAR(e.casillas()[6] != 'W');   // se la salta
  COMPROBAR(EscribirNombre::cabe(e.casillas(), s_ancho));
  // Recorriendo toda la rueda, ninguna letra puesta deja de caber.
  for (int k = 0; k < 2 * ESCRIBIR_LETRAS; k++) {
    e.girar(1, s_ancho);
    COMPROBAR(EscribirNombre::cabe(e.casillas(), s_ancho));
    e.girar(-3, s_ancho);
    COMPROBAR(EscribirNombre::cabe(e.casillas(), s_ancho));
  }
  // El espacio siempre cabe (al final se recorta).
  COMPROBAR(EscribirNombre::cabe("WWWWWW ", s_ancho));
}

// La página de la recreativa y la de NOMBRE: en el color del jugador, con sus textos.
static void prueba_paginas() {
  for (Idioma i : IDIOMAS_TODOS) {
    const PaginaMenu p = pagina_escribir(1, 5, "ANA    ", 3, false, i);
    COMPROBAR(p.detalle == DetallePagina::Casillas && p.jugador == 1 && p.color == 5);
    COMPROBAR(igual(p.rotulo, i == ES ? "NOMBRE J2" : "NAME P2"));
    COMPROBAR(igual(p.casillas, "ANA    ") && p.casilla == 3 && igual(p.texto, "OK"));
    COMPROBAR(igual(p.aviso, "") && p.opciones == 1);
    COMPROBAR(p.flecha_menos == FlechaGiro::Ninguna && p.flecha_mas == FlechaGiro::Ninguna);
    const PaginaMenu r = pagina_escribir(1, 5, "ANA    ", PAGINA_CASILLA_OK, true, i);
    COMPROBAR(igual(r.aviso, i == ES ? "REPETIDO" : "TAKEN") && r.casilla == PAGINA_CASILLA_OK);
    COMPROBAR(!(r == p));
    // NOMBRE (paso 64, la primera página dentro del jugador): un nombre, SIN NOMBRE y NUEVO,
    // con flechas de tope, el lápiz y los puntos de NOMBRE y COLOR.
    const Carrusel paginas(2, 0, false);
    const PaginaMenu a = pagina_nombre_jugador(2, 3, "ANA", Carrusel(3, 0, false), paginas, i);
    COMPROBAR(a.detalle == DetallePagina::Nombre && igual(a.texto, "ANA") && a.color == 3);
    COMPROBAR(igual(a.rotulo, i == ES ? "NOMBRE" : "NAME") && a.icono == IconoMenu::Lapiz);
    COMPROBAR(a.opciones == 2 && a.seleccion == 0 && a.ficha[0] == '\0');
    COMPROBAR(a.flecha_menos == FlechaGiro::Apagada && a.flecha_mas == FlechaGiro::Encendida);
    const PaginaMenu b = pagina_nombre_jugador(2, 3, "", Carrusel(3, 1, false), paginas, i);
    COMPROBAR(igual(b.texto, i == ES ? "SIN NOMBRE" : "NO NAME"));
    const PaginaMenu c = pagina_nombre_jugador(2, 3, nullptr, Carrusel(3, 2, false), paginas, i);
    COMPROBAR(igual(c.texto, i == ES ? "NUEVO" : "NEW"));
    COMPROBAR(c.flecha_mas == FlechaGiro::Apagada);
  }
}

// Las medidas (pagina_menu.h): la fila de casillas, OK y el aviso, dentro del anillo y por
// encima de la batería, y cada texto con los glifos de su fuente.
static void prueba_medidas() {
  constexpr double ANILLO = 168;
  constexpr int BATERIA_ARRIBA = 142;
  const int alto32 = fuente_alto(montserrat_texto_32);
  const int alto24 = fuente_alto(montserrat_texto_24);
  const int alto14 = fuente_alto(montserrat_texto_14);
  COMPROBAR(pagina_casilla_x(0) == -114 && pagina_casilla_x(6) == 114 && pagina_casilla_x(3) == 0);
  // La esquina de abajo de la última casilla, dentro del anillo.
  const double x = pagina_casilla_x(NOMBRE_LETRAS_MAX - 1) + PAGINA_CASILLA_PASO / 2.0;
  const double y = PAGINA_CASILLAS_ARRIBA + alto32;
  COMPROBAR(std::sqrt(x * x + y * y) < ANILLO);
  std::printf("prueba_escribir_nombre: casillas de %d a %d en y, esquina a r %.1f (de %.0f)\n",
              PAGINA_CASILLAS_ARRIBA, PAGINA_CASILLAS_ARRIBA + alto32, std::sqrt(x * x + y * y),
              ANILLO);
  // La barra, entre las casillas y OK.
  COMPROBAR(PAGINA_CASILLA_BARRA_Y - PAGINA_CASILLA_BARRA_ALTO / 2 >=
            PAGINA_CASILLAS_ARRIBA + alto32);
  COMPROBAR(PAGINA_CASILLA_BARRA_Y + PAGINA_CASILLA_BARRA_ALTO / 2 < PAGINA_OK_ARRIBA);
  // OK y el aviso, uno debajo del otro y por encima de la batería.
  COMPROBAR(PAGINA_OK_ARRIBA + alto24 <= PAGINA_CASILLAS_AVISO_ARRIBA);
  COMPROBAR(PAGINA_CASILLAS_AVISO_ARRIBA + alto14 <= BATERIA_ARRIBA);
  // Cada letra (y "_") cabe en su casilla, con los glifos de la 32.
  for (int k = 0; k < ESCRIBIR_LETRAS; k++) {
    const char t[2] = {escribir_letra(k), '\0'};
    COMPROBAR(medir_glifos(montserrat_texto_32, t));
    COMPROBAR(s_ancho(t, 32) <= PAGINA_CASILLA_PASO);
  }
  COMPROBAR(medir_glifos(montserrat_texto_32, "_") && s_ancho("_", 32) <= PAGINA_CASILLA_PASO);
  for (Idioma i : IDIOMAS_TODOS) {
    COMPROBAR(medir_glifos(montserrat_texto_24, texto(Texto::Ok, i)));
    COMPROBAR(medir_glifos(montserrat_texto_14, texto(Texto::Repetido, i)));
    COMPROBAR(s_ancho(texto(Texto::Repetido, i), 14) < 160);
    // "NOMBRE J4" / "NAME P4" en la 32 (el rótulo, 280); SIN NOMBRE y NUEVO en la 24
    // (PAGINA_NOMBRE_ANCHO).
    const PaginaMenu p = pagina_escribir(3, 0, "", 0, false, i);
    COMPROBAR(medir_glifos(montserrat_texto_32, p.rotulo) && s_ancho(p.rotulo, 32) <= 280);
    COMPROBAR(medir_glifos(montserrat_texto_24, texto(Texto::SinNombre, i)));
    COMPROBAR(s_ancho(texto(Texto::SinNombre, i), 24) <= PAGINA_NOMBRE_ANCHO);
    COMPROBAR(medir_glifos(montserrat_texto_24, texto(Texto::NombreNuevo, i)));
  }
  // El peor nombre en la 24 (la de NOMBRE Jn) cabe en la etiqueta del nombre.
  COMPROBAR(s_ancho("WWWWWWG", 24) <= PAGINA_NOMBRE_ANCHO);
}

int main() {
  prueba_letras();
  prueba_girar();
  prueba_no_cabe();
  prueba_paginas();
  prueba_medidas();
  return comprobar_resumen("prueba_escribir_nombre");
}
