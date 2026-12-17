// gestor_pantallas.cpp — Qué pantalla se ve y qué hace en ella cada Entrada, sin LVGL.
//
// Tabla de este paso (lo que no aparece no hace nada). Paso 53: en las páginas con un
// valor que se gira (FORMATO, CONTADORES, COLORES Jn y DISPOSITIVO) tocar no hace nada ni
// vibra: tocar es "adelante" y ahí no hay adelante; se sale solo manteniendo pulsado.
// "Carrusel" es la rueda o deslizar arriba/abajo: mueve la selección, con Clic, y en las
// puntas se queda quieto con Doble (el tope). Hasta el paso 53.4 los menús daban la vuelta
// y solo la pausa y el fin tenían tope (paso 36: sus opciones hacen cosas muy distintas,
// y dar la vuelta sin querer dejaría elegida la de la otra punta); desde el 53.4 todos lo
// tienen (decisión D2): el Doble dice sin mirar "estás en la primera" o "en la última",
// y la vuelta, en la mesa, se tomaba por un fallo. Los valores y la rejilla de la partida
// también tienen tope: son magnitudes y bordes, no listas. La única vuelta que queda es
// la de la paleta de COLOR de cada jugador (un valor, con la rueda: config_color_sumar).
// (Mapa 3, paso 26: NUEVA PARTIDA empieza sin preguntar y la partida avisa cuando acaba,
// con FinPartida. Paso 36: DESCARTAR tampoco pregunta.)
//
//   Pantalla        Entrada                    Qué hace                          Vibra
//   MenuPrincipal   Carrusel                   mueve la selección                Clic; Doble en el tope
//                   Toque en CONTINUAR         vuelve a la partida, en J1 VIDAS  Clic
//                   Toque en NUEVA PARTIDA     abre sus páginas (NuevaPartida,   Clic
//                                              paso 82.2), en la primera, con la
//                                              config de FORMATO en edición; si
//                                              no tiene ninguna (sin modos ni
//                                              número de jugadores que elegir,
//                                              paso 84.4), empieza la partida    Doble
//                   Toque en las demás         entra en ellas                    Clic
//                   PulsacionLarga             mueve la selección a NUEVA        Clic; nada si ya está
//                                              PARTIDA, sin empezarla
//   Partida         Rueda                      suma al contador de la celda      Clic; Doble en
//                                              si la partida acaba (uno en pie   tope, letal o
//                                              o ninguno, o alguno en la meta):  meta
//                                              empieza (o reinicia) la espera
//                                              del fin (fin_pendiente); si
//                                              vuelve a seguir, la quita
//                                              (fin_cancelado); y lo suma al
//                                              cambio acumulado (cambio(),
//                                              cambio_acumulado; y el de su
//                                              efecto, cambio_efecto(), paso
//                                              54), que olvida cualquier otra
//                                              entrada
//                   Deslizar                   nada (hasta el paso 72 movía la   -
//                                              rejilla en UNO; paso 73, sin UNO)
//                   Toque en el botón (el      abre el menú radial (Radial), con Clic
//                   centro de la mesa o el de  la marca en el contador de la fila
//                   abajo, paso 57)            (con la espera del fin, nada)     -
//                   PulsacionLarga             abre la pausa (en SEGUIR)         Doble
//                                              (con la espera del fin, nada)     -
//                   Arrastre (paso 58: solo    del sector de un jugador al de    Clic al
//                   en FRENTE, MESA o DOS Y    otro que sigue en pie: fija la    engancharse a un
//                   DOS, en una fila de un     pareja (víctima, el de destino;   candidato; Doble
//                   contador por rival; paso   rival, el de origen), en el       al fijarla
//                   68: también atribuible, y  mismo contador (elegir_pareja; en
//                   68.a: en LISTA, de fila a  uno atribuible, elegir_victima)
//                   fila, solo atribuible, y
//                   en FOCO, paso 69.6, entre
//                   tarjetas y franja: el
//                   origen sube arriba y ataca
//                   al destino, también en uno
//                   por rival, paso 69.7; en
//                   uno sin atacante, IMPUESTO,
//                   no hay arrastre; el
//                   táctil como en el paso 57) soltar en el propio, el centro,   -
//                                              una raya, fuera, en un
//                                              eliminado o en la misma pareja:
//                                              nada; empezar en el centro (no
//                                              abre el radial), en una raya o
//                                              en un eliminado: nada (en FOCO,
//                                              soltar en el propio antes de
//                                              PULSACION_UMBRAL_MS es un toque,
//                                              D10, también en uno por rival)
//                   Toque en la mesa (FRENTE,  elige al jugador de ese sector    Clic
//                   MESA o LISTA, fila VIDAS)  (o fila), en la misma fila
//                   en otro jugador            (ui/mesa: partida_jugador_en)
//                   Toque en una tarjeta       sube arriba (sin víctima), en la  Clic
//                   (FOCO, paso 69.6, en       misma fila; en uno por rival (paso
//                   cualquier fila)            69.7), sube y ataca a la misma
//                                              víctima (si era ella, a la primera
//                                              en pie que no es él)
//                   Toque en la franja (FOCO,  suelta la víctima: la rueda vuelve Clic
//                   con víctima elegida)       al de arriba, sin atacante; en uno
//                                              por rival, nada (siempre hay una)
//                   Toque en la cabecera       con un solo rival en pie (paso    Clic
//                   (LISTA, paso 69.4, en un   69.4; en el 69.3, con 2 jugadores)
//                   contador atribuible:       alterna el rival y NADIE (sin
//                   mesa_lista_cabecera_en)    selector); con dos o más, abre el
//                                              selector (Selector), que vuelve a
//                                              la partida
//                   Toque en otra fila (LISTA, la nueva víctima, conservando al  Clic
//                   paso 69.4, en uno          atacante (elegir_victima); la del
//                   atribuible con atacante    atacante (o sin uno elegido),
//                   elegido)                   como cualquier otra: la elige
//                   Toque en una fila (LISTA,  la elige de víctima, con el mismo Clic
//                   paso 69.5, en uno por      atacante (elegir_pareja): las
//                   rival: las víctimas de     filas son las víctimas de quien
//                   quien ataca)               ataca
//                   Toque en la cabecera       con tres o más en pie, el         Clic
//                   (LISTA, paso 69.5, en uno  selector sin NADIE (cualquiera en
//                   por rival: la píldora de   pie, también la víctima: entonces
//                   quien ataca)               la víctima pasa a ser la primera
//                                              en pie que no es él); con menos,
//                                              la pareja al revés
//                   Toque en la víctima ya     NADIE para el siguiente grupo     Clic
//                   elegida (FRENTE, MESA,     (quitar_atacante, paso 68); con
//                   DOS Y DOS o LISTA, en uno  NADIE puesto, lo deducido
//                   atribuible)
//                   Toque en el elegido (en    nada                              -
//                   los demás contadores), en
//                   el rival ya elegido, en
//                   el centro, en una raya
//                   (o entre dos filas),
//                   entre la franja y las
//                   tarjetas (FOCO),
//                   fuera del cristal, en
//                   VENENO o COMANDANTE
//                   (FRENTE, MESA o LISTA), o
//                   con la espera del fin
//   (confirmar_fin, al acabar la espera)       FinPartida, en RESULTADO, y       Larga
//                                              bloqueado (fin_bloqueado)
//   Radial          Rueda / toque en una       mueve la marca (con vuelta: sin   Clic
//   (paso 57)       opción                     tope); en la marcada, nada
//                   Toque en el centro         la marcada: un contador, a su     Clic
//                                              fila y a la partida (uno por
//                                              rival, paso 69.5, en LISTA
//                                              en el turno de la víctima:
//                                              pareja_del_turno; en FOCO, paso
//                                              69.6, foco_ajustar);
//                                              DADO, el                          Clic
//                                              dado (mantener vuelve a la
//                                              partida); AL AZAR, QUIÉN EMPIEZA  Clic
//                                              con los que siguen (confirmar
//                                              vuelve a la partida); MENÚ, la    Doble
//                                              pausa, como mantener en ella;
//                                              PASAR (paso 59, con TURNOS), el   Doble
//                                              turno al siguiente en pie, a sus
//                                              VIDAS (sin nadie: nada); SCROLLS  Clic
//                                              (paso 80), su lista (mantener en
//                                              ella vuelve a la partida)
//                   PulsacionLarga             vuelve a la partida, igual        Clic
//                   Deslizar                   nada                              -
//   Selector        Toque en NADIE             el siguiente grupo es de nadie    Clic
//   (paso 69.3,                                (quitar_atacante) y a la partida
//   ¿QUIÉN ATACA?)  Toque en un jugador        lo elige (elegir_atacante; el     Clic
//                                              deducido también: elegido, D7) y
//                                              a la partida
//                   Toque en un jugador (paso  ataca a la misma víctima          Clic
//                   69.5, sin NADIE: LISTA·    (elegir_pareja); si es la
//                   COMANDANTE)                víctima, ataca a la primera en
//                                              pie que no es él; el de ahora,
//                                              nada (y a la partida)
//                   PulsacionLarga             vuelve a la partida, sin cambiar  Clic
//                                              nada
//                   Toque fuera, Rueda,        nada (la rueda tampoco vibra: no  -
//                   Deslizar, Arrastre         cambia lo que hay bajo el velo)
//   Pausa           Carrusel                   mueve la selección                Clic; Doble en el tope
//                   Toque en SEGUIR            vuelve a la partida, igual        Clic
//                   Toque en HISTORIAL (paso   HISTORIAL, en la de arriba        Clic
//                   60; también en el fin)
//                   Toque en CONTADORES (paso  entra en Contadores con una copia    Clic
//                   72.6, si el juego tiene    de los activables de la partida
//                   activables)
//                   Toque en REINICIAR         la reinicia, en J1 VIDAS          Doble
//                                              (con TURNOS, a la ruleta, paso 59)
//                   Toque en TURNO ATRÁS (paso deshace el último PASAR, a las    Clic
//                   59: con TURNOS y algo que  VIDAS del que vuelve, y (paso 60)
//                   deshacer; la segunda)      los cambios desde ese PASAR
//                   Toque en SALIR AL MENÚ     menú principal, en CONTINUAR      Clic
//                   Toque en DESCARTAR         borra la partida (sin partida en  Doble
//                                              curso) y va al menú principal,
//                                              en NUEVA PARTIDA
//                   PulsacionLarga             como SEGUIR                       Clic
//   FinPartida      Cualquiera, bloqueado      nada (los FIN_BLOQUEO_MS tras     -
//                                              llegar, hasta desbloquear_fin())
//                   Carrusel                   mueve la selección                Clic; Doble en el tope
//                   Toque en RESULTADO         como TERMINAR                     Clic
//                   Toque en REINICIAR         la reinicia, en J1 VIDAS          Doble
//                   Toque en TERMINAR          borra la partida (sin partida en  Clic
//                                              curso) y va al menú principal,
//                                              en NUEVA PARTIDA
//                   Toque en CORREGIR /        vuelve a la partida, en la misma  Clic
//                   PulsacionLarga (en         celda, para arreglar un error
//                   cualquiera, paso 53.3)     (mantener es atrás: nunca borra)
//   Formato         Deslizar arriba/abajo      cambia de página (JUEGO vuelve    Clic; Doble en el tope
//                                              al activo)
//                   Rueda                      cambia el ajuste (config_sumar)   Clic; Doble en el tope
//                                              (en COLORES, nada); en JUEGO,
//                                              elige otro de los que valen
//                   Toque en JUEGO con otro    la pregunta (Pregunta): CAMBIAR,  Clic
//                   elegido                    BORRAR y VOLVER, en CAMBIAR
//                   Toque en JUEGO con el      la pregunta: BORRAR y VOLVER (sin Clic
//                   activo elegido (con dos    CAMBIAR: ya es el activo), en
//                   o más)                     BORRAR
//                   Toque en JUEGO (con uno    nada (no se borra el último)      Doble
//                   solo)
//                   Toque en CONTADORES        entra en Contadores, en el primero Clic
//                   Toque en COLORES           entra en Colores, en J1           Clic
//                   PulsacionLarga (también    guarda la config si ha cambiado   Clic
//                   en JUEGO: nunca borra)     y vuelve al menú, en FORMATO
//                   Toque en las demás (con    nada (paso 53: se sale            -
//                   valor)                     manteniendo)
//   NuevaPartida    (sus páginas: MODO si el juego trae modos y JUGADORES si se elige cuántos
//   (paso 82.2;     juegan)
//   84.4)           Deslizar                   nada (paso 84.4: se avanza        -
//                                              tocando)
//                   Rueda                      cambia el valor (config_sumar,    Clic; Doble en el tope
//                                              como en FORMATO)
//                   Toque (TOCA: SIGUIENTE)    pasa a la siguiente página        Clic
//                   Toque en la última (TOCA:  guarda la config si ha cambiado y Doble
//                   EMPEZAR)                   empieza una nueva con ella, en J1
//                                              VIDAS (si había otra a medias, la
//                                              sustituye; con TURNOS, la ruleta)
//                   PulsacionLarga             guarda la config si ha cambiado y Clic
//                                              vuelve al menú, en NUEVA PARTIDA
//   Contadores      Deslizar arriba/abajo      cambia de contador                Clic; Doble en el tope
//                   Rueda                      cambia su ajuste (config_sumar)   Clic; Doble en el tope
//                   PulsacionLarga (desde la   aplica los activables (cierra el  Clic
//                   pausa, paso 72.6)          cambio, apunta lo que se apaga) y
//                                              vuelve a la pausa, en CONTADORES
//                   PulsacionLarga             vuelve a FORMATO, en CONTADORES,  Clic
//                                              sin guardar (se guarda al salir
//                                              de FORMATO)
//                   Toque                      nada (paso 53)                    -
//   Colores         Deslizar arriba/abajo      cambia de jugador (J1..Jn)        Clic; Doble en el tope
//                   Rueda                      cambia su color, saltándose los   Clic (da la vuelta:
//                                              de los otros que juegan           es la paleta, un
//                                              (config_color_sumar)              valor, no un menú)
//                   PulsacionLarga             vuelve a FORMATO, en COLORES,     Clic
//                                              sin guardar (se guarda al salir
//                                              de FORMATO)
//                   Toque                      nada (paso 53)                    -
//   Dispositivo     Deslizar arriba/abajo      cambia de página                  Clic; Doble en el tope
//                   Rueda                      cambia el ajuste (ajustes_sumar); Clic; Doble en el tope
//                                              en BRILLO, si cambia,         (en VERSIÓN, nada:
//                                              luz_cambiada (no en ATENUAR,   no es un ajuste)
//                                              APAGAR, BATERÍA ni IDIOMA); en
//                                              BLUETOOTH, si cambia, bluetooth_cambiado
//                   PulsacionLarga             menú principal, en DISPOSITIVO    Clic
//                                              (guarda los ajustes si cambian)
//                   Toque                      nada (paso 53)                    -
//   Herramientas    Carrusel                   mueve la selección (DADO, MONEDA, Clic; Doble en el tope
//                                              QUIÉN EMPIEZA, SCROLLS)
//                   Toque                      entra en Dado o Moneda, sin       Clic
//                                              tiradas (con el dado de la otra
//                                              vez)
//                   Toque en SCROLLS           la lista, en el primero (con 1    Clic
//                                              copia); sin scrolls, nada         Doble
//                   PulsacionLarga             menú principal, en HERRAMIENTAS   Clic
//   Dado            Carrusel                   cambia de dado (D4..D20) y borra  Clic; Doble en el tope
//                                              el resultado y el anterior
//                   Toque                      tira: el resultado pasa a         Ninguna (*)
//                                              anterior (si ya se ha visto) y
//                                              sale otro (tirada)
//                   PulsacionLarga             Herramientas, en DADO             Clic
//   Moneda          Toque                      lanza, como el dado (tirada)      Ninguna (*)
//                   PulsacionLarga             Herramientas, en MONEDA           Clic
//   Sorteo          Toque en el centro         antes de sortear: sortea (sorteo;  Ninguna (*)
//   (QUIÉN EMPIEZA,                            nada girando). Ya sorteado: con
//    paso 56; fichas                           TURNOS confirma y empieza (T1);
//    en el aro, 74.6)                          si no, vuelve a sortear
//                   Toque en una ficha         antes de sortear: la propone; la  Clic; Doble
//                                              propuesta: confirma (a mano). Con
//                                              el resultado dado (sorteado o
//                                              confirmado) o girando, nada
//                   Rueda                      antes de sortear: propone al      Clic; Doble en el tope
//                                              siguiente o anterior (tope en J1
//                                              y Jn). Con el resultado dado,
//                                              nada (Doble); girando, nada
//                   Deslizar                   nada                              -
//                   PulsacionLarga             Herramientas, en QUIÉN EMPIEZA    Clic
//                                              (desde el menú radial, la partida;
//                                              con TURNOS, empieza el propuesto)
//   Recibido        Toque / PulsacionLarga     vuelve a la pantalla de antes     Clic
//                                              (la excepción del paso 53: se
//                                              cierra también al tocar)
//                   Rueda / Deslizar           nada                              -
//   (mostrar_recibido, al llegar un juego)     Recibido, desde cualquiera        Clic
//   (cerrar_recibido, tras RECIBIDO_MS)        vuelve a la pantalla de antes     -
//   Conectar        Toque                      acepta el enlace de Bluetooth     Clic
//   (paso 77)                                  (ble_respuesta Aceptar) y vuelve
//                                              a la pantalla de antes
//                   PulsacionLarga             lo rechaza (Rechazar) y vuelve    Clic
//                   Rueda / Deslizar           nada                              -
//   (mostrar_conectar, al enlazarse un ordenador)  Conectar, desde cualquiera    Doble
//   (cerrar_conectar, plazo o desenlace)       vuelve a la pantalla de antes     -
//   Pregunta        Carrusel                   CAMBIAR, BORRAR o VOLVER (con     Clic; Doble en el tope
//                                              tope)
//                   Toque en VOLVER /          vuelve a FORMATO › JUEGO, igual   Clic
//                   PulsacionLarga
//                   Toque en CAMBIAR           cambiar_juego (el .ino reinicia)  Doble
//                   Toque en BORRAR            la confirmación (Confirmacion),   Clic
//                                              en NO; aún no borra
//   Confirmacion    Carrusel                   NO o SÍ (con tope)                Clic; Doble en el tope
//                   Toque en NO /              vuelve a FORMATO › JUEGO, con el  Clic
//                   PulsacionLarga             mismo juego elegido
//                   Toque en SÍ                borrar_juego; si no es el activo, Doble
//                                              vuelve a FORMATO › JUEGO (si lo
//                                              es, el .ino reinicia con otro)
//   (cancelar_pregunta, si el .ino no puede)   de Pregunta, Confirmacion o       -
//                                              Cambiando, a FORMATO › JUEGO
//   (mostrar_cambiando, el .ino va a           de Pregunta o Confirmacion, a     -
//   reiniciar tras CAMBIAR o SÍ con el activo) Cambiando: CAMBIANDO y el nombre
//                                              del siguiente, con el tramo que
//                                              gira
//   Cambiando       Cualquiera                 nada (se va a reiniciar)          -
//   Scrolls         Carrusel                   cambia de scroll (con tope)       Clic; Doble en el tope
//   (la lista)      Toque                      abre el elegido: sus copias, en 1 Clic
//                   PulsacionLarga             Herramientas, en SCROLLS (desde   Clic
//                                              el radial, paso 80: la partida)
//   Scrolls         Rueda                      cambia las copias (1 a 9, tope)   Clic; Doble en el tope
//   (las copias)    Toque                      imprimir (imprimir, copias) y     Clic
//                                              IMPRIMIENDO
//                   Deslizar                   nada                              -
//                   PulsacionLarga             vuelve a la lista, en el mismo    Clic
//   Imprimiendo     PulsacionLarga             para (parar_impresion) y vuelve   Clic
//                                              a las copias
//                   Toque / Rueda / Deslizar   nada                              -
//   Imprimiendo     Toque                      REPETIR: imprimir otra vez        Clic
//   (con un fallo)  PulsacionLarga             vuelve a las copias               Clic
//   (poner_impresion, el .ino cada vuelta)     al acabar bien, a las copias      Clic
//                                              con un fallo, su página           Doble
//   Dispositivo     Toque en IMPRESORA         busca una (buscar_impresora); ya  Clic
//                                              buscando, nada
//   Historial       Rueda                      fila a fila (con tope)            Clic; Doble en el tope
//   (paso 60)       Deslizar arriba/abajo      de 4 en 4 (con tope)              Clic; Doble en el tope
//                   Toque (con TURNOS)         alterna turno y tiempo            Clic
//                   Toque (sin TURNOS)         nada                              -
//                   PulsacionLarga             vuelve a la pausa o al fin        Clic
//
// (*) Una tirada no pide vibración: el .ino la anima (ui/animacion_tirada), con un clic
// por fotograma y un Doble al final, cuando se ve el resultado. Si vibrase aquí, el Doble
// llegaría medio segundo antes de que se viera nada.
//
// La partida se queda como estaba al ir al menú o a la pausa, y el menú, con la opción
// que tenía elegida (salvo al llegar desde la pausa o el fin, que eligen CONTINUAR o
// NUEVA PARTIDA). Lo que vibra con Doble es lo que hay que notar sin mirar: abrir la
// pausa, empezar la partida de cero (NUEVA PARTIDA y REINICIAR) y descartarla
// (DESCARTAR); el fin de la partida, con una vibración larga, que no se confunde con ninguna.
//
// Guardar en la flash lo hace el .ino; aquí solo se pide. La rueda da partida_cambiada
// y se guarda al rato (app/guardado_diferido). Piden guardar_partida_ya: abrir la
// pausa, SALIR AL MENÚ, REINICIAR, empezar una partida nueva y llegar al fin. Piden
// borrar_partida DESCARTAR y TERMINAR. Al arrancar, cargar_partida() pone la que
// se guardó y deja el menú en CONTINUAR (una terminada no llega: el .ino la borra).
//
// NUEVA PARTIDA abre sus páginas (paso 82.2: MODO y JUGADORES, sobre la config de NUEVA
// PARTIDA, config_, que dice su subtítulo: el modo o "4 JUG / 40 VIDAS") y un toque en ellas
// empieza al momento, aunque haya otra a medias: si se quería seguir con
// ella, está CONTINUAR justo encima. DESCARTAR, en la pausa, tampoco pregunta (paso 36):
// la borra y vuelve al menú sin partida. Llegar a ella ya es a propósito (pulsación larga
// y bajar hasta la última página de la pausa), y la pregunta solo añadía un paso.
//
// El fin de la partida: tras cada giro que cambia algo, si queda un jugador en pie (gana)
// o ninguno (empate), o si alguno llega a la meta (paso 49: uno gana; dos o más, empate;
// partida_resultado()), empieza una espera de 1,2 s (el .ino la cuenta con una Espera de
// ESPERA_FIN_MS, en ui/espera): así se ve en la partida el número que la ha acabado, en
// el rojo de letal (o el oro de la meta), y se puede corregir con la rueda (un giro que
// la deja otra vez en curso la quita; otro que cambia algo con la partida aún acabada la
// vuelve a empezar). Mientras tanto deslizar, tocar y la pulsación larga no hacen nada.
// Al acabar la espera, el .ino llama a confirmar_fin(), que salta a FinPartida, en
// RESULTADO, que dice quién gana con sus colores. Desde ahí, REINICIAR la misma, TERMINAR
// (se borra y al menú) o CORREGIR (un error al sumar: se vuelve a la partida, a la misma
// celda, y se sigue). Tras CORREGIR no se vuelve a esperar ni a saltar mientras el
// resultado sea el mismo (ResultadoPartida: estado, ganador y causa); sí si vuelve a
// haber dos y cae uno, si cae el último (empate), si otro llega a la meta o si gana otro.
// En RESULTADO, un toque hace lo mismo que TERMINAR (paso 36): lo normal tras ver quién
// gana es dar la partida por acabada, sin buscar TERMINAR en el carrusel. Mantener, en
// cualquier página, es CORREGIR (paso 53.3): mantener es "atrás", y atrás es la partida;
// hasta el 53.3, en RESULTADO terminaba la partida (y la borraba), y mantener nunca borra.
// Al llegar, el fin está bloqueado (fin_bloqueado()) hasta que el .ino llama a
// desbloquear_fin(), FIN_BLOQUEO_MS después: el toque o la pulsación larga que estaban
// en marcha al saltar (p. ej. el dedo aún en la mesa) no deben terminar la partida sin
// haber visto quién gana.
//
// FORMATO › JUEGO (paso 48.8) es la primera página: el nombre del juego, y la rueda pasa
// por los que valen (con tope, como un valor). Deslizar a otra página o salir vuelve al
// activo: lo que no se confirma no se queda. Un toque abre la pregunta (Pregunta, paso
// 53.2), con respuestas que se eligen girando (con tope) y se confirman tocando: CAMBIAR
// a él (paso 48.9), BORRARLO (paso 48.10) y VOLVER. Llega en CAMBIAR; con el activo
// elegido, sin CAMBIAR y en BORRAR; con uno solo, Doble y nada: la placa no se queda sin
// juegos desde la pantalla, solo desde el USB. BORRAR no borra aún: abre la confirmación
// (Confirmacion: "¿NO?" o "¿SÍ?"), que llega en NO (un toque de más no borra nada) y solo
// borra con SÍ; NO o mantener vuelven a JUEGO con el mismo elegido. Mantener, en JUEGO
// como en las demás páginas, vuelve atrás (hasta el paso 53.2 preguntaba BORRAR:
// mantener nunca borra). Con CAMBIAR o con SÍ, el gestor solo lo pide (cambiar_juego,
// borrar_juego): el fichero, la flash y el reinicio son cosa del .ino, que, ya apuntado el
// juego siguiente, llama a mostrar_cambiando(): CAMBIANDO, con su nombre y un tramo que
// gira por el anillo, hasta el reinicio (sin ella, la pregunta se quedaba quieta y
// parecía que no pasaba nada). Hay una sola partida y una sola config (decisión D3 del
// paso 48): cambiar de juego pierde la partida en curso (por eso la pregunta lo avisa) y
// el nuevo empieza con su config de serie.
//
// GUARDADO (paso 48.7): cuando llega un juego por el USB, el .ino llama a
// mostrar_recibido() desde cualquier pantalla. Se ve el nombre del juego un rato
// (RECIBIDO_MS, que cuenta el .ino) o hasta un toque, y se vuelve a la de antes tal cual:
// no se toca la partida, ni lo editado, ni ninguna selección. Solo se aplaza el fin de la
// partida: si su espera acaba mientras se ve GUARDADO, confirmar_fin() no hace
// nada (la pantalla no es la partida) y, al volver, cerrar_recibido() pide empezarla otra
// vez. Y el bloqueo del fin se puede quitar también desde GUARDADO.
//
// CONECTAR (paso 77): igual que GUARDADO, cuando un ordenador se enlaza por Bluetooth el .ino llama
// a mostrar_conectar() desde cualquier pantalla (menos CAMBIANDO). Se ve la pregunta ("TOCA PARA
// CONECTAR", "MANTÉN: NO", con el anillo vaciándose) hasta un toque (acepta) o una pulsación larga (rechaza), o hasta que el .ino la cierra
// (cerrar_conectar(): el plazo de 30 s o el desenlace). Se vuelve a la de antes tal cual: no se
// toca la partida, ni lo editado, ni ninguna selección, y los relojes de los turnos siguen como
// estaban (actualizar_reloj() no hace nada en CONECTAR). El fin que acaba mientras se ve la
// pregunta se aplaza como con GUARDADO.
//
// FORMATO cambia esa config, no la de la partida en curso: esa tiene la suya, con la que
// sigue CONTINUAR y reinicia REINICIAR. Como en la partida, la rueda no mueve la
// selección sino que cambia el valor; para pasar de una página a otra se desliza el dedo.
// Una pulsación larga vuelve al menú, en FORMATO, y guarda la config si ha cambiado (un
// toque, no: paso 53) (guardar_config): la próxima NUEVA PARTIDA sale así.
//
// CONTADORES (paso 39), como COLORES: su página resume los contadores con ajuste (la rueda
// no hace nada) y un toque entra en un carrusel con uno por página, donde la rueda cambia
// su ajuste en la misma copia. Sale de la definición: con uno solo, FORMATO lleva ese y no
// hay submenú; con ninguno, ni fila (config_fila).
//
// COLORES (paso 32) es la excepción: su página no tiene un valor que girar (la rueda no
// hace nada), y un toque entra en Colores, un carrusel con una página por jugador que
// juega, siempre desde J1. Ahí la rueda cambia el color de ese jugador en la misma copia
// (edicion_), dando la vuelta a la paleta y saltándose los de los demás (dos que juegan
// nunca coinciden), y deslizar pasa de un jugador a otro. Una pulsación larga (no un
// toque, paso 53) vuelve a FORMATO, en COLORES, sin guardar nada: los colores se guardan con el resto de
// la config al salir de FORMATO, y solo si algo ha cambiado. Como la config, cambian la
// próxima NUEVA PARTIDA; la partida en curso sigue con los suyos.
//
// DISPOSITIVO tiene los de la pantalla (BRILLO, ATENUAR, APAGAR, BATERÍA e IDIOMA) y, la
// última, VERSIÓN (paso 60.1: la de Orbe y la del juego activo; no es un ajuste, girar y
// tocar no hacen nada). Los ajustes se editan igual, en otra copia (edicion_ajustes_), y al salir se pide guardar_ajustes si han cambiado.
// El brillo se ve mientras se gira (luz_cambiada: el .ino lo pone en la luz al momento),
// porque elegirlo a ciegas y verlo al salir sería probar y volver a entrar. ATENUAR y
// APAGAR no tienen vista previa (no hay nada que ver hasta que pase el tiempo): cuentan
// desde que se sale, cuando el .ino los pasa a la inactividad. Cualquier combinación
// vale; si ATENUAR no es menor que APAGAR, se apaga sin atenuar (ver menu.h). BATERÍA (si
// se ve el % de la batería) sí se ve al girar, pero no hace falta pedirlo: el .ino
// repinta la batería en cada entrada con ajustes_en_edicion(). Todo se guarda solo al
// salir, como la config: girar la rueda no escribe en la flash a cada paso. Nada de esto
// toca la partida ni la config de NUEVA PARTIDA.
//
// HERRAMIENTAS no guarda nada en la flash. El dado elegido se queda en la RAM al salir;
// las tiradas no (paso 36): cada visita al dado o a la moneda empieza sin resultado ni
// últimas, con "TOCA PARA TIRAR", porque lo de la otra vez era de otra jugada. Tocar siempre
// tira de nuevo, también durante la animación de la tirada anterior: el resultado nuevo se
// decide al momento y el .ino vuelve a empezar la animación. Pero las últimas (el pie del
// dado y las fichas de la moneda, paso 74) solo reciben resultados que se han llegado a ver:
// uno que se tapa a mitad de su animación no ha salido nunca en la pantalla, y ponerlo
// debajo confundiría ("¿cuándo ha salido eso?"): la tirada nueva lo sustituye.
// Se ha visto cuando el .ino llama a tirada_vista() (al acabar la animación); al salir
// de la pantalla ya no queda nada por ver (al volver se empieza de cero).

#include "gestor_pantallas.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <climits>

#include "formato_turno.h"
#include "mesa.h"
#include "pagina_historial.h"
#include "pagina_scrolls.h"
#include "pulsacion.h"
#include "ruleta.h"

// Opciones de cada carrusel, en el orden en que salen. El menú principal tiene dos
// listas: con CONTINUAR (hay una partida a medias) y sin él.
static const OpcionMenu s_principal_con[] = {
  OpcionMenu::Continuar,
  OpcionMenu::NuevaPartida,
  OpcionMenu::Herramientas,
  OpcionMenu::Formato,
  OpcionMenu::Dispositivo,
};
static const OpcionMenu s_principal_sin[] = {
  OpcionMenu::NuevaPartida,
  OpcionMenu::Herramientas,
  OpcionMenu::Formato,
  OpcionMenu::Dispositivo,
};
// REINICIAR al final (0.56.1): en el tope de la rueda, solo se llega a propósito. Con TURNOS y un
// PASAR que deshacer (paso 59), TURNO ANTERIOR la segunda.
// Paso 60: HISTORIAL tras SEGUIR (o tras TURNO ATRÁS), siempre (decisión 13). Paso 72.6: CONTADORES
// entre TURNO ATRÁS y HISTORIAL, si el juego tiene activables. Se arma con armar_pausa(): SEGUIR,
// (TURNO ATRÁS,) (CONTADORES,) HISTORIAL, SALIR AL MENÚ, DESCARTAR y REINICIAR.
// RESULTADO primero, y elegido al llegar: lo primero es ver quién ha ganado.
static const OpcionMenu s_fin[] = {
  OpcionMenu::Resultado,
  OpcionMenu::Historial,   // paso 60: con el resumen por jugador delante (decisión 18)
  OpcionMenu::Reiniciar,
  OpcionMenu::Terminar,
  OpcionMenu::Corregir,
};
static const OpcionMenu s_herramientas[] = {
  OpcionMenu::Dado,
  OpcionMenu::Moneda,
  OpcionMenu::Sorteo,
  OpcionMenu::Scrolls,   // Scrolls, fases 4 y 5
};

// Cuántos elementos tiene un array (solo arrays de verdad, no punteros).
template <typename T, int N>
static constexpr int s_tam(const T (&)[N]) {
  return N;
}
static_assert(s_tam(s_principal_con) <= MENU_OPCIONES_MAX, "el menú principal no cabe");
static_assert(s_tam(s_fin) <= MENU_OPCIONES_MAX, "el fin de la partida no cabe");
static_assert(s_tam(s_herramientas) <= MENU_OPCIONES_MAX, "las herramientas no caben");
static_assert(DADO_TIPOS <= MENU_OPCIONES_MAX, "los puntos de los dados no caben");
// FORMATO lleva JUEGO delante de las de la config (paso 48.8).
static_assert(CONFIG_FILAS_MAX + 1 <= MENU_OPCIONES_MAX,
              "las páginas de FORMATO no caben");
static_assert(AJUSTES_FILAS <= MENU_OPCIONES_MAX, "las páginas de DISPOSITIVO no caben");

// Las opciones de un carrusel: dónde están y cuántas son.
struct ListaOpciones {
  const OpcionMenu *ops;
  int n;
};

// Opciones del menú principal según haya o no una partida a medias.
static ListaOpciones s_lista_principal(bool en_curso) {
  if (en_curso) return {s_principal_con, s_tam(s_principal_con)};
  return {s_principal_sin, s_tam(s_principal_sin)};
}

// Posición de o en la lista l (-1 si no está).
static int s_indice(ListaOpciones l, OpcionMenu o) {
  for (int i = 0; i < l.n; i++) {
    if (l.ops[i] == o) return i;
  }
  return -1;
}

const char *pantalla_nombre(Pantalla p) {
  switch (p) {
    case Pantalla::MenuPrincipal: return "MENU PRINCIPAL";
    case Pantalla::Partida: return "PARTIDA";
    case Pantalla::Radial: return "MENU RADIAL";
    case Pantalla::Herramientas: return "HERRAMIENTAS";
    case Pantalla::Formato: return "FORMATO";
    case Pantalla::Contadores: return "CONTADORES";
    case Pantalla::Jugadores: return "JUGADORES";
    case Pantalla::Dispositivo: return "DISPOSITIVO";
    case Pantalla::Pausa: return "PAUSA";
    case Pantalla::FinPartida: return "FIN DE PARTIDA";
    case Pantalla::Dado: return "DADO";
    case Pantalla::Moneda: return "MONEDA";
    case Pantalla::Sorteo: return "QUIEN EMPIEZA";
    case Pantalla::Recibido: return "GUARDADO";
    case Pantalla::Pregunta: return "PREGUNTA";
    case Pantalla::Confirmacion: return "CONFIRMAR BORRADO";
    case Pantalla::Cambiando: return "CAMBIANDO";
    case Pantalla::Historial: return "HISTORIAL";
    case Pantalla::Jugador: return "JUGADOR";
    case Pantalla::Escribir: return "ESCRIBIR NOMBRE";
    case Pantalla::Selector: return "SELECTOR";
    case Pantalla::Conectar: return "CONECTAR";
    case Pantalla::Scrolls: return "SCROLLS";
    case Pantalla::Imprimiendo: return "IMPRIMIENDO";
    case Pantalla::NuevaPartida: return "NUEVA PARTIDA";
  }
  return "";
}

BateriaPantalla bateria_en_pantalla(Pantalla p) {
  switch (p) {
    case Pantalla::Partida:
    case Pantalla::Radial:
    case Pantalla::Selector:
      return BateriaPantalla::Oculta;
    case Pantalla::Dado:
    case Pantalla::Moneda:
    case Pantalla::Sorteo:
      return BateriaPantalla::SoloCritica;
    default:
      return BateriaPantalla::Completa;
  }
}

// Vibración de un movimiento por un carrusel o por la rejilla.
static Vibracion s_vibracion(ResultadoMover r) {
  switch (r) {
    case ResultadoMover::SinCambio: return Vibracion::Ninguna;
    case ResultadoMover::Movido: return Vibracion::Clic;
    case ResultadoMover::Tope: return Vibracion::Doble;
  }
  return Vibracion::Ninguna;
}

// Lo mismo en todos los carruseles: la rueda y deslizar arriba/abajo mueven c. Abajo =
// siguiente, como en la rejilla (ver entrada.h). En las puntas, Doble (todos tienen tope
// desde el paso 53.4; uno circular saldría por la otra con Clic). En horizontal no hay nada a los lados:
// no se mueve ni vibra. Con otra entrada tampoco hace nada.
static Vibracion s_mover_carrusel(Carrusel &c, const Entrada &e) {
  if (e.tipo == TipoEntrada::Rueda) return s_vibracion(c.mover(e.pasos));
  if (e.tipo != TipoEntrada::Deslizar) return Vibracion::Ninguna;
  if (e.direccion == Direccion::Abajo) return s_vibracion(c.mover(1));
  if (e.direccion == Direccion::Arriba) return s_vibracion(c.mover(-1));
  return Vibracion::Ninguna;
}

GestorPantallas::GestorPantallas(const DefinicionJuego &def)
    : GestorPantallas(def, config_de_serie(def)) {}

GestorPantallas::GestorPantallas(const DefinicionJuego &def, const ConfigPartida &config,
                                 FuenteAleatoria fuente)
    : config_(config_normalizada(def, config)),
      partida_(def, config_),
      nav_(def, partida_.config()),
      // Todos los carruseles con tope (paso 53.4: ver arriba).
      menu_(s_tam(s_principal_sin), 0, false),
      pausa_(1, 0, false),
      fin_(s_tam(s_fin), 0, false),
      formato_(config_filas(def), 0, false),
      edicion_(config_),
      contadores_(1, 0, false),
      jugadores_(1, 0, false),
      filas_ajustes_(AJUSTES_FILAS, 0, false),
      fuente_(fuente),
      herramientas_(s_tam(s_herramientas), 0, false),
      dados_(DADO_TIPOS, dado_indice(DADO_POR_DEFECTO), false),
      cuantos_(DADOS_MAX, 0, false) {
  // Paso 70: los marcadores, vacíos (los sí/no, a nadie: no es lo mismo que el -1 de serie).
  marcadores_reiniciar(def, marcas_);
  marcas_instantanea_ = marcas_;
  armar_pausa(OpcionMenu::Seguir);
  // Sin catálogo (hasta cargar_catalogo()), FORMATO › JUEGO ofrece solo el activo.
  poner_activo();
}

Reaccion GestorPantallas::atender(const Entrada &e) {
  // El cambio acumulado solo suma giros seguidos: cualquier otra entrada lo olvida
  // (también un toque o deslizar que no hagan nada).
  if (e.tipo != TipoEntrada::Rueda) cerrar_cambio();
  switch (pantalla_) {
    case Pantalla::MenuPrincipal: return atender_menu(e);
    case Pantalla::Partida: return atender_partida(e);
    case Pantalla::Radial: return atender_radial(e);
    case Pantalla::Pausa: return atender_pausa(e);
    case Pantalla::FinPartida: return atender_fin(e);
    case Pantalla::Formato: return atender_formato(e);
    case Pantalla::Contadores: return atender_contadores(e);
    case Pantalla::Jugadores: return atender_jugadores(e);
    case Pantalla::Dispositivo: return atender_ajustes(e);
    case Pantalla::Herramientas: return atender_herramientas(e);
    case Pantalla::Dado: return atender_dado(e);
    case Pantalla::Moneda: return atender_moneda(e);
    case Pantalla::Sorteo: return atender_sorteo(e);
    case Pantalla::Recibido: return atender_recibido(e);
    case Pantalla::Pregunta: return atender_pregunta(e);
    case Pantalla::Confirmacion: return atender_confirmacion(e);
    case Pantalla::Cambiando: return {};   // se va a reiniciar: nada cambia ya
    case Pantalla::Historial: return atender_historial(e);
    case Pantalla::Jugador: return atender_jugador(e);
    case Pantalla::Escribir: return atender_escribir(e);
    case Pantalla::Selector: return atender_selector(e);
    case Pantalla::Conectar: return atender_conectar(e);
    case Pantalla::Scrolls: return atender_scrolls(e);
    case Pantalla::Imprimiendo: return atender_imprimiendo(e);
    case Pantalla::NuevaPartida: return atender_nueva_partida(e);
  }
  return {};
}

// Copia s en dst (de tam bytes, con su '\0'), cortando si no cabe; nullptr, "".
static void s_copiar(char *dst, size_t tam, const char *s) {
  if (tam == 0) return;
  size_t i = 0;
  for (; s != nullptr && s[i] != '\0' && i + 1 < tam; i++) dst[i] = s[i];
  dst[i] = '\0';
}

void GestorPantallas::cargar_catalogo(const CatalogoJuegos &c) {
  n_juegos_ = 0;
  for (int k = 0; k < c.n && k < JUEGOS_MAX; k++) {
    const EntradaCatalogo &e = c.entradas[k];
    if (!e.vale()) continue;   // uno que no vale no se puede elegir
    JuegoElegible &j = juegos_[n_juegos_];
    j = JuegoElegible{};
    s_copiar(j.id, sizeof j.id, e.id);
    s_copiar(j.nombre, sizeof j.nombre, e.nombre);
    n_juegos_++;
  }
  poner_activo();
}

void GestorPantallas::poner_activo() {
  const DefinicionJuego &def = partida_.definicion();
  juego_activo_ = 0;
  bool hay_activo = false;
  for (int k = 0; k < n_juegos_ && def.id != nullptr; k++) {
    if (strcmp(juegos_[k].id, def.id) == 0) {
      juego_activo_ = k;
      hay_activo = true;
    }
  }
  // El activo, aunque ya no esté en el catálogo (borrado por el USB: se sigue jugando con
  // él hasta reiniciar), en su sitio por id. Sin id (la definición vacía), no.
  if (!hay_activo && def.id != nullptr && def.id[0] != '\0') {
    if (n_juegos_ >= JUEGOS_MAX) n_juegos_ = JUEGOS_MAX - 1;   // no pasa: caben 8 y 8
    int sitio = 0;
    while (sitio < n_juegos_ && strcmp(juegos_[sitio].id, def.id) < 0) sitio++;
    for (int k = n_juegos_; k > sitio; k--) juegos_[k] = juegos_[k - 1];
    JuegoElegible &j = juegos_[sitio];
    j = JuegoElegible{};
    s_copiar(j.id, sizeof j.id, def.id);
    s_copiar(j.nombre, sizeof j.nombre, def.nombre.t);
    juego_activo_ = sitio;
    n_juegos_++;
  }
  juego_elegido_ = Carrusel(n_juegos_, juego_activo_, false);
}

const char *GestorPantallas::juego_id(int k) const {
  return k >= 0 && k < n_juegos_ ? juegos_[k].id : "";
}

const char *GestorPantallas::juego_nombre(int k) const {
  return k >= 0 && k < n_juegos_ ? juegos_[k].nombre : "";
}

Reaccion GestorPantallas::mostrar_recibido(const EntradaCatalogo &e) {
  Reaccion r;
  s_copiar(recibido_nombre_, sizeof recibido_nombre_, e.nombre);
  // Se va a reiniciar con otro juego: GUARDADO ya no se vería (el recibido está guardado).
  if (pantalla_ == Pantalla::Cambiando) return {};
  r.vibracion = Vibracion::Clic;   // se nota aunque no se mire
  if (pantalla_ == Pantalla::Recibido) return r;   // otro más: solo cambia el nombre
  antes_recibido_ = pantalla_;
  // La tirada que se estuviera animando ya no se verá a medias: al volver, el resultado
  // se ve tal cual (el .ino corta la animación al cambiar de pantalla).
  tirada_por_ver_ = false;
  // Igual con el giro de QUIÉN EMPIEZA (paso 56): al volver, el elegido, sin girar.
  sorteo_.visto();
  ir_a(Pantalla::Recibido, r);
  return r;
}

Reaccion GestorPantallas::cerrar_recibido() {
  Reaccion r;
  if (pantalla_ != Pantalla::Recibido) return r;
  ir_a(antes_recibido_, r);
  // La espera del fin que acabó mientras se veía GUARDADO (confirmar_fin() no hizo nada):
  // otra vez, para que se vea el número que la acaba antes de saltar al fin.
  if (pantalla_ == Pantalla::Partida && fin_pendiente_) r.fin_pendiente = true;
  return r;
}

Reaccion GestorPantallas::atender_recibido(const Entrada &e) {
  if (e.tipo != TipoEntrada::Toque && e.tipo != TipoEntrada::PulsacionLarga) return {};
  Reaccion r = cerrar_recibido();
  r.vibracion = Vibracion::Clic;
  return r;
}

Reaccion GestorPantallas::mostrar_conectar() {
  Reaccion r;
  if (pantalla_ == Pantalla::Cambiando || pantalla_ == Pantalla::Conectar) return r;
  // Desde GUARDADO se vuelve a la de antes de GUARDADO (el .ino cancela su espera): GUARDADO se
  // acaba al contestar.
  antes_conectar_ = pantalla_ == Pantalla::Recibido ? antes_recibido_ : pantalla_;
  // Como con GUARDADO: la tirada y el sorteo que se animaban se dan por vistos.
  tirada_por_ver_ = false;
  sorteo_.visto();
  r.vibracion = Vibracion::Doble;   // se nota aunque no se mire
  ir_a(Pantalla::Conectar, r);
  return r;
}

Reaccion GestorPantallas::cerrar_conectar() {
  Reaccion r;
  if (pantalla_ == Pantalla::Recibido && antes_recibido_ == Pantalla::Conectar) {
    // La pregunta caduca debajo de GUARDADO: al cerrarlo, a donde estaba antes de preguntar.
    antes_recibido_ = antes_conectar_;
    return r;
  }
  if (pantalla_ != Pantalla::Conectar) return r;
  ir_a(antes_conectar_, r);
  // La espera del fin que acabó mientras se veía la pregunta: otra vez (como cerrar_recibido()).
  if (pantalla_ == Pantalla::Partida && fin_pendiente_) r.fin_pendiente = true;
  return r;
}

Reaccion GestorPantallas::atender_conectar(const Entrada &e) {
  RespuestaBle respuesta = RespuestaBle::Ninguna;
  if (e.tipo == TipoEntrada::Toque) respuesta = RespuestaBle::Aceptar;
  if (e.tipo == TipoEntrada::PulsacionLarga) respuesta = RespuestaBle::Rechazar;
  if (respuesta == RespuestaBle::Ninguna) return {};   // la rueda y deslizar no hacen nada
  Reaccion r = cerrar_conectar();
  r.vibracion = Vibracion::Clic;
  r.ble_respuesta = respuesta;
  return r;
}

Pantalla GestorPantallas::pantalla_de_fondo() const {
  Pantalla p = pantalla_;
  if (p == Pantalla::Recibido) p = antes_recibido_;
  if (p == Pantalla::Conectar) p = antes_conectar_;
  return p;
}

void GestorPantallas::usar_ble(bool tiene) {
  tiene_ble_ = tiene;
  filas_ajustes_ = Carrusel(ajustes_filas(), 0, false);
}

bool GestorPantallas::poner_ble(const char *nombre, bool conectada) {
  char n[sizeof ble_nombre_] = {};
  s_copiar(n, sizeof n, nombre);
  if (strcmp(n, ble_nombre_) == 0 && conectada == ble_conectada_) return false;
  memcpy(ble_nombre_, n, sizeof ble_nombre_);
  ble_conectada_ = conectada;
  return pantalla_ == Pantalla::Dispositivo && fila_ajustes() == AjustePantalla::Bluetooth;
}

Reaccion GestorPantallas::poner_scrolls(const ListaScrolls *l, const CamposScroll *campos) {
  Reaccion r;
  scrolls_ = l;
  campos_ = campos;
  const int n = scrolls();
  const bool en_lista = pantalla_ == Pantalla::Scrolls;
  if (en_lista && n <= 0) {
    // Ya no queda ninguno: a HERRAMIENTAS, en SCROLLS (que dice SIN SCROLLS), o a la partida si se
    // vino del radial (paso 80).
    scroll_abierto_ = false;
    volver_de_scrolls(r);
    return r;
  }
  if (n > 0) {
    const int k = std::min(scroll_elegido(), n - 1);
    scroll_sel_ = Carrusel(n, k, false);
    // El abierto puede haber cambiado (otro CRC, otros campos): sus páginas y valores, otra vez
    // (los recordados siguen si es el mismo), en la misma página si aún la tiene.
    if (scroll_abierto_) {
      const int pg = pagina_scroll_.seleccion();
      abrir_campos();
      pagina_scroll_ = Carrusel(pagina_scroll_.opciones(), pg, false);
    }
  }
  r.pagina_cambiada =
      en_lista || (pantalla_ == Pantalla::Herramientas &&
                   herramienta(herramientas_.seleccion()) == OpcionMenu::Scrolls);
  return r;
}

void GestorPantallas::pedir_impresion(Reaccion &r) {
  const int k = std::min(scroll_elegido(), scrolls() - 1);
  if (k < 0) return;
  impreso_ = scrolls_->s[k];
  impreso_indice_ = k;
  impresion_ = EstadoImpresion{};
  impresion_.copias = copias();
  r.imprimir = k;
  r.copias = copias();
  for (int i = 0; i < SCROLL_CAMPOS_MAX; i++) r.valores[i] = valores_[i];
  r.vibracion = Vibracion::Clic;
  if (pantalla_ == Pantalla::Imprimiendo) {
    r.pagina_cambiada = true;   // del fallo a IMPRIMIENDO, sin cambiar de pantalla
  } else {
    ir_a(Pantalla::Imprimiendo, r);
  }
}

const CamposScroll *GestorPantallas::campos_de(int k) const {
  if (campos_ == nullptr || k < 0 || k >= scrolls()) return nullptr;
  const CamposScroll &cs = campos_[k];
  return cs.n > 0 && cs.n <= SCROLL_CAMPOS_MAX ? &cs : nullptr;
}

int GestorPantallas::campo_de_pagina(const CamposScroll &cs, int pg) const {
  for (int i = 0; i < cs.n; i++) {
    if (cs.c[i].azar) continue;
    if (--pg == 0) return i;
  }
  return -1;
}

void GestorPantallas::abrir_campos() {
  const int k = std::min(scroll_elegido(), scrolls() - 1);
  const CamposScroll *cs = campos_de(k);
  for (int i = 0; i < SCROLL_CAMPOS_MAX; i++) valores_[i] = 0;
  int paginas = 1;
  if (cs != nullptr) {
    const FichaScroll &s = scrolls_->s[k];
    const ValoresRecordados *rec = nullptr;
    for (const ValoresRecordados &x : recordados_) {
      if (x.id[0] != '\0' && strcmp(x.id, s.id) == 0 && x.crc == s.cab.crc) rec = &x;
    }
    for (int i = 0; i < cs->n; i++) {
      valores_[i] = campo_acotar(cs->c[i], rec != nullptr ? rec->v[i] : cs->c[i].inicio);
      if (!cs->c[i].azar) paginas++;
    }
  }
  pagina_scroll_ = Carrusel(paginas, 0, false);
}

void GestorPantallas::recordar_valores() {
  const int k = std::min(scroll_elegido(), scrolls() - 1);
  if (campos_de(k) == nullptr) return;
  const FichaScroll &s = scrolls_->s[k];
  ValoresRecordados *rec = nullptr;
  for (ValoresRecordados &x : recordados_) {
    if (x.id[0] != '\0' && strcmp(x.id, s.id) == 0) rec = &x;   // el mismo id: otro CRC lo pisa
  }
  if (rec == nullptr) {
    rec = &recordados_[recordado_sig_];
    recordado_sig_ = (recordado_sig_ + 1) % SCROLLS_MAX;
  }
  snprintf(rec->id, sizeof rec->id, "%s", s.id);
  rec->crc = s.cab.crc;
  for (int i = 0; i < SCROLL_CAMPOS_MAX; i++) rec->v[i] = valores_[i];
}

Reaccion GestorPantallas::atender_scrolls(const Entrada &e) {
  Reaccion r;
  const int k = std::min(scroll_elegido(), scrolls() - 1);
  const CamposScroll *cs = scroll_abierto_ ? campos_de(k) : nullptr;
  const int campo = cs != nullptr ? campo_de_pagina(*cs, pagina_scroll_.seleccion()) : -1;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      if (campo >= 0) {
        // 0.83.0: el valor del campo, de paso en paso (un giro rápido trae varios pasos: avanza
        // otros tantos), con tope.
        bool tope = false;
        const int32_t antes = valores_[campo];
        valores_[campo] = campo_mover(cs->c[campo], antes, e.pasos, tope);
        r.vibracion = valores_[campo] != antes ? Vibracion::Clic
                      : tope                   ? Vibracion::Doble
                                               : Vibracion::Ninguna;
        if (valores_[campo] != antes) recordar_valores();
      } else {
        r.vibracion = scroll_abierto_ ? s_vibracion(copias_.mover(e.pasos))
                                      : s_mover_carrusel(scroll_sel_, e);
      }
      break;
    case TipoEntrada::Deslizar:
      // En la lista, deslizar también cambia de scroll; abierto, de página (COPIAS y sus campos;
      // sin campos que elegir no hay otra página y no hace nada).
      if (!scroll_abierto_) {
        r.vibracion = s_mover_carrusel(scroll_sel_, e);
      } else if (pagina_scroll_.opciones() > 1) {
        r.vibracion = s_mover_carrusel(pagina_scroll_, e);
      }
      break;
    case TipoEntrada::Toque:
      if (!scroll_abierto_) {
        scroll_abierto_ = true;
        copias_ = Carrusel(TRABAJO_COPIAS_MAX, 0, false);
        abrir_campos();
        r.pagina_cambiada = true;
        r.vibracion = Vibracion::Clic;
      } else {
        pedir_impresion(r);
      }
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      r.vibracion = Vibracion::Clic;
      if (scroll_abierto_) {
        scroll_abierto_ = false;
        r.pagina_cambiada = true;
        break;
      }
      volver_de_scrolls(r);
      break;
  }
  return r;
}

Reaccion GestorPantallas::atender_imprimiendo(const Entrada &e) {
  Reaccion r;
  const bool fallo = impresion_.fin == FinTrabajo::Fallo;
  if (e.tipo == TipoEntrada::Toque && fallo) {
    pedir_impresion(r);   // REPETIR
    return r;
  }
  if (e.tipo != TipoEntrada::PulsacionLarga) return r;   // tocar, girar y deslizar: nada
  // Mantener: con el trabajo en marcha, lo para; con un fallo ya ha acabado. A las copias.
  if (!fallo) r.parar_impresion = true;
  scroll_abierto_ = true;
  ir_a(Pantalla::Scrolls, r);
  r.vibracion = Vibracion::Clic;
  return r;
}

Reaccion GestorPantallas::poner_impresion(const EstadoImpresion &e) {
  Reaccion r;
  const bool debajo = pantalla_ == Pantalla::Recibido && antes_recibido_ == Pantalla::Imprimiendo;
  if (pantalla_ != Pantalla::Imprimiendo && !debajo) return r;
  const EstadoImpresion antes = impresion_;
  impresion_ = e;
  if (e.fin == FinTrabajo::Hecho && antes.fin != FinTrabajo::Hecho) {
    // Hecho: a las copias del mismo (con GUARDADO encima, al cerrarlo).
    scroll_abierto_ = true;
    if (debajo) {
      antes_recibido_ = Pantalla::Scrolls;
    } else {
      ir_a(Pantalla::Scrolls, r);
      r.vibracion = Vibracion::Clic;
    }
    return r;
  }
  if (debajo) return r;
  if (e.fin == FinTrabajo::Fallo && antes.fin != FinTrabajo::Fallo) r.vibracion = Vibracion::Doble;
  r.pagina_cambiada = e.fin != antes.fin || e.fase != antes.fase || e.copia != antes.copia ||
                      e.copias != antes.copias || e.fallo != antes.fallo ||
                      strcmp(e.valor, antes.valor) != 0 ||
                      pagina_progreso_grados(e.progreso) != pagina_progreso_grados(antes.progreso);
  return r;
}

bool GestorPantallas::poner_impresora(const char *nombre, bool buscando, FalloTrabajo fallo) {
  char n[sizeof imp_nombre_] = {};
  s_copiar(n, sizeof n, nombre);
  if (strcmp(n, imp_nombre_) == 0 && buscando == imp_buscando_ && fallo == imp_fallo_) return false;
  memcpy(imp_nombre_, n, sizeof imp_nombre_);
  imp_buscando_ = buscando;
  imp_fallo_ = fallo;
  return (pantalla_ == Pantalla::Dispositivo && fila_ajustes() == AjustePantalla::Impresora) ||
         (pantalla_ == Pantalla::Imprimiendo && impresion_.fin == FinTrabajo::Fallo);
}

void GestorPantallas::ir_a(Pantalla p, Reaccion &r) {
  cerrar_cambio();   // el cambio acumulado es de la celda de la partida que se veía (paso 60)
  arrastre_.cancelar();           // paso 58: ninguna línea se queda colgada
  pantalla_ = p;
  r.pantalla_cambiada = true;
  actualizar_reloj();             // paso 59
}

OpcionMenu GestorPantallas::opcion_menu() const {
  return s_lista_principal(en_curso_).ops[menu_.seleccion()];
}

void GestorPantallas::elegir_en_menu(OpcionMenu o) {
  // Por identidad, no por índice: al aparecer CONTINUAR, NUEVA PARTIDA pasa de la
  // posición 0 a la 1, y tiene que seguir elegida.
  const ListaOpciones l = s_lista_principal(en_curso_);
  const int i = s_indice(l, o);
  menu_ = Carrusel(l.n, i < 0 ? 0 : i, false);   // con tope (paso 53.4)
}

void GestorPantallas::tic(uint32_t ahora) {
  ahora_ = ahora;
  actualizar_reloj();
}

void GestorPantallas::actualizar_reloj() {
  bool abierta = false;
  switch (pantalla_) {
    case Pantalla::Partida:
    case Pantalla::Radial:
    case Pantalla::Selector:   // paso 69.3: encima de la partida, como el radial
    case Pantalla::Pausa: abierta = true; break;
    // Paso 72.6: CONTADORES desde la pausa corre como ella; desde FORMATO, no.
    case Pantalla::Contadores: abierta = contadores_partida_; break;
    case Pantalla::Dado: abierta = volver_dado_ == Pantalla::Partida; break;
    // Paso 80: SCROLLS e IMPRIMIENDO desde el radial corren, como el DADO.
    case Pantalla::Scrolls:
    case Pantalla::Imprimiendo: abierta = volver_scrolls_ == Pantalla::Partida; break;
    case Pantalla::Sorteo: abierta = volver_sorteo_ == Pantalla::Partida && !sorteo_turno_; break;
    case Pantalla::Recibido: return;   // GUARDADO no cambia nada: sigue como estaba
    case Pantalla::Conectar: return;   // la pregunta de Bluetooth (paso 77), igual
    // Paso 60 (decisión 20): desde la pausa corre (como ella); desde el fin, parado.
    case Pantalla::Historial: abierta = volver_historial_ == Pantalla::Pausa; break;
    default: break;
  }
  turnos_.correr(en_curso_ && abierta, ahora_);
}

void GestorPantallas::cargar_partida(const Partida &p, const EstadoTurnos &t) {
  partida_ = p;
  turnos_.restaurar(t);   // parado: corre al volver a la partida (CONTINUAR)
  // La rejilla depende de la config (jugadores, veneno, comandante): se rehace con la de
  // la partida cargada, que puede no ser config_. Empieza en J1 VIDAS.
  nav_ = Navegacion(partida_.definicion(), partida_.config());
  arriba_ = 0;
  en_curso_ = true;
  aviso_ = {};
  fin_pendiente_ = false;
  // Sin apuntar nada: es otra partida (su historial lo pone el .ino, paso 60.4).
  grupo_ = GrupoCambio{};
  cambio_ = cambio_efecto_ = 0;
  cambios_turno_ = 0;
  arrastre_.cancelar();
  // Paso 70: los marcadores, vacíos hasta cargar_marcadores() (el .ino los lee de su clave).
  marcadores_reiniciar(partida_.definicion(), marcas_);
  marcas_instantanea_ = marcas_;
  elegir_en_menu(OpcionMenu::Continuar);   // lo más probable: seguir donde se dejó
  pantalla_ = Pantalla::MenuPrincipal;
}

void GestorPantallas::cargar_ajustes(const AjustesPantalla &a) {
  ajustes_ = ajustes_normalizados(a);
  edicion_ajustes_ = ajustes_;   // fuera de DISPOSITIVO, la copia es igual
}

void GestorPantallas::empezar_partida(Reaccion &r, bool nueva) {
  // Paso 60: lo de la rueda, a la partida que se deja, y su historial se cierra (ACABADA si
  // había acabado, SIN ACABAR si no) antes de cambiarla.
  cerrar_cambio();
  if (en_curso_) {
    cerrar_historial(partida_resultado(partida_).estado != EstadoPartida::EnCurso
                         ? EstadoCierre::Acabada
                         : EstadoCierre::SinAcabar);
  }
  if (nueva) {
    // Una partida cargada puede traer otra config: la nueva vuelve a config_, y la
    // rejilla con ella.
    partida_ = Partida(partida_.definicion(), config_);
    nav_ = Navegacion(partida_.definicion(), partida_.config());
  } else {
    partida_.reiniciar();
    nav_.ir_al_inicio();
  }
  arriba_ = nav_.jugador();   // paso 69.6: J1 (con TURNOS, empezar_turno() lo cambia)
  turnos_.reiniciar();   // sin turno y los relojes a 0
  cambios_turno_ = 0;
  // Paso 70: los marcadores, vacíos (nadie tiene nada, ni es de día ni de noche).
  marcadores_reiniciar(partida_.definicion(), marcas_);
  marcas_instantanea_ = marcas_;
  capsulas_marca_ = {};
  if (historial_ != nullptr) historial_->empezar(historial_cabecera(partida_));
  // Paso 62 (decisión D8): los nombres de los que juegan, a los de siempre (J1 el más
  // reciente), y la clave "nombres" ya, con los de la partida.
  for (int j = partida_.jugadores() - 1; j >= 0; j--) {
    nombres_recordar(recientes_, partida_.config().nombres[j]);
  }
  recientes_cambiados_ = false;
  r.guardar_nombres = true;
  r.partida_cambiada = true;
  aviso_ = {};   // todos en pie otra vez
  fin_pendiente_ = false;
  cambio_ = cambio_efecto_ = 0;
  // Cambia de golpe: se guarda ya, sin esperar, para que al apagar no vuelva la vieja.
  r.guardar_partida_ya = true;
  if (!en_curso_) {
    // Cambian las opciones del menú (sale CONTINUAR): se rehace con la misma elegida.
    const OpcionMenu elegida = opcion_menu();
    en_curso_ = true;
    elegir_en_menu(elegida);
  }
  // Con TURNOS (paso 59), antes la ruleta de quién empieza (con 1 jugador, sin ella: paso 85.4).
  if (partida_.config().turnos) {
    ir_a_quien_empieza(r);
    return;
  }
  ir_a(Pantalla::Partida, r);
}

Reaccion GestorPantallas::atender_menu(const Entrada &e) {
  Reaccion r;
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    // A NUEVA PARTIDA (paso 39), también con CONTINUAR: el sitio de "volver al principio".
    // Ya en ella, nada. Se mueve con Clic, sin cambiar de pantalla.
    if (opcion_menu() != OpcionMenu::NuevaPartida) {
      elegir_en_menu(OpcionMenu::NuevaPartida);
      r.vibracion = Vibracion::Clic;
    }
    return r;
  }
  if (e.tipo != TipoEntrada::Toque) {
    r.vibracion = s_mover_carrusel(menu_, e);
    return r;
  }
  switch (opcion_menu()) {
    case OpcionMenu::Continuar:
      // La celda no se recuerda: se vuelve siempre a J1 VIDAS (con turno, paso 59, a las VIDAS
      // del que juega). Los valores, intactos. Con TURNOS y sin turno (se salió en la ruleta),
      // a la ruleta (decisión 16).
      nav_.ir_al_inicio();
      if (partida_.config().turnos && !turnos_.empezado()) {
        ir_a_quien_empieza(r);
        break;
      }
      if (turnos_.empezado()) nav_.elegir_jugador(turnos_.juega());
      arriba_ = nav_.jugador();   // paso 69.6: en FOCO, arriba el que juega (o J1)
      ir_a(Pantalla::Partida, r);
      break;
    case OpcionMenu::NuevaPartida: {
      // Paso 82.2: sus páginas (MODO y JUGADORES), en la primera, con la config de FORMATO en
      // edición. Paso 84.4: cada una solo si hay algo que elegir (MODO, si el juego trae modos;
      // JUGADORES, si se elige cuántos juegan); sin ninguna, tocar aquí empieza, como antes de
      // la 0.82.
      edicion_ = config_;
      const int paginas = paginas_nueva_partida();
      if (paginas == 0) {
        empezar_nueva(r);
        return r;
      }
      nueva_ = Carrusel(paginas, 0, false);
      ir_a(Pantalla::NuevaPartida, r);
      break;
    }
    case OpcionMenu::Herramientas:
      // Con la herramienta que se eligió la otra vez; sin QUIÉN EMPIEZA con 1 jugador (85.4).
      herramientas_poner(herramienta(herramientas_.seleccion()));
      ir_a(Pantalla::Herramientas, r);
      break;
    case OpcionMenu::Formato:
      ir_a_formato(r);
      break;
    case OpcionMenu::Dispositivo:
      filas_ajustes_ = Carrusel(ajustes_filas(), 0, false);   // en BRILLO, con tope
      edicion_ajustes_ = ajustes_;
      ir_a(Pantalla::Dispositivo, r);
      break;
    default:
      break;   // no está en el menú principal
  }
  if (r.pantalla_cambiada) r.vibracion = Vibracion::Clic;
  return r;
}

// Lo mismo que hacía el .ino hasta el 14.2, salvo la pulsación larga, que reiniciaba.
Reaccion GestorPantallas::atender_partida(const Entrada &e) {
  Reaccion r;
  // Con la espera del fin en marcha, solo la rueda (para corregir): moverse por la
  // rejilla (deslizando o tocando a otro en la mesa) o abrir la pausa dejarían la espera
  // colgada en otra celda o pantalla.
  if (fin_pendiente_ && e.tipo != TipoEntrada::Rueda) {
    arrastre_.cancelar();   // por si acaso: no empieza ninguno (arrastre_posible)
    return r;
  }
  switch (e.tipo) {
    case TipoEntrada::Rueda: {
      // Partida satura cada contador en sus límites y nos dice qué ha pasado.
      const int j = nav_.jugador();
      const Contador c = nav_.contador();
      const int antes = partida_.valor(j, c);
      // El contador al que resta su efecto (RestarDe, paso 54: las vidas de la víctima con
      // el daño de comandante), si lo tiene: lo que de verdad le cambia va a cambio_efecto_.
      const DefContador &dc = partida_.definicion().contadores[c.indice];
      const int destino = dc.efecto.tipo == TipoEfecto::RestarDe
                              ? juego_contador(partida_.definicion(), dc.efecto.contador) : -1;
      const Contador c_destino{destino, -1};
      const int antes_destino = destino >= 0 ? partida_.valor(j, c_destino) : 0;
      // Paso 60: el primer giro empieza el grupo (lo cierra cerrar_cambio()); cada giro
      // apunta su momento.
      if (!grupo_.activo) {
        grupo_.activo = true;
        grupo_.jugador = j;
        grupo_.contador = c;
        grupo_.destino = destino;
        grupo_.en_pie = en_juego();
        grupo_.atacante = atacante();
        grupo_.nadie = dc.atribuible && nav_.modo_atacante() == ModoAtacante::Nadie;
      }
      {
        const Evento ahora = evento_ahora(TipoEvento::Cambio);
        grupo_.t_s = ahora.t_s;
        grupo_.turno = ahora.turno;
      }
      // Cada paso de la rueda suma el paso de su contador (DefContador::paso_rueda; en
      // Magic, 1). En long long y acotado: pasos × paso no desborda.
      long long delta =
          static_cast<long long>(e.pasos) * dc.paso_rueda;
      capsulas_marca_ = {};   // paso 70.6: girar quita las de una marca
      // Paso 70.6: el suelo. El contador guarda el total con lo que suman las marcas de j: la rueda
      // no baja de min + eso (los 2 puntos del ejército no se pueden quitar girando). Contra el
      // suelo, como contra un tope (Doble y nada).
      const int suelo = c.rival < 0 ? dc.minimo + marcadores_suma(partida_.definicion(), marcas_,
                                                                   j, c.indice)
                                    : dc.minimo;
      bool en_suelo = false;
      if (delta < 0 && suelo > dc.minimo && antes + delta < suelo) {
        delta = antes > suelo ? suelo - antes : 0;
        en_suelo = true;
      }
      r.suma = en_suelo && delta == 0
                   ? ResultadoSuma::Tope
                   : partida_.sumar(j, c,
                                    static_cast<int>(std::clamp<long long>(delta, INT_MIN, INT_MAX)));
      if (en_suelo && r.suma == ResultadoSuma::Cambio) r.suma = ResultadoSuma::Tope;
      const int despues = partida_.valor(j, c);
      r.partida_cambiada = despues != antes;
      // Lo que ha cambiado de verdad (con un tope, menos que los pasos, o nada); un giro
      // contra el tope no cambia la cifra pero sí vuelve a empezar su cuenta.
      cambio_ += despues - antes;
      if (destino >= 0) cambio_efecto_ += partida_.valor(j, c_destino) - antes_destino;
      r.cambio_acumulado = e.pasos != 0;
      switch (r.suma) {
        case ResultadoSuma::Tope:
        case ResultadoSuma::Letal:
        case ResultadoSuma::Meta: r.vibracion = Vibracion::Doble; break;   // como letal
        case ResultadoSuma::Cambio: r.vibracion = Vibracion::Clic; break;
        case ResultadoSuma::SinCambio: break;
      }
      // Solo si algo ha cambiado: empujar contra un tope no acaba ninguna partida.
      if (r.partida_cambiada) comprobar_fin(r);
      break;
    }
    case TipoEntrada::Deslizar:
      // Nada, ni vibra (paso 57.13; desde el 73, en ninguna vista: los contadores, en el menú
      // radial; los jugadores y los rivales, tocándolos).
      break;
    case TipoEntrada::PulsacionLarga:
      abrir_pausa(r);
      break;
    case TipoEntrada::Arrastre:
      atender_arrastre(e, r);
      break;
    case TipoEntrada::Toque: {
      // El botón (paso 57: el círculo del centro o el de abajo) abre el menú radial; se mira
      // antes que a los jugadores (en LISTA con 4, la última fila llega hasta él).
      if (partida_boton_en(partida_.config(), e.x, e.y)) {
        abrir_radial(r);
        break;
      }
      // Paso 69.4: en LISTA, la cabecera (la píldora "ANA ATACA", o el título sin atacante) elige
      // quién ataca (en un contador que no es atribuible, nada). Paso
      // 69.5: en uno por rival, también (la píldora es la de quien ataca), sin NADIE.
      if (partida_.config().disposicion == Disposicion::Lista &&
          mesa_lista_cabecera_en(e.x, e.y)) {
        if (nav_.en_por_rival()) tocar_cabecera_rival(r);
        else tocar_pildora(r);
        break;
      }
      // En la mesa (FRENTE, MESA o LISTA) tocar el sector (o la fila) de un jugador lo
      // elige, en todas las filas (paso 38). Tocar al
      // que ya está elegido, el centro (en FRENTE y MESA), una raya entre dos, entre dos filas o
      // fuera del cristal no hace nada (partida_jugador_en da -1). Con la espera del fin,
      // tampoco (se descarta arriba).
      const ConfigPartida &c = partida_.config();
      // Paso 69.6: en FOCO, una tarjeta sube arriba y la franja suelta la víctima.
      if (partida_vista(c) == ModoPartida::Foco) {
        tocar_foco(e.x, e.y, r);
        break;
      }
      const int j = partida_jugador_en(c, nav_, e.x, e.y);
      if (j < 0) break;
      if (j == nav_.jugador()) {
        // Paso 68 (D3): en un contador atribuible, tocar a la víctima elegida pone NADIE para el
        // siguiente grupo de giros (pagar vidas en el turno de otro); otra vez, lo deducido.
        const DefContador &dc = partida_.definicion().contadores[nav_.contador().indice];
        if (!dc.atribuible || dc.por_rival) break;
        if (nav_.modo_atacante() == ModoAtacante::Nadie) nav_.deducir_atacante();
        else nav_.quitar_atacante();
        r.vibracion = Vibracion::Clic;
        break;
      }
      // Como deslizar a un lado: Clic y la vista repinta la celda nueva (el .ino repinta
      // en cada entrada). Se conserva la fila: en VENENO, el veneno del tocado. En un
      // contador por rival (COMANDANTE) lo tocado es un rival: pasa a su fila, sin cambiar de
      // jugador, y el que ya está elegido no hace nada. No cambia la partida: no hay nada
      // que guardar.
      // Paso 69.4: en LISTA, en uno atribuible con un atacante elegido, tocar otra fila (que no
      // sea la suya) cambia de víctima y lo conserva; la del atacante pasa a ser la víctima (y
      // vuelve lo deducido, como al elegir a otro).
      // Paso 69.5: en LISTA, en uno por rival, las filas son las víctimas de quien ataca: tocar
      // una la elige, con el mismo atacante (la pareja).
      const DefContador &dt = partida_.definicion().contadores[nav_.contador().indice];
      const bool lista = c.disposicion == Disposicion::Lista;
      const bool conserva = lista && dt.atribuible && !dt.por_rival && nav_.atacante() >= 0 &&
                            j != nav_.atacante();
      const ResultadoMover m = nav_.en_por_rival()
                                   ? (lista ? nav_.elegir_pareja(j, nav_.contador().rival)
                                            : nav_.elegir_rival(j))
                             : conserva ? nav_.elegir_victima(j, nav_.atacante())
                                        : nav_.elegir_jugador(j);
      if (m != ResultadoMover::SinCambio) r.vibracion = s_vibracion(m);
      break;
    }
  }
  return r;
}

bool GestorPantallas::arrastre_posible() const {
  const DefContador &dc = partida_.definicion().contadores[nav_.contador().indice];
  if (pantalla_ != Pantalla::Partida || fin_pendiente_) {
    return false;
  }
  // Con un solo jugador (paso 85.2) no hay de quién a quién.
  if (partida_.jugadores() < 2) return false;
  // En LISTA (paso 68.a), solo en uno atribuible: en uno por rival quien ataca va arriba, sin
  // fila (paso 69.5; hasta el 69.4, la víctima), y las filas son sus víctimas, así que no hay de
  // quién a quién de fila a fila.
  if (partida_.config().disposicion == Disposicion::Lista) return dc.atribuible && !dc.por_rival;
  return dc.por_rival || dc.atribuible;
}

bool GestorPantallas::tocar_pildora(Reaccion &r) {
  const DefContador &dc = partida_.definicion().contadores[nav_.contador().indice];
  if (!dc.atribuible || dc.por_rival) return false;
  // Los rivales en pie de la víctima: con dos o más, el selector.
  int en_pie = 0, rival = -1;
  for (int j = 0; j < partida_.jugadores(); j++) {
    if (j == nav_.jugador() || partida_.jugador(j).ha_perdido()) continue;
    en_pie++;
    rival = j;
  }
  if (en_pie >= 2) {
    abrir_selector(PropositoSelector::Atacante, r);
    return true;
  }
  // Con uno solo (con 2 jugadores, o los demás fuera; paso 69.4, antes solo con 2): ese rival o
  // NADIE, sin abrir nada. Con atacante (elegido o deducido del turno), NADIE; sin él, el rival,
  // elegido (si queda).
  if (atacante().o >= 0) {
    nav_.quitar_atacante();
  } else if (rival >= 0) {
    nav_.elegir_atacante(rival);
  } else {
    return false;
  }
  r.vibracion = Vibracion::Clic;
  return true;
}

void GestorPantallas::tocar_cabecera_rival(Reaccion &r) {
  int en_pie = 0;
  for (int j = 0; j < partida_.jugadores(); j++) {
    if (!partida_.jugador(j).ha_perdido()) en_pie++;
  }
  // Con tres o más en pie, el selector (todos ellos, sin NADIE); si no, la pareja al revés.
  if (en_pie >= 3) {
    abrir_selector(PropositoSelector::AtacanteRival, r);
    return;
  }
  const ResultadoMover m = nav_.elegir_pareja(nav_.contador().rival, nav_.jugador());
  if (m != ResultadoMover::SinCambio) r.vibracion = s_vibracion(m);
}

int GestorPantallas::primera_victima(int atacante) const {
  // La primera en pie que no es él; si no queda ninguna, la primera que no es él.
  int primera = -1;
  for (int j = 0; j < partida_.jugadores(); j++) {
    if (j == atacante) continue;
    if (!partida_.jugador(j).ha_perdido()) return j;
    if (primera < 0) primera = j;
  }
  return primera;
}

bool GestorPantallas::pareja_del_turno(int &victima, int &atacante) const {
  if (!partida_.config().turnos || !turnos_.empezado()) return false;
  const int j = turnos_.juega();
  if (j < 0 || j >= partida_.jugadores() || j != nav_.jugador() || nav_.atacante() >= 0) {
    return false;
  }
  const int v = primera_victima(j);
  if (v < 0) return false;
  victima = v;
  atacante = j;
  return true;
}

int GestorPantallas::foco_victima() const {
  if (nav_.en_por_rival()) return nav_.jugador();
  return nav_.jugador() != arriba_ ? nav_.jugador() : -1;
}

void GestorPantallas::subir_arriba(int j, Reaccion &r) {
  if (j < 0 || j >= partida_.jugadores() || j == arriba_) return;
  if (nav_.en_por_rival()) {
    // Paso 69.7: como en los demás contadores, j sube arriba, y arriba es quien ataca. La víctima
    // no se puede soltar: se conserva (j pasa a atacarla) salvo que sea él; entonces, la primera
    // en pie que no es él.
    const int v = nav_.jugador() != j ? nav_.jugador() : primera_victima(j);
    if (v < 0) return;
    arriba_ = j;
    nav_.elegir_pareja(v, j);
  } else {
    arriba_ = j;
    nav_.elegir_jugador(j);   // sin víctima (si era la víctima, ya estaba: se suelta)
  }
  r.vibracion = Vibracion::Clic;
}

void GestorPantallas::tocar_foco(int x, int y, Reaccion &r) {
  const int j = mesa_tarjeta_en(partida_.jugadores(), arriba_, x, y);
  if (j >= 0) {
    subir_arriba(j, r);
    return;
  }
  // La franja suelta la víctima (en uno por rival siempre hay una: nada, 69.7).
  if (!mesa_franja_en(x, y) || nav_.en_por_rival() || foco_victima() < 0) return;
  nav_.elegir_jugador(arriba_);
  r.vibracion = Vibracion::Clic;
}

void GestorPantallas::foco_ajustar(bool venia_de_rival) {
  const DefContador &dc = partida_.definicion().contadores[nav_.contador().indice];
  if (dc.por_rival) {
    // Paso 69.7: quien ataca es el de arriba (con TURNOS, el que juega, salvo que se haya subido
    // a otro); la víctima, la que se hubiera elegido (en VIDAS, arrastrando) si sigue en pie, o
    // la primera en pie que no es él (en el mismo contador no se llama: se vuelve igual).
    const int elegida = nav_.jugador();
    const bool sirve = elegida != arriba_ && elegida >= 0 && elegida < partida_.jugadores() &&
                       !partida_.jugador(elegida).ha_perdido();
    const int v = sirve ? elegida : primera_victima(arriba_);
    if (v >= 0) nav_.elegir_pareja(v, arriba_);
    return;
  }
  // Sin atacante (IMPUESTO) no hay víctima; al salir de uno por rival, tampoco.
  if ((!dc.atribuible || venia_de_rival) && nav_.jugador() != arriba_) nav_.elegir_jugador(arriba_);
}

ListaSelector GestorPantallas::selector() const {
  switch (selector_proposito_) {
    case PropositoSelector::Atacante:
      return selector_atacante(partida_, nav_.jugador(), atacante());
    case PropositoSelector::AtacanteRival:
      // Cualquiera en pie (también la víctima), sin NADIE.
      return selector_atacante(partida_, -1, atacante(), false);
    case PropositoSelector::Marca:
    case PropositoSelector::SiNo:
      return selector_marcador(partida_, marcas_, selector_marcador_);   // paso 70.5
    case PropositoSelector::Estado:
      return selector_estado(partida_.definicion(), marcas_, selector_marcador_);   // paso 72.4
  }
  return {};
}

const char *GestorPantallas::selector_titulo() const {
  const DefinicionJuego &def = partida_.definicion();
  if (selector_proposito_ != PropositoSelector::Marca &&
      selector_proposito_ != PropositoSelector::SiNo &&
      selector_proposito_ != PropositoSelector::Estado) {
    return nullptr;
  }
  if (selector_marcador_ < 0 || selector_marcador_ >= def.n_marcadores) return "";
  return juego_texto(def.marcadores[selector_marcador_].nombre);
}

bool GestorPantallas::pasar_marca(int m, int j, Reaccion &r) {
  const DefinicionJuego &def = partida_.definicion();
  const int antes = marcadores_dueno(def, marcas_, m);
  if (antes == j) return false;
  const SumaMarcador &s = def.marcadores[m].suma;
  const int c = juego_contador(def, s.contador);
  const bool suma = c >= 0 && s.valor > 0 && !def.contadores[c].por_rival;
  // Lo de la rueda, antes: si no, el grupo abierto se cerraría con la suma de la marca dentro (y
  // desde el paso 71, el "marker" va detrás del grupo: apuntar_marcador() lo cierra igual).
  if (suma) cerrar_cambio();
  if (!marcadores_pasar(def, marcas_, m, j)) return false;
  // Paso 71: la marca, y detrás lo que suma, con el mismo t (evento_ahora): así Partidas mete los
  // ±2 dentro de su marca, como el efecto dentro de su cambio.
  apuntar_marcador(m, j, antes, -1);
  r.marcador = m;
  r.partida_cambiada = true;
  if (!suma) return true;
  // Opción A (paso 70.6): el contador guarda el total. Al que la pierde se le resta y al que la
  // gana se le suma, con Partida::sumar() (satura en el rango: se apunta lo que de verdad cambia).
  const Contador k{c, -1};
  const uint8_t en_pie = en_juego();
  const auto aplicar = [&](int quien, int delta) {
    if (quien < 0 || quien >= partida_.jugadores()) return 0;
    const int v0 = partida_.valor(quien, k);
    partida_.sumar(quien, k, delta);
    const int hecho = partida_.valor(quien, k) - v0;
    if (hecho != 0) {
      // Un Cambio normal del historial, sin atacante, detrás de su "marker" (paso 71).
      Evento e = evento_ahora(TipoEvento::Cambio);
      e.jugador = static_cast<int8_t>(quien);
      e.contador = static_cast<int8_t>(c);
      e.delta = hecho;
      e.valor = static_cast<int16_t>(partida_.valor(quien, k));
      apuntar(e);
      cambios_turno_++;
    }
    return hecho;
  };
  const int d_pierde = aplicar(antes, -s.valor);
  const int d_gana = aplicar(j, s.valor);
  // Quién ha caído o vuelto con ella (con contadores sin letal, nadie; por si un juego lo hace).
  const uint8_t ahora = en_juego();
  for (int q = 0; q < partida_.jugadores() && q < JUGADORES_MAX; q++) {
    const bool a = (en_pie >> q) & 1u, b = (ahora >> q) & 1u;
    if (a == b) continue;
    Evento f = evento_ahora(b ? TipoEvento::Vuelve : TipoEvento::Fuera);
    f.jugador = static_cast<int8_t>(q);
    f.contador = static_cast<int8_t>(c);
    apuntar(f);
  }
  capsulas_marca_ = capsulas_marcador(partida_, nav_, c, antes, d_pierde, j, d_gana);
  r.cambio_acumulado = capsulas_marca_.n > 0;   // el .ino cuenta CAMBIO_ACUMULADO_MS
  // El que llega a la meta gana, con la espera normal del fin.
  comprobar_fin(r);
  return true;
}

void GestorPantallas::abrir_selector(PropositoSelector p, Reaccion &r) {
  selector_proposito_ = p;
  ir_a(Pantalla::Selector, r);
  r.vibracion = Vibracion::Clic;
}

Reaccion GestorPantallas::atender_selector(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:      // nada, ni vibra: lo de debajo no cambia a ciegas
    case TipoEntrada::Deslizar:
    case TipoEntrada::Arrastre:
      break;
    case TipoEntrada::PulsacionLarga:
      ir_a(Pantalla::Partida, r);   // cierra, sin cambiar nada
      r.vibracion = Vibracion::Clic;
      break;
    case TipoEntrada::Toque: {
      const ListaSelector l = selector();
      const int k = selector_opcion_en(l.n, e.x, e.y);
      if (k < 0) break;   // fuera de las opciones: nada
      // Paso 70.5: una marca pasa (o se queda: la que ya la tiene, nada) y vuelve a la partida; un
      // sí/no se marca o desmarca y también vuelve (desde el paso 72.2: para marcar a dos
      // jugadores se abre el selector dos veces).
      if (selector_proposito_ == PropositoSelector::Marca) {
        pasar_marca(selector_marcador_, l.op[k].jugador, r);
        ir_a(Pantalla::Partida, r);
        if (r.vibracion == Vibracion::Ninguna) r.vibracion = Vibracion::Clic;
        break;
      }
      if (selector_proposito_ == PropositoSelector::Estado) {
        // Paso 72.4: un valor (con su aviso) o NADA (sin aviso); el mismo, nada. Vuelve siempre.
        const DefinicionJuego &def = partida_.definicion();
        const int v = l.op[k].valor;
        if (v < 0) {
          if (marcadores_quitar(def, marcas_, selector_marcador_)) {
            apuntar_marcador(selector_marcador_, -1, -1, -1);
            r.marcador = selector_marcador_;
            r.partida_cambiada = true;
          }
        } else if (marcadores_poner_valor(def, marcas_, selector_marcador_, v)) {
          apuntar_marcador(selector_marcador_, -1, -1, v);
          r.marcador = selector_marcador_;
          r.partida_cambiada = true;
          r.aviso_marcador = true;   // la píldora con el valor nuevo
        }
        ir_a(Pantalla::Partida, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      if (selector_proposito_ == PropositoSelector::SiNo) {
        if (marcadores_alternar(partida_.definicion(), marcas_, selector_marcador_,
                                l.op[k].jugador)) {
          // Paso 71: el que cambia y si ahora lo tiene.
          apuntar_marcador(selector_marcador_, l.op[k].jugador, -1,
                           marcadores_tiene(partida_.definicion(), marcas_, selector_marcador_,
                                            l.op[k].jugador)
                               ? 1
                               : 0);
          r.marcador = selector_marcador_;
          r.partida_cambiada = true;
        }
        ir_a(Pantalla::Partida, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      switch (selector_proposito_) {
        case PropositoSelector::Atacante: {
          // NADIE, o el jugador, elegido (también el deducido: elegirlo a propósito, D7).
          const int j = l.op[k].jugador;
          if (j < 0) nav_.quitar_atacante();
          else nav_.elegir_atacante(j);
          break;
        }
        case PropositoSelector::AtacanteRival: {
          // El elegido ataca a la misma víctima; si es ella, la víctima pasa a ser la primera en
          // pie que no es él (paso 69.5). El de ahora, nada (vuelve igual).
          const int j = l.op[k].jugador;
          if (j < 0 || j == nav_.contador().rival) break;
          const int v = j == nav_.jugador() ? primera_victima(j) : nav_.jugador();
          if (v >= 0) nav_.elegir_pareja(v, j);
          break;
        }
        case PropositoSelector::Marca:
        case PropositoSelector::SiNo:
        case PropositoSelector::Estado:
          break;   // arriba
      }
      ir_a(Pantalla::Partida, r);
      r.vibracion = Vibracion::Clic;
      break;
    }
  }
  return r;
}

uint8_t GestorPantallas::en_juego() const {
  uint8_t m = 0;
  for (int j = 0; j < partida_.jugadores() && j < JUGADORES_MAX; j++) {
    if (!partida_.jugador(j).ha_perdido()) m |= static_cast<uint8_t>(1u << j);
  }
  return m;
}

void GestorPantallas::atender_arrastre(const Entrada &e, Reaccion &r) {
  switch (e.fase) {
    case FaseArrastre::Empieza:
      // Solo donde arrastre_posible() (el receptor tampoco lo manda en otra). Empezar no vibra;
      // si el dedo ya está sobre un candidato (un arrastre muy rápido), se engancha: Clic. En
      // FOCO (paso 69.6), las anclas son las del de arriba (arriba_) y, la de la víctima, la de su
      // tarjeta grande (paso 69.7).
      arrastre_.cancelar();
      if (!arrastre_posible()) break;
      arrastre_contador_ = nav_.contador().indice;
      arrastre_desde_ = ahora_;
      if (arrastre_.empezar(partida_.config(), en_juego(), e.x0, e.y0, e.x, e.y, arriba_,
                            foco_victima()) &&
          arrastre_.candidato() >= 0) {
        r.vibracion = Vibracion::Clic;
      }
      break;
    case FaseArrastre::Mueve:
      // Clic al engancharse a un candidato nuevo; temblar dentro del mismo, nada.
      if (arrastre_.mover(e.x, e.y)) r.vibracion = Vibracion::Clic;
      break;
    case FaseArrastre::Suelta: {
      if (!arrastre_.activo()) break;
      const int origen = arrastre_.origen();
      const int destino = arrastre_.soltar(e.x, e.y);
      const bool foco = partida_vista(partida_.config()) == ModoPartida::Foco;
      // Paso 69.6 (D10): en FOCO, soltar sobre el propio origen antes de PULSACION_UMBRAL_MS es
      // un toque (un dedo que tiembla no se pierde): la tarjeta sube, la franja suelta.
      if (foco && destino < 0 && ahora_ - arrastre_desde_ < PULSACION_UMBRAL_MS &&
          arrastre_jugador_en(partida_.config(), arriba_, e.x, e.y) == origen) {
        if (origen == arriba_) tocar_foco(0, MESA_FOCO_NUMERO_DY, r);
        else subir_arriba(origen, r);
        break;
      }
      // Cancelado (su sector, el centro, una raya, fuera o un eliminado): nada. La misma
      // pareja, tampoco (como tocar al ya elegido).
      if (destino < 0) break;
      // Paso 69.6: en FOCO, el origen ataca y sube arriba; el destino es la víctima.
      if (foco) {
        const bool cambia = origen != arriba_ || destino != foco_victima();
        arriba_ = origen;
        if (nav_.en_por_rival()) nav_.elegir_pareja(destino, origen);
        else nav_.elegir_victima(destino, origen);
        if (cambia) r.vibracion = Vibracion::Doble;
        break;
      }
      // En uno por rival, la pareja (víctima y fila del rival); en uno atribuible (paso 68), la
      // víctima con su atacante elegido.
      const ResultadoMover m = nav_.en_por_rival() ? nav_.elegir_pareja(destino, origen)
                                                   : nav_.elegir_victima(destino, origen);
      if (m == ResultadoMover::Movido) r.vibracion = Vibracion::Doble;
      break;
    }
  }
}

void GestorPantallas::armar_pausa(OpcionMenu elegida) {
  pausa_con_anterior_ = partida_.config().turnos && turnos_.puede_deshacer();
  int n = 0;
  pausa_ops_[n++] = OpcionMenu::Seguir;
  if (pausa_con_anterior_) pausa_ops_[n++] = OpcionMenu::TurnoAnterior;
  if (config_activables(partida_.definicion()) > 0) pausa_ops_[n++] = OpcionMenu::Contadores;
  pausa_ops_[n++] = OpcionMenu::Historial;
  pausa_ops_[n++] = OpcionMenu::SalirAlMenu;
  pausa_ops_[n++] = OpcionMenu::Descartar;
  pausa_ops_[n++] = OpcionMenu::Reiniciar;
  pausa_n_ = n;
  int sel = 0;
  for (int i = 0; i < n; i++) {
    if (pausa_ops_[i] == elegida) sel = i;
  }
  // Con tope: desde SEGUIR, un paso atrás no cae en DESCARTAR.
  pausa_ = Carrusel(n, sel, false);
}

void GestorPantallas::abrir_pausa(Reaccion &r) {
  // La pausa siempre se abre en SEGUIR: lo más probable es querer volver.
  armar_pausa(OpcionMenu::Seguir);
  ir_a(Pantalla::Pausa, r);
  r.vibracion = Vibracion::Doble;
  // Abrir la pausa suele ser dejar de jugar un rato (o apagar): se guarda ya lo que la rueda
  // tuviera pendiente.
  r.guardar_partida_ya = true;
}

void GestorPantallas::abrir_radial(Reaccion &r) {
  // Las opciones de la partida en curso, con la marca en el contador de la fila (R5). Con vuelta
  // (decisión del autor): de la última a la primera con Clic, sin Doble.
  // Paso 80: SCROLLS, con scrolls en el juego activo e impresora recordada (su nombre no está vacío).
  radial_ = radial_opciones(partida_.definicion(), partida_.config(),
                            scrolls() > 0 && imp_nombre_[0] != '\0');
  radial_marca_ = Carrusel(radial_.n, radial_inicial(radial_, nav_), true);
  ir_a(Pantalla::Radial, r);
  r.vibracion = Vibracion::Clic;
}

Reaccion GestorPantallas::atender_radial(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      // Con vuelta: siempre Movido (Clic), salvo con una sola opción (no pasa: hay 3 atajos).
      r.vibracion = s_vibracion(radial_marca_.mover(e.pasos));
      break;
    case TipoEntrada::Deslizar:
      break;   // nada: la rueda o tocar mueven la marca
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga: {
      // Mantener solo cierra (desde el paso 72.4: quitar un estado es NADA en su selector).
      ir_a(Pantalla::Partida, r);   // cierra, sin cambiar nada
      r.vibracion = Vibracion::Clic;
      break;
    }
    case TipoEntrada::Toque: {
      const int t = radial_toque(radial_, e.x, e.y);
      if (t >= 0) {
        // Tocar una opción solo la marca; la que ya está marcada, nada (decisión 11).
        if (t != radial_marca_.seleccion()) {
          radial_marca_ = Carrusel(radial_.n, t, true);
          r.vibracion = Vibracion::Clic;
        }
        break;
      }
      if (t != RADIAL_CENTRO) break;
      // El centro ejecuta la marcada.
      const OpcionRadial o = radial_.op[radial_marca_.seleccion()];
      switch (o.tipo) {
        case TipoOpcionRadial::Contador: {
          // En uno por rival (paso 68), el rival de serie es el atacante elegido o, si no hay,
          // el que juega (si no es la víctima); si no, el primero. Paso 69.5: en LISTA,
          // si la víctima es el que juega (lo normal tras PASAR) y no hay atacante elegido, el
          // que juega pasa a atacar a la primera en pie (pareja_del_turno). En FOCO (paso 69.6),
          // el de arriba ataca (foco_ajustar).
          const bool otro = nav_.contador().indice != o.contador;
          const DefContador &dn = partida_.definicion().contadores[o.contador];
          const Disposicion d = partida_.config().disposicion;
          const bool sin_mesa = d == Disposicion::Lista;
          // Paso 69.6: FOCO, con el de arriba (foco_ajustar).
          if (partida_vista(partida_.config()) == ModoPartida::Foco) {
            const bool era_rival = nav_.en_por_rival();
            if (era_rival) arriba_ = nav_.contador().rival;
            nav_.elegir_contador(o.contador);
            if (otro) foco_ajustar(era_rival);   // en el mismo, se vuelve igual
            ir_a(Pantalla::Partida, r);
            r.vibracion = Vibracion::Clic;
            break;
          }
          int victima = -1, de = -1;
          const bool del_turno = otro && dn.por_rival && sin_mesa && pareja_del_turno(victima, de);
          nav_.elegir_contador(o.contador, del_turno ? -1 : rival_de_serie());   // en la misma,
                                                                                 // se vuelve igual
          if (del_turno) nav_.elegir_pareja(victima, de);
          ir_a(Pantalla::Partida, r);
          r.vibracion = Vibracion::Clic;
          break;
        }
        case TipoOpcionRadial::Marcador: {
          // Paso 70: un marcador abre su selector (atender_marcador_radial): una marca o un sí/no,
          // el de a quién; un estado (paso 72.4), el de sus valores y NADA.
          atender_marcador_radial(o.marcador, r);
          break;
        }
        case TipoOpcionRadial::Dado:
          ir_a_dado(Pantalla::Partida, r);
          r.vibracion = Vibracion::Clic;
          break;
        case TipoOpcionRadial::AlAzar:
          ir_a_sorteo(Pantalla::Partida, r);
          r.vibracion = Vibracion::Clic;
          break;
        case TipoOpcionRadial::Scrolls:
          // Paso 80: la lista, en el primero (como HERRAMIENTAS › SCROLLS); mantener vuelve aquí.
          if (scrolls() <= 0) {
            r.vibracion = Vibracion::Doble;   // no debería pasar: sin scrolls no sale
            break;
          }
          ir_a_scrolls(Pantalla::Partida, r);
          r.vibracion = Vibracion::Clic;
          break;
        case TipoOpcionRadial::Menu:
          abrir_pausa(r);   // Doble, como mantener en la partida
          break;
        case TipoOpcionRadial::Pasar: {
          // Paso 59: al siguiente que sigue en pie (J1 -> Jn), a sus VIDAS y a la partida, con
          // Doble (decisión 20) y "Tn". Se guarda con el diferido (decisión 18). Sin nadie a
          // quien pasar, Doble y nada.
          r.vibracion = Vibracion::Doble;
          const int j = turnos_.pasar(partida_.jugadores(), en_juego(), ahora_);
          if (j < 0) break;
          // Paso 60 (decisión 8b): la foto de los contadores, para TURNO ATRÁS, y el PASAR en el
          // historial (con lo que duró el turno que acaba).
          for (int k = 0; k < partida_.jugadores() && k < JUGADORES_MAX; k++) {
            instantanea_[k] = partida_.jugador(k).estado();
          }
          marcas_instantanea_ = marcas_;   // paso 70: y los marcadores
          cambios_turno_ = 0;
          {
            Evento p = evento_ahora(TipoEvento::Pasar);
            p.jugador = static_cast<int8_t>(j);
            p.delta = static_cast<int32_t>(turnos_.anterior_ms() / 1000);
            apuntar(p);
          }
          nav_.ir_al_inicio();
          nav_.elegir_jugador(j);
          arriba_ = j;   // paso 69.6: en FOCO sube el que juega (y se suelta la víctima)
          ir_a(Pantalla::Partida, r);
          r.turno = true;
          r.partida_cambiada = true;
          break;
        }
      }
      break;
    }
  }
  return r;
}

void GestorPantallas::atender_marcador_radial(int m, Reaccion &r) {
  const DefinicionJuego &def = partida_.definicion();
  if (m < 0 || m >= def.n_marcadores) return;
  switch (def.marcadores[m].tipo) {
    case TipoMarcador::Estado:
      // Paso 72.4: el selector de sus valores (y NADA), encima de la partida (Clic).
      selector_marcador_ = m;
      abrir_selector(PropositoSelector::Estado, r);
      break;
    case TipoMarcador::Marca:
    case TipoMarcador::SiNo:
      // Paso 70.5: el selector de a quién, encima de la partida (Clic).
      selector_marcador_ = m;
      abrir_selector(def.marcadores[m].tipo == TipoMarcador::Marca ? PropositoSelector::Marca
                                                                   : PropositoSelector::SiNo,
                     r);
      break;
  }
}

// Quita la espera del fin, si la había, y lo apunta en r.
static void s_quitar_espera(bool &pendiente, Reaccion &r) {
  if (!pendiente) return;
  pendiente = false;
  r.fin_cancelado = true;
}

void GestorPantallas::comprobar_fin(Reaccion &r) {
  const ResultadoPartida resultado = partida_resultado(partida_);
  if (resultado.estado == EstadoPartida::EnCurso) {
    aviso_ = {};   // vuelve a haber partida: el próximo fin, avisa
    s_quitar_espera(fin_pendiente_, r);
    return;
  }
  // Ya se avisó con este resultado (y se eligió CORREGIR): seguir sumando no vuelve a
  // sacar el fin a cada paso. Si había espera (p. ej. tras CORREGIR cayó el último y ha
  // vuelto a levantarse), se quita: se vuelve a lo ya avisado.
  if (resultado == aviso_) {
    s_quitar_espera(fin_pendiente_, r);
    return;
  }
  // La pantalla no cambia todavía: se ve el giro (Doble si es letal o meta) y, tras la
  // espera, confirmar_fin(). Otro giro aquí la vuelve a empezar.
  fin_pendiente_ = true;
  r.fin_pendiente = true;
  arrastre_.cancelar();   // paso 58: con la espera, no se arrastra (la rueda gira a mitad)
}

Reaccion GestorPantallas::confirmar_fin() {
  Reaccion r;
  // Viendo GUARDADO (o la pregunta de Bluetooth), se aplaza: cerrar_recibido() o cerrar_conectar()
  // la vuelven a pedir.
  if (pantalla_ == Pantalla::Recibido || pantalla_ == Pantalla::Conectar) return r;
  if (!fin_pendiente_ || pantalla_ != Pantalla::Partida) {
    fin_pendiente_ = false;
    return r;
  }
  fin_pendiente_ = false;
  const ResultadoPartida resultado = partida_resultado(partida_);
  // No debería pasar (un giro que deja la partida en curso quita la espera), pero por si
  // acaso.
  if (resultado.estado == EstadoPartida::EnCurso) {
    r.fin_cancelado = true;
    return r;
  }
  aviso_ = resultado;
  fin_ = Carrusel(s_tam(s_fin), 0, false);   // en RESULTADO, con tope
  fin_bloqueado_ = true;   // hasta desbloquear_fin() (ver la tabla de arriba)
  ir_a(Pantalla::FinPartida, r);   // cierra el grupo (y quién ha caído) antes del Fin
  {
    Evento f = evento_ahora(TipoEvento::Fin);   // paso 60
    const bool pierde = resultado.estado == EstadoPartida::Pierde;   // paso 85.3: la partida de uno
    f.jugador = static_cast<int8_t>(resultado.estado == EstadoPartida::Gana ? resultado.ganador
                                    : pierde                                ? 0
                                                                            : -1);
    f.valor = pierde ? 1 : 0;   // en el Fin, 1 = pierde
    f.delta = resultado.causa == CausaFin::Meta ? 1 : 0;
    apuntar(f);
  }
  // La larga: se nota sin mirar que la partida ha acabado.
  r.vibracion = Vibracion::Larga;
  // Se guarda ya: si se apaga aquí, al encender el .ino ve que ha acabado y la borra.
  r.guardar_partida_ya = true;
  return r;
}

Reaccion GestorPantallas::atender_pausa(const Entrada &e) {
  Reaccion r;
  OpcionMenu elegida;
  if (e.tipo == TipoEntrada::Toque) {
    elegida = pausa_ops_[pausa_.seleccion()];
  } else if (e.tipo == TipoEntrada::PulsacionLarga) {
    elegida = OpcionMenu::Seguir;   // la misma pulsación que la abre, la cierra
  } else {
    r.vibracion = s_mover_carrusel(pausa_, e);
    return r;
  }
  switch (elegida) {
    case OpcionMenu::Seguir:
      ir_a(Pantalla::Partida, r);   // en la misma celda: nav_ no se toca
      r.vibracion = Vibracion::Clic;
      break;
    case OpcionMenu::Reiniciar:
      empezar_partida(r, false);
      r.vibracion = Vibracion::Doble;
      break;
    case OpcionMenu::TurnoAnterior:
      // Paso 59: deshace el último PASAR (un nivel), a las VIDAS del que vuelve, con Clic y "Tn"
      // (decisión 8a); se guarda con el diferido.
      if (!turnos_.deshacer(ahora_)) break;
      // Paso 60 (decisión 8b): también los cambios desde ese PASAR. Los contadores vuelven a
      // la foto (y con ellos quién sigue en pie), y del historial se quita el PASAR y lo de
      // detrás. Si la partida vuelve a seguir, se olvida el aviso del fin.
      for (int k = 0; k < partida_.jugadores() && k < JUGADORES_MAX; k++) {
        partida_.restaurar(k, instantanea_[k]);
      }
      // Paso 70: y los marcadores, como estaban al PASAR.
      marcas_ = marcas_instantanea_;
      capsulas_marca_ = {};
      if (partida_resultado(partida_).estado == EstadoPartida::EnCurso) aviso_ = {};
      fin_pendiente_ = false;
      cambios_turno_ = 0;
      if (historial_ != nullptr) historial_->deshacer_pasar();
      nav_.ir_al_inicio();
      nav_.elegir_jugador(turnos_.juega());
      arriba_ = nav_.jugador();   // paso 69.6, como PASAR
      ir_a(Pantalla::Partida, r);
      r.vibracion = Vibracion::Clic;
      r.turno = true;
      r.partida_cambiada = true;
      break;
    case OpcionMenu::Historial:
      abrir_historial(Pantalla::Pausa, r);
      break;
    case OpcionMenu::Contadores:
      // Paso 72.6: los activables de la partida en curso, en una copia; se aplican al salir.
      edicion_partida_ = partida_.config();
      contadores_partida_ = true;
      contadores_ = Carrusel(config_activables(partida_.definicion()), 0, false);
      ir_a(Pantalla::Contadores, r);
      r.vibracion = Vibracion::Clic;
      break;
    case OpcionMenu::SalirAlMenu:
      elegir_en_menu(OpcionMenu::Continuar);   // lo más probable: volver a ella
      ir_a(Pantalla::MenuPrincipal, r);
      r.vibracion = Vibracion::Clic;
      r.guardar_partida_ya = true;   // se sale de la partida: que quede guardada
      break;
    case OpcionMenu::Descartar:
      // Sin preguntar (paso 36). Doble, como todo lo que acaba la partida de golpe.
      terminar_partida(r, EstadoCierre::Descartada);
      r.vibracion = Vibracion::Doble;
      break;
    default:
      break;   // no está en la pausa
  }
  return r;
}

GraficaPartida GestorPantallas::grafica(int (*ancho)(const char *, int)) const {
  const bool por_turno = partida_.config().turnos && turnos_.empezado();
  return grafica_partida(historial_, partida_, por_turno, turnos_.numero(),
                         turnos_.partida_ms(ahora_) / 1000, idioma(), ancho);
}

int GestorPantallas::historial_total() const {
  return historial_filas(historial_, partida_, historial_resumen());
}

void GestorPantallas::abrir_historial(Pantalla volver, Reaccion &r) {
  // En la de arriba (la más reciente o, desde el fin, el resumen), con el turno a la
  // izquierda si hay TURNOS (decisión 16b).
  volver_historial_ = volver;
  const int n = historial_filas(historial_, partida_, volver == Pantalla::FinPartida);
  historial_sel_ = Carrusel(n < 1 ? 1 : n, 0, false);
  historial_tiempo_ = !(partida_.config().turnos && turnos_.empezado());
  ir_a(Pantalla::Historial, r);
  r.vibracion = Vibracion::Clic;
}

Reaccion GestorPantallas::atender_historial(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      r.vibracion = s_vibracion(historial_sel_.mover(e.pasos));   // fila a fila, con tope
      break;
    case TipoEntrada::Deslizar:
      // De HISTORIAL_DESLIZAR en HISTORIAL_DESLIZAR (decisión 21): abajo, a lo más viejo.
      if (e.direccion == Direccion::Abajo) {
        r.vibracion = s_vibracion(historial_sel_.mover(HISTORIAL_DESLIZAR));
      } else if (e.direccion == Direccion::Arriba) {
        r.vibracion = s_vibracion(historial_sel_.mover(-HISTORIAL_DESLIZAR));
      }
      break;
    case TipoEntrada::Toque:
      // La excepción a "tocar = adelante" (decisión 16b): alterna turno y tiempo en todas las
      // filas; sin TURNOS, siempre el tiempo y nada.
      if (!(partida_.config().turnos && turnos_.empezado())) break;
      historial_tiempo_ = !historial_tiempo_;
      r.historial_modo = true;
      r.vibracion = Vibracion::Clic;
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      // Atrás, a la pausa o al fin, en HISTORIAL (pausa_ y fin_ no se han tocado).
      ir_a(volver_historial_, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

void GestorPantallas::terminar_partida(Reaccion &r, EstadoCierre como) {
  cerrar_cambio();
  cerrar_historial(como);
  // Sin partida: el menú pierde CONTINUAR y queda en NUEVA PARTIDA, lo más probable
  // después. Se borra ya de la flash: al apagar no vuelve.
  en_curso_ = false;
  elegir_en_menu(OpcionMenu::NuevaPartida);
  ir_a(Pantalla::MenuPrincipal, r);
  r.borrar_partida = true;
}

Evento GestorPantallas::evento_ahora(TipoEvento t) const {
  Evento e;
  e.tipo = t;
  e.t_s = turnos_.partida_ms(ahora_) / 1000;
  e.turno = static_cast<uint16_t>(partida_.config().turnos && turnos_.empezado() ? turnos_.numero() : 0);
  return e;
}

void GestorPantallas::apuntar(Evento e) {
  if (historial_ != nullptr) historial_->apuntar(e);
}

void GestorPantallas::apuntar_marcador(int m, int j, int de, int v) {
  cerrar_cambio();
  Evento e = evento_ahora(TipoEvento::Marcador);
  e.contador = static_cast<int8_t>(m);
  e.jugador = static_cast<int8_t>(j);
  e.rival = static_cast<int8_t>(de);
  e.valor = static_cast<int16_t>(v);
  apuntar(e);
}

int GestorPantallas::rival_de_serie() const {
  const int j = nav_.jugador();
  const int elegido = nav_.atacante();
  if (elegido >= 0 && elegido != j) return elegido;
  if (partida_.config().turnos && turnos_.empezado() && turnos_.juega() != j) return turnos_.juega();
  return -1;
}

GestorPantallas::Atacante GestorPantallas::atacante() const {
  if (partida_.jugadores() < 2) return {};   // paso 85.3: con 1 jugador no hay quien ataque
  const Contador c = nav_.contador();
  const DefContador &dc = partida_.definicion().contadores[c.indice];
  if (dc.por_rival) return {c.rival, false};
  if (!dc.atribuible) return {};
  // Paso 69.6: en FOCO, el de arriba si hay víctima (elegido: por_turno false); sin ella, nadie.
  if (partida_vista(partida_.config()) == ModoPartida::Foco) {
    return foco_victima() >= 0 ? Atacante{arriba_, false} : Atacante{};
  }
  switch (nav_.modo_atacante()) {
    case ModoAtacante::Elegido: return {nav_.atacante(), false};
    case ModoAtacante::Nadie: return {};
    case ModoAtacante::Deducido: break;
  }
  // El que juega (D4), si sigue en pie y no es la víctima (pagar vidas en tu turno: nadie).
  if (!partida_.config().turnos || !turnos_.empezado()) return {};
  const int j = turnos_.juega();
  if (j < 0 || j >= partida_.jugadores() || j == nav_.jugador() || partida_.jugador(j).ha_perdido()) {
    return {};
  }
  return {j, true};
}

void GestorPantallas::cerrar_cambio() {
  if (grupo_.activo) {
    const DefinicionJuego &def = partida_.definicion();
    const int k = grupo_.contador.indice;
    // Quién lo hace (paso 68). Lo deducido del turno solo vale hacia el letal (D2: las vidas que
    // gana uno en el turno de otro no se le apuntan al que juega); lo elegido, en los dos sentidos.
    Atacante quien = grupo_.atacante;
    if (quien.por_turno && k >= 0 && k < def.n_contadores &&
        !formato_cambio_malo(def.contadores[k], cambio_)) {
      quien = {};
    }
    Evento e;
    e.t_s = grupo_.t_s;
    e.turno = static_cast<uint16_t>(grupo_.turno);
    e.jugador = static_cast<int8_t>(grupo_.jugador);
    e.rival = static_cast<int8_t>(quien.o);
    e.por_turno = quien.por_turno ? 1 : 0;
    if (cambio_ != 0) {
      // Un grupo que vuelve a dejarlo igual (+3 −3) no se apunta.
      e.tipo = TipoEvento::Cambio;
      e.contador = static_cast<int8_t>(k);
      e.delta = cambio_;
      e.valor = static_cast<int16_t>(partida_.valor(grupo_.jugador, grupo_.contador));
      apuntar(e);
      cambios_turno_++;
      if (grupo_.destino >= 0 && cambio_efecto_ != 0) {
        e.tipo = TipoEvento::Efecto;
        e.contador = static_cast<int8_t>(grupo_.destino);
        e.delta = cambio_efecto_;
        e.valor = static_cast<int16_t>(partida_.valor(grupo_.jugador, {grupo_.destino, -1}));
        apuntar(e);
      }
    }
    // Quién ha caído o vuelto con el grupo.
    const uint8_t ahora = en_juego();
    for (int j = 0; j < partida_.jugadores() && j < JUGADORES_MAX; j++) {
      const bool antes_en_pie = (grupo_.en_pie >> j) & 1u;
      const bool en_pie = (ahora >> j) & 1u;
      if (antes_en_pie == en_pie) continue;
      Evento f;
      f.tipo = en_pie ? TipoEvento::Vuelve : TipoEvento::Fuera;
      f.jugador = static_cast<int8_t>(j);
      f.contador = static_cast<int8_t>(k);
      f.t_s = grupo_.t_s;
      f.turno = static_cast<uint16_t>(grupo_.turno);
      // Quién lo tumba (paso 68, D8): el de este grupo, si cae su jugador.
      if (!en_pie && j == grupo_.jugador) {
        f.rival = static_cast<int8_t>(quien.o);
        f.por_turno = quien.por_turno ? 1 : 0;
      }
      apuntar(f);
    }
    // NADIE vale un solo grupo (D3): después, otra vez lo deducido.
    if (grupo_.nadie && nav_.modo_atacante() == ModoAtacante::Nadie) nav_.deducir_atacante();
  }
  grupo_ = GrupoCambio{};
  cambio_ = cambio_efecto_ = 0;
}

void GestorPantallas::cerrar_historial(EstadoCierre e) {
  if (historial_ == nullptr || !historial_->activo()) return;
  const bool con_turno = partida_.config().turnos && turnos_.empezado();
  historial_->cerrar(historial_hacer_cierre(*historial_, partida_, e,
                                            con_turno ? turnos_.empezo() : -1,
                                            con_turno ? turnos_.numero() : 0,
                                            turnos_.partida_ms(ahora_) / 1000,
                                            &marcas_));   // paso 71: cómo acaban los marcadores
}

void GestorPantallas::desbloquear_fin() {
  // También viendo GUARDADO o la pregunta de Bluetooth encima del fin: si no, al volver se
  // quedaría bloqueado.
  if (pantalla_ == Pantalla::FinPartida || pantalla_ == Pantalla::Recibido ||
      pantalla_ == Pantalla::Conectar) {
    fin_bloqueado_ = false;
  }
}

Reaccion GestorPantallas::atender_fin(const Entrada &e) {
  Reaccion r;
  if (fin_bloqueado_) return r;   // nada, ni la rueda: ver la tabla de arriba
  OpcionMenu elegida = s_fin[fin_.seleccion()];
  if (e.tipo == TipoEntrada::PulsacionLarga) {
    // Mantener es "atrás" (paso 53.3), en cualquier página: CORREGIR, de vuelta a la
    // partida. Nunca termina ni borra nada: eso es un toque, en RESULTADO o en TERMINAR.
    elegida = OpcionMenu::Corregir;
  } else if (e.tipo != TipoEntrada::Toque) {
    r.vibracion = s_mover_carrusel(fin_, e);
    return r;
  }
  switch (elegida) {
    case OpcionMenu::Reiniciar:
      empezar_partida(r, false);   // la misma config, todos en pie otra vez
      r.vibracion = Vibracion::Doble;
      break;
    case OpcionMenu::Resultado:   // tras ver quién gana, lo normal es terminar
    case OpcionMenu::Terminar:
      // Como DESCARTAR, pero con Clic: la partida ya había acabado.
      terminar_partida(r, EstadoCierre::Acabada);
      r.vibracion = Vibracion::Clic;
      break;
    case OpcionMenu::Historial:
      abrir_historial(Pantalla::FinPartida, r);
      break;
    case OpcionMenu::Corregir:
      // En la misma celda (nav_ no se toca): lo normal es deshacer el último giro.
      ir_a(Pantalla::Partida, r);
      apuntar(evento_ahora(TipoEvento::Corregir));   // paso 60
      r.vibracion = Vibracion::Clic;
      break;
    default:
      break;   // no está en el fin
  }
  return r;
}

// Vibración de un cambio de ajuste: como la de la rueda en la partida.
static Vibracion s_vibracion(ResultadoAjuste r) {
  switch (r) {
    case ResultadoAjuste::SinCambio: return Vibracion::Ninguna;
    case ResultadoAjuste::Cambio: return Vibracion::Clic;
    case ResultadoAjuste::Tope: return Vibracion::Doble;
  }
  return Vibracion::Ninguna;
}

void GestorPantallas::ir_a_formato(Reaccion &r) {
  // En JUEGO, la primera (paso 48.8), con el activo elegido.
  formato_ = Carrusel(config_filas(partida_.definicion()) + 1, 0, false);
  juego_elegido_ = Carrusel(n_juegos_, juego_activo_, false);
  edicion_ = config_;
  ir_a(Pantalla::Formato, r);
}

Reaccion GestorPantallas::atender_formato(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      if (fila_formato().tipo == TipoFilaFormato::Juego) {
        // Por los que valen, con tope (Doble en las puntas; con uno solo, siempre).
        r.vibracion = s_vibracion(juego_elegido_.mover(e.pasos));
        break;
      }
      r.vibracion =
          s_vibracion(config_sumar(partida_.definicion(), edicion_, fila_formato(), e.pasos));
      break;
    case TipoEntrada::Deslizar:
      // Solo arriba/abajo: s_mover_carrusel no hace nada en horizontal. Lo elegido en
      // JUEGO sin confirmar no se queda: al volver a esa página se ve el activo.
      r.vibracion = s_mover_carrusel(formato_, e);
      juego_elegido_ = Carrusel(n_juegos_, juego_activo_, false);
      break;
    case TipoEntrada::Toque:
      if (fila_formato().tipo == TipoFilaFormato::Juego) {
        // La pregunta (paso 53.2): CAMBIAR, BORRAR y VOLVER; con el activo elegido, sin
        // CAMBIAR. Con uno solo (el activo), un tope: no se puede borrar el último (la
        // placa no se queda sin juegos desde la pantalla, solo desde el USB).
        if (juego_cambiado() || n_juegos_ > 1) {
          preguntar(juego_elegido(), r);
        } else {
          r.vibracion = Vibracion::Doble;
        }
        break;
      }
      if (fila_formato().tipo == TipoFilaFormato::Contadores) {
        // Entra en su carrusel, en el primero, con lo que se lleve editado (se guarda todo
        // junto al salir de FORMATO).
        contadores_partida_ = false;   // paso 72.6: este es el de FORMATO
        contadores_ = Carrusel(config_contadores(partida_.definicion()), 0, false);
        ir_a(Pantalla::Contadores, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      if (fila_formato().tipo == TipoFilaFormato::GrupoJugadores) {
        // JUGADORES (paso 62) entra en su carrusel, en CUÁNTOS, con lo que se lleve editado
        // (se guarda todo junto al salir de FORMATO).
        jugadores_ = Carrusel(1 + edicion_.jugadores, 0, false);
        ir_a(Pantalla::Jugadores, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      // En una página con valor (JUGADORES, VISTA, los contadores), tocar no hace nada
      // (paso 53): tocar es "adelante" y ahí no hay adelante; se sale manteniendo.
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      // Atrás, también en JUEGO (paso 53.2: mantener nunca borra). Lo elegido se queda:
      // la próxima NUEVA PARTIDA sale así. La partida a medias, si la hay, no se toca
      // (tiene su propia config).
      aplicar_edicion(r);
      juego_elegido_ = Carrusel(n_juegos_, juego_activo_, false);
      elegir_en_menu(OpcionMenu::Formato);
      ir_a(Pantalla::MenuPrincipal, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

void GestorPantallas::aplicar_edicion(Reaccion &r) {
  // Paso 62: los nombres van en su propia clave; la config, solo si cambia otra cosa.
  ConfigPartida sin_nombres = edicion_;
  for (int j = 0; j < JUGADORES_MAX; j++) {
    nombre_copiar(sin_nombres.nombres[j], config_.nombres[j]);
  }
  if (!(sin_nombres == config_)) r.guardar_config = true;
  if (!(edicion_ == sin_nombres) || recientes_cambiados_) r.guardar_nombres = true;
  recientes_cambiados_ = false;
  config_ = config_normalizada(partida_.definicion(), edicion_);
}

Reaccion GestorPantallas::atender_nueva_partida(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      // El mismo cambio que en FORMATO: con tope, y DOS Y DOS pasa a MESA con menos de 4.
      r.vibracion =
          s_vibracion(config_sumar(partida_.definicion(), edicion_, fila_nueva_partida(), e.pasos));
      break;
    case TipoEntrada::Deslizar:
      break;   // paso 84.4: se avanza tocando, no deslizando
    case TipoEntrada::Toque:
      // Paso 84.4: en una que no es la última, a la siguiente (TOCA: SIGUIENTE). En la última,
      // empieza (TOCA: EMPEZAR).
      if (nueva_.seleccion() < nueva_.opciones() - 1) {
        nueva_.mover(1);
        r.pagina_cambiada = true;
        r.vibracion = Vibracion::Clic;
        break;
      }
      empezar_nueva(r);
      break;
    case TipoEntrada::PulsacionLarga:
      // Atrás, como FORMATO: lo cambiado se queda (y el subtítulo del menú lo dice).
      aplicar_edicion(r);
      elegir_en_menu(OpcionMenu::NuevaPartida);
      ir_a(Pantalla::MenuPrincipal, r);
      r.vibracion = Vibracion::Clic;
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
  }
  return r;
}

void GestorPantallas::empezar_nueva(Reaccion &r) {
  // Empieza con lo que se ve (y lo deja como config de NUEVA PARTIDA, que se guarda si ha
  // cambiado), aunque haya otra a medias: la sustituye (para seguirla está CONTINUAR). Doble,
  // como todo lo que empieza de cero.
  aplicar_edicion(r);
  elegir_en_menu(OpcionMenu::NuevaPartida);
  empezar_partida(r, true);
  r.vibracion = Vibracion::Doble;
}

void GestorPantallas::preguntar(int k, Reaccion &r) {
  preguntado_ = JuegoElegible{};
  if (k >= 0 && k < n_juegos_) preguntado_ = juegos_[k];
  preguntado_activo_ = k == juego_activo_;
  int n = 0;
  if (!preguntado_activo_) respuestas_[n++] = RespuestaJuego::Cambiar;
  respuestas_[n++] = RespuestaJuego::Borrar;
  respuestas_[n++] = RespuestaJuego::Volver;
  respuesta_ = Carrusel(n, 0, false);   // en la primera: CAMBIAR, o BORRAR con el activo
  ir_a(Pantalla::Pregunta, r);
  r.vibracion = Vibracion::Clic;
}

Reaccion GestorPantallas::atender_pregunta(const Entrada &e) {
  Reaccion r;
  if (e.tipo == TipoEntrada::Rueda || e.tipo == TipoEntrada::Deslizar) {
    r.vibracion = s_mover_carrusel(respuesta_, e);
    return r;
  }
  // VOLVER (o la pulsación larga, que siempre es "volver" y nunca borra): a FORMATO ›
  // JUEGO, con lo que hubiera elegido (formato_ y juego_elegido_ no se han tocado).
  if (e.tipo == TipoEntrada::PulsacionLarga || respuesta() == RespuestaJuego::Volver) {
    ir_a(Pantalla::Formato, r);
    r.vibracion = Vibracion::Clic;
    return r;
  }
  // BORRAR aún no borra: lo confirma, en "¿NO?" (Clic: todavía se puede volver).
  if (respuesta() == RespuestaJuego::Borrar) {
    confirmacion_ = Carrusel(PAGINA_CONFIRMACION_OPCIONES, 0, false);
    ir_a(Pantalla::Confirmacion, r);
    r.vibracion = Vibracion::Clic;
    return r;
  }
  // CAMBIAR: Doble, como todo lo que no tiene vuelta atrás. Se queda aquí hasta que el
  // .ino reinicia.
  r.vibracion = Vibracion::Doble;
  r.cambiar_juego = true;
  return r;
}

Reaccion GestorPantallas::atender_confirmacion(const Entrada &e) {
  Reaccion r;
  if (e.tipo == TipoEntrada::Rueda || e.tipo == TipoEntrada::Deslizar) {
    r.vibracion = s_mover_carrusel(confirmacion_, e);
    return r;
  }
  // NO (o la pulsación larga): a FORMATO › JUEGO, con el mismo juego elegido (no a la
  // pregunta: lo que no se confirma no pasa, y desde JUEGO se vuelve a preguntar).
  if (e.tipo == TipoEntrada::PulsacionLarga || !confirmacion_si()) {
    ir_a(Pantalla::Formato, r);
    r.vibracion = Vibracion::Clic;
    return r;
  }
  // SÍ: Doble, como todo lo que no tiene vuelta atrás. Borrar el activo se queda aquí
  // hasta que el .ino reinicia; borrar otro vuelve a FORMATO › JUEGO (el .ino carga
  // después el catálogo sin él, y lo elegido vuelve al activo).
  r.vibracion = Vibracion::Doble;
  r.borrar_juego = true;
  if (!preguntado_activo_) ir_a(Pantalla::Formato, r);
  return r;
}

Reaccion GestorPantallas::cancelar_pregunta() {
  Reaccion r;
  if (pantalla_ != Pantalla::Pregunta && pantalla_ != Pantalla::Confirmacion &&
      pantalla_ != Pantalla::Cambiando) {
    return r;
  }
  juego_elegido_ = Carrusel(n_juegos_, juego_activo_, false);
  ir_a(Pantalla::Formato, r);
  return r;
}

Reaccion GestorPantallas::mostrar_cambiando(const EntradaCatalogo *e) {
  Reaccion r;
  if (pantalla_ != Pantalla::Pregunta && pantalla_ != Pantalla::Confirmacion) return r;
  s_copiar(cambiando_nombre_, sizeof cambiando_nombre_, e != nullptr ? e->nombre : "");
  ir_a(Pantalla::Cambiando, r);
  return r;
}

Reaccion GestorPantallas::atender_contadores(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      r.vibracion = s_vibracion(config_sumar(partida_.definicion(),
                                             contadores_partida_ ? edicion_partida_ : edicion_,
                                             fila_contador(), e.pasos));
      break;
    case TipoEntrada::Deslizar:
      r.vibracion = s_mover_carrusel(contadores_, e);
      break;
    case TipoEntrada::Toque:
      break;   // página con valor: tocar no hace nada (paso 53); se sale manteniendo
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      if (contadores_partida_) {
        // Paso 72.6: desde la pausa, aquí se aplica (decisión 1: al salir, no al girar) y se
        // vuelve a la pausa, con CONTADORES elegido.
        aplicar_activables(r);
        contadores_partida_ = false;
        armar_pausa(OpcionMenu::Contadores);
        ir_a(Pantalla::Pausa, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      // A FORMATO, en CONTADORES (formato_ no se ha tocado), sin guardar: eso es al salir
      // de FORMATO, con todo lo demás.
      ir_a(Pantalla::Formato, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

// Paso 72.6: pone en la partida en curso los activables de edicion_partida_. Qué cambia y en qué
// orden (lo apuntado, siempre antes de cambiar la config, con lo que se apaga aún activo):
//  1. cerrar_cambio(): lo de la rueda, a su grupo.
//  2. Cada marcador que se apaga: una marca con dueño pasa a NADIE con pasar_marca() (apunta el
//     "marker" y, si suma, el -2 al dueño: Catán resta la RUTA); un sí/no se quita a cada jugador
//     que lo tiene; un estado se quita. Cada uno con su "marker".
//  3. Cada contador que se apaga con alguna casilla distinta de su inicio: un "change" sin
//     atacante hasta el inicio, sin los efectos de la rueda (el comandante no devuelve vidas), y
//     "out"/"back" de quien cae o vuelve (con VENENO apagado, quien cayó por él vuelve).
//  4. Partida::poner_activables(), y los marcadores que quedan inactivos, vacíos (si no,
//     marcadores_validos() los tiraría todos al recargar).
//  5. nav_ se rehace con la config nueva (mismo jugador; si su contador ha desaparecido, el
//     principal) y TURNO ATRÁS se pierde hasta el próximo PASAR (la foto traería marcas de lo
//     apagado, o le faltaría el -2 de una marca que suma).
//  6. config_ recibe solo las filas cambiadas (lo preparado en FORMATO para la próxima partida se
//     queda), y se guarda todo ya.
// Sin cambios (mantener sin tocar nada), no hace nada.
void GestorPantallas::aplicar_activables(Reaccion &r) {
  const DefinicionJuego &def = partida_.definicion();
  const ConfigPartida antes = partida_.config();
  const ConfigPartida &quiere = edicion_partida_;
  const int n = config_activables(def);
  bool cambia = false;
  bool contador_cambia[CONTADORES_MAX] = {};
  bool marcador_cambia[MARCADORES_MAX] = {};
  for (int i = 0; i < n; i++) {
    const FilaFormato f = config_activable_fila(def, i);
    if (f.tipo == TipoFilaFormato::Contador && f.contador >= 0 && f.contador < CONTADORES_MAX) {
      contador_cambia[f.contador] = (antes.ajustes[f.contador] != 0) != (quiere.ajustes[f.contador] != 0);
      cambia = cambia || contador_cambia[f.contador];
    } else if (f.tipo == TipoFilaFormato::Marcador && f.marcador >= 0 && f.marcador < MARCADORES_MAX) {
      marcador_cambia[f.marcador] = config_marcador_activo(def, antes, f.marcador) !=
                                    config_marcador_activo(def, quiere, f.marcador);
      cambia = cambia || marcador_cambia[f.marcador];
    }
  }
  if (!cambia) return;

  cerrar_cambio();
  // 2. Los marcadores que se apagan.
  for (int m = 0; m < def.n_marcadores && m < MARCADORES_MAX; m++) {
    if (!marcador_cambia[m] || !config_marcador_activo(def, antes, m)) continue;
    switch (def.marcadores[m].tipo) {
      case TipoMarcador::Marca:
        pasar_marca(m, MARCADOR_NADIE, r);
        break;
      case TipoMarcador::SiNo:
        for (int j = 0; j < partida_.jugadores() && j < JUGADORES_MAX; j++) {
          if (!marcadores_tiene(def, marcas_, m, j)) continue;
          marcadores_alternar(def, marcas_, m, j);
          apuntar_marcador(m, j, -1, 0);
          r.marcador = m;
        }
        break;
      case TipoMarcador::Estado:
        if (marcadores_quitar(def, marcas_, m)) {
          apuntar_marcador(m, -1, -1, -1);
          r.marcador = m;
        }
        break;
    }
  }
  // 3. Los contadores que se apagan, a su inicio (de uno en uno, para saber cuál hace volver).
  for (int k = 0; k < def.n_contadores && k < CONTADORES_MAX; k++) {
    if (!contador_cambia[k] || antes.ajustes[k] == 0) continue;
    const int inicio = config_contador_inicio(def, antes, k);
    const uint8_t en_pie = en_juego();
    for (int j = 0; j < partida_.jugadores() && j < JUGADORES_MAX; j++) {
      EstadoJugador e = partida_.jugador(j).estado();
      const int casillas = def.contadores[k].por_rival ? JUGADORES_MAX : 1;
      for (int c = 0; c < casillas; c++) {
        if (def.contadores[k].por_rival && (c == j || c >= partida_.jugadores())) continue;
        const int v = e.valores[k][c];
        if (v == inicio) continue;
        e.valores[k][c] = inicio;
        Evento ev = evento_ahora(TipoEvento::Cambio);
        ev.jugador = static_cast<int8_t>(j);
        ev.contador = static_cast<int8_t>(k);
        ev.rival = static_cast<int8_t>(def.contadores[k].por_rival ? c : -1);
        ev.delta = inicio - v;
        ev.valor = static_cast<int16_t>(inicio);
        // Se apunta ya: el orden dentro del instante es el de la lectura (cambio, luego fuera/vuelve).
        apuntar(ev);
        cambios_turno_++;
      }
      partida_.restaurar(j, e);
    }
    const uint8_t ahora = en_juego();
    for (int j = 0; j < partida_.jugadores() && j < JUGADORES_MAX; j++) {
      const bool a = (en_pie >> j) & 1u, b = (ahora >> j) & 1u;
      if (a == b) continue;
      Evento f = evento_ahora(b ? TipoEvento::Vuelve : TipoEvento::Fuera);
      f.jugador = static_cast<int8_t>(j);
      f.contador = static_cast<int8_t>(k);
      apuntar(f);
    }
  }
  // 4. La config de la partida, y lo inactivo, vacío.
  partida_.poner_activables(quiere);
  for (int m = 0; m < MARCADORES_MAX; m++) {
    if (m < def.n_marcadores && config_marcador_activo(def, partida_.config(), m)) continue;
    const bool sino = m < def.n_marcadores && def.marcadores[m].tipo == TipoMarcador::SiNo;
    marcas_.v[m] = sino ? 0 : MARCADOR_NADIE;
  }
  marcas_instantanea_ = marcas_;
  capsulas_marca_ = {};   // las de una marca apagada no se enseñan al volver
  // 5. La rejilla y TURNO ATRÁS.
  const int jugador = nav_.jugador();
  const int contador = nav_.contador().indice;
  nav_ = Navegacion(def, partida_.config());
  nav_.elegir_jugador(jugador);
  nav_.elegir_contador(contador);
  turnos_.olvidar_anterior();
  comprobar_fin(r);
  // 6. config_: solo las filas cambiadas.
  for (int k = 0; k < CONTADORES_MAX; k++) {
    if (contador_cambia[k]) config_.ajustes[k] = quiere.ajustes[k] != 0 ? 1 : 0;
  }
  for (int m = 0; m < MARCADORES_MAX; m++) {
    if (!marcador_cambia[m]) continue;
    const uint8_t bit = static_cast<uint8_t>(1u << m);
    config_.marcadores = static_cast<uint8_t>(config_marcador_activo(def, quiere, m)
                                                  ? (config_.marcadores | bit)
                                                  : (config_.marcadores & ~bit));
  }
  r.partida_cambiada = true;
  r.activables_cambiados = true;
  r.guardar_partida_ya = true;
  r.guardar_config = true;
}

Reaccion GestorPantallas::atender_jugadores(const Entrada &e) {
  Reaccion r;
  const int j = jugador_formato();
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      if (j < 0) {
        // CUÁNTOS: el número, con tope, como la página JUGADORES de antes del paso 62. Al
        // cambiar, el carrusel se rehace (una página por jugador) y se queda en CUÁNTOS; la
        // config se normaliza (un nombre repetido del que entra se queda sin él).
        const int antes = edicion_.jugadores;
        r.vibracion = s_vibracion(config_sumar(partida_.definicion(), edicion_,
                                               {TipoFilaFormato::Jugadores}, e.pasos));
        edicion_ = config_normalizada(partida_.definicion(), edicion_);
        if (edicion_.jugadores != antes) jugadores_ = Carrusel(1 + edicion_.jugadores, 0, false);
        break;
      }
      // En un jugador (paso 64), nada: su página lleva a otra (NOMBRE y COLOR).
      break;
    case TipoEntrada::Deslizar:
      r.vibracion = s_mover_carrusel(jugadores_, e);
      break;
    case TipoEntrada::Toque:
      // En un jugador, entra en él, en NOMBRE (paso 64). En CUÁNTOS, que tiene valor, nada
      // (paso 53).
      if (j >= 0) abrir_jugador(j, JUGADOR_PAGINA_NOMBRE, r);
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      // A FORMATO, en JUGADORES (formato_ no se ha tocado), sin guardar: eso es al salir
      // de FORMATO, con todo lo demás.
      ir_a(Pantalla::Formato, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

bool GestorPantallas::nombre_de_otro(int j, const char *n) const {
  if (n == nullptr || n[0] == '\0') return false;
  for (int k = 0; k < edicion_.jugadores && k < JUGADORES_MAX; k++) {
    if (k != j && nombre_igual(edicion_.nombres[k], n)) return true;
  }
  return false;
}

void GestorPantallas::preparar_nombres() {
  const char *actual = edicion_.nombres[nombre_jugador_];
  // El actual (si tiene), los de siempre que no son él ni los lleva otro que juega, SIN NOMBRE
  // y, detrás, NUEVO.
  int n = 0;
  if (actual[0] != '\0') nombre_copiar(nombre_opciones_[n++], actual);
  for (int i = 0; i < NOMBRES_RECIENTES && n < NOMBRE_OPCIONES_MAX - 2; i++) {
    const char *reciente = recientes_.n[i];
    if (reciente[0] == '\0' || nombre_igual(reciente, actual)) continue;
    if (nombre_de_otro(nombre_jugador_, reciente)) continue;
    nombre_copiar(nombre_opciones_[n++], reciente);
  }
  const int sin_nombre = n;
  nombre_vaciar(nombre_opciones_[n++]);
  n_nombre_opciones_ = n;
  // En el actual (el primero) o, sin él, en SIN NOMBRE.
  nombre_sel_ = Carrusel(n + 1, actual[0] != '\0' ? 0 : sin_nombre, false);
}

void GestorPantallas::abrir_jugador(int j, int p, Reaccion &r) {
  nombre_jugador_ = std::clamp(j, 0, JUGADORES_MAX - 1);
  preparar_nombres();
  jugador_ = Carrusel(JUGADOR_PAGINAS, std::clamp(p, 0, JUGADOR_PAGINAS - 1), false);
  ir_a(Pantalla::Jugador, r);
  r.vibracion = Vibracion::Clic;
}

const char *GestorPantallas::nombre_opcion() const {
  const int k = nombre_sel_.seleccion();
  return k < n_nombre_opciones_ ? nombre_opciones_[k] : nullptr;
}

void GestorPantallas::volver_a_jugador(Reaccion &r) {
  jugadores_ = Carrusel(1 + edicion_.jugadores, 1 + nombre_jugador_, false);
  ir_a(Pantalla::Jugadores, r);
  r.vibracion = Vibracion::Clic;
}

Reaccion GestorPantallas::atender_jugador(const Entrada &e) {
  Reaccion r;
  const bool en_color = jugador_en_color();
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      if (en_color) {
        // COLOR: siempre da la vuelta (nunca Tope): Clic si cambia, nada con 0 pasos.
        r.vibracion = s_vibracion(config_color_sumar(edicion_, nombre_jugador_, e.pasos));
      } else {
        r.vibracion = s_vibracion(nombre_sel_.mover(e.pasos));   // NOMBRE: con tope
      }
      break;
    case TipoEntrada::Deslizar:
      // Entre NOMBRE y COLOR. Lo elegido en NOMBRE sin ponerlo se olvida: al volver, el actual.
      r.vibracion = s_mover_carrusel(jugador_, e);
      if (jugador_en_color() != en_color) preparar_nombres();
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::Toque: {
      // En COLOR, que tiene valor, nada (paso 53). En NOMBRE, elige: NUEVO abre la recreativa,
      // vacía; los demás se ponen (Clic) y se sigue en NOMBRE, con ese ya como el actual.
      if (en_color) break;
      const char *opcion = nombre_opcion();
      if (opcion == nullptr) {
        escribir_.empezar();
        repetido_ = false;
        ir_a(Pantalla::Escribir, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      nombre_copiar(edicion_.nombres[nombre_jugador_], opcion);
      edicion_ = config_normalizada(partida_.definicion(), edicion_);
      preparar_nombres();
      r.vibracion = Vibracion::Clic;
      break;
    }
    case TipoEntrada::PulsacionLarga:
      volver_a_jugador(r);   // a su página de JUGADORES, sin cambiar nada más
      break;
  }
  return r;
}

Reaccion GestorPantallas::atender_escribir(const Entrada &e) {
  Reaccion r;
  repetido_ = false;   // el aviso dura hasta la siguiente entrada
  switch (e.tipo) {
    case TipoEntrada::Rueda: {
      // La letra de la casilla activa, con vuelta (Clic). Si no cabe ninguna otra, Doble (un
      // tope); en OK, nada.
      const ResultadoAjuste a = escribir_.girar(e.pasos, ancho_);
      if (a == ResultadoAjuste::Cambio) {
        r.vibracion = Vibracion::Clic;
      } else if (e.pasos != 0 && !escribir_.en_ok()) {
        r.vibracion = Vibracion::Doble;
      }
      break;
    }
    case TipoEntrada::Deslizar:
    case TipoEntrada::Arrastre:
      break;
    case TipoEntrada::Toque: {
      if (escribir_.avanzar()) {
        r.vibracion = Vibracion::Clic;
        break;
      }
      // OK: vacío es SIN NOMBRE; el de otro que juega, Doble y REPETIDO (se queda); si no, se
      // pone, se apunta en los de siempre y se vuelve a NOMBRE (paso 64), en él.
      char n[NOMBRE_TAM];
      escribir_.nombre(n);
      if (nombre_de_otro(nombre_jugador_, n)) {
        repetido_ = true;
        r.vibracion = Vibracion::Doble;
        break;
      }
      nombre_copiar(edicion_.nombres[nombre_jugador_], n);
      edicion_ = config_normalizada(partida_.definicion(), edicion_);
      if (nombres_recordar(recientes_, n)) recientes_cambiados_ = true;
      abrir_jugador(nombre_jugador_, JUGADOR_PAGINA_NOMBRE, r);
      break;
    }
    case TipoEntrada::PulsacionLarga:
      // A la casilla anterior, sin borrar; desde la primera, a NOMBRE sin cambiar nada.
      if (escribir_.retroceder()) {
        r.vibracion = Vibracion::Clic;
      } else {
        abrir_jugador(nombre_jugador_, JUGADOR_PAGINA_NOMBRE, r);
      }
      break;
  }
  return r;
}

Reaccion GestorPantallas::atender_ajustes(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda: {
      const int brillo_antes = edicion_ajustes_.brillo;
      const bool bluetooth_antes = edicion_ajustes_.bluetooth;
      r.vibracion = s_vibracion(ajustes_sumar(edicion_ajustes_, fila_ajustes(), e.pasos));
      r.bluetooth_cambiado = edicion_ajustes_.bluetooth != bluetooth_antes;
      // Solo si de verdad ha cambiado el brillo: contra un tope no hay nada que repintar
      // en la luz. ATENUAR, APAGAR, BATERÍA e IDIOMA no tocan el brillo, así que con ellos
      // queda false. En VERSIÓN, ajustes_sumar da SinCambio: ni vibra ni cambia nada.
      r.luz_cambiada = edicion_ajustes_.brillo != brillo_antes;
      break;
    }
    case TipoEntrada::Deslizar:
      r.vibracion = s_mover_carrusel(filas_ajustes_, e);
      break;
    case TipoEntrada::Toque:
      // Páginas con valor y VERSIÓN, que solo informa: tocar no hace nada (paso 53). IMPRESORA
      // (Scrolls, fases 4 y 5): tocar busca una (la que encuentre sustituye a la recordada).
      if (fila_ajustes() == AjustePantalla::Impresora && !imp_buscando_) {
        imp_buscando_ = true;
        imp_fallo_ = FalloTrabajo::Ninguno;
        r.buscar_impresora = true;
        r.vibracion = Vibracion::Clic;
      }
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      // Se vuelve al menú con DISPOSITIVO aún elegida (menu_ no se ha tocado; así no
      // depende de ello).
      if (!(edicion_ajustes_ == ajustes_)) {
        ajustes_ = edicion_ajustes_;   // en rango: ajustes_sumar los normaliza
        r.guardar_ajustes = true;
      }
      elegir_en_menu(OpcionMenu::Dispositivo);
      ir_a(Pantalla::MenuPrincipal, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

Reaccion GestorPantallas::atender_herramientas(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
    case TipoEntrada::Deslizar:
      r.vibracion = s_mover_carrusel(herramientas_, e);
      break;
    case TipoEntrada::Toque:
      // Cada visita empieza sin tiradas (paso 36): lo que salió en la anterior era de
      // otra jugada, y verlo al volver confundiría ("¿esto acaba de salir?"). El pie dice
      // "TOCA PARA TIRAR" y las últimas solo cuentan lo de esta visita. El dado elegido y
      // cuántos a la vez (dados_, cuantos_) sí se recuerdan: lo normal es querer el mismo.
      dado_resultado_ = 0;
      ultimas_.borrar();
      moneda_lanzada_ = false;
      moneda_ = LadoMoneda::Cara;
      tirada_por_ver_ = false;
      switch (herramienta(herramientas_.seleccion())) {
        case OpcionMenu::Dado: ir_a_dado(Pantalla::Herramientas, r); break;
        case OpcionMenu::Moneda: ir_a(Pantalla::Moneda, r); break;
        case OpcionMenu::Sorteo: ir_a_sorteo(Pantalla::Herramientas, r); break;
        case OpcionMenu::Scrolls:
          // Scrolls, fases 4 y 5: sin ninguno no hay adónde ir (la página dice que se crean en la
          // web).
          if (scrolls() <= 0) {
            r.vibracion = Vibracion::Doble;
            return r;
          }
          ir_a_scrolls(Pantalla::Herramientas, r);
          break;
        default: return r;   // no está en HERRAMIENTAS
      }
      r.vibracion = Vibracion::Clic;
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      elegir_en_menu(OpcionMenu::Herramientas);   // ya lo estaba; así no depende de ello
      ir_a(Pantalla::MenuPrincipal, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

// Las herramientas de s_herramientas que salen con o sin QUIÉN EMPIEZA (paso 85.4: con 1 jugador no
// hay a quién sortear), y la i-ésima.
static int s_n_herramientas(bool con_sorteo) { return s_tam(s_herramientas) - (con_sorteo ? 0 : 1); }
static OpcionMenu s_herramienta(int i, bool con_sorteo) {
  for (const OpcionMenu o : s_herramientas) {
    if (o == OpcionMenu::Sorteo && !con_sorteo) continue;
    if (i-- == 0) return o;
  }
  return s_herramientas[0];
}

OpcionMenu GestorPantallas::herramienta(int i) const {
  // El carrusel de ahora: de 4 (con QUIÉN EMPIEZA) o de 3.
  return s_herramienta(i, herramientas_.opciones() == s_tam(s_herramientas));
}

// Pone el carrusel de HERRAMIENTAS en o (o en la primera, si ya no está), con las opciones que
// valen con los jugadores de sorteo_config().
void GestorPantallas::herramientas_poner(OpcionMenu o) {
  const bool con_sorteo = sorteo_config().jugadores >= MESA_JUGADORES_MIN;
  int k = 0;
  for (int i = 0; i < s_n_herramientas(con_sorteo); i++) {
    if (s_herramienta(i, con_sorteo) == o) k = i;
  }
  herramientas_ = Carrusel(s_n_herramientas(con_sorteo), k, false);
}


Reaccion GestorPantallas::atender_dado(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
    case TipoEntrada::Deslizar: {
      // Arriba, abajo y la rueda cambian de dado; a los lados (paso 74.2), cuántos a la vez:
      // con el dedo hacia la izquierda (Direccion::Derecha, "siguiente": el receptor invierte el
      // eje, ver receptor_tactil.cpp), uno más y hacia la derecha uno menos, con tope y Doble en
      // 1 y 4.
      const int antes = dados_.seleccion();
      const int antes_cuantos = cuantos_.seleccion();
      if (e.tipo == TipoEntrada::Deslizar && (e.direccion == Direccion::Izquierda ||
                                              e.direccion == Direccion::Derecha)) {
        r.vibracion = s_vibracion(cuantos_.mover(e.direccion == Direccion::Derecha ? 1 : -1));
      } else {
        r.vibracion = s_mover_carrusel(dados_, e);
      }
      // Solo si de verdad ha cambiado (dando vueltas enteras puede seguir en el mismo): un 17
      // de un D20 no dice nada de un D6 ni de 3 dados, así que se borran la tirada y las
      // últimas.
      if (dados_.seleccion() != antes || cuantos_.seleccion() != antes_cuantos) {
        dado_resultado_ = 0;
        ultimas_.borrar();
        tirada_por_ver_ = false;   // ya no queda nada por ver (el .ino corta la animación)
      }
      break;
    }
    case TipoEntrada::Toque:
      // Con la tirada anterior aún sin ver (se estaba animando), esta la sustituye en las
      // últimas: nadie vio la primera.
      dado_resultado_ = dados_tirar(dado(), dados(), fuente_, resultados_);
      if (tirada_por_ver_) {
        ultimas_.cambiar_ultima(dado_resultado_);
      } else {
        ultimas_.apuntar(dado_resultado_);
      }
      tirada_por_ver_ = true;   // hasta que acabe la animación (tirada_vista())
      // Sin vibración: con tirada, el .ino anima el resultado y da un clic por
      // fotograma y el Doble al final, cuando se ve (así se nota sin mirar).
      r.tirada = true;
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      if (volver_dado_ == Pantalla::Herramientas) {
        herramientas_poner(OpcionMenu::Dado);
      }
      ir_a(volver_dado_, r);
      tirada_por_ver_ = false;   // el .ino corta la animación; al volver se empieza de cero
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

Reaccion GestorPantallas::atender_moneda(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
    case TipoEntrada::Deslizar:
      break;   // no hay nada que elegir
    case TipoEntrada::Toque:
      moneda_ = moneda_lanzar(fuente_);
      moneda_lanzada_ = true;
      // Las fichas (paso 74.5): como el pie del dado, con la que rueda aún sin ver.
      if (tirada_por_ver_) {
        ultimas_.cambiar_ultima(moneda_ == LadoMoneda::Cara ? 1 : 0);
      } else {
        ultimas_.apuntar(moneda_ == LadoMoneda::Cara ? 1 : 0);
      }
      tirada_por_ver_ = true;
      r.tirada = true;   // como en el dado: sin vibración, la da la animación
      break;
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      herramientas_poner(OpcionMenu::Moneda);
      ir_a(Pantalla::Herramientas, r);
      tirada_por_ver_ = false;   // como en el dado
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

void GestorPantallas::ir_a_dado(Pantalla volver, Reaccion &r) {
  // Sin tiradas (paso 36), con el dado de la otra vez.
  dado_resultado_ = 0;
  ultimas_.borrar();
  tirada_por_ver_ = false;
  volver_dado_ = volver;
  ir_a(Pantalla::Dado, r);
}

void GestorPantallas::ir_a_scrolls(Pantalla volver, Reaccion &r) {
  // Paso 80: la lista, en el primero y sin abrir, y adónde vuelve mantener en ella.
  scroll_sel_ = Carrusel(scrolls(), 0, false);
  scroll_abierto_ = false;
  pagina_scroll_ = Carrusel(1, 0, false);
  volver_scrolls_ = volver;
  ir_a(Pantalla::Scrolls, r);
}

void GestorPantallas::volver_de_scrolls(Reaccion &r) {
  if (volver_scrolls_ == Pantalla::Partida) {
    ir_a(Pantalla::Partida, r);
    return;
  }
  herramientas_poner(OpcionMenu::Scrolls);
  ir_a(Pantalla::Herramientas, r);
}

void GestorPantallas::ir_a_sorteo(Pantalla volver, Reaccion &r) {
  // Sin memoria entre visitas (como las tiradas, paso 36): cada vez, "?". Desde la partida
  // (AL AZAR, paso 57.9), solo los que siguen en pie; desde HERRAMIENTAS, todos.
  sorteo_.empezar(sorteo_config().jugadores,
                  volver == Pantalla::Partida ? en_juego() : SORTEO_TODOS);
  volver_sorteo_ = volver;
  sorteo_turno_ = false;
  ir_a(Pantalla::Sorteo, r);
}

void GestorPantallas::ir_a_sorteo_turno(Reaccion &r) {
  // Todos (la partida empieza: nadie ha perdido), en "?". Mantener no vuelve atrás: empieza el
  // propuesto (decisión 6a).
  sorteo_.empezar(partida_.jugadores(), SORTEO_TODOS);
  volver_sorteo_ = Pantalla::Partida;
  sorteo_turno_ = true;
  ir_a(Pantalla::Sorteo, r);
}

void GestorPantallas::ir_a_quien_empieza(Reaccion &r) {
  if (partida_.jugadores() < MESA_JUGADORES_MIN) {
    empezar_turno(0, r);
    return;
  }
  ir_a_sorteo_turno(r);
}

void GestorPantallas::empezar_turno(int j, Reaccion &r) {
  if (j < 0 || j >= partida_.jugadores()) j = 0;
  turnos_.empezar(j, ahora_);
  sorteo_turno_ = false;
  {
    Evento e = evento_ahora(TipoEvento::Empieza);   // paso 60
    e.jugador = static_cast<int8_t>(j);
    apuntar(e);
  }
  // La partida se abre en el que empieza, en VIDAS.
  nav_.ir_al_inicio();
  nav_.elegir_jugador(j);
  arriba_ = nav_.jugador();   // paso 69.6: en FOCO, arriba el que empieza
  ir_a(Pantalla::Partida, r);
  r.turno = true;
  r.guardar_partida_ya = true;   // con su turno: si se apaga ya, al volver sigue el T1
}

Reaccion GestorPantallas::atender_sorteo(const Entrada &e) {
  Reaccion r;
  switch (e.tipo) {
    case TipoEntrada::Rueda:
      // Girando, nada (mover() da SinCambio): el sorteo ya está decidido. Con el resultado dado
      // tampoco se cambia (paso 74.6): Doble.
      if (sorteo_.resuelto()) {
        r.vibracion = Vibracion::Doble;
        r.sorteo_cerrado = true;
        break;
      }
      r.vibracion = s_vibracion(sorteo_.mover(e.pasos));
      break;
    case TipoEntrada::Deslizar:
      break;   // una sola página
    case TipoEntrada::Toque: {
      if (sorteo_.estado() == EstadoSorteo::Girando) break;   // tocar durante el giro: nada
      const int t = ruleta_toque(sorteo_.jugadores(), e.x, e.y);
      if (t == RULETA_CENTRO) {
        if (sorteo_.resuelto() && sorteo_turno_) {
          // Quién empieza (paso 59), ya sorteado (paso 74.6): el centro confirma y empieza.
          sorteo_.confirmar();
          r.vibracion = Vibracion::Doble;
          empezar_turno(sorteo_.elegido(), r);
        } else if (sorteo_.sortear(fuente_)) {
          // Sin vibración: con sorteo, el .ino anima el giro, un clic por paso y Doble al parar.
          // Ya sorteado en HERRAMIENTAS o AL AZAR, vuelve a sortear.
          r.sorteo = true;
        }
      } else if (t >= 0 && sorteo_.resuelto()) {
        // Con el resultado dado, las fichas no hacen nada (los eliminados, ni eso).
        if (sorteo_.en_juego(t)) {
          r.vibracion = Vibracion::Doble;
          r.sorteo_cerrado = true;
        }
      } else if (t >= 0 && t == sorteo_.elegido()) {
        if (sorteo_.confirmar()) {
          r.vibracion = Vibracion::Doble;   // confirmado a mano
          if (sorteo_turno_) {
            // Quién empieza (paso 59): el T1 es suyo, y la partida se abre en él.
            empezar_turno(t, r);
          } else if (volver_sorteo_ == Pantalla::Partida) {
            // Desde AL AZAR (paso 57, decisión 5): de vuelta a la partida, sin tocar la
            // navegación ni el turno (paso 59, decisión 7).
            ir_a(Pantalla::Partida, r);
          }
        }
      } else if (t >= 0 && sorteo_.elegir(t)) {
        r.vibracion = Vibracion::Clic;
      }
      break;
    }
    case TipoEntrada::Arrastre:
      break;   // solo en la partida (paso 58)
    case TipoEntrada::PulsacionLarga:
      if (sorteo_turno_) {
        // Quién empieza (paso 59, decisión 6a): empieza el propuesto (o el que va a salir, si
        // gira), o J1 en "?". Clic: no se ha confirmado nada.
        empezar_turno(sorteo_.elegido() >= 0 ? sorteo_.elegido() : 0, r);
        r.vibracion = Vibracion::Clic;
        break;
      }
      if (volver_sorteo_ == Pantalla::Herramientas) {
        herramientas_poner(OpcionMenu::Sorteo);
      }
      ir_a(volver_sorteo_, r);
      r.vibracion = Vibracion::Clic;
      break;
  }
  return r;
}

TextosTirada GestorPantallas::textos_tirada() const {
  if (pantalla_ == Pantalla::Moneda) {
    return moneda_textos(moneda_lanzada_, moneda_, ultimas_, tirada_por_ver_ ? 1 : 0, idioma());
  }
  // El pie no enseña la tirada en curso: la última de las apuntadas, mientras rueda.
  return dado_textos(dado(), dados(), dado_resultado_ > 0 ? resultados_ : nullptr, ultimas_,
                     tirada_por_ver_ ? 1 : 0, idioma());
}

PaginaMenu GestorPantallas::pagina() const {
  // La pista "gira el borde" (paso 53.7) en las páginas con flechas: siempre desde el paso
  // 60.1 (antes dependía de un ajuste).
  PaginaMenu p = pagina_sin_pista();
  pagina_poner_pista(p);
  return p;
}

PaginaMenu GestorPantallas::pagina_sin_pista() const {
  switch (pantalla_) {
    case Pantalla::Herramientas: {
      const DefinicionJuego &def = partida_.definicion();
      const bool hay_juego = def.id != nullptr && def.id[0] != '\0';
      return pagina_herramientas(herramienta(herramientas_.seleccion()), dado(),
                                 sorteo_config().jugadores, herramientas_, idioma(), dados(),
                                 hay_juego ? juego_texto(def.nombre) : nullptr, scrolls(), ancho_);
    }
    case Pantalla::Scrolls: {
      if (scrolls() <= 0) break;   // no debería pasar: poner_scrolls() vuelve a HERRAMIENTAS
      const int k = std::min(scroll_elegido(), scrolls() - 1);
      if (!scroll_abierto_) {
        // Paso 84.2: la columna de puntos, como los demás menús (con más de 5, la ventana).
        PaginaMenu lista = pagina_scroll_lista(scrolls_->s[k], idioma(), ancho_);
        lista.opciones = scrolls();
        lista.seleccion = k;
        return lista;
      }
      // 0.83.0: COPIAS o la página de un campo, con un punto por página si hay más de una.
      const CamposScroll *cs = campos_de(k);
      const int campo = cs != nullptr ? campo_de_pagina(*cs, pagina_scroll_.seleccion()) : -1;
      PaginaMenu p = campo >= 0 ? pagina_scroll_campo(scrolls_->s[k], cs->c[campo],
                                                      valores_[campo], idioma(), ancho_)
                                : pagina_scroll_copias(scrolls_->s[k], copias(), idioma(), ancho_);
      if (pagina_scroll_.opciones() > 1) {
        p.opciones = pagina_scroll_.opciones();
        p.seleccion = pagina_scroll_.seleccion();
      }
      return p;
    }
    case Pantalla::Imprimiendo:
      if (impresion_.fin == FinTrabajo::Fallo) {
        return pagina_scroll_fallo(impresion_.fallo, imp_nombre_, idioma(), ancho_);
      }
      return pagina_scroll_imprimiendo(impreso_, impresion_.fase, impresion_.copia,
                                       impresion_.copias, impresion_.progreso, impresion_.valor,
                                       idioma(), ancho_);
    case Pantalla::Formato:
      if (fila_formato().tipo == TipoFilaFormato::Juego) {
        return pagina_juego(juego_nombre(juego_elegido()), formato_, juego_elegido_,
                            idioma());
      }
      return pagina_formato(partida_.definicion(), fila_formato(), edicion_, formato_,
                            idioma());
    case Pantalla::Contadores:
      return pagina_formato(partida_.definicion(), fila_contador(), config_en_edicion(), contadores_,
                            idioma());
    case Pantalla::NuevaPartida:
      return pagina_nueva_partida(partida_.definicion(), fila_nueva_partida(), edicion_, nueva_,
                                  idioma());
    case Pantalla::Jugadores:
      if (jugador_formato() < 0) {
        return pagina_cuantos(partida_.definicion(), edicion_, jugadores_, idioma());
      }
      return pagina_jugador(jugador_formato(), edicion_, jugadores_, idioma());
    case Pantalla::Jugador:
      if (jugador_en_color()) {
        return pagina_color_jugador(nombre_jugador_, edicion_, jugador_, idioma());
      }
      return pagina_nombre_jugador(nombre_jugador_, edicion_.colores[nombre_jugador_],
                                   nombre_opcion(), nombre_sel_, jugador_, idioma());
    case Pantalla::Escribir:
      return pagina_escribir(nombre_jugador_, edicion_.colores[nombre_jugador_],
                             escribir_.casillas(), escribir_.activa(), repetido_, idioma());
    case Pantalla::Dispositivo:
      if (fila_ajustes() == AjustePantalla::Version) {
        // VERSIÓN (paso 60.1): con el nombre y la versión del juego activo; sin juego (la
        // definición vacía, sin id), solo la de Orbe.
        const DefinicionJuego &def = partida_.definicion();
        const bool hay_juego = def.id != nullptr && def.id[0] != '\0';
        return pagina_version(hay_juego ? juego_texto(def.nombre) : nullptr,
                              def.version, filas_ajustes_, idioma());
      }
      if (fila_ajustes() == AjustePantalla::Impresora) {
        return pagina_impresora(imp_nombre_, imp_buscando_, imp_fallo_, filas_ajustes_, idioma());
      }
      return pagina_ajustes(fila_ajustes(), edicion_ajustes_, filas_ajustes_, idioma(), ble_nombre_,
                            ble_conectada_);
    case Pantalla::Pausa:
      return pagina_pausa(pausa_ops_[pausa_.seleccion()], pausa_,
                          idioma(), turnos_.anterior_juega(), turnos_.anterior_numero(),
                          pausa_ops_[pausa_.seleccion()] == OpcionMenu::Historial
                              ? (historial_ != nullptr ? historial_->cambios() : 0)
                              : cambios_turno_);
    case Pantalla::Pregunta:
      return pagina_pregunta(respuesta(), juego_preguntado_nombre(),
                             pregunta_con_aviso(), respuesta_, idioma());
    case Pantalla::Confirmacion:
      return pagina_confirmacion(juego_preguntado_nombre(), confirmacion_con_aviso(),
                                 confirmacion_, idioma());
    case Pantalla::Recibido: return pagina_recibido(recibido_nombre_, idioma());
    case Pantalla::Cambiando: return pagina_cambiando(cambiando_nombre_, idioma());
    case Pantalla::Conectar: return pagina_conectar(idioma());
    case Pantalla::FinPartida:
      // Los colores del ganador, los de la partida (no los de FORMATO, que pueden
      // haber cambiado desde que empezó).
    {
      // Con los turnos y lo que ha durado (paso 59.10; sin TURNOS, solo la duración).
      char duracion[FORMATO_TURNOS_FIN_TAM];
      formato_turnos_fin(partida_.config().turnos && turnos_.empezado(), turnos_.numero(),
                         turnos_.partida_ms(ahora_), idioma(), duracion);
      PaginaMenu p = pagina_fin(s_fin[fin_.seleccion()], partida_resultado(partida_),
                                partida_.config(), fin_, idioma(), duracion,
                                historial_ != nullptr ? historial_->cambios() : 0, ancho_);
      // Paso 60.9: RESULTADO con la mini gráfica, si la hay; de subtítulo, solo la duración.
      if (s_fin[fin_.seleccion()] == OpcionMenu::Resultado && grafica(nullptr).hay) {
        p.grafica = true;
        snprintf(p.texto, sizeof p.texto, "%s", duracion);
        p.texto2[0] = '\0';
      }
      return p;
    }
    default:
      break;
  }
  // El resto (la partida, el dado y la moneda tienen sus vistas): el menú principal.
  return pagina_principal(partida_.definicion(), opcion_menu(), config_, menu_, idioma());
}

bool GestorPantallas::poner_color(int j, int color) {
  ConfigPartida nueva = config_;
  if (!config_color_poner(nueva, j, color)) return false;
  config_color_poner(config_, j, color);
  config_color_poner(edicion_, j, color);
  config_ = config_normalizada(partida_.definicion(), config_);
  edicion_ = config_normalizada(partida_.definicion(), edicion_);
  return true;
}

void GestorPantallas::poner_nombre(int j, const char *nombre) {
  if (j < 0 || j >= JUGADORES_MAX || nombre == nullptr) return;
  nombre_copiar(config_.nombres[j], nombre);
  config_ = config_normalizada(partida_.definicion(), config_);
  nombre_copiar(edicion_.nombres[j], nombre);
  edicion_ = config_normalizada(partida_.definicion(), edicion_);
  if (nombre[0] != '\0' && nombres_recordar(recientes_, nombre)) recientes_cambiados_ = true;
}
