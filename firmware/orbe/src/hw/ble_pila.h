// ble_pila.h — Arrancar la librería BLE una sola vez, para quien la use primero (Scrolls, fase 2):
// el periférico (hw/ble, el ajuste BLUETOOTH) o el central (hw/ble_central, la impresora). Antes
// lo hacía ble_encender() por su cuenta; ahora los dos pasan por aquí y el otro la encuentra hecha.
// Se implementa en hw/ble.cpp (el que ya incluye la librería); esta cabecera no incluye nada del
// BLE, así que el .ino y hw/ble_central la pueden usar sin saltarse la comprobación ble_suelto.
//
// La primera llamada hace BLEDevice::init(nombre) y BLEDevice::setMTU(517): BLOQUEA unos 250 ms
// (NimBLE sincroniza y hace un vTaskDelay(200)) y se queda con unos 75 KB de RAM interna hasta
// reiniciar. Las siguientes no hacen nada. Nunca hay BLEDevice::deinit() (0.77.1, hw/ble.cpp): ni
// al apagar el ajuste ni si falla algo después (con el central vivo, mataría su cliente).
// Solo desde loop() (o setup()).

#pragma once

// Arranca la librería con ese nombre (el que anuncia el periférico, "ORBE-XXXX") si aún no lo
// está. true si está arrancada (ahora o de antes); false si init() falló (se puede reintentar).
bool ble_pila_iniciar(const char *nombre);

// Si la librería ya está arrancada.
bool ble_pila_iniciada();
