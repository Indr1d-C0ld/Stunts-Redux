#include "nucleo/danni.hpp"

#include <algorithm>

#include "nucleo/scheda.hpp"

namespace nucleo {
namespace {
constexpr double ARIA_C = 22;                      // °C fuori
constexpr double SANO = 0.92;                      // fin qui un pezzo ammaccato lavora ancora come nuovo

// Che cosa sopporta un pannello: kJ per millimetro di spessore prima di essere distrutto, parte che restituisce senza conseguenze, kJ di strofinio
struct Materiale { double tenacia, elastico, abrasione; };
constexpr Materiale MATERIALI[] = {
    {42, 0.02, 60}, {18, 0.03, 34}, {4.4, 0.13, 16}, {9.5, 0.15, 26}, {7.0, 0.10, 18}, {3.0, 0.25, 12},          // acciaio, alluminio, vetroresina, kevlar, carbonio, plastica
    {0.60, 0.10, 30}, {0.24, 0.35, 30}, {1.4, 0.30, 8}, {0.20, 0.35, 30}};                                         // stratificato, temprato, plexiglas, vetro
const Materiale& di(Materia m) { return MATERIALI[static_cast<size_t>(m)]; }

double pieno(double h) { return std::min(1.0, h / SANO); }
constexpr bool mobile(Pezzo p) {                   // ciò che, distrutto, vola via
  switch (p) {
    case Pezzo::porta_s: case Pezzo::porta_d: case Pezzo::fiancata_ps: case Pezzo::fiancata_pd: case Pezzo::tetto: case Pezzo::fondo: return false;
    default: return n_di(p) < CARROZZERIA;
  }
}
}  // namespace

const char* nome(Pezzo p) {
  static const char* N[] = {"muso", "cofano anteriore", "parafango ant. sinistro", "parafango ant. destro", "porta sinistra", "porta destra", "fiancata post. sinistra", "fiancata post. destra", "cofano posteriore", "coda", "tetto", "fondo",
                            "parabrezza", "lunotto", "vetro sinistro", "vetro destro", "faro sinistro", "faro destro", "fanale sinistro", "fanale destro", "specchio sinistro", "specchio destro", "ala anteriore", "ala posteriore",
                            "motore", "raffreddamento", "lubrificazione", "turbo", "scarico", "frizione", "cambio", "trasmissione", "sterzo", "serbatoio", "impianto elettrico",
                            "sospensione ant. sinistra", "sospensione ant. destra", "sospensione post. sinistra", "sospensione post. destra", "freno ant. sinistro", "freno ant. destro", "freno post. sinistro", "freno post. destro",
                            "cerchio ant. sinistro", "cerchio ant. destro", "cerchio post. sinistro", "cerchio post. destro", "gomma ant. sinistra", "gomma ant. destra", "gomma post. sinistra", "gomma post. destra"};
  static_assert(std::size(N) == PEZZI);
  return N[n_di(p) % PEZZI];
}
const char* nome(Materia m) {
  static const char* N[] = {"acciaio", "alluminio", "vetroresina", "kevlar", "carbonio", "plastica", "vetro stratificato", "vetro temprato", "plexiglas", "vetro"};
  return N[static_cast<size_t>(m) % std::size(N)];
}
const char* nome(Severita s) {
  static const char* N[] = {"spenti", "solo a vista", "ridotti", "reali"};
  return N[static_cast<size_t>(s) % 4];
}

Danni::Danni(const Scheda& s) {
  auto b = std::make_shared<Base>();
  b->r = s.rob;
  b->lungo = s.dim.lunghezza; b->largo = s.dim.larghezza; b->alto = s.dim.altezza; b->luce = s.dim.luce; b->passo = s.dim.passo;
  b->massa = s.massa.totale; b->potenza = s.rob.potenza_serie > 0 ? s.rob.potenza_serie : s.potenza_massima(); b->limitatore = s.mot.limitatore;
  b->raggio_a = s.gom.raggio_ant; b->raggio_p = s.gom.raggio_post; b->cz_ant = s.aero.cz_ant; b->cz_post = s.aero.cz_post;
  b->marce = static_cast<int>(s.tra.marce.size());
  for (size_t i = 0; i < 4; ++i) {
    b->ruota[i] = {(i < 2 ? s.dim.carreggiata_ant : s.dim.carreggiata_post) / 2 * (i % 2 ? 1 : -1), i < 2 ? s.gom.raggio_ant : s.gom.raggio_post, b->r.muso + (i < 2 ? 0 : s.dim.passo)};
    for (const Pezzo p : {Pezzo::sosp_as, Pezzo::freno_as, Pezzo::cerchio_as, Pezzo::gomma_as}) b->r.parti[n_di(di_ruota(p, i))].dove = {b->ruota[i]};
  }
  // il calore: a piena potenza e a buona velocità un impianto giusto si ferma a 96 °C l'acqua e a 112 l'olio
  k_raffredda_ = 0.8 * b->potenza / (96 - ARIA_C) * b->r.margine_termico;
  massa_termica_ = b->r.litri_acqua * 4186 + 26000 + 60 * b->potenza / 1000;
  k_olio_ = 0.10 * b->potenza / (112 - ARIA_C) * (b->r.ad_aria ? 2.0 : 1.0);
  massa_olio_ = b->r.litri_olio * 1800 + 9000;
  b_ = std::move(b);
  nuova();
}

void Danni::nuova() {
  s_.fill(1); graffi_.fill(0); sentito_.fill(0); via_.fill(false);
  carica_.fill(0); e_perm_.fill(0); c_.fill(0);
  gonfia_.fill(1); usura_.fill(0); storta_.fill(0); caduta_.fill(0); culmine_.fill(0); onda_.fill(0); ultima_botta_ = 0; striscia_.fill(0);
  volante_ = 0; t_acqua_ = 82; t_olio_ = 78; p_olio_ = 1.2; acqua_ = olio_ = 1; benzina_ = b_->r.litri_benzina * b_->r.partenza;       // in griglia col motore già caldo e mezzo serbatoio, come nella massa della scheda; l'assetto può metterne di più o di meno
  ora_ = accumulo_ = energia_ = disco_ = 0; conta_ = 0; intatta_ = true; sporco_ = false; fatale_ = nullptr;
  segni_.clear(); notizie_.clear(); dette_ = 0; colpo_ = {}; ++versione_;
  componi();
}

// ---- dove si è colpiti ---------------------------------------------------------------------------------------------
Vec3 Danni::centro(size_t z) const {
  const double L = b_->lungo, w = b_->largo;
  static constexpr double X[ZONE] = {-0.34, 0, 0.34, -0.5, -0.5, 0.5, 0.5, -0.34, 0, 0.34, 0, 0}, S[ZONE] = {0, 0, 0, 0.27, 0.70, 0.27, 0.70, 1, 1, 1, 0.5, 0.5};
  return {X[z] * w, z == 10 ? b_->alto : z == 11 ? b_->luce : b_->alto * 0.45, S[z] * L};
}
const Robustezza::Rigida& Danni::rigida(size_t z) const { const auto& r = b_->r; return z < 3 ? r.ant : z < 7 ? r.fianco : z < 10 ? r.post : z == 10 ? r.tetto : r.fondo; }

std::array<double, ZONE> Danni::pesi(const Vec3& p, const Vec3& v) const {
  std::array<double, ZONE> q{};
  const Vec3 n = normale(v);
  const double lato = p.x / b_->largo, s = satura(p.z / b_->lungo);
  const auto traverso = [&](size_t primo, double k) {       // tre zone di fronte, a triangoli che si sommano a uno
    if (k <= 0) return;
    const double t = limita(lato / 0.34, -1, 1);
    q[primo + 1] += k * (1 - std::fabs(t)); q[t < 0 ? primo : primo + 2] += k * std::fabs(t);
  };
  const auto lungo = [&](size_t primo, double k) { if (k <= 0) return; const double t = satura((s - 0.27) / 0.43); q[primo] += k * (1 - t); q[primo + 1] += k * t; };
  traverso(0, n.z > 0 ? n.z * n.z : 0); traverso(7, n.z < 0 ? n.z * n.z : 0);
  lungo(3, n.x > 0 ? n.x * n.x : 0); lungo(5, n.x < 0 ? n.x * n.x : 0);
  q[10] = n.y < 0 ? n.y * n.y : 0; q[11] = n.y > 0 ? n.y * n.y : 0;
  return q;
}

double Danni::distanza(const Vec3& p, size_t z) const {
  if (z < 3) return p.z;
  if (z < 5) return b_->largo / 2 + p.x;
  if (z < 7) return b_->largo / 2 - p.x;
  if (z < 10) return b_->lungo - p.z;
  return z == 10 ? b_->alto - p.y : p.y - b_->luce;
}

double Danni::rigidezza(const Vec3& p, const Vec3& v) const {
  const auto q = pesi(p, v);
  double b = 0;
  for (size_t z = 0; z < ZONE; ++z) b += q[z] * rigida(z).b;
  return std::max(b, 1e4);
}
double Danni::rientro(const Vec3& p, const Vec3& v) const {
  if (intatta_ || severita < Severita::ridotti) return 0;
  const auto q = pesi(p, v);
  double c = 0;
  for (size_t z = 0; z < ZONE; ++z) c += q[z] * c_[z];
  return c;
}

Pezzo Danni::pannello(const Vec3& p, const Vec3& da) const {
  const auto& cab = b_->r.cabina;
  const double asse_a = b_->r.muso, asse_p = asse_a + b_->passo, cintura = b_->luce + (b_->alto - b_->luce) * 0.58;
  const double ax = std::fabs(da.x), ay = std::fabs(da.y), az = std::fabs(da.z);
  const bool destra = p.x > 0;
  const auto lato = [&](Pezzo sinistra) { return static_cast<Pezzo>(n_di(sinistra) + (destra ? 1 : 0)); };
  if (az >= ax && az >= ay) return da.z > 0 ? Pezzo::muso : Pezzo::coda;
  if (ay > ax) {
    if (da.y > 0) return Pezzo::fondo;
    if (p.z < asse_a * 0.30) return Pezzo::muso;
    if (p.z < cab[0]) return Pezzo::cofano;
    if (p.z < cab[1]) return Pezzo::parabrezza;
    if (p.z < cab[2]) return Pezzo::tetto;
    if (p.z < cab[3]) return Pezzo::lunotto;
    return p.z > b_->lungo - 0.10 ? Pezzo::coda : Pezzo::cofano_post;
  }
  if (p.y > cintura && p.z > cab[0] && p.z < cab[3]) return lato(Pezzo::vetro_s);
  if (p.z < asse_a - b_->raggio_a - 0.08) return Pezzo::muso;
  const double porta0 = std::max(asse_a + b_->raggio_a + 0.12, cab[0] - 0.05), porta1 = std::min(asse_p - b_->raggio_p - 0.10, cab[2] + 0.15);
  if (p.z < porta0) return lato(Pezzo::parafango_as);
  if (p.z < porta1) return lato(Pezzo::porta_s);
  return p.z > asse_p + b_->raggio_p + 0.10 ? Pezzo::coda : lato(Pezzo::fiancata_ps);
}

// ---- l'urto --------------------------------------------------------------------------------------------------------
void Danni::togli(Pezzo p, double q) {
  const size_t i = n_di(p);
  if (!b_->r.parti[i].presente || q <= 0) return;
  if (i >= CARROZZERIA) { if (severita < Severita::ridotti) return; if (severita == Severita::ridotti) q *= 0.4; }
  const double prima = s_[i], dopo = std::max(0.0, prima - q);
  if (dopo == prima) return;
  s_[i] = dopo; intatta_ = false; sporco_ = true;
  for (int g = 3; g >= 1; --g) {
    static constexpr double SOGLIA[] = {0, 0.75, 0.4, 0.0};
    const double t = SOGLIA[g];
    if (dopo <= t && prima > t) { notizie_.push_back({ora_, p, g}); ++dette_; if (notizie_.size() > 48) notizie_.erase(notizie_.begin()); break; }
  }
  if (i < CARROZZERIA) { if (static_cast<int>(prima * 20) != static_cast<int>(dopo * 20) || dopo <= 0) ++versione_; if (dopo <= 0 && mobile(p) && !(lamiera(b_->r.parti[i].di) && p != Pezzo::cofano && p != Pezzo::muso && p != Pezzo::cofano_post)) via_[i] = true; }
}

// La zona è rientrata: chi c'è dietro viene toccato, poi schiacciato.
void Danni::schiacciata(size_t z) {
  const double c = c_[z];
  const Vec3 m = centro(z);
  for (size_t i = CARROZZERIA; i < PEZZI; ++i) {
    const auto& p = b_->r.parti[i];
    if (!p.presente || p.dove.empty()) continue;
    double f = 0;
    for (const Vec3& d : p.dove) {
      double w = 1;                                // quanto il pezzo sta dietro a questa zona
      if (z < 3 || (z >= 7 && z < 10)) w = 1 - std::fabs(d.x - m.x) / (b_->largo * 0.46); else if (z < 7) w = 1.25 - std::fabs(d.z - m.z) / (b_->lungo * 0.32); else w = 0.9;
      if (w <= 0) continue;
      double davanti = distanza(d, z) * 0.85;      // ciò che sta in mezzo si comprime, ma non sparisce
      if (i >= n_di(Pezzo::sosp_as)) davanti = z < 3 || (z >= 7 && z < 10) ? std::max(0.0, davanti - (d.z < b_->lungo / 2 ? b_->raggio_a : b_->raggio_p) * 0.85) : std::max(0.0, davanti - 0.10);       // la ruota sporge dal suo centro
      f += satura((c * std::min(1.0, w) - davanti) / p.regge) / static_cast<double>(p.dove.size());
    }
    if (f <= sentito_[i]) continue;
    const double q = f - sentito_[i];
    sentito_[i] = f;
    togli(static_cast<Pezzo>(i), q);
    if (severita < Severita::ridotti) continue;
    if (i >= n_di(Pezzo::sosp_as) && i <= n_di(Pezzo::sosp_pd)) {        // il braccio piegato non guarda più dritto
      const size_t r = i - n_di(Pezzo::sosp_as);
      storta_[r] = limita(storta_[r] + (r % 2 ? 1 : -1) * 0.035 * q, -0.03, 0.03);
    }
    if (i == n_di(Pezzo::sterzo)) volante_ = limita(volante_ + (m.x >= 0 ? 1 : -1) * 0.030 * q, -0.025, 0.025);
  }
  // la lamiera attorno segue: cofani che si inarcano, vetri che saltano, porte che si incastrano
  const auto fino = [&](Pezzo p, double da, double a) { const double f = satura((c - da) / (a - da)), s = 1 - f; if (s < s_[n_di(p)]) togli(p, s_[n_di(p)] - s); };
  const auto lato = [&](Pezzo s, bool destra) { return static_cast<Pezzo>(n_di(s) + (destra ? 1 : 0)); };
  if (z < 3) {
    fino(Pezzo::muso, 0.02, 0.22); fino(Pezzo::cofano, 0.12, 0.55); fino(Pezzo::parabrezza, 0.40, 0.70);
    if (z != 1) { fino(lato(Pezzo::faro_s, z == 2), 0.03, 0.12); fino(lato(Pezzo::parafango_as, z == 2), 0.08, 0.45); }
  } else if (z < 7) {
    const bool d = z >= 5, dietro = z == 4 || z == 6;
    fino(lato(dietro ? Pezzo::fiancata_ps : Pezzo::parafango_as, d), 0.03, 0.30); fino(lato(Pezzo::porta_s, d), 0.04, 0.34); fino(lato(Pezzo::vetro_s, d), 0.07, 0.16);
    if (!dietro) fino(lato(Pezzo::specchio_s, d), 0.01, 0.05);
  } else if (z < 10) {
    fino(Pezzo::coda, 0.02, 0.22); fino(Pezzo::cofano_post, 0.10, 0.50); fino(Pezzo::lunotto, 0.30, 0.50); fino(Pezzo::ala_post, 0.12, 0.40);
    if (z != 8) { fino(lato(Pezzo::fanale_s, z == 9), 0.02, 0.10); fino(lato(Pezzo::fiancata_ps, z == 9), 0.08, 0.45); }
  } else if (z == 10) {
    fino(Pezzo::tetto, 0.01, 0.25); fino(Pezzo::parabrezza, 0.03, 0.14); fino(Pezzo::lunotto, 0.04, 0.16); fino(Pezzo::vetro_s, 0.06, 0.18); fino(Pezzo::vetro_d, 0.06, 0.18); fino(Pezzo::ala_post, 0.03, 0.15);
  } else fino(Pezzo::fondo, 0.02, 0.22);
}

void Danni::urto(const Vec3& p, const Vec3& verso, double energia, double dv, double striscio) {
  if (severita == Severita::spenti || (energia < 4 && striscio < 1)) return;
  { const double resta = std::exp(-(ora_ - colpo_.quando) / 0.05); colpo_ = {p, verso, energia + colpo_.energia * resta, striscio + colpo_.striscio * resta, ora_}; }
  const auto q = pesi(p, verso);
  // la struttura: energia per metro di fronte. Un angolo trascina con sé mezzo muso, un fianco circa un terzo della lunghezza, il fondo mezza auto
  double piu = 0, oltre = 0;
  for (size_t z = 0; z < ZONE; ++z) {
    if (q[z] < 0.02) continue;
    const auto& r = rigida(z);
    const double fronte = z == 11 ? 0.55 * b_->lungo : z == 10 ? 0.40 * b_->lungo : z >= 3 && z < 7 ? 0.32 * b_->lungo : 0.50 * b_->largo, g = r.a * r.a / (2 * r.b);        // fin qui la zona torna com'era
    carica_[z] += energia * q[z] / fronte;
    if (carica_[z] <= g) continue;
    oltre += std::min(1.0, (carica_[z] - g) * fronte / std::max(energia, 1.0));
    e_perm_[z] += carica_[z] - g;
    carica_[z] = g;
    const double c = (std::sqrt(2 * r.b * (g + e_perm_[z])) - r.a) / r.b, massimo = z < 3 ? b_->r.muso + 0.3 : z < 7 ? b_->largo * 0.3 : z < 10 ? b_->lungo - b_->r.muso - b_->passo + 0.3 : 0.45;
    if (c <= c_[z]) continue;
    piu = std::max(piu, c - c_[z]);
    c_[z] = std::min(c, massimo);
    schiacciata(z);
  }
  const Vec3 n = normale(verso);
  const Pezzo primo = pannello(p, verso);
  const auto prende = [&](Pezzo k, double e, double s = 0) {
    const auto& t = b_->r.parti[n_di(k)];
    if (!t.presente) return;
    const Materiale& m = di(t.di);
    const double tutto = m.tenacia * t.mm * 1000;
    togli(k, std::max(0.0, e - tutto * m.elastico) / tutto);
    if (s > 0) { const double g = graffi_[n_di(k)]; graffi_[n_di(k)] = std::min(1.0, g + s / (m.abrasione * 1000)); if (static_cast<int>(g * 8) != static_cast<int>(graffi_[n_di(k)] * 8)) ++versione_; }
  };
  const bool destra = p.x > 0;
  const auto lato = [&](Pezzo s) { return static_cast<Pezzo>(n_di(s) + (destra ? 1 : 0)); };
  prende(primo, energia * (primo == Pezzo::fondo ? 0.6 * std::min(1.0, oltre) : 0.6), striscio);      // sotto, la lamiera poggia sul telaio: sente solo ciò che lui non regge
  const double ax = std::fabs(p.x) / b_->largo, avanti = q[0] + q[1] + q[2], dietro = q[7] + q[8] + q[9], fianchi = q[3] + q[4] + q[5] + q[6];
  if (avanti > 0.3) { prende(Pezzo::ala_ant, energia * 0.5); if (ax > 0.15) prende(lato(Pezzo::faro_s), energia * 0.10); if (ax > 0.25) prende(lato(Pezzo::parafango_as), energia * 0.2); }
  if (dietro > 0.3) { prende(Pezzo::ala_post, energia * 0.08); if (ax > 0.15) prende(lato(Pezzo::fanale_s), energia * 0.10); if (ax > 0.25) prende(lato(Pezzo::fiancata_ps), energia * 0.2); }
  if (fianchi > 0.3) { if (p.z < b_->r.cabina[1]) prende(lato(Pezzo::specchio_s), energia * 0.06); prende(lato(Pezzo::vetro_s), energia * 0.03); }
  if (q[10] > 0.3) { prende(Pezzo::parabrezza, energia * 0.08); prende(Pezzo::lunotto, energia * 0.05); prende(p.z > b_->lungo * 0.7 ? Pezzo::ala_post : lato(Pezzo::specchio_s), energia * 0.15); }

  // lo strappo: in un colpo secco cedono attacchi, saldature e connettori anche dove la lamiera non arriva
  for (size_t i = CARROZZERIA; i < PEZZI; ++i)
    if (const auto& t = b_->r.parti[i]; t.presente && dv > t.strappo) togli(static_cast<Pezzo>(i), (dv / t.strappo - 1) * 0.8);
  if (dv > 9) togli(Pezzo::parabrezza, (dv - 9) * 0.06);

  // il segno che resta
  if (energia > 60 || striscio > 60) {
    intatta_ = false;
    const double fondo = energia > 60 ? std::min(0.13, 0.0036 * std::sqrt(energia / 10)) + piu * 0.25 : 0, raggio = limita(0.15 + std::sqrt(energia) / 420, 0.15, 0.55), st = satura(striscio / 2500);
    Segno* vicino = nullptr;
    double meglio = 0.32;
    for (auto& s : segni_) if (dot(s.verso, n) > 0.6) if (const double d = norma(s.p - p); d < meglio) { meglio = d; vicino = &s; }
    if (vicino) {
      const bool cambia = fondo > vicino->fondo + 0.004 || st > 0.05;
      vicino->fondo = std::max(vicino->fondo, fondo); vicino->raggio = std::max(vicino->raggio, raggio); vicino->striscio = std::min(1.0, vicino->striscio + st * 0.3);
      if (cambia && fondo > 0.01) ++versione_;
    } else {
      if (segni_.size() >= 40) segni_.erase(std::min_element(segni_.begin(), segni_.end(), [](const Segno& a, const Segno& b) { return a.fondo + a.striscio * 0.02 < b.fondo + b.striscio * 0.02; }));
      segni_.push_back({p, n, raggio, fondo, st, static_cast<std::uint32_t>(segni_.size() * 7919 + static_cast<unsigned>(std::fabs(p.x * 1000)) * 31 + static_cast<unsigned>(p.z * 1000)) + 1});
      ++versione_;
    }
  }
}

// ---- l'uso ---------------------------------------------------------------------------------------------------------
void Danni::passo(const Uso& u, double dt) {
  ora_ += dt;
  if (severita == Severita::spenti) return;
  const Robustezza& r = b_->r;
  // le botte alle ruote: quanta caduta ha fermato ognuna in un colpo secco. Il carico lungo di un giro della morte non è una botta: lo si toglie con la sua media.
  for (size_t i = 0; i < 4; ++i) {
    const double sopra = std::max(0.0, u.sforzo[i]);
    onda_[i] += (sopra - onda_[i]) * dt / 0.30;
    caduta_[i] = std::max(0.0, caduta_[i] + (sopra - onda_[i] - caduta_[i] / 0.25) * dt);
    if (caduta_[i] > culmine_[i]) culmine_[i] = caduta_[i];
    else if (culmine_[i] > 1 && caduta_[i] < culmine_[i] * 0.6) {
      const double x = culmine_[i];
      culmine_[i] = caduta_[i] = 0;
      ultima_botta_ = std::max(ultima_botta_, x);
      const auto botta = [&](Pezzo p, double limite, double k) { if (x > limite) togli(di_ruota(p, i), (x / limite - 1) * k); };
      botta(Pezzo::sosp_as, r.botta_sospensione, 1.0); botta(Pezzo::cerchio_as, r.botta_cerchio, 1.3); botta(Pezzo::gomma_as, r.botta_gomma, 2.2);
    }
    striscia_[i] += u.striscia[i] * dt;
  }
  energia_ += u.potenza * dt;
  accumulo_ += dt;
  if (++conta_ < 8) { if (sporco_) componi(); return; }     // il resto cambia piano: sessanta volte al secondo bastano
  conta_ = 0;
  const double h = accumulo_, P = energia_ / h, giri = u.giri / b_->limitatore, v = u.velocita;
  accumulo_ = 0; energia_ = 0;
  for (auto& c : carica_) c *= 1 - std::min(1.0, h / 0.3);

  const auto sal = [&](Pezzo p) { return s_[n_di(p)]; };
  // perdite
  const double buco_acqua = 1 - sal(Pezzo::raffreddamento), buco_olio = std::max(1 - sal(Pezzo::lubrificazione), r.ad_aria ? 0.7 * buco_acqua : 0.0), buco_benzina = 1 - sal(Pezzo::serbatoio);
  if (buco_acqua > 0.08 && !r.ad_aria) acqua_ = std::max(0.0, acqua_ - buco_acqua * buco_acqua * 0.40 / r.litri_acqua * h);
  if (buco_olio > 0.08) olio_ = std::max(0.0, olio_ - buco_olio * buco_olio * 0.22 / r.litri_olio * (0.3 + giri) * h);
  benzina_ = std::max(0.0, benzina_ - (std::max(P, 0.0) * 1e-7 + 0.0004 + (buco_benzina > 0.08 ? buco_benzina * buco_benzina * 0.9 : 0)) * h);
  // calore: un terzo della benzina in moto, uno nell'acqua, uno allo scarico
  const double calore = 0.8 * std::max(P, 0.0) + 9000 * giri, vento = r.ad_aria ? 0.55 + 0.45 * std::min(1.0, giri * 1.25) : 0.74 + 0.26 * std::min(1.0, v / 25);
  const double aperto = 0.04 + 0.96 * satura((t_acqua_ - 78) / 12), resta = r.ad_aria ? 0.45 + 0.55 * sal(Pezzo::raffreddamento) : sal(Pezzo::raffreddamento) * satura(acqua_ * 1.25) + 0.05;
  t_acqua_ += (calore - k_raffredda_ * vento * aperto * std::min(1.0, resta) * (t_acqua_ - ARIA_C)) / (massa_termica_ * (0.35 + 0.65 * acqua_)) * h;
  t_acqua_ = std::min(t_acqua_, 190.0);
  t_olio_ += (0.10 * std::max(P, 0.0) + 2500 * giri + 60 * (t_acqua_ - t_olio_) - k_olio_ * (0.7 + 0.3 * std::min(1.0, v / 25)) * satura((t_olio_ - 70) / 15) * (r.ad_aria ? 0.35 + 0.65 * sal(Pezzo::raffreddamento) : 1.0) * (t_olio_ - ARIA_C)) / massa_olio_ * h;
  const double giusta = 1.2 + 4.6 * std::min(1.0, giri / 0.55), regge = satura(olio_ * 1.8) * (0.25 + 0.75 * pieno(sal(Pezzo::lubrificazione))) * (1 - 0.25 * satura((t_olio_ - 135) / 40));
  p_olio_ = giusta * regge;
  // che cosa si consuma
  double motore = 0;
  if (t_acqua_ > 118) motore += (t_acqua_ - 118) * 0.0009;
  if (regge < 0.5) motore += (0.5 - regge) * 0.25 * giri * giri;
  if (giri > 1.06) motore += (giri - 1.06) * 6;
  if (motore > 0) togli(Pezzo::motore, motore * h);
  if (regge < 0.5 && u.gas > 0.2) togli(Pezzo::turbo, (0.5 - regge) * 0.15 * h);
  disco_ += u.frizione * h / 7000 - disco_ * h / 25;       // °C sopra l'ambiente: qualche chilo di ghisa e d'acciaio
  if (disco_ > 260) togli(Pezzo::frizione, (disco_ - 260) * 0.0012 * h);
  for (size_t i = 0; i < 4; ++i) {
    if (u.freno[i] > r.limite_freno) togli(di_ruota(Pezzo::freno_as, i), (u.freno[i] - r.limite_freno) * 6e-5 * h);
    const double prima = usura_[i];
    usura_[i] += striscia_[i] / r.usura_gomma;
    striscia_[i] = 0;
    if (usura_[i] > 0.35 && static_cast<int>(prima * 50) != static_cast<int>(usura_[i] * 50)) { sporco_ = true; if (severita >= Severita::ridotti) intatta_ = false; }
    if (usura_[i] > 1) togli(di_ruota(Pezzo::gomma_as, i), 0.12 * h);
    const double gomma = sal(di_ruota(Pezzo::gomma_as, i)), cerchio = sal(di_ruota(Pezzo::cerchio_as, i));
    const double sfiata = (gomma < 0.55 ? (0.55 - gomma) * (0.55 - gomma) * 5 : 0) + (cerchio < 0.45 ? (0.45 - cerchio) * 0.12 : 0);
    if (sfiata > 0 && gonfia_[i] > 0) { gonfia_[i] = std::max(0.0, gonfia_[i] - sfiata * h); sporco_ = true; }
  }
  if (t_acqua_ > 112 || buco_benzina > 0 || buco_olio > 0) sporco_ = true;
  if (benzina_ <= 0) sporco_ = true;
  if (sporco_) componi();
}

void Danni::componi() {
  sporco_ = false;
  Effetti e;
  fatale_ = nullptr;
  prudenza_ = 1;
  if (!intatta_ || t_acqua_ > 112 || benzina_ <= 0) {
    const auto sal = [&](Pezzo p) { return presente(p) ? s_[n_di(p)] : 1.0; };
    const auto buono = [&](Pezzo p) { return pieno(sal(p)); };
    const double m = sal(Pezzo::motore), imp = buono(Pezzo::impianto);
    if (severita >= Severita::ridotti) {
      e.coppia = mescola(0.40, 1.0, pieno(m)) * (1 - 0.5 * satura((t_acqua_ - 112) / 45)) * mescola(0.55, 1.0, imp) * mescola(0.94, 1.0, buono(Pezzo::scarico));
      e.giri = m < 0.6 ? mescola(0.72, 1.0, m / 0.6) : 1;
      if (m <= 0 || benzina_ <= 0 || sal(Pezzo::impianto) <= 0) { e.coppia = 0; e.trascina = m <= 0 ? 3 : 1; }
      e.turbo = buono(Pezzo::turbo) * std::sqrt(buono(Pezzo::turbo));
      e.cambiata = 1 + 1.6 * (1 - buono(Pezzo::cambio));
      const double cam = sal(Pezzo::cambio);
      if (cam < 0.60 && b_->marce > 3) e.marce_rotte |= 1u << 3;
      if (cam < 0.30) e.marce_rotte |= 1u << 2;
      e.disco = mescola(0.35, 1.0, buono(Pezzo::frizione));
      e.rendimento = mescola(0.78, 1.0, buono(Pezzo::trasmissione));
      e.a_vuoto = sal(Pezzo::trasmissione) <= 0 || cam <= 0;
      e.sterzo = mescola(0.45, 1.0, buono(Pezzo::sterzo));
      e.storto = volante_;
      double peggio = 1;
      for (size_t i = 0; i < 4; ++i) {
        const double so = buono(di_ruota(Pezzo::sosp_as, i)), ce = buono(di_ruota(Pezzo::cerchio_as, i)), g = gonfia_[i], sg = (1 - g) * b_->r.a_terra;
        e.molla[i] = mescola(0.6, 1.0, so); e.smorza[i] = mescola(0.25, 1.0, so);
        e.freno[i] = buono(di_ruota(Pezzo::freno_as, i));
        e.aderenza[i] = (1 - 0.55 * sg) * mescola(0.80, 1.0, so) * mescola(0.92, 1.0, ce) * (1 - 0.12 * satura((usura_[i] - 0.35) / 0.65));
        e.cedevole[i] = 1 + 0.9 * sg;
        e.rotola[i] = 0.05 * sg + 0.02 * (1 - so);
        e.abbassa[i] = 0.045 * sg + 0.04 * (1 - so);
        e.convergenza[i] = storta_[i];
        peggio = std::min({peggio, e.aderenza[i], mescola(0.7, 1.0, e.freno[i])});
      }
      prudenza_ = mescola(0.45, 1.0, peggio) * mescola(0.75, 1.0, buono(Pezzo::sterzo)) * (t_acqua_ > 116 ? 0.85 : 1.0);
      if (m <= 0) fatale_ = "motore rotto";
      else if (benzina_ <= 0) fatale_ = "senza benzina";
      else if (sal(Pezzo::impianto) <= 0) fatale_ = "impianto elettrico fuori uso";
      else if (cam <= 0) fatale_ = "cambio rotto";
      else if (sal(Pezzo::trasmissione) <= 0) fatale_ = "semiasse spezzato";
      else if (sal(Pezzo::sterzo) <= 0) fatale_ = "sterzo rotto";
      else for (size_t i = 0; i < 4; ++i) if (sal(di_ruota(Pezzo::sosp_as, i)) <= 0) fatale_ = "sospensione spezzata";
    }
    // l'aria trova gli spigoli; chi viveva di deportanza la perde con l'ala, col muso e col fondo
    const auto manca = [&](Pezzo p) { return 1 - buono(p); };
    if (severita >= Severita::ridotti) {
      e.cx = 1 + 0.07 * manca(Pezzo::muso) + (via_[n_di(Pezzo::cofano)] ? 0.09 : 0.03 * manca(Pezzo::cofano)) + 0.02 * (manca(Pezzo::parafango_as) + manca(Pezzo::parafango_ad) + manca(Pezzo::fiancata_ps) + manca(Pezzo::fiancata_pd)) + 0.05 * manca(Pezzo::parabrezza) + 0.03 * manca(Pezzo::coda);
      const double ca = b_->cz_ant, cp = b_->cz_post;
      const double davanti = presente(Pezzo::ala_ant) ? manca(Pezzo::ala_ant) : 0.7 * manca(Pezzo::muso);
      e.cz_ant = davanti * (ca < 0 ? -ca * 0.8 : 0.04) + 0.03 * manca(Pezzo::cofano);
      e.cz_post = presente(Pezzo::ala_post) ? manca(Pezzo::ala_post) * (cp < 0 ? -cp * 0.6 : 0.06) : 0;
      e.suolo = 1 - 0.5 * manca(Pezzo::fondo);
      if (cp < -0.3) prudenza_ *= mescola(0.72, 1.0, std::min(buono(Pezzo::ala_post), 1 - davanti));
    }
  }
  e_ = e;
}

double Danni::ripara() {
  double t = 0;
  // quanto ci mettono: secondi per rimettere a posto un pezzo del tutto rotto
  const auto rifai = [&](Pezzo p, double fino, double costa) { const size_t i = n_di(p); if (presente(p) && s_[i] < fino) { t += (fino - s_[i]) * costa; s_[i] = fino; } };
  rifai(Pezzo::motore, 0.80, 6); rifai(Pezzo::raffreddamento, 0.93, 3); rifai(Pezzo::lubrificazione, 0.93, 2.5); rifai(Pezzo::turbo, 0.70, 2); rifai(Pezzo::scarico, 0.6, 0.5); rifai(Pezzo::frizione, 0.85, 3); rifai(Pezzo::cambio, 0.80, 4);
  rifai(Pezzo::trasmissione, 0.88, 3); rifai(Pezzo::sterzo, 0.92, 3); rifai(Pezzo::serbatoio, 0.95, 2); rifai(Pezzo::impianto, 0.90, 1.5);
  rifai(Pezzo::ala_ant, 0.85, 1); rifai(Pezzo::ala_post, 0.85, 1);
  for (size_t i = 0; i < 4; ++i) {
    rifai(di_ruota(Pezzo::sosp_as, i), 0.90, 2.5); rifai(di_ruota(Pezzo::freno_as, i), 0.88, 1);
    if (gonfia_[i] < 0.9 || s_[n_di(di_ruota(Pezzo::cerchio_as, i))] < 0.6 || usura_[i] > 0.8) { t += 1.2; gonfia_[i] = 1; usura_[i] = 0; s_[n_di(di_ruota(Pezzo::cerchio_as, i))] = s_[n_di(di_ruota(Pezzo::gomma_as, i))] = 1; }
    storta_[i] *= 0.15; caduta_[i] = culmine_[i] = 0;
  }
  volante_ *= 0.15;
  for (const Pezzo p : {Pezzo::ala_ant, Pezzo::ala_post}) if (s_[n_di(p)] > 0) via_[n_di(p)] = false;
  // il parabrezza esploso si butta giù: si riparte con gli occhiali, ma si vede
  if (s_[n_di(Pezzo::parabrezza)] < 0.45) { s_[n_di(Pezzo::parabrezza)] = 0; via_[n_di(Pezzo::parabrezza)] = true; }
  if (acqua_ < 0.9) { acqua_ = 0.95; t += 0.5; }
  if (olio_ < 0.9) { olio_ = 0.95; t += 0.5; }
  if (benzina_ < b_->r.litri_benzina * std::min(0.12, b_->r.partenza * 0.5)) { benzina_ = b_->r.litri_benzina * std::min(0.25, b_->r.partenza); t += 0.5; }
  t_acqua_ = std::min(t_acqua_, 92.0); t_olio_ = std::min(t_olio_, 100.0); disco_ = 0;
  carica_.fill(0);
  ++versione_;
  componi();
  return severita < Severita::ridotti ? 0 : std::min(t, 8.0);
}

void Danni::rompi(Pezzo p, double h) {
  const Severita s = severita;
  severita = Severita::reali;
  if (h < s_[n_di(p)]) togli(p, s_[n_di(p)] - h);
  if (n_di(p) >= n_di(Pezzo::gomma_as) && h <= 0) gonfia_[n_di(p) - n_di(Pezzo::gomma_as)] = 0;
  severita = s;
  componi();
}

double Danni::carrozzeria() const {
  double a = 0, b = 0;
  for (size_t i = 0; i < CARROZZERIA; ++i) if (b_->r.parti[i].presente) { const double w = i < n_di(Pezzo::parabrezza) ? 1.0 : 0.35; a += w * (s_[i] - 0.15 * graffi_[i] * s_[i]); b += w; }
  return b > 0 ? a / b : 1;
}
double Danni::meccanica() const {
  double a = 0, b = 0;
  for (size_t i = CARROZZERIA; i < PEZZI; ++i) if (b_->r.parti[i].presente) { const double w = i == n_di(Pezzo::motore) ? 4 : i < n_di(Pezzo::sosp_as) ? 1.5 : i <= n_di(Pezzo::sosp_pd) ? 1.2 : 0.6; a += w * (i >= n_di(Pezzo::gomma_as) ? std::min(s_[i], gonfia_[i - n_di(Pezzo::gomma_as)]) : s_[i]); b += w; }
  return b > 0 ? a / b : 1;
}

std::vector<double> Danni::stato() const {
  std::vector<double> v(s_.begin(), s_.end());
  v.insert(v.end(), c_.begin(), c_.end());
  v.insert(v.end(), gonfia_.begin(), gonfia_.end());
  for (const double x : {t_acqua_, t_olio_, acqua_, olio_, benzina_, volante_}) v.push_back(x);
  return v;
}

}  // namespace nucleo
