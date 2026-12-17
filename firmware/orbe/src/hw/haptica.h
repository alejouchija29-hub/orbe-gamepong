// haptica.h — La vibración, igual en todas las placas: clic, doble, larga y alerta, sin esperar.
// Cada placa la implementa en su carpeta (la S3, el DRV2605L con un motor LRA por I2C en
// hw/s3/haptica.cpp). Las pausas son comunes: así se siente igual en las dos.

#pragma once

#include <stddef.h>
#include <stdint.h>

// Pausa mínima entre clics: si llega otro antes, se ignora. Así un giro rápido
// no encadena clics que se pisan y se notan como un zumbido.
#define HAPTICA_PAUSA_CLIC_MS 40

// Pausa mínima entre dobles toques (tope, cero). Al seguir empujando contra el
// tope llegan pasos sin parar; con esta pausa el aviso se repite, pero espaciado.
// Durante esta pausa tampoco suenan clics, para no cortar el doble toque.
#define HAPTICA_PAUSA_TOPE_MS 150

// Lo que dura la vibración larga (efecto 15, "750 ms Alert 100%"): mientras tanto no
// suenan clics ni dobles toques, que la cortarían (cargar otro efecto pone GO = 0).
#define HAPTICA_PAUSA_LARGA_MS 750

// Lo que dura la alerta (dos largas con 300 ms entre medias: 750 + 300 + 750 ms):
// mientras tanto no suenan clics, dobles toques ni largas, que la cortarían.
#define HAPTICA_PAUSA_ALERTA_MS 1800

// Arranca la vibración (y el bus I2C si hace falta). Devuelve false si el chip no responde
// o no es el esperado (el motivo, en haptica_error()); entonces las vibraciones no hacen nada.
bool haptica_iniciar();

// Paso en el que falló el último haptica_iniciar(), para el log. Cadena vacía si no ha
// fallado. La cadena es estática: no hay que liberarla.
const char *haptica_error();

// Qué chip es y cómo ha quedado (modo, calibración…), para el log. Escribe en texto
// (siempre terminado en \0).
void haptica_describir(char *texto, size_t tam);

// Clic corto, para cada paso de la rueda (respeta HAPTICA_PAUSA_CLIC_MS).
void haptica_clic();

// Doble toque, para los topes y al llegar a cero (respeta HAPTICA_PAUSA_TOPE_MS).
void haptica_doble();

// Vibración larga (~750 ms), para el fin de la partida: se nota sin mirar y no se
// confunde con un tope ni con un letal. Durante HAPTICA_PAUSA_LARGA_MS no la corta un
// clic ni un doble toque (ni otra larga). También avisa de la batería baja.
void haptica_larga();

// Alerta: dos vibraciones largas seguidas (~1,8 s), para la batería crítica. Va entera en
// el secuenciador del chip (una sola escritura y GO): no espera en loop(). Durante
// HAPTICA_PAUSA_ALERTA_MS no la corta un clic, un doble toque ni una larga. Ella sí corta
// lo que esté sonando (también una larga): es el aviso más importante y se da una vez.
void haptica_alerta();

// Reposo del chip (STANDBY, paso 43.3a), para cuando la pantalla está apagada: gasta casi
// nada y conserva toda la configuración. haptica_reposo(true) solo lo PIDE: se entra en
// haptica_atender(), cuando ya no suena nada (entrar a mitad cortaría el efecto). Una
// vibración pedida en reposo (los avisos de la batería) despierta el chip, suena entera y
// luego vuelve a reposo. haptica_reposo(false) lo despierta ya (al encender la pantalla).
void haptica_reposo(bool reposo);

// Desde loop(), en cada vuelta: entra en reposo si está pedido y el motor ya no suena.
// No espera nunca; solo escribe por I2C cuando entra.
void haptica_atender();

// true mientras el motor puede estar sonando (para no dormir la placa a mitad).
bool haptica_ocupada();

// true si el chip está en STANDBY (para el Serial).
bool haptica_en_reposo();
