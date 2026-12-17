// pagina_mesa.cpp — Lo que pinta la mesa, sin LVGL. Qué y por qué, en pagina_mesa.h.

#include "pagina_mesa.h"

#include <stdio.h>
#include <string.h>

#include "aspecto_contador.h"
#include "nombre_jugador.h"
#include "textos.h"

bool SectorMesa::operator==(const SectorMesa &o) const {
  return jugador == o.jugador && color == o.color && valor == o.valor &&
         strcmp(numero, o.numero) == 0 &&
         strcmp(rotulo, o.rotulo) == 0 && rotulo_talla == o.rotulo_talla &&
         strcmp(etiqueta, o.etiqueta) == 0 &&
         etiqueta_contador == o.etiqueta_contador && elegido == o.elegido &&
         perdido == o.perdido && lleva_etiqueta == o.lleva_etiqueta &&
         llenado == o.llenado && strcmp(cambio, o.cambio) == 0 &&
         lleva_cambio == o.lleva_cambio && cambio_malo == o.cambio_malo &&
         letal == o.letal && meta == o.meta && victima == o.victima && rival == o.rival &&
         apagado == o.apagado && atacante == o.atacante && atacada == o.atacada &&
         numero_tono == o.numero_tono && tono == o.tono;
}

bool PildoraLista::operator==(const PildoraLista &o) const {
  return visible == o.visible && strcmp(texto, o.texto) == 0 && talla == o.talla &&
         color == o.color && deducida == o.deducida;
}

bool PaginaMesa::operator==(const PaginaMesa &o) const {
  if (disposicion != o.disposicion || idioma != o.idioma || jugadores != o.jugadores ||
      elegido != o.elegido || !(capsulas == o.capsulas) || !(centro == o.centro) ||
      !(boton == o.boton) ||
      strcmp(titulo, o.titulo) != 0 || titulo_tono != o.titulo_tono ||
      !(pildora == o.pildora) || pareja != o.pareja || filas != o.filas) {
    return false;
  }
  for (int k = 0; k < filas && k < JUGADORES_MAX; k++) {
    if (fila_jugador[k] != o.fila_jugador[k] || !(marcas_lista[k] == o.marcas_lista[k])) return false;
  }
  for (int i = 0; i < jugadores && i < JUGADORES_MAX; i++) {
    if (!(sectores[i] == o.sectores[i])) return false;
  }
  return true;
}

// El tono de la definición del contador (sin Letal: es qué se cuenta, no su valor).
static TonoContador s_tono_base(const DefContador &d) {
  TonoContador t = TonoContador::Vidas;   // uno desconocido (aspecto_validar lo avisa)
  aspecto_tono(d.tono, t);
  return t;
}

// El rótulo de la pareja de LISTA (paso 69.5): el nombre del contador si cabe en la 14 (sin
// medir, como el radial, se da por bueno); si no, su etiqueta de la mesa. juego_validar ya deja
// solo glifos de la 14 (de 0x20 a 0x5F) y JUEGO_TEXTO_MAX bytes.
static void s_rotulo_pareja(const DefContador &d, AnchoTexto ancho, char *t) {
  const char *largo = juego_texto(d.nombre);
  bool cabe = largo[0] != '\0';
  if (cabe && ancho != nullptr) {
    const int px = ancho(largo, MESA_LISTA_PAREJA_ROTULO_TALLA);
    cabe = px > 0 && px <= MESA_LISTA_PAREJA_ROTULO_MAX;
  }
  snprintf(t, PAGINA_MESA_TITULO_TAM, "%s", cabe ? largo : juego_texto(d.etiqueta_mesa));
}

PaginaMesa pagina_mesa(const Partida &p, const Navegacion &nav, Idioma idioma, int cambio,
                       int cambio_efecto) {
  return pagina_mesa(p, nav, idioma, capsulas_cambio(p, nav, cambio, cambio_efecto));
}

PaginaMesa pagina_mesa(const Partida &p, const Navegacion &nav, Idioma idioma,
                       const CapsulasCambio &capsulas, bool alerta,
                       const IndicadorTurno &turno, AnchoTexto ancho,
                       const AtacanteFila &atacante) {
  PaginaMesa x;
  const DefinicionJuego &def = p.definicion();
  const Contador c = nav.contador();
  const DefContador &d = def.contadores[c.indice];
  const Contador principal = p.principal();
  const DefContador &dp = def.contadores[principal.indice];
  const int victima = nav.jugador();
  x.disposicion = p.config().disposicion;
  x.idioma = idioma;
  x.jugadores = p.jugadores();
  x.elegido = d.por_rival ? c.rival : nav.jugador();
  // Las cápsulas (paso 54): en FRENTE, en cada sector (abajo); en MESA, DOS Y DOS y LISTA, en
  // la página, porque sus vistas las pintan a su manera (imágenes giradas; el título).
  const bool imagenes = mesa_con_imagenes(x.disposicion);
  const bool frente = x.disposicion == Disposicion::Frente;
  if (imagenes || x.disposicion == Disposicion::Lista) x.capsulas = capsulas;
  x.centro = centro_mesa(p, nav, atacante);
  x.centro.alerta = alerta && x.centro.visible;
  x.boton = boton_partida(p, nav);
  x.boton.alerta = alerta && x.boton.visible;
  centro_poner_turno(x.centro, x.boton, turno);   // paso 59
  x.titulo_tono = s_tono_base(d);
  snprintf(x.titulo, sizeof x.titulo, "%s", juego_texto(d.etiqueta_mesa));
  // Las filas de LISTA: sin pareja, una por jugador; con ella (paso 69.5), las víctimas de quien
  // ataca (el rival de la fila), todos los demás en su orden, y él arriba, en la píldora. Hasta
  // el 69.4, la víctima arriba y sus rivales en las filas.
  x.pareja = d.por_rival && x.disposicion == Disposicion::Lista;
  const int quien_ataca = x.pareja ? c.rival : -1;
  if (x.pareja) {
    x.elegido = victima;
    s_rotulo_pareja(d, ancho, x.titulo);
  }
  for (int i = 0; i < x.jugadores && i < JUGADORES_MAX; i++) {
    if (i == quien_ataca) continue;
    x.fila_jugador[x.filas++] = i;
  }
  // Los nombres (paso 62): en FRENTE y en LISTA (paso 69.5, también en la pareja: las filas de
  // las víctimas son más anchas o iguales que las de VIDAS con los mismos jugadores,
  // prueba_medidas_nombres), todos o ninguno.
  NombresVista nombres;
  if (frente) nombres = nombres_vista(p.config(), SitioNombre::Frente, ancho);
  if (x.disposicion == Disposicion::Lista) {
    nombres = nombres_vista(p.config(), SitioNombre::Lista, ancho);
  }
  // Paso 69.4: en LISTA, en uno atribuible con atacante, la píldora de la cabecera; su fila,
  // atenuada, y la víctima, con el borde blanco (abajo). Paso 69.5: en la pareja, la píldora es
  // la de quien ataca (elegido siempre: es el rival de la fila) y no tiene fila.
  const bool con_atacante = x.disposicion == Disposicion::Lista && d.atribuible &&
                            !d.por_rival && atacante.o >= 0 && atacante.o < x.jugadores &&
                            atacante.o != victima;
  const int de_pildora = con_atacante ? atacante.o : quien_ataca;
  if (de_pildora >= 0 && de_pildora < x.jugadores) {
    PildoraLista &k = x.pildora;
    k.visible = true;
    k.color = p.config().colores[de_pildora];
    k.deducida = con_atacante && atacante.por_turno;
    // "Todos o ninguno" (ui/nombre_jugador): en la 20 o, si alguno no cabe, todos en la 14; si
    // tampoco, "Jn" en la 20.
    const NombresVista np = nombres_vista(p.config(), SitioNombre::PildoraLista, ancho);
    if (np.talla == MESA_LISTA_PILDORA_TALLA_PEQUENA) k.talla = MESA_LISTA_PILDORA_TALLA_PEQUENA;
    char jn[FORMATO_JN_TAM];
    formato_jn(de_pildora, idioma, jn);
    const char *quien = np.con_nombre(de_pildora) ? np.nombre[de_pildora] : jn;
    snprintf(k.texto, sizeof k.texto, "%s %s", quien, texto(Texto::Ataca, idioma));
  }
  for (int i = 0; i < x.jugadores && i < JUGADORES_MAX; i++) {
    SectorMesa &s = x.sectores[i];
    s.jugador = i;
    s.color = p.config().colores[i];
    s.perdido = p.jugador(i).ha_perdido();
    s.elegido = i == x.elegido;
    s.victima = d.por_rival && i == victima && !x.pareja;
    // En un contador por rival, la víctima enseña el principal (sus vidas) y cada rival, la
    // casilla de la víctima con su daño. Sin rival, cada uno el suyo. En la pareja de LISTA
    // (paso 69.5), cada víctima, lo que le ha hecho quien ataca (su casilla de él); quien ataca
    // no tiene fila (enseña sus vidas, que no se pintan).
    const bool fila_victima = x.pareja && i != quien_ataca;
    const bool rival = d.por_rival && !s.victima && (!x.pareja || fila_victima);
    s.rival = rival;
    s.apagado = rival && !s.elegido;
    // Paso 68.a: en LISTA, la fila de quien ataca (en uno atribuible; el por rival ya tiene la
    // suya, la del rival).
    s.atacante = con_atacante && i == atacante.o;
    s.atacada = (con_atacante || x.pareja) && i == victima;
    s.numero_tono = fila_victima;
    const bool principal_suyo = s.victima || (x.pareja && !fila_victima);
    const DefContador &dc = principal_suyo ? dp : d;
    const int dueno = x.pareja ? i : (rival ? victima : i);
    const Contador casilla = fila_victima ? Contador{c.indice, quien_ataca}
                           : x.pareja ? principal
                           : rival ? Contador{c.indice, i} : (s.victima ? principal : c);
    s.valor = p.valor(dueno, casilla);
    formato_contador_texto(s.valor, s.numero);
    if (nombres.con_nombre(i)) {
      snprintf(s.rotulo, sizeof s.rotulo, "%s", nombres.nombre[i]);
    } else {
      char jn[FORMATO_JN_TAM];
      formato_jn(i, idioma, jn);
      snprintf(s.rotulo, sizeof s.rotulo, "%s", jn);
    }
    if (nombres.talla != 0) s.rotulo_talla = nombres.talla;
    snprintf(s.etiqueta, sizeof s.etiqueta, "%s", juego_texto(dc.etiqueta_mesa));
    s.etiqueta_contador = principal_suyo ? principal.indice : c.indice;
    s.tono = formato_contador_tono(def, casilla, s.valor);
    // El rojo del número: si ha perdido; en la casilla de un rival, solo si esa es letal.
    s.letal = rival ? s.tono == TonoContador::Letal : s.perdido;
    // El oro del número (paso 49): ese valor está en su meta (y no es rojo).
    s.meta = !s.letal && s.tono == TonoContador::Meta;
    // También en MESA (paso 50: sus imágenes las genera la placa; antes del 50 no la había).
    s.lleva_etiqueta = s.elegido || s.victima;
    s.llenado = formato_llenado(p, dueno, casilla);
    // Su cápsula, si lleva (paso 54, R7): en el sitio de la etiqueta, que se oculta mientras.
    // En FRENTE la pinta el sector; en MESA y DOS Y DOS, la página (imágenes giradas).
    const CapsulaCambio *k = capsulas.de(i);
    if (k != nullptr && (frente || imagenes)) s.lleva_etiqueta = false;
    if (k != nullptr && frente) {
      snprintf(s.cambio, sizeof s.cambio, "%s", k->texto);
      s.cambio_malo = k->malo;
      s.lleva_cambio = true;
    }
  }
  return x;
}

ColoresSector colores_sector(const SectorMesa &s, const Tema &t) {
  const ColoresJugador j = tema_color(t, s.color);
  // Mide el elegido y, en un contador por rival, también la víctima.
  const bool mide = s.elegido || s.victima;
  ColoresSector x;
  x.fondo = j.fondo;
  x.separador = t.mesa_separador;
  x.numero = t.texto;
  x.numero_opa = 255;   // quien no mide, opa_atenuado (abajo)
  x.rotulo = j.acento;
  // La etiqueta, en el color de su tono: VIDAS, como en la celda, no tiene que llamar la
  // atención.
  const ColorTono tono = tema_tono(t, s.tono);
  x.etiqueta = tono.color;
  x.etiqueta_opa = tono.opa;
  x.arco_visible = mide;
  x.arco = tema_medidor(t, s.tono, j.acento);
  x.arco_ancho = mide ? MESA_ARCO_ELEGIDO : 0;
  x.arco_vacio_opa = t.opa_punto_inactivo;
  x.cambio = tema_cambio(t, s.cambio_malo);
  x.cambio_texto = t.texto;
  if (!mide && !s.apagado) {
    // Atenuado (paso 54): quien no mide, con el fondo hacia el negro y el número más
    // apagado, para que el elegido se vea de un vistazo. "Jn", el arco de quien ha
    // perdido y las rayas no cambian; letal y meta (abajo) vuelven a poner el número opaco.
    x.fondo = tema_atenuado(t, j.fondo);
    x.numero_opa = t.opa_atenuado;
  }
  if (s.apagado) {
    // Fuera de la pareja (paso 41): el número y "Jn" opacos en su gris, sobre el fondo
    // apagado, tanto en etiquetas como en imágenes A8.
    x.fondo = t.mesa_apagado_fondo;
    x.numero = t.mesa_apagado_texto;
    x.numero_opa = 255;
    x.rotulo = t.mesa_apagado_texto;
  }
  if (s.perdido) {
    // "Este ha perdido": "Jn" siempre y, salvo en un rival (su arco solo mide su daño), el
    // arco, que no mide si no lo eligen: entero y fino. El fondo sigue diciendo de quién es
    // el sector.
    x.rotulo = t.letal;
    if (!s.rival) {
      x.arco = t.letal;
      x.arco_visible = true;
      if (!mide) {
        x.arco_ancho = MESA_ARCO_PERDIDO;
        x.arco_vacio_opa = 255;
      }
    }
  }
  if (s.letal) {
    // El número no se apaga: un aviso se tiene que leer. La etiqueta (solo se ve en el
    // elegido o la víctima) también, opaca, como el rótulo letal de la celda.
    x.numero = t.letal;
    x.numero_opa = 255;
    x.etiqueta = t.letal;
    x.etiqueta_opa = 255;
    x.arco = t.letal;
  }
  if (s.meta) {
    // En la meta (paso 49), lo mismo en su oro: el número opaco, la etiqueta y el arco.
    x.numero = t.meta;
    x.numero_opa = 255;
    x.etiqueta = t.meta;
    x.etiqueta_opa = 255;
    x.arco = t.meta;
  }
  return x;
}

// Las medidas con el número en la talla dada (una de las de la mesa).
static TextosMesa s_textos_talla(int talla) {
  TextosMesa x;
  x.talla = talla;
  // El alto medido va con la talla: es el de su fuente.
  x.numero_alto = mesa_numero_alto(talla);
  x.numero_dy = 0;
  // Redondeando hacia arriba, para que el hueco nunca quede por debajo de
  // MESA_TEXTOS_HUECO con las mitades de píxel.
  x.rotulo_dy = -((x.numero_alto + MESA_JN_ALTO + 1) / 2 + MESA_TEXTOS_HUECO);
  x.etiqueta_dy = (x.numero_alto + MESA_ETIQUETA_ALTO + 1) / 2 + MESA_TEXTOS_HUECO;
  x.cambio_dy = x.etiqueta_dy + (MESA_CAMBIO_ALTO - MESA_ETIQUETA_ALTO + 1) / 2;
  return x;
}

TextosMesa mesa_textos(int jugadores) {
  if (jugadores <= 2) return s_textos_talla(MESA_TALLA_2);
  if (jugadores == 3) return s_textos_talla(MESA_TALLA_3);
  return s_textos_talla(MESA_TALLA_4);
}

ColoresFila colores_fila(const SectorMesa &s, const Tema &t) {
  const ColoresJugador j = tema_color(t, s.color);
  ColoresFila x;
  x.pantalla = tema_seccion(t, SeccionMenu::Neutro).fondo;
  x.pildora_visible = s.elegido;
  x.pildora = j.fondo;
  x.borde = j.acento;
  x.rotulo = j.acento;
  // Paso 69.5: en la pareja, el daño en el color de su tono (el ámbar de COMANDANTE), como el
  // tramo; VIDAS (el tono neutro), en blanco. Sin elegir, a opa_secundario: a opa_apagado, el
  // ámbar no llega a 4,5:1 sobre el fondo de la pantalla (prueba_tema).
  x.numero = s.numero_tono ? tema_medidor(t, s.tono, t.texto) : t.texto;
  x.numero_opa = s.elegido ? 255 : (s.numero_tono ? t.opa_secundario : t.opa_apagado);
  x.tramo = tema_medidor(t, s.tono, j.acento);
  x.tramo_opa = 255;
  x.tramo_vacio_opa = t.opa_punto_inactivo;
  if (s.atacada) x.borde = t.texto;   // paso 69.4: la víctima, mientras hay atacante
  if (s.atacante) {
    // Paso 69.4: atenuada (como quien no mide en la mesa) y sin borde (abajo); "Jn" en su acento
    // y el número apagado, como los demás.
    x.pildora_visible = true;
    x.pildora = tema_atenuado(t, j.fondo);
  }
  if (s.perdido) {
    // Como en la mesa: el rojo en "Jn", el borde y el tramo; la píldora, en su fondo. En un
    // rival, solo "Jn": el borde y el tramo son de su daño (paso 41).
    x.rotulo = t.letal;
    if (!s.rival) {
      x.borde = t.letal;
      x.tramo = t.letal;
    }
  }
  if (s.letal) {
    // El número opaco aunque no sea el elegido (un aviso se tiene que leer).
    x.numero = t.letal;
    x.numero_opa = 255;
    x.tramo = t.letal;
    x.borde = t.letal;
  }
  if (s.meta) {
    // Lo mismo en el oro de la meta (paso 49).
    x.numero = t.meta;
    x.numero_opa = 255;
    x.tramo = t.meta;
    x.borde = t.meta;
  }
  // La del atacante, sin borde también si ha perdido o es letal: el rojo ya va en "Jn" y el número.
  if (s.atacante) x.borde = x.pildora;
  return x;
}

ColorTono lista_titulo_color(const PaginaMesa &p, const Tema &t) {
  return tema_tono(t, p.titulo_tono);
}

ColoresPildora colores_pildora_lista(const PaginaMesa &p, const Tema &t) {
  return tema_pildora(t, p.pildora.color, p.pildora.deducida, false);
}

// La lista no tiene fuentes propias: cada talla tiene que ser una de las de solo dígitos que
// enlaza la placa (montserrat_mesa_64, _58 y _52, ui/vista_fuentes.h; desde el paso 55, FRENTE no
// usa la 64, pero la lista sí; la 72, la del foco de la pareja hasta el paso 69.6, ya no se
// enlaza desde el 69.7).
static constexpr bool s_es_talla_mesa(int t) {
  return t == 64 || t == 58 || t == 52;
}
static_assert(s_es_talla_mesa(MESA_TALLA_2) && s_es_talla_mesa(MESA_TALLA_3) &&
                  s_es_talla_mesa(MESA_TALLA_4),
              "FRENTE usa las fuentes de la mesa (montserrat_mesa_*)");
static_assert(s_es_talla_mesa(MESA_LISTA_TALLA_2) && s_es_talla_mesa(MESA_LISTA_TALLA_3) &&
                  s_es_talla_mesa(MESA_LISTA_TALLA_4),
              "la lista usa las fuentes de la mesa (montserrat_mesa_*)");

TextosLista lista_textos(int jugadores) {
  if (jugadores < MESA_JUGADORES_MIN) jugadores = MESA_JUGADORES_MIN;
  if (jugadores > JUGADORES_MAX) jugadores = JUGADORES_MAX;
  TextosLista x;
  x.talla = jugadores == 2 ? MESA_LISTA_TALLA_2
          : jugadores == 3 ? MESA_LISTA_TALLA_3 : MESA_LISTA_TALLA_4;
  // El alto medido va con la talla, no con los jugadores: las fuentes son las de la mesa.
  x.numero_alto = mesa_numero_alto(x.talla);
  const FilaMesa f = mesa_fila(jugadores, 0);   // todas las filas tienen el mismo ancho
  x.rotulo_x = -f.ancho / 2 + MESA_LISTA_TEXTO_MARGEN;
  x.numero_x = f.ancho / 2 - MESA_LISTA_TEXTO_MARGEN;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    x.fila_cy[j] = j < jugadores ? mesa_fila(jugadores, j).cy : 0;
  }
  x.titulo_dy = MESA_LISTA_TITULO_DY;
  x.capsula_dy = MESA_LISTA_TITULO_DY;
  return x;
}

static_assert(s_es_talla_mesa(MESA_LISTA_RIVALES_TALLA_1) && s_es_talla_mesa(MESA_LISTA_RIVALES_TALLA),
              "la lista usa las fuentes de la mesa (montserrat_mesa_*)");

TextosLista lista_textos_rivales(int rivales) {
  if (rivales < 1) rivales = 1;
  if (rivales > JUGADORES_MAX - 1) rivales = JUGADORES_MAX - 1;
  TextosLista x;
  x.talla = rivales == 1 ? MESA_LISTA_RIVALES_TALLA_1 : MESA_LISTA_RIVALES_TALLA;
  x.numero_alto = mesa_numero_alto(x.talla);
  const FilaMesa f = mesa_fila_rival(rivales, 0);   // todas tienen el mismo ancho
  x.rotulo_x = -f.ancho / 2 + MESA_LISTA_TEXTO_MARGEN;
  x.numero_x = f.ancho / 2 - MESA_LISTA_TEXTO_MARGEN;
  for (int k = 0; k < JUGADORES_MAX; k++) {
    x.fila_cy[k] = k < rivales ? mesa_fila_rival(rivales, k).cy : 0;
  }
  x.titulo_dy = MESA_LISTA_ETIQUETA_DY;
  x.capsula_dy = MESA_LISTA_PAREJA_CAPSULA_DY;
  return x;
}

// Cuántas cifras (0..9) lleva un texto: el de un número o el de un cambio ("−12", "+999").
static int s_cifras(const char *t) {
  int n = 0;
  for (; *t != '\0'; t++) {
    if (*t >= '0' && *t <= '9') n++;
  }
  return n;
}

// La de c en la fila de su jugador (x.fila), si caben ella y el número de la fila (dos cifras
// como mucho en los dos; paso 69.4); si no, false.
static bool s_en_su_fila(const PaginaMesa &p, const CapsulaCambio &c, const TextosLista &tx,
                         CapsulasLista &x) {
  int hueco = -1;
  for (int f = 0; f < p.filas && f < JUGADORES_MAX; f++) {
    if (p.fila_jugador[f] == c.jugador) hueco = f;
  }
  if (hueco < 0 || s_cifras(c.texto) > 2 || s_cifras(p.sectores[c.jugador].numero) > 2) {
    return false;
  }
  x.fila = &c;
  x.hueco = hueco;
  x.x = tx.rotulo_x - FORMATO_CAPSULA_PAD;
  x.cy = tx.fila_cy[hueco];
  return true;
}

CapsulasLista lista_capsulas(const PaginaMesa &p) {
  CapsulasLista x;
  const CapsulasCambio &k = p.capsulas;
  if (k.n <= 0) return x;
  if (!p.pareja) {
    // Paso 69.4: con la píldora de la cabecera, en la fila de la víctima si caben ella y el
    // número; si no, encima de la píldora.
    if (p.pildora.visible && s_en_su_fila(p, k.c[0], lista_textos(p.jugadores), x)) return x;
    x.titulo = &k.c[0];
    x.tapa_pildora = p.pildora.visible;
    return x;
  }
  // En la pareja (paso 69.5): la del daño (la primera) en la fila de la víctima, si cabe, y la de
  // su efecto (la segunda: sus vidas) en el sitio del rótulo. Si la del daño no cabe en la fila,
  // va ella arriba y la del efecto no se ve (con el daño de COMANDANTE, de 0 a 99, siempre cabe).
  if (s_en_su_fila(p, k.c[0], lista_textos_rivales(p.filas), x)) {
    if (k.n > 1) x.titulo = &k.c[1];
    return x;
  }
  x.titulo = &k.c[0];
  return x;
}

int lista_numero_ancho(int talla, int cifras) {
  // El avance de "444" en cada talla (147, 129, 117 y 105), por cifra.
  const int tres = talla == 72 ? 147 : talla == 64 ? 129 : talla == 58 ? 117 : 105;
  if (cifras < 1) cifras = 1;
  if (cifras > 3) cifras = 3;
  return (tres * cifras + 2) / 3 + 2;
}

void pagina_mesa_poner_marcas(PaginaMesa &x, const Partida &p, const EstadoMarcadores &e,
                              AnchoTexto ancho) {
  if (x.disposicion != Disposicion::Lista || ancho == nullptr) return;
  const DefinicionJuego &def = p.definicion();
  const TextosLista tx = x.pareja ? lista_textos_rivales(x.filas) : lista_textos(x.jugadores);
  const CapsulasLista k = lista_capsulas(x);
  for (int f = 0; f < x.filas && f < JUGADORES_MAX; f++) {
    x.marcas_lista[f] = {};
    if (k.fila != nullptr && k.hueco == f) continue;   // su nombre, tapado por la cápsula
    const int j = x.fila_jugador[f];
    if (j < 0 || j >= JUGADORES_MAX) continue;
    const SectorMesa &s = x.sectores[j];
    const int w = ancho(s.rotulo, s.rotulo_talla);
    if (w <= 0) continue;
    const int cifras = static_cast<int>(strlen(s.numero));
    const int hasta = tx.numero_x - lista_numero_ancho(tx.talla, cifras) - MESA_LISTA_MARCAS_AIRE;
    const int x0 = tx.rotulo_x + w + MESA_LISTA_MARCAS_AIRE + FILA_MARCAS_GRANDE / 2;
    x.marcas_lista[f] = fila_marcas(def, e, j, x0, tx.fila_cy[f], MESA_LISTA_MARCAS_PASO,
                                    FILA_MARCAS_GRANDE, hasta);
  }
}
