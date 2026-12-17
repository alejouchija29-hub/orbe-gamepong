// textos.cpp — Todos los textos que se ven en la pantalla, en cada idioma, sin LVGL.
// Las medidas (que cada uno cabe en su sitio con su fuente, en los dos idiomas) las
// comprueba pruebas/prueba_textos.cpp.

#include "textos.h"

// Una fila por texto, en el orden de Texto, con el español y el inglés en la misma línea
// (columnas en el orden de Idioma). Los comentarios dicen dónde se ve cada uno cuando no
// es evidente.
static const char *const S_TEXTOS[][IDIOMAS] = {
    // Menú principal.
    {"CONTINUAR", "CONTINUE"},
    {"NUEVA PARTIDA", "NEW GAME"},
    {"HERRAMIENTAS", "TOOLS"},
    {"FORMATO", "FORMAT"},
    {"DISPOSITIVO", "DEVICE"},
    {"PARTIDA A MEDIAS", "GAME IN PROGRESS"},
    {"DADOS Y SORTEOS", "DICE AND DRAWS"},
    {"JUGADORES Y VIDAS", "PLAYERS AND LIFE"},
    {"PANTALLA E IDIOMA", "SCREEN & LANGUAGE"},
    // HERRAMIENTAS y la tirada.
    {"DADO", "DICE"},
    {"MONEDA", "COIN"},
    {"CARA O CRUZ", "HEADS OR TAILS"},
    // QUIÉN EMPIEZA (paso 56).
    {"QUIÉN EMPIEZA", "WHO STARTS"},
    {"A", "TO"},
    {"?", "?"},
    {"TOCA PARA TIRAR", "TAP TO ROLL"},
    {"TOCA PARA TIRAR", "TAP TO FLIP"},
    {"TOTAL", "TOTAL"},
    {"CARA", "HEADS"},
    {"CRUZ", "TAILS"},
    // Pausa.
    {"SEGUIR", "RESUME"},
    {"REINICIAR", "RESTART"},
    {"SALIR AL MENÚ", "EXIT TO MENU"},
    {"DESCARTAR", "DISCARD"},
    {"A LA PARTIDA", "BACK TO THE GAME"},
    {"DESDE CERO", "START OVER"},
    {"SE GUARDA", "GAME IS SAVED"},
    {"SE BORRA", "GAME IS DELETED"},
    {"TURNO ATRÁS", "PREVIOUS TURN"},
    // Valores de SÍ o NO.
    {"NO", "NO"},
    {"SÍ", "YES"},
    // Fin de la partida.
    {"TERMINAR", "FINISH"},
    {"CORREGIR", "CORRECT"},
    {"EMPATE", "DRAW"},
    {"HAS PERDIDO", "YOU LOST"},   // paso 85.4
    {"GANA LA PARTIDA", "WINS THE GAME"},
    {"NADIE EN PIE", "NO ONE STANDING"},
    {"VOLVER AL MENÚ", "BACK TO MENU"},
    {"SEGUIR JUGANDO", "KEEP PLAYING"},
    // Jugadores.
    {"JUGADOR", "PLAYER"},
    {"J", "P"},
    // FORMATO.
    {"JUGADORES", "PLAYERS"},
    {"VISTA", "LAYOUT"},
    {"COLORES", "COLORS"},
    {"CONTADORES", "COUNTERS"},
    {"ACTIVOS", "ACTIVE"},
    {"ACTIVO", "ACTIVE"},
    {"COLOR", "COLOR"},
    {"TURNOS", "TURNS"},
    {"CUÁNTOS", "HOW MANY"},
    {"NOMBRE", "NAME"},
    {"SIN NOMBRE", "NO NAME"},
    {"NUEVO", "NEW"},
    {"OK", "OK"},
    {"REPETIDO", "TAKEN"},
    {"MODO", "MODE"},
    {"PERSONALIZADO", "CUSTOM"},
    // Disposiciones.
    {"FRENTE", "SPLIT"},
    {"LISTA", "LIST"},
    {"FOCO", "FOCUS"},
    {"MESA", "TABLE"},
    {"DOS Y DOS", "2 BY 2"},   // "TWO BY TWO" (280) no cabía entre las flechas (paso 53.5)
    {"SOLO", "SOLO"},   // paso 85.2: la partida de un jugador
    // Colores.
    {"AZUL", "BLUE"},
    {"ROSA", "PINK"},
    {"TURQUESA", "TURQUOISE"},
    {"VIOLETA", "VIOLET"},
    {"PLATA", "SILVER"},
    {"ARENA", "SAND"},
    {"LIMA", "LIME"},
    {"FUCSIA", "FUCHSIA"},
    // DISPOSITIVO.
    {"BRILLO", "BRIGHTNESS"},
    {"ATENUAR", "DIM"},
    {"APAGAR", "SLEEP"},
    {"VIBRACIÓN", "VIBRATION"},   // paso 82.1
    {"BATERÍA", "BATTERY"},
    {"IDIOMA", "LANGUAGE"},
    {"VERSIÓN", "VERSION"},
    {"ORBE", "ORBE"},
    {"V", "V"},
    {"NUNCA", "NEVER"},
    {"S", "S"},
    {"MIN", "MIN"},
    // SIN JUEGOS: la dirección de la web, donde se mandan los juegos a la placa.
    {"SIN JUEGOS", "NO GAMES"},
    {"CONÉCTALA EN", "CONNECT IT AT"},
    {"ORBE.DEIMIAN86.DEV", "ORBE.DEIMIAN86.DEV"},
    // Juegos: FORMATO › JUEGO y lo que se ve al recibir uno.
    {"JUEGO", "GAME"},
    {"GUARDADO", "SAVED"},
    // La pregunta de FORMATO › JUEGO: sus respuestas y el aviso; y las de confirmar el
    // borrado (con el rótulo BORRAR).
    {"CAMBIAR", "SWITCH"},
    {"BORRAR", "DELETE"},
    {"VOLVER", "BACK"},
    {"SE PIERDE LA PARTIDA", "GAME WILL BE LOST"},
    {"¿NO?", "NO?"},
    {"¿SÍ?", "YES?"},
    // La espera del reinicio al cambiar de juego (con el nombre del juego debajo).
    {"CAMBIANDO", "SWITCHING"},
    // El menú radial (paso 57): los atajos, en su centro.
    {"AL AZAR", "RANDOM"},
    {"MENÚ", "MENU"},
    {"PASAR", "PASS"},
    // El historial (paso 60).
    {"HISTORIAL", "HISTORY"},
    {"CAMBIOS", "CHANGES"},
    {"CAMBIO", "CHANGE"},
    {"SIN CAMBIOS", "NO CHANGES"},
    {"TURNO", "TURN"},
    {"TIEMPO", "TIME"},
    {"TURNO DE", "TURN"},
    {"EMPIEZA", "STARTS"},
    {"FUERA", "OUT"},
    {"VUELVE", "BACK"},
    {"GANA", "WINS"},
    {"SE REANUDA", "RESUMED"},
    {"POR TURNO", "PER TURN"},
    {"EN EL TIEMPO", "OVER TIME"},
    // NADIE: quién ataca sin atacante, en el selector (paso 69.3).
    {"NADIE", "NO ONE"},
    // El título del selector (paso 69.3).
    {"¿QUIÉN ATACA?", "WHO ATTACKS?"},
    // La píldora de la cabecera de LISTA (paso 69.4).
    {"ATACA", "ATTACKS"},
    // El selector de un estado (paso 72.4).
    {"NADA", "NONE"},
    // El subtítulo de CONTADORES en la pausa (paso 72.6).
    {"EN ESTA PARTIDA", "THIS GAME"},
    // El rótulo del centro de AL AZAR (paso 74.6).
    {"LE TOCA", "PICKED"},
    // BLUETOOTH y la pregunta de la placa (paso 77).
    {"BLUETOOTH", "BLUETOOTH"},
    {"CONECTADA", "CONNECTED"},
    {"UN ORDENADOR", "A COMPUTER"},
    {"TOCA PARA", "TAP TO"},
    {"CONECTAR", "CONNECT"},
    {"MANTÉN: NO", "HOLD: NO"},
    // Scrolls (fases 4 y 5): HERRAMIENTAS › SCROLLS, sus páginas y DISPOSITIVO › IMPRESORA.
    {"SCROLLS", "SCROLLS"},
    {"SIN SCROLLS", "NO SCROLLS"},
    {"CRÉALOS EN LA WEB", "CREATE ON THE WEB"},
    {"COPIAS", "COPIES"},
    {"TOCA: IMPRIMIR", "TAP: PRINT"},
    {"TOCA: EMPEZAR", "TAP: START"},
    {"TOCA: SIGUIENTE", "TAP: NEXT"},
    {"BUSCANDO", "SEARCHING"},
    {"CONECTANDO", "CONNECTING"},
    {"IMPRIMIENDO", "PRINTING"},
    {"DE", "OF"},
    {"MANTÉN: PARAR", "HOLD: STOP"},
    {"TOCA: REPETIR", "TAP: RETRY"},
    {"IMPRESORA", "PRINTER"},
    {"NINGUNA", "NONE"},
    {"TOCA: BUSCAR", "TAP: SEARCH"},
    {"CAMPO", "FIELD"},
    // Los motivos de un fallo al imprimir o buscar (en el orden de FalloTrabajo).
    {"NO LA ENCUENTRO", "NOT FOUND"},
    {"SIN PAPEL", "NO PAPER"},
    {"SE HA CORTADO", "DISCONNECTED"},
    {"NO RESPONDE", "NOT RESPONDING"},
    {"DIRECTO POR BLUETOOTH", "LIVE OVER BLUETOOTH"},
    {"SIN MEMORIA", "OUT OF MEMORY"},
    {"ILEGIBLE", "UNREADABLE"},
    {"WEB CONECTADA", "WEB CONNECTED"},
};
static_assert(sizeof S_TEXTOS / sizeof S_TEXTOS[0] == TEXTOS, "una fila por texto");

// Un nombre por idioma, en el orden de Idioma.
static const char *const S_IDIOMA_NOMBRES[] = {"ESPAÑOL", "ENGLISH"};
static_assert(sizeof S_IDIOMA_NOMBRES / sizeof S_IDIOMA_NOMBRES[0] == IDIOMAS,
              "un nombre por idioma");

// El índice de la columna del idioma i: el de serie si es desconocido.
static int s_columna(Idioma i) {
  const int c = static_cast<int>(i);
  return c >= 0 && c < IDIOMAS ? c : static_cast<int>(IDIOMA_DEFECTO);
}

const char *texto(Texto t, Idioma i) {
  const int f = static_cast<int>(t);
  if (f < 0 || f >= TEXTOS) return "";
  return S_TEXTOS[f][s_columna(i)];
}

bool texto_jugador_delante(Texto t, Idioma i) {
  const bool en = s_columna(i) == static_cast<int>(Idioma::En);
  switch (t) {
    case Texto::FilaFuera:
    case Texto::FilaVuelve: return true;
    case Texto::FilaTurno:
    case Texto::FilaEmpieza:
    case Texto::FilaGana: return en;
    default: return false;
  }
}

const char *idioma_nombre(Idioma i) {
  return S_IDIOMA_NOMBRES[s_columna(i)];
}
