#include "comandi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

#include "nucleo/mate.hpp"

namespace comandi {
namespace {
constexpr const char* NOMI_A[AZIONI][2] = {
    {"sterza_sx", "sterza a sinistra"}, {"sterza_dx", "sterza a destra"}, {"gas", "acceleratore"}, {"freno", "freno e retromarcia"}, {"freno_mano", "freno a mano"},
    {"marcia_su", "marcia in su"}, {"marcia_giu", "marcia in giù"}, {"guarda_sx", "guarda a sinistra"}, {"guarda_dx", "guarda a destra"}, {"guarda_dietro", "guarda dietro"},
    {"rimetti", "rimetti in pista"}, {"vista", "cambia vista"}, {"pausa", "pausa"}, {"danni", "rapporto dei danni"}, {"note", "note del navigatore"}, {"dati", "strumenti sullo schermo"},
    {"specchio", "specchietto"}, {"cambio_auto", "cambio automatico"}, {"abs", "antibloccaggio"}, {"trazione", "controllo trazione"}, {"sterzo_aiuto", "sterzo assistito"}, {"fotografia", "fotografia"}};
constexpr const char* SIGLE_F[FONTI] = {"-", "sud", "est", "ovest", "nord", "lb", "rb", "ls", "rs", "back", "start", "home", "su", "giu", "sinistra", "destra", "extra", "p1", "p2", "p3", "p4", "touch",
                                       "lx-", "lx+", "ly-", "ly+", "rx-", "rx+", "ry-", "ry+", "lt", "rt"};
constexpr const char* FAMIGLIE[] = {"xbox", "playstation", "nintendo", "muta", "logitech"};

std::string minuscolo(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
bool scambia(const std::string& file, const std::string& testo) {                  // prima accanto, poi al suo posto
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov); f << testo; if (!f) return false; }
  std::error_code e;
  std::filesystem::rename(prov, file, e);
  return !e;
}
std::string numero(double v) { char b[32]; std::snprintf(b, sizeof b, "%.3g", v); return b; }
}  // namespace

const char* nome(Azione a) { return NOMI_A[static_cast<size_t>(a)][1]; }
const char* sigla(Azione a) { return NOMI_A[static_cast<size_t>(a)][0]; }
const char* sigla(Fonte f) { return SIGLE_F[static_cast<size_t>(f)]; }

std::string scritta(Fonte f, Famiglia k) {
  const bool ps = k == Famiglia::playstation, ni = k == Famiglia::nintendo;
  switch (f) {
    case Fonte::nessuna: return "-";
    case Fonte::sud: return ps ? "croce" : ni ? "B" : "A";
    case Fonte::est: return ps ? "cerchio" : ni ? "A" : "B";
    case Fonte::ovest: return ps ? "quadrato" : ni ? "Y" : "X";
    case Fonte::nord: return ps ? "triangolo" : ni ? "X" : "Y";
    case Fonte::lb: return ps || k == Famiglia::muta ? "L1" : ni ? "L" : "LB";
    case Fonte::rb: return ps || k == Famiglia::muta ? "R1" : ni ? "R" : "RB";
    case Fonte::lt: return ps || k == Famiglia::muta ? "L2" : ni ? "ZL" : "LT";
    case Fonte::rt: return ps || k == Famiglia::muta ? "R2" : ni ? "ZR" : "RT";
    case Fonte::ls: return "L3";
    case Fonte::rs: return "R3";
    case Fonte::back: return ps ? "SHARE" : ni || k == Famiglia::muta ? "MENO" : "BACK";
    case Fonte::start: return ps ? "OPTIONS" : ni || k == Famiglia::muta ? "PIÙ" : "START";
    case Fonte::home: return ps ? "PS" : "HOME";
    case Fonte::su: return "croce su";
    case Fonte::giu: return "croce giù";
    case Fonte::sinistra: return "croce sinistra";
    case Fonte::destra: return "croce destra";
    case Fonte::extra: return ps ? "MIC" : ni || k == Famiglia::muta ? "FOTO" : "CONDIVIDI";
    case Fonte::p1: return "paletta 1";
    case Fonte::p2: return "paletta 2";
    case Fonte::p3: return "paletta 3";
    case Fonte::p4: return "paletta 4";
    case Fonte::touch: return "TOUCHPAD";
    case Fonte::lx_meno: return "leva sx a sinistra";
    case Fonte::lx_piu: return "leva sx a destra";
    case Fonte::ly_meno: return "leva sx in su";
    case Fonte::ly_piu: return "leva sx in giù";
    case Fonte::rx_meno: return "leva dx a sinistra";
    case Fonte::rx_piu: return "leva dx a destra";
    case Fonte::ry_meno: return "leva dx in su";
    case Fonte::ry_piu: return "leva dx in giù";
    default: return "?";
  }
}

double Risposta::di(double x) const {
  const double m = nucleo::limita((x - morta) / std::max(0.05, piena - morta), 0, 1), c = nucleo::limita(curva, 0, 0.95);
  return m * (1 - c + c * m * m);
}

const char* nome_schema(int s) { static constexpr const char* N[] = {"classico", "arcade", "levette", "mancino"}; return N[(s % SCHEMI + SCHEMI) % SCHEMI]; }

void Profilo::schema(int quale) {
  legami = {};
  const auto l = [&](Azione a, Fonte f, Fonte g = Fonte::nessuna) { legami[static_cast<size_t>(a)] = {f, g}; };
  using A = Azione; using F = Fonte;
  l(A::sterza_sx, F::lx_meno); l(A::sterza_dx, F::lx_piu); l(A::guarda_sx, F::rx_meno); l(A::guarda_dx, F::rx_piu);
  l(A::marcia_su, F::rb); l(A::marcia_giu, F::lb); l(A::rimetti, F::nord); l(A::pausa, F::start); l(A::danni, F::back); l(A::fotografia, F::extra);
  l(A::note, F::su); l(A::specchio, F::giu); l(A::dati, F::sinistra); l(A::cambio_auto, F::destra);
  switch ((quale % SCHEMI + SCHEMI) % SCHEMI) {
    case 0:                                        // pedali sui grilletti
      l(A::gas, F::rt); l(A::freno, F::lt); l(A::freno_mano, F::sud); l(A::guarda_dietro, F::est, F::rs); l(A::vista, F::ovest); break;
    case 1:                                        // pedali sui tasti; i grilletti restano per chi vuole dosare
      l(A::gas, F::sud, F::rt); l(A::freno, F::ovest, F::lt); l(A::freno_mano, F::est); l(A::guarda_dietro, F::rs); l(A::vista, F::ls); break;
    case 2:                                        // una levetta sterza, l'altra accelera e frena
      l(A::gas, F::ry_meno); l(A::freno, F::ry_piu); l(A::guarda_sx, F::nessuna); l(A::guarda_dx, F::nessuna); l(A::freno_mano, F::rt, F::sud); l(A::guarda_dietro, F::lt, F::est); l(A::vista, F::ovest); break;
    default:                                       // tutto dall'altra parte
      l(A::sterza_sx, F::rx_meno); l(A::sterza_dx, F::rx_piu); l(A::guarda_sx, F::lx_meno); l(A::guarda_dx, F::lx_piu); l(A::gas, F::lt); l(A::freno, F::rt);
      l(A::marcia_su, F::lb); l(A::marcia_giu, F::rb); l(A::freno_mano, F::giu); l(A::guarda_dietro, F::sinistra, F::ls); l(A::vista, F::destra); l(A::rimetti, F::su); l(A::note, F::nord); l(A::specchio, F::sud); l(A::dati, F::ovest); l(A::cambio_auto, F::est); break;
  }
}

void Profilo::lega(Azione a, int posto, Fonte f) {
  if (f != Fonte::nessuna) for (auto& q : legami) for (auto& x : q) if (x == f) x = Fonte::nessuna;
  auto& m = legami[static_cast<size_t>(a)];
  m[posto ? 1 : 0] = f;
  if (m[0] == Fonte::nessuna) std::swap(m[0], m[1]);
}

std::vector<Azione> Profilo::scoperte() const {
  std::vector<Azione> v;
  for (const Azione a : {Azione::sterza_sx, Azione::sterza_dx, Azione::gas, Azione::freno, Azione::pausa}) if (di(a)[0] == Fonte::nessuna && di(a)[1] == Fonte::nessuna) v.push_back(a);
  return v;
}

std::string Profilo::testo() const {
  std::ostringstream o;
  o << "nome " << nome << "\nfamiglia " << FAMIGLIE[static_cast<size_t>(famiglia)] << '\n';
  { std::istringstream n(note); std::string r; while (std::getline(n, r)) o << "note " << r << '\n'; }
  for (const auto& r : riconosce) o << "riconosce " << r << '\n';
  for (const auto& m : mappe) o << "mappa " << m << '\n';
  for (size_t i = 0; i < AZIONI; ++i) o << "lega " << NOMI_A[i][0] << ' ' << sigla(legami[i][0]) << ' ' << sigla(legami[i][1]) << '\n';
  for (const auto& [n, r] : {std::pair<const char*, const Risposta*>{"sterzo", &sterzo}, {"gas", &gas}, {"freno", &freno}}) o << n << ' ' << numero(r->morta) << ' ' << numero(r->piena) << ' ' << numero(r->curva) << '\n';
  o << "prontezza " << numero(prontezza) << "\nvibra " << numero(vibra) << ' ' << numero(vibra_motore) << ' ' << numero(vibra_fondo) << ' ' << numero(vibra_gomme) << ' ' << numero(vibra_urti) << '\n';
  o << "grilletti " << (grilletti_a_scatto ? "scatto" : "analogici") << "\nconferma " << (conferma_a_est ? "est" : "sud") << "\nspia " << (spia_giri ? "si" : "no") << '\n';
  return o.str();
}

Profilo leggi_profilo(const std::string& testo, const std::string& id) {
  Profilo p;
  p.id = p.nome = id;
  p.schema(0);
  std::istringstream f(testo);
  std::string riga;
  while (std::getline(f, riga)) {
    if (!riga.empty() && riga.back() == '\r') riga.pop_back();
    if (riga.empty() || riga[0] == '#') continue;
    const size_t t = riga.find(' ');
    if (t == std::string::npos) continue;
    const std::string k = riga.substr(0, t), v = riga.substr(t + 1);
    std::istringstream r(v);
    const auto frazione = [&](double& d, double a, double b) { double x = 0; if (r >> x && std::isfinite(x)) d = nucleo::limita(x, a, b); };
    const auto risposta = [&](Risposta& q) { frazione(q.morta, 0, 0.6); frazione(q.piena, 0.3, 1); frazione(q.curva, 0, 0.95); if (q.piena < q.morta + 0.1) q.piena = q.morta + 0.1; };
    if (k == "nome") p.nome = v;
    else if (k == "famiglia") { for (size_t i = 0; i < std::size(FAMIGLIE); ++i) if (v == FAMIGLIE[i]) p.famiglia = static_cast<Famiglia>(i); }
    else if (k == "note") p.note += (p.note.empty() ? "" : "\n") + v;
    else if (k == "riconosce") p.riconosce.push_back(v);
    else if (k == "mappa") p.mappe.push_back(v);
    else if (k == "schema") { for (int i = 0; i < SCHEMI; ++i) if (v == nome_schema(i)) p.schema(i); }
    else if (k == "lega") {
      std::string a, q[2];
      r >> a >> q[0] >> q[1];
      for (size_t i = 0; i < AZIONI; ++i) if (a == NOMI_A[i][0]) for (int j = 0; j < 2; ++j) { p.legami[i][static_cast<size_t>(j)] = Fonte::nessuna; for (size_t w = 0; w < FONTI; ++w) if (q[j] == SIGLE_F[w]) p.legami[i][static_cast<size_t>(j)] = static_cast<Fonte>(w); }
    }
    else if (k == "sterzo") risposta(p.sterzo);
    else if (k == "gas") risposta(p.gas);
    else if (k == "freno") risposta(p.freno);
    else if (k == "prontezza") frazione(p.prontezza, 0, 30);
    else if (k == "vibra") for (double* d : {&p.vibra, &p.vibra_motore, &p.vibra_fondo, &p.vibra_gomme, &p.vibra_urti}) frazione(*d, 0, 1);
    else if (k == "grilletti") p.grilletti_a_scatto = v == "scatto";
    else if (k == "conferma") p.conferma_a_est = v == "est";
    else if (k == "spia") p.spia_giri = v != "no";
  }
  return p;
}

// ---- libreria ------------------------------------------------------------------------------------------------------
Libreria::Libreria(const std::string& cartella, std::string mia) : cartella_(cartella), mia_(std::move(mia)) {
  if (!mia_.empty()) {
    std::ifstream f(mia_ + "/scelte.txt");
    std::string riga;
    while (std::getline(f, riga)) {
      std::istringstream r(riga);
      std::string k, a, b;
      r >> k >> a >> b;
      if (k == "scelto" && !b.empty()) scelti_[a] = b;
      else if (k == "mappa" && riga.size() > 6) mappe_.push_back(riga.substr(6));
    }
  }
  rileggi();
}

void Libreria::rileggi() {
  p_.clear();
  const auto carica = [&](const std::string& dove, bool mio) {
    std::vector<std::filesystem::path> file;
    std::error_code e;
    for (const auto& q : std::filesystem::directory_iterator(dove, e)) if (q.path().extension() == ".txt" && q.path().filename() != "scelte.txt") file.push_back(q.path());
    std::sort(file.begin(), file.end());
    for (const auto& q : file) {
      std::ifstream f(q);
      Profilo p = leggi_profilo({std::istreambuf_iterator<char>(f), {}}, q.stem().string());
      p.mio = mio; p.file = q.string();
      const auto era = std::find_if(p_.begin(), p_.end(), [&](const Profilo& x) { return x.id == p.id; });
      if (era == p_.end()) { p_.push_back(std::move(p)); continue; }
      for (const auto& r : era->riconosce) if (std::find(p.riconosce.begin(), p.riconosce.end(), r) == p.riconosce.end()) p.riconosce.push_back(r);
      if (p.mappe.empty()) p.mappe = era->mappe;
      *era = std::move(p);
    }
  };
  carica(cartella_, false);
  for (const auto& m : mod_) carica(m, false);
  if (!mia_.empty()) carica(mia_, true);
  if (std::none_of(p_.begin(), p_.end(), [](const Profilo& p) { return p.id == "generico"; })) { p_.push_back(leggi_profilo("nome Gamepad generico\n", "generico")); }
}

size_t Libreria::trova(const std::string& id) const {
  size_t g = 0;
  for (size_t i = 0; i < p_.size(); ++i) { if (p_[i].id == id) return i; if (p_[i].id == "generico") g = i; }
  return g;
}

size_t Libreria::per(const std::string& chiave, unsigned fornitore, unsigned prodotto, const std::string& nome_, const std::string& tipo) const {
  if (const auto s = scelti_.find(chiave); s != scelti_.end()) for (size_t i = 0; i < p_.size(); ++i) if (p_[i].id == s->second) return i;
  char codice[16];
  std::snprintf(codice, sizeof codice, "%04x:%04x", fornitore & 0xffff, prodotto & 0xffff);
  // il nome prima dei codici: molti gamepad si presentano coi codici dell'Xbox ma dicono come si chiamano
  const std::string n = minuscolo(nome_);
  for (const bool per_nome : {true, false})
    for (size_t i = 0; i < p_.size(); ++i)
      for (const auto& r : p_[i].riconosce) {
        const bool cod = r.size() == 9 && r[4] == ':';
        if (cod == per_nome) continue;
        if (cod ? minuscolo(r) == codice : !r.empty() && n.find(minuscolo(r)) != std::string::npos) return i;
      }
  return trova(tipo);
}

void Libreria::scrivi() const {
  if (mia_.empty()) return;
  std::error_code e;
  std::filesystem::create_directories(mia_, e);
  std::ostringstream o;
  for (const auto& [k, v] : scelti_) o << "scelto " << k << ' ' << v << '\n';
  for (const auto& m : mappe_) o << "mappa " << m << '\n';
  scambia(mia_ + "/scelte.txt", o.str());
}
void Libreria::ricorda(const std::string& chiave, const std::string& id) { if (chiave.empty()) return; scelti_[chiave] = id; scrivi(); }
void Libreria::mappa(const std::string& m) {
  const std::string guid = m.substr(0, m.find(','));
  std::erase_if(mappe_, [&](const std::string& x) { return x.rfind(guid, 0) == 0; });
  mappe_.push_back(m);
  scrivi();
}

bool Libreria::salva(Profilo& p) {
  p.mio = true;
  if (mia_.empty()) return false;
  std::error_code e;
  std::filesystem::create_directories(mia_, e);
  p.file = mia_ + "/" + p.id + ".txt";
  return scambia(p.file, p.testo());
}

size_t Libreria::copia(size_t i) {
  Profilo p = p_[i];
  const std::string base = p.id.substr(0, p.id.find("_mio"));
  std::string radice = p.nome.substr(0, p.nome.find(" (mio"));
  int n = 1;
  const auto preso = [&](const std::string& id) { return std::any_of(p_.begin(), p_.end(), [&](const Profilo& x) { return x.id == id; }); };
  while (preso(base + "_mio" + std::to_string(n))) ++n;
  p.id = base + "_mio" + std::to_string(n);
  p.nome = radice + (n == 1 ? " (mio)" : " (mio " + std::to_string(n) + ")");
  p.riconosce.clear(); p.mappe.clear();            // si sceglie a mano: non deve rubare il posto all'originale
  salva(p);
  p_.push_back(std::move(p));
  return p_.size() - 1;
}

size_t Libreria::ripristina(size_t i) {
  const std::string id = p_[i].id;
  if (p_[i].mio && !p_[i].file.empty()) { std::error_code e; std::filesystem::rename(p_[i].file, p_[i].file + ".vecchio", e); }       // si mette da parte, non si cancella
  rileggi();
  return trova(id);
}

// ---- lettura -------------------------------------------------------------------------------------------------------
double Lettore::forza(const StatoPad& s, const Profilo& p, Azione a) {
  double v = 0;
  for (const Fonte f : p.di(a)) if (f != Fonte::nessuna) v = std::max(v, static_cast<double>(s.di(f)));
  return v;
}

Colpi Lettore::aggiorna(const StatoPad& s, const Profilo& p, double dt) {
  // ogni azione può venire da un comando che si dosa e da uno tutto o niente: il secondo si muove a tempo, come una mano
  const auto dosata = [&](Azione a, const Risposta* r) { double v = 0; for (const Fonte f : p.di(a)) if (analogica(f) && !(p.grilletti_a_scatto && !levetta(f))) v = std::max(v, r ? r->di(s.di(f)) : static_cast<double>(s.di(f))); return v; };
  const auto secca = [&](Azione a) { for (const Fonte f : p.di(a)) if (f != Fonte::nessuna && (!analogica(f) || (p.grilletti_a_scatto && !levetta(f))) && s.di(f) > 0.5f) return 1.0; return 0.0; };
  const auto verso = [](double v, double meta, double passo) { return v < meta ? std::min(meta, v + passo) : std::max(meta, v - passo); };
  const double meta = secca(Azione::sterza_dx) - secca(Azione::sterza_sx);
  ds_ = verso(ds_, meta, dt * (meta == 0 || meta * ds_ < 0 ? 8.0 : 4.0));
  dg_ = verso(dg_, secca(Azione::gas), dt * (secca(Azione::gas) > 0 ? 4.0 : 9.0));
  df_ = verso(df_, secca(Azione::freno), dt * (secca(Azione::freno) > 0 ? 3.6 : 9.0));
  const double leva = dosata(Azione::sterza_dx, &p.sterzo) - dosata(Azione::sterza_sx, &p.sterzo);
  const double voluto = std::fabs(leva) > std::fabs(ds_) ? leva : ds_;
  sterzo = p.prontezza > 0 && std::fabs(leva) >= std::fabs(ds_) ? verso(sterzo, voluto, dt * p.prontezza) : voluto;
  gas = std::max(dg_, dosata(Azione::gas, &p.gas));
  freno = std::max(df_, dosata(Azione::freno, &p.freno));
  mano = forza(s, p, Azione::freno_mano) > 0.4 ? 1 : 0;
  constexpr Risposta occhio{0.25, 0.95, 0.4};
  const double lato = occhio.di(forza(s, p, Azione::guarda_dx)) - occhio.di(forza(s, p, Azione::guarda_sx));
  sguardo = forza(s, p, Azione::guarda_dietro) > 0.5 ? nucleo::PI : lato * 1.75;
  Colpi c;
  for (size_t i = 0; i < AZIONI; ++i) {
    const double v = forza(s, p, static_cast<Azione>(i));
    const bool ora = v > (giu_[i] ? 0.35 : 0.55);
    c.v[i] = ora && !giu_[i];
    giu_[i] = ora;
  }
  toccato = false;
  for (size_t i = 1; i < FONTI; ++i) toccato |= s.v[i] > (levetta(static_cast<Fonte>(i)) ? 0.35f : 0.2f);
  return c;
}

Vibrazione Tremito::di(const Suoni& s, const Profilo& p, double freno, double gas, double limitatore, double dt) {
  tempo_ += dt;
  colpo_ = std::max(colpo_ * std::exp(-dt * 7), std::max<double>({s.urto, s.schianto}));
  const double onda = 0.5 + 0.5 * std::sin(tempo_ * 70), giro = 0.5 + 0.5 * std::sin(tempo_ * 2 * nucleo::PI * std::min(9.0f, s.giro_ruota));
  const double motore = p.vibra_motore * ((s.giri > limitatore * 0.985 ? 0.35 * onda : 0) + 0.25 * s.scalata + 0.45 * s.perde_colpi * onda + 0.3 * s.batte);
  // lo sterzo che scatta e le ruote che ballano arrivano dalle sospensioni, non da un'onda finta: la media si sente come peso, lo scarto come colpo
  tira_ += (s.fatica - tira_) * std::min(1.0, dt * 6);
  scatto_ = std::max(scatto_ * std::exp(-dt * 14), nucleo::limita(std::fabs(s.fatica - tira_) / 14 - 0.06, 0, 0.7));
  const double molle = nucleo::limita(s.sobbalzo * 0.55 - 0.05, 0, 0.6);
  const double fondo = p.vibra_fondo * (0.40 * s.sterrato * (0.55 + 0.45 * onda) + 0.6 * s.floscia * giro + molle);
  const double gomme = p.vibra_gomme * nucleo::limita(s.stridio, 0, 1);
  const double urti = p.vibra_urti * colpo_;
  const auto uscita = [&](double v) { return static_cast<float>(nucleo::limita(v * p.vibra, 0, 1)); };
  Vibrazione v;
  v.grave = uscita(urti + fondo * 0.9 + motore * 0.4);
  v.acuta = uscita(urti * 0.6 + motore * 0.7 + gomme * 0.45 + p.vibra_urti * s.sfrega * 0.6 + fondo * 0.25 + p.vibra_fondo * scatto_ * 0.8);
  v.grilletto_sx = uscita(freno > 0.2 ? gomme * 0.8 : 0);                          // la ruota che si blocca si sente sotto il dito che frena
  v.grilletto_dx = uscita(gas > 0.2 ? gomme * 0.6 + motore * 0.5 : 0);
  return v;
}

// ---- taratura ------------------------------------------------------------------------------------------------------
void Misura::fermo(const StatoPad& s) {
  for (const Fonte f : {Fonte::lx_meno, Fonte::lx_piu, Fonte::ly_meno, Fonte::ly_piu, Fonte::rx_meno, Fonte::rx_piu, Fonte::ry_meno, Fonte::ry_piu}) riposo = std::max(riposo, s.di(f));
  lt_riposo = std::max(lt_riposo, s.di(Fonte::lt)); rt_riposo = std::max(rt_riposo, s.di(Fonte::rt));
}
void Misura::muovi(const StatoPad& s) {
  const auto su = [](float& a, float b) { a = std::max(a, b); };
  su(fondo_sx, std::max(s.di(Fonte::lx_meno), s.di(Fonte::rx_meno))); su(fondo_dx, std::max(s.di(Fonte::lx_piu), s.di(Fonte::rx_piu)));
  su(fondo_su, std::max(s.di(Fonte::ly_meno), s.di(Fonte::ry_meno))); su(fondo_giu, std::max(s.di(Fonte::ly_piu), s.di(Fonte::ry_piu)));
  su(lt, s.di(Fonte::lt)); su(rt, s.di(Fonte::rt));
}
bool Misura::completa() const { return std::min(fondo_sx, fondo_dx) > 0.7f && std::min(lt, rt) > 0.7f; }
void Misura::applica(Profilo& p) const {
  using nucleo::limita;
  p.sterzo.morta = limita(riposo * 1.35 + 0.02, 0.04, 0.35);
  if (std::min(fondo_sx, fondo_dx) > 0.5f) p.sterzo.piena = limita(std::min(fondo_sx, fondo_dx) * 0.98, 0.6, 1.0);
  p.freno.morta = limita(lt_riposo * 1.3 + 0.03, 0.03, 0.3); p.gas.morta = limita(rt_riposo * 1.3 + 0.03, 0.03, 0.3);
  if (lt > 0.5f) p.freno.piena = limita(lt * 0.97, 0.5, 1.0);
  if (rt > 0.5f) p.gas.piena = limita(rt * 0.97, 0.5, 1.0);
}

// ---- lezione -------------------------------------------------------------------------------------------------------
namespace {
struct Domanda { const char *campo, *testo; bool leva; };
constexpr Domanda DOMANDE[] = {{"a", "il tasto in basso (A, croce)", false}, {"b", "il tasto a destra (B, cerchio)", false}, {"x", "il tasto a sinistra (X, quadrato)", false}, {"y", "il tasto in alto (Y, triangolo)", false},
                               {"leftshoulder", "il dorsale sinistro (LB, L1)", false}, {"rightshoulder", "il dorsale destro (RB, R1)", false}, {"lefttrigger", "il grilletto sinistro, a fondo", false}, {"righttrigger", "il grilletto destro, a fondo", false},
                               {"back", "BACK, SELECT o MENO", false}, {"start", "START o PIÙ", false}, {"guide", "HOME, se c'è", false}, {"leftstick", "la leva sinistra, premuta", false}, {"rightstick", "la leva destra, premuta", false},
                               {"dpup", "la croce in su", false}, {"dpdown", "la croce in giù", false}, {"dpleft", "la croce a sinistra", false}, {"dpright", "la croce a destra", false},
                               {"leftx", "la leva sinistra tutta a destra", true}, {"lefty", "la leva sinistra tutta in giù", true}, {"rightx", "la leva destra tutta a destra", true}, {"righty", "la leva destra tutta in giù", true}};
}  // namespace
int Lezione::quanti() { return static_cast<int>(std::size(DOMANDE)); }
const char* Lezione::domanda() const { return finita() ? "" : DOMANDE[passo_].testo; }

void Lezione::ascolta(const Grezzo& g) {
  if (finita()) return;
  if (riposo_.assi.size() != g.assi.size() || riposo_.tasti.size() != g.tasti.size() || riposo_.cappelli.size() != g.cappelli.size()) { riposo_ = g; return; }
  std::string trovato;
  const Domanda& d = DOMANDE[passo_];
  for (size_t i = 0; i < g.tasti.size() && trovato.empty(); ++i) if (g.tasti[i] && !riposo_.tasti[i]) trovato = "b" + std::to_string(i);
  for (size_t i = 0; i < g.cappelli.size() && trovato.empty(); ++i) if (g.cappelli[i]) trovato = "h" + std::to_string(i) + "." + std::to_string(g.cappelli[i]);
  double massimo = 0.6;
  for (size_t i = 0; i < g.assi.size() && (trovato.empty() || trovato[0] != 'b'); ++i) {
    const double q = g.assi[i] - riposo_.assi[i];
    if (std::fabs(q) <= massimo) continue;
    massimo = std::fabs(q);
    const std::string n = "a" + std::to_string(i);
    if (d.leva) trovato = n + (q < 0 ? "~" : "");                                    // la leva usa tutto l'asse
    else trovato = std::fabs(riposo_.assi[i]) > 0.7f ? n + (riposo_.assi[i] > 0 ? "~" : "") : (q > 0 ? "+" : "-") + n;      // a riposo a un estremo: è un grilletto
  }
  if (attende_) { if (trovato.empty()) attende_ = false; return; }
  if (trovato.empty() || (d.leva && trovato[0] != 'a')) return;
  voci_.push_back(std::string(d.campo) + ":" + trovato);
  ++passo_; attende_ = true;
}
bool Lezione::basta() const {
  const auto c = [&](const char* q) { return std::any_of(voci_.begin(), voci_.end(), [&](const std::string& v) { return v.rfind(q, 0) == 0; }); };
  return c("a:") && c("b:") && c("leftx:");
}
std::string Lezione::mappa(const std::string& guid, const std::string& nome_) const {
  std::string n = nome_.empty() ? "Gamepad" : nome_, m;
  for (auto& c : n) if (c == ',') c = ' ';
  m = guid + "," + n + ",";
  for (const auto& v : voci_) m += v + ",";
  return m;
}

grafica::Scritte scritte(const Profilo* p) {
  grafica::Scritte s;
  if (!p) return s;
  const auto di = [&](Azione a) { const auto& q = p->di(a); return scritta(q[0] != Fonte::nessuna ? q[0] : q[1], p->famiglia); };
  s.pad = true;
  s.conferma = scritta(p->conferma_a_est ? Fonte::est : Fonte::sud, p->famiglia); s.indietro = scritta(p->conferma_a_est ? Fonte::sud : Fonte::est, p->famiglia);
  s.rimetti = di(Azione::rimetti); s.danni = di(Azione::danni); s.pausa = di(Azione::pausa); s.vista = di(Azione::vista); s.note = di(Azione::note); s.specchio = di(Azione::specchio); s.dati = di(Azione::dati); s.dietro = di(Azione::guarda_dietro);
  s.rivedi = scritta(Fonte::nord, p->famiglia);
  s.frecce = "croce o leva";
  return s;
}

}  // namespace comandi
