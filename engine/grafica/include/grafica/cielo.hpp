#pragma once
// Il cielo: un panorama dipinto una volta sola, 360 gradi per 100, con sole, nubi e l'orizzonte proprio di ogni scenario.
#include <cstdint>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/mate.hpp"

namespace grafica {

class Cielo {
 public:
  static constexpr int W = 4096, H = 1152;
  static constexpr double PASSO = 360.0 / W;       // gradi per pixel
  static constexpr double SOTTO = 8;               // gradi dipinti sotto l'orizzonte
  static Cielo crea(const Tavolozza& t);
  // riempie i pixel rimasti a profondità zero
  void disegna(Tela& t, const std::vector<float>& z, const nucleo::Vec3& pos, const nucleo::Vec3& d, const nucleo::Vec3& a, const nucleo::Vec3& v, double f, double cx, double cy, int x0,
               int y0, int x1, int y1, int lampo = 0) const;      // lampo: di quanti toni si accende
  std::uint8_t verso(float x, float y, float z) const;       // il colore in quella direzione
 private:
  std::vector<std::uint8_t> p_;                    // riga 0 = zenit
};

}  // namespace grafica
