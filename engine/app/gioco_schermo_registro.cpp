#include "gioco_schermo_registro.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <set>

#include "cornici.hpp"
#include "grafica/regia.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
constexpr const char* TITOLI[] = {"Obiettivi", "Corse", "Statistiche", "Taccuino"};
constexpr const char* QUALI[] = {"tutte", "arrivate", "primati", "duelli"};
constexpr const char* CANALI[] = {"velocità", "giri", "pedali", "accelerazione", "quota"};
constexpr const char* STAT[] = {"Carriera", "Acrobazie", "Al volante", "Officina e danni", "Le auto", "Le piste", "I rivali", "I record", "Ora e tempo", "Campionati"};
constexpr int QUANTE_STAT = 10, SA = 29;
constexpr int GX = 206, GY = 66, GP = 57, GCOL = 8, GRIGHE = 7;                 // la griglia delle icone
constexpr int CX = 24, CY = 62, CW = 330, CA = 34, CRIGHE = 12;                 // l'elenco delle corse
constexpr int TX = 366, TY = 294, TW = 570, TH = 186;                           // la telemetria
constexpr int SX = 24, SW = 176, DX = 212, DW = 724;                            // le statistiche

std::string taglia(const Carattere& f, std::string s, int largo) {
  s = Testi::di(s);
  if (f.misura(s) <= largo) return s;
  while (!s.empty() && f.misura(s + "...") > largo) { while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); }
  return s + "...";
}
std::string giorno(const std::string& d) { return d.size() >= 10 ? d.substr(8, 2) + "/" + d.substr(5, 2) + "/" + d.substr(0, 4) + (d.size() >= 16 ? " " + d.substr(11, 5) : "") : d; }
std::string migliaia(double v) { std::string s = std::to_string(static_cast<long long>(std::floor(v + 1e-9))); if (s.size() > 4) for (size_t i = s.size(); i > 3;) { i -= 3; if (i > 0) s.insert(i, "."); } return s; }
std::string misura(double v, const std::string& u, int cifre = 0) { return (cifre && v < 1000 ? virgola(v, cifre) : migliaia(v)) + (u.empty() ? "" : " " + u); }
std::string durata(double s) { char b[40]; const auto m = static_cast<long long>(s / 60); if (m >= 60) std::snprintf(b, sizeof b, "%lld h %02lld min", m / 60, m % 60); else if (m >= 1) std::snprintf(b, sizeof b, "%lld min %02d s", m, static_cast<int>(s) % 60); else std::snprintf(b, sizeof b, "%d s", static_cast<int>(s)); return b; }
bool sopra(const Puntatore& m, int x, int y, int w, int h) { return m.x >= x && m.x < x + w && m.y >= y && m.y < y + h; }
int da_riga(size_t i, size_t n, int righe) { return std::clamp(static_cast<int>(i) - righe / 2, 0, std::max(0, static_cast<int>(n) - righe)); }
void barra(Tela& t, int x, int y, int w, int h, double q, std::uint8_t c) { t.rettangolo(x, y, w, h, NERO); t.rettangolo(x + 1, y + 1, w - 2, h - 2, tinta(GRIGIO, 3)); if (const int k = static_cast<int>((w - 2) * std::clamp(q, 0.0, 1.0) + 0.5)) { t.rettangolo(x + 1, y + 1, k, h - 2, c); t.rettangolo(x + 1, y + 1, k, 1, static_cast<std::uint8_t>(c + 2)); } }
}  // namespace

void SchermoRegistro::nomi(const std::vector<Scheda>& a, const std::vector<Stile>& p, const std::vector<Archivio::Voce>& piste) {
  auto_.clear(); piloti_.clear(); piste_.clear();
  for (const auto& s : a) auto_.emplace_back(s.id, s.breve);
  for (const auto& s : p) piloti_.emplace_back(s.id, s.nome);
  for (const auto& s : piste) piste_.emplace_back(s.chiave, s.titolo);
}
void SchermoRegistro::apri() {
  raduna(); filtra(); letta_.clear();
  std::map<std::string, double> s, g;
  for (const auto& r : r_.corse()) { if (r.num("volo_metri") > 0) { double& v = s[r.testo("nome")]; v = std::max(v, r.num("volo_metri")); } g[r.testo("quando").substr(0, 10)] += r.num("metri") / 1000; }
  salti_.assign(s.begin(), s.end()); std::stable_sort(salti_.begin(), salti_.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
  if (salti_.size() > 8) salti_.resize(8);
  giorni_.assign(g.begin(), g.end()); if (giorni_.size() > 30) giorni_.erase(giorni_.begin(), giorni_.end() - 30);
}
void SchermoRegistro::pagina(int p) { pagina_ = (p + PAGINE) % PAGINE; scorre_ = 0; }
std::string SchermoRegistro::tasto(Fonte pad, const char* k, const Scritte& sc) const { return sc.pad && banco_.profilo() ? comandi::scritta(pad, banco_.profilo()->famiglia) : k; }
std::string SchermoRegistro::scelto() const { if (gruppo_ >= g_.size() || casella_ >= g_[gruppo_].c.size()) return ""; const auto& q = g_[gruppo_].c[casella_]; return q.o->id(q.i); }

// ---- obiettivi -----------------------------------------------------------------------------------------------------
void SchermoRegistro::raduna() {
  g_.clear();
  const auto& ob = r_.obiettivi();
  Gruppo ultimi{"Gli ultimi", "", {}, 0};          // i più freschi in cima: è ciò che si viene a vedere
  std::vector<std::pair<std::string, Casella>> v;
  for (const auto& c : ob.categorie()) {
    Gruppo g{c.titolo, c.chiave, {}, 0};
    for (const auto& o : ob.tutti()) if (o.categoria == c.chiave) for (size_t i = 0; i < o.quanti(); ++i) {
      g.c.push_back({&o, i});
      if (const auto* p = r_.preso(o.id(i))) { ++g.presi; v.push_back({p->quando, {&o, i}}); }
    }
    if (!g.c.empty()) g_.push_back(std::move(g));
  }
  std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  for (size_t i = 0; i < v.size() && i < 56; ++i) ultimi.c.push_back(v[i].second);
  ultimi.presi = v.size();
  if (!ultimi.c.empty()) g_.insert(g_.begin(), std::move(ultimi));
  gruppo_ = std::min(gruppo_, g_.empty() ? 0 : g_.size() - 1);
  casella_ = g_.empty() || g_[gruppo_].c.empty() ? 0 : std::min(casella_, g_[gruppo_].c.size() - 1);
}
double SchermoRegistro::quanto(const Obiettivo& o, size_t i) const {
  if (r_.preso(o.id(i))) return 1;
  if (!o.serie) return 0;
  const double v = c(o.conta);
  return v <= 0 ? 0 : std::clamp(o.sotto ? o.gradi[i] / v : v / o.gradi[i], 0.0, 0.99);
}

void SchermoRegistro::passo_obiettivi(const Tasti& t) {
  if (g_.empty()) return;
  const auto n = static_cast<int>(g_.size());
  const auto cambia = [&](int d) { gruppo_ = static_cast<size_t>((static_cast<int>(gruppo_) + d + n) % n); casella_ = 0; };
  const int m = static_cast<int>(g_[gruppo_].c.size());
  if (!nella_griglia_) {
    if (t.su) cambia(-1);
    if (t.giu) cambia(1);
    if (t.destra || t.conferma) nella_griglia_ = true;
  } else {
    int k = static_cast<int>(casella_);
    if (t.sinistra) { if (k % GCOL == 0) nella_griglia_ = false; else --k; }
    if (t.destra && k % GCOL < GCOL - 1 && k + 1 < m) ++k;
    if (t.su && k >= GCOL) k -= GCOL;
    if (t.giu) { if (k + GCOL < m) k += GCOL; else if (k / GCOL < (m - 1) / GCOL) k = m - 1; }
    casella_ = static_cast<size_t>(k);
  }
  if (t.mouse.premuto) {
    const int da = da_riga(gruppo_, g_.size(), 13);
    for (int i = 0; i < 13 && da + i < n; ++i) if (sopra(t.mouse, CX, GY + i * 32, 172, 30)) { gruppo_ = static_cast<size_t>(da + i); casella_ = 0; nella_griglia_ = false; return; }
    const int prima = da_riga(casella_ / GCOL, static_cast<size_t>((m + GCOL - 1) / GCOL), GRIGHE) * GCOL;
    for (int i = 0; i < GCOL * GRIGHE && prima + i < m; ++i) if (sopra(t.mouse, GX + i % GCOL * GP, GY + i / GCOL * GP, GP, GP)) { casella_ = static_cast<size_t>(prima + i); nella_griglia_ = true; }
  }
  if (t.mouse.rotella) { const int k = static_cast<int>(casella_) - t.mouse.rotella * GCOL; if (k >= 0 && k < m) casella_ = static_cast<size_t>(k); }
}

void SchermoRegistro::disegna_obiettivi(Tela& t) {
  const auto& ob = r_.obiettivi();
  const int n = static_cast<int>(g_.size()), da = da_riga(gruppo_, g_.size(), 13);
  lastra(t, CX, CY, 172, 424);
  for (int i = 0; i < 13 && da + i < n; ++i) {
    const auto& g = g_[static_cast<size_t>(da + i)];
    const bool q = static_cast<size_t>(da + i) == gruppo_;
    const int y = GY + i * 32;
    if (q) t.rettangolo(CX + 6, y, 160, 30, tinta(ARANCIO, nella_griglia_ ? 3 : 5));
    f_.medio.disegna(t, CX + 14, y + 4, taglia(f_.medio, g.titolo, 146), q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    if (g.chiave.empty()) { f_.piccolo.disegna(t, CX + 14, y + 19, "presi " + std::to_string(g.presi), q ? CHIARO : SPENTO); continue; }
    barra(t, CX + 14, y + 20, 90, 6, static_cast<double>(g.presi) / static_cast<double>(g.c.size()), g.presi == g.c.size() ? tinta(ARANCIO, 12) : tinta(VERDE, 10));
    f_.piccolo.disegna(t, CX + 158, y + 19, std::to_string(g.presi) + "/" + std::to_string(g.c.size()), q ? CHIARO : SPENTO, Allinea::destra);
  }
  if (g_.empty()) return;
  const auto& v = g_[gruppo_].c;
  const int m = static_cast<int>(v.size()), prima = da_riga(casella_ / GCOL, static_cast<size_t>((m + GCOL - 1) / GCOL), GRIGHE) * GCOL;
  lastra(t, GX - 6, CY, GP * GCOL + 12, 424);
  int nuove = 0;                                   // disegnarne una costa qualche millisecondo: poche per quadro, e l'elenco si riempie sotto gli occhi
  for (int i = 0; i < GCOL * GRIGHE && prima + i < m; ++i) {
    const auto& [o, k] = v[static_cast<size_t>(prima + i)];
    const int x = GX + i % GCOL * GP + 4, y = GY + i / GCOL * GP + 4;
    const bool q = static_cast<size_t>(prima + i) == casella_;
    if (q) { const std::uint8_t col = nella_griglia_ ? tinta(ARANCIO, std::fmod(tempo_, 0.8) < 0.4 ? 13 : 9) : tinta(GRIGIO, 7); t.rettangolo(x - 4, y - 4, 56, 56, tinta(GRIGIO, 1)); t.cornice(x - 4, y - 4, 56, 56, col); t.cornice(x - 3, y - 3, 54, 54, col); }
    const Medaglia md = medaglia_di(ob, *o, k);
    if (!ic_.pronta(o->icone[k], md) && ++nuove > 2) { t.cornice(x + 12, y + 12, 24, 24, tinta(GRIGIO, 4)); continue; }
    Icone::disegna(t, x, y, ic_.icona(o->icone[k], md), quanto(*o, k));
  }
  if (casella_ >= v.size()) return;
  // quello scelto, in grande
  const auto& [o, k] = v[casella_];
  const int x = GX + GP * GCOL + 14, w = LARGO - 24 - x, g = o->metallo(k), cx = x + w / 2;
  lastra(t, x, CY, w, 424);
  const auto* p = r_.preso(o->id(k));
  Icone::disegna(t, cx - 48, CY + 12, ic_.icona(o->icone[k], medaglia_di(ob, *o, k), 96), quanto(*o, k));
  int y = CY + 118;
  y = [&] { const std::string s = Testi::di(o->nomi[k]); if (f_.grande.misura(s) <= w - 20) { f_.grande.disegna(t, cx, y, s, tinta_metallo(g), Allinea::centro, NERO); return y + 22; } return a_capo(t, f_.medio, x + 14, y, s, w - 28, tinta_metallo(g), 17) + 4; }();
  f_.piccolo.disegna(t, cx, y, nome_metallo(g), SPENTO, Allinea::centro);
  y = a_capo(t, f_.medio, x + 14, y + 18, o->descrizione(k), w - 28, BIANCO, 17) + 8;
  if (o->serie) {
    const double ora = c(o->conta);
    const std::string u = o->unita.empty() ? "" : " " + Testi::di(o->unita);
    f_.piccolo.disegna(t, x + 14, y, o->sotto ? "il migliore" : "adesso", SPENTO);
    f_.medio.disegna(t, x + w - 14, y - 2, ora > 0 ? o->numero(ora) + u : "ancora niente", ora > 0 ? BIANCO : SPENTO, Allinea::destra);
    y += 16;
    barra(t, x + 14, y, w - 28, 10, quanto(*o, k), p ? tinta_metallo(g) : tinta(VERDE, 10));
    y += 18;
    for (size_t j = 0; j < 4; ++j) {               // i quattro gradi della serie
      const bool fatto = r_.preso(o->id(j)) != nullptr;
      t.disco(x + 20, y + 5, 4.2, NERO); t.disco(x + 20, y + 5, 3.2, fatto ? tinta_metallo(static_cast<int>(j)) : tinta(GRIGIO, 4));
      f_.piccolo.disegna(t, x + 32, y, taglia(f_.piccolo, o->nomi[j], w - 110), j == k ? BIANCO : fatto ? CHIARO : SPENTO);
      f_.piccolo.disegna(t, x + w - 14, y, o->numero(o->gradi[j]), fatto ? CHIARO : SPENTO, Allinea::destra);
      y += 15;
    }
    y += 6;
  }
  if (p) {
    f_.piccolo.disegna(t, x + 14, y, "raggiunto il " + giorno(p->quando), tinta(VERDE, 12)); y += 14;
    if (!p->pista.empty()) f_.piccolo.disegna(t, x + 14, y, taglia(f_.piccolo, p->pista + (p->auto_.empty() ? "" : ", " + p->auto_), w - 28), CHIARO);
  } else if (!o->origine.empty()) f_.piccolo.disegna(t, x + 14, y, "da una mod", tinta(VERDE, 11));
}

// ---- corse ---------------------------------------------------------------------------------------------------------
void SchermoRegistro::filtra() {
  righe_.clear();
  const auto& v = r_.corse();
  for (size_t i = v.size(); i-- > 0;) {
    const auto& q = v[i];
    if (quali_ == 0 || (quali_ == 1 && q.arrivata()) || (quali_ == 2 && q.num("primato") > 0) || (quali_ == 3 && q.num("duello") > 0)) righe_.push_back(i);
  }
  i_ = 0; fermo_ = 0;
}
void SchermoRegistro::scegli_corsa() {
  const Referto* r = corsa();
  const std::string q = r ? r->testo("telemetria") + "|" + r->testo("quando") : "";
  if (q == letta_ || fermo_ < 0.15) return;        // chi scorre in fretta non aspetta il disco
  letta_ = q; mia_ = {}; sua_ = {}; cursore_ = 0;
  if (!r) return;
  mia_ = r_.telemetria(*r);
  if (!r->testo("pista").empty()) sua_ = r_.migliore(Registro::strada(*r), r->testo("auto"));
}

void SchermoRegistro::passo_corse(const Tasti& t, double dt) {
  fermo_ += dt;
  const int n = static_cast<int>(righe_.size());
  const auto muovi = [&](int d) { if (n) { i_ = static_cast<size_t>(std::clamp(static_cast<int>(i_) + d, 0, n - 1)); fermo_ = 0; } };
  if (t.su) muovi(-1);
  if (t.giu) muovi(1);
  if (t.battuto("PageUp")) muovi(-CRIGHE);
  if (t.battuto("PageDown")) muovi(CRIGHE);
  if (t.mouse.rotella) muovi(-t.mouse.rotella);
  if (t.battuto("F") || t.colpo(Fonte::nord)) { quali_ = (quali_ + 1) % 4; filtra(); }
  if (t.battuto("V") || t.colpo(Fonte::ovest)) canale_ = (canale_ + 1) % 5;
  const double lunga = mia_.p.empty() ? 0 : static_cast<double>(mia_.p.back().metri);
  if (lunga > 0) {
    if (t.sinistra) cursore_ = std::max(0.0, cursore_ - lunga / 60);
    if (t.destra) cursore_ = std::min(lunga, cursore_ + lunga / 60);
    if (sopra(t.mouse, TX + 40, TY + 24, TW - 52, TH - 50) && (t.mouse.mosso || t.mouse.tenuto)) cursore_ = lunga * (t.mouse.x - TX - 40) / (TW - 52);
  }
  if (t.mouse.premuto) {
    const int da = da_riga(i_, righe_.size(), CRIGHE);
    for (int i = 0; i < CRIGHE && da + i < n; ++i) if (sopra(t.mouse, CX, CY + 6 + i * CA, CW, CA)) { i_ = static_cast<size_t>(da + i); fermo_ = 0; break; }
    for (int k = 0; k < 5; ++k) if (sopra(t.mouse, TX + 12 + k * 92, TY + 4, 90, 18)) canale_ = k;
  }
  scegli_corsa();
}

void SchermoRegistro::disegna_corse(Tela& t, const Scritte& sc) {
  const int n = static_cast<int>(righe_.size()), da = da_riga(i_, righe_.size(), CRIGHE);
  lastra(t, CX, CY, CW, CRIGHE * CA + 10);
  for (int i = 0; i < CRIGHE && da + i < n; ++i) {
    const Referto& r = r_.corse()[righe_[static_cast<size_t>(da + i)]];
    const bool q = static_cast<size_t>(da + i) == i_;
    const int y = CY + 6 + i * CA;
    if (q) t.rettangolo(CX + 6, y, CW - 12, CA - 2, tinta(ARANCIO, 5));
    const std::uint8_t segno = r.num("vinta") > 0 ? tinta(VERDE, 11) : r.num("persa") > 0 ? tinta(ROSSO, 10) : r.num("primato") > 0 ? ORO : r.arrivata() ? tinta(GRIGIO, 9) : tinta(GRIGIO, 4);
    t.rettangolo(CX + 9, y + 3, 4, CA - 8, segno);
    f_.medio.disegna(t, CX + 20, y + 4, taglia(f_.medio, r.testo("titolo"), 190), q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, CX + 20, y + 20, taglia(f_.piccolo, r.testo("nome") + (r.testo("rivale").empty() ? "" : ", contro " + r.testo("rivale")), 200), q ? CHIARO : SPENTO);
    f_.medio.disegna(t, CX + CW - 12, y + 4, r.arrivata() ? tempo_testo(r.num("tempo")) : std::to_string(static_cast<int>(r.num("percorso"))) + "%", r.num("primato") > 0 ? (q ? BIANCO : ORO) : r.arrivata() ? BIANCO : q ? CHIARO : SPENTO, Allinea::destra, NERO);
    f_.piccolo.disegna(t, CX + CW - 12, y + 20, giorno(r.testo("quando")).substr(0, 10), q ? CHIARO : SPENTO, Allinea::destra);
  }
  if (!n) a_capo(t, f_.medio, CX + 20, CY + 20, quali_ ? "Di queste ancora non ce ne sono." : "Qui finisce ogni corsa, anche quelle lasciate a metà: il tempo, i salti, i guasti e la telemetria metro per metro.", CW - 40, CHIARO, 18);
  f_.medio.disegna(t, LARGO - 32, 28, (n == 1 ? std::string("1 corsa") : std::to_string(n) + " corse"), CHIARO, Allinea::destra);
  f_.piccolo.disegna(t, LARGO - 32, 46, tasto(Fonte::nord, "F", sc) + ": " + QUALI[quali_], ORO, Allinea::destra);

  lastra(t, TX, CY, TW, TY - CY - 6);
  const Referto* r = corsa();
  if (r) {
    f_.grande.disegna(t, TX + 16, CY + 10, taglia(f_.grande, r->testo("titolo"), 330), ORO, Allinea::sinistra, NERO);
    f_.grande.disegna(t, TX + TW - 16, CY + 10, r->arrivata() ? tempo_testo(r->num("tempo")) : "lasciata: " + std::to_string(static_cast<int>(r->num("percorso"))) + "%", BIANCO, Allinea::destra, NERO);
    std::string sotto = r->testo("nome") + ", " + (r->testo("assetto").empty() ? "di serie" : r->testo("assetto"));
    { Meteo m; if (leggi(r->testo("cielo"), m.che) && m.che != Meteo::Che::sereno) sotto += std::string(", ") + Testi::di(nome(m.che)); if (leggi(r->testo("luce"), m.ora) && m.ora != Meteo::Ora::solita) sotto += std::string(", ") + Testi::di(nome(m.ora)); }
    f_.piccolo.disegna(t, TX + 16, CY + 33, sotto, CHIARO);
    f_.piccolo.disegna(t, TX + TW - 16, CY + 33, giorno(r->testo("quando")), SPENTO, Allinea::destra);
    if (!r->testo("rivale").empty()) {
      const double d = r->num("distacco");
      f_.piccolo.disegna(t, TX + TW / 2, CY + 33, "contro " + r->testo("rivale") + (r->num("vinta") > 0 ? ": vinta" : r->num("persa") > 0 ? ": persa" : r->num("pari") > 0 ? ": pari" : ": sospesa"), r->num("vinta") > 0 ? tinta(VERDE, 12) : r->num("persa") > 0 ? tinta(ROSSO, 12) : CHIARO, Allinea::centro);
      if (d != 0) f_.piccolo.disegna(t, TX + TW / 2, CY + 46, "distacco " + virgola(std::fabs(d), 2) + " s", SPENTO, Allinea::centro);
    }
    int k = 0;
    const auto voce = [&](const char* nome, const std::string& v) { const int x = TX + 16 + k % 3 * 184, y = CY + 60 + k / 3 * 15; f_.piccolo.disegna(t, x, y, nome, SPENTO); f_.piccolo.disegna(t, x + 168, y, v, BIANCO, Allinea::destra); ++k; };
    const auto N = [&](const char* q) { return r->num(q); };
    voce("strada", misura(N("metri") / 1000, "km", 2)); voce("media", misura(N("vmedia"), "km/h")); voce("massima", misura(N("vmax"), "km/h"));
    voce("rimesse", misura(N("rimesse"), "")); voce("penalità", misura(N("penalita"), "s")); voce("officina", misura(N("officina"), "s", 1));
    voce("in curva", virgola(N("g_curva"), 2) + " g"); voce("in frenata", virgola(N("g_frenata"), 2) + " g"); voce("0-100", N("cento") > 0 ? virgola(N("cento"), 1) + " s" : "-");
    voce("salti", misura(N("salti"), "")); voce("volo più lungo", virgola(N("volo"), 1) + " s"); voce("più lontano", misura(N("volo_metri"), "m"));
    voce("giri della morte", misura(N("giri_morte"), "")); voce("avvitamenti", misura(N("viti"), "")); voce("a testa in giù", virgola(N("testa"), 1) + " s");
    voce("di traverso", virgola(N("deriva_tot"), 1) + " s"); voce("su due ruote", virgola(N("due_ruote_tot"), 1) + " s"); voce("testacoda", misura(N("testacoda"), ""));
    voce("cambi marcia", misura(N("cambi"), "")); voce("gas a fondo", N("guida") > 0 ? misura(N("gas_pieno") / N("guida") * 100, "%") : "-"); voce("carburante", virgola(N("litri"), 1) + " l");
    voce("freni", misura(N("freni_max"), "gradi")); voce("gomme", misura(N("gomme_max"), "gradi")); voce("acqua", misura(N("acqua_max"), "gradi"));
    voce("carrozzeria", misura(N("carrozzeria"), "%")); voce("meccanica", misura(N("meccanica"), "%")); voce("pezzi rotti", misura(N("rotti"), ""));
    voce("colpo più forte", virgola(N("botta"), 1) + " m/s"); voce("incidenti", misura(N("incidenti"), ""));
    if (N("duello") > 0) voce("sorpassi", std::to_string(static_cast<int>(N("sorpassi"))) + " a " + std::to_string(static_cast<int>(N("superato")))); else voce("aiuti", N("senza_aiuti") > 0 ? "nessuno" : "accesi");
    k = 0;
    int px = TX + 16;
    const auto nota = [&](const char* s, std::uint8_t col) { px = f_.piccolo.disegna(t, px, TY - 21, s, col) + 14; };
    if (N("primato") > 0) nota("primato", ORO);
    if (N("fantasma") > 0) nota("fantasma battuto", tinta(VETRO, 13));
    if (N("intatta") > 0) nota("auto intatta", tinta(VERDE, 12));
    if (N("manuale") > 0) nota("cambio manuale", CHIARO);
    if (N("pad") > 0) nota("col gamepad", CHIARO);
    if (!r->testo("causa").empty()) nota(r->testo("causa").c_str(), tinta(ROSSO, 12));
  }
  disegna_telemetria(t, TX, TY, TW, TH);
}

void SchermoRegistro::disegna_telemetria(Tela& t, int x, int y, int w, int h) {
  lastra(t, x, y, w, h);
  for (int k = 0; k < 5; ++k) f_.piccolo.disegna(t, x + 57 + k * 92, y + 8, CANALI[k], k == canale_ ? ORO : SPENTO, Allinea::centro);
  const int gx = x + 40, gy = y + 24, gw = w - 52, gh = h - 50;
  t.rettangolo(gx, gy, gw, gh, NERO);
  if (mia_.p.size() < 2) { f_.medio.disegna(t, gx + gw / 2, gy + gh / 2 - 6, corsa() ? "di questa corsa la telemetria non c'è più" : "la telemetria si vede qui", SPENTO, Allinea::centro); return; }
  using P = Telemetria::Punto;
  const double lunga = std::max(static_cast<double>(mia_.p.back().metri), 1.0);
  const auto valore_di = [&](const P& p, int serie) -> float { switch (canale_) { case 0: return p.kmh; case 1: return p.giri; case 2: return (serie ? p.freno : p.gas) * 100; case 3: return serie ? p.g_lungo : p.g_lato; default: return p.quota; } };
  float a = 1e9f, b = -1e9f;
  const int serie = canale_ == 2 || canale_ == 3 ? 2 : 1;
  for (int s = 0; s < serie; ++s) for (const auto& p : mia_.p) { a = std::min(a, valore_di(p, s)); b = std::max(b, valore_di(p, s)); }
  const bool confronto = serie == 1 && canale_ != 4 && sua_.p.size() > 1 && corsa() && corsa()->num("primato") <= 0;
  if (confronto) for (const auto& p : sua_.p) { a = std::min(a, valore_di(p, 0)); b = std::max(b, valore_di(p, 0)); }
  if (canale_ == 0) { a = 0; b = std::ceil(b / 50) * 50; } else if (canale_ == 1) { a = 0; b = std::ceil(b / 1000) * 1000; } else if (canale_ == 2) { a = 0; b = 100; } else if (canale_ == 3) { b = std::max(1.0f, std::ceil(std::max(std::fabs(a), std::fabs(b)))); a = -b; } else { a = std::floor(a); b = std::max(a + 4, std::ceil(b)); }
  const auto X = [&](double m) { return gx + m / lunga * (gw - 1); };
  const auto Y = [&](float v) { return gy + gh - 2 - static_cast<double>((std::clamp(v, a, b) - a) / (b - a)) * (gh - 4); };
  for (int k = 0; k <= 4; ++k) {
    const float v = a + (b - a) * static_cast<float>(k) / 4;
    const int yy = static_cast<int>(Y(v));
    for (int i = 0; i < gw; i += 3) t.pixel(gx + i, yy, tinta(GRIGIO, 3));
    f_.piccolo.disegna(t, gx - 5, yy - 4, virgola(static_cast<double>(v), (canale_ == 3 && b < 4) || (canale_ == 4 && b - a < 8) ? 1 : 0), SPENTO, Allinea::destra);
  }
  const auto traccia = [&](const Telemetria& q, int s, std::uint8_t col, int spesso) {      // una colonna di schermo può coprire più campioni: di ognuna si tengono il minimo e il massimo
    double px = -1, py = 0;
    for (const auto& p : q.p) { if (static_cast<double>(p.metri) > lunga) break; const double xx = X(static_cast<double>(p.metri)), yy = Y(valore_di(p, s)); if (px >= 0) t.linea(px, py, xx, yy, col, spesso); px = xx; py = yy; }
  };
  if (confronto) traccia(sua_, 0, tinta(VETRO, 8), 1);
  traccia(mia_, 0, canale_ == 2 ? tinta(VERDE, 11) : ORO, canale_ == 2 ? 1 : 2);
  if (serie == 2) traccia(mia_, 1, canale_ == 2 ? tinta(ROSSO, 11) : tinta(VETRO, 12), 1);
  const auto i = std::min(static_cast<size_t>(cursore_ / Telemetria::OGNI), mia_.p.size() - 1);
  const auto& p = mia_.p[i];
  const int cx = static_cast<int>(X(static_cast<double>(p.metri)));
  t.rettangolo(cx, gy, 1, gh, BIANCO);
  t.disco(cx, Y(valore_di(p, 0)), 3.4, NERO); t.disco(cx, Y(valore_di(p, 0)), 2.4, BIANCO);
  char s[200];
  std::snprintf(s, sizeof s, "%.0f m    %s    %.0f km/h    marcia %d    %.0f giri", static_cast<double>(p.metri), tempo_testo(static_cast<double>(p.tempo)).c_str(), static_cast<double>(p.kmh), p.marcia, static_cast<double>(p.giri));
  f_.piccolo.disegna(t, gx, y + h - 18, s, BIANCO);
  if (confronto) {
    if (const double lui = sua_.tempo_a(static_cast<double>(p.metri)); lui >= 0) { const double d = static_cast<double>(p.tempo) - lui; f_.piccolo.disegna(t, x + w - 12, y + h - 18, "sul primato " + std::string(d > 0 ? "+" : "-") + virgola(std::fabs(d), 2) + " s", tinta(d > 0 ? ROSSO : VERDE, 12), Allinea::destra); }
  } else if (canale_ == 2) f_.piccolo.disegna(t, x + w - 12, y + h - 18, "verde gas, rosso freno", SPENTO, Allinea::destra);
  else if (canale_ == 3) f_.piccolo.disegna(t, x + w - 12, y + h - 18, "giallo di lato, azzurro in avanti", SPENTO, Allinea::destra);
}

// ---- statistiche ---------------------------------------------------------------------------------------------------
void SchermoRegistro::passo_statistiche(const Tasti& t) {
  if (t.su) { stat_ = (stat_ + QUANTE_STAT - 1) % QUANTE_STAT; scorre_ = 0; }
  if (t.giu) { stat_ = (stat_ + 1) % QUANTE_STAT; scorre_ = 0; }
  if (t.destra || t.battuto("PageDown")) scorre_ += 8;
  if (t.sinistra || t.battuto("PageUp")) scorre_ -= 8;
  scorre_ = std::max(0, scorre_ - t.mouse.rotella * 2);
  if (t.mouse.premuto) for (int i = 0; i < QUANTE_STAT; ++i) if (sopra(t.mouse, SX, CY + 6 + i * SA, SW, SA)) { stat_ = i; scorre_ = 0; }
}

void SchermoRegistro::tabella(Tela& t, const Tabella& q, int x, int y, int righe) {
  for (size_t k = 0; k < q.testa.size(); ++k) f_.piccolo.disegna(t, x + q.x[k], y, q.testa[k], ORO, k ? Allinea::destra : Allinea::sinistra);
  const int n = static_cast<int>(q.righe.size());
  scorre_ = std::clamp(scorre_, 0, std::max(0, n - righe));
  for (int i = 0; i < righe && scorre_ + i < n; ++i) {
    const auto& r = q.righe[static_cast<size_t>(scorre_ + i)];
    const int yy = y + 18 + i * 19;
    if (i % 2 == 0) t.rettangolo(x - 6, yy - 4, DW - 24, 19, tinta(GRIGIO, 2));
    for (size_t k = 0; k < r.size(); ++k) f_.medio.disegna(t, x + q.x[k], yy, k ? r[k] : taglia(f_.medio, r[k], q.x[1] - 60), k ? (r[k] == "-" ? tinta(GRIGIO, 5) : BIANCO) : CHIARO, k ? Allinea::destra : Allinea::sinistra);
  }
  if (n > righe) { const int alta = righe * 19, h = std::max(12, alta * righe / n); t.rettangolo(x + DW - 26, y + 14, 4, alta, NERO); t.rettangolo(x + DW - 26, y + 14 + (alta - h) * scorre_ / std::max(1, n - righe), 4, h, ORO); }
}

void SchermoRegistro::disegna_statistiche(Tela& t) {
  lastra(t, SX, CY, SW, 424);
  for (int i = 0; i < QUANTE_STAT; ++i) {
    if (i == stat_) t.rettangolo(SX + 6, CY + 6 + i * SA, SW - 12, SA - 2, tinta(ARANCIO, 5));
    f_.medio.disegna(t, SX + 16, CY + 13 + i * SA, STAT[i], i == stat_ ? BIANCO : CHIARO, Allinea::sinistra, NERO);
  }
  f_.piccolo.disegna(t, SX + 16, CY + 300, "obiettivi", SPENTO);
  const double tot = static_cast<double>(std::max<size_t>(1, r_.obiettivi().traguardi()));
  f_.grande.disegna(t, SX + 16, CY + 314, std::to_string(r_.presi()) + " / " + std::to_string(r_.obiettivi().traguardi()), ORO, Allinea::sinistra, NERO);
  barra(t, SX + 16, CY + 338, SW - 32, 10, static_cast<double>(r_.presi()) / tot, tinta(ARANCIO, 11));
  f_.piccolo.disegna(t, SX + 16, CY + 362, "al volante", SPENTO);
  f_.medio.disegna(t, SX + 16, CY + 376, durata(c("ore") * 3600), BIANCO);
  lastra(t, DX, CY, DW, 424);
  const int x = DX + 20;
  f_.grande.disegna(t, x, CY + 12, STAT[stat_], ORO, Allinea::sinistra, NERO);
  int k = 0;
  const auto voce = [&](const char* n, const std::string& v) { const int a = x + k % 2 * 350, y = CY + 44 + k / 2 * 20; if (k / 2 % 2 == 0) t.rettangolo(a - 6, y - 4, 336, 20, tinta(GRIGIO, 2)); f_.medio.disegna(t, a, y, n, CHIARO); f_.medio.disegna(t, a + 322, y, v, v == "0" || v == "-" ? tinta(GRIGIO, 5) : BIANCO, Allinea::destra); ++k; };
  const auto N = [&](const std::string& q, const char* u = "", int cifre = 0) { const double v = c(q); return v <= 0 ? std::string("-") : misura(v, u, cifre); };
  const auto barre = [&](int y, const char* titolo, const std::vector<std::pair<const char*, double>>& v, const char* u, std::uint8_t col) {
    f_.piccolo.disegna(t, x, y, titolo, ORO);
    double m = 0; for (const auto& q : v) m = std::max(m, q.second);
    for (size_t i = 0; i < v.size(); ++i) { const int yy = y + 16 + static_cast<int>(i) * 17; f_.piccolo.disegna(t, x, yy, v[i].first, CHIARO); barra(t, x + 110, yy, 460, 9, m > 0 ? v[i].second / m : 0, col); f_.piccolo.disegna(t, x + 672, yy, misura(v[i].second, u, *u ? 1 : 0), BIANCO, Allinea::destra); }
  };
  if (stat_ == 0) {
    voce("corse cominciate", N("corse")); voce("arrivate in fondo", N("arrivi")); voce("lasciate a metà", N("abbandoni")); voce("arrivi senza rimesse", N("puliti"));
    voce("auto riportate intatte", N("intatte")); voce("arrivi senza rimesse, di fila", N("max/serie_pulita")); voce("strada fatta", N("km", "km", 1)); voce("giorni in pista", N("giorni/*"));
    voce("primati battuti", N("primati")); voce("piste con un primato", N("primati/pista:*")); voce("fantasmi battuti", N("fantasmi")); voce("piste finite", N("arrivi/pista:*"));
    voce("duelli vinti", N("vinte")); voce("duelli persi", N("perse")); voce("carburante", N("litri", "litri")); voce("corse con le mod", N("corse_mod"));
    barre(CY + 218, "chilometri per paesaggio", {{"deserto", c("km/scenario:0")}, {"tropici", c("km/scenario:1")}, {"alpi", c("km/scenario:2")}, {"città", c("km/scenario:3")}, {"campagna", c("km/scenario:4")}}, "km", tinta(VERDE, 9));
    barre(CY + 324, "chilometri per fondo", {{"asfalto", c("km_asfalto")}, {"sterrato", c("km_terra")}, {"neve e ghiaccio", c("km_gelo")}, {"erba", c("km_erba")}}, "km", tinta(ARANCIO, 9));
  } else if (stat_ == 1) {
    voce("salti", N("salti")); voce("in volo", c("volo") > 0 ? durata(c("volo")) : "-"); voce("strada fatta in volo", N("volo_km", "km", 1)); voce("salto più lungo", N("max/volo", "s", 1)); voce("più lontano", N("max/volo_metri", "m")); voce("più salti in una corsa", N("max/salti"));
    voce("giri della morte", N("giri_morte")); voce("avvitamenti", N("viti")); voce("tubi", N("tubi")); voce("gallerie", N("gallerie")); voce("slalom", N("slalom")); voce("chicane", N("chicane")); voce("rampe a chiocciola", N("chiocciole")); voce("curve sopraelevate", N("paraboliche")); voce("tornanti", N("tornanti"));
    voce("a testa in giù", c("testa") > 0 ? durata(c("testa")) : "-"); voce("più veloce a testa in giù", N("max/testa_kmh", "km/h")); voce("su due ruote", c("due_ruote") > 0 ? durata(c("due_ruote")) : "-"); voce("più a lungo su due ruote", N("max/due_ruote", "s", 1)); voce("rotazione in volo", N("max/capriola", "gradi"));
    if (!salti_.empty()) f_.piccolo.disegna(t, x, CY + 258, "il salto più lontano, auto per auto", ORO);
    for (size_t i = 0; i < salti_.size(); ++i) { const int yy = CY + 274 + static_cast<int>(i) * 18; f_.medio.disegna(t, x, yy, taglia(f_.medio, salti_[i].first, 220), CHIARO); barra(t, x + 230, yy + 1, 380, 11, salti_[i].second / salti_[0].second, tinta(VETRO, 9)); f_.medio.disegna(t, x + 672, yy, misura(salti_[i].second, "m"), BIANCO, Allinea::destra); }
  } else if (stat_ == 2) {
    voce("cambi di marcia", N("cambi")); voce("arrivi col cambio manuale", N("manuali")); voce("arrivi senza aiuti", N("senza_aiuti")); voce("arrivi con un assetto proprio", N("arrivi_assetto")); voce("gas a fondo", N("gas_pieno", "minuti", 1)); voce("col freno a mano", c("mano") > 0 ? durata(c("mano")) : "-");
    voce("di traverso", c("deriva") > 0 ? durata(c("deriva")) : "-"); voce("traverso più lungo", N("max/deriva", "s", 1)); voce("angolo più ampio", N("max/deriva_angolo", "gradi")); voce("testacoda", N("testacoda")); voce("in retromarcia", N("retro", "m")); voce("col gamepad", N("km_pad", "km", 1));
    voce("davanti all'avversario", N("davanti", "minuti", 1)); voce("in scia", c("scia") > 0 ? durata(c("scia")) : "-"); voce("sorpassi fatti", N("sorpassi")); voce("sorpassi subiti", N("superato")); voce("replay guardati", N("replay_visti")); voce("fotografie", N("foto")); voce("piste costruite", N("costruite/pista:*")); voce("pezzi posati", N("pezzi_posati"));
    if (!giorni_.empty()) {
      double m = 1; for (const auto& [q, v] : giorni_) m = std::max(m, v);
      const int gy = CY + 280, gh = 108;
      f_.piccolo.disegna(t, x, CY + 260, "chilometri, giorno per giorno", ORO); f_.piccolo.disegna(t, x + 672, CY + 260, "il giorno più lungo: " + misura(m, "km", 1), SPENTO, Allinea::destra);
      t.rettangolo(x, gy, 672, gh, NERO);
      for (size_t i = 0; i < giorni_.size(); ++i) { const int h = std::max(1, static_cast<int>(giorni_[i].second / m * (gh - 6))), xx = x + 6 + static_cast<int>(i) * 22; t.rettangolo(xx, gy + gh - h, 16, h, tinta(VERDE, 8)); t.rettangolo(xx, gy + gh - h, 16, 1, tinta(VERDE, 12)); }
      f_.piccolo.disegna(t, x, gy + gh + 6, giorno(giorni_.front().first), SPENTO); if (giorni_.size() > 1) f_.piccolo.disegna(t, x + 672, gy + gh + 6, giorno(giorni_.back().first), SPENTO, Allinea::destra);
    }
  } else if (stat_ == 3) {
    voce("incidenti", N("incidenti")); voce("rimesse in pista", N("rimesse")); voce("ruote all'aria", N("capovolte")); voce("finiti in acqua", N("ammollo")); voce("botte", N("botte")); voce("la più forte", N("max/botta", "m/s", 1)); voce("lavoro dei meccanici", N("officina", "minuti", 1)); voce("contatti con gli avversari", N("contatti"));
    voce("pezzi rotti", N("rotti")); voce("pezzi persi", N("staccati")); voce("gomme distrutte", N("forate")); voce("vetri, fari e specchi", N("vetri"));
    std::vector<std::pair<std::string, double>> v;
    for (const auto& [q, n] : r_.contatori()) if (q.rfind("rotti/pezzo:", 0) == 0) v.emplace_back(q.substr(12), n);
    std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    if (v.size() > 9) v.resize(9);
    f_.piccolo.disegna(t, x, CY + 176, "che cosa si rompe di più", ORO);
    for (size_t i = 0; i < v.size(); ++i) {
      std::string nm = v[i].first; for (size_t p = 0; p < PEZZI; ++p) if (sigla(static_cast<Pezzo>(p)) == v[i].first) nm = nome(static_cast<Pezzo>(p));
      const int yy = CY + 194 + static_cast<int>(i) * 23; f_.medio.disegna(t, x, yy, nm, CHIARO); barra(t, x + 230, yy + 1, 380, 11, v[i].second / v[0].second, tinta(ROSSO, 9)); f_.medio.disegna(t, x + 672, yy, migliaia(v[i].second), BIANCO, Allinea::destra);
    }
  } else if (stat_ == 4) {
    Tabella q{{"auto", "corse", "arrivi", "km", "ore", "vinte", "massima", "0-100"}, {0, 218, 282, 356, 430, 498, 594, 672}, {}};
    for (const auto& [id, n] : auto_) q.righe.push_back({n, N("corse/auto:" + id), N("arrivi/auto:" + id), N("km/auto:" + id, "", 1), N("ore/auto:" + id, "", 1), N("vinte/auto:" + id), N("max/vmax/auto:" + id, "km/h"), N("min/cento/auto:" + id, "s", 1)});
    tabella(t, q, x, CY + 48, 18);
  } else if (stat_ == 5) {
    Tabella q{{"pista", "corse", "arrivi", "primati battuti", "duelli vinti"}, {0, 330, 430, 560, 672}, {}};
    for (const auto& [id, n] : piste_) q.righe.push_back({n, N("corse/pista:" + id), N("arrivi/pista:" + id), N("primati/pista:" + id), N("vinte/pista:" + id)});
    std::stable_sort(q.righe.begin(), q.righe.end(), [](const auto& a, const auto& b) { return (a[1] != "-") > (b[1] != "-"); });
    tabella(t, q, x, CY + 48, 18);
  } else if (stat_ == 6) {
    Tabella q{{"avversario", "duelli", "vinti", "persi", "su cento"}, {0, 330, 430, 540, 672}, {}};
    for (const auto& [id, n] : piloti_) { const double s = c("sfide/pilota:" + id), v = c("vinte/pilota:" + id); q.righe.push_back({n, N("sfide/pilota:" + id), N("vinte/pilota:" + id), s - v > 0 ? misura(s - v, "") : "-", s > 0 ? misura(v / s * 100, "%") : "-"}); }
    tabella(t, q, x, CY + 48, 8);
    k = 20;
    voce("vinti senza un contatto", N("vinte_pulite")); voce("vinti di fila", N("max/serie_vinte")); voce("sorpassi fatti", N("sorpassi")); voce("sorpassi subiti", N("superato")); voce("contatti", N("contatti")); voce("finiti alla pari", N("pari"));
  } else if (stat_ == 8) {
    voce("sull'acqua", N("km_bagnato", "km", 1)); voce("di notte", N("km_notte", "km", 1)); voce("pozze prese", N("pozze")); voce("in acquaplaning", c("acquaplaning") > 0 ? durata(c("acquaplaning")) : "-");
    voce("acquaplaning più lungo", N("max/acquaplaning", "s", 1)); voce("duelli vinti sul bagnato", N("vinte_bagnato")); voce("tempi diversi visti all'arrivo", N("arrivi/cielo:*")); voce("fari rotti", misura(c("rotti/pezzo:faro_sinistro") + c("rotti/pezzo:faro_destro"), ""));
    std::vector<std::pair<const char*, double>> v, o;
    for (int i = 0; i < Meteo::QUANTI; ++i) v.emplace_back(nome(static_cast<Meteo::Che>(i)), c(std::string("km/cielo:") + chiave(static_cast<Meteo::Che>(i))));
    for (int i = 1; i < Meteo::ORE; ++i) o.emplace_back(nome(static_cast<Meteo::Ora>(i)), c(std::string("arrivi/ora:") + chiave(static_cast<Meteo::Ora>(i))));
    barre(CY + 138, "chilometri con ogni tempo", v, "km", tinta(VETRO, 9));
    barre(CY + 334, "corse finite, ora per ora", o, "", tinta(ARANCIO, 9));
  } else if (stat_ == 9) {
    voce("tappe corse", N("camp/gare")); voce("tappe vinte", N("camp/vinte")); voce("podi", N("camp/podi")); voce("punti raccolti", N("camp/punti"));
    voce("tappe senza rimesse", N("camp/pulite")); voce("ritiri", N("camp/ritiri")); voce("tappe chiuse in testa", N("camp/in_testa")); voce("vinte sul bagnato", N("camp/vinte_bagnato"));
    voce("campionati cominciati", N("campionati/iscritti")); voce("campionati finiti", N("camp/finiti")); voce("titoli", N("titoli")); voce("campionati diversi vinti", N("titoli/campionato:*"));
    voce("campionati costruiti", N("campionati/creati")); voce("titoli nei propri", N("titoli_miei")); voce("piste dove si batte tutti", N("batte_tutti/pista:*")); voce("piste col tempo assoluto", N("primo/pista:*"));
    std::vector<std::pair<const char*, double>> v;
    for (const auto& [id, n] : auto_) v.emplace_back(n.c_str(), c("titoli/auto:" + id));
    if (v.size() > 11) v.resize(11);
    barre(CY + 214, "titoli, auto per auto", v, "", tinta(ARANCIO, 9));
  } else {
    voce("velocità massima", N("max/vmax", "km/h")); voce("media più alta", N("max/vmedia", "km/h")); voce("da 0 a 100", N("min/cento", "s", 1)); voce("da 0 a 200", N("min/duecento", "s", 1)); voce("400 metri da fermo", N("min/quattrocento", "s", 1)); voce("giri del motore", N("max/giri_max"));
    voce("in curva", N("max/g_curva", "g", 2)); voce("in frenata", N("max/g_frenata", "g", 2)); voce("urto o atterraggio", N("max/gmax", "g", 1)); voce("botta più forte", N("max/botta", "m/s", 1)); voce("volo più lungo", N("max/volo", "s", 1)); voce("salto più lontano", N("max/volo_metri", "m"));
    voce("freni più caldi", N("max/freni_max", "gradi")); voce("gomme più calde", N("max/gomme_max", "gradi")); voce("traverso più lungo", N("max/deriva", "s", 1)); voce("più a lungo su due ruote", N("max/due_ruote", "s", 1)); voce("a testa in giù", N("max/testa_kmh", "km/h")); voce("duelli vinti di fila", N("max/serie_vinte"));
    std::vector<std::pair<std::string, double>> v;
    for (const auto& [id, n] : auto_) if (const double q = c("max/vmax/auto:" + id); q > 0) v.emplace_back(n, q);
    std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    if (v.size() > 8) v.resize(8);
    if (!v.empty()) f_.piccolo.disegna(t, x, CY + 238, "le più veloci, per ora", ORO);
    for (size_t i = 0; i < v.size(); ++i) { const int yy = CY + 256 + static_cast<int>(i) * 20; f_.medio.disegna(t, x, yy, v[i].first, CHIARO); barra(t, x + 230, yy + 1, 380, 11, v[i].second / v[0].second, tinta(BLU, 9)); f_.medio.disegna(t, x + 672, yy, misura(v[i].second, "km/h"), BIANCO, Allinea::destra); }
  }
}

// ---- comune --------------------------------------------------------------------------------------------------------
bool SchermoRegistro::passo(const Tasti& t, double dt) {
  tempo_ += dt;
  if (t.battuto("Tab") || t.colpo(Fonte::rb)) { pagina(pagina_ + (t.maiusc ? -1 : 1)); return true; }
  if (t.colpo(Fonte::lb)) { pagina(pagina_ - 1); return true; }
  if (t.mouse.premuto) for (int k = 0; k < PAGINE; ++k) if (sopra(t.mouse, 230 + k * 124, 24, 118, 28)) { pagina(k); return true; }
  if (t.battuto("O") || t.colpo(Fonte::ls)) { const std::string d = r_.cartella(); std::error_code e; if (!d.empty()) { std::filesystem::create_directories(d, e); if (s_.apri_cartella) s_.apri_cartella(d); } }
  if (t.indietro) { if (pagina_ == obiettivi && nella_griglia_) { nella_griglia_ = false; return true; } return false; }
  if (pagina_ == obiettivi) passo_obiettivi(t); else if (pagina_ == corse) passo_corse(t, dt); else if (pagina_ == taccuino) passo_taccuino(t); else passo_statistiche(t);
  return true;
}

void SchermoRegistro::disegna(Tela& t, const Scritte& sc) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "REGISTRO", ORO, Allinea::sinistra, NERO);
  for (int k = 0; k < PAGINE; ++k) {
    if (k == pagina_) t.rettangolo(230 + k * 124, 24, 118, 28, tinta(ARANCIO, 5));
    f_.medio.disegna(t, 289 + k * 124, 32, TITOLI[k], k == pagina_ ? BIANCO : SPENTO, Allinea::centro, NERO);
  }
  if (pagina_ != corse) f_.medio.disegna(t, LARGO - 32, 32, std::to_string(r_.presi()) + " su " + std::to_string(r_.obiettivi().traguardi()) + " obiettivi", CHIARO, Allinea::destra);
  if (pagina_ == obiettivi) disegna_obiettivi(t); else if (pagina_ == corse) disegna_corse(t, sc); else if (pagina_ == taccuino) disegna_taccuino(t); else disegna_statistiche(t);
  if (!r_.guaio().empty()) f_.piccolo.disegna(t, LARGO / 2, 522, r_.guaio(), tinta(ROSSO, 12), Allinea::centro);
  const std::string pag = (sc.pad ? tasto(Fonte::lb, "", sc) + " e " + tasto(Fonte::rb, "", sc) : std::string("Tab")) + ": altra pagina     ", esce = sc.indietro + ": indietro";
  f_.piccolo.disegna(t, LARGO / 2, 502, pag + (pagina_ == obiettivi || pagina_ == taccuino ? "frecce: scegli     " : pagina_ == corse ? "su e giù: corsa     sinistra e destra: lungo la pista     " + tasto(Fonte::ovest, "V", sc) + ": che cosa si guarda     " : "su e giù: argomento     sinistra e destra: scorri     ") + tasto(Fonte::ls, "O", sc) + ": cartella     " + esce, CHIARO, Allinea::centro);
}
