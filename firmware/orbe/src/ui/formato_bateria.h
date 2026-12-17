// formato_bateria.h — Reglas de cómo se presenta la batería (icono, % y color, y cómo
// vibran sus avisos), sin LVGL.
// Las usa vista_bateria y, como no dependen de nada, se prueban en el PC (pruebas/).
// Parte de lo que ha decidido MedidorBateria (app/bateria) y solo traduce: qué icono, de
// qué color y si va el %. Qué símbolo de LVGL y qué tono exacto, lo decide la vista.

#pragma once

#include <stddef.h>
#include "../app/bateria.h"

// Qué icono se pinta. De Vacia a Llena van seguidos, como el nivel (0..4) de
// EstadoBateria: Vacia + nivel. Ninguno: aún no se sabe nada (al arrancar).
enum class IconoBateria { Ninguno, Vacia, Nivel1, Nivel2, Nivel3, Llena, Usb };

// Color del indicador. La vista decide el tono exacto de cada uno.
enum class ColorBateria { Normal, Baja, Critica };

// Bytes del texto del %: "100%" ocupa 5 con el '\0' (un uint8_t, como mucho "255%").
constexpr size_t FORMATO_BATERIA_TAM = 5;

// Lo que hay que pintar. Se compara entero (también el texto) para repintar solo si
// cambia algo.
struct IndicadorBateria {
  IconoBateria icono = IconoBateria::Ninguno;
  ColorBateria color = ColorBateria::Normal;
  char porcentaje[FORMATO_BATERIA_TAM] = "";   // "93%", o "" (USB, BATERÍA: NO sin
                                               // batería crítica o sin dato)

  bool operator==(const IndicadorBateria &o) const;
};

// Cómo se presenta el estado e:
// - en_partida (la pantalla de la partida, en cualquier vista): nada, ni el icono, ni el
//   USB, ni la crítica (paso 55: la batería sale de la partida y su sitio es del centro de
//   la mesa y, en UNO, LISTA y FOCO, del botón del menú radial, paso 57). Los avisos siguen
//   vibrando (bateria_vibracion no mira la pantalla); el % se ve en el centro del menú radial
//   (en_partida false) y la crítica, en el icono del botón (ui/centro_mesa, centro_alerta).
// - Sin USB ni % todavía: nada (Ninguno, sin texto).
// - Con USB: el símbolo USB, en el color normal y sin %.
// - Si no: el icono del nivel, en rojo si es crítica, en ámbar si es baja y, si no, en el
//   normal; y el % ("93%").
// con_porcentaje es el ajuste BATERÍA (AjustesPantalla::bateria_porcentaje). Con NO
// (false) no se pinta nada (Ninguno, sin texto: ni el icono, ni el USB, ni el ámbar de
// la batería baja), salvo la batería crítica, que se ve siempre igual que con SÍ (icono
// rojo y %) para que el aviso no dependa de un ajuste.
IndicadorBateria formato_bateria(const EstadoBateria &e, bool en_partida,
                                 bool con_porcentaje = true);

// Cómo vibra un aviso de batería (paso 36). El .ino lo traduce: Baja, una vibración larga
// (haptica_larga()); Critica, dos seguidas (haptica_alerta()).
enum class VibracionBateria { Ninguna, Baja, Critica };

// Si vibra el aviso a (el de MedidorBateria::tomar_aviso(), que da cada uno una vez al
// cruzar su umbral) con el estado e. porcentaje_visible es el ajuste BATERÍA, como
// con_porcentaje en formato_bateria(), y sigue su misma regla:
// - Sin aviso, o con USB (cargando), Ninguna.
// - Baja, solo con BATERÍA: SÍ: con NO tampoco se ve el ámbar, y quien lo ha elegido no
//   quiere que la batería le distraiga.
// - Critica, siempre (también con NO): igual que se ve en rojo aunque el ajuste diga NO,
//   el aviso de que se va a apagar no depende de un ajuste.
VibracionBateria bateria_vibracion(AvisoBateria a, const EstadoBateria &e,
                                   bool porcentaje_visible);
