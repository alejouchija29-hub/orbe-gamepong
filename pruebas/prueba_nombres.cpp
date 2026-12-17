// prueba_nombres.cpp — Pruebas de app/nombres (paso 62) en el PC: qué nombre vale, recortar lo
// de las casillas, los de siempre, la clave "nombres" byte a byte y sus rechazos, y que la
// config los limpia (config_normalizada_comun).
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <algorithm>
#include <cstring>

#include "app/config_partida.h"
#include "app/nombres.h"

#include "comprobar.h"

static bool s_vale(const char *s) {
  char n[NOMBRE_TAM] = {};
  std::memcpy(n, s, std::min<size_t>(std::strlen(s), NOMBRE_TAM));
  return nombre_valido(n);
}

static void prueba_valido() {
  COMPROBAR(s_vale(""));
  COMPROBAR(s_vale("ANA"));
  COMPROBAR(s_vale("J 2"));
  COMPROBAR(s_vale("R2D2"));
  COMPROBAR(s_vale("ABCDEFG"));      // 7
  COMPROBAR(!s_vale("ABCDEFGH"));    // 8: sin '\0' dentro
  COMPROBAR(!s_vale("ana"));
  COMPROBAR(!s_vale(" ANA"));
  COMPROBAR(!s_vale("ANA "));
  COMPROBAR(!s_vale("AÑA"));
  COMPROBAR(!s_vale("A-B"));
  // Relleno que no es '\0'.
  char n[NOMBRE_TAM] = {'A', 'N', 'A', '\0', 'X', '\0', '\0', '\0'};
  COMPROBAR(!nombre_valido(n));
  COMPROBAR(nombre_caracter_valido('Z') && nombre_caracter_valido('0') &&
            nombre_caracter_valido(' ') && !nombre_caracter_valido('_'));
  COMPROBAR(nombre_igual("ANA", "ANA") && !nombre_igual("ANA", "ANAS") && nombre_igual("", ""));
}

static void prueba_recortar() {
  char n[NOMBRE_TAM];
  nombre_recortar("  ANA  ", n);
  COMPROBAR(igual(n, "ANA"));
  COMPROBAR(nombre_valido(n));
  nombre_recortar("       ", n);
  COMPROBAR(igual(n, ""));
  nombre_recortar("LA ROSA", n);
  COMPROBAR(igual(n, "LA ROSA"));
  nombre_recortar("A     B", n);
  COMPROBAR(igual(n, "A     B"));
  nombre_recortar("ABCDEF  ", n);
  COMPROBAR(igual(n, "ABCDEF"));
  nombre_recortar("ABCDEF G", n);   // cortado a 7 acaba en espacio: se quita
  COMPROBAR(igual(n, "ABCDEF"));
  nombre_recortar("ana", n);
  COMPROBAR(igual(n, ""));
  nombre_recortar(nullptr, n);
  COMPROBAR(igual(n, ""));
}

static void prueba_recientes() {
  NombresRecientes r;
  COMPROBAR(nombres_recientes_cuantos(r) == 0);
  COMPROBAR(nombres_recordar(r, "ANA"));
  COMPROBAR(nombres_recordar(r, "LUIS"));
  COMPROBAR(nombres_recientes_cuantos(r) == 2);
  COMPROBAR(igual(r.n[0], "LUIS") && igual(r.n[1], "ANA"));
  // Ya estaba: sube al principio, sin repetirse.
  COMPROBAR(nombres_recordar(r, "ANA"));
  COMPROBAR(igual(r.n[0], "ANA") && igual(r.n[1], "LUIS") && nombres_recientes_cuantos(r) == 2);
  // El primero otra vez: nada cambia.
  COMPROBAR(!nombres_recordar(r, "ANA"));
  // Vacío o que no vale: nada.
  COMPROBAR(!nombres_recordar(r, ""));
  COMPROBAR(!nombres_recordar(r, "ana"));
  COMPROBAR(!nombres_recordar(r, "ABCDEFGH"));
  COMPROBAR(!nombres_recordar(r, nullptr));
  // Tope de 8: el más viejo sale.
  const char *otros[] = {"B", "C", "D", "E", "F", "G", "H"};
  for (const char *o : otros) nombres_recordar(r, o);
  COMPROBAR(nombres_recientes_cuantos(r) == NOMBRES_RECIENTES);
  COMPROBAR(igual(r.n[0], "H") && igual(r.n[7], "ANA"));   // LUIS ya ha salido
  nombres_recordar(r, "I");
  COMPROBAR(nombres_recientes_cuantos(r) == NOMBRES_RECIENTES);
  COMPROBAR(igual(r.n[0], "I") && igual(r.n[7], "B"));
  for (int i = 0; i < NOMBRES_RECIENTES; i++) COMPROBAR(!igual(r.n[i], "ANA"));
}

static NombresGuardados s_ejemplo() {
  NombresGuardados g;
  nombre_copiar(g.config[0], "ANA");
  nombre_copiar(g.config[2], "WWWWWWG");
  nombre_copiar(g.partida[1], "LUIS");
  nombres_recordar(g.recientes, "ANA");
  nombres_recordar(g.recientes, "LUIS");
  return g;
}

static void prueba_bytes() {
  COMPROBAR(NOMBRES_GUARDADO_TAM == 129);
  const NombresGuardados g = s_ejemplo();
  uint8_t b[NOMBRES_GUARDADO_TAM];
  nombres_codificar(g, b);
  COMPROBAR(b[0] == 1);
  COMPROBAR(std::memcmp(b + 1, "ANA\0\0\0\0\0", 8) == 0);
  COMPROBAR(std::memcmp(b + 9, "\0\0\0\0\0\0\0\0", 8) == 0);
  COMPROBAR(std::memcmp(b + 17, "WWWWWWG\0", 8) == 0);
  COMPROBAR(std::memcmp(b + 33 + 8, "LUIS\0\0\0\0", 8) == 0);
  COMPROBAR(std::memcmp(b + 65, "LUIS\0\0\0\0", 8) == 0);
  COMPROBAR(std::memcmp(b + 73, "ANA\0\0\0\0\0", 8) == 0);
  for (size_t i = 81; i < NOMBRES_GUARDADO_TAM; i++) COMPROBAR(b[i] == 0);
  NombresGuardados leido;
  COMPROBAR(nombres_decodificar(b, sizeof b, leido));
  COMPROBAR(leido == g);
  // Vacío: todo a 0 salvo la versión, y se lee igual.
  nombres_codificar(NombresGuardados{}, b);
  COMPROBAR(b[0] == 1);
  for (size_t i = 1; i < NOMBRES_GUARDADO_TAM; i++) COMPROBAR(b[i] == 0);
  COMPROBAR(nombres_decodificar(b, sizeof b, leido) && leido == NombresGuardados{});
  // Lo que no vale se escribe limpio: un hueco y un repetido en los de siempre, un inválido.
  NombresGuardados sucio;
  nombre_copiar(sucio.config[0], "ana");
  nombre_copiar(sucio.recientes.n[1], "ANA");
  nombre_copiar(sucio.recientes.n[2], "ANA");
  nombre_copiar(sucio.recientes.n[3], "LUIS");
  nombres_codificar(sucio, b);
  COMPROBAR(nombres_decodificar(b, sizeof b, leido));
  COMPROBAR(leido.config[0][0] == '\0');
  COMPROBAR(igual(leido.recientes.n[0], "ANA") && igual(leido.recientes.n[1], "LUIS") &&
            nombres_recientes_cuantos(leido.recientes) == 2);
}

static void prueba_rechazos() {
  uint8_t b[NOMBRES_GUARDADO_TAM];
  nombres_codificar(s_ejemplo(), b);
  NombresGuardados leido = s_ejemplo();
  NombresGuardados vacio;
  COMPROBAR(!nombres_decodificar(nullptr, sizeof b, leido));
  COMPROBAR(!nombres_decodificar(b, sizeof b - 1, leido));
  auto rechaza = [&](size_t i, uint8_t v) {
    uint8_t c[NOMBRES_GUARDADO_TAM];
    std::memcpy(c, b, sizeof c);
    c[i] = v;
    NombresGuardados s = vacio;
    return !nombres_decodificar(c, sizeof c, s) && s == vacio;
  };
  COMPROBAR(rechaza(0, 2));          // otra versión
  COMPROBAR(rechaza(1, 'a'));        // minúscula
  COMPROBAR(rechaza(2, '-'));        // un carácter que no vale
  COMPROBAR(rechaza(1, ' '));        // espacio al principio
  COMPROBAR(rechaza(4, ' '));        // al final ("ANA ")
  COMPROBAR(rechaza(6, 'X'));        // relleno que no es '\0'
  COMPROBAR(rechaza(24, 'X'));       // el byte 7 ("WWWWWWGX")
  COMPROBAR(rechaza(65 + 24, 'Z'));  // un hueco en los de siempre (el 4.º, con el 3.º vacío)
  // Repetido en los de siempre: el segundo igual al primero.
  {
    uint8_t c[NOMBRES_GUARDADO_TAM];
    std::memcpy(c, b, sizeof c);
    std::memcpy(c + 73, "LUIS\0\0\0\0", 8);
    NombresGuardados s;
    COMPROBAR(!nombres_decodificar(c, sizeof c, s));
  }
  // Leer no toca salida si falla.
  COMPROBAR(leido == s_ejemplo());
}

static void prueba_config() {
  ConfigPartida c;
  c.jugadores = 3;
  nombre_copiar(c.nombres[0], "ANA");
  nombre_copiar(c.nombres[1], "ANA");   // repetido entre los que juegan: fuera
  nombre_copiar(c.nombres[2], "luis");  // no vale: fuera
  nombre_copiar(c.nombres[3], "ANA");   // no juega: se queda
  ConfigPartida n = config_normalizada_comun(c);
  COMPROBAR(igual(n.nombres[0], "ANA"));
  COMPROBAR(igual(n.nombres[1], ""));
  COMPROBAR(igual(n.nombres[2], ""));
  COMPROBAR(igual(n.nombres[3], "ANA"));
  // Al entrar el J4, el repetido sale.
  n.jugadores = 4;
  n = config_normalizada_comun(n);
  COMPROBAR(igual(n.nombres[3], ""));
  // Dos sin nombre no son repetidos.
  ConfigPartida d;
  d = config_normalizada_comun(d);
  for (int j = 0; j < JUGADORES_MAX; j++) COMPROBAR(igual(d.nombres[j], ""));
  // Distintos: el == de la config los compara.
  ConfigPartida e = d;
  nombre_copiar(e.nombres[2], "PEPE");
  COMPROBAR(!(e == d));
}

int main() {
  prueba_valido();
  prueba_recortar();
  prueba_recientes();
  prueba_bytes();
  prueba_rechazos();
  prueba_config();
  return comprobar_resumen("prueba_nombres");
}
