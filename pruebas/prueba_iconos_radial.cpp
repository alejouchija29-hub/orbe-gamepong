// prueba_iconos_radial.cpp — El aviso de la batería crítica del centro de la mesa ya girado
// (paso 57, ui/iconos_radial), como en la placa: sus cinco giros, que caben en el círculo del
// centro; que un fallo de memoria lo deja sin ninguno; y la línea "RADIAL:" del Serial (sin el
// tiempo), para comparar con la de la placa. Desde el retoque del paso 59 los iconos del menú
// radial ya no se giran (el menú va siempre derecho).

#include <cmath>
#include <cstdio>
#include <vector>

#include "ui/iconos_radial.h"

#include "comprobar.h"

static bool generar(std::vector<uint8_t> &bufer, IconosRadial &e) {
  std::vector<uint8_t> trabajo(iconos_radial_trabajo());
  bufer.resize(iconos_radial_bytes(trabajo.data(), trabajo.size()));
  return iconos_radial_generar(trabajo.data(), trabajo.size(), bufer.data(), bufer.size(), e);
}

int main() {
  std::vector<uint8_t> bufer;
  IconosRadial e;
  COMPROBAR(generar(bufer, e));
  COMPROBAR(e.iconos == 1 && e.imagenes == 5);   // el aviso, a los giros 1..5
  COMPROBAR(e.bytes == bufer.size() && e.bytes % 4 == 0);
  COMPROBAR(iconos_radial_alerta(e, 0) == nullptr);   // el 0, el de la flash
  COMPROBAR(iconos_radial_alerta(e, ICONOS_CENTRO_GIROS) == nullptr);
  for (int g = 1; g < ICONOS_CENTRO_GIROS; g++) {
    const ImagenIconoCentro *im = iconos_radial_alerta(e, g);
    COMPROBAR(im != nullptr);
    if (im == nullptr) continue;
    // Girado alrededor de su centro: su caja, dentro del círculo del centro (r 32).
    const double r = std::hypot(std::abs(im->caja[2]) + im->caja[0] / 2.0,
                                std::abs(im->caja[3]) + im->caja[1] / 2.0);
    COMPROBAR(r <= 32);
    COMPROBAR(im->caja[0] % 2 == 0 && im->caja[1] % 2 == 0);
  }
  // Sin búfer, o con uno pequeño: sin ninguno.
  std::vector<uint8_t> t(iconos_radial_trabajo());
  IconosRadial f;
  COMPROBAR(!iconos_radial_generar(t.data(), t.size(), nullptr, 0, f));
  uint8_t poco[16];
  COMPROBAR(!iconos_radial_generar(t.data(), t.size(), poco, sizeof poco, f));
  COMPROBAR(f.iconos == 0 && iconos_radial_alerta(f, 1) == nullptr);
  COMPROBAR(!iconos_radial_generar(nullptr, 0, bufer.data(), bufer.size(), f));
  // Dos veces, lo mismo.
  std::vector<uint8_t> otro;
  IconosRadial e2;
  COMPROBAR(generar(otro, e2) && e2.crc == e.crc && otro == bufer);
  std::printf("prueba_iconos_radial: RADIAL: %d iconos, %d imágenes, %u bytes, crc %08lx"
              " (trabajo %u bytes)\n",
              e.iconos, e.imagenes, static_cast<unsigned>(e.bytes),
              static_cast<unsigned long>(e.crc), static_cast<unsigned>(iconos_radial_trabajo()));
  return comprobar_resumen("prueba_iconos_radial");
}
