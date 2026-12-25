#include "gioco_veste.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#include "cornici.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/testi.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;
using Che = VoceVeste::Che;
using Reparto = VoceVeste::Reparto;

namespace {
enum Bottone { B_AZIONI = 1, B_PRONTE, B_SALVA, B_VOCE_SERIE, B_SERIE, B_ANNULLA, B_CASO, B_COPIA, B_INCOLLA, B_CARTELLA, B_ALTRA, B_CONFRONTA };
constexpr size_t REPARTI = 7;
constexpr const char* SEGNI[REPARTI] = {"VERNICE", "LIVREA", "NUMERO", "RUOTE", "VETRI", "DENTRO", "SUE"};
constexpr int AX = 16, AY = 42, AW = 560, AH = 316;      // l'auto
constexpr int SX = 16, SY = 364, SW = 560, SH = 126;     // fra che cosa si sceglie
constexpr int VX = 584, VY = 70, VW = 360, RIGHE = 9, ALTA = 25;      // le voci
constexpr int BY = 412;                            // i bottoni
constexpr int RIGHE_NOMI = 6;                      // quante file di nomi stanno in basso
constexpr const char* LETTERE_TARGA = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789- ";

std::uint32_t da_hsv(double h, double s, double v) {
  const auto f = [&](double n) { const double k = std::fmod(n + h / 60, 6); return v * (1 - s * std::clamp(std::min(k, 4 - k), 0.0, 1.0)); };
  const auto b = [](double x) { return static_cast<std::uint32_t>(std::lround(std::clamp(x, 0.0, 1.0) * 255)); };
  return b(f(5)) << 16 | b(f(3)) << 8 | b(f(1));
}
std::string codice(std::uint32_t c) { char b[16]; std::snprintf(b, sizeof b, "#%06x", c & 0xffffffu); return b; }
std::string minuscole(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
void sfondo(Tela& t, int x, int y, int w, int h, bool su, bool spenta = false) { t.rettangolo(x, y, w, h, NERO); t.sfuma(x + 1, y + 1, w - 2, h - 2, su ? ARANCIO : GRIGIO, su ? 6.5 : spenta ? 2.2 : 4.6, su ? 4 : spenta ? 1.6 : 2.8); }
}  // namespace

SchermoVeste::SchermoVeste(const Caratteri& f, Vesti& v, comandi::Banco& b, const Servizi& s) : f_(f), v_(v), banco_(b), s_(s) {}
SchermoVeste::~SchermoVeste() { ricorda(); }

void SchermoVeste::apri(const std::vector<Scheda>& garage, size_t quale, const Scheda& regolata, const Strati& dati) {
  ricorda();
  const Scheda& s = garage[quale];
  const bool stessa = s.id == serie_.id && !voci_.empty();
  garage_ = &garage; dati_ = dati; serie_ = s; regolata_ = regolata;
  corredo_ = Corredo::di(dati, s.corpo);
  const auto& m = v_.su(serie_);
  ora_ = entrata_ = ripulita(serie_, *corredo_, m.a); da_ = m.da;
  nome_.clear(); storia_.clear(); girando_.clear(); sporca_ = serie_in_vista_ = false; scritta_ = true;
  if (!stessa) { reparto_ = 0; riga_.assign(REPARTI, 0); }
  aggiorna();
  foglio_ = Foglio::voci; voce_ = 0; avviso_t_ = 0; tira_ = -1; giro_mano_ = 0; zoom_ = 1; dal_tocco_ = 99;
  caso_ = static_cast<unsigned>(tempo_ * 1000) + 7;
}

void SchermoVeste::aggiorna() {
  voci_ = voci_veste(serie_, *corredo_, ora_);
  reparti_.assign(REPARTI, {});
  for (size_t i = 0; i < voci_.size(); ++i) reparti_[static_cast<size_t>(voci_[i].reparto)].push_back(i);
  for (size_t g = 0; g < REPARTI; ++g) riga_[g] = reparti_[g].empty() ? 0 : std::min(riga_[g], reparti_[g].size() - 1);
  if (const VoceVeste* v = scelta(); v && v->che == Che::tinta && tira_ < 0) {      // le barre partono dal colore che si vede
    const std::uint32_t c = rgb_auto(ora_.di(v->id).empty() ? v->id == "tinta" ? serie_.colore : "#ffffff" : ora_.di(v->id));
    const double r = (c >> 16 & 255) / 255.0, g = (c >> 8 & 255) / 255.0, b = (c & 255) / 255.0, a = std::max({r, g, b}), m = std::min({r, g, b}), d = a - m;
    if (std::uint32_t mio = da_hsv(hsv_.h, hsv_.s, hsv_.v); mio != c) {
      hsv_.v = a; if (a > 0) hsv_.s = d / a;
      if (d > 0.004) { hsv_.h = 60 * (a == r ? std::fmod((g - b) / d + 6, 6) : a == g ? (b - r) / d + 2 : (r - g) / d + 4); }
    }
  }
}

void SchermoVeste::registra() const {
  s_.segna("vestite/auto:" + serie_.id, 0);
  if (const auto& l = ora_.di("livrea"); !l.empty() && l != "nessuna") s_.segna("livree/livrea:" + (l.rfind("sua.", 0) == 0 ? serie_.id + "." + l.substr(4) : l), 0);
  if (const auto& k = ora_.di("finitura"); !k.empty()) s_.segna("finiture/finitura:" + k, 0);
  if (const auto& k = ora_.di("cerchi"); !k.empty()) s_.segna("cerchi/cerchi:" + (k.rfind("sua.", 0) == 0 ? serie_.id + "." + k.substr(4) : k), 0);
  if (!ora_.di("numero").empty()) s_.segna("numeri/numero:" + ora_.di("numero"), 0);
  if (!ora_.di("scritta").empty()) s_.segna("scritte", 0);
  if (!ora_.di("targa").empty()) s_.segna("targhe", 0);
  bool sua = false; int pezzi = 0;
  for (const auto& q : corredo_->tinte) sua |= q.colore == ora_.di("tinta");
  if (e_tinta(ora_.di("tinta")) && !sua) s_.segna("tinte_proprie", 0);
  for (const auto& q : corredo_->accessori) pezzi += !ora_.di("pezzo." + q.id).empty();
  if (pezzi) s_.segna("accessoriate/auto:" + serie_.id, 0);
  if (pezzi && pezzi == static_cast<int>(corredo_->accessori.size())) s_.segna("completa", 0);
  if (ora_.v.size() >= 15) s_.segna("vestita_da_capo", 0);
}
void SchermoVeste::ricorda() {
  if (!sporca_) return;
  sporca_ = false; scritta_ = true;
  v_.indossa(serie_, ora_, da_);
  if (!ora_.di_serie() && !(ora_ == entrata_)) registra();
}

const VoceVeste* SchermoVeste::scelta() const { const auto& r = reparti_[reparto_]; return r.empty() ? nullptr : &voci_[r[std::min(riga_[reparto_], r.size() - 1)]]; }
bool SchermoVeste::scegli(const std::string& voce) {
  for (size_t g = 0; g < REPARTI; ++g) for (size_t i = 0; i < reparti_[g].size(); ++i) if (voci_[reparti_[g][i]].id == voce) { reparto_ = g; riga_[g] = i; aggiorna(); return true; }
  return false;
}
std::string SchermoVeste::nome_ora() const { return nome_.empty() ? nome_ = v_.nome(serie_, *corredo_, ora_, da_) : nome_; }
int SchermoVeste::cambiate(Reparto r) const { int n = 0; for (const size_t i : reparti_[static_cast<size_t>(r)]) n += !ora_.di(voci_[i].id).empty(); return n; }
void SchermoVeste::prova(const std::function<void()>& che) { try { che(); } catch (const std::exception& e) { di(e.what(), 7); } }

Scheda SchermoVeste::in_mostra() const {
  if (serie_in_vista_) return vestita(regolata_, {});
  if (foglio_ == Foglio::pronte && voce_ < static_cast<int>(elenco_.size())) return vestita(regolata_, elenco_[static_cast<size_t>(voce_)].a);
  Veste a = ora_;
  if (const VoceVeste* v = scelta(); v && (v->guarda == "pilota" || v->id == "sedili")) a.metti("vetri", "chiari");      // si sta scegliendo ciò che sta dietro i vetri: per un momento si vede attraverso
  return vestita(regolata_, a);
}

void SchermoVeste::indossa(const Veste& a, const std::string& da, const std::string& per) {
  const Veste n = ripulita(serie_, *corredo_, a);
  serie_in_vista_ = false;
  if (n == ora_) { da_ = n.di_serie() ? "" : da; nome_.clear(); return; }
  if (per.empty() || per != girando_ || fermo_ > 1.2) { storia_.emplace_back(ora_, da_); if (storia_.size() > 200) storia_.erase(storia_.begin()); }
  girando_ = per; fermo_ = 0;
  ora_ = n; da_ = n.di_serie() ? "" : da; nome_.clear(); sporca_ = true; scritta_ = false;
  aggiorna();
}
void SchermoVeste::metti(const std::string& voce, const std::string& valore) { Veste a = ora_; a.metti(voce, valore); indossa(a, da_, voce); }

// ---- le scelte -----------------------------------------------------------------------------------------------------
std::vector<SchermoVeste::Campione> SchermoVeste::campioni() const {
  std::vector<Campione> c;
  const VoceVeste* v = scelta();
  if (!v || v->che != Che::tinta) return c;
  if (v->id == "tinta") {
    c.push_back({"di serie", "", "", ""});
    for (const auto& q : corredo_->tinte) if (c.size() < 16) c.push_back({q.nome, q.colore, q.finitura, q.riflesso});
  } else {
    c.push_back({ora_.di("finitura") == "cangiante" ? "blu elettrico" : "bianco caldo", "", "", ""});
    for (const auto& [n, k] : {std::pair<const char*, const char*>{"rosa", "#ff9ab8"}, {"oro", "#ffd060"}, {"rame", "#e07840"}, {"rosso", "#d01830"}, {"viola", "#8030c0"}, {"indaco", "#4030b0"}, {"azzurro", "#50b0ff"}, {"acquamarina", "#30d0c0"}, {"smeraldo", "#10a050"}, {"lime", "#b0f030"}, {"ghiaccio", "#d0f0ff"}, {"nero", "#101018"}}) c.push_back({n, k, "", ""});
  }
  return c;
}
void SchermoVeste::metti_campione(size_t i) {
  const VoceVeste* v = scelta();
  const auto c = campioni();
  if (!v || i >= c.size()) return;
  Veste a = ora_;
  a.metti(v->id, c[i].colore);
  if (v->id == "tinta" && i) { a.metti("finitura", c[i].finitura); a.metti("riflesso", c[i].riflesso); }
  indossa(a, da_, v->id);
}
void SchermoVeste::metti_hsv() { if (const VoceVeste* v = scelta()) metti(v->id, codice(da_hsv(hsv_.h, hsv_.s, hsv_.v))); }

size_t SchermoVeste::quale_ora() const {
  const VoceVeste* v = scelta();
  if (!v) return 0;
  const std::string& x = ora_.di(v->id);
  if (v->che == Che::tinta) {
    const auto c = campioni();
    for (size_t i = 0; i < c.size(); ++i) if (c[i].colore == x && (v->id != "tinta" || !i || c[i].finitura == ora_.di("finitura"))) return i;
    return c.size();                               // una propria
  }
  for (size_t i = 0; i < v->fra.size(); ++i) if (v->fra[i].id == x) return i;
  return 0;
}
size_t SchermoVeste::colonne() const { const VoceVeste* v = scelta(); return !v ? 1 : v->che == Che::tinta ? 16 : v->che == Che::colore ? 15 : 3; }
SchermoVeste::Zona SchermoVeste::casella(size_t i) const {
  const VoceVeste* v = scelta();
  if (!v) return {0, 0, 0, 0, 0, ""};
  const int n = static_cast<int>(colonne()), c = static_cast<int>(i) % n, r = static_cast<int>(i) / n;
  if (v->che == Che::tinta) return {SX + 8 + c * 34, SY + 24, 32, 22, static_cast<int>(i), ""};
  if (v->che == Che::colore) return {SX + 9 + c * 36, SY + 32 + r * 42, 34, 36, static_cast<int>(i), ""};
  const int righe = (static_cast<int>(v->fra.size()) + n - 1) / n, da = std::clamp(static_cast<int>(quale_ora()) / n - RIGHE_NOMI / 2, 0, std::max(0, righe - RIGHE_NOMI));
  if (r < da || r >= da + RIGHE_NOMI) return {0, 0, 0, 0, static_cast<int>(i), ""};
  return {SX + 8 + c * 182, SY + 26 + (r - da) * 16, 180, 15, static_cast<int>(i), ""};
}
SchermoVeste::Zona SchermoVeste::cursore(int k) const { return {SX + 100, SY + 34 + k * 17, 320, 11, k, ""}; }      // k da 1 a 3

void SchermoVeste::gira(int verso) {
  const VoceVeste* v = scelta();
  if (!v || !verso) return;
  if (v->che == Che::testo) { di("INVIO per scrivere"); return; }
  if (v->che == Che::cifre) { const int n = std::clamp((ora_.di(v->id).empty() ? 0 : ora_.numero(v->id)) + verso, 0, 999); metti(v->id, n ? std::to_string(n) : ""); return; }
  const size_t n = v->che == Che::tinta ? campioni().size() : v->fra.size(), q = quale_ora();
  const size_t i = q >= n ? (verso > 0 ? 0 : n - 1) : (q + n + static_cast<size_t>(verso + static_cast<int>(n))) % n;
  if (v->che == Che::tinta) metti_campione(i); else metti(v->id, v->fra[i].id);
}
void SchermoVeste::apri_voce() {
  const VoceVeste* v = scelta();
  if (!v) return;
  if (v->che == Che::testo || v->che == Che::cifre) {
    const std::string id = v->id;
    chiedi(id == "numero" ? "Che numero" : id == "targa" ? "Che cosa c'è sulla targa" : "Che cosa ci scriviamo", ora_.di(id), static_cast<size_t>(v->lettere), v->che == Che::cifre ? "0123456789" : id == "targa" ? LETTERE_TARGA : std::string(LETTERE_TARGA) + ".!'&",
           [this, id](const std::string& s) { metti(id, s); });
    return;
  }
  foglio_ = Foglio::scelte; prima_ = ora_; barra_ = 0;
}

void SchermoVeste::chiedi(const std::string& domanda, const std::string& ora, size_t lettere, const std::string& ammesse, std::function<void(const std::string&)> poi) {
  foglio_ = Foglio::scrivi; domanda_ = domanda; testo_ = ora; lettere_ = lettere; ammesse_ = ammesse; poi_ = std::move(poi); intatto_ = !ora.empty();
  if (s_.scrittura) s_.scrittura(true);
}

std::vector<std::pair<std::string, int>> SchermoVeste::azioni() const {
  return {{"Vesti pronte e salvate", B_PRONTE}, {"Salva con un nome", B_SALVA}, {"Una veste a sorpresa", B_CASO}, {serie_in_vista_ ? "Torna alla tua" : "Confronta con quella di serie", B_CONFRONTA}, {"Portala su un'altra auto", B_ALTRA},
          {"Rimetti di serie questa voce", B_VOCE_SERIE}, {"Rimetti tutto di serie", B_SERIE}, {"Annulla l'ultima modifica", B_ANNULLA}, {"Copia come testo", B_COPIA}, {"Incolla da testo", B_INCOLLA}, {"Apri la cartella delle vesti", B_CARTELLA}};
}

void SchermoVeste::fai(int id) {
  foglio_ = Foglio::voci;
  switch (id) {
    case B_AZIONI: foglio_ = Foglio::azioni; voce_ = 0; break;
    case B_PRONTE:
      ricorda(); elenco_ = v_.elenco(serie_, *corredo_); voce_ = 0;
      if (elenco_.empty()) { di("per quest'auto non ce ne sono ancora: se ne può salvare una"); break; }
      for (size_t i = 0; i < elenco_.size(); ++i) if (elenco_[i].a == ora_) voce_ = static_cast<int>(i);
      serie_in_vista_ = false; foglio_ = Foglio::pronte; break;
    case B_SALVA:
      if (!v_.scrivibile()) { di("qui non si può salvare"); break; }
      if (ora_.di_serie()) { di("è tutta di serie: non c'è niente da salvare"); break; }
      chiedi("Che nome le diamo", da_.empty() ? "La mia" : da_, 24, "", [this](const std::string& s) { prova([&] { v_.salva(serie_, s, ora_); registra(); s_.segna("vesti_salvate/veste:" + serie_.id + " " + s, 0); da_ = s; nome_.clear(); sporca_ = false; di("salvata: " + s); }); });
      break;
    case B_VOCE_SERIE: if (const VoceVeste* v = scelta()) { const std::string q = v->id; metti(q, ""); } break;
    case B_SERIE: if (ora_.di_serie()) di("è già tutta di serie"); else { indossa({}, ""); di("tutta di serie: con Annulla si torna indietro"); } break;
    case B_ANNULLA:
      if (storia_.empty()) { di("non c'è altro da annullare"); break; }
      ora_ = storia_.back().first; da_ = storia_.back().second; storia_.pop_back(); nome_.clear(); girando_.clear(); fermo_ = 0; sporca_ = true; scritta_ = false; serie_in_vista_ = false; aggiorna();
      break;
    case B_CASO: indossa(veste_a_caso(serie_, *corredo_, caso_ += 37), ""); s_.segna("a_sorpresa"); di("ancora una volta per vederne un'altra", 2.5); break;
    case B_CONFRONTA: if (ora_.di_serie()) di("è già tutta di serie"); else serie_in_vista_ = !serie_in_vista_; break;
    case B_ALTRA: if (ora_.di_serie()) { di("è tutta di serie: non c'è niente da portare"); break; } foglio_ = Foglio::auto_; voce_ = 0; break;
    case B_COPIA: if (!s_.copia) { di("qui non si può copiare"); break; } s_.copia(scrivi_veste({ora_.di_serie() ? "Di serie" : nome_ora(), serie_.id, "", ora_})); s_.segna("condivise"); di("copiata: è un testo, si può mandare a chi si vuole"); break;
    case B_INCOLLA:
      if (!s_.incolla) { di("qui non si può incollare"); break; }
      prova([&] {
        const auto q = leggi_veste(s_.incolla(), "negli appunti");
        const Veste a = ripulita(serie_, *corredo_, q.a);
        const size_t perse = q.a.v.size() - std::min(q.a.v.size(), a.v.size());
        indossa(a, q.nome);
        di(perse == 0 ? "indossata: " + (q.nome.empty() ? std::string("senza nome") : q.nome) : perse == 1 ? "indossata; una voce su quest'auto non c'è" : "indossata; " + std::to_string(perse) + " voci su quest'auto non ci sono", 6);
      });
      break;
    case B_CARTELLA: { const std::string d = v_.cartella(serie_); if (d.empty()) { di("qui non si salva niente"); break; } std::error_code e; std::filesystem::create_directories(d, e); if (s_.apri_cartella) s_.apri_cartella(d); di(d, 6); break; }
    default: break;
  }
}

std::vector<SchermoVeste::Zona> SchermoVeste::bottoni(const Scritte& sc) const {
  std::vector<Zona> z;
  const bool pad = sc.pad;
  const auto fam = [&](Fonte f) { return banco_.profilo() ? comandi::scritta(f, banco_.profilo()->famiglia) : std::string("?"); };
  int x = VX, y = BY;
  const auto metti = [&](int id, const std::string& tasto, const std::string& testo, bool ok = true) {
    const std::string s = Testi::di(tasto) + "  " + Testi::di(testo);
    const int w = f_.piccolo.misura(s) + 16;
    if (x + w > VX + VW) { x = VX; y += 25; }
    z.push_back({x, y, w, 22, id, s, !ok}); x += w + 5;
  };
  metti(B_PRONTE, pad ? fam(Fonte::nord) : "P", "vesti pronte");
  metti(B_CASO, pad ? fam(Fonte::rs) : "C", "a sorpresa");
  metti(B_SALVA, pad ? fam(Fonte::start) : "S", "salva", !ora_.di_serie());
  metti(B_VOCE_SERIE, pad ? fam(Fonte::ovest) : "R", "voce di serie", scelta() && !ora_.di(scelta()->id).empty());
  metti(B_ANNULLA, pad ? fam(Fonte::ls) : "Z", "annulla", !storia_.empty());
  metti(B_SERIE, pad ? fam(Fonte::back) : "Canc", "tutta di serie", !ora_.di_serie());
  metti(B_AZIONI, pad ? fam(Fonte::rt) : "M", "altro");
  return z;
}

// ---- la vista ------------------------------------------------------------------------------------------------------
void SchermoVeste::inquadra(double dt, const Tasti& t) {
  dal_tocco_ += dt;
  const auto& m = t.mouse;
  const bool sopra = m.x >= AX && m.x < AX + AW && m.y >= AY && m.y < AY + AH;
  if (m.premuto && sopra) gira_mano_ = true;
  if (!m.tenuto) gira_mano_ = false;
  if (gira_mano_) { giro_mano_ -= m.dx * 0.011; vista_.giro -= m.dx * 0.011; dal_tocco_ = 0; }
  if (sopra && m.rotella) { zoom_ = std::clamp(zoom_ * std::pow(0.88, m.rotella), 0.45, 1.5); dal_tocco_ = std::min(dal_tocco_, 8.0); }
  if (t.colpo(Fonte::rx_meno) || t.battuto("Left Bracket") || t.battuto("[") || t.battuto(",")) { giro_mano_ += 0.4; dal_tocco_ = 0; }
  if (t.colpo(Fonte::rx_piu) || t.battuto("Right Bracket") || t.battuto("]") || t.battuto(".")) { giro_mano_ -= 0.4; dal_tocco_ = 0; }
  const VoceVeste* v = scelta();
  const std::string g = foglio_ == Foglio::pronte || foglio_ == Foglio::auto_ || !v ? "" : v->guarda;
  const double L = serie_.dim.lunghezza, k = L / 4.3;
  Inquadra q;
  if (g == "muso") q = {0.34, 1.5, 4.5 * k, L * 0.18, 0.55, 0};
  else if (g == "coda") q = {PI - 0.42, 1.45, 4.5 * k, -L * 0.22, 0.55, 0};
  else if (g == "lato") q = {PI / 2 - 0.10, 1.15, 5.6 * k, 0, 0.60, 0};
  else if (g == "ruota") q = {PI / 2 - 0.30, 0.62, 2.0, serie_.dim.passo / 2, serie_.gom.raggio_ant, serie_.dim.larghezza / 2};
  else if (g == "dentro") q = {PI / 2 - 0.62, 2.15, 2.5 * k, 0, serie_.dim.altezza * 0.62, 0};
  else if (g == "sopra") q = {0.55, 4.4, 3.2 * k, 0, 0.4, 0};
  else if (g == "pilota") q = {PI / 2 - 0.55, 1.15, 1.9, 0, serie_.dim.altezza * 0.66, 0};
  else q = {0.76 + 0.34 * std::sin(tempo_ * 0.21), 1.75, 6.5 * k, 0, 0.62, 0};
  q.guidata = g == "pilota";
  if (v && foglio_ != Foglio::pronte) { q.fari = v->id == "fari"; q.cruscotto = v->id == "volante" || v->id == "guanti" || v->id == "tuta" || v->id == "interno"; }
  if (dal_tocco_ > 14) { giro_mano_ = 0; zoom_ = 1; }
  q.giro += giro_mano_; q.lontano *= zoom_;
  while (q.giro - vista_.giro > PI) q.giro -= 2 * PI;
  while (q.giro - vista_.giro < -PI) q.giro += 2 * PI;
  const double a = dt > 0.5 ? 1 : 1 - std::exp(-dt * 6);
  const auto verso = [&](double& x, double y) { x += (y - x) * a; };
  verso(vista_.giro, q.giro); verso(vista_.alza, q.alza); verso(vista_.lontano, q.lontano); verso(vista_.avanti, q.avanti); verso(vista_.quota, q.quota); verso(vista_.lato, q.lato);
  vista_.guidata = q.guidata; vista_.cruscotto = q.cruscotto; vista_.fari = q.fari;
}

// ---- un quadro -----------------------------------------------------------------------------------------------------
bool SchermoVeste::passo(const Tasti& t, double dt) {
  tempo_ += dt; fermo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt);
  inquadra(dt, t);
  if (!scritta_ && fermo_ > 0.8 && foglio_ != Foglio::scelte) { v_.indossa(serie_, ora_, da_); scritta_ = true; }      // già al sicuro sul disco; nel registro ci va uscendo
  const bool punta = t.mouse.mosso || t.mouse.premuto;
  const auto sopra = [&](const Zona& z) { return z.w > 0 && t.mouse.x >= z.x && t.mouse.x < z.x + z.w && t.mouse.y >= z.y && t.mouse.y < z.y + z.h; };
  const auto righe = [&](int n, int x, int y, int w, int alta, int quante, int da) {
    if (t.su) voce_ = (voce_ + n - 1) % n;
    if (t.giu) voce_ = (voce_ + 1) % n;
    if (t.mouse.rotella) voce_ = std::clamp(voce_ - t.mouse.rotella, 0, n - 1);
    bool clic = false;
    if (punta) for (int i = 0; i < quante && da + i < n; ++i) if (sopra({x, y + i * alta, w, alta, 0, ""})) { voce_ = da + i; clic = t.mouse.premuto; }
    return clic || t.conferma;
  };
  // le barre della tinta, col mouse
  if (!t.mouse.tenuto && !t.mouse.premuto) tira_ = -1;
  const auto barre = [&] {
    const VoceVeste* v = scelta();
    if (!v || v->che != Che::tinta) return false;
    if (t.mouse.premuto) for (int k = 1; k <= 3; ++k) { Zona z = cursore(k); z.y -= 3; z.h += 6; z.x -= 4; z.w += 8; if (sopra(z)) { tira_ = barra_ = k; girando_.clear(); } }
    if (tira_ < 0) return false;
    const Zona z = cursore(tira_);
    const double u = std::clamp((t.mouse.x - z.x) / static_cast<double>(z.w - 1), 0.0, 1.0);
    (tira_ == 1 ? hsv_.h : tira_ == 2 ? hsv_.s : hsv_.v) = tira_ == 1 ? u * 359 : u;
    fermo_ = 0;
    metti_hsv();
    return true;
  };
  const auto clic_scelte = [&] {                   // un clic in basso vale da ogni parte
    const VoceVeste* v = scelta();
    if (!v || !t.mouse.premuto) return false;
    if (v->che == Che::testo || v->che == Che::cifre) { if (sopra({SX, SY, SW, SH, 0, ""})) { apri_voce(); return true; } return false; }
    if (v->che == Che::tinta && sopra({SX + 430, SY + 48, 120, 60, 0, ""})) { barra_ = 4; prima_ = ora_; chiedi("Il codice del colore, come #c01418", ora_.di(v->id), 7, "#0123456789ABCDEF", [this, id = v->id](const std::string& s) { const std::string q = minuscole(s[0] == '#' ? s : "#" + s); if (e_tinta(q)) metti(id, q); else di("un codice ha sei cifre, da 0 a 9 e da A a F"); }); return true; }
    const size_t n = v->che == Che::tinta ? campioni().size() : v->fra.size();
    for (size_t i = 0; i < n; ++i) if (sopra(casella(i))) { if (v->che == Che::tinta) metti_campione(i); else metti(v->id, v->fra[i].id); return true; }
    return false;
  };
  switch (foglio_) {
    case Foglio::voci: {
      if (barre() || clic_scelte()) break;
      auto& r = reparti_[reparto_];
      size_t& i = riga_[reparto_];
      const auto reparto = [&](int verso) { do reparto_ = (reparto_ + REPARTI + static_cast<size_t>(verso + static_cast<int>(REPARTI))) % REPARTI; while (reparti_[reparto_].empty()); aggiorna(); };
      if (t.mouse.premuto) {
        const int w = VW / static_cast<int>(REPARTI);
        for (int g = 0; g < static_cast<int>(REPARTI); ++g) if (sopra({VX + g * w, 42, w, 24, 0, ""}) && !reparti_[static_cast<size_t>(g)].empty()) { reparto_ = static_cast<size_t>(g); aggiorna(); return true; }
        for (const auto& z : bottoni(Scritte{})) if (sopra(z) && !z.spenta) { fai(z.id); return true; }
      }
      const int da = std::clamp(static_cast<int>(i) - RIGHE / 2, 0, std::max(0, static_cast<int>(r.size()) - RIGHE));
      if (t.mouse.premuto || t.mouse.rotella)
        for (int k = 0; k < RIGHE && da + k < static_cast<int>(r.size()); ++k) {
          const Zona z{VX, VY + 5 + k * ALTA, VW, ALTA, 0, ""};
          if (!sopra(z)) continue;
          const bool gia = static_cast<size_t>(da + k) == i;
          i = static_cast<size_t>(da + k); aggiorna();
          if (t.mouse.rotella) gira(-t.mouse.rotella);
          else if (const VoceVeste* v = scelta(); v && (v->che == Che::testo || v->che == Che::cifre) && gia) apri_voce();
          else if (gia && t.mouse.x >= VX + 150) gira(t.mouse.x < VX + 176 ? -1 : t.mouse.x > VX + VW - 26 ? 1 : 0);
          return true;
        }
      if (t.battuto("PageUp") || t.battuto("Q") || t.colpo(Fonte::lb)) { reparto(-1); break; }
      if (t.battuto("PageDown") || t.battuto("Tab") || t.battuto("E") || t.colpo(Fonte::rb)) { reparto(1); break; }
      if (!r.empty() && (t.su || t.giu)) { i = (i + (t.giu ? 1 : r.size() - 1)) % r.size(); aggiorna(); }
      if (t.sinistra || t.destra) gira((t.destra ? 1 : -1) * (t.maiusc && scelta() && scelta()->che == Che::cifre ? 10 : 1));
      if (t.ctrl && t.battuto("C")) fai(B_COPIA);
      else if (t.ctrl && t.battuto("V")) fai(B_INCOLLA);
      else if (t.battuto("P") || t.colpo(Fonte::nord)) fai(B_PRONTE);
      else if (t.battuto("C") || t.colpo(Fonte::rs)) fai(B_CASO);
      else if (t.battuto("S") || t.colpo(Fonte::start)) fai(B_SALVA);
      else if (t.battuto("R") || t.colpo(Fonte::ovest)) fai(B_VOCE_SERIE);
      else if (t.battuto("Z") || t.colpo(Fonte::ls)) fai(B_ANNULLA);
      else if (t.battuto("Delete") || t.colpo(Fonte::back)) fai(B_SERIE);
      else if (t.battuto("M") || t.colpo(Fonte::rt)) fai(B_AZIONI);
      else if (t.battuto("X") || t.colpo(Fonte::lt)) fai(B_CONFRONTA);
      else if (t.conferma) apri_voce();
      else if (t.indietro) { ricorda(); return false; }
      break;
    }
    case Foglio::scelte: {
      const VoceVeste* v = scelta();
      if (!v) { foglio_ = Foglio::voci; break; }
      if (barre() || clic_scelte()) break;
      if (t.indietro) { ora_ = prima_; nome_.clear(); scritta_ = false; fermo_ = 0; foglio_ = Foglio::voci; aggiorna(); break; }
      if (v->che == Che::tinta) {
        if (t.su) barra_ = (barra_ + 4) % 5;
        if (t.giu) barra_ = (barra_ + 1) % 5;
        const int d = (t.destra ? 1 : 0) - (t.sinistra ? 1 : 0);
        if (d && barra_ == 0) gira(d);
        else if (d && barra_ < 4) {
          const double passo = t.maiusc ? 0.2 : 1;
          if (barra_ == 1) hsv_.h = std::fmod(hsv_.h + d * 5 * passo + 360, 360); else { double& x = barra_ == 2 ? hsv_.s : hsv_.v; x = std::clamp(x + d * 0.04 * passo, 0.0, 1.0); }
          tira_ = 9; metti_hsv(); tira_ = -1;      // le barre restano dove si sono messe
        }
        if (t.conferma) {
          if (barra_ == 4) chiedi("Il codice del colore, come #c01418", ora_.di(v->id), 7, "#0123456789ABCDEF", [this, id = v->id](const std::string& s) { const std::string q = minuscole(s.empty() || s[0] == '#' ? s : "#" + s); if (e_tinta(q)) metti(id, q); else di("un codice ha sei cifre, da 0 a 9 e da A a F"); });
          else foglio_ = Foglio::voci;
        }
        break;
      }
      const int n = static_cast<int>(v->fra.size()), c = static_cast<int>(colonne());
      int i = static_cast<int>(quale_ora());
      const int era = i;
      if (t.sinistra) i = (i + n - 1) % n;
      if (t.destra) i = (i + 1) % n;
      if (t.su && i - c >= 0) i -= c;
      if (t.giu && i / c < (n - 1) / c) i = std::min(n - 1, i + c);
      if (t.mouse.rotella) i = std::clamp(i - t.mouse.rotella, 0, n - 1);
      const std::string id = v->id, x = v->fra[static_cast<size_t>(i)].id;
      if (i != era) metti(id, x);
      if (t.conferma) foglio_ = Foglio::voci;
      break;
    }
    case Foglio::azioni: {
      const auto a = azioni();
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (righe(static_cast<int>(a.size()), 300, 122, 360, 28, static_cast<int>(a.size()), 0)) fai(a[static_cast<size_t>(voce_)].second);
      break;
    }
    case Foglio::pronte: {
      const int n = static_cast<int>(elenco_.size()), vis = 15, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      const bool si = righe(n, VX + 8, VY, VW - 16, 27, vis, da);
      const auto q = elenco_[static_cast<size_t>(voce_)];
      if (si) { foglio_ = Foglio::voci; indossa(q.a, q.nome); if (q.casa) s_.segna("pronte/pronta:" + serie_.id + " " + q.nome, 0); di("indossata: " + Testi::di(q.nome)); break; }
      if (t.battuto("Delete") || t.colpo(Fonte::ovest)) {
        if (q.casa) { di("è scritta nel corredo dell'auto: non si può togliere"); break; }
        foglio_ = Foglio::domanda; domanda_ = "Togliere " + q.nome + "? Finisce nel cestino, dentro la cartella delle vesti: da lì si può riprendere.";
        risposte_ = {{"Sì, nel cestino", [this, q] { di(v_.cestina(q) ? q.nome + " è nel cestino" : "non si riesce a toglierla"); nome_.clear(); }}, {"No, resta", [] {}}};
        voce_ = 1;
      }
      break;
    }
    case Foglio::auto_: {
      const int n = static_cast<int>(garage_->size()), vis = 12, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (!righe(n, 300, 132, 360, 26, vis, da)) break;
      const Scheda& a = (*garage_)[static_cast<size_t>(voce_)];
      if (a.id == serie_.id) { di("è già quella su cui stai lavorando"); break; }
      const Veste q = ripulita(a, *Corredo::di(dati_, a.corpo), ora_);
      const auto porta = [this, a, q] { v_.riponi(a); v_.indossa(a, q, da_); s_.segna("vestite/auto:" + a.id, 0); di(a.breve + " è vestita allo stesso modo"); };
      foglio_ = Foglio::voci;
      if (v_.su(a).a.di_serie()) { porta(); break; }
      foglio_ = Foglio::domanda; domanda_ = a.breve + " ha già una sua veste. Cambiarla con questa? Quella di prima finisce nel cestino, dentro la cartella delle vesti.";
      risposte_ = {{"Sì, cambiala", porta}, {"No, resta com'è", [] {}}};
      voce_ = 1;
      break;
    }
    case Foglio::scrivi: {
      const auto togli = [&] { while (!testo_.empty() && (static_cast<unsigned char>(testo_.back()) & 0xC0) == 0x80) testo_.pop_back(); if (!testo_.empty()) testo_.pop_back(); };
      std::string nuovo;
      if (ammesse_.empty()) nuovo = t.testo; else for (const char c : maiuscole(t.testo)) if (ammesse_.find(c) != std::string::npos) nuovo += c;
      if (!nuovo.empty()) { if (intatto_) testo_.clear(); intatto_ = false; if (testo_.size() + nuovo.size() <= lettere_) testo_ += nuovo; }
      if (t.battuto("Backspace")) { if (intatto_) testo_.clear(); else togli(); intatto_ = false; }
      if (banco_.in_uso) {                         // col solo gamepad: su e giù cambiano la lettera, destra ne aggiunge una
        const std::string L = ammesse_.empty() ? "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -" : ammesse_;
        if (t.su || t.giu) { intatto_ = false; if (testo_.empty()) testo_ = L.substr(0, 1); else { const size_t i = L.find(maiuscole(testo_.substr(testo_.size() - 1))); togli(); testo_ += L[i == std::string::npos ? 0 : (i + (t.su ? 1 : L.size() - 1)) % L.size()]; } }
        if (t.destra && testo_.size() < lettere_) { intatto_ = false; testo_ += L[0]; }
        if (t.sinistra || t.colpo(Fonte::ovest)) { intatto_ = false; togli(); }
      }
      if (t.conferma || t.indietro) {
        if (s_.scrittura) s_.scrittura(false);
        foglio_ = Foglio::voci;
        while (!testo_.empty() && testo_.back() == ' ') testo_.pop_back();
        if (t.conferma) { const auto poi = poi_; poi(testo_); }
      }
      break;
    }
    case Foglio::domanda: {
      const int n = static_cast<int>(risposte_.size());
      if (t.indietro) { foglio_ = Foglio::voci; break; }
      if (righe(n, 206, 280, 548, 30, n, 0)) { const auto r = risposte_[static_cast<size_t>(voce_)].second; foglio_ = Foglio::voci; r(); }
      break;
    }
  }
  return true;
}

// ---- disegno -------------------------------------------------------------------------------------------------------
Tavolozza SchermoVeste::colora(const Tavolozza& base) const {
  Tavolozza t = base;
  // la carrozzeria prende subito la tinta che si sta scegliendo; il resto della tavolozza la segue quando ci si ferma
  const Tavolozza q = [&] { Tavolozza k; rampa_auto(k, in_mostra().colore); return k; }();
  for (int i = 0; i < 16; ++i) t.rgb[tinta(VERNICE, i)] = q.rgb[tinta(VERNICE, i)];
  for (int i = 0; i < 16; ++i) for (const Rampa r : CAMPIONI) t.rgb[tinta(r, i)] = 0;
  const auto c = campioni();
  const VoceVeste* v = scelta();
  for (size_t i = 0; i < c.size() && i < 16; ++i) t.rgb[tinta(CAMPIONI[0], static_cast<int>(i))] = rgb_auto(!c[i].colore.empty() ? c[i].colore : v->id == "tinta" ? serie_.colore : ora_.di("finitura") == "cangiante" ? "#2060c0" : "#fff0ec");
  for (int i = 0; i < 16; ++i) t.rgb[tinta(CAMPIONI[1], i)] = da_hsv(i * 24.0, 0.92, 0.95);      // il cerchio dei colori: sedici passi, l'ultimo torna al rosso
  for (int i = 0; i < 8; ++i) { t.rgb[tinta(CAMPIONI[2], i)] = da_hsv(hsv_.h, i / 7.0, std::max(0.35, hsv_.v)); t.rgb[tinta(CAMPIONI[2], 8 + i)] = da_hsv(hsv_.h, hsv_.s, i / 7.0); }
  return t;
}

std::string SchermoVeste::detto(const VoceVeste& v, const std::string& x) const {
  if (v.id == "tinta") {
    if (x.empty()) return "di serie";
    for (const auto& q : corredo_->tinte) if (q.colore == x) return q.nome;
    return "tua, " + x;
  }
  return detto_valore(v, x);
}

void SchermoVeste::disegna(Tela& t, const Scritte& sc, const Mostra& mostra) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  verniciando_ = mostra && !mostra(t, in_mostra(), vista_, AX, AY, AW, AH);
  t.cornice(AX, AY, AW, AH, tinta(GRIGIO, 6));
  const int dopo = f_.titolo.disegna(t, 24, 10, "CARROZZERIA", ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, dopo + 14, 18, serie_.nome, BIANCO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, LARGO - 16, 20, "cambia solo come si vede: fisica e primati restano quelli", SPENTO, Allinea::destra);
  if (verniciando_) { const int w = f_.piccolo.misura("si vernicia...") + 34; lastra(t, AX + 10, AY + 8, w, 20); for (int i = 0; i < 3; ++i) t.disco(AX + 21 + i * 6, AY + 18, 1.6 + 0.8 * std::sin(tempo_ * 9 - i), ORO); f_.piccolo.disegna(t, AX + 42, AY + 14, "si vernicia...", CHIARO); }
  // il cartellino sotto l'auto
  t.rettangolo(AX + 1, AY + AH - 22, AW - 2, 21, tinta(GRIGIO, 1));
  const bool pronte = foglio_ == Foglio::pronte && voce_ < static_cast<int>(elenco_.size());
  const size_t n = pronte ? elenco_[static_cast<size_t>(voce_)].a.v.size() : ora_.v.size();
  f_.medio.disegna(t, AX + 10, AY + AH - 16, serie_in_vista_ ? "di serie, per confronto" : pronte ? elenco_[static_cast<size_t>(voce_)].nome : nome_ora(), n && !serie_in_vista_ ? ORO : CHIARO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, AX + AW - 10, AY + AH - 14, n == 0 ? "com'è uscita dalla fabbrica" : std::to_string(n) + (n == 1 ? " voce cambiata" : " voci cambiate"), n ? CHIARO : SPENTO, Allinea::destra);
  if (foglio_ == Foglio::pronte) disegna_pronte(t);
  else {
    const int w = VW / static_cast<int>(REPARTI);
    for (size_t g = 0; g < REPARTI; ++g) {
      const int x = VX + static_cast<int>(g) * w, k = cambiate(static_cast<Reparto>(g));
      const bool q = g == reparto_, c = !reparti_[g].empty();
      sfondo(t, x, 42, w - 2, 24, q, !c);
      f_.piccolo.disegna(t, x + (w - 2) / 2, 50, SEGNI[g], q ? BIANCO : c ? CHIARO : tinta(GRIGIO, 5), Allinea::centro, NERO);
      if (k) t.rettangolo(x + 4, 62, std::min(w - 10, 5 * k), 2, ORO);      // un trattino per ogni voce cambiata
    }
    disegna_voci(t);
    for (const auto& z : bottoni(sc)) { sfondo(t, z.x, z.y, z.w, z.h, false, z.spenta); f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 7, z.testo, z.spenta ? tinta(GRIGIO, 5) : CHIARO, Allinea::centro, NERO); }
    disegna_scelte(t);
  }
  if (foglio_ == Foglio::azioni || foglio_ == Foglio::auto_ || foglio_ == Foglio::scrivi || foglio_ == Foglio::domanda) disegna_foglio(t, sc);
  if (avviso_t_ > 0) {
    const int l = std::min(LARGO - 48, std::max(260, f_.medio.misura(avviso_) + 32));
    t.rettangolo((LARGO - l) / 2 - 1, 501, l + 2, 26, NERO); t.sfuma((LARGO - l) / 2, 502, l, 24, ARANCIO, 6, 4);
    f_.medio.disegna(t, LARGO / 2, 509, avviso_, BIANCO, Allinea::centro);
    return;
  }
  const auto fam = [&](Fonte f) { return comandi::scritta(f, banco_.profilo()->famiglia); };
  const bool pad = sc.pad && banco_.profilo();
  const VoceVeste* v = scelta();
  std::string aiuto;
  if (foglio_ == Foglio::voci) aiuto = (pad ? fam(Fonte::lb) + " " + fam(Fonte::rb) : std::string("Tab")) + ": reparto     su e giù: voce     sinistra e destra: cambia     " + sc.conferma + (v && (v->che == Che::testo || v->che == Che::cifre) ? ": scrivi     " : ": scegli qui sotto     ") + (pad ? std::string("levetta destra") : std::string("mouse o , e .")) + ": gira l'auto     " + sc.indietro + ": fatto";
  else if (foglio_ == Foglio::scelte && v && v->che == Che::tinta) aiuto = "su e giù: barra     sinistra e destra: regola     " + sc.conferma + ": va bene     " + sc.indietro + ": lascia perdere";
  else if (foglio_ == Foglio::pronte) aiuto = sc.conferma + ": indossa     " + (pad ? fam(Fonte::ovest) : std::string("Canc")) + ": togli     " + sc.indietro + ": lascia perdere";
  else aiuto = sc.conferma + ": va bene     " + sc.indietro + ": lascia perdere";
  f_.piccolo.disegna(t, LARGO / 2, 508, aiuto, CHIARO, Allinea::centro);
}

void SchermoVeste::disegna_voci(Tela& t) {
  lastra(t, VX, VY, VW, RIGHE * ALTA + 10);
  const auto& r = reparti_[reparto_];
  const int n = static_cast<int>(r.size()), qui = static_cast<int>(riga_[reparto_]), da = std::clamp(qui - RIGHE / 2, 0, std::max(0, n - RIGHE));
  for (int k = 0; k < RIGHE && da + k < n; ++k) {
    const VoceVeste& v = voci_[r[static_cast<size_t>(da + k)]];
    const std::string& x = ora_.di(v.id);
    const int y = VY + 5 + k * ALTA;
    const bool q = da + k == qui;
    if (q) t.rettangolo(VX + 5, y, VW - 10, ALTA - 2, tinta(ARANCIO, foglio_ == Foglio::scelte ? 3 : 4));
    (f_.medio.misura(v.nome) > 150 ? f_.piccolo : f_.medio).disegna(t, VX + 12, y + 7, v.nome, q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    const std::string val = detto(v, x);
    int bx = VX + 172;
    const int bw = VX + VW - 24 - bx;
    const ColoreFisso* c = v.che == Che::colore ? colore_fisso(x) : nullptr;
    const bool pezza = c || x == "tinta" || (v.id == "tinta");
    if (pezza) { t.rettangolo(bx, y + 4, 18, 15, NERO); for (int j = 0; j < 13; ++j) for (int i = 0; i < 16; ++i) t.pixel(bx + 1 + i, y + 5 + j, c ? tono(c->tono.rampa, c->tono.chiaro + 0.9f - static_cast<float>(j) * 0.14f, i, j) : tono(VERNICE, 8.6f - static_cast<float>(j) * 0.14f, i, j)); }
    const int cx = pezza ? bx + 24 : bx, cw = pezza ? bw - 24 : bw;
    const Carattere& f = f_.medio.misura(val) > cw ? f_.piccolo : f_.medio;
    std::string s = Testi::di(val);
    const Testi::Fatto fatto;
    while (f.misura(s) > cw && s.size() > 4) { s.pop_back(); while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back(); }
    f.disegna(t, cx, y + 7, s, x.empty() ? BIANCO : ORO, Allinea::sinistra, NERO);
    if (q && v.che != Che::testo) { t.poligono({{bx - 12.0, y + 11.0}, {bx - 6.0, y + 6.0}, {bx - 6.0, y + 17.0}}, ORO); t.poligono({{VX + VW - 12.0, y + 11.0}, {VX + VW - 18.0, y + 6.0}, {VX + VW - 18.0, y + 17.0}}, ORO); }
  }
  if (n > RIGHE) { const int h = RIGHE * ALTA; t.rettangolo(VX + VW - 5, VY + 5, 3, h, tinta(GRIGIO, 2)); t.rettangolo(VX + VW - 5, VY + 5 + h * da / n, 3, h * RIGHE / n, tinta(GRIGIO, 8)); }
  lastra(t, VX, VY + RIGHE * ALTA + 16, VW, 86);
  if (const VoceVeste* v = scelta()) { f_.medio.disegna(t, VX + 14, VY + RIGHE * ALTA + 24, maiuscole(Testi::di(v->nome)), ORO, Allinea::sinistra, NERO); a_capo(t, f_.piccolo, VX + 14, VY + RIGHE * ALTA + 43, v->piu, VW - 28, CHIARO, 13); }
}

void SchermoVeste::disegna_scelte(Tela& t) {
  lastra(t, SX, SY, SW, SH);
  const VoceVeste* v = scelta();
  if (!v) return;
  const bool dentro = foglio_ == Foglio::scelte;
  if (dentro) t.cornice(SX, SY, SW, SH, ORO);
  const size_t ora = quale_ora();
  f_.medio.disegna(t, SX + 12, SY + 7, v->nome, CHIARO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, SX + SW - 12, SY + 7, detto(*v, ora_.di(v->id)), ORO, Allinea::destra, NERO);
  if (v->che == Che::testo || v->che == Che::cifre) {
    t.rettangolo(SX + 100, SY + 36, SW - 200, 52, NERO); t.cornice(SX + 100, SY + 36, SW - 200, 52, tinta(GRIGIO, 6));
    const std::string& x = ora_.di(v->id);
    f_.titolo.disegna(t, SX + SW / 2, SY + 50, x.empty() ? "—" : x, x.empty() ? SPENTO : BIANCO, Allinea::centro);
    f_.piccolo.disegna(t, SX + SW / 2, SY + 100, v->che == Che::cifre ? "sinistra e destra lo cambiano di uno; oppure si scrive" : "si scrive con la tastiera, o lettera per lettera col gamepad", SPENTO, Allinea::centro);
    return;
  }
  if (v->che == Che::tinta) {
    const auto c = campioni();
    for (size_t i = 0; i < c.size(); ++i) {
      const Zona z = casella(i);
      t.rettangolo(z.x, z.y, z.w, z.h, i == ora ? BIANCO : NERO);
      t.rettangolo(z.x + 2, z.y + 2, z.w - 4, z.h - 4, tinta(CAMPIONI[0], static_cast<int>(i)));
      if (!c[i].finitura.empty()) t.poligono({{z.x + z.w - 10.0, z.y + 2.0}, {z.x + z.w - 2.0, z.y + 2.0}, {z.x + z.w - 2.0, z.y + 10.0}}, tinta(GRIGIO, 14));      // un angolo chiaro: non è una lucida semplice
    }
    if (dentro && barra_ == 0) t.rettangolo(SX + 8, SY + 48, static_cast<int>(c.size()) * 34 - 2, 1, ORO);
    static const char* const NOMI[] = {"", "colore", "vivacità", "luce"};
    const double q[] = {0, hsv_.h / 359, hsv_.s, hsv_.v};
    for (int k = 1; k <= 3; ++k) {
      const Zona z = cursore(k);
      const bool su = dentro && barra_ == k;
      f_.piccolo.disegna(t, SX + 12, z.y + 1, NOMI[k], su ? ORO : CHIARO);
      t.rettangolo(z.x - 1, z.y - 1, z.w + 2, z.h + 2, su ? ORO : NERO);
      for (int i = 0; i < z.w; ++i) for (int j = 0; j < z.h; ++j) {      // sfumata a retino fra i campioni vicini
        const float u = static_cast<float>(i) / static_cast<float>(z.w - 1);
        const int passi = k == 1 ? 15 : 7, base = k == 3 ? 8 : 0;
        const int l = std::min(passi, static_cast<int>(u * static_cast<float>(passi) + retino(i, j)));
        t.pixel(z.x + i, z.y + j, tinta(k == 1 ? CAMPIONI[1] : CAMPIONI[2], base + l));
      }
      const int x = z.x + static_cast<int>(std::lround(std::clamp(q[k], 0.0, 1.0) * (z.w - 1)));
      t.rettangolo(x - 3, z.y - 3, 7, z.h + 6, NERO); t.rettangolo(x - 2, z.y - 2, 5, z.h + 4, BIANCO);
    }
    const bool su = dentro && barra_ == 4;
    t.rettangolo(SX + 436, SY + 50, 112, 34, su ? ORO : NERO);
    for (int j = 0; j < 32; ++j) for (int i = 0; i < 110; ++i) t.pixel(SX + 437 + i, SY + 51 + j, tono(VERNICE, 3.5f + static_cast<float>(i) * 0.09f + static_cast<float>(16 - j) * 0.05f, i, j));
    f_.piccolo.disegna(t, SX + 492, SY + 90, ora_.di(v->id).empty() ? "di serie" : e_tinta(ora_.di(v->id)) ? ora_.di(v->id) : detto(*v, ora_.di(v->id)), su ? ORO : CHIARO, Allinea::centro);
    f_.piccolo.disegna(t, SX + 12, SY + 110, "i primi sono i colori della casa; con le barre se ne fa uno proprio, e il codice si può scrivere", SPENTO);
    return;
  }
  for (size_t i = 0; i < v->fra.size(); ++i) {
    const Zona z = casella(i);
    if (!z.w) continue;
    const auto& s = v->fra[i];
    if (v->che == Che::colore) {
      t.rettangolo(z.x, z.y, z.w, z.h, i == ora ? BIANCO : NERO);
      if (const ColoreFisso* c = colore_fisso(s.id)) { for (int y = 2; y < z.h - 2; ++y) for (int x = 2; x < z.w - 2; ++x) t.pixel(z.x + x, z.y + y, tono(c->tono.rampa, c->tono.chiaro + 0.8f - static_cast<float>(y) * 0.05f, x, y)); }
      else if (s.id == "tinta") { for (int y = 2; y < z.h - 2; ++y) for (int x = 2; x < z.w - 2; ++x) t.pixel(z.x + x, z.y + y, tono(VERNICE, 9.2f - static_cast<float>(y) * 0.05f, x, y)); }
      else if (s.id == "fibra") { for (int y = 2; y < z.h - 2; ++y) for (int x = 2; x < z.w - 2; ++x) t.pixel(z.x + x, z.y + y, tinta(GRIGIO, ((x / 3 + y / 3) & 1) ? 2 : 4)); }
      else { t.rettangolo(z.x + 2, z.y + 2, z.w - 4, z.h - 4, tinta(GRIGIO, 3)); f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 14, "serie", CHIARO, Allinea::centro); }
      continue;
    }
    const bool q = i == ora;
    if (q) t.rettangolo(z.x, z.y, z.w, z.h, tinta(ARANCIO, 5));
    std::string x = Testi::di(s.id.empty() && v->reparto != Reparto::sua && v->reparto != Reparto::numero ? "di serie: " + s.nome : s.nome);
    if (s.nome == "di serie") x = Testi::di(s.nome);
    const Testi::Fatto fatto;
    if (f_.piccolo.misura(x) > z.w - 10) { while (f_.piccolo.misura(x + "...") > z.w - 10 && !x.empty()) { do x.pop_back(); while (!x.empty() && (static_cast<unsigned char>(x.back()) & 0xC0) == 0x80); } if (!x.empty() && static_cast<unsigned char>(x.back()) >= 0xC0) x.pop_back(); x += "..."; }
    f_.piccolo.disegna(t, z.x + 6, z.y + 4, x, q ? BIANCO : s.id.rfind("sua.", 0) == 0 ? ORO : CHIARO);      // in oro ciò che è solo suo
  }
  const size_t nc = colonne(), righe = (v->fra.size() + nc - 1) / nc;
  if (v->che == Che::scelta && righe > static_cast<size_t>(RIGHE_NOMI)) {
    const int h = RIGHE_NOMI * 16, tutte = static_cast<int>(righe), da = std::clamp(static_cast<int>(ora / nc) - RIGHE_NOMI / 2, 0, tutte - RIGHE_NOMI);
    t.rettangolo(SX + SW - 6, SY + 26, 3, h, tinta(GRIGIO, 2)); t.rettangolo(SX + SW - 6, SY + 26 + h * da / tutte, 3, h * RIGHE_NOMI / tutte, tinta(GRIGIO, 8));
  }
}

void SchermoVeste::disegna_pronte(Tela& t) {
  lastra(t, VX, 42, VW, 448);
  f_.grande.disegna(t, VX + 14, 48, "VESTI PRONTE", ORO, Allinea::sinistra, NERO);
  const int n = static_cast<int>(elenco_.size()), vis = 15, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
  for (int i = 0; i < vis && da + i < n; ++i) {
    const auto& q = elenco_[static_cast<size_t>(da + i)];
    const int y = VY + i * 27;
    const bool su = da + i == voce_;
    if (su) t.rettangolo(VX + 8, y, VW - 16, 25, tinta(ARANCIO, 5));
    { const std::string nome = q.casa ? Testi::di(q.nome) : q.nome; const Testi::Fatto fatto; f_.medio.disegna(t, VX + 18, y + 8, nome, su ? BIANCO : q.a == ora_ ? ORO : CHIARO, Allinea::sinistra, NERO); }      // i nomi dati da chi gioca non si traducono
    f_.piccolo.disegna(t, VX + VW - 18, y + 10, q.casa ? "della casa" : "tua", su ? CHIARO : q.casa ? SPENTO : tinta(VERDE, 11), Allinea::destra);
  }
  lastra(t, SX, SY, SW, SH);
  if (voce_ >= n) return;
  const auto& q = elenco_[static_cast<size_t>(voce_)];
  f_.grande.disegna(t, SX + 14, SY + 10, q.nome, BIANCO, Allinea::sinistra, NERO);
  const int y = a_capo(t, f_.medio, SX + 14, SY + 34, q.nota.empty() ? "Senza note." : q.nota, SW - 28, CHIARO, 16) + 6;
  int x = SX + 14, yy = y;                         // di che cosa è fatta
  for (const auto& v : voci_veste(serie_, *corredo_, q.a)) {
    if (q.a.di(v.id).empty() || v.che == Che::colore || yy > SY + SH - 14) continue;
    const std::string s = Testi::di(v.nome) + ": " + Testi::di(detto(v, q.a.di(v.id)));
    const Testi::Fatto fatto;
    const int w = f_.piccolo.misura(s) + 16;
    if (x + w > SX + SW - 10) { x = SX + 14; yy += 13; if (yy > SY + SH - 14) break; }
    f_.piccolo.disegna(t, x, yy, s, SPENTO); x += w;
  }
}

void SchermoVeste::disegna_foglio(Tela& t, const Scritte& sc) {
  for (int y = 0; y < 494; ++y) for (int x = 0; x < LARGO; ++x) { auto& c = t.riga(y)[x]; const auto r = static_cast<Rampa>(c >> 4); if (r != CHIOMA && r != ACQUA && r != CEMENTO) c = tono(r, static_cast<float>(c & 15) * 0.35f, x, y); else c = tinta(GRIGIO, 3); }
  if (foglio_ == Foglio::azioni) {
    const auto a = azioni();
    lastra(t, 290, 86, 380, 356);
    f_.titolo.disegna(t, 480, 94, "CARROZZERIA", ORO, Allinea::centro, NERO);
    for (size_t i = 0; i < a.size(); ++i) { const int y = 122 + static_cast<int>(i) * 28; const bool q = static_cast<int>(i) == voce_; if (q) t.rettangolo(300, y, 360, 26, tinta(ARANCIO, 5)); f_.medio.disegna(t, 480, y + 8, a[i].first, q ? BIANCO : CHIARO, Allinea::centro, NERO); }
    return;
  }
  if (foglio_ == Foglio::auto_) {
    const int n = static_cast<int>(garage_->size()), vis = 12, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
    lastra(t, 290, 86, 380, 372);
    f_.grande.disegna(t, 480, 100, "Su quale auto", ORO, Allinea::centro, NERO);
    for (int i = 0; i < vis && da + i < n; ++i) { const auto& s = (*garage_)[static_cast<size_t>(da + i)]; const int y = 132 + i * 26; const bool q = da + i == voce_; if (q) t.rettangolo(300, y, 360, 24, tinta(ARANCIO, 5)); f_.medio.disegna(t, 314, y + 7, s.breve, q ? BIANCO : s.id == serie_.id ? SPENTO : CHIARO, Allinea::sinistra, NERO); if (!v_.su(s).a.di_serie()) f_.piccolo.disegna(t, 650, y + 9, "ha già la sua", q ? CHIARO : SPENTO, Allinea::destra); }
    return;
  }
  lastra(t, 196, 150, 568, 240);
  if (foglio_ == Foglio::scrivi) {
    f_.grande.disegna(t, 216, 180, domanda_, ORO, Allinea::sinistra, NERO);
    t.rettangolo(216, 214, 528, 40, NERO); t.cornice(216, 214, 528, 40, tinta(GRIGIO, 6));
    if (intatto_) t.rettangolo(228, 224, f_.grande.misura(testo_) + 4, 20, tinta(BLU, 6));
    f_.grande.disegna(t, 230, 227, testo_ + (std::fmod(tempo_, 0.9) < 0.5 ? "_" : ""), BIANCO);
    f_.piccolo.disegna(t, 740, 240, std::to_string(testo_.size()) + "/" + std::to_string(lettere_), SPENTO, Allinea::destra);
    f_.piccolo.disegna(t, 216, 266, sc.pad ? "su e giù cambiano la lettera, destra ne aggiunge una, sinistra la toglie" : ammesse_.empty() ? "si scrive con la tastiera" : "si scrive con la tastiera; vuoto torna di serie", SPENTO);
  } else {
    a_capo(t, f_.medio, 222, 190, domanda_, 520, BIANCO, 18);
    for (size_t i = 0; i < risposte_.size(); ++i) { const int y = 280 + static_cast<int>(i) * 30; const bool q = static_cast<int>(i) == voce_; if (q) t.rettangolo(206, y, 548, 28, tinta(ARANCIO, 5)); f_.medio.disegna(t, 222, y + 9, risposte_[i].first, q ? BIANCO : CHIARO); }
  }
}
