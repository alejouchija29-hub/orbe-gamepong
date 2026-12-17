// prueba_guardado_marcadores.cpp — Los bytes de los marcadores (paso 70, app/guardado_marcadores)
// en el PC: ida y vuelta con los de Magic, y lo que no vale (otro tamaño, otra versión, un valor
// fuera para el juego) da los marcadores vacíos. Se compila y ejecuta con pruebas/ejecutar.sh.

#include "app/guardado_marcadores.h"

#include "comprobar.h"
#include "juego_magic.h"

int main() {
  const DefinicionJuego &d = juego_magic();
  static_assert(GUARDADO_MARCADORES_TAM == 5, "la versión y 4 bytes");
  EstadoMarcadores e;
  marcadores_reiniciar(d, e);
  marcadores_pasar(d, e, 0, 3);
  marcadores_poner_valor(d, e, 2, 1);   // NOCHE
  marcadores_alternar(d, e, 3, 1);
  uint8_t b[GUARDADO_MARCADORES_TAM];
  guardado_codificar_marcadores(e, b);
  COMPROBAR(b[0] == GUARDADO_MARCADORES_VERSION && b[1] == 3 && b[2] == 0xFF && b[3] == 1 &&
            b[4] == 0b10);
  EstadoMarcadores leido;
  COMPROBAR(guardado_decodificar_marcadores(d, b, sizeof b, leido) && leido == e);

  // Vacíos: también ida y vuelta.
  EstadoMarcadores vacio;
  marcadores_reiniciar(d, vacio);
  guardado_codificar_marcadores(vacio, b);
  COMPROBAR(guardado_decodificar_marcadores(d, b, sizeof b, leido) && leido == vacio);

  // Lo que no vale: vacíos (marcadores_reiniciar), y false.
  guardado_codificar_marcadores(e, b);
  COMPROBAR(!guardado_decodificar_marcadores(d, b, sizeof b - 1, leido) && leido == vacio);
  COMPROBAR(!guardado_decodificar_marcadores(d, nullptr, sizeof b, leido) && leido == vacio);
  b[0] = GUARDADO_MARCADORES_VERSION + 1;
  COMPROBAR(!guardado_decodificar_marcadores(d, b, sizeof b, leido) && leido == vacio);
  guardado_codificar_marcadores(e, b);
  b[3] = 2;   // DIA Y NOCHE solo tiene 2 valores
  COMPROBAR(!guardado_decodificar_marcadores(d, b, sizeof b, leido) && leido == vacio);
  // Los de un juego, en otro con menos marcadores: no valen.
  guardado_codificar_marcadores(e, b);
  DefinicionJuego dos = d;
  dos.n_marcadores = 2;
  COMPROBAR(!guardado_decodificar_marcadores(dos, b, sizeof b, leido));

  // Paso 72.6: al apagar un marcador a mitad de partida se vacía; con él inactivo, los marcadores
  // guardados valen (marcadores_validos al recargar), y con algo suyo aún dentro, no.
  ConfigPartida c = magic_commander();
  c.marcadores = 0x0F;
  EstadoMarcadores g;
  marcadores_reiniciar(d, g);
  marcadores_pasar(d, g, 0, 2);
  marcadores_alternar(d, g, 3, 1);
  COMPROBAR(marcadores_validos(d, c, g));
  c.marcadores = 0x0E;   // MONARCA apagado, con dueño todavía: ya no vale
  COMPROBAR(!marcadores_validos(d, c, g));
  marcadores_pasar(d, g, 0, MARCADOR_NADIE);   // lo que hace aplicar_activables
  COMPROBAR(marcadores_validos(d, c, g));
  c.marcadores = 0x07;   // la BENDICION (un sí/no), apagada con J2 dentro
  COMPROBAR(!marcadores_validos(d, c, g));
  marcadores_alternar(d, g, 3, 1);
  COMPROBAR(marcadores_validos(d, c, g));
  guardado_codificar_marcadores(g, b);
  COMPROBAR(guardado_decodificar_marcadores(d, b, sizeof b, leido) && leido == g);
  return comprobar_resumen("prueba_guardado_marcadores");
}
