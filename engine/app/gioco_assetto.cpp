#include "gioco_assetto.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "cornici.hpp"
#include "grafica/testi.hpp"
#include "nucleo/misure.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
enum Bottone { B_AZIONI = 1, B_PRONTI, B_CONSIGLI, B_SALVA, B_VOCE_SERIE, B_SERIE, B_ANNULLA, B_COPIA, B_INCOLLA, B_CARTELLA };
constexpr int VX = 16, VY = 70, VW = 456, VH = 262, RIGHE = 10, BARRA_X = 190, BARRA_W = 158;      // l'elenco delle voci e i cursori
constexpr int DX = 480, DW = 464;                  // la colonna di destra
constexpr int FX = 80, FY = 62, FW = 800, FH = 400, FL = 300;      // i fogli: elenco a sinistra, spiegazione a destra
constexpr std::uint8_t CARTA = tinta(BLU, 1), QUADRI = tinta(BLU, 2), TRATTO = tinta(VETRO, 10), TENUE = tinta(VETRO, 6), SCRITTA = tinta(VETRO, 8);
constexpr double GR = 180 / PI;

const std::pair<const char*, const char*> SEGNI[] = {{"gomme", "GOMME"}, {"molle", "MOLLE"}, {"ammortizzatori", "AMMORT."}, {"trasmissione", "CAMBIO"}, {"aria", "ARIA"}, {"sua", "SUE"}};

void tratteggio(Tela& t, double x0, double y0, double x1, double y1, std::uint8_t c, int pieno = 3, int vuoto = 3) {
  const double l = std::hypot(x1 - x0, y1 - y0);
  for (double d = 0; d < l; d += 1) if (static_cast<int>(d) % (pieno + vuoto) < pieno) t.pixel(static_cast<int>(std::lround(x0 + (x1 - x0) * d / l)), static_cast<int>(std::lround(y0 + (y1 - y0) * d / l)), c);
}
void cerchio(Tela& t, double x, double y, double r, std::uint8_t c, double grosso = 1.2) { t.anello(x, y, r - grosso, r, c); }
// un rettangolo attorno a (x, y), girato di a radianti in senso orario
std::vector<std::pair<double, double>> storto(double x, double y, double w, double h, double a) {
  const double c = std::cos(a), s = std::sin(a);
  std::vector<std::pair<double, double>> p;
  for (const auto& [i, j] : {std::pair{-0.5, -0.5}, {0.5, -0.5}, {0.5, 0.5}, {-0.5, 0.5}}) p.emplace_back(x + i * w * c - j * h * s, y + i * w * s + j * h * c);
  return p;
}
void contorno(Tela& t, const std::vector<std::pair<double, double>>& p, std::uint8_t c, bool tratti = false) {
  for (size_t i = 0; i < p.size(); ++i) { const auto &a = p[i], &b = p[(i + 1) % p.size()]; if (tratti) tratteggio(t, a.first, a.second, b.first, b.second, c); else t.linea(a.first, a.second, b.first, b.second, c); }
}
std::string segnato(double v, int n) { return (v > 0 && std::fabs(v) >= 0.5 * std::pow(10.0, -n) ? "+" : "") + virgola(std::fabs(v) < 0.5 * std::pow(10.0, -n) ? 0.0 : v, n); }
double carico(const Scheda& s, double cz) { return -cz * 0.5 * 1.2 * s.aero.area * std::pow(200 / 3.6, 2) / GRAVITA; }      // kg a 200 all'ora
double molla(const Scheda& s, size_t e) { const double w = 2 * PI * (e ? s.sos.frequenza_post : s.sos.frequenza_ant), m = s.massa.totale * (e ? 1 - s.massa.anteriore : s.massa.anteriore) / 2 - s.geo.non_sospesa[e]; return m * w * w; }
double barra(const Scheda& s, size_t e) { return molla(s, e) * s.sos.antirollio * (e ? 1 - s.sos.antirollio_ant : s.sos.antirollio_ant) * 2; }
}  // namespace

SchermoAssetto::SchermoAssetto(const Caratteri& f, Assetti& a, comandi::Banco& b, const Servizi& s) : f_(f), a_(a), banco_(b), s_(s) {}
SchermoAssetto::~SchermoAssetto() { ricorda(); }

void SchermoAssetto::apri(const Scheda& serie, std::vector<Carrozzeria::Fianco> fianco, const std::string& mod) {
  ricorda();
  const bool stessa = serie.id == serie_.id && !voci_.empty();
  serie_ = serie; fianco_ = std::move(fianco); mod_ = mod;
  voci_ = nucleo::voci(serie_);
  reparti_.assign(REPARTI, {});
  for (size_t i = 0; i < voci_.size(); ++i) reparti_[static_cast<size_t>(voci_[i].reparto)].push_back(i);
  if (!stessa) { reparto_ = 0; riga_.assign(REPARTI, 0); }
  while (reparti_[reparto_].empty() && reparto_ + 1 < REPARTI) ++reparto_;
  const auto& m = a_.su(serie_);
  ora_ = m.a; da_ = m.da; nome_.clear(); storia_.clear(); sporco_ = tira_ = false;
  regolata_ = regola(serie_, ora_);
  chiave_serie_ = serie_.impronta(); chiave_ora_ = regolata_.impronta();
  if (prove_.size() > 60) prove_.clear();
  ultima_ = nullptr; attesa_ = 0; chiave_mira_.clear(); mira_c_e_ = false;
  foglio_ = Foglio::voci; voce_ = 0; avviso_t_ = 0;
}

void SchermoAssetto::ricorda() { if (!sporco_) return; sporco_ = false; a_.monta(serie_, ora_, da_); }
const Voce* SchermoAssetto::scelta() const { const auto& r = reparti_[reparto_]; return r.empty() ? nullptr : &voci_[r[std::min(riga_[reparto_], r.size() - 1)]]; }
bool SchermoAssetto::scegli(const std::string& voce) {
  for (size_t g = 0; g < reparti_.size(); ++g) for (size_t i = 0; i < reparti_[g].size(); ++i) if (voci_[reparti_[g][i]].id == voce) { reparto_ = g; riga_[g] = i; return true; }
  return false;
}
std::string SchermoAssetto::nome_ora() const {
  if (!nome_.empty()) return nome_;
  if (ora_.di_serie()) return nome_ = "di serie";
  for (const auto& q : a_.elenco(serie_)) if (q.di != Assetti::Di::primato && q.a == ora_) return nome_ = q.nome;
  return nome_ = da_.empty() ? "su misura" : da_ + ", ritoccato";
}
int SchermoAssetto::cambiate(Reparto r) const { int n = 0; for (const size_t i : reparti_[static_cast<size_t>(r)]) n += ora_.di(voci_[i].id) != 0; return n; }
void SchermoAssetto::prova(const std::function<void()>& che) { try { che(); } catch (const std::exception& e) { di(e.what(), 7); } }

void SchermoAssetto::monta(const Assetto& a, const std::string& da, bool annullabile) {
  const Assetto n = entro(serie_, a);
  if (n == ora_ && da == da_) return;
  if (annullabile) { storia_.emplace_back(ora_, da_); if (storia_.size() > 200) storia_.erase(storia_.begin()); }
  ora_ = n; da_ = n.di_serie() ? "" : da; nome_.clear(); sporco_ = true;
  regolata_ = regola(serie_, ora_);
  chiave_ora_ = regolata_.impronta();
  attesa_ = 0.30;
}
void SchermoAssetto::sposta(int scatti) {
  const Voce* v = scelta();
  if (!v || !scatti) return;
  Assetto a = ora_;
  a.metti(v->id, std::clamp(ora_.di(v->id) + scatti, v->da, v->a));
  monta(a, da_, !tira_);
}

const ProvaAssetto* SchermoAssetto::misura(bool serie) const { const auto i = prove_.find(serie ? chiave_serie_ : chiave_ora_); return i == prove_.end() ? nullptr : i->second.get(); }

void SchermoAssetto::guarda() {
  Assetto a;
  mira_c_e_ = true;
  if (foglio_ == Foglio::pronti && voce_ < static_cast<int>(elenco_.size())) a = elenco_[static_cast<size_t>(voce_)].a;
  else if (foglio_ == Foglio::consigli) a = ascolta(serie_, ora_, consigli()[static_cast<size_t>(voce_)]);
  else { mira_c_e_ = false; return; }
  if (!chiave_mira_.empty() && a == mira_di_) return;
  mira_di_ = a; mira_ = regola(serie_, a); chiave_mira_ = mira_.impronta();
  attesa_ = 0.18;
}

void SchermoAssetto::misura_se_serve(double dt) {
  attesa_ -= dt;
  if (in_prova_.valid()) {
    if (in_prova_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    try { prove_[chiave_prova_] = in_prova_.get(); if (chiave_prova_ == chiave_ora_) ultima_ = prove_[chiave_prova_]; } catch (const std::exception&) { prove_[chiave_prova_] = std::make_shared<ProvaAssetto>(); }
  }
  if (attesa_ > 0) return;
  ricorda();                                       // fermo da un attimo: si può anche salvare
  const Scheda* s = !prove_.count(chiave_serie_) ? &serie_ : mira_c_e_ && !prove_.count(chiave_mira_) ? &mira_ : !prove_.count(chiave_ora_) ? &regolata_ : nullptr;
  if (!s) return;
  chiave_prova_ = s == &serie_ ? chiave_serie_ : s == &mira_ ? chiave_mira_ : chiave_ora_;
  in_prova_ = std::async(std::launch::async, [q = *s] {
    auto p = std::make_shared<ProvaAssetto>();
    auto a = std::async(std::launch::async, [&] { prova_assetto(q, *p, 0); }), b = std::async(std::launch::async, [&] { prova_assetto(q, *p, 1); });
    prova_assetto(q, *p, 2);
    a.get(); b.get();
    return p;
  });
}

void SchermoAssetto::scrivi(const std::string& domanda, const std::string& ora, std::function<void(const std::string&)> poi) {
  foglio_ = Foglio::scrivi; domanda_ = domanda; testo_ = ora; poi_ = std::move(poi); intatto_ = !ora.empty();
  if (s_.scrittura) s_.scrittura(true);
}

std::vector<std::pair<std::string, int>> SchermoAssetto::azioni() const {
  return {{"Assetti pronti e salvati", B_PRONTI}, {"Chiedi al capomeccanico", B_CONSIGLI}, {"Salva con un nome", B_SALVA}, {"Rimetti di serie questa voce", B_VOCE_SERIE}, {"Rimetti tutto di serie", B_SERIE},
          {"Annulla l'ultima modifica", B_ANNULLA}, {"Copia come testo", B_COPIA}, {"Incolla da testo", B_INCOLLA}, {"Apri la cartella degli assetti", B_CARTELLA}};
}

void SchermoAssetto::fai(int id) {
  foglio_ = Foglio::voci;
  switch (id) {
    case B_AZIONI: foglio_ = Foglio::azioni; voce_ = 0; break;
    case B_PRONTI: ricorda(); elenco_ = a_.elenco(serie_); foglio_ = Foglio::pronti; voce_ = 0; break;
    case B_CONSIGLI: foglio_ = Foglio::consigli; voce_ = 0; break;
    case B_SALVA:
      if (!a_.scrivibile()) { di("qui non si può salvare"); break; }
      if (ora_.di_serie()) { di("è tutta di serie: non c'è niente da salvare"); break; }
      scrivi("Che nome gli diamo", da_.empty() ? "Il mio" : da_, [this](const std::string& s) { prova([&] { a_.salva(serie_, s, ora_); s_.segna("salvati/assetto:" + serie_.id + " " + s, 0); da_ = s; nome_.clear(); sporco_ = false; di("salvato: " + s); }); });
      break;
    case B_VOCE_SERIE: if (const Voce* v = scelta()) { Assetto a = ora_; a.metti(v->id, 0); monta(a, da_); } break;
    case B_SERIE: if (ora_.di_serie()) di("è già tutta di serie"); else { monta({}, ""); di("tutta di serie: con Annulla si torna indietro"); } break;
    case B_ANNULLA: if (storia_.empty()) { di("non c'è altro da annullare"); break; } { const auto q = storia_.back(); storia_.pop_back(); monta(q.first, q.second, false); } break;
    case B_COPIA: if (!s_.copia) { di("qui non si può copiare"); break; } s_.copia(scrivi_assetto(serie_, {ora_.di_serie() ? "Di serie" : nome_ora(), serie_.id, "", ora_, {}})); s_.segna("condivise"); di("copiato: è un testo, si può mandare a chi si vuole"); break;
    case B_INCOLLA:
      if (!s_.incolla) { di("qui non si può incollare"); break; }
      prova([&] { auto q = leggi_assetto(s_.incolla(), serie_, "negli appunti"); monta(q.a, q.nome); di(q.avvisi.empty() ? "montato: " + (q.nome.empty() ? std::string("senza nome") : q.nome) : q.avvisi.front(), 6); });
      break;
    case B_CARTELLA: { const std::string d = a_.cartella(serie_); if (d.empty()) { di("qui non si salva niente"); break; } std::error_code e; std::filesystem::create_directories(d, e); if (s_.apri_cartella) s_.apri_cartella(d); di(d, 6); break; }
    default: break;
  }
  guarda();                                        // chi disegna trova già pronta l'auto proposta
}

std::vector<SchermoAssetto::Zona> SchermoAssetto::bottoni(const Scritte& sc) const {
  std::vector<Zona> z;
  const bool pad = sc.pad;
  const auto fam = [&](Fonte f) { return banco_.profilo() ? comandi::scritta(f, banco_.profilo()->famiglia) : std::string("?"); };
  int x = VX, y = 438;
  const auto metti = [&](int id, const std::string& tasto, const std::string& testo, bool ok = true) {
    const std::string s = tasto + "  " + testo;
    const int w = f_.piccolo.misura(s) + 16;
    if (x + w > VX + VW) { x = VX; y += 26; }
    z.push_back({x, y, w, 22, id, s, !ok}); x += w + 5;
  };
  metti(B_PRONTI, pad ? fam(Fonte::nord) : "P", "assetti pronti");
  metti(B_CONSIGLI, pad ? fam(Fonte::rs) : "C", "capomeccanico");
  metti(B_SALVA, pad ? fam(Fonte::start) : "S", "salva", !ora_.di_serie());
  metti(B_VOCE_SERIE, pad ? fam(Fonte::ovest) : "R", "voce di serie", scelta() && ora_.di(scelta()->id));
  metti(B_ANNULLA, pad ? fam(Fonte::ls) : "Z", "annulla", !storia_.empty());
  metti(B_SERIE, pad ? fam(Fonte::back) : "Canc", "tutta di serie", !ora_.di_serie());
  metti(B_AZIONI, sc.conferma, "altro");
  return z;
}

bool SchermoAssetto::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt);
  guarda();
  misura_se_serve(dt);
  const bool punta = t.mouse.mosso || t.mouse.premuto;
  const auto sopra = [&](int x, int y, int w, int h) { return t.mouse.x >= x && t.mouse.x < x + w && t.mouse.y >= y && t.mouse.y < y + h; };
  const auto righe = [&](int n, int x, int y, int w, int alta, int quante, int da) {
    if (t.su) voce_ = (voce_ + n - 1) % n;
    if (t.giu) voce_ = (voce_ + 1) % n;
    if (t.mouse.rotella) voce_ = std::clamp(voce_ - t.mouse.rotella, 0, n - 1);
    bool clic = false;
    if (punta) for (int i = 0; i < quante && da + i < n; ++i) if (sopra(x, y + i * alta, w, alta)) { voce_ = da + i; clic = t.mouse.premuto; }
    return clic || t.conferma;
  };
  const auto primo = [&](int n, int vis) { return std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis)); };
  switch (foglio_) {
    case Foglio::voci: {
      auto& r = reparti_[reparto_];
      size_t& i = riga_[reparto_];
      const auto reparto = [&](int verso) { do reparto_ = (reparto_ + REPARTI + static_cast<size_t>(verso + static_cast<int>(REPARTI))) % REPARTI; while (reparti_[reparto_].empty()); tira_ = false; };
      if (!t.mouse.tenuto && !t.mouse.premuto) tira_ = false;
      if (t.mouse.premuto) {
        const int n = static_cast<int>(REPARTI), w = VW / n;
        for (int g = 0; g < n; ++g) if (sopra(VX + g * w, 42, w, 24) && !reparti_[static_cast<size_t>(g)].empty()) { reparto_ = static_cast<size_t>(g); return true; }
        for (const auto& z : bottoni(Scritte{})) if (sopra(z.x, z.y, z.w, z.h) && !z.spenta) { fai(z.id); return true; }
      }
      const int da = std::clamp(static_cast<int>(i) - RIGHE / 2, 0, std::max(0, static_cast<int>(r.size()) - RIGHE));
      if (punta || t.mouse.rotella || t.mouse.tenuto)
        for (int k = 0; k < RIGHE && da + k < static_cast<int>(r.size()); ++k) {
          const int y = VY + 6 + k * alto_riga();
          const Voce& v = voci_[r[static_cast<size_t>(da + k)]];
          if (!tira_ && !sopra(VX, y, VW, alto_riga())) continue;
          if (tira_ && static_cast<size_t>(da + k) != i) continue;
          if (t.mouse.premuto) i = static_cast<size_t>(da + k);
          if (static_cast<size_t>(da + k) == i && !v.posizioni.empty() && t.mouse.premuto && t.mouse.x >= VX + BARRA_X) { const int n = v.a + 1, ora = ora_.di(v.id); sposta((t.mouse.x < VX + BARRA_X + 60 ? (ora + n - 1) % n : (ora + 1) % n) - ora); break; }
          if (v.posizioni.empty() && ((t.mouse.premuto && t.mouse.x >= VX + BARRA_X - 6 && t.mouse.x < VX + BARRA_X + BARRA_W + 6) || tira_)) {
            if (!tira_) { storia_.emplace_back(ora_, da_); tira_ = true; }
            const int qui = static_cast<int>(std::lround(v.da + (v.a - v.da) * std::clamp((t.mouse.x - VX - BARRA_X) / static_cast<double>(BARRA_W), 0.0, 1.0)));
            sposta(qui - ora_.di(v.id));
            if (!storia_.empty() && storia_.back().first == ora_ && !t.mouse.tenuto) storia_.pop_back();
          }
          if (t.mouse.rotella && !tira_) { i = static_cast<size_t>(da + k); sposta(t.mouse.rotella); }
          break;
        }
      if (t.battuto("PageUp") || t.battuto("Q") || t.colpo(Fonte::lb)) { reparto(-1); break; }
      if (t.battuto("PageDown") || t.battuto("Tab") || t.battuto("E") || t.colpo(Fonte::rb)) { reparto(1); break; }
      if (!r.empty() && t.su) i = (i + r.size() - 1) % r.size();
      if (!r.empty() && t.giu) i = (i + 1) % r.size();
      if (t.sinistra || t.destra) {
        const Voce* v = scelta();
        if (v && !v->posizioni.empty()) { const int n = v->a + 1, ora = ora_.di(v->id); sposta((ora + n + (t.destra ? 1 : -1)) % n - ora); }
        else sposta((t.destra ? 1 : -1) * (t.maiusc ? 5 : 1));
      }
      if (t.ctrl && t.battuto("C")) fai(B_COPIA);
      else if (t.ctrl && t.battuto("V")) fai(B_INCOLLA);
      else if (t.battuto("P") || t.colpo(Fonte::nord)) fai(B_PRONTI);
      else if (t.battuto("C") || t.colpo(Fonte::rs)) fai(B_CONSIGLI);
      else if (t.battuto("S") || t.colpo(Fonte::start)) fai(B_SALVA);
      else if (t.battuto("R") || t.colpo(Fonte::ovest)) fai(B_VOCE_SERIE);
      else if (t.battuto("Z") || t.colpo(Fonte::ls)) fai(B_ANNULLA);
      else if (t.battuto("Delete") || t.colpo(Fonte::back)) fai(B_SERIE);
      else if (t.conferma) fai(B_AZIONI);
      else if (t.indietro) { ricorda(); return false; }
      break;
    }
    case Foglio::azioni: {
      const auto a = azioni();
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (righe(static_cast<int>(a.size()), 300, 132, 360, 28, static_cast<int>(a.size()), 0)) fai(a[static_cast<size_t>(voce_)].second);
      break;
    }
    case Foglio::pronti: {
      const int n = static_cast<int>(elenco_.size());
      if (t.indietro || !n) { foglio_ = Foglio::voci; if (!n) di("per quest'auto non ce ne sono ancora: se ne può salvare uno"); break; }
      if (righe(n, FX + 8, FY + 40, FL, 26, 13, primo(n, 13))) { const auto q = elenco_[static_cast<size_t>(voce_)]; foglio_ = Foglio::voci; monta(q.a, q.di == Assetti::Di::primato ? "" : q.nome); di("montato: " + q.nome); break; }
      const auto& q = elenco_[static_cast<size_t>(voce_)];
      if (t.battuto("Delete") || t.colpo(Fonte::ovest)) {
        if (q.di == Assetti::Di::casa) { di("è scritto nella scheda dell'auto: non si può togliere"); break; }
        foglio_ = Foglio::domanda; domanda_ = "Togliere " + q.nome + "? Finisce nel cestino, dentro la cartella degli assetti: da lì si può riprendere.";
        risposte_ = {{"Sì, nel cestino", [this, q] { di(a_.cestina(q) ? q.nome + " è nel cestino" : "non si riesce a toglierlo"); nome_.clear(); }}, {"No, resta", [] {}}};
        voce_ = 1;
      }
      break;
    }
    case Foglio::consigli: {
      const auto& c = consigli();
      const int n = static_cast<int>(c.size());
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (righe(n, FX + 8, FY + 40, FL, 30, n, 0)) {
        std::vector<std::string> fatto;
        const auto& q = c[static_cast<size_t>(voce_)];
        const Assetto a = ascolta(serie_, ora_, q, &fatto);
        if (fatto.empty()) { di("di così non posso fare: è già tutto al limite, oppure su quest'auto non si regola"); break; }
        foglio_ = Foglio::voci;
        monta(a, da_);
        std::string s;
        for (const auto& f : fatto) s += (s.empty() ? "" : ", ") + grafica::Testi::di(f);
        di(s, 8);
      }
      break;
    }
    case Foglio::scrivi: {
      const auto togli = [&] { while (!testo_.empty() && (static_cast<unsigned char>(testo_.back()) & 0xC0) == 0x80) testo_.pop_back(); if (!testo_.empty()) testo_.pop_back(); };
      if (!t.testo.empty()) { if (intatto_) testo_.clear(); intatto_ = false; if (testo_.size() + t.testo.size() <= 24) testo_ += t.testo; }
      if (t.battuto("Backspace")) { intatto_ = false; togli(); }
      if (banco_.in_uso) {                         // col solo gamepad: su e giù cambiano la lettera, destra la conferma
        static const std::string L = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
        if (t.su || t.giu) { intatto_ = false; if (testo_.empty()) testo_ = "A"; else { const size_t i = L.find(maiuscole(testo_.substr(testo_.size() - 1))); togli(); testo_ += L[i == std::string::npos ? 0 : (i + (t.su ? 1 : L.size() - 1)) % L.size()]; } }
        if (t.destra && testo_.size() < 24) testo_ += "A";
        if (t.sinistra || t.colpo(Fonte::ovest)) togli();
      }
      if (t.conferma || t.indietro) {
        if (s_.scrittura) s_.scrittura(false);
        foglio_ = Foglio::voci;
        while (!testo_.empty() && testo_.back() == ' ') testo_.pop_back();
        if (t.conferma) { const auto p = std::move(poi_); poi_ = nullptr; if (testo_.empty()) di("serve un nome"); else p(testo_); }
      }
      break;
    }
    case Foglio::domanda:
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (righe(static_cast<int>(risposte_.size()), 206, 280, 548, 30, static_cast<int>(risposte_.size()), 0)) { const auto f = risposte_[static_cast<size_t>(voce_)].second; foglio_ = Foglio::voci; f(); }
      break;
  }
  return true;
}

// ---- disegno -------------------------------------------------------------------------------------------------------
void SchermoAssetto::disegna(Tela& t, const Scritte& sc, const Mostra& mostra) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  if (mostra) mostra(t, regolata_, DX, 42, DW, 160);
  t.cornice(DX, 42, DW, 160, tinta(GRIGIO, 6));
  const int dopo = f_.titolo.disegna(t, 24, 10, "ASSETTO", ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, dopo + 14, 18, serie_.nome, BIANCO, Allinea::sinistra, NERO);
  int n = 0;
  for (const auto& [id, x] : ora_.v) n += x != 0;
  // il cartellino sotto l'auto: come si chiama, e che cosa vuol dire per i primati
  const std::string quale = nome_ora();
  t.rettangolo(DX + 1, 180, DW - 2, 21, tinta(GRIGIO, 1));
  f_.medio.disegna(t, DX + 10, 186, quale, n ? ORO : CHIARO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, DX + DW - 10, 188, n ? std::to_string(n) + (n == 1 ? " voce cambiata, primati a parte" : " voci cambiate, primati a parte") : "corre per i primati di serie", n ? CHIARO : SPENTO, Allinea::destra);
  // i reparti
  const int w = VW / static_cast<int>(REPARTI);
  for (size_t g = 0; g < REPARTI; ++g) {
    const int x = VX + static_cast<int>(g) * w;
    const bool q = g == reparto_, c = !reparti_[g].empty();
    const int k = cambiate(static_cast<Reparto>(g));
    t.rettangolo(x, 42, w - 3, 24, NERO);
    t.sfuma(x + 1, 43, w - 5, 22, q ? ARANCIO : GRIGIO, q ? 6.5 : c ? 4.2 : 1.8, q ? 4 : c ? 2.4 : 1.2);
    const bool ali = std::any_of(reparti_[g].begin(), reparti_[g].end(), [&](size_t i) { return voci_[i].id.rfind("ala_", 0) == 0; });
    f_.piccolo.disegna(t, x + (w - 3) / 2 - (k ? 4 : 0), 50, static_cast<Reparto>(g) == Reparto::aria && !ali ? "MOTORE" : SEGNI[g].second, q ? BIANCO : c ? CHIARO : tinta(GRIGIO, 5), Allinea::centro, NERO);
    if (k) f_.piccolo.disegna(t, x + w - 9, 50, std::to_string(k), ORO, Allinea::destra, NERO);
  }
  disegna_voci(t);
  disegna_tavola(t, DX, 206, DW, 158);
  disegna_misure(t, DX, 368, DW, 122, regolata_, chiave_ora_, ultima_.get());
  for (const auto& z : bottoni(sc)) { t.rettangolo(z.x, z.y, z.w, z.h, NERO); t.sfuma(z.x + 1, z.y + 1, z.w - 2, z.h - 2, GRIGIO, z.spenta ? 2.2 : 4.6, z.spenta ? 1.6 : 2.8); f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 7, z.testo, z.spenta ? tinta(GRIGIO, 5) : CHIARO, Allinea::centro, NERO); }
  if (foglio_ != Foglio::voci) disegna_foglio(t, sc);
  if (avviso_t_ > 0) {
    const bool due = f_.medio.misura(avviso_) + 32 > LARGO - 48;
    const int l = std::min(LARGO - 48, std::max(260, f_.medio.misura(avviso_) + 32)), y = due ? 494 : 502;
    t.rettangolo((LARGO - l) / 2 - 1, y - 1, l + 2, due ? 42 : 26, NERO); t.sfuma((LARGO - l) / 2, y, l, due ? 40 : 24, ARANCIO, 6, 4);
    if (due) a_capo(t, f_.medio, (LARGO - l) / 2 + 14, y + 6, avviso_, l - 28, BIANCO, 16); else f_.medio.disegna(t, LARGO / 2, y + 7, avviso_, BIANCO, Allinea::centro);
  } else {
    const std::string lato = sc.pad && banco_.profilo() ? comandi::scritta(Fonte::lb, banco_.profilo()->famiglia) + " " + comandi::scritta(Fonte::rb, banco_.profilo()->famiglia) : "Tab";
    f_.piccolo.disegna(t, LARGO / 2, 508, foglio_ == Foglio::voci ? lato + ": reparto     su e giù: voce     sinistra e destra: regola" + (sc.pad ? "" : ", col maiuscolo di cinque in cinque") + "     " + sc.indietro + ": fatto"
                                          : foglio_ == Foglio::pronti ? sc.conferma + ": monta     " + (sc.pad && banco_.profilo() ? comandi::scritta(Fonte::ovest, banco_.profilo()->famiglia) : std::string("Canc")) + ": togli     " + sc.indietro + ": lascia perdere"
                                          : sc.conferma + ": va bene     " + sc.indietro + ": lascia perdere", CHIARO, Allinea::centro);
  }
}

void SchermoAssetto::disegna_voci(Tela& t) {
  lastra(t, VX, VY, VW, VH);
  const auto& r = reparti_[reparto_];
  const int n = static_cast<int>(r.size()), qui = static_cast<int>(riga_[reparto_]), da = std::clamp(qui - RIGHE / 2, 0, std::max(0, n - RIGHE));
  for (int k = 0; k < RIGHE && da + k < n; ++k) {
    const Voce& v = voci_[r[static_cast<size_t>(da + k)]];
    const int y = VY + 6 + k * alto_riga(), s = ora_.di(v.id), bx = VX + BARRA_X;
    const bool q = da + k == qui;
    if (q) t.rettangolo(VX + 5, y, VW - 10, alto_riga() - 2, tinta(ARANCIO, 4));
    f_.medio.disegna(t, VX + 14, y + 7, v.nome, q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    const std::string val = valore(serie_, v, s);
    if (!v.posizioni.empty()) {                    // una scelta: le posizioni si girano
      const int cx = bx + (VW - BARRA_X - 14) / 2, l = f_.medio.misura(val) / 2 + 12;
      f_.medio.disegna(t, cx, y + 7, val, s ? ORO : BIANCO, Allinea::centro, NERO);
      t.poligono({{cx - l - 7.0, y + 11.0}, {cx - l + 0.0, y + 6.0}, {cx - l + 0.0, y + 17.0}}, q ? ORO : SPENTO); t.poligono({{cx + l + 7.0, y + 11.0}, {cx + l + 0.0, y + 6.0}, {cx + l + 0.0, y + 17.0}}, q ? ORO : SPENTO);
      continue;
    }
    const auto px = [&](double x) { return bx + (x - v.da) / static_cast<double>(v.a - v.da) * BARRA_W; };
    const int zero = static_cast<int>(std::lround(px(0))), ora = static_cast<int>(std::lround(px(s)));
    t.rettangolo(bx, y + 10, BARRA_W, 4, tinta(GRIGIO, 2)); t.rettangolo(bx, y + 10, BARRA_W, 1, NERO);
    if (v.a - v.da <= 40) for (int i = v.da; i <= v.a; ++i) t.pixel(static_cast<int>(std::lround(px(i))), y + 15, tinta(GRIGIO, i % 5 ? 4 : 7));
    for (int x = std::min(zero, ora); x < std::max(zero, ora); ++x) t.rettangolo(x, y + 10, 1, 4, tinta(ARANCIO, 7 + std::abs(x - zero) * 6 / BARRA_W));
    t.rettangolo(zero, y + 7, 1, 10, tinta(GRIGIO, 11));      // la tacca di serie
    t.rettangolo(ora - 3, y + 6, 7, 12, NERO); t.sfuma(ora - 2, y + 7, 5, 10, s ? ARANCIO : GRIGIO, 14, 9);
    f_.medio.disegna(t, VX + VW - 12, y + 7, val, s ? ORO : BIANCO, Allinea::destra, NERO);
  }
  if (da > 0) t.poligono({{VX + VW / 2 - 4.0, VY + 4.0}, {VX + VW / 2 + 4.0, VY + 4.0}, {VX + VW / 2 + 0.0, VY + 1.0}}, ORO);
  if (da + RIGHE < n) t.poligono({{VX + VW / 2 - 4.0, VY + VH - 5.0}, {VX + VW / 2 + 4.0, VY + VH - 5.0}, {VX + VW / 2 + 0.0, VY + VH - 2.0}}, ORO);
  // che cosa vuol dire
  const int y = VY + VH + 4;
  lastra(t, VX, y, VW, 98);
  const Voce* v = scelta();
  if (!v) return;
  const int s = ora_.di(v->id);
  f_.medio.disegna(t, VX + 14, y + 8, v->nome, ORO, Allinea::sinistra, NERO);
  if (!v->posizioni.empty()) { f_.piccolo.disegna(t, VX + VW - 12, y + 10, "solo su quest'auto", SPENTO, Allinea::destra); a_capo(t, f_.piccolo, VX + 14, y + 27, v->piu, VW - 28, CHIARO, 13); return; }
  f_.piccolo.disegna(t, VX + VW - 12, y + 10, "di serie " + valore(serie_, *v, 0) + "   da " + valore(serie_, *v, v->da) + " a " + valore(serie_, *v, v->a), SPENTO, Allinea::destra);
  int yy = y + 27;
  if (s >= 0) yy = a_capo(t, f_.piccolo, VX + 14, yy, v->piu, VW - 28, s ? BIANCO : CHIARO, 13) + 3;
  if (s <= 0) a_capo(t, f_.piccolo, VX + 14, yy, v->meno, VW - 28, s ? BIANCO : CHIARO, 13);
}

void SchermoAssetto::disegna_misure(Tela& t, int x, int y, int w, int h, const Scheda& dopo_, const std::string& chiave, const ProvaAssetto* intanto) {
  lastra(t, x, y, w, h);
  const ProvaAssetto* s = misura(true);
  const auto fatta = prove_.find(chiave);
  const ProvaAssetto* o = fatta == prove_.end() ? nullptr : fatta->second.get();
  const bool attende = !s || !o, vecchia = !o && intanto;
  if (vecchia) o = intanto;
  f_.piccolo.disegna(t, x + 12, y + 6, "PROVATA SUL PIAZZALE", ORO);
  f_.piccolo.disegna(t, x + w - 12, y + 6, attende ? std::string("in prova") + std::string(static_cast<size_t>(tempo_ * 4) % 4, '.') : chiave == chiave_serie_ ? "di serie" : "di serie, e così", attende ? tinta(ARANCIO, 11) : SPENTO, Allinea::destra);
  const int col = w / 2;
  int c = 0, r = 0;
  // verso: +1 se di più è meglio, -1 se è meglio di meno, 0 se è solo diverso
  const auto voce = [&](const char* nome, double prima, double dopo, int cifre, const char* unita, int verso, double soglia) {
    const int xx = x + 12 + c * col, yy = y + 21 + r * 14, fine = x + (c + 1) * col - 12;
    f_.piccolo.disegna(t, xx, yy, nome, CHIARO);
    if (s) {
      const bool cambia = o && o != s && std::fabs(dopo - prima) >= soglia && virgola(prima, cifre) != virgola(dopo, cifre);
      const std::uint8_t colore = !cambia ? BIANCO : verso == 0 ? ORO : (dopo - prima) * verso > 0 ? tinta(VERDE, 12) : tinta(ROSSO, 12);
      const std::string a = virgola(prima, cifre), b = virgola(o ? dopo : prima, cifre) + unita;
      if (cambia) f_.piccolo.disegna(t, fine - 62, yy, a, SPENTO, Allinea::destra);
      f_.piccolo.disegna(t, fine, yy, b, vecchia && cambia ? tinta(static_cast<Rampa>(colore >> 4), 8) : colore, Allinea::destra);
    } else f_.piccolo.disegna(t, fine, yy, "-", SPENTO, Allinea::destra);
    if (++r == 7) { r = 0; ++c; }
  };
  static const ProvaAssetto VUOTA{};
  const ProvaAssetto &p = s ? *s : VUOTA, &q = o ? *o : p;
  voce("0-100 km/h", p.m.zero_cento, q.m.zero_cento, 2, " s", -1, 0.015);
  voce("velocità massima", p.m.velocita_massima, q.m.velocita_massima, 0, " km/h", 1, 0.6);
  voce("frenata da 100", p.m.frenata_100, q.m.frenata_100, 1, " m", -1, 0.12);
  voce("tenuta, curva di 60 m", (p.destra.g + p.sinistra.g) / 2, (q.destra.g + q.sinistra.g) / 2, 2, " g", 1, 0.005);
  voce("tenuta, curva di 200 m", p.veloce.g, q.veloce.g, 2, " g", 1, 0.007);
  voce("tenuta sulla terra", p.terra.g, q.terra.g, 2, " g", 1, 0.004);
  voce("di traverso a gas pieno", p.traverso, q.traverso, 1, "°", -1, 0.08);
  voce("0-60 sulla terra", p.spunto_terra, q.spunto_terra, 2, " s", -1, 0.03);
  voce("0-60 sulla neve", p.spunto_neve, q.spunto_neve, 2, " s", -1, 0.03);
  voce("rollio a 1 g", p.t.rollio, q.t.rollio, 2, "°", -1, 0.02);
  voce("cade senza toccare da", p.tocca * 100, q.tocca * 100, 0, " cm", 1, 1.5);
  voce("smette di ballare in", p.t.assesta, q.t.assesta, 2, " s", -1, 0.05);
  voce("autonomia", autonomia(serie_), autonomia(dopo_), 0, " km", 0, 1);
  // il carattere non è un numero: chi cede prima, al limite e in frenata
  const int xx = x + 12 + col, yy = y + 21 + 6 * 14;
  const auto carattere = [](const ProvaAssetto& a) { return a.destra.coda < -1.2 ? std::string("allarga") : a.destra.coda > 1.2 ? std::string("si gira") : std::string("equilibrata"); };
  const auto freno = [](const ProvaAssetto& a) { return a.freno > 1.5 ? std::string("il muso") : a.freno < -1.5 ? std::string("la coda") : std::string("insieme"); };
  f_.piccolo.disegna(t, xx, yy, "al limite, e in frenata cede", CHIARO);
  if (s) f_.piccolo.disegna(t, x + w - 12, yy, carattere(q) + ", " + freno(q), o && o != s && (carattere(p) != carattere(q) || freno(p) != freno(q)) ? ORO : BIANCO, Allinea::destra);
}

// ---- la tavola tecnica: un disegno al tratto, azzurro su blu, con in oro ciò che si sta regolando --------------------
void SchermoAssetto::disegna_tavola(Tela& t, int x, int y, int w, int h) {
  t.rettangolo(x, y, w, h, CARTA);
  for (int i = 8; i < w; i += 12) t.rettangolo(x + i, y, 1, h, QUADRI);
  for (int i = 8; i < h; i += 12) t.rettangolo(x, y + i, w, 1, QUADRI);
  t.cornice(x, y, w, h, tinta(BLU, 5));
  switch (static_cast<Reparto>(reparto_)) {
    case Reparto::gomme: tavola_gomme(t, x, y); break;
    case Reparto::molle: tavola_molle(t, x, y); break;
    case Reparto::ammortizzatori: tavola_ammortizzatori(t, x, y); break;
    case Reparto::trasmissione: tavola_cambio(t, x, y); break;
    case Reparto::aria: tavola_aria(t, x, y); break;
    case Reparto::sua: tavola_sua(t, x, y, w); break;
  }
}

void SchermoAssetto::tavola_gomme(Tela& t, int x, int y) {
  const std::string id = scelta() ? scelta()->id : "";
  const auto oro = [&](const std::string& che) { return id == che ? ORO : TRATTO; };
  for (size_t e = 0; e < 2; ++e) {
    const char* q = e ? "_post" : "_ant";
    const double cx = x + 92 + static_cast<double>(e) * 178, terra = y + 70, R = 25, larga = e ? 15 : 12;
    const double camp = regolata_.geo.campanatura[e], conv = regolata_.geo.convergenza[e], bar = serie_.gom.bar[e] * regolata_.reg.gonfia[e], g = regolata_.reg.gonfia[e];
    f_.piccolo.disegna(t, static_cast<int>(cx), y + 6, e ? "DIETRO" : "DAVANTI", CHIARO, Allinea::centro);
    t.linea(cx - 74, terra, cx + 74, terra, TENUE);
    t.linea(cx - 48, terra - R, cx + 48, terra - R, TENUE); t.linea(cx - 48, terra - R - 8, cx + 48, terra - R - 8, TENUE);
    contorno(t, {{cx - 26, terra - 12}, {cx + 26, terra - 12}, {cx + 32, terra - 30}, {cx + 24, terra - 46}, {cx - 24, terra - 46}, {cx - 32, terra - 30}}, TENUE);
    for (const int sg : {-1, 1}) {
      // di fronte: l'inclinazione è quattro volte quella vera, altrimenti non si vede
      const double a = sg * camp * 4, wx = cx + sg * 54;
      const auto w = storto(wx + std::sin(a) * R, terra - std::cos(a) * R, larga, R * 2, a);
      t.poligono(w, CARTA); contorno(t, w, oro(std::string("campanatura") + q));
      if (id == std::string("campanatura") + q) tratteggio(t, wx, terra, wx, terra - R * 2 - 5, TENUE, 2, 2);
      // l'impronta a terra: dove preme di più è più chiara
      const int iw = 26, ix = static_cast<int>(wx) - iw / 2;
      for (int i = 0; i < iw; ++i) {
        const double u = (i + 0.5) / iw * 2 - 1, dentro = -sg * u;
        const double preme = 8.5 + (g - 1) * 16 * (0.42 - u * u) - camp * GR * dentro * 1.5;
        for (int j = 0; j < 7; ++j) t.pixel(ix + i, static_cast<int>(terra) + 4 + j, tono(id == std::string("pressione") + q ? ARANCIO : VETRO, static_cast<float>(std::clamp(preme - (j == 0 || j == 6 ? 2.5 : 0.0), 1.0, 14.5)), ix + i, j));
      }
      // dall'alto: le punte, trenta volte più aperte o chiuse del vero
      const auto s = storto(cx + sg * 54, y + 102, 9, 24, -sg * conv * 30);
      contorno(t, s, oro(std::string("convergenza") + q));
      tratteggio(t, cx + sg * 54, y + 86, cx + sg * 54, y + 118, TENUE, 2, 3);
    }
    f_.piccolo.disegna(t, static_cast<int>(cx), y + 98, "dall'alto", SCRITTA, Allinea::centro);
    f_.piccolo.disegna(t, static_cast<int>(cx), y + 124, virgola(bar, 2) + " bar", oro(std::string("pressione") + q), Allinea::centro);
    f_.piccolo.disegna(t, static_cast<int>(cx) - 8, y + 138, segnato(camp * GR, 2) + "°", oro(std::string("campanatura") + q), Allinea::destra);
    f_.piccolo.disegna(t, static_cast<int>(cx) + 8, y + 138, segnato(conv * GR, 2) + "°", oro(std::string("convergenza") + q));
  }
  // di lato: l'asse attorno a cui la ruota sterza
  const double cx = x + 408, cy = y + 50, a = regolata_.geo.incidenza * 2;
  f_.piccolo.disegna(t, static_cast<int>(cx), y + 6, "DI LATO", CHIARO, Allinea::centro);
  cerchio(t, cx, cy, 26, TRATTO); cerchio(t, cx, cy, 15, TENUE);
  t.linea(cx - 44, cy + 26, cx + 44, cy + 26, TENUE);
  tratteggio(t, cx, cy - 32, cx, cy + 34, TENUE, 2, 3);
  t.linea(cx + std::sin(a) * 36, cy - std::cos(a) * 36, cx - std::sin(a) * 26, cy + std::cos(a) * 26, id == "incidenza" ? ORO : TRATTO, id == "incidenza" ? 2 : 1);
  f_.piccolo.disegna(t, static_cast<int>(cx), y + 84, "incidenza", SCRITTA, Allinea::centro);
  f_.piccolo.disegna(t, static_cast<int>(cx), y + 98, virgola(regolata_.geo.incidenza * GR, 1) + "°", id == "incidenza" ? ORO : TRATTO, Allinea::centro);
  f_.piccolo.disegna(t, static_cast<int>(cx), y + 124, "angoli esagerati", SCRITTA, Allinea::centro);
}

void SchermoAssetto::tavola_molle(Tela& t, int x, int y) {
  const std::string id = scelta() ? scelta()->id : "";
  const auto oro = [&](const std::string& che) { return id == che ? ORO : TRATTO; };
  const double L = serie_.dim.lunghezza, k = 262 / L, terra = y + 112, muso = serie_.rob.muso, x0 = x + 14;
  const auto alza = [&](double s) { const double u = (s - muso) / serie_.dim.passo; return (regolata_.reg.alza[0] * (1 - u) + regolata_.reg.alza[1] * u) * 2.5; };      // le altezze sono esagerate due volte e mezza
  t.linea(x0 - 6, terra, x0 + 272, terra, TENUE);
  // di lato: tratteggiata com'era di serie
  for (const bool ora : {false, true})
    for (size_t i = 0; i + 1 < fianco_.size(); ++i) {
      const auto &a = fianco_[i], &b = fianco_[i + 1];
      const auto px = [&](double s) { return x0 + s * k; };
      const double da = ora ? alza(a.s) : 0, db = ora ? alza(b.s) : 0;
      if (!ora && ora_.di("altezza_ant") == 0 && ora_.di("altezza_post") == 0) continue;
      if (!ora && i % 2) continue;
      const std::uint8_t c = ora ? TRATTO : TENUE;
      t.linea(px(a.s), terra - (a.alto + da) * k, px(b.s), terra - (b.alto + db) * k, c);
      t.linea(px(a.s), terra - (a.fondo + da) * k, px(b.s), terra - (b.fondo + db) * k, c);
    }
  for (size_t e = 0; e < 2; ++e) {
    const char* q = e ? "_post" : "_ant";
    const double R = (e ? serie_.gom.raggio_post : serie_.gom.raggio_ant) * k, s = muso + (e ? serie_.dim.passo : 0), wx = x0 + s * k, hy = terra - R, su = hy - 40 - alza(s) * k;
    t.disco(wx, hy, R, CARTA); cerchio(t, wx, hy, R, TRATTO); cerchio(t, wx, hy, R * 0.55, TENUE);
    // la molla: più è dura, più il filo è grosso
    const double duro = molla(regolata_, e) / molla(serie_, e);
    const int filo = duro > 1.25 ? 3 : duro > 0.88 ? 2 : 1, giri = 6;
    for (int i = 0; i < giri; ++i) { const double y0 = hy + (su - hy) * i / giri, y1 = hy + (su - hy) * (i + 0.5) / giri, y2 = hy + (su - hy) * (i + 1) / giri; t.linea(wx - 6, y0, wx + 6, y1, oro(std::string("molle") + q), filo); t.linea(wx + 6, y1, wx - 6, y2, oro(std::string("molle") + q), filo); }
    t.linea(wx - 9, su, wx + 9, su, TRATTO, 2);
    f_.piccolo.disegna(t, static_cast<int>(wx), static_cast<int>(terra) + 6, virgola(molla(regolata_, e) / 1000, 1) + " N/mm", oro(std::string("molle") + q), Allinea::centro);
    f_.piccolo.disegna(t, static_cast<int>(wx), static_cast<int>(terra) + 20, std::to_string(static_cast<int>(std::lround((serie_.dim.luce + regolata_.reg.alza[e]) * 1000))) + " mm da terra", oro(std::string("altezza") + q), Allinea::centro);
  }
  // da dietro: quanto si corica a 1 g, tre volte il vero
  const double cx = x + 378, a = (misura(false) ? misura(false)->t.rollio : ultima_ ? ultima_->t.rollio : misura(true) ? misura(true)->t.rollio : 2) * 3 / GR, a0 = (misura(true) ? misura(true)->t.rollio : 0) * 3 / GR;
  f_.piccolo.disegna(t, static_cast<int>(cx), y + 6, "IN CURVA A 1 g", CHIARO, Allinea::centro);
  t.linea(cx - 70, terra - 20, cx + 70, terra - 20, TENUE);
  for (const int sg : {-1, 1}) contorno(t, storto(cx + sg * 46, terra - 36, 13, 32, 0), TRATTO);
  const auto coda = [&](double q) {                // la coda vista da dietro, coricata sul centro di rollio
    std::vector<std::pair<double, double>> p;
    const double c = std::cos(q), s = std::sin(q);
    for (const auto& [i, j] : {std::pair{-47.0, -10.0}, {47.0, -10.0}, {50.0, -26.0}, {42.0, -36.0}, {29.0, -54.0}, {-29.0, -54.0}, {-42.0, -36.0}, {-50.0, -26.0}}) p.emplace_back(cx + i * c - j * s, terra - 20 + i * s + j * c);
    return p;
  };
  if (a0 > 0 && std::fabs(a - a0) > 0.004) contorno(t, coda(a0), TENUE, true);
  contorno(t, coda(a), TRATTO);
  t.disco(cx + std::sin(a) * 34, terra - 20 - std::cos(a) * 34, 3, id == "incrocio" ? ORO : TRATTO);
  for (size_t e = 0; e < 2; ++e) {                 // le barre, col loro spessore
    const double b = barra(regolata_, e) / 1000;
    const int by = static_cast<int>(terra) - 30 + static_cast<int>(e) * 7;
    if (b > 0.05) t.linea(cx - 40, by, cx + 40, by, oro(e ? "barra_post" : "barra_ant"), std::clamp(1 + static_cast<int>(b / 14), 1, 4)); else tratteggio(t, cx - 40, by, cx + 40, by, oro(e ? "barra_post" : "barra_ant"), 2, 4);
    f_.piccolo.disegna(t, static_cast<int>(cx) + (e ? 6 : -6), static_cast<int>(terra) + 6, b > 0.05 ? virgola(b, 1) : "staccata", oro(e ? "barra_post" : "barra_ant"), e ? Allinea::sinistra : Allinea::destra);
  }
  f_.piccolo.disegna(t, static_cast<int>(cx), static_cast<int>(terra) + 20, id == "incrocio" || regolata_.reg.incrocio != 0 ? "peso incrociato " + virgola(50 + regolata_.reg.incrocio * 100, 1) + "%" : "barre davanti e dietro, N/mm", id == "incrocio" ? ORO : SCRITTA, Allinea::centro);
}

void SchermoAssetto::tavola_ammortizzatori(Tela& t, int x, int y) {
  const std::string id = scelta() ? scelta()->id : "";
  double cima = 1;
  for (size_t e = 0; e < 2; ++e) for (const double v : {-0.8, 0.8}) cima = std::max({cima, std::fabs(forza_ammortizzatore(serie_, e, v)) * 1.25, std::fabs(forza_ammortizzatore(regolata_, e, v))});
  for (size_t e = 0; e < 2; ++e) {
    const int x0 = x + 22 + static_cast<int>(e) * 224, w = 200, y0 = y + 22, h = 112, cx = x0 + w / 2, cy = y0 + h / 2;
    f_.piccolo.disegna(t, x0, y + 7, e ? "DIETRO" : "DAVANTI", CHIARO);
    f_.piccolo.disegna(t, x0 + w, y + 7, virgola(cima / 1000, 1) + " kN", SCRITTA, Allinea::destra);
    t.linea(x0, cy, x0 + w, cy, TENUE); t.linea(cx, y0, cx, y0 + h, TENUE);
    const auto py = [&](const Scheda& s, double v) { return cy - forza_ammortizzatore(s, e, v) / cima * h / 2; };
    for (int i = 0; i < w; ++i) {
      const double v = (i - w / 2) / (w / 2.0) * 0.8, v1 = (i + 1 - w / 2) / (w / 2.0) * 0.8;
      if (i % 4 < 2) t.pixel(x0 + i, static_cast<int>(std::lround(py(serie_, v))), TENUE);
      const bool sale = v >= 0, q = id == std::string(sale ? "compressione" : "estensione") + (e ? "_post" : "_ant");
      t.linea(x0 + i, py(regolata_, v), x0 + i + 1, py(regolata_, v1), q ? ORO : TRATTO, q ? 2 : 1);
    }
    f_.piccolo.disegna(t, x0, y0 + h + 6, "la ruota scende", SCRITTA); f_.piccolo.disegna(t, x0 + w, y0 + h + 6, "la ruota sale", SCRITTA, Allinea::destra);
  }
}

void SchermoAssetto::tavola_cambio(Tela& t, int x, int y) {
  const std::string id = scelta() ? scelta()->id : "";
  // le marce a denti di sega: velocità in basso, giri in alto
  const int x0 = x + 14, w = 296, y0 = y + 22, h = 104;
  const auto vel = [](const Scheda& s, size_t i, double giri) { return giri * 2 * PI / 60 / (s.tra.marce[i] * s.tra.finale) * s.gom.raggio_post * 3.6; };
  const double cima = std::max(vel(serie_, serie_.tra.marce.size() - 1, serie_.mot.limitatore), vel(regolata_, regolata_.tra.marce.size() - 1, regolata_.mot.limitatore)) * 1.02, gmax = std::max(serie_.mot.limitatore, regolata_.mot.limitatore) * 1.05;
  const auto px = [&](double v) { return x0 + v / cima * w; };
  const auto py = [&](double g) { return y0 + h - g / gmax * h; };
  f_.piccolo.disegna(t, x0, y + 7, "GIRI E VELOCITÀ, MARCIA PER MARCIA", CHIARO);
  t.linea(x0, y0 + h, x0 + w, y0 + h, TENUE); t.linea(x0, y0, x0, y0 + h, TENUE);
  for (int v = 50; v < cima; v += 50) { t.linea(px(v), y0 + h, px(v), y0 + h + 3, TENUE); if (v % 100 == 0) f_.piccolo.disegna(t, static_cast<int>(px(v)), y0 + h + 7, std::to_string(v), SCRITTA, Allinea::centro); }
  for (const bool ora : {false, true}) {
    const Scheda& s = ora ? regolata_ : serie_;
    double da = 0;
    for (size_t i = 0; i < s.tra.marce.size(); ++i) {
      const double fino = vel(s, i, s.mot.limitatore), g0 = s.mot.limitatore * da / fino;
      const bool q = id == "finale" || id == "marcia_" + std::to_string(i + 1);
      if (ora) { t.linea(px(da), py(g0), px(fino), py(s.mot.limitatore), q ? ORO : TRATTO, q ? 2 : 1); if (i + 1 < s.tra.marce.size()) t.linea(px(fino), py(s.mot.limitatore), px(fino), py(s.mot.limitatore * fino / vel(s, i + 1, s.mot.limitatore)), TENUE); f_.piccolo.disegna(t, static_cast<int>(px((da + fino) / 2)) + 5, static_cast<int>(py((g0 + s.mot.limitatore) / 2)) + 3, std::to_string(i + 1), q ? ORO : TRATTO); }
      else if (serie_.tra.finale != regolata_.tra.finale || serie_.tra.marce != regolata_.tra.marce || serie_.mot.limitatore != regolata_.mot.limitatore) tratteggio(t, px(da), py(g0), px(fino), py(s.mot.limitatore), TENUE, 2, 3);
      da = fino;
    }
  }
  if (const auto* p = misura(false)) { const double v = px(p->m.velocita_massima); if (v < x0 + w) { tratteggio(t, v, y0, v, y0 + h, tinta(VERDE, 11), 3, 2); f_.piccolo.disegna(t, static_cast<int>(v) - 4, y0 + 2, std::to_string(static_cast<int>(std::lround(p->m.velocita_massima))), tinta(VERDE, 11), Allinea::destra); } }
  // i freni: quanto a ogni asse, e dove starebbe l'equilibrio
  const int fx = x + 330;
  f_.piccolo.disegna(t, fx, y + 7, "FRENI", CHIARO);
  const double giusto = regolata_.fre.ripartizione - freno_avanti(regolata_) / 100;
  const std::uint8_t c = id == "ripartizione" || id == "freni" ? ORO : TRATTO;
  t.rettangolo(fx, y + 26, 118, 9, tinta(BLU, 4));
  const int parte = static_cast<int>(118 * regolata_.fre.ripartizione);
  t.sfuma(fx, y + 26, parte, 9, c == ORO ? ARANCIO : VETRO, 11, 7);
  const int tacca = fx + static_cast<int>(118 * std::clamp(giusto, 0.0, 1.0));
  t.rettangolo(tacca, y + 22, 1, 17, tinta(VERDE, 13)); t.poligono({{tacca - 3.0, y + 20.0}, {tacca + 4.0, y + 20.0}, {tacca + 0.5, y + 24.0}}, tinta(VERDE, 13));
  f_.piccolo.disegna(t, fx, y + 42, "davanti " + std::to_string(static_cast<int>(std::lround(regolata_.fre.ripartizione * 100))) + "%", c);
  f_.piccolo.disegna(t, fx + 118, y + 42, std::to_string(static_cast<int>(std::lround(regolata_.fre.coppia_massima))) + " Nm", c, Allinea::destra);
  f_.piccolo.disegna(t, fx, y + 56, "la tacca: cedono insieme", tinta(VERDE, 11));
  // i differenziali
  f_.piccolo.disegna(t, fx, y + 78, "DIFFERENZIALI", CHIARO);
  int yy = y + 93;
  const auto diff = [&](const char* nome, double q, const char* voce) { f_.piccolo.disegna(t, fx, yy, nome, id == voce ? ORO : TRATTO); f_.piccolo.disegna(t, fx + 118, yy, q > 0.95 ? "bloccato" : q < 0.005 ? "libero" : std::to_string(static_cast<int>(std::lround(q * 100))) + "%", id == voce ? ORO : TRATTO, Allinea::destra); yy += 14; };
  if (regolata_.tra.integrale) { diff("davanti", regolata_.tra.blocco_ant, "blocco_ant"); diff("al centro", regolata_.tra.blocco_centro, "blocco_centro"); }
  diff("dietro", regolata_.tra.blocco_post, "blocco_post");
}

void SchermoAssetto::tavola_aria(Tela& t, int x, int y) {
  const std::string id = scelta() ? scelta()->id : "";
  // coppia e potenza
  const int x0 = x + 14, w = 190, y0 = y + 22, h = 104;
  const double gmax = std::max(serie_.mot.limitatore, regolata_.mot.limitatore);
  double cp = 0, pp = 0;
  for (double g = serie_.mot.minimo; g <= gmax; g += 50) for (const Scheda* s : {static_cast<const Scheda*>(&serie_), static_cast<const Scheda*>(&regolata_)}) { cp = std::max(cp, s->coppia_a(g)); pp = std::max(pp, s->coppia_a(g) * g); }
  f_.piccolo.disegna(t, x0, y + 7, std::to_string(static_cast<int>(std::lround(regolata_.potenza_massima() / 735.5))) + " CV", id == "turbo" ? ORO : tinta(ROSSO, 11));
  double massima = 0; for (const auto& q : regolata_.mot.coppia) massima = std::max(massima, q.second);
  f_.piccolo.disegna(t, x0 + w, y + 7, std::to_string(static_cast<int>(std::lround(massima))) + " Nm" + (serie_.mot.turbo ? ", " + virgola(regolata_.mot.pressione, 2) + " bar" : ""), id == "turbo" ? ORO : TRATTO, Allinea::destra);
  t.linea(x0, y0 + h, x0 + w, y0 + h, TENUE); t.linea(x0, y0, x0, y0 + h, TENUE);
  for (int g = 2000; g < gmax; g += 2000) { const int q = x0 + static_cast<int>(g / gmax * w); t.linea(q, y0 + h, q, y0 + h + 3, TENUE); f_.piccolo.disegna(t, q, y0 + h + 7, std::to_string(g / 1000), SCRITTA, Allinea::centro); }
  for (int i = 0; i < w; ++i) {
    const double g = (i + 0.5) / w * gmax, g1 = (i + 1.5) / w * gmax;
    if (g < serie_.mot.minimo) continue;
    if (i % 4 < 2) { t.pixel(x0 + i, y0 + h - static_cast<int>(serie_.coppia_a(g) / cp * h * 0.96), TENUE); t.pixel(x0 + i, y0 + h - static_cast<int>(serie_.coppia_a(g) * g / pp * h * 0.96), tinta(ROSSO, 5)); }
    if (g1 > regolata_.mot.limitatore) continue;
    t.linea(x0 + i, y0 + h - regolata_.coppia_a(g) / cp * h * 0.96, x0 + i + 1, y0 + h - regolata_.coppia_a(g1) / cp * h * 0.96, TRATTO);
    t.linea(x0 + i, y0 + h - regolata_.coppia_a(g) * g / pp * h * 0.96, x0 + i + 1, y0 + h - regolata_.coppia_a(g1) * g1 / pp * h * 0.96, tinta(ROSSO, 11));
  }
  // il peso dell'aria a duecento all'ora, e la benzina dove sta
  const double L = serie_.dim.lunghezza, k = 216 / L, terra = y + 108, ax = x + 230;
  f_.piccolo.disegna(t, x + 338, y + 7, "L'ARIA A 200 km/h", CHIARO, Allinea::centro);
  t.linea(ax - 6, terra, ax + 222, terra, TENUE);
  for (size_t i = 0; i + 1 < fianco_.size(); ++i) { const auto &a = fianco_[i], &b = fianco_[i + 1]; t.linea(ax + a.s * k, terra - a.alto * k, ax + b.s * k, terra - b.alto * k, TRATTO); t.linea(ax + a.s * k, terra - a.fondo * k, ax + b.s * k, terra - b.fondo * k, TRATTO); }
  for (size_t e = 0; e < 2; ++e) {
    const double s = serie_.rob.muso + (e ? serie_.dim.passo : 0), R = (e ? serie_.gom.raggio_post : serie_.gom.raggio_ant) * k, wx = ax + s * k;
    t.disco(wx, terra - R, R, CARTA); cerchio(t, wx, terra - R, R, TRATTO);
    const double kg = carico(regolata_, e ? regolata_.aero.cz_post : regolata_.aero.cz_ant), kg0 = carico(serie_, e ? serie_.aero.cz_post : serie_.aero.cz_ant), lungo = std::clamp(8 + std::fabs(kg) / 11, 9.0, 36.0);
    const std::uint8_t c = id == (e ? "ala_post" : "ala_ant") ? ORO : kg >= 0 ? tinta(VERDE, 11) : tinta(ROSSO, 11);
    const double punta = kg >= 0 ? y + 62 : y + 62 - lungo, coda = kg >= 0 ? y + 62 - lungo : y + 62, dy = kg >= 0 ? -6 : 6;
    t.linea(wx, coda, wx, punta, c, 2); t.poligono({{wx - 4, punta + dy}, {wx + 5, punta + dy}, {wx + 0.5, punta}}, c);
    f_.piccolo.disegna(t, static_cast<int>(wx), static_cast<int>(terra) + 6, segnato(kg, 0) + " kg", c, Allinea::centro);
    if (std::fabs(kg - kg0) > 0.7) f_.piccolo.disegna(t, static_cast<int>(wx), static_cast<int>(terra) + 20, "erano " + segnato(kg0, 0), SCRITTA, Allinea::centro);
  }
  const auto& d = serie_.rob.parti[n_di(Pezzo::serbatoio)].dove;
  if (!d.empty()) {
    const double sx = ax + d.front().z * k, sy = terra - d.front().y * k, pieno = regolata_.rob.partenza;
    const std::uint8_t c = id == "benzina" ? ORO : TENUE;
    t.rettangolo(static_cast<int>(sx) - 13, static_cast<int>(sy) - 8, 26, 16, CARTA);
    t.rettangolo(static_cast<int>(sx) - 13, static_cast<int>(sy) + 8 - static_cast<int>(16 * pieno), 26, static_cast<int>(16 * pieno), tinta(ARANCIO, id == "benzina" ? 9 : 5));
    t.cornice(static_cast<int>(sx) - 13, static_cast<int>(sy) - 8, 26, 16, c);
  }
  f_.piccolo.disegna(t, x + 338, y + 143, "resistenza " + virgola(0.5 * 1.2 * regolata_.aero.area * regolata_.aero.cx * std::pow(200 / 3.6, 2) / GRAVITA, 0) + " kg     " + virgola(regolata_.massa.totale, 0) + " kg in tutto", CHIARO, Allinea::centro);
}

void SchermoAssetto::tavola_sua(Tela& t, int x, int y, int w) {
  const Voce* v = scelta();
  if (!v) { f_.medio.disegna(t, x + w / 2, y + 70, "niente che le altre non abbiano", SCRITTA, Allinea::centro); return; }
  const int n = static_cast<int>(v->posizioni.size()), ora = ora_.di(v->id), largo = (w - 24) / n;
  f_.piccolo.disegna(t, x + 14, y + 8, maiuscole(v->nome), CHIARO);
  // una colonna per posizione, con ciò che cambia; un selettore le unisce
  t.linea(x + 14 + largo / 2, y + 34, x + 14 + largo * (n - 1) + largo / 2, y + 34, TENUE, 2);
  for (int i = 0; i < n; ++i) {
    const int cx = x + 12 + i * largo + largo / 2;
    const bool q = i == ora;
    t.disco(cx, y + 34, q ? 8 : 5, q ? ORO : TENUE); t.disco(cx, y + 34, q ? 4 : 3, CARTA);
    a_capo(t, f_.piccolo, cx - f_.piccolo.misura(v->posizioni[static_cast<size_t>(i)]) / 2, y + 48, v->posizioni[static_cast<size_t>(i)], largo + 40, q ? ORO : TRATTO, 12);
    const auto e = effetti_di(serie_, v->id, i);
    int yy = y + 66;
    if (e.empty()) f_.piccolo.disegna(t, cx, yy, "di serie", SCRITTA, Allinea::centro);
    for (const auto& s : e) { if (yy > y + 146) break; yy = a_capo(t, f_.piccolo, x + 16 + i * largo, yy, s, largo - 6, q ? BIANCO : SCRITTA, 11) + 1; }
  }
}

void SchermoAssetto::disegna_foglio(Tela& t, const Scritte& sc) {
  for (int y = 0; y < 494; ++y) for (int x = 0; x < LARGO; ++x) { auto& c = t.riga(y)[x]; c = tono(static_cast<Rampa>(c >> 4), static_cast<float>(c & 15) * 0.35f, x, y); }
  // che cosa cambia un assetto, voce per voce
  const auto dettagli = [&](const Assetto& a, const Assetto& prima, int x, int y, int fondo) {
    int xx = x, yy = y, k = 0;
    for (const auto& v : voci_) {
      const int n = a.di(v.id), p = prima.di(v.id);
      if (n == p) continue;
      if (yy + 12 > fondo) { if (++k > 1) break; xx += 232; yy = y; }
      f_.piccolo.disegna(t, xx, yy, v.nome, CHIARO); f_.piccolo.disegna(t, xx + 218, yy, valore(serie_, v, n), n == 0 ? SPENTO : ORO, Allinea::destra);
      yy += 13;
    }
    if (yy == y && xx == x) f_.piccolo.disegna(t, x, y, "non cambierebbe niente", SPENTO);
  };
  if (foglio_ == Foglio::azioni) {
    const auto a = azioni();
    lastra(t, 290, 96, 380, 300);
    f_.titolo.disegna(t, 480, 104, "OFFICINA", ORO, Allinea::centro, NERO);
    for (size_t i = 0; i < a.size(); ++i) { const int y = 132 + static_cast<int>(i) * 28; const bool q = static_cast<int>(i) == voce_; if (q) t.rettangolo(300, y, 360, 26, tinta(ARANCIO, 5)); f_.medio.disegna(t, 480, y + 8, a[i].first, q ? BIANCO : CHIARO, Allinea::centro, NERO); }
    return;
  }
  if (foglio_ == Foglio::pronti || foglio_ == Foglio::consigli) {
    const bool pronti = foglio_ == Foglio::pronti;
    lastra(t, FX, FY, FW, FH);
    f_.titolo.disegna(t, FX + 16, FY + 8, pronti ? "ASSETTI PRONTI" : "IL CAPOMECCANICO", ORO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, FX + FW - 14, FY + 14, pronti ? serie_.nome : "\"Dimmi che cosa non va, ci penso io.\"", CHIARO, Allinea::destra);
    t.rettangolo(FX + FL + 18, FY + 40, 1, FH - 54, tinta(GRIGIO, 5));
    const int dx = FX + FL + 34, dw = FW - FL - 50;
    if (pronti) {
      const int n = static_cast<int>(elenco_.size()), vis = 13, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
      for (int i = 0; i < vis && da + i < n; ++i) {
        const auto& q = elenco_[static_cast<size_t>(da + i)];
        const int y = FY + 40 + i * 26;
        const bool su = da + i == voce_;
        if (su) t.rettangolo(FX + 8, y, FL, 24, tinta(ARANCIO, 5));
        f_.medio.disegna(t, FX + 18, y + 7, q.nome, su ? BIANCO : q.a == ora_ ? ORO : CHIARO, Allinea::sinistra, NERO);
        f_.piccolo.disegna(t, FX + FL, y + 9, q.di == Assetti::Di::casa ? "della casa" : q.di == Assetti::Di::mio ? "tuo" : "di un primato", su ? CHIARO : q.di == Assetti::Di::casa ? SPENTO : tinta(VERDE, 11), Allinea::destra);
      }
      if (voce_ >= n) return;
      const auto& q = elenco_[static_cast<size_t>(voce_)];
      f_.grande.disegna(t, dx, FY + 42, q.nome, BIANCO, Allinea::sinistra, NERO);
      const int y = a_capo(t, f_.medio, dx, FY + 68, q.nota.empty() ? "Senza note." : q.nota, dw, CHIARO, 16) + 10;
      dettagli(q.a, {}, dx, y, FY + FH - 142);
      disegna_misure(t, dx - 8, FY + FH - 130, dw + 14, 122, mira_, chiave_mira_, nullptr);
    } else {
      const auto& c = consigli();
      for (size_t i = 0; i < c.size(); ++i) { const int y = FY + 40 + static_cast<int>(i) * 30; const bool su = static_cast<int>(i) == voce_; if (su) t.rettangolo(FX + 8, y, FL, 28, tinta(ARANCIO, 5)); f_.medio.disegna(t, FX + 18, y + 9, c[i].sintomo, su ? BIANCO : CHIARO, Allinea::sinistra, NERO); }
      const auto& q = c[static_cast<size_t>(std::min(voce_, static_cast<int>(c.size()) - 1))];
      f_.grande.disegna(t, dx, FY + 42, q.sintomo, BIANCO, Allinea::sinistra, NERO);
      const int y = a_capo(t, f_.medio, dx, FY + 68, q.perche, dw, CHIARO, 16) + 14;
      f_.piccolo.disegna(t, dx, y, "ECCO CHE COSA FAREI", ORO);
      dettagli(ascolta(serie_, ora_, q), ora_, dx, y + 18, FY + FH - 184);
      disegna_misure(t, dx - 8, FY + FH - 130, dw + 14, 122, mira_, chiave_mira_, nullptr);
      a_capo(t, f_.piccolo, dx, FY + FH - 160, "Ogni volta che lo dici fa un altro passo, piccolo, nella stessa direzione. Poi si prova in pista.", dw, SPENTO, 13);
    }
    return;
  }
  lastra(t, 196, 150, 568, 240);
  if (foglio_ == Foglio::scrivi) {
    f_.grande.disegna(t, 216, 180, domanda_, ORO, Allinea::sinistra, NERO);
    t.rettangolo(216, 214, 528, 40, NERO); t.cornice(216, 214, 528, 40, tinta(GRIGIO, 6));
    if (intatto_) t.rettangolo(228, 224, f_.grande.misura(testo_) + 4, 20, tinta(BLU, 6));
    f_.grande.disegna(t, 230, 227, testo_ + (std::fmod(tempo_, 0.9) < 0.5 ? "_" : ""), BIANCO);
    f_.piccolo.disegna(t, 216, 266, sc.pad ? "su e giù cambiano la lettera, destra ne aggiunge una, sinistra la toglie" : "si scrive con la tastiera", SPENTO);
  } else {
    a_capo(t, f_.medio, 222, 190, domanda_, 520, BIANCO, 18);
    for (size_t i = 0; i < risposte_.size(); ++i) { const int y = 280 + static_cast<int>(i) * 30; const bool q = static_cast<int>(i) == voce_; if (q) t.rettangolo(206, y, 548, 28, tinta(ARANCIO, 5)); f_.medio.disegna(t, 222, y + 9, risposte_[i].first, q ? BIANCO : CHIARO); }
  }
}
