#pragma once
// Il fondo non è mai liscio: un rilievo fisso, uguale per tutti e sempre lo stesso nello stesso punto.
#include "nucleo/maglia.hpp"
#include "nucleo/mate.hpp"

namespace nucleo {

double rilievo(const Vec3& p);          // senza unità, scarto quadratico medio 1, onde da 0,8 a 25 m
double ruvido(Fondo f);                 // m di scarto quadratico medio per quel fondo

}  // namespace nucleo
