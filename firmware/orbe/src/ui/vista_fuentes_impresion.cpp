// vista_fuentes_impresion.cpp — Ver vista_fuentes_impresion.h.

#include "vista_fuentes_impresion.h"

extern "C" {
extern const lv_font_t montserrat_imp_m_20, montserrat_imp_m_28, montserrat_imp_m_40,
    montserrat_imp_m_60, montserrat_imp_s_20, montserrat_imp_s_28, montserrat_imp_s_40,
    montserrat_imp_s_60;
}

const lv_font_t *fuente_impresion(int talla, bool negrita) {
  switch (talla) {
    case 20: return negrita ? &montserrat_imp_s_20 : &montserrat_imp_m_20;
    case 28: return negrita ? &montserrat_imp_s_28 : &montserrat_imp_m_28;
    case 40: return negrita ? &montserrat_imp_s_40 : &montserrat_imp_m_40;
    case 60: return negrita ? &montserrat_imp_s_60 : &montserrat_imp_m_60;
    default: return nullptr;
  }
}
