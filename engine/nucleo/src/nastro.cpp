#include "nucleo/nastro.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace nucleo {
namespace {
constexpr double GRADINI = 32767;
constexpr std::uint32_t PASSI_MASSIMI = 480u * 3600 * 3;                          // tre ore: nessuna gara dura tanto
constexpr size_t ISTANTI = 260;                    // oltre, se ne tiene uno sì e uno no

[[noreturn]] void rovinato() { throw std::runtime_error("la registrazione è rovinata"); }
std::int16_t corto(double v) { return static_cast<std::int16_t>(std::lround(limita(v, -32767, 32767))); }
std::int32_t lungo(double v) { return static_cast<std::int32_t>(std::llround(limita(v, -2e9, 2e9))); }
std::uint8_t ottavo(double v) { return static_cast<std::uint8_t>(std::lround(limita(v, 0, 1) * 255)); }

// numeri interi in pochi byte: sette bit alla volta, col segno in fondo
void scrivi(std::string& s, std::int64_t v) {
  auto u = (static_cast<std::uint64_t>(v) << 1) ^ static_cast<std::uint64_t>(v >> 63);
  while (u >= 128) { s += static_cast<char>(u | 128); u >>= 7; }
  s += static_cast<char>(u);
}
struct Lettore {
  const std::string& d;
  size_t p = 0;
  std::int64_t uno() {
    std::uint64_t u = 0;
    for (int k = 0; k < 64; k += 7) {
      if (p >= d.size()) rovinato();
      const auto b = static_cast<std::uint8_t>(d[p++]);
      u |= static_cast<std::uint64_t>(b & 127) << k;
      if (b < 128) return static_cast<std::int64_t>(u >> 1) ^ -static_cast<std::int64_t>(u & 1);
    }
    rovinato();
  }
  std::int64_t fra(std::int64_t a, std::int64_t b) { const auto v = uno(); if (v < a || v > b) rovinato(); return v; }
};
std::int64_t somma(std::int64_t a, std::int64_t b) { return static_cast<std::int64_t>(static_cast<std::uint64_t>(a) + static_cast<std::uint64_t>(b)); }
double giro(double a) { return a - std::floor(a / (2 * PI) + 0.5) * 2 * PI; }      // fra -PI e PI
}  // namespace

// ---- i comandi -----------------------------------------------------------------------------------------------------
Comandi Nastro::arrotonda(const Comandi& c) {
  return {std::round(satura(c.gas) * GRADINI) / GRADINI, std::round(satura(c.freno) * GRADINI) / GRADINI, std::round(limita(c.sterzo, -1, 1) * GRADINI) / GRADINI, c.freno_mano, c.cambio > 0 ? 1 : c.cambio < 0 ? -1 : 0};
}
Comandi Nastro::comandi(const Tratto& t) { return {t.gas / GRADINI, t.freno / GRADINI, t.sterzo / GRADINI, t.mano, t.cambio}; }

void Nastro::aggiungi(const Comandi& c) {
  const Tratto t{passi++, corto(c.gas * GRADINI), corto(c.freno * GRADINI), corto(c.sterzo * GRADINI), static_cast<std::int8_t>(c.cambio), c.freno_mano};
  if (!tratti.empty()) if (const auto& u = tratti.back(); u.gas == t.gas && u.freno == t.freno && u.sterzo == t.sterzo && u.cambio == t.cambio && u.mano == t.mano) return;
  tratti.push_back(t);
}
size_t Nastro::tratto(std::uint32_t passo) const {
  const auto i = std::upper_bound(tratti.begin(), tratti.end(), passo, [](std::uint32_t p, const Tratto& t) { return p < t.da; });
  return i == tratti.begin() ? 0 : static_cast<size_t>(i - tratti.begin()) - 1;
}
void Nastro::taglia(std::uint32_t a) {
  if (a >= passi) return;
  passi = a;
  while (!tratti.empty() && tratti.back().da >= a) tratti.pop_back();
  while (!eventi.empty() && eventi.back().passo >= a) eventi.pop_back();
}
std::string Nastro::byte() const {
  std::string s;
  scrivi(s, passi); scrivi(s, static_cast<std::int64_t>(tratti.size())); scrivi(s, static_cast<std::int64_t>(eventi.size()));
  std::int64_t p = 0, g = 0, f = 0, z = 0;         // una colonna per volta: si comprimono molto meglio
  for (const auto& t : tratti) { scrivi(s, t.da - p); p = t.da; }
  for (const auto& t : tratti) { scrivi(s, t.gas - g); g = t.gas; }
  for (const auto& t : tratti) { scrivi(s, t.freno - f); f = t.freno; }
  for (const auto& t : tratti) { scrivi(s, t.sterzo - z); z = t.sterzo; }
  for (const auto& t : tratti) scrivi(s, (t.cambio + 1) * 2 + (t.mano ? 1 : 0));
  p = 0;
  for (const auto& e : eventi) { scrivi(s, e.passo - p); p = e.passo; scrivi(s, static_cast<int>(e.che)); scrivi(s, e.valore); }
  return s;
}
Nastro Nastro::leggi(const std::string& byte) {
  Lettore l{byte};
  Nastro n;
  n.passi = static_cast<std::uint32_t>(l.fra(0, PASSI_MASSIMI));
  const auto quanti = static_cast<size_t>(l.fra(0, n.passi)), eventi_ = static_cast<size_t>(l.fra(0, 1000000));
  if (quanti * 5 + eventi_ * 3 > byte.size()) rovinato();                        // ogni numero occupa almeno un byte: prima di riservare si controlla
  n.tratti.resize(quanti);
  std::int64_t v = 0;
  for (size_t i = 0; i < quanti; ++i) { v += l.fra(i ? 1 : 0, PASSI_MASSIMI); if (v >= n.passi || (i == 0 && v != 0)) rovinato(); n.tratti[i].da = static_cast<std::uint32_t>(v); }
  const auto colonna = [&](auto campo, std::int64_t a, std::int64_t b) { v = 0; for (auto& t : n.tratti) { v += l.fra(-65535, 65535); if (v < a || v > b) rovinato(); t.*campo = static_cast<std::int16_t>(v); } };
  colonna(&Tratto::gas, 0, 32767); colonna(&Tratto::freno, 0, 32767); colonna(&Tratto::sterzo, -32767, 32767);
  for (auto& t : n.tratti) { const auto k = l.fra(0, 5); t.mano = k & 1; t.cambio = static_cast<std::int8_t>(k / 2 - 1); }
  if (n.passi && n.tratti.empty()) rovinato();
  v = 0;
  for (size_t i = 0; i < eventi_; ++i) {
    v += l.fra(0, PASSI_MASSIMI);
    if (v > n.passi) rovinato();
    const auto che = static_cast<Che>(l.fra(0, 2));
    n.eventi.push_back({static_cast<std::uint32_t>(v), che, static_cast<std::uint8_t>(l.fra(0, che == Che::aiuti ? 15 : che == Che::severita ? 3 : 0))});
  }
  return n;
}

// ---- la traccia ----------------------------------------------------------------------------------------------------
void Attimo::su(Veicolo& v) const {
  const Scheda& s = v.scheda();
  v.pos = pos; v.vel = vel; v.q = q; v.rot = {};
  for (size_t i = 0; i < 4; ++i) {
    Ruota& r = v.ruote[i];
    r.angolo = angolo[i]; r.corsa = corsa[i]; r.punta = punta[i]; r.sterzata = i < 2 ? punta[i] : 0;
    r.inclina = (i % 2 ? 1 : -1) * s.geo.campanatura[i / 2];
    r.omega = velocita / (i < 2 ? s.gom.raggio_ant : s.gom.raggio_post);
    r.contatto = (appoggi >> i & 1) != 0;
    r.carico = 0; r.rho = 0;                       // niente fumo: quanto slittava non è scritto
  }
  v.giri_rad = giri * PI / 30; v.marcia = marcia; v.cambiata = 0;
  v.gas_effettivo = gas; v.cremagliera = (punta[0] + punta[1]) / 2;
}

template <class F> void Traccia::colonne(F&& f) {  // ogni campo, con quante volte si fa la differenza dal precedente e se gira
  for (size_t k = 0; k < 3; ++k) f([k](auto& q) -> auto& { return q.pos[k]; }, 2);
  for (size_t k = 0; k < 4; ++k) f([k](auto& q) -> auto& { return q.q[k]; }, 1);
  for (size_t k = 0; k < 4; ++k) f([k](auto& q) -> auto& { return q.angolo[k]; }, 1);
  for (size_t k = 0; k < 4; ++k) f([k](auto& q) -> auto& { return q.corsa[k]; }, 1);
  for (size_t k = 0; k < 4; ++k) f([k](auto& q) -> auto& { return q.punta[k]; }, 1);
  f([](auto& q) -> auto& { return q.giri; }, 1); f([](auto& q) -> auto& { return q.velocita; }, 1); f([](auto& q) -> auto& { return q.sterzo; }, 1);
  f([](auto& q) -> auto& { return q.gas; }, 1); f([](auto& q) -> auto& { return q.freno; }, 1); f([](auto& q) -> auto& { return q.segni; }, 1); f([](auto& q) -> auto& { return q.marcia; }, 1);
  f([](auto& q) -> auto& { return q.orologio; }, 2); f([](auto& q) -> auto& { return q.penalita; }, 1); f([](auto& q) -> auto& { return q.metri; }, 2);
}

void Traccia::aggiungi(const Gara& g, const Comandi& c) {
  const Veicolo& v = g.auto_;
  Fotogramma q;
  q.pos = {lungo(v.pos.x * 4096), lungo(v.pos.y * 4096), lungo(v.pos.z * 4096)};
  double segno_ = 1;                               // un quaternione e il suo opposto sono la stessa posa: si tiene quello vicino al precedente
  if (!f_.empty()) { const auto& p = f_.back().q; if (v.q.w * p[0] + v.q.x * p[1] + v.q.y * p[2] + v.q.z * p[3] < 0) segno_ = -1; }
  q.q = {corto(v.q.w * segno_ * GRADINI), corto(v.q.x * segno_ * GRADINI), corto(v.q.y * segno_ * GRADINI), corto(v.q.z * segno_ * GRADINI)};
  for (size_t i = 0; i < 4; ++i) {
    q.angolo[i] = corto(giro(v.ruote[i].angolo) / PI * GRADINI);
    q.corsa[i] = corto(v.ruote[i].corsa * 1e4); q.punta[i] = corto(v.ruote[i].punta * 1e4);
    if (v.ruote[i].contatto) q.segni = static_cast<std::uint8_t>(q.segni | 1u << i);
  }
  q.segni = static_cast<std::uint8_t>(q.segni | static_cast<unsigned>(g.fase) << 4);
  q.giri = corto(v.giri()); q.velocita = corto(v.velocita() * 100); q.sterzo = corto(c.sterzo * GRADINI);
  q.gas = ottavo(c.gas); q.freno = ottavo(c.freno); q.marcia = static_cast<std::int8_t>(v.marcia);
  q.orologio = lungo(g.orologio() * 1000); q.penalita = lungo(g.penalita * 1000); q.metri = lungo(g.metri() * 1000);
  f_.push_back(q);
}

bool Traccia::stacco(const Fotogramma& a, const Fotogramma& b) {
  const double dx = (b.pos[0] - a.pos[0]) / 4096.0, dy = (b.pos[1] - a.pos[1]) / 4096.0, dz = (b.pos[2] - a.pos[2]) / 4096.0;
  return a.penalita != b.penalita || dx * dx + dy * dy + dz * dz > 81;            // nove metri in un ventesimo di secondo non li fa nessuna
}

Attimo Traccia::fra(size_t i, double t) const {
  Attimo r;
  if (f_.empty()) return r;
  i = std::min(i, f_.size() - 1);
  const Fotogramma& a = f_[i];
  const bool ultimo = i + 1 >= f_.size() || stacco(a, f_[i + 1]);
  const Fotogramma& b = ultimo ? a : f_[i + 1];
  t = ultimo ? 0 : satura(t);
  constexpr double DT = OGNI * PASSO;
  const auto p = [&](const Fotogramma& f) { return Vec3{f.pos[0] / 4096.0, f.pos[1] / 4096.0, f.pos[2] / 4096.0}; };
  const auto velocita = [&](size_t k) {            // dai vicini, senza scavalcare una rimessa
    const bool prima = k > 0 && !stacco(f_[k - 1], f_[k]), poi = k + 1 < f_.size() && !stacco(f_[k], f_[k + 1]);
    if (!prima && !poi) return Vec3{};
    return (p(f_[poi ? k + 1 : k]) - p(f_[prima ? k - 1 : k])) / (DT * (prima && poi ? 2 : 1));
  };
  const Vec3 pa = p(a), pb = p(b), va = velocita(i), vb = ultimo ? va : velocita(i + 1);
  const double t2 = t * t, t3 = t2 * t;
  r.pos = pa * (2 * t3 - 3 * t2 + 1) + va * ((t3 - 2 * t2 + t) * DT) + pb * (3 * t2 - 2 * t3) + vb * ((t3 - t2) * DT);
  r.vel = mescola(va, vb, t);
  const auto misto = [&](double x, double y) { return x + (y - x) * t; };
  r.q = {misto(a.q[0], b.q[0]), misto(a.q[1], b.q[1]), misto(a.q[2], b.q[2]), misto(a.q[3], b.q[3])};
  if (r.q.w == 0 && r.q.x == 0 && r.q.y == 0 && r.q.z == 0) r.q = Quat{}; else r.q.normalizza();
  r.velocita = misto(a.velocita, b.velocita) / 100;
  for (size_t k = 0; k < 4; ++k) {                 // fra due fotogrammi una ruota può fare più di un giro: quanti lo dice la velocità
    const double da = a.angolo[k] / GRADINI * PI, resto = giro(b.angolo[k] / GRADINI * PI - da), atteso = r.velocita * DT / 0.31;
    r.angolo[k] = da + (resto + std::round((atteso - resto) / (2 * PI)) * 2 * PI) * t;
    r.corsa[k] = misto(a.corsa[k], b.corsa[k]) / 1e4; r.punta[k] = misto(a.punta[k], b.punta[k]) / 1e4;
  }
  r.giri = misto(a.giri, b.giri); r.sterzo = misto(a.sterzo, b.sterzo) / GRADINI; r.gas = misto(a.gas, b.gas) / 255; r.freno = misto(a.freno, b.freno) / 255;
  r.marcia = a.marcia; r.appoggi = a.segni & 15; r.fase = static_cast<Fase>(a.segni >> 4 & 3);
  r.orologio = misto(a.orologio, b.orologio) / 1000; r.penalita = a.penalita / 1000.0; r.metri = misto(a.metri, b.metri) / 1000;
  return r;
}
Attimo Traccia::a_passo(double passo) const { const double k = std::max(0.0, passo / OGNI); return fra(static_cast<size_t>(k), k - std::floor(k)); }
Attimo Traccia::a_orologio(double s) const {
  const auto ms = s * 1000;
  // l'ultimo fotogramma con l'orologio non oltre: chi si è fermato per un guaio riparte da dove l'hanno rimesso
  const auto i = std::upper_bound(f_.begin(), f_.end(), ms, [](double v, const Fotogramma& f) { return v < f.orologio; });
  if (i == f_.begin()) return fra(0, 0);
  const auto k = static_cast<size_t>(i - f_.begin()) - 1;
  const double dopo = i == f_.end() ? f_[k].orologio : i->orologio;
  return fra(k, dopo > f_[k].orologio ? (ms - f_[k].orologio) / (dopo - f_[k].orologio) : 0);
}
double Traccia::fine() const { return f_.empty() ? 0 : f_.back().orologio / 1000.0; }
double Traccia::scarto(size_t i, const Gara& g) const { return i < f_.size() ? norma(Vec3{f_[i].pos[0] / 4096.0, f_[i].pos[1] / 4096.0, f_[i].pos[2] / 4096.0} - g.auto_.pos) : 0; }
std::vector<std::pair<double, double>> Traccia::passaggi() const {
  std::vector<std::pair<double, double>> v;
  for (const auto& f : f_) {
    if (static_cast<Fase>(f.segni >> 4 & 3) == Fase::semaforo) continue;
    const double m = f.metri / 1000.0, t = (f.orologio + f.penalita) / 1000.0;
    if (v.empty() || m > v.back().first) v.emplace_back(m, v.empty() ? t : std::max(t, v.back().second));
    if (static_cast<Fase>(f.segni >> 4 & 3) == Fase::arrivo) break;               // dopo la linea l'orologio è fermo
  }
  return v;
}

std::string Traccia::byte() const {
  std::string s;
  scrivi(s, static_cast<std::int64_t>(f_.size()));
  colonne([&](auto campo, int volte) {
    std::int64_t prima = 0, passo = 0;
    for (const auto& q : f_) { const std::int64_t v = campo(q), d = v - prima; scrivi(s, volte == 2 ? d - passo : d); prima = v; passo = d; }
  });
  return s;
}
Traccia Traccia::leggi(const std::string& byte) {
  Lettore l{byte};
  Traccia t;
  const auto n = static_cast<size_t>(l.fra(0, PASSI_MASSIMI / OGNI + 1));
  if (n * 29 > byte.size()) rovinato();
  t.f_.resize(n);
  colonne([&](auto campo, int volte) {
    std::int64_t prima = 0, passo = 0;
    for (auto& q : t.f_) {
      auto& dove = campo(q);
      using T = std::remove_reference_t<decltype(dove)>;
      const std::int64_t letto = l.uno(), d = volte == 2 ? somma(letto, passo) : letto, v = somma(prima, d);
      if (v < std::numeric_limits<T>::min() || v > std::numeric_limits<T>::max()) rovinato();
      dove = static_cast<T>(v); prima = v; passo = d;
    }
  });
  for (size_t i = 1; i < n; ++i) if (t.f_[i].orologio < t.f_[i - 1].orologio) rovinato();        // ci si cerca dentro: deve crescere
  return t;
}

double Fantasma::tempo_a(double metri) const {
  if (p_.empty() || metri < p_.front().first || metri > p_.back().first) return -1;
  const auto i = std::lower_bound(p_.begin(), p_.end(), metri, [](const auto& a, double m) { return a.first < m; });
  if (i == p_.begin()) return i->second;
  const auto& a = *(i - 1);
  return a.second + (i->second - a.second) * (metri - a.first) / (i->first - a.first);
}

// ---- la ripresa ----------------------------------------------------------------------------------------------------
const char* nome(Fatto::Che c) {
  static const char* N[] = {"via", "salto", "botta", "guasto", "incidente", "rimessa in pista", "sorpasso", "superato", "contatto", "traguardo", "arriva l'avversario"};
  return N[static_cast<size_t>(c) % 11];
}

Ripresa::Ripresa(Campo c) : campo_(c) { da_capo(); }

void Ripresa::da_capo() {
  nastro_ = {}; mia_.svuota(); sua_.svuota(); fatti_.clear(); istanti_.clear();
  ogni_ = 1200; ora_ = da_fermo_ = 0; tratto_ = evento_ = 0; presente_ = {}; c_ora_ = {}; v_ = {}; impronta_ = 0; finale_ = scarto_ = 0;
  rivede_ = fermo_ = stacco_ = false; esatta_ = true;
  v_.dette = campo_.io().auto_.danni.dette();
  mia_.aggiungi(campo_.io(), {});
  if (campo_.lui()) sua_.aggiungi(*campo_.lui(), {});
  istanti_.push_back(copia(0));
}

Ripresa::Istante Ripresa::copia(std::uint32_t passo) const {
  Istante i;
  i.passo = passo;
  if (campo_.due) i.due = std::make_shared<const Duello>(*campo_.due); else i.sola = std::make_shared<const Gara>(*campo_.sola);
  return i;
}
void Ripresa::rimetti_com_era(const Istante& i) { if (campo_.due) *campo_.due = *i.due; else *campo_.sola = *i.sola; stacco_ = true; }

void Ripresa::fotografa() {
  if (ora_ % ogni_ || (!istanti_.empty() && istanti_.back().passo >= ora_)) return;
  if (istanti_.size() >= ISTANTI) {                // una corsa lunga: copie più rade, non più memoria
    ogni_ *= 2;
    std::deque<Istante> meno;
    for (auto& i : istanti_) if (i.passo % ogni_ == 0) meno.push_back(std::move(i));
    istanti_ = std::move(meno);
    if (ora_ % ogni_) return;
  }
  istanti_.push_back(copia(ora_));
}

void Ripresa::annota(Fatto::Che c, double valore, const std::string& testo, std::uint32_t indietro) {
  if (fatti_.size() > 2000) return;
  Fatto f{ora_ > indietro ? ora_ - indietro : 0, c, valore, testo};
  auto i = fatti_.end();
  while (i != fatti_.begin() && (i - 1)->passo > f.passo) --i;
  v_.quale = static_cast<size_t>(i - fatti_.begin());
  fatti_.insert(i, std::move(f));
}

void Ripresa::dopo() {
  using Che = Fatto::Che;
  const Gara& g = campo_.io();
  const Veicolo& a = g.auto_;
  if (ora_ % Traccia::OGNI == 0) {
    mia_.aggiungi(g, c_ora_);
    if (campo_.due) sua_.aggiungi(campo_.due->lui, campo_.due->comandi_suoi());
  }
  if (g.fase != v_.io) {
    if (v_.io == Fase::semaforo) annota(Che::via);
    if (g.fase == Fase::incidente) annota(Che::incidente, 0, g.causa);
    if (g.fase == Fase::arrivo) annota(Che::arrivo, g.tempo_finale);
    v_.io = g.fase;
  }
  if (g.salti > v_.salti) { annota(Che::salto, v_.volo, "", static_cast<std::uint32_t>(v_.volo / PASSO)); v_.salti = g.salti; }
  if (g.volo > 0) v_.volo = g.volo;
  // una botta sola anche se la lamiera tocca per più passi di fila: vale la più forte, sommata come fa la gara
  v_.botta = std::max(0.0, v_.botta - PASSO * 6) + a.urto();
  if (v_.botta > 2.5 && g.fase != Fase::semaforo) {
    if (v_.botta_a && ora_ - v_.botta_a < 480 && v_.quale < fatti_.size() && fatti_[v_.quale].che == Che::botta) fatti_[v_.quale].valore = std::max(fatti_[v_.quale].valore, v_.botta);
    else { annota(Che::botta, v_.botta); v_.botta_a = ora_; }
  }
  if (a.danni.dette() != v_.dette) {
    const auto& n = a.danni.notizie();
    const size_t nuove = std::min(a.danni.dette() > v_.dette ? a.danni.dette() - v_.dette : 0, n.size());
    for (size_t i = n.size() - nuove; i < n.size(); ++i) if (n[i].grado == 3 && n_di(n[i].chi) >= CARROZZERIA) annota(Che::guasto, 0, nucleo::nome(n[i].chi));
    v_.dette = a.danni.dette();
  }
  if (const Duello* d = campo_.due) {
    if (d->sorpassi_miei > v_.miei) { annota(Che::sorpasso); v_.miei = d->sorpassi_miei; }
    if (d->sorpassi_suoi > v_.suoi) { annota(Che::superato); v_.suoi = d->sorpassi_suoi; }
    if (d->contatti > v_.contatti) { annota(Che::contatto, d->urto.forza); v_.contatti = d->contatti; }
    if (d->lui.fase == Fase::arrivo && v_.lui != Fase::arrivo) annota(Che::arrivo_suo, d->lui.tempo_finale);
    v_.lui = d->lui.fase;
  }
}

Comandi Ripresa::passo(const Comandi& grezzi) {
  const Comandi c = Nastro::arrotonda(grezzi);
  if (rivede_) return c;
  Gara& g = campo_.io();
  if (fermo_) { campo_.passo(c); return c; }
  // ciò che si è toccato da menu e tasti si scopre guardando: nessuno deve ricordarsi di dirlo
  const std::uint8_t a = Nastro::in_byte(g.auto_.aiuti), s = static_cast<std::uint8_t>(g.auto_.danni.severita);
  const auto ultimo = [&](Nastro::Che che) { for (auto i = nastro_.eventi.rbegin(); i != nastro_.eventi.rend(); ++i) if (i->che == che) return static_cast<int>(i->valore); return -1; };
  if (nastro_.passi == 0 || ultimo(Nastro::Che::aiuti) != a) nastro_.evento(Nastro::Che::aiuti, a);
  if (nastro_.passi == 0 || ultimo(Nastro::Che::severita) != s) nastro_.evento(Nastro::Che::severita, s);
  nastro_.aggiungi(c);
  campo_.passo(c);
  c_ora_ = c;
  ora_ = nastro_.passi;
  dopo();
  fotografa();
  // tagliato il traguardo il nastro gira ancora finché c'è qualcosa da vedere, poi si ferma da solo
  const Gara* l = campo_.lui();
  if (g.fase == Fase::arrivo && (!l || l->fase == Fase::arrivo)) da_fermo_ += 1; else da_fermo_ = 0;
  if (da_fermo_ >= 480 * 6 || nastro_.passi >= PASSI_MASSIMI) { impronta_ = campo_.impronta(); fermo_ = true; }
  return c;
}

void Ripresa::rimetti() {
  if (rivede_) return;
  const Gara& g = campo_.io();
  const int prima = g.rimesse;
  const double era = g.penalita;
  campo_.rimetti();
  if (fermo_ || g.rimesse == prima) return;
  nastro_.evento(Nastro::Che::rimessa);
  annota(Fatto::Che::rimessa, g.penalita - era);
  v_.io = g.fase; v_.volo = 0; v_.botta = 0;
}

void Ripresa::un_passo() {
  while (evento_ < nastro_.eventi.size() && nastro_.eventi[evento_].passo <= ora_) {
    const auto& e = nastro_.eventi[evento_++];
    Gara& g = campo_.io();
    if (e.che == Nastro::Che::aiuti) g.auto_.aiuti = Nastro::da_byte(e.valore);
    else if (e.che == Nastro::Che::severita) { g.severita(static_cast<Severita>(e.valore)); if (campo_.due) campo_.due->lui.severita(static_cast<Severita>(e.valore)); }
    else { campo_.rimetti(); stacco_ = true; }
  }
  while (tratto_ + 1 < nastro_.tratti.size() && nastro_.tratti[tratto_ + 1].da <= ora_) ++tratto_;
  c_ora_ = Nastro::comandi(nastro_.tratti[tratto_]);
  campo_.passo(c_ora_);
  ++ora_;
}

void Ripresa::apri() {
  if (rivede_) return;
  if (!fermo_) impronta_ = campo_.impronta();
  presente_ = copia(nastro_.passi);
  finale_ = campo_.io().tempo_finale;
  rivede_ = true;
  vai(0);
}
void Ripresa::chiudi() {
  if (!rivede_) return;
  rimetti_com_era(presente_);
  presente_ = {};
  rivede_ = false; ora_ = nastro_.passi;
}

bool Ripresa::avanza(std::uint32_t quanti) {
  if (!rivede_) return false;
  if (!esatta_) { ora_ = std::min(nastro_.passi, ora_ + quanti); mostra(); return ora_ < nastro_.passi; }
  for (; quanti && ora_ < nastro_.passi; --quanti) un_passo();
  return ora_ < nastro_.passi;
}

void Ripresa::vai(std::uint32_t passo) {
  if (!rivede_) return;
  passo = std::min(passo, nastro_.passi);
  if (!esatta_) { ora_ = passo; stacco_ = true; mostra(); return; }
  const auto i = std::upper_bound(istanti_.begin(), istanti_.end(), passo, [](std::uint32_t p, const Istante& q) { return p < q.passo; });
  const Istante& q = i == istanti_.begin() ? istanti_.front() : *(i - 1);
  if (passo < ora_ || q.passo > ora_) {
    rimetti_com_era(q);
    ora_ = q.passo;
    tratto_ = nastro_.tratto(ora_);
    evento_ = static_cast<size_t>(std::lower_bound(nastro_.eventi.begin(), nastro_.eventi.end(), ora_, [](const Nastro::Evento& e, std::uint32_t p) { return e.passo < p; }) - nastro_.eventi.begin());
    c_ora_ = nastro_.tratti.empty() ? Comandi{} : Nastro::comandi(nastro_.tratti[tratto_]);
  }
  while (ora_ < passo) un_passo();
}

bool Ripresa::continua() {
  if (!rivede_ || !esatta_ || campo_.io().fase == Fase::arrivo) return false;
  nastro_.taglia(ora_);
  mia_.taglia(ora_ / Traccia::OGNI + 1); sua_.taglia(ora_ / Traccia::OGNI + 1);
  while (!istanti_.empty() && istanti_.back().passo > ora_) istanti_.pop_back();
  while (!fatti_.empty() && fatti_.back().passo >= ora_ && ora_ > 0) fatti_.pop_back();
  const Gara& g = campo_.io();
  v_ = {};
  v_.io = g.fase; v_.salti = g.salti; v_.volo = g.volo; v_.dette = g.auto_.danni.dette();
  if (const Duello* d = campo_.due) { v_.lui = d->lui.fase; v_.miei = d->sorpassi_miei; v_.suoi = d->sorpassi_suoi; v_.contatti = d->contatti; }
  presente_ = {}; rivede_ = fermo_ = false; da_fermo_ = 0; impronta_ = 0;
  return true;
}

bool Ripresa::ripercorri(Nastro n, Traccia mia, Traccia sua, unsigned long long impronta, double tempo_finale, const std::function<bool(double)>& avanti) {
  da_capo();
  nastro_ = std::move(n);
  rivede_ = true;
  Traccia vera = std::move(mia), vera_sua = std::move(sua);
  while (ora_ < nastro_.passi) {
    if (avanti && ora_ % 4800 == 0 && !avanti(static_cast<double>(ora_) / nastro_.passi)) { esatta_ = false; return false; }
    const size_t era = evento_;
    const double prima = campo_.io().penalita;
    un_passo();
    for (size_t e = era; e < evento_; ++e) if (nastro_.eventi[e].che == Nastro::Che::rimessa) { annota(Fatto::Che::rimessa, std::max(0.0, campo_.io().penalita - prima), "", 1); v_.io = campo_.io().fase; v_.volo = 0; v_.botta = 0; }
    dopo();
    fotografa();
    if (ora_ % Traccia::OGNI == 0) {
      const size_t k = ora_ / Traccia::OGNI;
      scarto_ = std::max(scarto_, vera.scarto(k, campo_.io()));
      if (campo_.lui()) scarto_ = std::max(scarto_, vera_sua.scarto(k, *campo_.lui()));
      if (scarto_ > 0.5) break;                    // non è più la stessa corsa: inutile andare avanti
    }
  }
  impronta_ = campo_.impronta();
  finale_ = tempo_finale;
  fermo_ = true;                                   // da un file non si registra oltre, finché non si riprende a guidare
  // un altro processore può arrotondare diversamente l'ultima cifra: se in fondo l'auto è negli stessi cinque centimetri, è la stessa corsa
  esatta_ = impronta_ == impronta || (ora_ == nastro_.passi && scarto_ < 0.05 && std::fabs(campo_.io().tempo_finale - tempo_finale) < 0.002);
  presente_ = copia(ora_);
  if (!esatta_) {
    mia_ = std::move(vera); sua_ = std::move(vera_sua);
    rimetti_com_era(istanti_.front());
    istanti_.clear(); fatti_.clear(); v_ = {};
    std::uint32_t p = 0;                           // dalla traccia si ricavano almeno via, rimesse e arrivo
    Attimo prima = mia_.a_passo(0);
    for (size_t k = 1; k < mia_.quanti(); ++k, prima = mia_.a_passo(p)) {
      p = static_cast<std::uint32_t>(k) * Traccia::OGNI;
      const Attimo q = mia_.a_passo(p);
      ora_ = p;
      if (prima.fase == Fase::semaforo && q.fase != Fase::semaforo) annota(Fatto::Che::via);
      if (q.penalita > prima.penalita) annota(Fatto::Che::rimessa, q.penalita - prima.penalita);
      if (q.fase == Fase::incidente && prima.fase != Fase::incidente) annota(Fatto::Che::incidente);
      if (q.fase == Fase::arrivo && prima.fase != Fase::arrivo) { annota(Fatto::Che::arrivo, tempo_finale); break; }
    }
  }
  vai(0);
  return esatta_;
}

void Ripresa::mostra() {
  const auto metti = [&](Gara& g, const Traccia& t, bool mia) {
    if (t.vuota()) return;
    const Attimo a = t.a_passo(ora_);
    a.su(g.auto_);
    g.fase = a.fase; g.penalita = a.penalita; g.tempo = a.orologio + a.penalita; g.percorsi = std::max(0.0, a.metri);
    if (!g.via().via.empty()) g.indice = g.via().vicino(a.pos);
    g.velocita_massima = std::max(g.velocita_massima, a.velocita * 3.6);
    if (g.fase == Fase::semaforo) { double k = ora_; while (k < nastro_.passi && t.a_passo(k).fase == Fase::semaforo) k += Traccia::OGNI; g.conto = std::max(0.0, (k - ora_) * PASSO); }
    if (g.fase == Fase::arrivo) g.tempo_finale = mia ? finale_ : g.tempo;
    if (mia) c_ora_ = {a.gas, a.freno, a.sterzo, false, 0};
  };
  metti(campo_.io(), mia_, true);
  if (campo_.lui()) metti(*campo_.lui(), sua_, false);
}

}  // namespace nucleo
