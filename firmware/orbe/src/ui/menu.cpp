// menu.cpp — Opciones de los menús y textos de las páginas de FORMATO y DISPOSITIVO,
// sin LVGL.

#include "menu.h"

#include <stdio.h>
#include <algorithm>

#include "textos.h"

// El texto de la tabla de cada opción. Resultado no tiene: lo pone pagina_fin().
const char *menu_rotulo(OpcionMenu o, Idioma i) {
  switch (o) {
    case OpcionMenu::Continuar: return texto(Texto::Continuar, i);
    case OpcionMenu::NuevaPartida: return texto(Texto::NuevaPartida, i);
    case OpcionMenu::Herramientas: return texto(Texto::Herramientas, i);
    case OpcionMenu::Formato: return texto(Texto::Formato, i);
    case OpcionMenu::Dispositivo: return texto(Texto::Dispositivo, i);
    case OpcionMenu::Seguir: return texto(Texto::Seguir, i);
    case OpcionMenu::Reiniciar: return texto(Texto::Reiniciar, i);
    case OpcionMenu::SalirAlMenu: return texto(Texto::SalirAlMenu, i);
    case OpcionMenu::Dado: return texto(Texto::Dado, i);
    case OpcionMenu::Moneda: return texto(Texto::Moneda, i);
    case OpcionMenu::Sorteo: return texto(Texto::Sorteo, i);
    case OpcionMenu::Descartar: return texto(Texto::Descartar, i);
    case OpcionMenu::Resultado: return "";   // "JUGADOR n" o "EMPATE": pagina_fin()
    case OpcionMenu::Terminar: return texto(Texto::Terminar, i);
    case OpcionMenu::Corregir: return texto(Texto::Corregir, i);
    case OpcionMenu::TurnoAnterior: return texto(Texto::TurnoAnterior, i);
    case OpcionMenu::Historial: return texto(Texto::Historial, i);
    case OpcionMenu::Contadores: return texto(Texto::Contadores, i);   // paso 72.6
    case OpcionMenu::Scrolls: return texto(Texto::Scrolls, i);
  }
  return "";
}

const char *fila_formato_rotulo(const DefinicionJuego &def, FilaFormato f, Idioma i) {
  switch (f.tipo) {
    case TipoFilaFormato::Jugadores: return texto(Texto::Jugadores, i);
    case TipoFilaFormato::Contador:
      if (f.contador < 0 || f.contador >= def.n_contadores || f.contador >= CONTADORES_MAX) {
        return "";
      }
      return juego_texto(def.contadores[f.contador].nombre);
    case TipoFilaFormato::Marcador:   // paso 70.1: su nombre ("MONARCA")
      if (f.marcador < 0 || f.marcador >= def.n_marcadores || f.marcador >= MARCADORES_MAX) {
        return "";
      }
      return juego_texto(def.marcadores[f.marcador].nombre);
    case TipoFilaFormato::Vista: return texto(Texto::Vista, i);
    case TipoFilaFormato::GrupoJugadores: return texto(Texto::Jugadores, i);   // paso 62
    case TipoFilaFormato::Contadores: return texto(Texto::Contadores, i);
    case TipoFilaFormato::Juego: return texto(Texto::Juego, i);
    case TipoFilaFormato::Turnos: return texto(Texto::Turnos, i);
    case TipoFilaFormato::Modo: return texto(Texto::Modo, i);   // paso 65
  }
  return "";
}

const char *fila_ajustes_rotulo(AjustePantalla a, Idioma i) {
  switch (a) {
    case AjustePantalla::Brillo: return texto(Texto::Brillo, i);
    case AjustePantalla::Atenuar: return texto(Texto::Atenuar, i);
    case AjustePantalla::Apagar: return texto(Texto::Apagar, i);
    case AjustePantalla::Vibracion: return texto(Texto::Vibracion, i);   // paso 82.1
    case AjustePantalla::Bateria: return texto(Texto::Bateria, i);
    case AjustePantalla::Idioma: return texto(Texto::Idioma, i);
    case AjustePantalla::Bluetooth: return texto(Texto::Bluetooth, i);
    case AjustePantalla::Impresora: return texto(Texto::Impresora, i);
    case AjustePantalla::Version: return texto(Texto::Version, i);
  }
  return "";
}

// "15 S", "2 MIN" o "NUNCA", de los milisegundos de una opción (0 = nunca, como en
// TiemposInactividad): menos de un minuto, en segundos; si no, en minutos. Todas las
// opciones de hoy son segundos o minutos enteros (prueba_menu lo comprueba al leerlas de
// vuelta).
static void s_tiempo(uint32_t ms, Idioma i, char (&salida)[MENU_ROTULO_TAM]) {
  if (ms == 0) {
    snprintf(salida, sizeof salida, "%s", texto(Texto::Nunca, i));
    return;
  }
  const unsigned s = static_cast<unsigned>(ms / 1000);
  if (s < 60) {
    snprintf(salida, sizeof salida, "%u %s", s, texto(Texto::UnidadSegundos, i));
  } else {
    snprintf(salida, sizeof salida, "%u %s", s / 60, texto(Texto::UnidadMinutos, i));
  }
}

// ajustes_atenuar_ms() y ajustes_apagar_ms() ya acotan el índice: uno fuera de rango no
// lee fuera de sus tablas.
void fila_ajustes_atenuar_texto(int indice, Idioma i, char (&salida)[MENU_ROTULO_TAM]) {
  s_tiempo(ajustes_atenuar_ms(indice), i, salida);
}

void fila_ajustes_apagar_texto(int indice, Idioma i, char (&salida)[MENU_ROTULO_TAM]) {
  s_tiempo(ajustes_apagar_ms(indice), i, salida);
}

// El valor de VISTA. UNO está reservada (paso 72): no se elige y, si una config la llevara, se
// ve como FOCO (en lo que se convierte al leerla). Una disposición fuera de rango, como DOS Y DOS.
const char *fila_formato_vista_texto(Disposicion d, Idioma i) {
  Texto t = Texto::DisposicionDosYDos;
  switch (d) {
    case Disposicion::Frente: t = Texto::DisposicionFrente; break;
    case Disposicion::Uno:
    case Disposicion::Foco: t = Texto::DisposicionFoco; break;
    case Disposicion::Lista: t = Texto::DisposicionLista; break;
    case Disposicion::Alrededor: t = Texto::DisposicionMesa; break;
    case Disposicion::DosYDos: break;
    case Disposicion::Solo: t = Texto::DisposicionSolo; break;
  }
  return texto(t, i);
}

// Los colores van seguidos en la tabla, en el orden de la paleta (textos.h): basta sumar el
// índice, acotado.
const char *color_nombre(int color, Idioma i) {
  const int k = std::clamp(color, 0, CONFIG_COLORES - 1);
  return texto(static_cast<Texto>(static_cast<int>(Texto::ColorAzul) + k), i);
}
static_assert(static_cast<int>(Texto::ColorFucsia) - static_cast<int>(Texto::ColorAzul) + 1 ==
                  CONFIG_COLORES,
              "un nombre por color de la paleta, seguidos");

// "SÍ" o "NO" (VENENO, COMANDANTE, BATERÍA y BLUETOOTH).
static const char *s_si_no(bool si, Idioma i) {
  return texto(si ? Texto::Si : Texto::No, i);
}

void fila_formato_valor(const DefinicionJuego &def, const ConfigPartida &c, FilaFormato f,
                        Idioma i, char (&salida)[MENU_ROTULO_TAM]) {
  switch (f.tipo) {
    case TipoFilaFormato::Jugadores:
      snprintf(salida, sizeof salida, "%d", c.jugadores);
      return;
    case TipoFilaFormato::Contador: {
      // El ajuste de su contador: un número (Inicio) o SÍ/NO (Activable).
      const int k = f.contador;
      if (k < 0 || k >= def.n_contadores || k >= CONTADORES_MAX) break;
      switch (def.contadores[k].ajuste.tipo) {
        case TipoAjuste::Inicio: snprintf(salida, sizeof salida, "%d", c.ajustes[k]); return;
        case TipoAjuste::Activable:
          snprintf(salida, sizeof salida, "%s", s_si_no(c.ajustes[k] != 0, i));
          return;
        case TipoAjuste::Ninguno: break;
      }
      break;
    }
    case TipoFilaFormato::Marcador: {
      // Paso 70.1: SÍ/NO, como un contador activable.
      const int m = f.marcador;
      if (m < 0 || m >= def.n_marcadores || m >= MARCADORES_MAX) break;
      if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) break;
      snprintf(salida, sizeof salida, "%s", s_si_no(config_marcador_activo(def, c, m), i));
      return;
    }
    case TipoFilaFormato::Vista:
      snprintf(salida, sizeof salida, "%s", fila_formato_vista_texto(c.disposicion, i));
      return;
    case TipoFilaFormato::GrupoJugadores: break;   // sin texto: la página pinta los círculos
    case TipoFilaFormato::Contadores: break;   // fila_formato_contadores_resumen
    case TipoFilaFormato::Juego: break;   // el nombre lo sabe el gestor (pagina_juego)
    case TipoFilaFormato::Turnos:
      snprintf(salida, sizeof salida, "%s", s_si_no(c.turnos, i));
      return;
    case TipoFilaFormato::Modo: {
      // El nombre del modo que lleva c (en el idioma del juego) o PERSONALIZADO (paso 65).
      const int p = config_modo(def, c);
      snprintf(salida, sizeof salida, "%s",
               p >= 0 ? juego_texto(def.presets[p].nombre) : texto(Texto::Personalizado, i));
      return;
    }
  }
  salida[0] = '\0';
}

void fila_formato_contadores_resumen(const DefinicionJuego &def, const ConfigPartida &c,
                                     Idioma i, char (&salida)[MENU_RESUMEN_TAM]) {
  const int principal = juego_principal(def);
  const bool con_inicio =
      principal >= 0 && def.contadores[principal].ajuste.tipo == TipoAjuste::Inicio;
  int activables = 0;
  int activos = 0;
  for (int k = 0; k < def.n_contadores && k < CONTADORES_MAX; k++) {
    if (def.contadores[k].ajuste.tipo != TipoAjuste::Activable) continue;
    activables++;
    if (c.ajustes[k] != 0) activos++;
  }
  // Paso 70.1: los marcadores activables cuentan igual ("N ACTIVOS").
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (def.marcadores[m].ajuste.tipo != TipoAjuste::Activable) continue;
    activables++;
    if (config_marcador_activo(def, c, m)) activos++;
  }
  const char *nombre = texto(activos == 1 ? Texto::ResumenActivo : Texto::ResumenActivos, i);
  if (con_inicio && activables > 0) {
    snprintf(salida, sizeof salida, "%d / %d %s", c.ajustes[principal], activos, nombre);
  } else if (con_inicio) {
    snprintf(salida, sizeof salida, "%d", c.ajustes[principal]);
  } else if (activables > 0) {
    snprintf(salida, sizeof salida, "%d %s", activos, nombre);
  } else {
    salida[0] = '\0';
  }
}

void fila_ajustes_valor(const AjustesPantalla &a, AjustePantalla f, Idioma i,
                        char (&salida)[MENU_ROTULO_TAM]) {
  switch (f) {
    case AjustePantalla::Brillo: snprintf(salida, sizeof salida, "%d", a.brillo); return;
    case AjustePantalla::Atenuar: fila_ajustes_atenuar_texto(a.atenuar, i, salida); return;
    case AjustePantalla::Apagar: fila_ajustes_apagar_texto(a.apagar, i, salida); return;
    case AjustePantalla::Vibracion:
      snprintf(salida, sizeof salida, "%s", s_si_no(a.vibracion, i));
      return;
    case AjustePantalla::Bateria:
      snprintf(salida, sizeof salida, "%s", s_si_no(a.bateria_porcentaje, i));
      return;
    case AjustePantalla::Idioma:
      // El endónimo, sin i: así se encuentra el propio aunque no se entienda la pantalla.
      snprintf(salida, sizeof salida, "%s", idioma_nombre(a.idioma));
      return;
    case AjustePantalla::Bluetooth:
      snprintf(salida, sizeof salida, "%s", s_si_no(a.bluetooth, i));
      return;
    case AjustePantalla::Impresora: break;   // sin valor: ver pagina_impresora()
    case AjustePantalla::Version: break;   // sin valor: ver pagina_version()
  }
  salida[0] = '\0';
}

// "NOMBRE: VALOR", o solo el nombre si no hay valor.
static void s_linea(const char *nombre, const char *valor, char (&texto)[MENU_LINEA_TAM]) {
  if (valor[0] == '\0') {
    snprintf(texto, sizeof texto, "%s", nombre);
  } else {
    snprintf(texto, sizeof texto, "%s: %s", nombre, valor);
  }
}

void fila_formato_linea(const DefinicionJuego &def, const ConfigPartida &c, FilaFormato f,
                        char (&texto)[MENU_LINEA_TAM]) {
  char valor[MENU_RESUMEN_TAM];
  if (f.tipo == TipoFilaFormato::Contadores) {
    fila_formato_contadores_resumen(def, c, Idioma::Es, valor);   // el Serial, en español
  } else {
    char corto[MENU_ROTULO_TAM];
    fila_formato_valor(def, c, f, Idioma::Es, corto);
    snprintf(valor, sizeof valor, "%s", corto);
  }
  s_linea(fila_formato_rotulo(def, f, Idioma::Es), valor, texto);
}

void fila_ajustes_linea(const AjustesPantalla &a, AjustePantalla f,
                        char (&texto)[MENU_LINEA_TAM]) {
  char valor[MENU_ROTULO_TAM];
  fila_ajustes_valor(a, f, Idioma::Es, valor);   // el Serial, en español
  s_linea(fila_ajustes_rotulo(f, Idioma::Es), valor, texto);
}
