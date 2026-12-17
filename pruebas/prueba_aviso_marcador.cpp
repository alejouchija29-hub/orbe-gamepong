// prueba_aviso_marcador.cpp — El aviso de un marcador (paso 70.4, ui/aviso_marcador) en el PC: dónde
// va en cada disposición, que la píldora cabe en el cristal, que el nombre de cada valor de los
// juegos publicados (los dos idiomas) cabe en ella en la Montserrat 20, y sus colores.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cmath>
#include <cstdio>
#include <string>

#include "ui/aviso_marcador.h"
#include "ui/centro_mesa.h"
#include "ui/mesa.h"

#include "comprobar.h"
#include "juego_magic.h"
#include "medida_fuente.h"

// El punto de la píldora más lejos del centro de la pantalla, con su centro en (x, y): los
// extremos son semicírculos de AVISO_RADIO con centro a ±(AVISO_ANCHO/2 − AVISO_RADIO).
static double lejos(int x, int y) {
  const double c = AVISO_ANCHO / 2.0 - AVISO_RADIO;
  const double a = std::hypot(x + c, y), b = std::hypot(x - c, y);
  return (a > b ? a : b) + AVISO_RADIO;
}

int main() {
  const DefinicionJuego &d = juego_magic();
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  COMPROBAR(!aviso_marcador(d, e, 2, Disposicion::Frente).visible);   // sin valor
  COMPROBAR(!aviso_marcador(d, e, 0, Disposicion::Frente).visible);   // una marca
  marcadores_poner_valor(d, e, 2, 0);
  AvisoMarcador a = aviso_marcador(d, e, 2, Disposicion::Frente);
  COMPROBAR(a.visible && a.x == 0 && a.y == 0 && igual(a.nombre, "DIA"));
  COMPROBAR(a.icono == centro_icono_indice("sun") && a.tono == TonoContador::Oro);
  for (Disposicion m : {Disposicion::Alrededor, Disposicion::DosYDos}) {
    COMPROBAR(aviso_marcador(d, e, 2, m).y == 0);
  }
  for (Disposicion m : {Disposicion::Lista, Disposicion::Foco}) {
    COMPROBAR(aviso_marcador(d, e, 2, m).y == AVISO_ABAJO_DY);
  }
  marcadores_poner_valor(d, e, 2, 1);
  a = aviso_marcador(d, e, 2, Disposicion::Foco);
  COMPROBAR(igual(a.nombre, "NOCHE") && a.tono == TonoContador::Lila);

  // Dentro del cristal, con margen para el anillo de mantener (como el radial: 14 px), y tapando
  // el botón de abajo entero.
  const double r = lejos(0, AVISO_ABAJO_DY);
  COMPROBAR(r <= MESA_RADIO_CRISTAL - 2);
  COMPROBAR(AVISO_ABAJO_DY + AVISO_ALTO / 2 >= PARTIDA_BOTON_DY + PARTIDA_BOTON_RADIO);
  COMPROBAR(AVISO_ANCHO / 2 >= PARTIDA_BOTON_RADIO);
  std::printf("prueba_aviso_marcador: la píldora de abajo llega a r %.1f (el cristal, %d)\n", r,
              MESA_RADIO_CRISTAL);

  // El nombre de cada valor de los juegos publicados, en la 20, cabe en la píldora; y la línea del
  // nombre y el icono, dentro de ella y sin pisarse.
  int ancho = 0;
  std::string peor;
  for (const std::string &ruta : juegos_publicados()) {
    static JuegoCargado s_juego;
    juego_de_fichero(ruta.c_str(), s_juego);
    for (int m = 0; m < s_juego.def.n_marcadores; m++) {
      const DefMarcador &dm = s_juego.def.marcadores[m];
      for (int v = 0; v < dm.n_valores; v++) {
        const char *t = juego_texto(dm.valores[v].nombre);
        const int px = fuente_ancho(montserrat_texto_20, t);
        COMPROBAR(px > 0 && px <= AVISO_NOMBRE_MAX);
        if (px > ancho) {
          ancho = px;
          peor = t;
        }
      }
    }
  }
  // El peor de un texto de 12 bytes también cabría con letras normales: "WWWWWWWWWWWW" no; por eso
  // se miden los publicados, y el editor de la web mide lo que se escribe.
  std::printf("prueba_aviso_marcador: el nombre más ancho, \"%s\", %d px (caben %d)\n",
              peor.c_str(), ancho, AVISO_NOMBRE_MAX);
  const int alto20 = fuente_alto(montserrat_texto_20);
  COMPROBAR(AVISO_NOMBRE_DY + alto20 / 2 <= AVISO_RADIO - AVISO_BORDE);
  COMPROBAR(AVISO_ICONO_DY - 16 >= -(AVISO_RADIO - AVISO_BORDE) - 2);
  COMPROBAR(AVISO_ICONO_DY + 16 <= AVISO_NOMBRE_DY - alto20 / 2);

  // Los colores: fondo negro, borde e icono en el tono del valor y el nombre en el texto.
  const Tema &t = tema_oscuro();
  const ColoresAviso k = colores_aviso(a, t);
  COMPROBAR(k.fondo == t.mesa_separador && k.nombre == t.texto);
  COMPROBAR(k.icono == tema_tono(t, TonoContador::Lila).color);
  return comprobar_resumen("prueba_aviso_marcador");
}
