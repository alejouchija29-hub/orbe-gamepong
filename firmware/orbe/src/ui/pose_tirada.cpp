// pose_tirada.cpp — Cómo están la moneda y el dado en cada instante de su animación
// (ver pose_tirada.h).

#include "pose_tirada.h"

#include "herramientas.h"   // moneda_falsa()

// round(256 * cos(pi * i / 64)) para i = 0..32: el coseno de 0 a 90° en pasos de 16 de
// las 1024 partes de media vuelta. La prueba lo compara con std::cos().
static constexpr int16_t POSE_COSENO[33] = {
    256, 256, 255, 253, 251, 248, 245, 241, 237, 231, 226, 220, 213, 206, 198, 190, 181,
    172, 162, 152, 142, 132, 121, 109, 98,  86,  74,  62,  50,  38,  25,  13,  0};

int pose_coseno_256(int fase_1024) {
  if (fase_1024 < 0) fase_1024 = 0;
  if (fase_1024 > 1024) fase_1024 = 1024;
  // De 512 a 1024 es el reflejo de 512 a 0: |cos| es simétrico respecto a 90°.
  const int f = fase_1024 <= 512 ? fase_1024 : 1024 - fase_1024;
  const int i = f / 16;
  if (i >= 32) return POSE_COSENO[32];
  const int resto = f % 16;
  // Interpolación lineal entre los dos valores de la tabla. Lo que baja se redondea con
  // el medio hacia abajo (+7 y no +8): así queda a menos de 1 del coseno de verdad en
  // todas las fases (con +8, en 300 daba 154 frente a 155,01).
  const int baja = POSE_COSENO[i] - POSE_COSENO[i + 1];
  return POSE_COSENO[i] - (baja * resto + 7) / 16;
}

int pose_avance_1024(RitmoTirada r, uint32_t t) {
  if (t >= animacion_tirada_duracion_ms(r)) return 1024;
  const int k = animacion_tirada_fotograma_en(r, t);
  const uint32_t dentro = t - animacion_tirada_inicio_ms(r, k);
  const uint32_t paso = animacion_tirada_paso_ms(r, k);
  return (int)((k * 1024u + 1024u * dentro / paso) / ANIMACION_TIRADA_FOTOGRAMAS);
}

int pose_moneda_nivel(int escala) {
  int n = 0;
  while (n < POSE_MONEDA_NIVELES - 1 && escala < POSE_MONEDA_NIVEL_UMBRAL[n]) n++;
  return n;
}

PoseTirada pose_reposo(LadoMoneda cara) {
  return {POSE_ESCALA_NORMAL, cara, 0, false, POSE_ANILLO_INICIO,
          POSE_ANILLO_INICIO + POSE_COMETA_GRADOS, false, 0, 0};
}

// El cometa del anillo t ms después de empezar con el ritmo r (antes del final): un
// trozo de POSE_COMETA_GRADOS que recorre el anillo de punta a punta.
static void s_cometa(PoseTirada &p, RitmoTirada r, uint32_t t) {
  p.cometa_visible = true;
  p.cometa_inicio = POSE_ANILLO_INICIO +
                    (POSE_ANILLO_FIN - POSE_COMETA_GRADOS - POSE_ANILLO_INICIO) *
                        pose_avance_1024(r, t) / 1024;
  p.cometa_fin = p.cometa_inicio + POSE_COMETA_GRADOS;
}

// La pose final, al acabar de girar: lado, a tamaño normal y en su sitio, el dado sin
// girar y el cometa al final del anillo (todavía sin destello: llega con el remate).
static PoseTirada s_final(LadoMoneda lado) {
  PoseTirada p = pose_reposo(lado);
  p.cometa_visible = true;
  p.cometa_inicio = POSE_ANILLO_FIN - POSE_COMETA_GRADOS;
  p.cometa_fin = POSE_ANILLO_FIN;
  return p;
}

PoseTirada pose_moneda_girando(RitmoTirada r, uint32_t t, LadoMoneda lado) {
  const uint32_t d = animacion_tirada_duracion_ms(r);
  if (t >= d) return s_final(lado);
  PoseTirada p = pose_reposo(lado);
  const int k = animacion_tirada_fotograma_en(r, t);
  const uint32_t dentro = t - animacion_tirada_inicio_ms(r, k);
  const uint32_t paso = animacion_tirada_paso_ms(r, k);
  // Media vuelta por fotograma: el ancho es |cos| del ángulo girado.
  const int escala = pose_coseno_256((int)(1024u * dentro / paso));
  p.moneda_escala = escala < POSE_ESCALA_MIN ? POSE_ESCALA_MIN : escala;
  p.moneda_nivel = pose_moneda_nivel(p.moneda_escala);
  // De canto (a mitad del fotograma) cambia de cara: la del fotograma y luego la del
  // siguiente. moneda_falsa(lado, 8) es lado: en el último, acaba enseñando el resultado.
  p.moneda_cara = dentro * 2 < paso ? moneda_falsa(lado, k) : moneda_falsa(lado, k + 1);
  // El salto: una parábola que vale 0 al empezar y al acabar, y -POSE_SALTO_PX a mitad.
  // En 64 bits: con 570 ms, d · d ya son 324 900, y 4 · 16 · t · (d - t), 5 millones;
  // caben en 32, pero así no hay que volver a echar la cuenta si un día dura más.
  const int64_t tt = t;
  const int64_t dd = d;
  p.moneda_dy = (int)(-(4 * POSE_SALTO_PX * tt * (dd - tt)) / (dd * dd));
  s_cometa(p, r, t);
  return p;
}

PoseTirada pose_moneda(const AnimacionTirada &a, uint32_t ahora, LadoMoneda lado) {
  if (a.activa()) {
    uint32_t t = a.transcurrido(ahora);
    if (t > a.duracion()) t = a.duracion();
    return pose_moneda_girando(a.ritmo(), t, lado);
  }
  PoseTirada p = pose_reposo(lado);
  p.destello = a.rematando();
  return p;
}

PoseTirada pose_dado_girando(RitmoTirada r, uint32_t t, TipoDado d) {
  if (t >= animacion_tirada_duracion_ms(r)) return s_final(LadoMoneda::Cara);
  PoseTirada p = pose_reposo(LadoMoneda::Cara);
  const int k = animacion_tirada_fotograma_en(r, t);
  const uint32_t dentro = t - animacion_tirada_inicio_ms(r, k);
  const uint32_t paso = animacion_tirada_paso_ms(r, k);
  // Las muescas de los fotogramas anteriores, más la parte de las de este que ya ha
  // pasado (redondeando hacia abajo: nunca se adelanta ni retrocede).
  int muesca = 0;
  for (int j = 0; j < k; j++) muesca += POSE_DADO_MUESCAS_POR_FOTOGRAMA[j];
  muesca += (int)((uint32_t)POSE_DADO_MUESCAS_POR_FOTOGRAMA[k] * dentro / paso);
  p.dado_muesca = muesca % POSE_DADO_MUESCAS[dado_indice(d)];
  s_cometa(p, r, t);
  return p;
}

PoseTirada pose_dado(const AnimacionTirada &a, uint32_t ahora, TipoDado d) {
  if (a.activa()) {
    uint32_t t = a.transcurrido(ahora);
    if (t > a.duracion()) t = a.duracion();
    return pose_dado_girando(a.ritmo(), t, d);
  }
  PoseTirada p = pose_reposo(LadoMoneda::Cara);
  p.destello = a.rematando();
  return p;
}

// --- Varios dados a la vez (paso 74.3) ---

// El centro x de cada dado, con cuantos = 2, 3 y 4 (los dos primeros de cada fila de 2, etc.).
static constexpr int s_dados_x[3][DADOS_MAX] = {
    {-60, 60, 0, 0}, {-76, 0, 76, 0}, {-99, -33, 33, 99}};
// El radio del contorno y la talla del número con 2, 3 y 4, en el orden de TipoDado.
static constexpr int s_dados_radio[3][DADO_TIPOS] = {
    {36, 36, 36, 36, 36, 36}, {30, 32, 32, 32, 32, 32}, {26, 26, 26, 28, 26, 26}};
static constexpr int s_dados_talla[3][DADO_TIPOS] = {
    {32, 32, 32, 24, 32, 32}, {24, 32, 32, 24, 32, 32}, {24, 32, 32, 20, 32, 24}};

PuestoDado pose_dado_puesto(TipoDado d, int cuantos, int i) {
  if (cuantos < 2 || cuantos > DADOS_MAX) cuantos = 2;
  if (i < 0 || i >= cuantos) i = 0;
  const int fila = cuantos - 2;
  const int t = dado_indice(d);
  return {s_dados_x[fila][i], s_dados_radio[fila][t], s_dados_talla[fila][t]};
}
