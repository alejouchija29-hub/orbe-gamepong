// prueba_registro_partidas.cpp — Los ficheros de partidas (paso 60, app/registro_partidas):
// nombres y números, la siguiente, qué borrar para quedarse en 20 (nunca la activa) y los bytes
// de la NVS.

#include "app/historial.h"
#include "app/registro_partidas.h"
#include "comprobar.h"

static_assert(REGISTRO_ESPACIO_MIN == 2u * HISTORIAL_FICHERO_MAX,
              "copia de HISTORIAL_FICHERO_MAX en registro_partidas.h");

int main() {
  char b[REGISTRO_RUTA_TAM];
  COMPROBAR(registro_nombre(31, b, sizeof b) && igual(b, "00000031.jsonl"));
  COMPROBAR(!registro_nombre(0, b, sizeof b) && igual(b, ""));
  COMPROBAR(!registro_nombre(REGISTRO_NUMERO_MAX + 1, b, sizeof b));
  COMPROBAR(registro_nombre(REGISTRO_NUMERO_MAX, b, sizeof b) && igual(b, "99999999.jsonl"));
  COMPROBAR(registro_ruta("/partidas", 31, false, b, sizeof b) &&
            igual(b, "/partidas/00000031.jsonl"));
  COMPROBAR(registro_ruta("/partidas", 31, true, b, sizeof b) &&
            igual(b, "/partidas/00000031.jsonl.tmp"));
  uint32_t n = 0;
  COMPROBAR(registro_numero("00000031.jsonl", n) && n == 31);
  COMPROBAR(!registro_numero("00000000.jsonl", n));
  COMPROBAR(!registro_numero("0000031.jsonl", n));
  COMPROBAR(!registro_numero("00000031.json", n));
  COMPROBAR(!registro_numero("0000003a.jsonl", n));
  COMPROBAR(!registro_numero("00000031.jsonl.tmp", n));
  COMPROBAR(registro_es_temporal("00000031.jsonl.tmp") && !registro_es_temporal("00000031.jsonl"));

  EstadoRegistro e;
  const uint32_t ns[] = {5, 3, 9};
  COMPROBAR(registro_siguiente(e, ns, 3) == 10);
  e.ultimo = 12;
  COMPROBAR(registro_siguiente(e, ns, 3) == 13);
  COMPROBAR(registro_siguiente(e, nullptr, 0) == 13);
  e.ultimo = REGISTRO_NUMERO_MAX;
  COMPROBAR(registro_siguiente(e, ns, 3) == 0);

  // 20 ficheros (1..20) y la activa la 1: para crear otro se borra la 2 (la 1 es la activa).
  uint32_t lista[20], borrar[20];
  for (int i = 0; i < 20; i++) lista[i] = static_cast<uint32_t>(20 - i);
  COMPROBAR(registro_a_borrar(lista, 20, 1, 20, true, borrar) == 1 && borrar[0] == 2);
  COMPROBAR(registro_a_borrar(lista, 20, 0, 20, true, borrar) == 1 && borrar[0] == 1);
  COMPROBAR(registro_a_borrar(lista, 20, 0, 20, false, borrar) == 0);
  // Con el máximo a 3 (la prueba de la placa): se quedan 2 más la nueva.
  COMPROBAR(registro_a_borrar(lista, 20, 20, 3, true, borrar) == 18);
  COMPROBAR(borrar[0] == 1 && borrar[17] == 18);
  COMPROBAR(registro_mas_viejo(lista, 20, 1) == 2 && registro_mas_viejo(lista, 0, 0) == 0);
  // Solo la activa: nada que borrar.
  const uint32_t una[] = {7};
  COMPROBAR(registro_a_borrar(una, 1, 7, 1, true, borrar) == 0);
  COMPROBAR(registro_mas_viejo(una, 1, 7) == 0);

  // La NVS: ida y vuelta, y otra versión no.
  EstadoRegistro r{0x1a2b3c4d, 31, 30};
  uint8_t bytes[REGISTRO_TAM];
  registro_codificar(r, bytes);
  COMPROBAR(bytes[0] == 1 && bytes[1] == 0x4d && bytes[4] == 0x1a && bytes[5] == 31);
  EstadoRegistro l;
  COMPROBAR(registro_decodificar(bytes, sizeof bytes, l) && l == r);
  bytes[0] = 2;
  COMPROBAR(!registro_decodificar(bytes, sizeof bytes, l));
  COMPROBAR(!registro_decodificar(bytes, sizeof bytes - 1, l));
  return comprobar_resumen("prueba_registro_partidas");
}
