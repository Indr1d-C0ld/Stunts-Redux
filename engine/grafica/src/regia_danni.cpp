// Come la regia racconta i danni: detriti, vapore e scintille nel mondo, crepe sul parabrezza, sagoma e scheda sullo schermo.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "grafica/regia.hpp"

namespace grafica {

using namespace nucleo;

namespace {
void lastra(Tela& t, int x, int y, int w, int h, float fondo, float resta) {
  for (int j = std::max(0, y); j < std::min(ALTO, y + h); ++j)
    for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) { auto& c = t.riga(j)[i]; c = tono(GRIGIO, fondo + static_cast<float>(c & 15) * resta, i, j); }
  for (int i = x + 1; i < x + w - 1; ++i) t.pixel(i, y, tinta(GRIGIO, 6));
}
std::string virgola(double v, int n) { char b[32]; std::snprintf(b, sizeof b, "%.*f", n, v); std::string s = b; for (auto& c : s) if (c == '.') c = ','; return s; }
// il colore di uno stato: grigio se è sano, poi giallo, arancio, rosso; quasi nero ciò che non c'è più
std::uint8_t stato(double h, int chiaro = 0) {
  if (h > 0.96) return tinta(GRIGIO, 6 + chiaro);
  if (h > 0.75) return tinta(ARANCIO, 13);
  if (h > 0.40) return tinta(ARANCIO, 9);
  if (h > 0.0) return tinta(ROSSO, 10);
  return tinta(ROSSO, 4);
}
std::string annuncio(const Danni& d, const Notizia& n) {
  const std::string chi = nome(n.chi);
  const size_t i = n_di(n.chi);
  static const char* GRADO[] = {"", "danno lieve", "danno grave", "fuori uso"};
  switch (n.chi) {
    case Pezzo::raffreddamento: return d.robustezza().ad_aria ? "radiatore dell'olio: " + std::string(n.grado < 3 ? "perde" : "distrutto") : "radiatore: " + std::string(n.grado < 3 ? "perde acqua" : "distrutto");
    case Pezzo::lubrificazione: return n.grado < 3 ? "olio: perde pressione" : "olio: circuito aperto";
    case Pezzo::serbatoio: return n.grado < 3 ? "serbatoio: perde benzina" : "serbatoio: squarciato";
    case Pezzo::sterzo: return n.grado < 3 ? "sterzo: tira da un lato" : "sterzo: rotto";
    case Pezzo::cambio: return n.grado == 1 ? "cambio: s'impunta" : n.grado == 2 ? "cambio: una marcia non entra più" : "cambio: rotto";
    case Pezzo::parabrezza: return n.grado == 1 ? "parabrezza: incrinato" : n.grado == 2 ? "parabrezza: sbriciolato" : "parabrezza: saltato via";
    default: break;
  }
  if (i >= n_di(Pezzo::gomma_as)) return chi + (n.grado == 1 ? ": tagliata" : n.grado == 2 ? ": si sgonfia" : ": a terra");
  if (i >= n_di(Pezzo::sosp_as) && n.grado == 1) return "";      // una botta alle ruote: solo quando si sente
  if (i < CARROZZERIA) return d.staccato(n.chi) ? chi + ": " + (trasparente(d.robustezza().parti[i].di) ? "in frantumi" : "volato via") : "";
  return chi + ": " + GRADO[n.grado];
}
}  // namespace

void Regia::rompi(const Veicolo& v, Carrozzeria& c, Occhio& o, double dt) {
  const Danni& d = v.danni;
  o.dal_cambio += dt;
  if (o.lette > d.dette()) o.lette = 0;
  const auto caso = [&](std::uint32_t k) { return a_caso(static_cast<int>(++seme_ & 0xffff), static_cast<int>(k), 91) - 0.5; };
  const Scheda& s = v.scheda();
  const Vec3 base = v.pos + v.q.ruota({0, -v.altezza_baricentro(), -s.dim.passo * (s.massa.anteriore - 0.5)});
  const auto dove = [&](const Vec3& p) { return base + v.q.ruota({p.x, p.y, s.rob.muso + s.dim.passo / 2 - p.z}); };
  if (d.versione() != o.vista && o.dal_cambio > 0.08) {
    o.vista = d.versione(); o.dal_cambio = 0;
    c.ammacca(d);
    for (auto& k : c.volati()) {
      Relitto r;
      r.p = base + v.q.ruota(k.centro); r.q = v.q; r.eta = 0; r.fermo = false; r.spesso = 0.05;
      r.v = v.vel * 0.75 + Vec3{caso(1) * 5, 2.2 + caso(2) * 3, caso(3) * 5};
      r.giro = {caso(4) * 14, caso(5) * 9, caso(6) * 14};
      r.m = std::make_shared<Modello>(std::move(k.m));
      relitti_.push_back(std::move(r));
      if (relitti_.size() > 14) relitti_.erase(relitti_.begin());
    }
  }
  // le novità: schegge dove è scoppiato un vetro, e la riga sullo schermo se l'auto è la propria
  const size_t nuove = std::min(d.dette() - o.lette, d.notizie().size());
  for (size_t i = d.notizie().size() - nuove; i < d.notizie().size(); ++i) {
    const Notizia& n = d.notizie()[i];
    const auto& parte = d.robustezza().parti[n_di(n.chi)];
    if (n_di(n.chi) < CARROZZERIA && n.grado == 3) {
      const bool vetro = trasparente(parte.di);
      const Vec3 q = dove(d.ultimo_colpo().p);
      for (std::uint32_t k = 0; k < (vetro ? 22u : 12u); ++k) fumo_.push_back({q + Vec3{caso(k), caso(k + 50) + 0.3, caso(k + 90)} * 0.8, v.vel * 0.7 + Vec3{caso(k + 9) * 7, 1.5 + caso(k + 19) * 5, caso(k + 29) * 7}, 0, 0.5 + 0.5 * (caso(k + 7) + 0.5), 0.025, 2.0, vetro ? VETRO : GRIGIO, vetro ? 14.0 : 5.0, seme_});
    }
    if (&v != &chi().auto_) continue;
    const std::string testo = annuncio(d, n);
    if (testo.empty() || (!annunci_.empty() && annunci_.back().testo == testo)) continue;
    annunci_.push_back({tempo_, testo, n.grado});
    if (annunci_.size() > 5) annunci_.erase(annunci_.begin());
  }
  o.lette = d.dette();
  // scintille: ferro contro cemento
  const auto& k = d.ultimo_colpo();
  if (d.tempo() - k.quando < 0.03 && k.striscio > 90 && norma(v.vel) > 5) {
    const bool ferro = lamiera(d.robustezza().parti[n_di(d.pannello(k.p, k.verso))].di) || k.verso.y > 0.7;
    for (std::uint32_t j = 0; j < (ferro ? 4u : 1u); ++j) fumo_.push_back({dove(k.p), v.vel * 0.55 + Vec3{caso(j) * 5, 1.2 + caso(j + 9) * 4, caso(j + 19) * 5}, 0, 0.22 + 0.25 * (caso(j + 29) + 0.5), 0.018, 2.5, ferro ? ARANCIO : GRIGIO, ferro ? 14.5 : 8.0, seme_});
  }
}

void Regia::perdite(const Veicolo& v) {
  const Danni& d = v.danni;
  if (d.intatta() && d.acqua() < 114) return;
  const Scheda& s = v.scheda();
  const auto& r = d.robustezza();
  const Vec3 base = v.pos + v.q.ruota({0, -v.altezza_baricentro(), -s.dim.passo * (s.massa.anteriore - 0.5)});
  const auto caso = [&](std::uint32_t k) { return a_caso(static_cast<int>(seme_ & 0xffff), static_cast<int>(k), 93) - 0.5; };
  const auto sbuffa = [&](Pezzo p, double su, double denso, Rampa ra, double li, double raggio, double vita) {
    if (denso < 0.05 || r.parti[n_di(p)].dove.empty()) return;
    ++seme_;
    const auto& tutti = r.parti[n_di(p)].dove;
    const Vec3& q = tutti[seme_ % tutti.size()];
    fumo_.push_back({base + v.q.ruota({q.x + caso(1) * 0.4, q.y + su, s.rob.muso + s.dim.passo / 2 - q.z + caso(2) * 0.3}), v.vel * 0.35 + Vec3{caso(3), 1.3 + caso(4), caso(5)}, 0, vita * (0.8 + 0.4 * caso(6)), raggio, std::min(0.85, denso), ra, li, seme_});
  };
  const bool gira = v.giri() > 250;
  const double acqua = 1 - d.salute(Pezzo::raffreddamento), olio = 1 - d.salute(Pezzo::lubrificazione), motore = d.salute(Pezzo::motore);
  if (!r.ad_aria && ((acqua > 0.08 && d.livello_acqua() > 0.02) || d.acqua() > 114)) sbuffa(Pezzo::raffreddamento, 0.25, 0.15 + acqua * 0.5 + std::max(0.0, d.acqua() - 114) * 0.02, GRIGIO, 14.6, 0.20, 1.1);
  if (gira && motore < 0.55) sbuffa(Pezzo::motore, 0.40, (0.6 - motore) * 1.3, GRIGIO, 3.0 + motore * 6, 0.26, 1.6);
  if (gira && olio > 0.3 && d.livello_olio() > 0.02) sbuffa(Pezzo::scarico, 0.05, olio * 0.45, BLU, 11, 0.16, 1.0);
  if (gira && d.presente(Pezzo::turbo) && d.salute(Pezzo::turbo) < 0.5) sbuffa(Pezzo::scarico, 0.05, (0.6 - d.salute(Pezzo::turbo)) * 0.9 * v.gas_effettivo, GRIGIO, 9, 0.20, 1.2);
  for (size_t i = 0; i < 4; ++i) {                 // la gomma a terra si sbriciola, poi il cerchio fa scintille
    const Ruota& w = v.ruote[i];
    if (!w.contatto || d.pressione(i) > 0.25 || norma(v.vel) < 6) continue;
    ++seme_;
    const bool ferro = d.salute(di_ruota(Pezzo::gomma_as, i)) <= 0;
    if (ferro || seme_ % 3 == 0) fumo_.push_back({w.punto + Vec3{caso(11) * 0.2, 0.05, caso(12) * 0.2}, v.vel * 0.45 + Vec3{caso(13) * 3, 1.2 + caso(14) * 2, caso(15) * 3}, 0, ferro ? 0.3 : 0.6, ferro ? 0.02 : 0.07, ferro ? 2.5 : 0.7, ferro ? ARANCIO : GRIGIO, ferro ? 14.5 : 2.5, seme_});
  }
}

void Regia::detriti(double dt) {
  for (auto& r : relitti_) {
    r.eta += dt;
    if (r.fermo) continue;
    r.v.y -= GRAVITA * dt;
    r.v *= std::exp(-dt * 0.35);
    const Vec3 prima = r.p;
    r.p += r.v * dt;
    const double g = norma(r.giro);
    if (g > 1e-3) { r.q = Quat::asse(r.giro / g, g * dt) * r.q; r.q.normalizza(); }
    Colpo k;
    const Vec3 d = r.p - prima;
    const double n = norma(d);
    if (n < 1e-6 || !pista_->maglia.raggio(prima - d / n * 0.05, d / n, n + 0.05 + r.spesso, k)) { if (r.p.y < -20) r.fermo = true; continue; }
    r.p = prima - d / n * 0.05 + d / n * std::max(0.0, k.t - r.spesso);
    const double vn = dot(r.v, k.n);
    if (vn < 0) { r.v -= k.n * (vn * 1.32); r.v -= (r.v - k.n * dot(r.v, k.n)) * 0.30; r.giro *= 0.62; }
    if (norma(r.v) < 0.9 && k.n.y > 0.5) {         // si adagia
      r.fermo = true;
      const Vec3 av = r.q.ruota({0, 0, 1});
      const bool rovescio = r.q.ruota({0, 1, 0}).y < 0;
      r.q = Quat::guarda(normale(av - k.n * dot(av, k.n), {0, 0, 1}), k.n) * (rovescio ? Quat::asse({0, 0, 1}, PI) : Quat{});
    }
  }
}

// Il vetro stratificato si incrina a stella attorno al colpo e resta in piedi; più è malconcio, più si vede male.
void Regia::crepe(Tela& t) const {
  const Danni& d = chi().auto_.danni;
  const double h = d.salute(Pezzo::parabrezza);
  if (h > 0.96 || !d.presente(Pezzo::parabrezza)) return;
  const std::uint8_t* copre = abitacolo_->maschera();
  const double forza = 1 - h;
  const Vec3 c = d.segni().empty() ? Vec3{0.2, 1, 1} : d.segni().front().p;
  const double cx = LARGO / 2 + limita(c.x * 420, -330, 330), cy = 170 + 60 * (a_caso(static_cast<int>(c.x * 100) + 300, 7, 51) - 0.5);
  const auto punto = [&](int x, int y, float su) {
    if (x < 0 || y < 0 || x >= LARGO || y >= ALTO || copre[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)]) return;
    auto& q = t.riga(y)[x];
    const float l = static_cast<float>(q & 15);
    q = tono(su > 0 ? GRIGIO : (q >> 4), std::clamp(l + su, 0.0f, 15.0f), x, y);
  };
  const auto linea = [&](double x0, double y0, double x1, double y1, float su) {
    const int n = std::max(1, static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))));
    for (int i = 0; i <= n; ++i) { const int x = static_cast<int>(x0 + (x1 - x0) * i / n), y = static_cast<int>(y0 + (y1 - y0) * i / n); punto(x, y, su); punto(x + 1, y + 1, -2.0f); }
  };
  if (d.staccato(Pezzo::parabrezza) || h <= 0) {   // resta solo una corona di schegge attaccata alla guarnizione
    for (int x = 0; x < LARGO; x += 1) {
      int y = 0;
      while (y < ALTO && copre[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)]) ++y;
      const int alte = static_cast<int>(26 * std::max(0.0f, rumore(static_cast<float>(x) / 23.0f, 3, 256, 52) - 0.42f) * 2);
      for (int k = 0; k < alte && y < 300; ++k) punto(x, y + k, k == alte - 1 ? 6.0f : 2.2f);
    }
    return;
  }
  const int raggi = 6 + static_cast<int>(forza * 16);
  const double lungo = 90 + forza * 640;
  std::vector<std::vector<std::pair<double, double>>> stella;
  for (int i = 0; i < raggi; ++i) {
    double a = (i + 0.7 * a_caso(i, 1, 53)) * 2 * PI / raggi, r = 5;
    std::vector<std::pair<double, double>> p{{cx, cy}};
    const double fino = lungo * (0.45 + 0.75 * a_caso(i, 2, 53));
    for (int k = 0; r < fino; ++k) { r += 14 + r * 0.32; a += (a_caso(i * 31 + k, 3, 53) - 0.5) * 0.24; p.push_back({cx + std::cos(a) * r * 1.25, cy + std::sin(a) * r * 0.8}); }
    for (size_t k = 0; k + 1 < p.size(); ++k) linea(p[k].first, p[k].second, p[k + 1].first, p[k + 1].second, k < 3 ? 6.5f : 4.0f);
    stella.push_back(std::move(p));
  }
  const int anelli = 2 + static_cast<int>(forza * 6);
  for (int k = 1; k <= anelli; ++k)
    for (size_t i = 0; i < stella.size(); ++i) {
      const auto &a = stella[i], &b = stella[(i + 1) % stella.size()];
      const auto n = static_cast<size_t>(k);
      if (n < a.size() && n < b.size() && a_caso(static_cast<int>(i), k, 54) < 0.35 + forza * 0.6) linea(a[n].first, a[n].second, b[n].first, b[n].second, 3.4f);
    }
  if (forza > 0.45) {                              // attorno al colpo il vetro sbianca
    const double r0 = 40 + (forza - 0.45) * 210;
    for (int y = std::max(0, static_cast<int>(cy - r0)); y < std::min(ALTO, static_cast<int>(cy + r0)); ++y)
      for (int x = std::max(0, static_cast<int>(cx - r0 * 1.5)); x < std::min(LARGO, static_cast<int>(cx + r0 * 1.5)); ++x) {
        const double q = std::hypot((x - cx) / 1.5, y - cy) / r0;
        if (q < 1 && rumore(static_cast<float>(x) / 7, static_cast<float>(y) / 6, 256, 55) * (1.25 - q) > 0.42 + 0.5 * retino(x, y)) punto(x, y, 5.0f);
      }
  }
}

void Regia::sagoma(Tela& t, int cx, int y0, double k, const Danni& d) const {
  const Scheda& s = chi().auto_.scheda();
  const auto& c = la_sua().contorno();
  const double L = s.dim.lunghezza;
  const int alto = static_cast<int>(L * k), passo = k > 40 ? 2 : 1;
  const auto mezza = [&](double q) { const double u = limita(q / L, 0, 1) * static_cast<double>(c.size() - 1); const size_t i = std::min(c.size() - 2, static_cast<size_t>(u)); return c[i].second + (c[i + 1].second - c[i].second) * (u - static_cast<double>(i)); };
  // le ruote sotto, che sporgono un poco
  for (size_t i = 0; i < 4; ++i) {
    const Vec3& q = d.robustezza().parti[n_di(di_ruota(Pezzo::gomma_as, i))].dove[0];
    const double r = i < 2 ? s.gom.raggio_ant : s.gom.raggio_post, h = std::min({d.salute(di_ruota(Pezzo::sosp_as, i)), d.salute(di_ruota(Pezzo::gomma_as, i)), d.salute(di_ruota(Pezzo::cerchio_as, i)), d.salute(di_ruota(Pezzo::freno_as, i)), d.pressione(i)});
    const int w = std::max(3, static_cast<int>(0.24 * k)), x = cx + static_cast<int>(q.x * k) - w / 2 + (i % 2 ? 1 : -1) * std::max(1, static_cast<int>(0.10 * k));
    t.rettangolo(x - 1, y0 + static_cast<int>((q.z - r) * k) - 1, w + 2, static_cast<int>(2 * r * k) + 2, tinta(GRIGIO, 0));
    t.rettangolo(x, y0 + static_cast<int>((q.z - r) * k), w, static_cast<int>(2 * r * k), h > 0.96 ? tinta(GRIGIO, 3) : stato(h));
  }
  for (int y = 0; y < alto; y += passo) {
    const double q = (y + 0.5 * passo) / k, m = mezza(q);
    const int w = static_cast<int>(m * k);
    for (int x = -w; x <= w; x += passo) {
      const double px = x / k, bordo = m - std::fabs(px);
      const bool fianco = bordo < 0.17, capo = q < 0.16 || q > L - 0.16;
      const Vec3 p{px, fianco && !capo ? s.dim.luce + (s.dim.altezza - s.dim.luce) * 0.4 : s.dim.altezza, q};
      const Pezzo che = d.pannello(p, capo ? Vec3{0, 0, q < 1 ? 1.0 : -1.0} : fianco ? Vec3{px > 0 ? -1.0 : 1.0, 0, 0} : Vec3{0, -1, 0});
      const bool vetro = d.presente(che) && trasparente(d.robustezza().parti[n_di(che)].di), orlo = bordo < 1.2 / k || y == 0 || y + passo >= alto;
      const double h = d.presente(che) ? d.salute(che) : 1;
      std::uint8_t col = vetro && h > 0.96 ? tinta(VETRO, 4) : stato(h, fianco ? 2 : 0);
      if (d.staccato(che)) col = (x / passo + y / passo) % 3 ? tinta(GRIGIO, 1) : tinta(ROSSO, 5);
      if (orlo) col = tinta(GRIGIO, 0);
      if (passo == 1) t.pixel(cx + x, y0 + y, col); else t.rettangolo(cx + x, y0 + y, passo, passo, col);
    }
  }
  // dentro, i componenti che contano: si vedono sempre nella scheda grande, solo se rotti in quella piccola
  for (size_t i = n_di(Pezzo::motore); i <= n_di(Pezzo::impianto); ++i) {
    const Pezzo che = static_cast<Pezzo>(i);
    const double h = d.salute(che);
    if (!d.presente(che) || (k < 40 && h > 0.96)) continue;
    const double w = che == Pezzo::motore ? 0.52 : che == Pezzo::raffreddamento || che == Pezzo::serbatoio ? 0.40 : 0.22, l = che == Pezzo::motore ? 0.56 : che == Pezzo::raffreddamento ? 0.12 : che == Pezzo::cambio ? 0.42 : 0.22;
    for (const auto& q : d.robustezza().parti[i].dove) {
      const double ww = d.robustezza().parti[i].dove.size() > 1 ? w * 0.55 : w;
      const int x = cx + static_cast<int>((q.x - ww / 2) * k), y = y0 + static_cast<int>((q.z - l / 2) * k), a = std::max(3, static_cast<int>(ww * k)), b = std::max(3, static_cast<int>(l * k));
      t.rettangolo(x - 1, y - 1, a + 2, b + 2, tinta(GRIGIO, 0));
      t.rettangolo(x, y, a, b, h > 0.96 ? tinta(VERDE, 7) : stato(h));
    }
  }
}

void Regia::stato_danni(Tela& t) const {
  const Danni& d = chi().auto_.danni;
  if (d.severita == Severita::spenti) return;
  double officina = 0;                             // quanto costerebbe fermarsi: si dice solo se ne vale la pena
  if (d.severita >= Severita::ridotti && chi().fase == Fase::corsa && (d.meccanica() < 0.94 || d.prudenza() < 0.9)) { Danni prova = d; officina = prova.ripara(); if (officina < 1) officina = 0; }
  if (d.carrozzeria() < 0.985 || d.meccanica() < 0.985) {
    const int x = LARGO - 132, y = 146;
    lastra(t, x, y, 120, officina > 0 ? 98 : 80, 0.9f, 0.13f);
    if (officina > 0) f_->piccolo.disegna(t, x + 60, y + 84, scritte.rimetti + ": officina +" + virgola(officina, 1) + " s", tinta(ARANCIO, 12), Allinea::centro, tinta(GRIGIO, 0));
    sagoma(t, x + 28, y + 4, 72 / chi().auto_.scheda().dim.lunghezza, d);
    const auto voce = [&](int yy, const char* n, double v) { f_->piccolo.disegna(t, x + 114, yy, n, tinta(GRIGIO, 10), Allinea::destra); f_->medio.disegna(t, x + 114, yy + 11, std::to_string(static_cast<int>(std::ceil(v * 100 - 0.01))) + "%", v > 0.96 ? tinta(GRIGIO, 14) : stato(v), Allinea::destra, tinta(GRIGIO, 0)); };
    voce(y + 8, "carrozzeria", d.carrozzeria()); voce(y + 42, "meccanica", d.meccanica());
  }
  // le ultime rotture
  int y = inquadratura() == Vista::abitacolo ? 276 : officina > 0 ? 254 : 236;
  for (auto i = annunci_.rbegin(); i != annunci_.rend() && y < (inquadratura() == Vista::abitacolo ? 340 : 350); ++i) {
    const double eta = tempo_ - i->quando;
    if (eta > 5 || chi().fase == Fase::arrivo) break;
    const int w = f_->medio.misura(i->testo) + 24, x = LARGO - 12 - static_cast<int>(w * satura(eta / 0.15) * satura((5 - eta) / 0.2));
    lastra(t, x, y, w, 19, 0.7f, 0.10f);
    t.rettangolo(x, y, 4, 19, i->grado >= 3 ? tinta(ROSSO, 10) : tinta(ARANCIO, i->grado == 2 ? 10 : 13));
    f_->medio.disegna(t, x + 12, y + 5, i->testo, tinta(GRIGIO, 15), Allinea::sinistra, tinta(GRIGIO, 0));
    y += 21;
  }
}

void Regia::scheda_danni(Tela& t) const {
  const Danni& d = chi().auto_.danni;
  const Scheda& s = chi().auto_.scheda();
  const auto& r = d.robustezza();
  const std::uint8_t bianco = tinta(GRIGIO, 15), chiaro = tinta(GRIGIO, 12), grigio = tinta(GRIGIO, 9), nero = tinta(GRIGIO, 0), oro = tinta(ARANCIO, 12);
  lastra(t, 24, 14, LARGO - 48, 512, 0.4f, 0.07f);
  f_->titolo.disegna(t, 44, 24, "RAPPORTO DEI DANNI", oro, Allinea::sinistra, nero);
  f_->grande.disegna(t, LARGO - 44, 26, s.nome, bianco, Allinea::destra, nero);
  f_->piccolo.disegna(t, LARGO - 44, 46, r.telaio, grigio, Allinea::destra);
  sagoma(t, 136, 66, 372 / s.dim.lunghezza, d);
  const auto barra = [&](int x, int y, int w, double h) {
    t.rettangolo(x, y, w, 6, tinta(GRIGIO, 2));
    t.rettangolo(x, y, static_cast<int>(std::ceil(w * h)), 6, h > 0.96 ? tinta(VERDE, 9) : stato(h));
  };
  const auto riga = [&](int x, int y, const std::string& n, const std::string& sotto, double h, bool via) {
    f_->piccolo.disegna(t, x, y, n, h > 0.96 ? chiaro : bianco);
    f_->piccolo.disegna(t, x + 212, y, sotto, grigio, Allinea::destra);
    if (via) f_->piccolo.disegna(t, x + 300, y, "perso", tinta(ROSSO, 11), Allinea::destra);
    else { barra(x + 222, y + 1, 48, h); f_->piccolo.disegna(t, x + 300, y, std::to_string(static_cast<int>(std::ceil(h * 100 - 0.01))), h > 0.96 ? grigio : bianco, Allinea::destra); }
  };
  f_->medio.disegna(t, 268, 66, "CARROZZERIA", oro);
  int y = 86;
  for (size_t i = 0; i < CARROZZERIA; ++i) {
    const Pezzo p = static_cast<Pezzo>(i);
    if (!d.presente(p)) continue;
    riga(268, y, nome(p), std::string(nome(r.parti[i].di)) + " " + virgola(r.parti[i].mm, 1), d.salute(p), d.staccato(p));
    y += 14;
  }
  f_->medio.disegna(t, 612, 66, "MECCANICA", oro);
  y = 86;
  for (size_t i = n_di(Pezzo::motore); i <= n_di(Pezzo::impianto); ++i) {
    const Pezzo p = static_cast<Pezzo>(i);
    if (!d.presente(p)) continue;
    std::string sotto;
    if (p == Pezzo::raffreddamento) sotto = r.ad_aria ? "aria e olio" : std::to_string(static_cast<int>(d.acqua())) + " °C, " + virgola(d.livello_acqua() * r.litri_acqua, 1) + " l";
    if (p == Pezzo::motore && r.ad_aria) sotto = "teste " + std::to_string(static_cast<int>(d.acqua() + 70)) + " °C";
    if (p == Pezzo::lubrificazione) sotto = virgola(d.pressione_olio(), 1) + " bar, " + std::to_string(static_cast<int>(d.olio())) + " °C";
    if (p == Pezzo::serbatoio) sotto = virgola(d.benzina(), 1) + " l";
    if (p == Pezzo::cambio && d.effetti().marce_rotte) sotto = d.effetti().marce_rotte & 4 ? "senza terza e seconda" : "senza terza";
    if (p == Pezzo::sterzo && std::fabs(d.effetti().storto) > 0.002) sotto = d.effetti().storto > 0 ? "tira a destra" : "tira a sinistra";
    riga(612, y, nome(p), sotto, d.salute(p), false);
    y += 14;
  }
  y += 12;
  f_->medio.disegna(t, 612, y, "RUOTE", oro);
  static const char* ANGOLI[] = {"ant. sin.", "ant. des.", "post. sin.", "post. des."};
  for (int i = 0; i < 4; ++i) f_->piccolo.disegna(t, 612 + 128 + i * 57, y + 3, ANGOLI[i], grigio, Allinea::centro);
  y += 20;
  const std::pair<const char*, Pezzo> voci[] = {{"sospensione", Pezzo::sosp_as}, {"freno", Pezzo::freno_as}, {"cerchio", Pezzo::cerchio_as}, {"gomma", Pezzo::gomma_as}};
  for (const auto& [n, p] : voci) {
    f_->piccolo.disegna(t, 612, y, n, chiaro);
    for (size_t i = 0; i < 4; ++i) barra(612 + 108 + static_cast<int>(i) * 57, y + 1, 40, d.salute(di_ruota(p, i)));
    y += 14;
  }
  const auto numeri = [&](const char* n, const auto& f) { f_->piccolo.disegna(t, 612, y, n, chiaro); for (size_t i = 0; i < 4; ++i) f_->piccolo.disegna(t, 612 + 128 + static_cast<int>(i) * 57, y, f(i), bianco, Allinea::centro); y += 14; };
  numeri("pressione", [&](size_t i) { return std::to_string(static_cast<int>(d.pressione(i) * 100 + 0.5)) + "%"; });
  numeri("consumo", [&](size_t i) { return std::to_string(static_cast<int>(std::min(1.0, d.usura(i)) * 100 + 0.5)) + "%"; });
  numeri("temperatura freni", [&](size_t i) { return std::to_string(static_cast<int>(chi().auto_.ruote[i].temperatura_freno)) + " °C"; });
  // che cosa cambia per chi guida, dal più pesante
  const auto& e = d.effetti();
  const auto cento = [](double v) { return std::to_string(static_cast<int>(std::lround(std::fabs(v) * 100))) + "%"; };
  const auto minimo = [](const std::array<double, 4>& a) { return *std::min_element(a.begin(), a.end()); };
  std::vector<std::pair<double, std::string>> dice;
  const auto se = [&](double quanto, double soglia, const std::string& che) { if (quanto > soglia) dice.emplace_back(quanto, che); };
  if (e.a_vuoto) dice.emplace_back(9, "il motore non arriva più alle ruote");
  se(1 - e.coppia, 0.02, "coppia in meno: " + cento(1 - e.coppia));
  se(1 - e.giri, 0.02, "fuorigiri più basso: " + cento(1 - e.giri));
  if (s.mot.turbo) se(1 - e.turbo, 0.03, "pressione del turbo in meno: " + cento(1 - e.turbo));
  se(1 - e.disco, 0.03, "la frizione slitta sopra il " + cento(e.disco) + " della coppia");
  if (e.marce_rotte) { std::string m; for (int g = 1; g < 10; ++g) if (e.marce_rotte >> g & 1) m += (m.empty() ? "" : ", ") + std::to_string(g); dice.emplace_back(0.8, "marce che non entrano: " + m); }
  se(1 - minimo(e.freno), 0.04, "una ruota frena il " + cento(1 - minimo(e.freno)) + " in meno");
  se(1 - minimo(e.aderenza), 0.02, "una gomma tiene il " + cento(1 - minimo(e.aderenza)) + " in meno");
  se(1 - minimo(e.smorza), 0.10, "un ammortizzatore è scarico: " + cento(1 - minimo(e.smorza)));
  se(1 - e.sterzo, 0.03, "sterza il " + cento(1 - e.sterzo) + " in meno");
  se(std::fabs(e.storto) * 8, 0.04, std::string("il volante tira a ") + (e.storto > 0 ? "destra" : "sinistra"));
  se(e.cx - 1, 0.02, "resistenza dell'aria in più: " + cento(e.cx - 1));
  se(std::fabs(e.cz_ant) + std::fabs(e.cz_post), 0.03, "carico aerodinamico perso " + std::string(std::fabs(e.cz_ant) > std::fabs(e.cz_post) ? "davanti" : "dietro"));
  std::stable_sort(dice.begin(), dice.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  y += 12;
  f_->medio.disegna(t, 612, y, "NELLA GUIDA", oro);
  y += 20;
  if (dice.empty()) f_->piccolo.disegna(t, 612, y, "tutto come nuovo", grigio);
  for (size_t i = 0; i < dice.size() && y < 466; ++i, y += 14) f_->piccolo.disegna(t, 612, y, dice[i].second, dice[i].first > 0.35 ? tinta(ARANCIO, 12) : chiaro);
  // il registro: gli ultimi guasti, dal più recente
  y = 408;
  f_->medio.disegna(t, 268, y, "REGISTRO", oro);
  y += 20;
  if (d.notizie().empty()) f_->piccolo.disegna(t, 268, y, "nessun guasto", grigio);
  for (auto n = d.notizie().rbegin(); n != d.notizie().rend() && y < 466; ++n) {
    const std::string q = annuncio(d, *n);
    if (q.empty()) continue;
    f_->piccolo.disegna(t, 268, y, q, chiaro);
    f_->piccolo.disegna(t, 568, y, std::to_string(static_cast<int>(d.tempo() - n->quando)) + " s fa", grigio, Allinea::destra);
    y += 14;
  }
  // sotto: la struttura e il conto
  double piu = 0;
  for (size_t z = 0; z < ZONE; ++z) piu = std::max(piu, d.schiaccia(static_cast<Zona>(z)));
  f_->piccolo.disegna(t, 136, 452, "rientro massimo " + std::to_string(static_cast<int>(piu * 100 + 0.5)) + " cm", grigio, Allinea::centro);
  const auto conto = [&](int x, const char* n, const std::string& v) { f_->piccolo.disegna(t, x, 480, n, grigio); f_->grande.disegna(t, x, 494, v, bianco, Allinea::sinistra, nero); };
  conto(44, "carrozzeria", std::to_string(static_cast<int>(std::ceil(d.carrozzeria() * 100 - 0.01))) + "%");
  conto(150, "meccanica", std::to_string(static_cast<int>(std::ceil(d.meccanica() * 100 - 0.01))) + "%");
  conto(268, "colpo più forte", std::to_string(static_cast<int>(chi().colpo_massimo * 3.6)) + " km/h");
  conto(400, "botta più forte alle ruote", virgola(d.botta_piu_forte(), 1) + " m/s");
  conto(590, "in officina", virgola(chi().officina, 1) + " s");
  conto(700, "danni", nome(d.severita));
  f_->medio.disegna(t, LARGO - 44, 498, scritte.danni + ": telaio", oro, Allinea::destra);
}

}  // namespace grafica
