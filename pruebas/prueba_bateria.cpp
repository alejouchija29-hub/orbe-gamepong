// prueba_bateria.cpp — Pruebas de app/bateria en el PC, sin framework.
// Se compila y ejecuta con pruebas/ejecutar.sh.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "app/bateria.h"

#include "comprobar.h"

// Mete la misma lectura varias veces. Devuelve si alguna dio true.
static bool meter(MedidorBateria &m, uint32_t mv, uint32_t veces) {
  bool cambio = false;
  for (uint32_t k = 0; k < veces; k++) cambio |= m.nueva_lectura(mv);
  return cambio;
}

// Arranca en batería con la ventana llena de mv: 2 lecturas para confirmar la fuente
// (no entran en la ventana) y BATERIA_VENTANA más. Los avisos que haya dado, tomados.
static void arrancar_bateria(MedidorBateria &m, uint32_t mv) {
  meter(m, mv, BATERIA_CONFIRMAR + BATERIA_VENTANA);
  m.tomar_aviso();
}

static void prueba_constantes() {
  COMPROBAR(BATERIA_VENTANA == 8);
  COMPROBAR(BATERIA_LECTURAS_MIN == 3);
  COMPROBAR(BATERIA_USB_MV == 4200);
  COMPROBAR(BATERIA_CONFIRMAR == 2);
  COMPROBAR(BATERIA_ENTRAR_USB == 2);
  COMPROBAR(BATERIA_SALIR_USB == 3);
  COMPROBAR(BATERIA_GRACIA_AVISOS == 30);
  COMPROBAR(BATERIA_SUBIDA_MAX == 20);
  COMPROBAR(BATERIA_BAJA == 15);
  COMPROBAR(BATERIA_CRITICA == 5);
  COMPROBAR(BATERIA_SALTO_MV == 150);
  COMPROBAR(BATERIA_SALTO_SEGUIDAS == 3);
  COMPROBAR(BATERIA_ASENTAR == 2);
  // Un salto imposible es más que lo que baja la tensión al encender la pantalla (~50).
  COMPROBAR(BATERIA_SALTO_MV > 100);
  // El USB cuesta más dejarlo que cogerlo (sus bajas sueltas no lo sueltan).
  COMPROBAR(BATERIA_SALIR_USB > BATERIA_ENTRAR_USB);
}

static void prueba_porcentaje() {
  // Fuera de la tabla, se queda en los extremos.
  COMPROBAR(bateria_porcentaje(0) == 0);
  COMPROBAR(bateria_porcentaje(3300) == 0);
  COMPROBAR(bateria_porcentaje(3400) == 0);
  COMPROBAR(bateria_porcentaje(4130) == 100);
  COMPROBAR(bateria_porcentaje(4140) == 100);
  COMPROBAR(bateria_porcentaje(4200) == 100);
  COMPROBAR(bateria_porcentaje(5000) == 100);
  // Cada punto de la tabla da su %.
  COMPROBAR(bateria_porcentaje(3450) == 6);
  COMPROBAR(bateria_porcentaje(3500) == 11);
  COMPROBAR(bateria_porcentaje(3550) == 16);
  COMPROBAR(bateria_porcentaje(3600) == 21);
  COMPROBAR(bateria_porcentaje(3650) == 25);
  COMPROBAR(bateria_porcentaje(3700) == 30);
  COMPROBAR(bateria_porcentaje(3750) == 41);
  COMPROBAR(bateria_porcentaje(3800) == 52);
  COMPROBAR(bateria_porcentaje(3850) == 60);
  COMPROBAR(bateria_porcentaje(3900) == 68);
  COMPROBAR(bateria_porcentaje(3950) == 81);
  COMPROBAR(bateria_porcentaje(4000) == 90);
  COMPROBAR(bateria_porcentaje(4050) == 95);
  COMPROBAR(bateria_porcentaje(4100) == 99);
  // Entre puntos, en la recta y redondeando: 3825 está en la mitad de 52..60; 3720 da
  // 34,4; 4075 da 96,5 (el medio sube).
  COMPROBAR(bateria_porcentaje(3825) == 56);
  COMPROBAR(bateria_porcentaje(3720) == 34);
  COMPROBAR(bateria_porcentaje(4075) == 97);
  // Nunca baja al subir la tensión, ni pasa de 100: en toda la tabla, de mV en mV, y
  // también fuera de ella.
  uint8_t anterior = 0;
  bool monotona = true;
  for (uint32_t mv = 3300; mv <= 4300; mv++) {
    const uint8_t p = bateria_porcentaje(mv);
    if (p < anterior || p > 100) monotona = false;
    anterior = p;
  }
  COMPROBAR(monotona);
  COMPROBAR(anterior == 100);
}

static void prueba_nivel() {
  COMPROBAR(bateria_nivel(0) == 0);
  COMPROBAR(bateria_nivel(15) == 0);
  COMPROBAR(bateria_nivel(16) == 1);
  COMPROBAR(bateria_nivel(40) == 1);
  COMPROBAR(bateria_nivel(41) == 2);
  COMPROBAR(bateria_nivel(65) == 2);
  COMPROBAR(bateria_nivel(66) == 3);
  COMPROBAR(bateria_nivel(90) == 3);
  COMPROBAR(bateria_nivel(91) == 4);
  COMPROBAR(bateria_nivel(100) == 4);
}

static void prueba_estado_inicial() {
  MedidorBateria m;
  const EstadoBateria &e = m.estado();
  COMPROBAR(m.fuente() == FuenteBateria::Desconocida);
  COMPROBAR(!e.usb);
  COMPROBAR(!e.conocido);
  COMPROBAR(e.porcentaje == 0);
  COMPROBAR(e.nivel == 0);
  COMPROBAR(!e.baja);
  COMPROBAR(!e.critica);
  COMPROBAR(e.media_mv == 0);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_arranque_bateria() {
  MedidorBateria m;
  const EstadoBateria &e = m.estado();
  // Una sola lectura no basta para decidir la fuente.
  COMPROBAR(!m.nueva_lectura(4140));
  COMPROBAR(m.fuente() == FuenteBateria::Desconocida);
  // La segunda la confirma, pero no entra en la ventana: aún no hay media.
  COMPROBAR(!m.nueva_lectura(4140));
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(!e.conocido);
  COMPROBAR(e.media_mv == 0);
  // Con 1 y 2 lecturas en la ventana, aún sin %.
  COMPROBAR(!m.nueva_lectura(4140));
  COMPROBAR(!e.conocido);
  COMPROBAR(e.media_mv == 4140);
  COMPROBAR(!m.nueva_lectura(4140));
  COMPROBAR(!e.conocido);
  // Con la tercera, el primer % (y se avisa de que hay que pintar).
  COMPROBAR(m.nueva_lectura(4140));
  COMPROBAR(e.conocido);
  COMPROBAR(!e.usb);
  COMPROBAR(e.porcentaje == bateria_porcentaje(4140));
  COMPROBAR(e.porcentaje == 100);   // recién cargada (por encima de 4130)
  COMPROBAR(e.nivel == 4);
  COMPROBAR(!e.baja);
  COMPROBAR(!e.critica);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // Igual que antes: nada que pintar.
  COMPROBAR(!m.nueva_lectura(4140));
}

static void prueba_arranque_usb() {
  MedidorBateria m;
  const EstadoBateria &e = m.estado();
  COMPROBAR(!m.nueva_lectura(4500));
  COMPROBAR(!e.usb);
  COMPROBAR(m.nueva_lectura(4600));
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(e.usb);
  COMPROBAR(e.conocido);
  COMPROBAR(e.porcentaje == 0);
  COMPROBAR(e.nivel == 0);
  COMPROBAR(e.media_mv == 0);
  // Más lecturas de USB no cambian nada.
  COMPROBAR(!meter(m, 4550, 5));
  COMPROBAR(!m.nueva_lectura(4400));
  COMPROBAR(e.usb);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_umbral() {
  MedidorBateria m;
  // 4201 apunta a USB y 4200 a batería: alternando, ninguna racha llega a 2.
  m.nueva_lectura(4201);
  m.nueva_lectura(4200);
  m.nueva_lectura(4201);
  COMPROBAR(m.fuente() == FuenteBateria::Desconocida);
  COMPROBAR(m.nueva_lectura(4201));
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  // Desde USB, dos de 4200 no bastan si las corta una de 4201.
  m.nueva_lectura(4200);
  m.nueva_lectura(4200);
  m.nueva_lectura(4201);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  // Tres seguidas sí.
  meter(m, 4200, BATERIA_SALIR_USB);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
}

static void prueba_ruido_usb() {
  MedidorBateria m;
  meter(m, 4500, 2);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  // Una lectura baja suelta, o dos: sigue USB.
  COMPROBAR(!m.nueva_lectura(4320));
  COMPROBAR(!m.nueva_lectura(4190));
  COMPROBAR(!m.nueva_lectura(4500));
  COMPROBAR(!m.nueva_lectura(4190));
  COMPROBAR(!m.nueva_lectura(4180));
  COMPROBAR(!m.nueva_lectura(4500));
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  // Tres seguidas sí: se ha desenchufado. Deja de ser USB y aún no hay %.
  COMPROBAR(!m.nueva_lectura(4200));
  COMPROBAR(!m.nueva_lectura(4190));
  COMPROBAR(m.nueva_lectura(4150));
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(!m.estado().usb);
  COMPROBAR(!m.estado().conocido);
}

static void prueba_usb_a_bateria_sin_mezcla() {
  MedidorBateria m;
  meter(m, 4600, 5);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  // Las tres que confirman la batería no entran, ni las BATERIA_ASENTAR siguientes: la
  // media es solo de las de después.
  meter(m, 4200, BATERIA_SALIR_USB);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  meter(m, 3500, BATERIA_ASENTAR);
  COMPROBAR(!m.estado().conocido);
  COMPROBAR(m.estado().media_mv == 0);
  meter(m, 4100, 3);
  COMPROBAR(m.estado().media_mv == 4100);
  COMPROBAR(m.estado().conocido);
  COMPROBAR(m.estado().porcentaje == bateria_porcentaje(4100));
}

static void prueba_pico_en_bateria() {
  MedidorBateria m;
  arrancar_bateria(m, 3900);
  const uint8_t p = m.estado().porcentaje;
  // Un pico suelto por encima de 4200 ni cambia la fuente ni entra en la media.
  COMPROBAR(!m.nueva_lectura(4500));
  COMPROBAR(!m.nueva_lectura(3900));
  COMPROBAR(!m.nueva_lectura(4300));
  COMPROBAR(!m.nueva_lectura(3900));
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(m.estado().media_mv == 3900);
  COMPROBAR(m.estado().porcentaje == p);
}

static void prueba_solo_baja() {
  MedidorBateria m;
  arrancar_bateria(m, 3900);
  const uint8_t p = m.estado().porcentaje;
  COMPROBAR(p == 68);
  // Sube un poco (70): no se hace caso.
  meter(m, 3910, BATERIA_VENTANA);
  COMPROBAR(m.estado().media_mv == 3910);
  COMPROBAR(m.estado().porcentaje == p);
  // Baja: se sigue hasta el nuevo valor.
  meter(m, 3880, BATERIA_VENTANA);
  COMPROBAR(m.estado().porcentaje == bateria_porcentaje(3880));
  COMPROBAR(m.estado().porcentaje == 65);
}

static void prueba_subida_pequena() {
  MedidorBateria m;
  arrancar_bateria(m, 3800);
  COMPROBAR(m.estado().porcentaje == 52);
  // 3850 da 60: subida de 8, no pasa de BATERIA_SUBIDA_MAX.
  COMPROBAR(!meter(m, 3850, BATERIA_VENTANA));
  COMPROBAR(m.estado().porcentaje == 52);
}

static void prueba_pantalla_apagada() {
  MedidorBateria m;
  arrancar_bateria(m, 3700);
  COMPROBAR(m.estado().porcentaje == 30);
  // Al apagar la pantalla la tensión sube ~50 mV: de 3700 a 3750 son 11 puntos (41), en
  // el tramo más empinado de la tabla. No es una carga: el % no sube.
  COMPROBAR(!meter(m, 3750, BATERIA_VENTANA));
  COMPROBAR(m.estado().media_mv == 3750);
  COMPROBAR(m.estado().porcentaje == 30);
  // Y al volver a encenderla, tampoco baja de más: vuelve a lo mismo.
  COMPROBAR(!meter(m, 3700, BATERIA_VENTANA));
  COMPROBAR(m.estado().porcentaje == 30);
}

static void prueba_carga() {
  MedidorBateria m;
  arrancar_bateria(m, 3600);
  COMPROBAR(m.estado().porcentaje == 21);
  // Una carga de verdad (sin pasar por USB, p. ej. otra batería): de 21 a 99, sí sube.
  COMPROBAR(meter(m, 4100, BATERIA_VENTANA));
  COMPROBAR(m.estado().media_mv == 4100);
  COMPROBAR(m.estado().porcentaje == 99);
  COMPROBAR(m.estado().nivel == 4);
}

static void prueba_subida_grande() {
  MedidorBateria m;
  arrancar_bateria(m, 3800);
  COMPROBAR(m.estado().porcentaje == 52);
  // 3950 da 81: la media sube poco a poco; en cuanto pasa de 72 se acepta y luego se
  // sigue hasta tener solo lecturas nuevas.
  COMPROBAR(meter(m, 3950, BATERIA_VENTANA));
  COMPROBAR(m.estado().porcentaje == 81);
  COMPROBAR(m.estado().nivel == 3);
}

static void prueba_avisos() {
  MedidorBateria m;
  const EstadoBateria &e = m.estado();
  arrancar_bateria(m, 3600);
  COMPROBAR(e.porcentaje == 21);
  COMPROBAR(!e.baja);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // 3530 da 14: la media cruza el 15 y se avisa una vez.
  AvisoBateria baja = AvisoBateria::Ninguno;
  uint32_t veces = 0;
  for (uint32_t k = 0; k < BATERIA_VENTANA; k++) {
    m.nueva_lectura(3530);
    const AvisoBateria a = m.tomar_aviso();
    if (a != AvisoBateria::Ninguno) {
      baja = a;
      veces++;
    }
  }
  COMPROBAR(baja == AvisoBateria::Baja);
  COMPROBAR(veces == 1);
  COMPROBAR(e.porcentaje == 14);
  COMPROBAR(e.baja);
  COMPROBAR(!e.critica);
  COMPROBAR(e.nivel == 0);
  // Sigue bajando (3475 da 9) sin cruzar el 5: no se repite.
  meter(m, 3475, BATERIA_VENTANA);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // 3440 da 5: crítica, una vez.
  AvisoBateria critica = AvisoBateria::Ninguno;
  veces = 0;
  for (uint32_t k = 0; k < BATERIA_VENTANA; k++) {
    m.nueva_lectura(3440);
    const AvisoBateria a = m.tomar_aviso();
    if (a != AvisoBateria::Ninguno) {
      critica = a;
      veces++;
    }
  }
  COMPROBAR(critica == AvisoBateria::Critica);
  COMPROBAR(veces == 1);
  COMPROBAR(e.porcentaje == 5);
  COMPROBAR(e.baja);
  COMPROBAR(e.critica);
  meter(m, 3400, BATERIA_VENTANA);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

// Al arrancar con la batería ya baja (no crítica), el primer % avisa una vez de Baja
// (paso 36: vibra con él), aunque no haya cruzado el umbral; y no se repite.
static void prueba_primer_valor_bajo() {
  MedidorBateria m;
  uint32_t avisos = 0;
  AvisoBateria ultimo = AvisoBateria::Ninguno;
  for (uint32_t k = 0; k < BATERIA_CONFIRMAR + BATERIA_LECTURAS_MIN + 2 * BATERIA_VENTANA; k++) {
    m.nueva_lectura(3530);   // 14
    const AvisoBateria a = m.tomar_aviso();
    if (a != AvisoBateria::Ninguno) {
      avisos++;
      ultimo = a;
    }
  }
  COMPROBAR(m.estado().porcentaje == 14 && m.estado().baja && !m.estado().critica);
  COMPROBAR(avisos == 1 && ultimo == AvisoBateria::Baja);
}

static void prueba_primer_valor_critico() {
  MedidorBateria m;
  // 3420 da 2: solo el crítico, aunque también esté por debajo del 15.
  meter(m, 3420, BATERIA_CONFIRMAR + BATERIA_LECTURAS_MIN);
  COMPROBAR(m.estado().porcentaje == 2);
  COMPROBAR(m.estado().critica);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Critica);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  meter(m, 3420, BATERIA_VENTANA);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_rearme_por_usb() {
  MedidorBateria m;
  meter(m, 3530, BATERIA_CONFIRMAR + BATERIA_LECTURAS_MIN);
  COMPROBAR(m.estado().baja);
  // Se enchufa antes de tomar el aviso: con USB no hay avisos pendientes.
  meter(m, 4500, 2);
  COMPROBAR(m.estado().usb);
  COMPROBAR(!m.estado().baja);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // Se desenchufa y sigue baja: se avisa otra vez, pero al acabar la gracia.
  meter(m, 4180, BATERIA_SALIR_USB);
  meter(m, 3530, BATERIA_ASENTAR + 3);
  COMPROBAR(m.estado().porcentaje == 14);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);   // en la gracia
  meter(m, 3530, BATERIA_GRACIA_AVISOS - BATERIA_ASENTAR - 3);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Baja);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_rearme_por_subida() {
  MedidorBateria m;
  arrancar_bateria(m, 3530);
  COMPROBAR(m.estado().baja);
  // Sube mucho (se ha cargado sin USB, o se cambió la batería): vuelve a 68.
  meter(m, 3900, BATERIA_VENTANA);
  COMPROBAR(m.estado().porcentaje == 68);
  COMPROBAR(!m.estado().baja);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // Y al volver a bajar, otra vez el aviso.
  meter(m, 3530, BATERIA_VENTANA);
  COMPROBAR(m.estado().porcentaje == 14);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Baja);
}

static void prueba_valor_devuelto() {
  MedidorBateria m;
  arrancar_bateria(m, 3900);
  // Igual: nada que repintar.
  COMPROBAR(!meter(m, 3900, 3));
  // La media pasa a 3901, pero el % sigue en 68: tampoco.
  COMPROBAR(!m.nueva_lectura(3908));
  COMPROBAR(m.estado().media_mv == 3901);
  COMPROBAR(m.estado().porcentaje == 68);
  // Baja el %: sí (3800, que no está a más de BATERIA_SALTO_MV de la media).
  COMPROBAR(m.nueva_lectura(3800));
}

// vaciar_media() (paso 43.0b): la ventana empieza de nuevo y lo demás se conserva.
static void prueba_vaciar_media() {
  MedidorBateria m;
  arrancar_bateria(m, 3990);
  COMPROBAR(m.estado().porcentaje == 88);
  m.vaciar_media();
  // Igual que antes: fuente, %, nivel y la última media.
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(m.estado().conocido);
  COMPROBAR(m.estado().porcentaje == 88);
  COMPROBAR(m.estado().media_mv == 3990);
  // Con menos de BATERIA_LECTURAS_MIN nuevas, el % no se mueve; la media ya es de ellas.
  COMPROBAR(!meter(m, 3900, BATERIA_LECTURAS_MIN - 1));
  COMPROBAR(m.estado().media_mv == 3900);
  COMPROBAR(m.estado().porcentaje == 88);
  // A la tercera, el % de las nuevas solas (sin las 3990 de antes).
  COMPROBAR(m.nueva_lectura(3900));
  COMPROBAR(m.estado().porcentaje == bateria_porcentaje(3900));
  // Vaciar no da avisos ni borra el pendiente: baja al 14 % y se vacía antes de tomarlo.
  MedidorBateria b;
  arrancar_bateria(b, 3600);
  meter(b, 3530, BATERIA_VENTANA);
  b.vaciar_media();
  COMPROBAR(b.tomar_aviso() == AvisoBateria::Baja);
  COMPROBAR(b.tomar_aviso() == AvisoBateria::Ninguno);
  // Vacía la racha: una candidata a USB antes y otra después no lo confirman.
  MedidorBateria u;
  arrancar_bateria(u, 3990);
  u.nueva_lectura(4300);
  u.vaciar_media();
  u.nueva_lectura(4300);
  COMPROBAR(u.fuente() == FuenteBateria::Bateria);
  u.nueva_lectura(4300);
  COMPROBAR(u.fuente() == FuenteBateria::Usb);
  // En USB no cambia nada: sigue en USB.
  u.vaciar_media();
  COMPROBAR(u.fuente() == FuenteBateria::Usb);
  COMPROBAR(u.estado().usb);
}

// Una lectura suelta imposible no entra; una de menos de BATERIA_SALTO_MV, sí.
static void prueba_salto_suelto() {
  MedidorBateria m;
  arrancar_bateria(m, 3990);
  COMPROBAR(!m.nueva_lectura(3990 - BATERIA_SALTO_MV - 1));
  COMPROBAR(m.estado().media_mv == 3990);
  COMPROBAR(m.estado().porcentaje == 88);
  // Dos seguidas tampoco, si la siguiente es normal: la racha vuelve a empezar.
  COMPROBAR(!m.nueva_lectura(3700));
  COMPROBAR(!m.nueva_lectura(3990));
  COMPROBAR(!m.nueva_lectura(3700));
  COMPROBAR(!m.nueva_lectura(3700));
  COMPROBAR(!m.nueva_lectura(3990));
  COMPROBAR(m.estado().media_mv == 3990);
  COMPROBAR(m.estado().porcentaje == 88);
  // Justo BATERIA_SALTO_MV por debajo sí entra.
  m.nueva_lectura(3990 - BATERIA_SALTO_MV);
  COMPROBAR(m.estado().media_mv == (7 * 3990 + 3990 - BATERIA_SALTO_MV + 4) / 8);
  // Y por arriba no hay límite (hasta 4200, que ya apunta a USB).
  MedidorBateria a;
  arrancar_bateria(a, 3800);
  a.nueva_lectura(4150);
  COMPROBAR(a.estado().media_mv == (7 * 3800 + 4150 + 4) / 8);
}

// BATERIA_SALTO_SEGUIDAS imposibles seguidas: es de verdad, la ventana empieza con ellas.
static void prueba_salto_seguidas() {
  MedidorBateria m;
  arrancar_bateria(m, 3990);
  for (uint32_t k = 1; k < BATERIA_SALTO_SEGUIDAS; k++) COMPROBAR(!m.nueva_lectura(3700));
  COMPROBAR(m.estado().media_mv == 3990);
  // La tercera entra, sola en la ventana: la media es ella, pero sin % hasta tener
  // BATERIA_LECTURAS_MIN.
  COMPROBAR(!m.nueva_lectura(3700));
  COMPROBAR(m.estado().media_mv == 3700);
  COMPROBAR(m.estado().porcentaje == 88);
  // Las siguientes se comparan con la media nueva: entran.
  meter(m, 3700, BATERIA_LECTURAS_MIN - 1);
  COMPROBAR(m.estado().porcentaje == bateria_porcentaje(3700));
  COMPROBAR(m.estado().porcentaje == 30);
  // La batería que se vacía de verdad deprisa (una vibración larga, por ejemplo) no
  // salta: baja de poco en poco y siempre entra.
  MedidorBateria d;
  arrancar_bateria(d, 3900);
  for (uint32_t mv = 3900; mv >= 3500; mv -= 20) d.nueva_lectura(mv);
  COMPROBAR(d.estado().porcentaje < bateria_porcentaje(3600));
}

// Tras dejar el USB se tiran las BATERIA_ASENTAR primeras de batería, sean como sean.
static void prueba_asentar() {
  MedidorBateria m;
  meter(m, 4650, 5);
  meter(m, 4150, BATERIA_SALIR_USB);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(!m.nueva_lectura(3359));
  COMPROBAR(!m.nueva_lectura(3557));
  COMPROBAR(m.estado().media_mv == 0);
  meter(m, 4140, BATERIA_LECTURAS_MIN);
  COMPROBAR(m.estado().media_mv == 4140);
  COMPROBAR(m.estado().porcentaje == 100);
  // Una lectura que apunta a USB en medio no cuenta como asiento.
  MedidorBateria u;
  meter(u, 4650, 5);
  meter(u, 4150, BATERIA_SALIR_USB);
  u.nueva_lectura(3359);
  u.nueva_lectura(4300);
  u.nueva_lectura(3557);
  COMPROBAR(u.estado().media_mv == 0);
  // Al arrancar en batería (desde Desconocida) no se tira ninguna.
  MedidorBateria a;
  meter(a, 3900, BATERIA_CONFIRMAR + 1);
  COMPROBAR(a.estado().media_mv == 3900);
}

// Sesión 25 del registro (E2, la placa durmiendo con la pantalla apagada): cada 5 min
// despierta, vacía la media y mete las 8 lecturas de la muestra. Aquí, las medias de sus
// MUESTRA, 8 veces cada una. El % sigue a la batería (en la placa se quedó en 99 durante
// 2 h, de 4156 a 3951 mV: el medidor no recibía lecturas mientras dormía).
static void prueba_sesion_25_dormida() {
  const uint32_t muestras[] = {4156, 4133, 4118, 4086, 4055, 4031, 4008, 3999,
                               4000, 3993, 3980, 3974, 3966, 3985, 3951};
  MedidorBateria m;
  arrancar_bateria(m, 4156);
  COMPROBAR(m.estado().porcentaje == 100);
  uint8_t anterior = 100;
  bool solo_baja = true;
  for (uint32_t mv : muestras) {
    m.vaciar_media();
    meter(m, mv, 8);
    if (m.estado().porcentaje > anterior) solo_baja = false;
    anterior = m.estado().porcentaje;
  }
  COMPROBAR(solo_baja);
  COMPROBAR(m.estado().media_mv == 3951);
  COMPROBAR(m.estado().porcentaje == bateria_porcentaje(3951));
  COMPROBAR(m.estado().porcentaje == 81);   // lo que marcó al despertar, por fin al día
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

// Paso 43.5: con la pantalla apagada, cada minuto vaciar_media() y una ráfaga de
// BATERIA_VENTANA lecturas seguidas (con ruido de ±15 mV y, a veces, la primera baja: el
// ADC recién despierto), y tomar_aviso() una vez tras cada ráfaga. La batería baja de
// 3800 a 3400 mV con algún repunte (+40 mV, el motor que deja de vibrar): el % nunca
// sube, y la baja y la crítica salen una sola vez cada una, en el orden de gravedad.
static uint32_t rafaga(MedidorBateria &m, uint32_t mv, bool primera_baja) {
  m.vaciar_media();
  for (uint32_t k = 0; k < BATERIA_VENTANA; k++) {
    const uint32_t ruido = (k % 2 == 0) ? mv + 15 : mv - 15;
    m.nueva_lectura(primera_baja && k == 0 ? mv - BATERIA_SALTO_MV - 50 : ruido);
  }
  return m.estado().media_mv;
}

static void prueba_rafagas_apagada() {
  MedidorBateria m;
  arrancar_bateria(m, 3800);
  uint8_t anterior = m.estado().porcentaje;
  bool solo_baja = true;
  uint32_t bajas = 0, criticas = 0, otros = 0;
  AvisoBateria primero = AvisoBateria::Ninguno;
  uint32_t n = 0;
  for (uint32_t mv = 3800; mv >= 3400; mv -= 5, n++) {
    // Un repunte de vez en cuando, y una de cada tres con la primera lectura imposible.
    const uint32_t v = (n % 7 == 3) ? mv + 40 : mv;
    rafaga(m, v, n % 3 == 0);
    if (m.estado().porcentaje > anterior) solo_baja = false;
    anterior = m.estado().porcentaje;
    // El % ya calculado tras cada ráfaga: nunca se queda sin él.
    COMPROBAR(m.estado().conocido);
    switch (m.tomar_aviso()) {
      case AvisoBateria::Baja:
        bajas++;
        if (primero == AvisoBateria::Ninguno) primero = AvisoBateria::Baja;
        break;
      case AvisoBateria::Critica:
        criticas++;
        if (primero == AvisoBateria::Ninguno) primero = AvisoBateria::Critica;
        break;
      case AvisoBateria::Ninguno: break;
    }
    // Tomado una vez, no vuelve hasta la próxima ráfaga.
    if (m.tomar_aviso() != AvisoBateria::Ninguno) otros++;
  }
  COMPROBAR(solo_baja);
  COMPROBAR(bajas == 1);
  COMPROBAR(criticas == 1);
  COMPROBAR(otros == 0);
  COMPROBAR(primero == AvisoBateria::Baja);
  COMPROBAR(m.estado().critica);
  // La última ráfaga, sin repunte ni imposible: la media es la de ella sola (ni rastro
  // de las de hace un minuto).
  rafaga(m, 3400, false);
  COMPROBAR(m.estado().media_mv == 3400);
  // Una ráfaga que sube poco (la pantalla apagada sube ~50 mV) tampoco sube el %.
  const uint8_t antes = m.estado().porcentaje;
  rafaga(m, 3450, false);
  COMPROBAR(m.estado().porcentaje <= antes);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

// Sesión 25, al reconectar al puerto flojo: en batería al 88 %, una lectura de 3359 al
// despertar (la última de la muestra; la media de sus 8, 3557) entró en la ventana y el
// % bajó a 80 y a 57. Ahora una o dos sueltas no entran.
static void prueba_sesion_25_reconectar() {
  MedidorBateria m;
  arrancar_bateria(m, 3990);
  COMPROBAR(m.estado().porcentaje == 88);
  COMPROBAR(!m.nueva_lectura(3359));
  COMPROBAR(!m.nueva_lectura(3557));
  COMPROBAR(!m.nueva_lectura(3985));
  COMPROBAR(m.estado().porcentaje == 88);
  // Luego llega el USB (4417, como la muestra siguiente): sin avisos.
  meter(m, 4417, BATERIA_ENTRAR_USB);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // Lo mismo tras dormir: vaciar_media() conserva la media con la que se compara.
  MedidorBateria d;
  arrancar_bateria(d, 3990);
  d.vaciar_media();
  COMPROBAR(!d.nueva_lectura(3359));
  meter(d, 3985, BATERIA_LECTURAS_MIN);
  COMPROBAR(d.estado().media_mv == 3985);
  COMPROBAR(d.estado().porcentaje == bateria_porcentaje(3985));   // 87: sin el 3359
}

// Mete una secuencia de lecturas y toma el aviso tras cada una (como el .ino). Devuelve
// cuántos avisos ha habido; en ultimo, el último, y en en, tras qué lectura (1..n).
static uint32_t meter_avisos(MedidorBateria &m, const uint32_t *mv, uint32_t n,
                             AvisoBateria *ultimo = nullptr, uint32_t *en = nullptr) {
  uint32_t avisos = 0;
  for (uint32_t k = 0; k < n; k++) {
    m.nueva_lectura(mv[k]);
    const AvisoBateria a = m.tomar_aviso();
    if (a != AvisoBateria::Ninguno) {
      avisos++;
      if (ultimo) *ultimo = a;
      if (en) *en = k + 1;
    }
  }
  return avisos;
}

// Lo mismo con una lectura repetida.
static uint32_t meter_avisos(MedidorBateria &m, uint32_t mv, uint32_t veces,
                             AvisoBateria *ultimo = nullptr, uint32_t *en = nullptr) {
  uint32_t avisos = 0;
  for (uint32_t k = 0; k < veces; k++) {
    uint32_t una_en = 0;
    avisos += meter_avisos(m, &mv, 1, ultimo, &una_en);
    if (una_en && en) *en = k + 1;
  }
  return avisos;
}

// Las que siguen son secuencias del registro de la placa (FFat, lecturas cada 2 s).

static void prueba_corte_breve_cargando() {
  // Sesión 9: cargando con el cargador, el USB se va 1 o 2 lecturas (3195, la batería
  // casi vacía). Ni cambia la fuente ni avisa.
  for (uint32_t cortes = 1; cortes <= 2; cortes++) {
    MedidorBateria m;
    uint32_t avisos = meter_avisos(m, 4650, 20);
    COMPROBAR(m.fuente() == FuenteBateria::Usb);
    avisos += meter_avisos(m, 3195, cortes);
    COMPROBAR(m.fuente() == FuenteBateria::Usb);
    avisos += meter_avisos(m, 4650, 20);
    COMPROBAR(m.fuente() == FuenteBateria::Usb);
    COMPROBAR(m.estado().usb);
    COMPROBAR(avisos == 0);
  }
}

static void prueba_corte_largo_cargando() {
  // Un corte de ~10 s (5 lecturas): pasa a batería, pero la gracia retiene el aviso y el
  // USB vuelve con 2 lecturas altas, que lo borran. Nunca se avisa.
  MedidorBateria m;
  uint32_t avisos = meter_avisos(m, 4650, 20);
  avisos += meter_avisos(m, 3195, 5);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  avisos += meter_avisos(m, 4650, 1);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  avisos += meter_avisos(m, 4650, 1);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  avisos += meter_avisos(m, 4650, 40);
  COMPROBAR(avisos == 0);
  // Y con un corte de ~16 s (8 lecturas, ya con un % crítico), lo mismo.
  avisos += meter_avisos(m, 3195, 8);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(m.estado().critica);
  avisos += meter_avisos(m, 4650, 40);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(avisos == 0);
}

static void prueba_puerto_flojo_arranque() {
  // El puerto USB flojo del portátil: lee 4207–4520, con alguna baja suelta.
  const uint32_t mv[] = {4360, 4356, 4289, 4235, 4368, 4355,
                         4207, 4366, 4297, 4190, 4350, 4340};
  MedidorBateria m;
  m.nueva_lectura(mv[0]);
  m.nueva_lectura(mv[1]);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  bool siempre_usb = true;
  for (uint32_t k = 2; k < sizeof(mv) / sizeof(mv[0]); k++) {
    m.nueva_lectura(mv[k]);
    if (m.fuente() != FuenteBateria::Usb) siempre_usb = false;
  }
  COMPROBAR(siempre_usb);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_enchufar_puerto_flojo() {
  // En batería al ~88 % (con la pantalla apagada lee 4129), se enchufa al puerto flojo.
  MedidorBateria m;
  arrancar_bateria(m, 3990);
  COMPROBAR(m.estado().porcentaje == 88);
  COMPROBAR(!m.nueva_lectura(4129));
  COMPROBAR(!m.nueva_lectura(4233));
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(m.nueva_lectura(4208));
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(m.estado().usb);
  const uint32_t resto[] = {4366, 4297, 4190, 4350, 4340};
  for (uint32_t mv : resto) m.nueva_lectura(mv);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_desenchufar() {
  // Llena, se desenchufa de verdad: batería en la 3.ª lectura baja y 100 % en cuanto
  // hay BATERIA_LECTURAS_MIN en la ventana, tras las BATERIA_ASENTAR que se tiran.
  MedidorBateria m;
  meter(m, 4650, 10);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4139);
  m.nueva_lectura(4126);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4145);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(!m.estado().conocido);
  COMPROBAR(!meter(m, 4140, BATERIA_ASENTAR));
  m.nueva_lectura(4143);
  m.nueva_lectura(4130);
  COMPROBAR(!m.estado().conocido);
  COMPROBAR(m.nueva_lectura(4141));
  COMPROBAR(m.estado().conocido);
  COMPROBAR(m.estado().porcentaje == 100);
  const uint32_t resto[] = {4128, 4135, 4140, 4131};
  COMPROBAR(meter_avisos(m, resto, 4) == 0);
  COMPROBAR(m.estado().porcentaje == 100);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
}

static void prueba_desenchufada_vacia() {
  // Se desenchufa con la batería vacía: un solo aviso crítico, al acabar la gracia
  // (BATERIA_GRACIA_AVISOS lecturas después de la que confirma la batería).
  MedidorBateria m;
  meter(m, 4650, 10);
  AvisoBateria aviso = AvisoBateria::Ninguno;
  uint32_t en = 0;
  COMPROBAR(meter_avisos(m, 3190, 50, &aviso, &en) == 1);
  COMPROBAR(aviso == AvisoBateria::Critica);
  COMPROBAR(en == BATERIA_SALIR_USB + BATERIA_GRACIA_AVISOS);
  COMPROBAR(m.estado().critica);
}

static void prueba_arranque_critico_sin_gracia() {
  // Al arrancar no hay gracia: el aviso sale con el primer %.
  MedidorBateria m;
  AvisoBateria aviso = AvisoBateria::Ninguno;
  uint32_t en = 0;
  COMPROBAR(meter_avisos(m, 3420, 20, &aviso, &en) == 1);
  COMPROBAR(aviso == AvisoBateria::Critica);
  COMPROBAR(en == BATERIA_CONFIRMAR + BATERIA_LECTURAS_MIN);
}

static void prueba_gracia_y_subida() {
  // Desenchufada baja (14 %): el aviso queda retenido en la gracia. Si antes de acabar
  // sube por encima del 15 % (otra batería, o se ha cargado), ya no sale.
  MedidorBateria m;
  meter(m, 4650, 10);
  uint32_t avisos =
      meter_avisos(m, 3530, BATERIA_SALIR_USB + BATERIA_ASENTAR + BATERIA_LECTURAS_MIN);
  COMPROBAR(m.estado().porcentaje == 14);
  avisos += meter_avisos(m, 3900, BATERIA_VENTANA);
  COMPROBAR(m.estado().porcentaje == 68);
  avisos += meter_avisos(m, 3900, BATERIA_GRACIA_AVISOS);
  COMPROBAR(avisos == 0);
}

// Las que siguen llevan usb_datos (hw/usb: hay un ordenador al otro lado). Las
// secuencias son las MUESTRA del registro, que salen cada 10 s, usadas como lecturas
// seguidas (en la placa son cada 2 s): sin las de en medio, las bajas y subidas se
// juntan más, así que es más duro que la realidad.

// Mete una secuencia con o sin datos, tomando el aviso tras cada lectura. Devuelve
// cuántos avisos ha habido; en siempre_usb, si tras cada lectura era USB y sin %.
static uint32_t meter_datos(MedidorBateria &m, const uint32_t *mv, uint32_t n,
                            bool datos, bool *siempre_usb = nullptr) {
  uint32_t avisos = 0;
  for (uint32_t k = 0; k < n; k++) {
    m.nueva_lectura(mv[k], datos);
    if (m.tomar_aviso() != AvisoBateria::Ninguno) avisos++;
    const bool usb = m.fuente() == FuenteBateria::Usb && m.estado().usb;
    if (siempre_usb && !usb) *siempre_usb = false;
  }
  return avisos;
}

// Lo mismo con una lectura repetida.
static uint32_t meter_datos(MedidorBateria &m, uint32_t mv, uint32_t veces, bool datos,
                            bool *siempre_usb = nullptr) {
  uint32_t avisos = 0;
  for (uint32_t k = 0; k < veces; k++) {
    avisos += meter_datos(m, &mv, 1, datos, siempre_usb);
  }
  return avisos;
}

static void prueba_datos_arranque() {
  // Con datos, USB desde la primera lectura, aunque baje de 4200.
  MedidorBateria m;
  COMPROBAR(m.nueva_lectura(4103, true));
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  COMPROBAR(m.estado().usb);
  COMPROBAR(m.estado().conocido);
}

// Sesión 13: el portátil, con el puerto flojo, toda la sesión.
static const uint32_t s_sesion_13[] = {
    4274, 4103, 4212, 4224, 4213, 4209, 4152, 4222, 4232, 4233, 4251, 4244,
    4245, 4263, 4248, 4265, 4270, 4188, 4271, 4264, 4277, 4208, 4094, 4179,
    4258, 4260, 4267, 4265, 4315, 4128, 4111, 4298, 4287, 4305, 4155, 4208,
    4308, 4325, 4382, 4131, 4183, 4260, 4277, 4119, 4295, 4293, 4140, 4133,
};
constexpr uint32_t s_sesion_13_n = sizeof(s_sesion_13) / sizeof(s_sesion_13[0]);

static void prueba_datos_sesion_13() {
  // Con datos todo el rato: siempre USB, nunca un %, ningún aviso.
  MedidorBateria m;
  bool siempre_usb = true;
  COMPROBAR(meter_datos(m, s_sesion_13, s_sesion_13_n, true, &siempre_usb) == 0);
  COMPROBAR(siempre_usb);
  COMPROBAR(m.estado().usb);
  COMPROBAR(m.estado().media_mv == 0);   // ninguna ha entrado en la ventana
  // La misma sin datos (cargador o USB-C girado) solo tiene la tensión: no es USB desde
  // la primera. Limitación conocida: con el USB-C girado no llegan los SOF.
  MedidorBateria sin;
  bool sin_siempre_usb = true;
  meter_datos(sin, s_sesion_13, s_sesion_13_n, false, &sin_siempre_usb);
  COMPROBAR(!sin_siempre_usb);
}

static void prueba_datos_sesion_11() {
  // Sesión 11: en batería (4020) y se enchufa al portátil: USB desde la primera lectura
  // con datos, aunque varias bajen de 4200; sin avisos.
  const uint32_t mv[] = {4171, 4164, 4159, 4109, 4173, 4197, 4210, 4204, 4132,
                         4184, 4188, 4182, 4183, 4168, 4153, 4227, 4231};
  MedidorBateria m;
  arrancar_bateria(m, 4020);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  bool siempre_usb = true;
  COMPROBAR(meter_datos(m, mv, sizeof(mv) / sizeof(mv[0]), true, &siempre_usb) == 0);
  COMPROBAR(siempre_usb);
}

static void prueba_datos_desenchufar() {
  // Con datos a 4250 y se desenchufa: sin datos, sale del USB como siempre, a la 3.ª.
  MedidorBateria m;
  meter_datos(m, 4250, 5, true);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4139, false);
  m.nueva_lectura(4126, false);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4145, false);
  COMPROBAR(m.fuente() == FuenteBateria::Bateria);
  COMPROBAR(m.tomar_aviso() == AvisoBateria::Ninguno);
  // Desenchufada vacía: el aviso crítico se retiene la gracia, como sin datos.
  MedidorBateria v;
  meter_datos(v, 4250, 5, true);
  AvisoBateria aviso = AvisoBateria::Ninguno;
  uint32_t en = 0;
  COMPROBAR(meter_avisos(v, 3190, 50, &aviso, &en) == 1);
  COMPROBAR(aviso == AvisoBateria::Critica);
  COMPROBAR(en == BATERIA_SALIR_USB + BATERIA_GRACIA_AVISOS);
}

static void prueba_datos_parpadeo() {
  // Los SOF parpadean: una lectura sin datos a 4150 entre dos con datos no saca del USB,
  // y la racha para salir vuelve a empezar.
  MedidorBateria m;
  meter_datos(m, 4150, 5, true);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4150, false);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4150, true);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
  m.nueva_lectura(4150, false);
  m.nueva_lectura(4150, false);
  m.nueva_lectura(4150, true);
  m.nueva_lectura(4150, false);
  m.nueva_lectura(4150, false);
  COMPROBAR(m.fuente() == FuenteBateria::Usb);
}

static void prueba_datos_sin_datos_alta() {
  // Sin datos pero con la tensión de USB (un cargador tras el portátil): sigue en USB.
  MedidorBateria m;
  meter_datos(m, 4250, 5, true);
  bool siempre_usb = true;
  COMPROBAR(meter_datos(m, 4300, 20, false, &siempre_usb) == 0);
  COMPROBAR(siempre_usb);
}

static void prueba_datos_bateria_vacia() {
  // Sesión 7: cargando una batería vacía desde el portátil (3485–4058): con datos es USB
  // todo el rato y no hay ningún aviso.
  MedidorBateria m;
  bool siempre_usb = true;
  uint32_t avisos = 0;
  for (uint32_t mv = 3485; mv <= 4058; mv += 7) {
    avisos += meter_datos(m, mv, 1, true, &siempre_usb);
  }
  COMPROBAR(avisos == 0);
  COMPROBAR(siempre_usb);
  // En batería crítica, con el aviso retenido en la gracia tras dejar el USB: una
  // lectura con datos vuelve a USB y lo borra.
  MedidorBateria c;
  meter(c, 4650, 10);
  COMPROBAR(meter_avisos(c, 3190, BATERIA_SALIR_USB + BATERIA_ASENTAR + BATERIA_LECTURAS_MIN) ==
            0);
  COMPROBAR(c.estado().critica);
  COMPROBAR(c.nueva_lectura(3190, true));
  COMPROBAR(c.fuente() == FuenteBateria::Usb);
  COMPROBAR(meter_datos(c, 3190, BATERIA_GRACIA_AVISOS + 10, true) == 0);
}

static void prueba_nombres() {
  COMPROBAR(std::strcmp(fuente_bateria_nombre(FuenteBateria::Desconocida), "?") == 0);
  COMPROBAR(std::strcmp(fuente_bateria_nombre(FuenteBateria::Usb), "USB") == 0);
  COMPROBAR(std::strcmp(fuente_bateria_nombre(FuenteBateria::Bateria), "BAT") == 0);
  COMPROBAR(std::strcmp(aviso_bateria_nombre(AvisoBateria::Ninguno), "NINGUNO") == 0);
  COMPROBAR(std::strcmp(aviso_bateria_nombre(AvisoBateria::Baja), "BAJA") == 0);
  COMPROBAR(std::strcmp(aviso_bateria_nombre(AvisoBateria::Critica), "CRITICA") == 0);
}

int main() {
  prueba_constantes();
  prueba_porcentaje();
  prueba_nivel();
  prueba_estado_inicial();
  prueba_arranque_bateria();
  prueba_arranque_usb();
  prueba_umbral();
  prueba_ruido_usb();
  prueba_usb_a_bateria_sin_mezcla();
  prueba_pico_en_bateria();
  prueba_solo_baja();
  prueba_subida_pequena();
  prueba_subida_grande();
  prueba_pantalla_apagada();
  prueba_carga();
  prueba_avisos();
  prueba_primer_valor_bajo();
  prueba_primer_valor_critico();
  prueba_rearme_por_usb();
  prueba_rearme_por_subida();
  prueba_valor_devuelto();
  prueba_corte_breve_cargando();
  prueba_corte_largo_cargando();
  prueba_puerto_flojo_arranque();
  prueba_enchufar_puerto_flojo();
  prueba_desenchufar();
  prueba_desenchufada_vacia();
  prueba_arranque_critico_sin_gracia();
  prueba_gracia_y_subida();
  prueba_datos_arranque();
  prueba_datos_sesion_13();
  prueba_datos_sesion_11();
  prueba_datos_desenchufar();
  prueba_datos_parpadeo();
  prueba_datos_sin_datos_alta();
  prueba_datos_bateria_vacia();
  prueba_vaciar_media();
  prueba_salto_suelto();
  prueba_salto_seguidas();
  prueba_asentar();
  prueba_sesion_25_dormida();
  prueba_sesion_25_reconectar();
  prueba_rafagas_apagada();
  prueba_nombres();

  return comprobar_resumen("prueba_bateria");
}
