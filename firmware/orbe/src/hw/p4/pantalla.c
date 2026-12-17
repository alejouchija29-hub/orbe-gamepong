// pantalla.c (P4) — El AMOLED CO5300 (466×466) por MIPI-DSI, sin LVGL.
// Sigue el arranque de board_display.cpp y esp_lcd_co5300_mipi.c de los ejemplos Arduino de Waveshare
// (LDO3 a 2,5 V, bus DSI de un carril a 480 Mbps, canal DBI para los comandos y panel DPI de esp_lcd
// para la imagen), con nombres y control de errores propios. La tabla de inicio, aparte, en
// terceros/waveshare/co5300_init.c.
//
// La interfaz dibuja a 360×360 (PANTALLA_ANCHO): aquí se escala a PANTALLA_P4_LADO (466×466, ×1,294) y se centra (opción A
// del plan, planes/plan_placa_p4.md), recortada en un círculo de PANTALLA_P4_RADIO_UI (lo que enseña el cristal de la
// S3): fuera, negro.
//
// Cómo llega la imagen: el panel DPI tiene un framebuffer de pantalla entera en la PSRAM (466×466×2 =
// 434 KB) que el DSI manda solo al panel, 60 veces por segundo. pantalla_dibujar() copia la franja a
// una copia de la interfaz a 360 (s_copia, también en la PSRAM) dándole la vuelta a los bytes (LVGL
// pinta RGB565 intercambiado, que es lo que quiere la S3; el DPI lo quiere tal cual) y rehace, con
// interpolación bilineal, la zona del framebuffer que sale de ella. Con la copia entera, la
// interpolación ve los píxeles vecinos de otras franjas: no quedan costuras. Luego vacía la caché de
// esas filas para que el DMA las vea.

#include "../placa.h"
#if PLACA_P4  // todo el fichero: solo se compila para el P4

// El escalado va en cada pantalla_dibujar(): mejor rápido que pequeño.
#pragma GCC optimize("O2")

#include "../pantalla.h"
#include "pantalla_p4.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_cache.h"
#include "esp_heap_caps.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_ldo_regulator.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "../../terceros/waveshare/co5300_init.h"

#define LCD_LADO 466

// A 1, en vez de la interfaz, un patrón de aros de colores de 4 px desde el borde del panel (para medir
// cuánto enseña el cristal en cada lado). Siempre a 0 al acabar (ejecutar.sh lo vigila).
#define PANTALLA_P4_PATRON 0
#define PANTALLA_P4_MARGEN ((LCD_LADO - PANTALLA_P4_LADO) / 2)   // 0

// El LDO que alimenta el PHY del MIPI-DSI (VDD_MIPI_DPHY): canal 3 a 2,5 V.
#define LCD_LDO_CANAL 3
#define LCD_LDO_MV    2500

static esp_ldo_channel_handle_t s_ldo = NULL;
static esp_lcd_dsi_bus_handle_t s_bus = NULL;
// El canal de comandos (DBI): la tabla de inicio, el brillo (0x51), DISPON/OFF y SLPIN/OUT.
static esp_lcd_panel_io_handle_t s_io = NULL;
// El panel DPI: el framebuffer y su envío continuo.
static esp_lcd_panel_handle_t s_panel = NULL;
static uint16_t *s_fb = NULL;
// La interfaz a 360, ya en RGB565 normal: de donde se escala.
static uint16_t *s_copia = NULL;
// Para cada fila (y columna) de la imagen escalada, la de la interfaz de la que sale y el peso de la
// siguiente (0..256): fuente = (destino + 0,5) · 360 / PANTALLA_P4_LADO − 0,5, sin salirse.
static uint16_t s_desde[PANTALLA_P4_LADO];
static uint16_t s_peso[PANTALLA_P4_LADO];
// Para cada fila de la imagen escalada, las columnas [s_ini, s_fin) dentro del círculo de PANTALLA_P4_RADIO_UI.
static uint16_t s_ini[PANTALLA_P4_LADO];
static uint16_t s_fin[PANTALLA_P4_LADO];
static uint8_t s_id[3];

// Reinicio por hardware (activo en bajo), con las esperas de esp_lcd_co5300_mipi.c.
static void reiniciar_panel(void) {
  gpio_set_level(PIN_LCD_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(5));
  gpio_set_level(PIN_LCD_RST, 0);
  vTaskDelay(pdMS_TO_TICKS(10));
  gpio_set_level(PIN_LCD_RST, 1);
  vTaskDelay(pdMS_TO_TICKS(120));
}

esp_err_t pantalla_iniciar(void) {
  if (s_panel != NULL) return ESP_OK;
  esp_err_t err;

  const esp_ldo_channel_config_t ldo = {.chan_id = LCD_LDO_CANAL, .voltage_mv = LCD_LDO_MV};
  err = esp_ldo_acquire_channel(&ldo, &s_ldo);
  if (err != ESP_OK) return err;

  const esp_lcd_dsi_bus_config_t bus = {
    .bus_id = 0,
    .num_data_lanes = 1,
    .phy_clk_src = (mipi_dsi_phy_pllref_clock_source_t)0,   // el de serie
    .lane_bit_rate_mbps = 480,
  };
  err = esp_lcd_new_dsi_bus(&bus, &s_bus);
  if (err != ESP_OK) return err;

  const esp_lcd_dbi_io_config_t dbi = {.virtual_channel = 0, .lcd_cmd_bits = 8, .lcd_param_bits = 8};
  err = esp_lcd_new_panel_io_dbi(s_bus, &dbi, &s_io);
  if (err != ESP_OK) return err;

  // 16 MHz de píxel con estos márgenes: (466+68) × (466+34) × 60 Hz.
  const esp_lcd_dpi_panel_config_t dpi = {
    .virtual_channel = 0,
    .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
    .dpi_clock_freq_mhz = 16,
    .pixel_format = LCD_COLOR_PIXEL_FORMAT_RGB565,
    .in_color_format = LCD_COLOR_FMT_RGB565,
    .out_color_format = LCD_COLOR_FMT_RGB565,
    .num_fbs = 1,
    .video_timing = {
      .h_size = LCD_LADO,
      .v_size = LCD_LADO,
      .hsync_pulse_width = 4,
      .hsync_back_porch = 32,
      .hsync_front_porch = 32,
      .vsync_pulse_width = 4,
      .vsync_back_porch = 12,
      .vsync_front_porch = 18,
    },
    .flags = {.use_dma2d = 0, .disable_lp = 0},
  };
  err = esp_lcd_new_panel_dpi(s_bus, &dpi, &s_panel);
  if (err != ESP_OK) return err;

  const gpio_config_t rst = {.mode = GPIO_MODE_OUTPUT, .pin_bit_mask = 1ULL << PIN_LCD_RST};
  err = gpio_config(&rst);
  if (err != ESP_OK) return err;
  reiniciar_panel();

  err = esp_lcd_panel_io_rx_param(s_io, 0x04, s_id, sizeof s_id);   // RDDID
  if (err != ESP_OK) return err;
  // MADCTL (RGB, sin giros) y COLMOD (RGB565), como el driver de Espressif antes de su tabla.
  err = esp_lcd_panel_io_tx_param(s_io, 0x36, (uint8_t[]){0x00}, 1);
  if (err == ESP_OK) err = esp_lcd_panel_io_tx_param(s_io, 0x3A, (uint8_t[]){0x55}, 1);
  for (size_t i = 0; err == ESP_OK && i < co5300_init_cmds_num; i++) {
    const co5300_cmd_t *c = &co5300_init_cmds[i];
    err = esp_lcd_panel_io_tx_param(s_io, c->cmd, c->datos, c->n);
    if (c->espera_ms) vTaskDelay(pdMS_TO_TICKS(c->espera_ms));
  }
  if (err != ESP_OK) return err;

  s_copia = (uint16_t *)heap_caps_calloc(PANTALLA_ANCHO * PANTALLA_ALTO, sizeof(uint16_t), MALLOC_CAP_SPIRAM);
  if (s_copia == NULL) return ESP_ERR_NO_MEM;
  for (int d = 0; d < PANTALLA_P4_LADO; d++) {
    // En 1/256: (d + 0,5) · 360 / PANTALLA_P4_LADO − 0,5.
    int f = ((2 * d + 1) * 256 * PANTALLA_ANCHO / PANTALLA_P4_LADO - 256) / 2;
    if (f < 0) f = 0;
    if (f > (PANTALLA_ANCHO - 1) * 256) f = (PANTALLA_ANCHO - 1) * 256;
    s_desde[d] = (uint16_t)(f >> 8);
    s_peso[d] = (uint16_t)(s_desde[d] >= PANTALLA_ANCHO - 1 ? 0 : (f & 0xFF));
  }
  // El círculo, por el centro de cada píxel: dentro si (x + 0,5 − L/2)² + (y + 0,5 − L/2)² < R².
  const float centro = PANTALLA_P4_LADO / 2.0f;
  const float radio = PANTALLA_P4_RADIO_UI * (float)PANTALLA_P4_LADO / PANTALLA_ANCHO;
  for (int d = 0; d < PANTALLA_P4_LADO; d++) {
    const float y = d + 0.5f - centro;
    int ini = 0, fin = 0;
    if (y * y < radio * radio) {
      const float h = sqrtf(radio * radio - y * y);
      ini = (int)ceilf(centro - h - 0.5f);
      fin = (int)floorf(centro + h - 0.5f) + 1;
      if (ini < 0) ini = 0;
      if (fin > PANTALLA_P4_LADO) fin = PANTALLA_P4_LADO;
    }
    s_ini[d] = (uint16_t)ini;
    s_fin[d] = (uint16_t)(fin > ini ? fin : ini);
  }

  // El framebuffer, en negro (el aro de fuera de la interfaz se queda así), antes de empezar a mandarlo.
  void *fb = NULL;
  err = esp_lcd_dpi_panel_get_frame_buffer(s_panel, 1, &fb);
  if (err != ESP_OK || fb == NULL) return err != ESP_OK ? err : ESP_ERR_NO_MEM;
  s_fb = (uint16_t *)fb;
  memset(s_fb, 0, LCD_LADO * LCD_LADO * sizeof(uint16_t));
#if PANTALLA_P4_PATRON
  // De fuera adentro: rojo, verde, azul, amarillo, cian, magenta, blanco, naranja, gris y morado.
  static const uint16_t COLORES[] = {0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F, 0xFFFF, 0xFC00, 0x8410, 0x801F};
  for (int y = 0; y < LCD_LADO; y++) {
    for (int x = 0; x < LCD_LADO; x++) {
      const int dx = 2 * x + 1 - LCD_LADO, dy = 2 * y + 1 - LCD_LADO;   // en medios píxeles
      int r = 0;
      while ((r + 1) * (r + 1) * 4 <= dx * dx + dy * dy) r++;
      const int aro = (LCD_LADO / 2 - 1 - r) / 4;
      if (r < LCD_LADO / 2 && aro < (int)(sizeof(COLORES) / sizeof(COLORES[0]))) s_fb[y * LCD_LADO + x] = COLORES[aro];
    }
  }
  // La cruz del centro, en blanco: las dos filas y columnas del medio.
  for (int i = 0; i < LCD_LADO; i++) {
    s_fb[(LCD_LADO / 2) * LCD_LADO + i] = s_fb[(LCD_LADO / 2 - 1) * LCD_LADO + i] = 0xFFFF;
    s_fb[i * LCD_LADO + LCD_LADO / 2] = s_fb[i * LCD_LADO + LCD_LADO / 2 - 1] = 0xFFFF;
  }
#endif
  esp_cache_msync(s_fb, LCD_LADO * LCD_LADO * sizeof(uint16_t), ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
  return esp_lcd_panel_init(s_panel);   // empieza el envío continuo del DPI
}

void pantalla_describir(char *texto, size_t tam) {
  snprintf(texto, tam, "CO5300 MIPI-DSI %dx%d (ID %02X %02X %02X), interfaz %dx%d escalada a %d", LCD_LADO, LCD_LADO,
           s_id[0], s_id[1], s_id[2], PANTALLA_ANCHO, PANTALLA_ALTO, PANTALLA_P4_LADO);
}

// Mezcla dos píxeles RGB565 con peso p (0..256) del segundo, canal a canal.
static inline uint32_t mezclar(uint32_t a, uint32_t b, uint32_t p) {
  // Los tres canales separados en una palabra (G arriba), como hace LVGL: una multiplicación por par.
  const uint32_t ea = (a | (a << 16)) & 0x07E0F81F;
  const uint32_t eb = (b | (b << 16)) & 0x07E0F81F;
  // Pesos en 1/32: cada canal × 32 sigue sin pisar al de al lado (G queda en los bits 26-31).
  const uint32_t w = p >> 3;
  const uint32_t e = ((ea * (32 - w) + eb * w) >> 5) & 0x07E0F81F;
  return (e | (e >> 16)) & 0xFFFF;
}

// Dos filas de la imagen escalada, en la RAM interna (escalar_fila()).
static uint16_t s_bufer_a[PANTALLA_P4_LADO];
static uint16_t s_bufer_b[PANTALLA_P4_LADO];
static uint16_t *s_fila_a = s_bufer_a;
static uint16_t *s_fila_b = s_bufer_b;

// La fila sy de la interfaz, escalada en horizontal, en las columnas [dx0, dx1) de dst.
static void escalar_fila(int sy, uint16_t *dst, int dx0, int dx1) {
  const uint16_t *f = s_copia + (size_t)sy * PANTALLA_ANCHO;
  for (int dx = dx0; dx < dx1; dx++) {
    const int sx = s_desde[dx];
    const uint32_t px = s_peso[dx];
    dst[dx] = px ? (uint16_t)mezclar(f[sx], f[sx + 1], px) : f[sx];
  }
}

// La primera fila (o columna) de la imagen escalada que lee la fila s de la interfaz o una posterior.
static int primera_desde(int s) {
  int d = 0;
  while (d < PANTALLA_P4_LADO && s_desde[d] + 1 < s) d++;
  return d;
}

esp_err_t pantalla_dibujar(int x0, int y0, int x1, int y1, const uint16_t *pixeles) {
  if (s_fb == NULL) return ESP_ERR_INVALID_STATE;
#if PANTALLA_P4_PATRON
  return ESP_OK;
#endif
  if (x0 < 0 || y0 < 0 || x1 > PANTALLA_ANCHO || y1 > PANTALLA_ALTO || x0 >= x1 || y0 >= y1) return ESP_ERR_INVALID_ARG;
  const int ancho = x1 - x0;
  for (int y = y0; y < y1; y++) {
    uint16_t *dst = s_copia + (size_t)y * PANTALLA_ANCHO + x0;
    for (int x = 0; x < ancho; x++) dst[x] = __builtin_bswap16(pixeles[x]);
    pixeles += ancho;
  }
  // Lo que cambia en la imagen escalada: las filas y columnas que leen alguna de [y0, y1) o [x0, x1)
  // (cada una lee la suya y la siguiente).
  const int dy0 = primera_desde(y0), dx0 = primera_desde(x0);
  int dy1 = dy0, dx1 = dx0;
  while (dy1 < PANTALLA_P4_LADO && s_desde[dy1] < y1) dy1++;
  while (dx1 < PANTALLA_P4_LADO && s_desde[dx1] < x1) dx1++;
  // Primero en horizontal cada fila de la interfaz que haga falta (una sola vez: dos filas seguidas
  // de la imagen escalada comparten casi siempre las de la interfaz), luego en vertical.
  int en_a = -1, en_b = -1;   // qué fila de la interfaz guarda cada búfer
  for (int dy = dy0; dy < dy1; dy++) {
    const int sy = s_desde[dy];
    const int sy1 = s_peso[dy] ? sy + 1 : sy;
    if (en_a != sy) {
      if (en_b == sy) {   // la de abajo de antes es la de arriba de ahora
        uint16_t *t = s_fila_a; s_fila_a = s_fila_b; s_fila_b = t;
        en_a = sy; en_b = -1;
      } else {
        escalar_fila(sy, s_fila_a, dx0, dx1);
        en_a = sy;
      }
    }
    if (en_b != sy1) {
      escalar_fila(sy1, s_fila_b, dx0, dx1);
      en_b = sy1;
    }
    const uint32_t py = s_peso[dy];
    uint16_t *dst = s_fb + (size_t)(dy + PANTALLA_P4_MARGEN) * LCD_LADO + PANTALLA_P4_MARGEN;
    // Solo lo de dentro del círculo: lo de fuera se queda en negro.
    const int a = dx0 > s_ini[dy] ? dx0 : s_ini[dy];
    const int b = dx1 < s_fin[dy] ? dx1 : s_fin[dy];
    if (a >= b) continue;
    if (py == 0) {
      memcpy(dst + a, s_fila_a + a, (size_t)(b - a) * sizeof(uint16_t));
    } else {
      for (int dx = a; dx < b; dx++) dst[dx] = (uint16_t)mezclar(s_fila_a[dx], s_fila_b[dx], py);
    }
  }
  if (dy1 <= dy0) return ESP_OK;
  // Las filas tocadas, enteras.
  uint16_t *desde = s_fb + (size_t)(dy0 + PANTALLA_P4_MARGEN) * LCD_LADO;
  return esp_cache_msync(desde, (size_t)(dy1 - dy0) * LCD_LADO * sizeof(uint16_t),
                         ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
}

esp_err_t pantalla_encender(bool encender) {
  if (s_io == NULL) return ESP_ERR_INVALID_STATE;
  return esp_lcd_panel_io_tx_param(s_io, encender ? 0x29 : 0x28, NULL, 0);   // DISPON / DISPOFF
}

esp_err_t pantalla_dormir(bool dormir) {
  if (s_io == NULL) return ESP_ERR_INVALID_STATE;
  return esp_lcd_panel_io_tx_param(s_io, dormir ? 0x10 : 0x11, NULL, 0);     // SLPIN / SLPOUT
}

esp_err_t pantalla_p4_brillo(uint8_t nivel) {
  if (s_io == NULL) return ESP_ERR_INVALID_STATE;
  return esp_lcd_panel_io_tx_param(s_io, 0x51, &nivel, 1);
}

#endif  // PLACA_P4
