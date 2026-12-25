// Il tempo e l'ora visti dalla regia: i fari, le strisciate per terra, l'acqua sul parabrezza, i lampi.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "grafica/regia.hpp"

namespace grafica {

using namespace nucleo;

namespace {
constexpr size_t SEGNI = 7000;                     // le strisciate che la strada ricorda
double spazzolate(const Clima& c) { return c.pioggia > 25 ? 0.75 : c.pioggia > 5 ? 1.15 : 2.6; }      // s per andata e ritorno
}  // namespace

bool Regia::al_riparo() const { return scena_->tavolozza().coperto >= 0.5f && !scena_->al_sole(chi().auto_.pos + Vec3{0, 1.6, 0}); }

void Regia::lampade(const Veicolo& v, bool frena, bool davanti) {
  const Scheda& s = v.scheda();
  const float acceso = static_cast<float>(satura((scena_->tavolozza().buio - 0.15) / 0.45));
  const Vec3 base{0, -v.altezza_baricentro(), -s.dim.passo * (s.massa.anteriore - 0.5)};
  Scena& sc = *scena_;
  for (int k = 0; k < 2; ++k) {
    const double lato = (k ? 1 : -1) * s.dim.larghezza * 0.37;
    if (const double h = v.danni.salute(k ? Pezzo::faro_d : Pezzo::faro_s); h > 0.3 && v.danni.salute(Pezzo::impianto) > 0) {      // un faro rotto non fa più luce, e di notte si sente
      const Vec3 p = v.pos + v.q.ruota(base + Vec3{lato, s.luci.quota, s.dim.lunghezza * 0.46});
      const Quat q = v.q * Quat::asse({0, 1, 0}, (k ? 1 : -1) * 0.02) * Quat::asse({1, 0, 0}, 0.018);
      if (acceso > 0.25f) sc.aria.fari.push_back({p, q.ruota({0, 0, 1}), q.ruota({1, 0, 0}), acceso * 0.95f * static_cast<float>(h), static_cast<float>(s.luci.portata), static_cast<float>(s.luci.apertura), 0.10f});
      if (davanti) {
        const Vec3 d = camera().pos - p;
        const double fronte = dot(normale(d), v.avanti());
        if (fronte > 0.2) sc.aria.aloni.push_back({p, 0.25 + 0.75 * fronte * fronte, acceso * static_cast<float>(0.35 + 0.65 * fronte), ARANCIO});
      }
    }
    if (davanti && v.danni.salute(k ? Pezzo::fanale_d : Pezzo::fanale_s) > 0.3) {
      const Vec3 p = v.pos + v.q.ruota(base + Vec3{lato, s.luci.quota - 0.06, -s.dim.lunghezza * 0.49}), d = camera().pos - p;
      if (dot(normale(d), v.avanti()) < -0.25) sc.aria.aloni.push_back({p, frena ? 0.62 : 0.34, frena ? 0.85f : 0.42f * acceso, ROSSO});
    }
  }
}

void Regia::atmosfera(const Camera&) {
  Atmosfera& a = scena_->aria;
  const Veicolo& v = chi().auto_;
  a.clima = v.clima;
  a.fari.clear(); a.aloni.clear();
  a.segni = &segni_;
  a.lampo = static_cast<float>(lampo(gara_->meteo(), gara_->cielo()));
  a.precipita = true;
  a.corre = inquadratura() == Vista::tribuna ? Vec3{} : v.vel;
  if (!fari()) return;
  const bool lui = lui_in_quadro(), dentro = inquadratura() == Vista::abitacolo || inquadratura() == Vista::cofano;
  const bool mie = freno_ > 0.05, sue = duello_ && duello_->comandi_suoi().freno > 0.05;
  lampade(v, lui ? sue : mie, !dentro);
  if (duello_) if (const Veicolo& w = lui ? gara_->auto_ : duello_->lui.auto_; norma(w.pos - v.pos) < 400) lampade(w, lui ? mie : sue, true);
}

// La gomma che striscia resta sull'asfalto, e sul morbido ogni ruota scava il suo solco.
void Regia::striscia(const Veicolo& v, Traccia& t) {
  const double vel = norma(v.vel);
  for (size_t i = 0; i < 4; ++i) {
    const Ruota& r = v.ruote[i];
    float forza = 0;
    if (r.contatto && r.carico > 250) {
      if (r.fondo == Fondo::asfalto || r.fondo == Fondo::duro) {
        const double gira = std::fabs(r.omega * v.scheda().gom.raggio_post - v.velocita());
        if (r.acqua < 0.12 && (vel > 1.5 || gira > 2)) forza = static_cast<float>(limita((r.rho - 1.10) * 0.8, 0, 0.9));
      } else if (vel > 0.7 && r.fondo != Fondo::ghiaccio && r.fondo != Fondo::acqua)
        forza = static_cast<float>(std::min(0.62, (r.fondo == Fondo::erba ? 0.26 : 0.34) + 0.2 * limita(r.rho - 0.8, 0, 1)));
    }
    if (forza < 0.06f) { t.viva[i] = false; continue; }
    const Vec3 qui = r.punto + r.normale * 0.012;
    const Vec3 verso_ = t.viva[i] ? qui - t.da[i] : v.vel;
    const double passo = t.viva[i] ? norma(verso_) : 0;
    if (t.viva[i] && passo < 0.32) continue;
    const Vec3 lato = normale(cross(r.normale, verso_), v.destra()) * (i < 2 ? 0.105 : 0.135);
    if (t.viva[i] && passo < 4) {
      Strisciata g{t.da[i], qui, t.lato[i], lato, (forza + t.forza[i]) * 0.5f, metri_};
      metri_ = metri_ > 5000 ? 0 : metri_ + static_cast<float>(passo);
      if (segni_.size() < SEGNI) segni_.push_back(g); else { segni_[segno_] = g; segno_ = (segno_ + 1) % SEGNI; }
    }
    t.da[i] = qui; t.lato[i] = lato; t.forza[i] = forza; t.viva[i] = true;
  }
}

void Regia::goccia(double dt) {
  const Clima& c = gara_->auto_.clima;
  if (c.pioggia < 0.3 && c.neve <= 0) { if (gocce_.empty()) return; }
  const double periodo = spazzolate(c), prima = spazzola_;
  spazzola_ = c.pioggia >= 0.3 || c.neve > 0 || !gocce_.empty() ? std::fmod(spazzola_ + dt / periodo, 1.0) : 0;
  const double vel = std::max(0.0, gara_->auto_.velocita());
  const bool riparo = al_riparo();
  const double nuove = riparo ? 0 : (c.neve > 0 ? 90 : 18 + 9.5 * c.pioggia) * (0.7 + vel / 45) * dt;
  int n = static_cast<int>(nuove) + (a_caso(static_cast<int>(tempo_ * 977), 3, 91) < nuove - std::floor(nuove) ? 1 : 0);
  while (n-- > 0 && gocce_.size() < 620) {
    ++seme_;
    const auto a = [&](int k) { return a_caso(static_cast<int>(seme_ & 0xfffff), k, 92); };
    gocce_.push_back({a(1) * LARGO, a(2) * static_cast<float>(abitacolo_->bordo()), 1.0f + 2.6f * a(3) * a(4)});
  }
  // l'aria le spinge verso l'alto quando si corre, il peso le tira giù quando si sta fermi; le spazzole portano via quelle che incontrano
  const float su = static_cast<float>((9 - vel) * 2.2 * dt);
  const int quante = abitacolo_->tergicristalli();
  const auto angolo = [](double f) { const double q = f < 0.5 ? f * 2 : 2 - f * 2; return liscia(q); };
  const double a0 = angolo(prima), a1 = angolo(spazzola_), da = std::min(a0, a1) - 0.02, fino = std::max(a0, a1) + 0.02;
  std::erase_if(gocce_, [&](Goccia& g) {
    if (g.r > 1.7f) { g.y += su * g.r; g.x += (g.x - 480) * std::max(0.0f, -su) * 0.004f; }
    if (g.y < 0 || g.y > static_cast<float>(ALTO) || g.x < 0 || g.x > static_cast<float>(LARGO)) return true;
    for (int k = 0; k < quante; ++k) {
      const double px = quante == 1 ? 480 : k ? 560 : 170, lungo = quante == 1 ? 430 : 400, x = g.x - px, y = abitacolo_->bordo() + 26 - g.y, d = std::hypot(x, y);
      if (d > lungo || d < 60) continue;
      const double q = std::atan2(y, -x) / PI;     // 0 a sinistra, 1 a destra
      const double w = quante == 1 ? (q - 0.08) / 0.84 : (q - 0.06) / 0.66;
      if (w > da && w < fino) return true;
    }
    return false;
  });
}

void Regia::parabrezza(Tela& t) const {
  const Clima& c = gara_->auto_.clima;
  if (gocce_.empty() || lui_in_quadro()) return;
  const std::uint8_t* copre = abitacolo_->maschera();
  const bool rotto = gara_->auto_.danni.staccato(Pezzo::parabrezza);
  if (rotto) return;
  const std::vector<std::uint8_t> sotto(t.dati(), t.dati() + static_cast<size_t>(LARGO) * ALTO);
  const auto metti = [&](int x, int y, std::uint8_t q) { if (x >= 0 && y >= 0 && x < LARGO && y < ALTO && !copre[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)]) t.riga(y)[x] = q; };
  for (const Goccia& g : gocce_) {                 // una lente: dentro si vede il mondo capovolto, con un orlo scuro in alto e una luce in basso
    const int r = static_cast<int>(std::ceil(g.r)), cx = static_cast<int>(g.x), cy = static_cast<int>(g.y);
    for (int dy = -r; dy <= r; ++dy)
      for (int dx = -r; dx <= r; ++dx) {
        const float d = std::sqrt(static_cast<float>(dx * dx + dy * dy)) / g.r;
        if (d > 1) continue;
        const int sx = std::clamp(cx - dx * 6, 0, LARGO - 1), sy = std::clamp(cy - dy * 9 - 4, 0, ALTO - 1);
        const std::uint8_t q = c.neve > 0 ? tinta(GRIGIO, 15) : sotto[static_cast<size_t>(sy) * LARGO + static_cast<size_t>(sx)];
        const int l = (q & 15) + (c.neve > 0 ? (d > 0.6f ? -3 : 0) : dy < 0 && d > 0.45f ? -2 : dy > 0 && d > 0.45f ? 3 : 0);
        metti(cx + dx, cy + dy, static_cast<std::uint8_t>((q & 0xf0) | std::clamp(l, 0, 15)));
      }
  }
  const int quante = abitacolo_->tergicristalli();
  if (gara_->auto_.danni.salute(Pezzo::impianto) <= 0) return;
  const double q = liscia(spazzola_ < 0.5 ? spazzola_ * 2 : 2 - spazzola_ * 2);
  for (int k = 0; k < quante; ++k) {
    const double px = quante == 1 ? 480 : k ? 560 : 170, py = abitacolo_->bordo() + 26, lungo = quante == 1 ? 430 : 400;
    const double a = PI * (quante == 1 ? 0.08 + 0.84 * q : 0.06 + 0.66 * q), ex = -std::cos(a), ey = -std::sin(a);
    const auto tratto = [&](double r0, double r1, double sposta, int grosso, std::uint8_t col) {
      const int n = static_cast<int>(r1 - r0);
      for (int i = 0; i <= n; ++i) {
        const double r = r0 + i, x = px + ex * r - ey * sposta, y = py + ey * r + ex * sposta;
        for (int j = 0; j < grosso; ++j) metti(static_cast<int>(x - ey * j), static_cast<int>(y + ex * j), col);
      }
    };
    tratto(40, lungo * 0.62, 0, 5, tinta(GRIGIO, 1)); tratto(40, lungo * 0.62, 1, 1, tinta(GRIGIO, 5));      // il braccio, e la spazzola che ci sta sopra
    tratto(lungo * 0.30, lungo, 6, 3, tinta(GRIGIO, 0)); tratto(lungo * 0.32, lungo * 0.98, 5, 1, tinta(GRIGIO, 4));
  }
}

// Un riquadro sotto il cronometro: che tempo fa, i gradi, e quanta acqua c'è per terra.
void Regia::che_tempo_fa(Tela& t) const {
  const Meteo& m = gara_->meteo();
  if (m.asciutto()) return;
  const Clima& c = chi().auto_.clima;
  constexpr int X = 194, Y = 14, W = 96, H = 52;
  for (int j = Y; j < Y + H; ++j) for (int i = X; i < X + W; ++i) { auto& q = t.riga(j)[i]; q = tono(GRIGIO, 0.9f + static_cast<float>(q & 15) * 0.13f, i, j); }
  for (int i = X + 1; i < X + W - 1; ++i) t.pixel(i, Y, tinta(GRIGIO, 6));
  const int cx = X + 24, cy = Y + 18;
  if (c.sabbia > 0) for (int k = 0; k < 4; ++k) { const int d = static_cast<int>(3 * std::sin(tempo_ * 3 + k)); t.linea(cx - 13 + d, cy - 7 + k * 6, cx + 12 + d, cy - 7 + k * 6, tinta(SUOLO, 10 + k % 2 * 2), 2); }
  else {
    const int buio = c.pioggia > 25 ? 6 : c.pioggia > 0.3 ? 9 : 12;
    if (c.pioggia < 0.3 && c.neve <= 0) t.disco(cx + 7, cy - 6, 7, tinta(ARANCIO, 13));
    t.disco(cx - 7, cy + 1, 6, tinta(GRIGIO, buio)); t.disco(cx + 6, cy + 1, 7, tinta(GRIGIO, buio)); t.disco(cx, cy - 4, 8, tinta(GRIGIO, buio + 1)); t.rettangolo(cx - 8, cy + 1, 16, 7, tinta(GRIGIO, buio));
    const int n = c.neve > 0 ? 4 : c.pioggia > 25 ? 5 : c.pioggia > 5 ? 4 : c.pioggia > 0.3 ? 2 : 0;
    for (int k = 0; k < n; ++k) {
      const int y = cy + 11 + static_cast<int>(std::fmod(tempo_ * (c.neve > 0 ? 8 : 26) + k * 5, 11)), x = cx - 10 + k * 20 / std::max(1, n - 1);
      if (c.neve > 0) t.rettangolo(x, y, 2, 2, tinta(GRIGIO, 15)); else t.linea(x, y, x - 1, y + 4, tinta(VETRO, 12));
    }
    if (scena_->aria.lampo > 0.1f) t.poligono({{cx + 2.0, cy + 5.0}, {cx - 5.0, cy + 17.0}, {cx, cy + 16.0}, {cx - 3.0, cy + 26.0}, {cx + 7.0, cy + 12.0}, {cx + 2.0, cy + 13.0}}, tinta(ARANCIO, 15));
  }
  char b[24];
  std::snprintf(b, sizeof b, "%.0f °C", c.aria);
  f_->medio.disegna(t, X + 50, Y + 8, b, tinta(GRIGIO, 14));
  if (c.film > 0.02) {
    std::snprintf(b, sizeof b, "%.1f mm", c.film);
    for (char* p = b; *p; ++p) if (*p == '.') *p = ',';
    f_->piccolo.disegna(t, X + 50, Y + 24, b, tinta(VETRO, 13));
    t.rettangolo(X + 50, Y + 38, 38, 4, tinta(GRIGIO, 1)); t.rettangolo(X + 50, Y + 38, static_cast<int>(38 * satura(c.film / 1.7)), 4, tinta(ACQUA, 10));
  } else f_->piccolo.disegna(t, X + 50, Y + 24, c.neve > 0 ? "neve" : c.sabbia > 0 ? "sabbia" : "asciutto", tinta(GRIGIO, 11));
  double nuota = 0;
  for (const auto& r : chi().auto_.ruote) nuota = std::max(nuota, r.contatto ? r.galleggia : 0.0);
  if (nuota > 0.25 && std::fmod(tempo_, 0.3) < 0.2) f_->piccolo.disegna(t, X + W / 2, Y + H + 4, "AQUAPLANING", tinta(ROSSO, 12), Allinea::centro, tinta(GRIGIO, 0));
}

}  // namespace grafica
