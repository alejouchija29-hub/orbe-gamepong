// pantalla.c — Arranque mínimo de la pantalla ST77916 por QSPI, sin LVGL.
// Va en C, como el driver sh8601 y la tabla de init de terceros/ que usa.
// Basado en lcd_bsp.c de la demo 08_LVGL_Test de Waveshare, quitando LVGL y el táctil.

#include "../placa.h"
#if PLACA_S3  // todo el fichero: solo se compila para la S3

#include "../pantalla.h"

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "../../terceros/esp_lcd_sh8601/esp_lcd_sh8601.h"
#include "../../terceros/waveshare/st77916_init.h"

// Los pines (PIN_LCD_*) están en placa.h.
#define LCD_HOST      SPI2_HOST
#define LCD_BPP       16
// Máximo por transferencia: una franja de PANTALLA_FRANJA_ALTO filas en RGB565 (2 bytes por píxel).
#define LCD_MAX_TRANSFER (PANTALLA_ANCHO * PANTALLA_FRANJA_ALTO * 2)

// La tabla de init del ST77916 está en terceros/waveshare/st77916_init.c.

static esp_lcd_panel_handle_t panel = NULL;
// El canal de E/S del panel: pantalla_dormir() manda por él SLPIN y SLPOUT, que el driver
// sh8601 no ofrece (solo tiene DISPON/DISPOFF y el sueño del init).
static esp_lcd_panel_io_handle_t panel_io = NULL;
// Semáforo que libera el callback cuando el DMA termina de enviar los colores.
static SemaphoreHandle_t fin_dma = NULL;

// Se ejecuta en interrupción al acabar cada envío de color.
static bool al_terminar_color(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
  (void)io;
  (void)edata;
  (void)user_ctx;
  BaseType_t despertar = pdFALSE;
  xSemaphoreGiveFromISR(fin_dma, &despertar);
  return despertar == pdTRUE;
}

void pantalla_describir(char *texto, size_t tam)
{
  snprintf(texto, tam, "ST77916 QSPI %dx%d", PANTALLA_ANCHO, PANTALLA_ALTO);
}

esp_err_t pantalla_iniciar(void)
{
  esp_err_t err;

  fin_dma = xSemaphoreCreateBinary();
  if (fin_dma == NULL) {
    return ESP_ERR_NO_MEM;
  }

  // 1) Bus SPI en modo QSPI (4 líneas de datos), con DMA automático.
  const spi_bus_config_t buscfg = SH8601_PANEL_BUS_QSPI_CONFIG(PIN_LCD_SCLK,
                                                               PIN_LCD_D0,
                                                               PIN_LCD_D1,
                                                               PIN_LCD_D2,
                                                               PIN_LCD_D3,
                                                               LCD_MAX_TRANSFER);
  err = spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO);
  if (err != ESP_OK) return err;

  // 2) Canal de E/S del panel: comandos de 32 bits y colores en modo quad.
  esp_lcd_panel_io_handle_t io = NULL;
  const esp_lcd_panel_io_spi_config_t io_config = SH8601_PANEL_IO_QSPI_CONFIG(PIN_LCD_CS,
                                                                              al_terminar_color,
                                                                              NULL);
  err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io);
  if (err != ESP_OK) return err;
  panel_io = io;

  // 3) Panel: driver sh8601 con la tabla del ST77916.
  const sh8601_vendor_config_t vendor_config = {
    .init_cmds = st77916_init_cmds,
    .init_cmds_size = st77916_init_cmds_num,
    .flags = {
      .use_qspi_interface = 1,
    },
  };
  const esp_lcd_panel_dev_config_t panel_config = {
    .reset_gpio_num = PIN_LCD_RST,
    .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
    .bits_per_pixel = LCD_BPP,
    .vendor_config = (void *)&vendor_config,
  };
  err = esp_lcd_new_panel_sh8601(io, &panel_config, &panel);
  if (err != ESP_OK) return err;

  // 4) Reset por hardware y envío de la tabla de init (incluye Sleep Out y Display On).
  err = esp_lcd_panel_reset(panel);
  if (err != ESP_OK) return err;
  return esp_lcd_panel_init(panel);
}

esp_err_t pantalla_dibujar(int x0, int y0, int x1, int y1, const uint16_t *pixeles)
{
  if (panel == NULL) {
    return ESP_ERR_INVALID_STATE;
  }
  esp_err_t err = esp_lcd_panel_draw_bitmap(panel, x0, y0, x1, y1, pixeles);
  if (err != ESP_OK) return err;
  // Esperamos al fin del DMA (máx. 1 s) antes de dejar tocar el búfer.
  if (xSemaphoreTake(fin_dma, pdMS_TO_TICKS(1000)) != pdTRUE) {
    return ESP_ERR_TIMEOUT;
  }
  return ESP_OK;
}

esp_err_t pantalla_encender(bool encender)
{
  if (panel == NULL) {
    return ESP_ERR_INVALID_STATE;
  }
  // El driver sh8601 manda un solo comando sin parámetros: 0x29 (DISPON) o 0x28 (DISPOFF).
  // No hace falta esperar después, a diferencia de Sleep Out (0x11), que pide 120 ms.
  // Como pantalla_dibujar() ya ha esperado a su DMA, no hay ningún envío a medias.
  return esp_lcd_panel_disp_on_off(panel, encender);
}

esp_err_t pantalla_dormir(bool dormir)
{
  if (panel_io == NULL) {
    return ESP_ERR_INVALID_STATE;
  }
  // Mismo formato que tx_param() del driver sh8601 (terceros/esp_lcd_sh8601): el código
  // de escritura (0x02) en el byte alto y el comando desplazado 8 bits. 0x10 = SLPIN,
  // 0x11 = SLPOUT, sin parámetros. Como pantalla_dibujar() ya ha esperado a su DMA, no
  // hay ningún envío a medias. Aquí no se espera: los tiempos los cuenta quien llama.
  const int cmd = (0x02 << 24) | ((dormir ? 0x10 : 0x11) << 8);
  return esp_lcd_panel_io_tx_param(panel_io, cmd, NULL, 0);
}

#endif  // PLACA_S3
