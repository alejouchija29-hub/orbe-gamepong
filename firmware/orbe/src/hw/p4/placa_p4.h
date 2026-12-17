// placa_p4.h — Pines y capacidades de la Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75, todos en un solo
// sitio. Solo macros: se puede incluir desde C y desde C++. No se incluye directamente: siempre por
// hw/placa.h, que elige la placa.
// Fuente: pin_config.h de los ejemplos Arduino de Waveshare
// (github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75, examples/arduino/libraries/board_config),
// comprobados en la placa en el P0 de ../planes/plan_placa_p4.md.

#pragma once

// Qué placa es: "board" en orbe.version (ver hw/s3/placa_s3.h).
#define PLACA_MODELO "p4-knob-amoled-1.75"

// Sin Bluetooth LE: la radio es un ESP8689 que solo arranca esp-extconn con Bluedroid, no el
// ESP-Hosted del core (BLEDevice no sirve). Sin BLUETOOTH ni impresora hasta portar Bluedroid.
#define PLACA_TIENE_BLE 0

// Rueda: el mismo doble interruptor que la S3 (CW y CCW, activos en bajo; 07_limit_switches).
// Girando a la derecha (agujas del reloj) baja GPIO20; a la izquierda, GPIO21.
#define PIN_RUEDA_A   20  // un paso hacia A suma 1
#define PIN_RUEDA_B   21  // un paso hacia B resta 1

// Bus I2C: táctil CST9217, PMU AXP2101 (0x34), RTC PCF85063 e IMU QMI8658.
#define PIN_I2C_SDA   7
#define PIN_I2C_SCL   8

// Táctil CST9217 y reinicio del panel CO5300 (MIPI-DSI).
#define PIN_TACTIL_INT  26
#define PIN_TACTIL_RST  27
#define PIN_LCD_RST     29

// Motor de vibración (ERM) con el puente DRV8837: IN1/IN2.
#define PIN_HAPTICA_IN1 22
#define PIN_HAPTICA_IN2 23

// Frecuencia de la CPU: 400 MHz (revisión v3 del chip) y 100 con la pantalla apagada (paso P11 del
// plan). El UART, el I2C y la PSRAM van con su propio reloj: no cambian con la CPU.
#define PLACA_CPU_MHZ_NORMAL 400
#define PLACA_CPU_MHZ_APAGADA 100

// Sin light sleep (paso P11, probado el 7-dic): dormido, el DPI se queda sin la PSRAM y da «underrun» sin
// parar (y la imagen no volvería bien). Hará falta parar el envío a la pantalla antes de dormir y
// rearrancarlo al despertar. Mientras, sueno_dormir() no duerme; la CPU sí baja con la pantalla apagada.
#define PLACA_PUEDE_DORMIR 0

// Futuro: audio (ES8389, NS4150B en GPIO53), microSD, RTC (INT 3) e IMU (INT 4 y 5).
