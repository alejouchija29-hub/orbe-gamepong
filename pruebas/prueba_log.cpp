// prueba_log.cpp — Pruebas de app/log (paso 76) en el PC, sin framework: el formato de una línea,
// el recorte en un límite de carácter UTF-8, el búfer circular (da la vuelta y pierde las más
// viejas) y el cursor de quien las lee (las perdidas se saltan).
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstring>
#include <string>

#include "app/log.h"
#include "comprobar.h"

static char s_buf[LOG_BUFER_TAM];

static std::string de(uint32_t num) {
  LineaLog l;
  if (!log_leer(num, l)) return "(nada)";
  return std::to_string(l.num) + " " + log_nivel_nombre(l.nivel) + " " + l.area + ": " + l.texto;
}

static void prueba_formato() {
  log_iniciar(s_buf, sizeof s_buf);
  COMPROBAR(log_primera() == 0 && log_siguiente() == 0);
  COMPROBAR(de(0) == "(nada)");
  log_info("juego", "activo %s (v%d)", "magic", 7);
  log_warn("guardado", "sin cambios\r\n");   // el salto del final se quita
  log_error("luz", "fallo");
  log_escribir(NivelLog::Info, "lvgl", "%s", "[Warn] algo\n");
  COMPROBAR(log_primera() == 0 && log_siguiente() == 4);
  COMPROBAR(de(0) == "0 info juego: activo magic (v7)");
  COMPROBAR(de(1) == "1 warn guardado: sin cambios");
  COMPROBAR(de(2) == "2 error luz: fallo");
  COMPROBAR(de(3) == "3 info lvgl: [Warn] algo");
  COMPROBAR(de(4) == "(nada)");   // aún no hay una cuarta
  COMPROBAR(igual(log_nivel_nombre(NivelLog::Aviso), "warn"));
  // Sin texto o con un área larga: el área se corta, el texto vacío vale.
  log_info("una_area_demasiado_larga", "%s", "");
  COMPROBAR(de(4) == "4 info una_area_demasi: ");
}

static void prueba_utf8() {
  log_iniciar(s_buf, sizeof s_buf);
  // Una línea larga con tildes (2 bytes): se corta en LOG_TEXTO_MAX o antes, nunca a mitad.
  std::string t;
  while (t.size() < LOG_TEXTO_MAX + 20) t += "ñ";
  log_info("juego", "%s", t.c_str());
  LineaLog l;
  COMPROBAR(log_leer(0, l));
  const size_t n = std::strlen(l.texto);
  COMPROBAR(n <= LOG_TEXTO_MAX && n % 2 == 0);   // ñ son 2 bytes: ninguna partida
  for (size_t i = 0; i + 1 < n; i += 2) {
    COMPROBAR((unsigned char)l.texto[i] == 0xC3 && (unsigned char)l.texto[i + 1] == 0xB1);
  }
  // De 3 bytes (€) con un corte que cae dentro.
  log_iniciar(s_buf, sizeof s_buf);
  std::string a(LOG_TEXTO_MAX - 1, 'a');
  log_info("x", "%s€", a.c_str());   // el € empieza en el byte 159 y no cabe entero
  COMPROBAR(log_leer(0, l) && std::strlen(l.texto) == LOG_TEXTO_MAX - 1);
  // Justo al límite: entra entero.
  std::string b(LOG_TEXTO_MAX, 'b');
  log_info("x", "%s", b.c_str());
  COMPROBAR(log_leer(1, l) && std::strlen(l.texto) == LOG_TEXTO_MAX);
}

static void prueba_circular() {
  log_iniciar(s_buf, sizeof s_buf);
  // Líneas de ~100 bytes: el búfer da la vuelta y se quedan las últimas, en orden y enteras.
  const std::string relleno(80, 'r');
  for (int i = 0; i < 200; i++) log_info("area", "%03d %s", i, relleno.c_str());
  COMPROBAR(log_siguiente() == 200);
  COMPROBAR(log_primera() > 100 && log_primera() < 200);
  const uint32_t primera = log_primera();
  for (uint32_t k = primera; k < 200; k++) {
    LineaLog l;
    COMPROBAR(log_leer(k, l) && l.num == k);
    char esperado[8];
    std::snprintf(esperado, sizeof esperado, "%03u ", (unsigned)k);
    COMPROBAR(std::strncmp(l.texto, esperado, 4) == 0 && std::strlen(l.texto) == 84);
  }
  // Un cursor que se ha quedado atrás salta a la más vieja que queda.
  LineaLog l;
  COMPROBAR(log_leer(0, l) && l.num == primera);
  // Un cursor al final no da nada; uno de más allá, tampoco.
  COMPROBAR(!log_leer(200, l) && !log_leer(5000, l));
  // Sigue escribiéndose con los números que tocan.
  log_info("area", "nueva");
  COMPROBAR(log_siguiente() == 201 && log_leer(200, l) && std::strcmp(l.texto, "nueva") == 0);
  COMPROBAR(log_primera() >= primera);
}

static void prueba_sin_bufer() {
  log_iniciar(nullptr, 0);
  log_info("a", "no se guarda");
  LineaLog l;
  COMPROBAR(log_siguiente() == 0 && !log_leer(0, l));
  log_iniciar(s_buf, 8);   // no cabe ni una línea
  log_info("a", "tampoco");
  COMPROBAR(log_siguiente() == 0 && !log_leer(0, l));
  log_iniciar(s_buf, sizeof s_buf);
  log_vaciar();
  COMPROBAR(log_siguiente() == 0);
  log_info("a", "b");
  COMPROBAR(de(0) == "0 info a: b");
}

int main() {
  prueba_formato();
  prueba_utf8();
  prueba_circular();
  prueba_sin_bufer();
  return comprobar_resumen("prueba_log");
}
