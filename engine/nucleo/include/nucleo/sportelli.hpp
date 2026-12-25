#pragma once
// Cofani e portiere che hanno perso la serratura ma non le cerniere: restano attaccati all'auto e si muovono da soli, spinti dal peso, dalle
// accelerazioni della scocca e dall'aria. Non cambiano come l'auto va: sono pochi chili, e quel che costano nell'aria lo contano già i danni.
#include <array>

#include "nucleo/danni.hpp"

namespace nucleo {

struct Sportello {
  Pezzo chi = Pezzo::cofano;
  bool libero = false;                             // la serratura non tiene più
  double angolo = 0, gira = 0;                     // rad da chiuso, rad/s
};

class Sportelli {
 public:
  static constexpr double TIENE = 0.55;            // sotto questa salute la serratura cede
  std::array<Sportello, 4> tutti{{{Pezzo::cofano}, {Pezzo::cofano_post}, {Pezzo::porta_s}, {Pezzo::porta_d}}};
  static bool sciolto(const Danni& d, Pezzo p) { return d.presente(p) && !d.staccato(p) && d.salute(p) < TIENE; }
  // g: accelerazione propria della scocca in assi auto (ferma: 0, 1, 0), in g; v: m/s verso l'avanti
  void passo(const Danni& d, const Vec3& g, double v, double dt);

 private:
  unsigned vista_ = ~0u;
  bool qualcuno_ = false;
};

}  // namespace nucleo
