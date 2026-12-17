// bateria_p4.h — Lo del AXP2101 que no está en bateria.h: si entra el VBUS. Lo usa hw/p4/usb.cpp como
// «hay ordenador» (el CH343 no lo sabe), para no dormir con el USB puesto.

#pragma once

// Si en la última bateria_leer_mv() entraba el VBUS (un ordenador o un cargador). true hasta la
// primera lectura y si el PMU no contesta: con la duda, no se duerme.
bool bateria_p4_hay_vbus();
