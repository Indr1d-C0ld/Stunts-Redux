#include "nucleo/sportelli.hpp"

namespace nucleo {

void Sportelli::passo(const Danni& d, const Vec3& g, double v, double dt) {
  if (vista_ != d.versione()) {
    vista_ = d.versione();
    qualcuno_ = false;
    for (auto& s : tutti) {
      s.libero = sciolto(d, s.chi);
      if (!s.libero) s.angolo = s.gira = 0;
      qualcuno_ = qualcuno_ || s.libero;
    }
  }
  if (!qualcuno_) return;
  // Una lastra incernierata su un lato, larga l dalla cerniera: la sua inerzia è m l²/3 e il peso lavora a metà. Vista dalla scocca, la lastra
  // accelera al contrario di lei. L'aria: 0,6 v² per superficie, con la lastra che ne prende di più quanto più si apre.
  const Vec3 a = g * GRAVITA;
  const double q = 0.6 * v * std::fabs(v) * 0.11;      // m/s² per una lamiera da nove chili al metro quadro, col vento in faccia
  for (auto& s : tutti) {
    if (!s.libero) continue;
    const double c = std::cos(s.angolo), n = std::sin(s.angolo);
    double l = 1.1, spinge = 0, massimo = 0.24;        // il cofano si ferma sul gancio di sicurezza
    switch (s.chi) {
      case Pezzo::cofano: spinge = -a.y * c + a.z * n + q * (0.18 + 1.1 * n); break;                                  // incernierato dietro, il vento lo alza
      case Pezzo::cofano_post: l = 0.9; massimo = 0.62; spinge = -a.y * c - a.z * n + std::fabs(q) * 0.16 * c - q * 0.5 * n; break;      // incernierato davanti: lo succhia la depressione
      case Pezzo::porta_s: l = 1.0; massimo = 1.05; spinge = a.x * c - a.z * n + std::fabs(q) * 0.05 * c - q * 1.0 * n; break;
      default: l = 1.0; massimo = 1.05; spinge = -a.x * c - a.z * n + std::fabs(q) * 0.05 * c - q * 1.0 * n; break;
    }
    s.gira += (1.5 / l * spinge - s.gira * 2.2) * dt;
    s.angolo += s.gira * dt;
    if (s.angolo < 0) { s.angolo = 0; s.gira = std::max(0.0, -0.32 * s.gira); }        // sbatte e rimbalza
    if (s.angolo > massimo) { s.angolo = massimo; s.gira = std::min(0.0, -0.35 * s.gira); }
  }
}

}  // namespace nucleo
