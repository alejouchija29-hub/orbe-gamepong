// prueba_impresora.cpp — La impresora térmica sin Bluetooth (app/impresora, Scrolls fase 2): el
// CRC con los vectores de la web, los comandos, la secuencia de una imagen de dos filas comparada
// byte a byte con la que da impresora.js (la que ya imprime bien), los avisos de AE02, los prefijos
// de nombre y la máquina del envío (estado, sin papel, parar y seguir, plazos, pausa, trozo, lleno
// y corte).

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include "comprobar.h"
#include "app/impresora.h"

// La secuencia de una imagen de 2 filas (bits[0] = 0x01, bits[95] = 0x80, energía media), sacada
// una vez de webs/orbe/static/comun/codigo/impresora.js con:
//   node -e "import('./static/comun/codigo/impresora.js').then(m=>{const i=m.imagen_vacia(2);
//     i.bits[0]=1;i.bits[95]=0x80;console.log(m.hex(m.juntar(m.secuencia_impresion(i))))})"
static const char *const SECUENCIA_JS =
    "51 78 a3 00 01 00 00 00 ff 51 78 a4 00 01 00 33 99 ff 51 78 af 00 02 00 e0 2e 89 ff 51 78 "
    "be 00 01 00 01 07 ff 51 78 bd 00 01 00 23 e9 ff 51 78 a6 00 0b 00 aa 55 17 38 44 5f 5f 5f "
    "44 38 2c a1 ff 51 78 a2 00 30 00 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 "
    "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 08 "
    "ff 51 78 a2 00 30 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 "
    "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 80 89 ff 51 78 a1 "
    "00 02 00 30 00 f9 ff 51 78 a6 00 0b 00 aa 55 17 00 00 00 00 00 00 00 17 11 ff 51 78 a1 00 "
    "02 00 30 00 f9 ff";

static std::vector<uint8_t> de_hex(const char *s) {
  std::vector<uint8_t> r;
  while (*s) {
    if (*s == ' ') {
      s++;
      continue;
    }
    char b[3] = {s[0], s[1], 0};
    r.push_back((uint8_t)strtoul(b, nullptr, 16));
    s += 2;
  }
  return r;
}

static void prueba_crc() {
  COMPROBAR(impresora_crc8(nullptr, 0) == 0x00);
  const uint8_t uno = 0x01, ochenta = 0x80, diez = 0x10;
  COMPROBAR(impresora_crc8(&uno, 1) == 0x07);
  COMPROBAR(impresora_crc8(&ochenta, 1) == 0x89);
  COMPROBAR(impresora_crc8(&diez, 1) == 0x70);
  COMPROBAR(impresora_crc8(reinterpret_cast<const uint8_t *>("123456789"), 9) == 0xF4);
}

// Los UUID de 16 bits (para conectar) y el texto de 128 del servicio (para buscar) dicen lo mismo,
// y los tres son distintos.
static void prueba_uuids() {
  char t[40];
  snprintf(t, sizeof t, "0000%04x-0000-1000-8000-00805f9b34fb", (unsigned)IMPRESORA_SERVICIO_16);
  COMPROBAR(strcmp(t, IMPRESORA_SERVICIO_UUID) == 0);
  COMPROBAR(IMPRESORA_DATOS_16 == 0xAE01 && IMPRESORA_AVISOS_16 == 0xAE02);
  COMPROBAR(IMPRESORA_DATOS_16 != IMPRESORA_AVISOS_16 && IMPRESORA_DATOS_16 != IMPRESORA_SERVICIO_16);
}

static void prueba_comandos() {
  uint8_t c[400];
  const uint8_t cero = 0x00;
  COMPROBAR(impresora_comando(0xA3, &cero, 1, c, sizeof c) == 9);
  const uint8_t a3[] = {0x51, 0x78, 0xA3, 0x00, 0x01, 0x00, 0x00, 0x00, 0xFF};
  COMPROBAR(memcmp(c, a3, 9) == 0);
  const uint8_t calidad = 0x33;
  COMPROBAR(impresora_comando(0xA4, &calidad, 1, c, sizeof c) == 9);
  COMPROBAR(c[2] == 0xA4 && c[6] == 0x33 && c[7] == impresora_crc8(&calidad, 1) && c[8] == 0xFF);
  const uint8_t e[2] = {0x40, 0x1F};
  COMPROBAR(impresora_comando(0xAF, e, 2, c, sizeof c) == 10);
  COMPROBAR(c[4] == 2 && c[5] == 0 && c[6] == 0x40 && c[7] == 0x1F && c[8] == impresora_crc8(e, 2));
  const uint8_t av[2] = {0x30, 0x00};
  COMPROBAR(impresora_comando(0xA1, av, 2, c, sizeof c) == 10);
  const uint8_t a1[] = {0x51, 0x78, 0xA1, 0x00, 0x02, 0x00, 0x30, 0x00};
  COMPROBAR(memcmp(c, a1, 8) == 0);
  // 300 bytes de datos: len de 16 bits, little-endian.
  uint8_t datos[300] = {};
  COMPROBAR(impresora_comando(0x01, datos, 300, c, sizeof c) == 308);
  COMPROBAR(c[4] == (300 & 0xFF) && c[5] == (300 >> 8) && c[307] == 0xFF);
  // No cabe: 0 y nada escrito más allá.
  COMPROBAR(impresora_comando(0x01, datos, 300, c, 307) == 0);
}

static void prueba_secuencia() {
  COMPROBAR(impresora_secuencia_tam(1) == 160);
  COMPROBAR(impresora_secuencia_tam(240) == 104 + 56 * 240);
  COMPROBAR(impresora_secuencia_tam(0) == 0);
  uint8_t bits[2 * IMPRESORA_BYTES_FILA] = {};
  bits[0] = 0x01;
  bits[95] = 0x80;
  const std::vector<uint8_t> js = de_hex(SECUENCIA_JS);
  COMPROBAR(js.size() == impresora_secuencia_tam(2));
  uint8_t s[400] = {};
  const size_t n = impresora_secuencia(bits, 2, IMPRESORA_ENERGIA_MEDIA, s, sizeof s);
  COMPROBAR(n == js.size());
  COMPROBAR(n == js.size() && memcmp(s, js.data(), n) == 0);
  // El primero es A3 y mide IMPRESORA_ESTADO_TAM.
  COMPROBAR(s[2] == IMPRESORA_CMD_ESTADO && s[IMPRESORA_ESTADO_TAM - 1] == 0xFF);
  // No cabe, o sin filas: 0.
  COMPROBAR(impresora_secuencia(bits, 2, IMPRESORA_ENERGIA_MEDIA, s, n - 1) == 0);
  COMPROBAR(impresora_secuencia(bits, 0, IMPRESORA_ENERGIA_MEDIA, s, sizeof s) == 0);
  // Otra energía cambia solo AF.
  uint8_t b[400] = {};
  COMPROBAR(impresora_secuencia(bits, 2, IMPRESORA_ENERGIA_BAJA, b, sizeof b) == n);
  COMPROBAR(b[24] == 0x40 && b[25] == 0x1F);
}

static void prueba_avisos() {
  const uint8_t parar[] = {0x51, 0x78, 0xAE, 0x01, 0x01, 0x00, 0x10, 0x70, 0xFF};
  const uint8_t seguir[] = {0x51, 0x78, 0xAE, 0x01, 0x01, 0x00, 0x00, 0x00, 0xFF};
  COMPROBAR(impresora_aviso(parar, sizeof parar).tipo == AvisoImpresora::Tipo::Parar);
  COMPROBAR(impresora_aviso(seguir, sizeof seguir).tipo == AvisoImpresora::Tipo::Seguir);
  uint8_t c[16];
  const uint8_t uno = 0x01;
  const size_t n = impresora_comando(0xA3, &uno, 1, c, sizeof c);
  const AvisoImpresora e = impresora_aviso(c, n);
  COMPROBAR(e.tipo == AvisoImpresora::Tipo::Estado && e.valor == 1 && impresora_sin_papel(e.valor));
  COMPROBAR(!impresora_sin_papel(0x00));
  // Cabecera mala, largo malo, sin FF y demasiado corto: otro.
  uint8_t malo[9];
  memcpy(malo, parar, 9);
  malo[0] = 0x50;
  COMPROBAR(impresora_aviso(malo, 9).tipo == AvisoImpresora::Tipo::Otro);
  memcpy(malo, parar, 9);
  malo[4] = 0x02;
  COMPROBAR(impresora_aviso(malo, 9).tipo == AvisoImpresora::Tipo::Otro);
  memcpy(malo, parar, 9);
  malo[8] = 0x00;
  COMPROBAR(impresora_aviso(malo, 9).tipo == AvisoImpresora::Tipo::Otro);
  COMPROBAR(impresora_aviso(parar, 5).tipo == AvisoImpresora::Tipo::Otro);
  COMPROBAR(impresora_aviso(nullptr, 0).tipo == AvisoImpresora::Tipo::Otro);
  // Otro comando bien formado: otro, con el comando en valor.
  const uint8_t x = 0x00;
  const size_t m = impresora_comando(0xB1, &x, 1, c, sizeof c);
  const AvisoImpresora o = impresora_aviso(c, m);
  COMPROBAR(o.tipo == AvisoImpresora::Tipo::Otro && o.valor == 0xB1);
}

static void prueba_nombres() {
  COMPROBAR(impresora_nombre_valido("X6h-197A"));
  COMPROBAR(impresora_nombre_valido("GB01"));
  COMPROBAR(impresora_nombre_valido("GT02"));
  COMPROBAR(impresora_nombre_valido("MX10"));
  COMPROBAR(!impresora_nombre_valido("ORBE-1234"));
  COMPROBAR(!impresora_nombre_valido("x6h"));
  COMPROBAR(!impresora_nombre_valido("G"));
  COMPROBAR(!impresora_nombre_valido(""));
  COMPROBAR(!impresora_nombre_valido(nullptr));
}

static AvisoImpresora aviso(AvisoImpresora::Tipo t, uint8_t v = 0) {
  AvisoImpresora a;
  a.tipo = t;
  a.valor = v;
  return a;
}

// Escribe A3 entero en t (MTU grande) y deja el envío esperando el estado.
static void escribir_estado(EnvioImpresora &e, uint32_t t) {
  const PasoImpresora p = e.siguiente(t, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Escribir && p.desde == 0 &&
            p.n == IMPRESORA_ESTADO_TAM);
  e.escrito(p.n, t);
}

static void prueba_envio_estado() {
  // Sin respuesta al estado: espera 400 ms (sin escribir) y sigue.
  EnvioImpresora e;
  COMPROBAR(e.siguiente(0, 517).tipo == PasoImpresora::Tipo::Hecho);   // sin empezar
  e.empezar(1000, 100);
  escribir_estado(e, 100);
  COMPROBAR(e.siguiente(150, 517).tipo == PasoImpresora::Tipo::Esperar);
  COMPROBAR(e.siguiente(100 + IMPRESORA_ESPERA_ESTADO_MS - 1, 517).tipo ==
            PasoImpresora::Tipo::Esperar);
  PasoImpresora p = e.siguiente(100 + IMPRESORA_ESPERA_ESTADO_MS, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Escribir && p.desde == IMPRESORA_ESTADO_TAM &&
            p.n == IMPRESORA_TROZO);
  COMPROBAR(!e.estado_visto());

  // Estado bien: sigue al momento (tras la pausa) y lo apunta.
  EnvioImpresora b;
  b.empezar(1000, 0);
  escribir_estado(b, 0);
  b.aviso(aviso(AvisoImpresora::Tipo::Estado, 0x00), 20);
  p = b.siguiente(20, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Escribir && p.desde == IMPRESORA_ESTADO_TAM);
  COMPROBAR(b.estado_visto() && b.estado() == 0x00);

  // Un estado que llega antes de acabar A3 también vale (MTU 23: A3 cabe en un trozo igual).
  EnvioImpresora c;
  c.empezar(1000, 0);
  c.aviso(aviso(AvisoImpresora::Tipo::Estado, 0x01), 0);
  escribir_estado(c, 0);
  p = c.siguiente(1, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Error && p.motivo == MotivoImpresora::SinPapel);

  // Sin papel: error, y sigue en error.
  EnvioImpresora d;
  d.empezar(1000, 0);
  escribir_estado(d, 0);
  d.aviso(aviso(AvisoImpresora::Tipo::Estado, 0x01), 30);
  p = d.siguiente(30, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Error && p.motivo == MotivoImpresora::SinPapel);
  COMPROBAR(d.siguiente(99999, 517).tipo == PasoImpresora::Tipo::Error);
  COMPROBAR(d.enviados() == IMPRESORA_ESTADO_TAM);
}

static void prueba_envio_parar() {
  EnvioImpresora e;
  e.empezar(2000, 0);
  escribir_estado(e, 0);
  uint32_t t = IMPRESORA_ESPERA_ESTADO_MS;
  PasoImpresora p = e.siguiente(t, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Escribir);
  e.escrito(p.n, t);
  // Parar: no escribe aunque pase la pausa.
  e.aviso(aviso(AvisoImpresora::Tipo::Parar), t + 1);
  COMPROBAR(e.paradas() == 1);
  COMPROBAR(e.siguiente(t + 100, 517).tipo == PasoImpresora::Tipo::Esperar);
  COMPROBAR(e.siguiente(t + 5000, 517).tipo == PasoImpresora::Tipo::Esperar);
  // Otro parar mientras está parada no cuenta otra vez ni reinicia el plazo.
  e.aviso(aviso(AvisoImpresora::Tipo::Parar), t + 6000);
  COMPROBAR(e.paradas() == 1);
  // Seguir: sigue donde iba.
  e.aviso(aviso(AvisoImpresora::Tipo::Seguir), t + 7000);
  p = e.siguiente(t + 7000, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Escribir && p.desde == IMPRESORA_ESTADO_TAM + 128);

  // 15 s sin seguir: error.
  EnvioImpresora f;
  f.empezar(2000, 0);
  escribir_estado(f, 0);
  f.aviso(aviso(AvisoImpresora::Tipo::Parar), 1000);
  COMPROBAR(f.siguiente(1000 + IMPRESORA_ESPERA_SEGUIR_MS - 1, 517).tipo ==
            PasoImpresora::Tipo::Esperar);
  p = f.siguiente(1000 + IMPRESORA_ESPERA_SEGUIR_MS, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Error && p.motivo == MotivoImpresora::SinSeguir);
}

static void prueba_envio_trozos() {
  // La pausa de 10 ms entre escrituras; el trozo con MTU 23 es de 20; lleno() repite; todos los
  // bytes una vez y en orden; y la vuelta de millis() en medio.
  const size_t total = 1000;
  EnvioImpresora e;
  uint32_t t = 0xFFFFFF00u;   // millis() da la vuelta durante el envío
  e.empezar(total, t);
  std::vector<int> visto(total, 0);
  size_t esperado = 0;
  bool repetir = true;
  int vueltas = 0;
  uint32_t ultimo = 0;
  bool hay_ultimo = false;
  for (; vueltas < 100000; vueltas++) {
    const PasoImpresora p = e.siguiente(t, 23);
    if (p.tipo == PasoImpresora::Tipo::Hecho) break;
    COMPROBAR(p.tipo != PasoImpresora::Tipo::Error);
    if (p.tipo == PasoImpresora::Tipo::Escribir) {
      COMPROBAR(p.desde == esperado);
      COMPROBAR(p.n <= 20 && p.n > 0);
      if (p.desde == 0) COMPROBAR(p.n == IMPRESORA_ESTADO_TAM);
      if (p.desde > 0 && p.desde + 20 <= total) COMPROBAR(p.n == 20);
      if (hay_ultimo) COMPROBAR(t - ultimo >= IMPRESORA_PAUSA_MS);
      if (repetir && p.desde > 100) {
        // No quedan búferes: la vuelta siguiente, el mismo trozo.
        e.lleno();
        repetir = false;
      } else {
        for (size_t i = p.desde; i < p.desde + p.n; i++) visto[i]++;
        esperado += p.n;
        e.escrito(p.n, t);
        ultimo = t;
        hay_ultimo = true;
      }
    }
    t += 1;
  }
  COMPROBAR(e.enviados() == total);
  COMPROBAR(e.llenos() == 1);
  bool una_vez = true;
  for (int v : visto) una_vez = una_vez && v == 1;
  COMPROBAR(una_vez);
  COMPROBAR(e.siguiente(t, 23).tipo == PasoImpresora::Tipo::Hecho);
  // Ya hecho: cortar no lo cambia.
  e.cortada();
  COMPROBAR(e.siguiente(t, 23).tipo == PasoImpresora::Tipo::Hecho);

  // Los trozos según el MTU.
  COMPROBAR(EnvioImpresora::trozo(23) == 20);
  COMPROBAR(EnvioImpresora::trozo(0) == 20);
  COMPROBAR(EnvioImpresora::trozo(100) == 97);
  COMPROBAR(EnvioImpresora::trozo(517) == IMPRESORA_TROZO);
}

static void prueba_envio_corte() {
  EnvioImpresora e;
  e.empezar(1000, 0);
  escribir_estado(e, 0);
  e.cortada();
  PasoImpresora p = e.siguiente(1, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Error && p.motivo == MotivoImpresora::Desconectada);
  EnvioImpresora f;
  f.empezar(1000, 0);
  f.fallo();
  p = f.siguiente(1, 517);
  COMPROBAR(p.tipo == PasoImpresora::Tipo::Error && p.motivo == MotivoImpresora::Fallo);
  COMPROBAR(igual(impresora_motivo_nombre(MotivoImpresora::Desconectada), "desconectada"));
  COMPROBAR(igual(impresora_motivo_nombre(MotivoImpresora::SinPapel), "sin papel"));
}

int main() {
  prueba_crc();
  prueba_comandos();
  prueba_secuencia();
  prueba_uuids();
  prueba_avisos();
  prueba_nombres();
  prueba_envio_estado();
  prueba_envio_parar();
  prueba_envio_trozos();
  prueba_envio_corte();
  return comprobar_resumen("prueba_impresora");
}
