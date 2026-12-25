#pragma once
// Una prova breve su un piazzale, per le auto che non abbiamo fatto noi: numeri leciti uno per uno possono dare, insieme, un'auto che
// non sta in piedi o fa esplodere i conti. Dura qualche centesimo di secondo.
#include <cmath>
#include <string>

#include "nucleo/misure.hpp"

namespace nucleo {

inline std::string collauda(const Scheda& s) {
  static const Maglia mondo = piazzale();
  Veicolo v(s);
  v.posa({30000, 0, 30000}, Quat{});
  double massima = 0;
  const auto guida = [&](double secondi, const Comandi& c) {
    for (int i = 0; i < secondi * 480; ++i) {
      v.passo(c, mondo);
      if (i % 24) continue;
      const double vel = norma(v.vel), giro = norma(v.rot);
      if (!std::isfinite(vel + giro + v.pos.x + v.pos.y + v.pos.z + v.q.w + v.giri())) return false;
      if (vel > 260 || giro > 60 || v.pos.y > 12 || v.pos.y < -3) return false;
      massima = std::max(massima, v.kmh());
    }
    return true;
  };
  if (!guida(2, {0, 0, 0, true, 0})) return "ferma sul piazzale non sta in piedi: controllare sospensioni, passo e massa";
  if (v.appoggi() < 3) return "ferma sul piazzale non appoggia le ruote: controllare raggi, corsa e luce da terra";
  if (!guida(5, {1, 0, 0, false, 0})) return "accelerando perde ogni senso: controllare coppia, rapporti e inerzia del motore";
  if (massima < 8) return "a pieno gas non si muove: controllare coppia, rapporti e frizione";
  if (!guida(1.5, {0.6, 0, 1, false, 0}) || !guida(1, {0.6, 0, -1, false, 0})) return "sterzando perde ogni senso: controllare gomme, sospensioni e baricentro";
  if (!guida(2.5, {0, 1, 0, false, 0})) return "frenando perde ogni senso: controllare i freni e le gomme";
  return "";
}

}  // namespace nucleo
