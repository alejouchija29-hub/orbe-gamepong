// usb.h — El puerto serie del protocolo (arrancarlo), si hay un ordenador al otro lado del USB
// (en la S3, por los SOF que manda el host) y soltar el bus mientras la placa duerme (paso 43).
// Cada placa lo implementa en su carpeta (la S3, en hw/s3/usb.cpp).
// Un ordenador (o un hub) que ha enumerado el S3 le manda un SOF (Start Of Frame) cada
// milisegundo, aunque nadie abra el puerto serie. Un cargador de pared o un power bank
// no mandan nada: solo dan corriente. Así se sabe que hay USB sin mirar la tensión.

#pragma once

#include <stddef.h>

// Arranca el Serial del protocolo a 115200 con estos búferes (antes de begin(): si no,
// begin() crea los de serie, de 256 bytes) y sin esperas al escribir: con el PC conectado
// pero sin nadie leyendo, cada línea esperaba hasta 20 × 100 ms y loop() se congelaba;
// así, la que no cabe se pierde. Solo desde setup().
void usb_serie_iniciar(size_t bufer_rx, size_t bufer_tx);

// true si llegan SOF: un ordenador o un hub ha enumerado el S3 (aunque nadie abra el
// puerto). false con un cargador de pared, un power bank, el USB-C girado (los datos van
// al ESP32 secundario), el PC suspendido o el bus suelto (usb_soltar_bus()). Al arrancar
// vale true unos ms, y con el enlace bien puede salir false un momento: solo sirve para
// saber que hay USB, no que se ha ido.
// Es barato: se puede llamar en cada vuelta de loop().
bool usb_hay_ordenador();

// Soltar el bus antes del light sleep y volver a él después.
// Por qué: dormido, el USB Serial/JTAG deja de contestar pero sigue enumerado, y el
// ordenador cree que hay un dispositivo que no responde (el hub del portátil ya se ha
// colgado así). Sin el pull-up de D+ (pull override del PHY), para el ordenador es
// como desenchufarlo: el puerto serie desaparece. usb_volver_bus() devuelve el pull-up
// de siempre: el ordenador la enumera de nuevo (/dev/ttyACM0 vuelve) y el HWCDC del
// core se recupera solo. Mientras está suelto no llegan SOF: usb_hay_ordenador() da
// false y lo que se escriba por el Serial se pierde. Solo desde loop().
void usb_soltar_bus();
void usb_volver_bus();
