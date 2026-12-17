// pila_loop.cpp — El tamaño de la pila de loopTask (la tarea de setup() y loop()), igual en todas
// las placas: 12 KB en vez de los 8 de serie del core. Con 8 quedaban 388 bytes libres en lo más
// hondo del arranque (leer el juego activo y el catálogo, recursivo; lo dice el log «pila de loop»)
// y 160 bytes más en setup() la desbordaron (plan_placa_p4, P2). Va en la RAM interna.
// Aquí y no en el .ino: allí, la macro (que define una función) rompe los prototipos que genera
// Arduino.

#include <Arduino.h>

SET_LOOP_TASK_STACK_SIZE(12 * 1024);
