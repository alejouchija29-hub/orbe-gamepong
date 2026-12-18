// placa_s3.h — Pines y capacidades de la placa ESP32-S3, todos en un solo sitio.
// Por defecto selecciona Guition JC3636K718C-I-Y1(RD); con ORBE_PLACA_JC3636K718=0 mantiene
// la Waveshare ESP32-S3-Knob-Touch-LCD-1.8 original.
// Solo macros: se puede incluir desde C y desde C++. No se incluye directamente: siempre por
// hw/placa.h, que elige la placa.

#pragma once

#ifndef ORBE_PLACA_JC3636K718
#define ORBE_PLACA_JC3636K718 1
#endif

// Bluetooth LE (BLEDevice del core, NimBLE): DISPOSITIVO › BLUETOOTH y la impresora.
#define PLACA_TIENE_BLE 1

#if ORBE_PLACA_JC3636K718

// Qué placa es: "board" en orbe.version (letras, cifras, «-» y «.»).
#define PLACA_MODELO "s3-jc3636k718"

// Pantalla ST77916 por QSPI (Guition JC3636K718C-I-Y1(RD)).
#define PIN_LCD_CS    12
#define PIN_LCD_SCLK  11
#define PIN_LCD_D0    13
#define PIN_LCD_D1    14
#define PIN_LCD_D2    15
#define PIN_LCD_D3    16
#define PIN_LCD_RST   17

// Retroiluminación activa en alto.
#define PIN_RETROILUMINACION 21

// Rueda rotatoria (pulsos hacia A/B con pull-up interno).
#define PIN_RUEDA_A   1   // un paso hacia A suma 1
#define PIN_RUEDA_B   2   // un paso hacia B resta 1

// Bus I2C compartido entre el táctil CST816 (0x15) y el controlador háptico DRV2605L (0x5A).
#define PIN_I2C_SDA   9
#define PIN_I2C_SCL   10

// Táctil CST816 en 0x15.
#define PIN_TACTIL_INT  7
#define PIN_TACTIL_RST  8

// Batería por ADC1.
#define PIN_BATERIA_ADC 6

// DAC de audio PCM5100A por I2S (altavoz interno y salida 3,5 mm).
#define PLACA_TIENE_AUDIO 1
#define PIN_I2S_BCK   3
#define PIN_I2S_WS    45
#define PIN_I2S_DOUT  42
// Mute del DAC de audio PCM5100A (mantener en LOW para evitar ruido/consumo en reposo).
#define PIN_DAC_MUTE  46

// La JC3636K718C-I-Y1(RD) monta motor háptico ERM en el DRV2605L.
#define PLACA_HAPTICA_ERM 1

#else

// Qué placa es: "board" en orbe.version (letras, cifras, «-» y «.»). El instalador de la web lo usa
// para elegir el binario.
#define PLACA_MODELO "s3-knob-lcd-1.8"

// Pantalla ST77916 por QSPI: lcd_config.h de la demo 08_LVGL_Test (EXAMPLE_PIN_NUM_LCD_*).
#define PIN_LCD_CS    14
#define PIN_LCD_SCLK  13
#define PIN_LCD_D0    15
#define PIN_LCD_D1    16
#define PIN_LCD_D2    17
#define PIN_LCD_D3    18
#define PIN_LCD_RST   21

// Retroiluminación: MOSFET activo alto (esquemático, hoja 1_LCD&POWER).
#define PIN_RETROILUMINACION 47

// Rueda (interruptor SW2): demo 04_Encoder_Test (bidi_switch_knob.c) y esquemático.
// Activas en bajo, con pull-up de 10 kΩ en la placa.
#define PIN_RUEDA_A   8   // un paso hacia A suma 1
#define PIN_RUEDA_B   7   // un paso hacia B resta 1

// Bus I2C (HAPTIC_SDA/SCL = TP_SDA/SCL en el esquemático, hoja 2_ESP32S3-R8, y demos
// de Waveshare). Lo comparten la háptica DRV2605L (0x5A) y el táctil CST816 (0x15).
// Pull-ups externas de 5,1 kΩ en la placa (R5, R6).
#define PIN_I2C_SDA   11
#define PIN_I2C_SCL   12

// Táctil CST816 (TP_INT y TP_RST en las demos de Waveshare). Va por el bus I2C de
// arriba, en la dirección 0x15.
#define PIN_TACTIL_INT  9    // sin usar aún: de momento se sondea por I2C
#define PIN_TACTIL_RST  10   // reinicio, activo en bajo

// Batería: BATT_ADC en el esquemático (hoja 2_ESP32S3-R8), que es ADC1_CH0. Llega por
// un divisor 10k/10k (×2) desde la red "5V" de la hoja 4, no desde la batería directa:
// con USB, esa red es VBUS. Al ser ADC1, no choca con un Wi-Fi futuro (el ADC2 sí).
#define PIN_BATERIA_ADC 1

#define PLACA_TIENE_AUDIO 0
#define PLACA_HAPTICA_ERM 0

#endif

// Frecuencia de la CPU: a toda velocidad (la de serie del core) mientras se ve algo,
// también atenuada, para dejar margen a futuras imágenes y animaciones; y a 80 MHz solo
// con la pantalla apagada, que no hay nada que pintar (ver aplicar_luz() del .ino). Se cambia
// solo desde loop(), nunca desde un esp_timer ni una ISR. Cambiarla en marcha no afecta
// a los periféricos: el APB sigue a 80 MHz con la CPU a 80, 160 o 240 (el QSPI de la
// pantalla va con él), y el PWM (LEDC), el I2C, el USB y esp_timer van con el cristal o
// con su propio reloj. No baja de 80: por debajo, el APB bajaría con la CPU. El core
// precompilado no trae CONFIG_PM_ENABLE: no hay light sleep automático.
#define PLACA_CPU_MHZ_NORMAL 240
#define PLACA_CPU_MHZ_APAGADA 80

// Light sleep con la pantalla apagada (hw/sueno, paso 43): probado en esta placa.
#define PLACA_PUEDE_DORMIR 1

// Futuro: audio y microSD.
