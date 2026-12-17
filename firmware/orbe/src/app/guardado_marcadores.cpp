// guardado_marcadores.cpp — Los bytes de los marcadores (ver guardado_marcadores.h).

#include "guardado_marcadores.h"

void guardado_codificar_marcadores(const EstadoMarcadores &e,
                                   uint8_t (&bytes)[GUARDADO_MARCADORES_TAM]) {
  bytes[0] = GUARDADO_MARCADORES_VERSION;
  for (int m = 0; m < MARCADORES_MAX; m++) bytes[1 + m] = static_cast<uint8_t>(e.v[m]);
}

bool guardado_decodificar_marcadores(const DefinicionJuego &def, const uint8_t *bytes, size_t n,
                                     EstadoMarcadores &e) {
  marcadores_reiniciar(def, e);
  if (bytes == nullptr || n != GUARDADO_MARCADORES_TAM || bytes[0] != GUARDADO_MARCADORES_VERSION) {
    return false;
  }
  EstadoMarcadores leido;
  for (int m = 0; m < MARCADORES_MAX; m++) leido.v[m] = static_cast<int8_t>(bytes[1 + m]);
  // Aquí solo los rangos, con todos los marcadores activos: qué marcadores se juegan lo dice la
  // config de la partida, y lo mira GestorPantallas::cargar_marcadores() (paso 70.1).
  ConfigPartida todos;
  todos.marcadores = 0xFF;
  if (!marcadores_validos(def, todos, leido)) return false;
  e = leido;
  return true;
}
