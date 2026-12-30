#include "gioco.hpp"
#include "vetrina.hpp"
#include "cornici.hpp"
#include "gioco_assetto.hpp"
#include "gioco_veste.hpp"
#include "gioco_classifiche.hpp"
#include "gioco_schermo_campionato.hpp"
#include "gioco_comandi.hpp"
#include "gioco_editor.hpp"
#include "gioco_elenco.hpp"
#include "gioco_registro.hpp"
#include "gioco_replay.hpp"
#include "gioco_schermo_registro.hpp"
#include "gioco_schermo_scuola.hpp"
#include "gioco_schermo_mod.hpp"
#include "nucleo/assetto.hpp"
#include "nucleo/pacco.hpp"
#include "nucleo/salva.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ctime>
#include <random>
#include <sstream>

using namespace nucleo;
using namespace grafica;
using namespace cornici;

// ---- primati -------------------------------------------------------------------------------------------------------
Primati::Primati(std::string file) : file_(std::move(file)) {
  altre_ = leggi_righe(file_, [this](std::string r) {      // "PISTA AUTO TEMPO", dal fondo: fino alla 1.3.0 una pista poteva avere spazi nel nome
    const std::string quanto = ultima_parola(r), a = ultima_parola(r);
    double t = 0;
    if (r.empty() || !numero_vero(quanto, t) || t <= 0) return false;
    auto& q = t_[chiave_pista(r) + " " + a];
    if (q <= 0 || t < q) q = t;
    return true;
  });
}
double Primati::di(const std::string& p, const std::string& a) const { const auto i = t_.find(p + " " + a); return i == t_.end() ? 0 : i->second; }
std::pair<std::string, double> Primati::migliore(const std::string& p, Classe c) const {
  std::pair<std::string, double> m{"", 0};
  for (const auto& [k, t] : t_) {
    if (k.rfind(p + " ", 0) != 0 || t <= 0) continue;
    const std::string a = k.substr(p.size() + 1);
    const Classe q = a.find('~') != std::string::npos ? Classe::mod : a.back() == '*' ? Classe::assetto : Classe::serie;
    if (q == c && (m.second == 0 || t < m.second)) m = {a, t};
  }
  if (const size_t q = m.first.find_first_of("~*"); q != std::string::npos) m.first.resize(q);      // a chi legge basta la sigla
  return m;
}
bool Primati::segna(const std::string& p, const std::string& a, double t) {
  auto& q = t_[p + " " + a];
  if (q > 0 && q <= t) return false;
  q = t;
  if (file_.empty()) return true;
  std::string s;
  for (const auto& [k, v] : t_) if (v > 0) s += k + " " + std::to_string(v) + "\n";
  salva_file(file_, s + in_fondo(altre_));
  return true;
}

// ---- sfide ---------------------------------------------------------------------------------------------------------
Sfide::Sfide(std::string file) : file_(std::move(file)) {
  altre_ = leggi_righe(file_, [this](std::string r) {      // "SIGLA VINTE PERSE"
    const std::string perse = ultima_parola(r), vinte = ultima_parola(r);
    Conto c;
    if (r.empty() || !numero_intero(vinte, c.vinte) || !numero_intero(perse, c.perse) || c.vinte < 0 || c.perse < 0) return false;
    c_[r] = c;
    return true;
  });
}
void Sfide::segna(const std::string& p, bool vinta) {
  ++(vinta ? c_[p].vinte : c_[p].perse);
  if (file_.empty()) return;
  std::string s;
  for (const auto& [k, c] : c_) s += k + " " + std::to_string(c.vinte) + " " + std::to_string(c.perse) + "\n";
  salva_file(file_, s + in_fondo(altre_));
}

// ---- spettacolo ----------------------------------------------------------------------------------------------------
Spettacoli::Spettacoli(std::string file) : file_(std::move(file)) {
  altre_ = leggi_righe(file_, [this](std::string r) {      // "PISTA AUTO PUNTI MEDAGLIA"
    const std::string m = ultima_parola(r), punti = ultima_parola(r);
    Voto v;
    v.auto_ = ultima_parola(r);
    if (r.empty() || !numero_vero(punti, v.punti) || v.punti <= 0 || !numero_intero(m, v.medaglia) || v.medaglia < -1 || v.medaglia > 3) return false;
    auto& q = v_[chiave_pista(r) + " " + v.auto_];
    if (v.punti > q.punti) q = v;
    return true;
  });
}
Spettacoli::Voto Spettacoli::di(const std::string& p, const std::string& a) const { const auto i = v_.find(p + " " + a); return i == v_.end() ? Voto{} : i->second; }
Spettacoli::Voto Spettacoli::migliore(const std::string& p) const {
  Voto m;
  for (auto i = v_.lower_bound(p + " "); i != v_.end() && i->first.compare(0, p.size() + 1, p + " ") == 0; ++i) if (i->second.auto_.find('~') == std::string::npos && i->second.punti > m.punti) m = i->second;
  if (!m.auto_.empty() && m.auto_.back() == '*') m.auto_.pop_back();
  return m;
}
bool Spettacoli::segna(const std::string& p, const std::string& a, double punti, int medaglia) {
  auto& q = v_[p + " " + a];
  if (punti <= q.punti) return false;
  q = {punti, medaglia, a};
  if (file_.empty()) return true;
  std::string s;
  for (const auto& [k, v] : v_) if (v.punti > 0) s += k + " " + std::to_string(std::llround(v.punti)) + " " + std::to_string(v.medaglia) + "\n";
  salva_file(file_, s + in_fondo(altre_));
  return true;
}

// ---- fotografie ----------------------------------------------------------------------------------------------------
std::string file_foto(const std::string& cartella, std::string quando) {
  for (auto& c : quando) if (c == ' ') c = '_'; else if (c == ':') c = '-';
  const std::string base = cartella + "foto_" + quando;
  std::error_code e;
  std::string f = base + ".bmp";
  for (int i = 2; std::filesystem::exists(f, e); ++i) f = base + "_" + std::to_string(i) + ".bmp";
  return f;
}
void Gioco::fotografata(bool riuscita) {
  if (riuscita) registro_.conta("foto"); else { nota_ = "la fotografia non si riesce a salvare"; nota_t_ = 4; }
}

// ---- la vetrina ----------------------------------------------------------------------------------------------------

Gioco::Gioco(std::string dati, std::string piste, std::string primati, comandi::Banco* banco, Servizi servizi, const ConMod& mod)
    : dati_(std::move(dati)), cartella_piste_(std::move(piste)), casa_(primati.empty() ? "" : std::filesystem::path(primati).parent_path().string()), strati_(dati_), banco_(banco), servizi_(std::move(servizi)), f_(Caratteri::carica(strati_)), assetti_(casa_), vesti_(casa_), primati_(primati),
      sfide_(primati.empty() ? "" : (std::filesystem::path(primati).parent_path() / "sfide.txt").string()), spettacoli_(casa_.empty() ? "" : casa_ + "/spettacolo.txt"), nastri_(casa_), registro_(casa_), campionati_(casa_), quaderno_(casa_.empty() ? "" : casa_ + "/scuola.txt"), rivali_(TempiRivali::leggi(dati_ + "/tempi/rivali.txt")) {
  servizi_.conta = [this](const std::string& che, double quanto) { if (quanto > 0) registro_.conta(che, quanto); else registro_.segna(che); };
  if (!banco_) { banco_mio_ = std::make_unique<comandi::Banco>(dati_ + "/gamepad", casa_.empty() ? "" : casa_ + "/gamepad"); banco_ = banco_mio_.get(); }
  schermo_comandi_ = std::make_unique<SchermoComandi>(*banco_, f_);
  if (!primati.empty()) opzioni_ = (std::filesystem::path(primati).parent_path() / "opzioni.txt").string();
  { std::ifstream f(opzioni_); std::string l, k; int v = 0; while (std::getline(f, l)) { if (scelte_.leggi(l)) continue; std::istringstream r(l); if (!(r >> k >> v)) continue; if (k == "vita" && v >= 0 && v < 3) vita_ = v; if (k == "danni" && v >= 0 && v < 4) severita_ = static_cast<Severita>(v); if (k == "fantasma" && v >= 0 && v < 3) contro_ = static_cast<Contro>(v); if (k == "tempo" && v == 99) sorpresa_ = true; if (k == "tempo" && v >= 0 && v < Meteo::QUANTI) cielo_.che = static_cast<Meteo::Che>(v); if (k == "ora" && v >= 0 && v < Meteo::ORE) cielo_.ora = static_cast<Meteo::Ora>(v); } }
  { using impostazioni::V; vista_ = static_cast<Vista>(scelte_.di(V::vista)); aiuti_ = {scelte_.si(V::cambio), scelte_.si(V::abs), scelte_.si(V::trazione), scelte_.si(V::sterzo)}; }
  for (const auto& s : leggi_garage(strati_)) di_serie_["auto/" + s.id] = s.impronta();
  for (const auto& p : leggi_piloti(strati_)) di_serie_["piloti/" + p.id] = p.impronta();
  { const Scuola q(strati_); for (const auto& l : q.lezioni()) di_serie_["scuola/" + l.chiave] = l.impronta(); }
  archivio_ = std::make_unique<Archivio>(cartella_piste_, casa_, dati_ + "/stampi", dati_ + "/piste");
  leggi_tutto(strati_);                            // prima il gioco così com'è: se una mod non va, si resta qui
  if (garage_.empty()) throw std::runtime_error("nessuna auto in " + dati_ + "/auto");
  if (piste_.empty()) throw std::runtime_error("nessuna pista in " + cartella_piste_);
  if (const int i = std::max(archivio_->trova("PRIMO_GIRO"), archivio_->trova("DEFAULT")); i >= 0) pista_ = static_cast<size_t>(i);
  catalogo_ = std::make_unique<Catalogo>(dati_, mod.comprese, casa_, mod.senza);
  guasto_ = catalogo_->prudenza();
  if (registro_.vuoto()) {                         // la prima volta: i tempi e le sfide di prima contano già
    Contatori c;
    for (const auto& [k, v] : primati_.tutti()) {
      const size_t i = k.find(' ');
      std::string p = k.substr(0, std::min(i, k.find('%'))), a = i == std::string::npos ? "" : k.substr(i + 1);
      if (v <= 0 || a.empty() || a.find('~') != std::string::npos || k.find("%lento") != std::string::npos) continue;
      if (a.back() == '*') a.pop_back();
      ++c["primati"]; ++c["arrivi"]; ++c["corse"]; ++c["primati/pista:" + p]; ++c["arrivi/pista:" + p]; ++c["corse/pista:" + p]; ++c["arrivi/auto:" + a]; ++c["corse/auto:" + a];
    }
    for (const auto& [p, q] : sfide_.tutte()) if (p.find('~') == std::string::npos) { c["vinte"] += q.vinte; c["perse"] += q.perse; c["sfide"] += q.vinte + q.perse; c["sfide/pilota:" + p] += q.vinte + q.perse; c["vinte/pilota:" + p] += q.vinte; }
    if (!c.empty()) registro_.eredita(c);
  }
  ricarica();
  registro_.controlla();
}

namespace {
// com'era vestita l'auto di un replay: se il testo non si capisce, di serie
Veste veste_di(const Replay& r) { if (r.veste.empty()) return {}; try { return leggi_veste(r.veste, "nel replay").a; } catch (const std::exception&) { return {}; } }
}  // namespace

Gioco::~Gioco() { schermo_veste_.reset(); if (avanzamento_) avanzamento_->basta = true; finisci_tappa(); scrivi_corsa(); conserva(); if (catalogo_) sicuro(); }

void Gioco::leggi_tutto(const Strati& s) {
  auto garage = leggi_garage(s);
  auto piloti = leggi_piloti(s);
  std::vector<std::string> sigle;
  for (const auto& p : piloti) sigle.push_back(p.id);
  auto album = std::make_unique<Album>(s, sigle);
  auto caratteri = Caratteri::carica(s);
  Obiettivi obiettivi(s);
  Listino listino = Listino::leggi(s.file("spettacolo/listino.txt"));
  Scuola scuola(s);
  auto icone = std::make_unique<Icone>(s);
  if (garage.empty()) throw std::runtime_error("nessuna auto");
  carica_scenari(s);
  Testi::carica(s);
  { const std::string q = listino.impronta(); listino_mod_ = q == Listino::leggi(dati_ + "/spettacolo/listino.txt").impronta() ? "" : q; }
  listino_ = std::move(listino);
  scuola_ = std::move(scuola); schermo_scuola_.reset(); piante_scuola_.clear();
  registro_.obiettivi(std::move(obiettivi)); icone_ = std::move(icone); schermo_registro_.reset(); schermo_campionato_.reset(); schermo_classifiche_.reset(); griglia_.reset(); griglia_di_.clear();
  // da qui niente può più fallire: si scambia, e chi si era scelto resta scelto se c'è ancora
  const std::string a = scelta_ < garage_.size() ? garage_[scelta_].id : "COUN", r = rivale_ && rivale_ <= piloti_.size() ? piloti_[rivale_ - 1].id : "", sua = auto_sua_ >= 0 && static_cast<size_t>(auto_sua_) < garage_.size() ? garage_[static_cast<size_t>(auto_sua_)].id : "";
  const size_t riserva = garage_.empty() ? scelta_ : 0;
  garage_ = std::move(garage); piloti_ = std::move(piloti); album_ = std::move(album); f_ = std::move(caratteri); strati_ = s;
  scelta_ = std::min(riserva, garage_.size() - 1); rivale_ = 0; auto_sua_ = -1;
  for (size_t i = 0; i < garage_.size(); ++i) { if (garage_[i].id == a && riserva == 0) scelta_ = i; if (garage_[i].id == sua) auto_sua_ = static_cast<int>(i); }
  for (size_t i = 0; i < piloti_.size(); ++i) if (piloti_[i].id == r) rivale_ = i + 1;
  archivio_->strati(s);
  rileggi_piste(false);
  campionati_.rileggi(s);
  std::vector<std::string> pad;
  for (size_t i = 1; i < s.tutti().size(); ++i) pad.push_back(s.tutti()[i].cartella + "/gamepad");
  banco_->libreria.mod(pad); banco_->riassegna = true;
  if (editor_) { editor_->mod_cambiate(); editor_->quale_auto = scelta_; }
  schermo_assetto_.reset(); schermo_veste_.reset();
  assetti_.rileggi(); vesti_.rileggi();
  vetrina_ = std::make_unique<Vetrina>();
  rimonta();
}

void Gioco::rimonta() {
  const Scheda& s = garage_[scelta_];
  assetti_mia_ = assetti_.su(s).a;
  nome_assetto_ = assetti_.nome(s);
  mia_ = addosso(regola(s, assetti_mia_));
  nome_veste_ = mia_.veste.di_serie() ? "di serie" : vesti_.nome(s, *Corredo::di(strati_, s.corpo));
  vetrina_->scegli(mia_, strati_);
  cambiata_ = true;
}

void Gioco::apri_assetto() {
  if (!schermo_assetto_) schermo_assetto_ = std::make_unique<SchermoAssetto>(f_, assetti_, *banco_, servizi_);
  rimonta();
  schermo_assetto_->apri(garage_[scelta_], vetrina_->auto_.at(vetrina_->quale)->fianco(), garage_[scelta_].origine);
  ritorno_ = dove_;
  vai(Dove::assetto);
}

void Gioco::apri_veste() {
  if (!schermo_veste_) schermo_veste_ = std::make_unique<SchermoVeste>(f_, vesti_, *banco_, servizi_);
  rimonta();
  schermo_veste_->apri(garage_, scelta_, regola(garage_[scelta_], assetti_mia_), strati_);
  vetrina_->scegli(schermo_veste_->in_mostra(), strati_, true);
  vai(Dove::veste);
}

void Gioco::ricarica() {
  giro_mod_ = catalogo_->giro();
  const std::string uso = catalogo_->in_uso();
  if (uso == in_uso_) return;                      // le stesse mod, con gli stessi file
  catalogo_->rischio("i dati delle mod");
  try { leggi_tutto(catalogo_->strati()); in_uso_ = uso; }
  catch (const std::exception& e) { guasto_ = std::string("Le mod non si caricano, il gioco va avanti senza. ") + e.what(); leggi_tutto(Strati(dati_)); in_uso_ = uso; }
  catalogo_->scampato();
  if (schermo_mod_ && dove_ == Dove::mod) schermo_mod_->cornice(vetrina_->scena->tavolozza());
}

std::string Gioco::chiave_auto(const Scheda& s) const { const auto i = di_serie_.find("auto/" + s.id); const std::string q = s.impronta(); return i != di_serie_.end() && i->second == q ? s.id : s.id + "~" + q; }
std::string Gioco::chiave_pilota(const Stile& s) const { const auto i = di_serie_.find("piloti/" + s.id); const std::string q = s.impronta(); return i != di_serie_.end() && i->second == q ? s.id : s.id + "~" + q; }

void Gioco::apri_mod(const std::string& file) {
  if (!schermo_mod_) schermo_mod_ = std::make_unique<SchermoMod>(*catalogo_, f_, garage_, piloti_, *archivio_, *banco_, servizi_);
  guasto_.clear();
  vai(Dove::mod);
  schermo_mod_->cornice(vetrina_->scena->tavolozza());
  if (!file.empty()) schermo_mod_->ricevi(file);
}
bool Gioco::accogli(const std::vector<std::string>& file) {
  namespace fs = std::filesystem;
  std::error_code e;
  std::string est = maiuscole(fs::path(file.front()).extension().string());
  if (est == ".REPLAY") { elenco(); for (const auto& f : file) schermo_elenco_->ricevi(f); return true; }      // si tiene, e il cursore ci va sopra
  if (est == ".STUNTSMOD" || est == ".ZIP" || fs::is_directory(file.front(), e)) { apri_mod(file.front()); return true; }
  if (dove_ == Dove::cantiere || (est != ".TRK" && est != ".PISTA")) return false;
  costruisci(); editor_->ricevi(file);
  return true;
}

void Gioco::rileggi_piste(bool archivio) {
  const std::string era = pista_ < piste_.size() ? piste_[pista_].nome : "";
  std::map<std::string, Anteprima> prima;
  for (size_t i = 0; i < anteprime_.size(); ++i) if (anteprime_[i].pronta) prima[piste_[i].file + piste_[i].chiave] = std::move(anteprime_[i]);
  if (archivio) archivio_->rileggi();
  piste_ = archivio_->voci();
  anteprime_.assign(piste_.size(), {});
  for (size_t i = 0; i < piste_.size(); ++i) if (const auto k = prima.find(piste_[i].file + piste_[i].chiave); k != prima.end()) anteprime_[i] = std::move(k->second);
  const int i = archivio_->trova(era);
  pista_ = i >= 0 ? static_cast<size_t>(i) : std::min(pista_, piste_.empty() ? 0 : piste_.size() - 1);
}
bool Gioco::scrive() const { return (dove_ == Dove::cantiere && editor_->foglio() == SchermoEditor::Foglio::scrivi) || (dove_ == Dove::mod && schermo_mod_->scrive()) || (dove_ == Dove::assetto && schermo_assetto_->scrive()) || (dove_ == Dove::veste && schermo_veste_->scrive()) || (dove_ == Dove::elenco && schermo_elenco_->scrive()) || (dove_ == Dove::campionato && schermo_campionato_->scrive()); }
void Gioco::costruisci(const std::string& pista) {
  if (!editor_) editor_ = std::make_unique<SchermoEditor>(*archivio_, f_, garage_, *banco_, servizi_);
  editor_->quale_auto = scelta_;
  if (!pista.empty() && !editor_->apri(pista)) throw std::runtime_error("nessuna pista di nome " + pista);
  vai(Dove::cantiere);
}

const Tavolozza& Gioco::tavolozza() const {
  if (dove_ == Dove::cielo) if (const Tavolozza* q = tavolozza_cielo()) return *q;
  if (dove_ == Dove::avversario) return cornice_;
  if (dove_ == Dove::cantiere) return editor_->tavolozza();
  if (dove_ == Dove::veste) { static Tavolozza q; q = schermo_veste_->colora(vetrina_->scena->tavolozza()); return q; }
  if (dove_ == Dove::mod) return schermo_mod_->tavolozza();
  return corsa_ && (dove_ == Dove::gara || dove_ == Dove::pausa || dove_ == Dove::replay) ? corsa_->regia->tavolozza() : vetrina_->scena->tavolozza();
}

void Gioco::cambia_danni(int verso) {
  severita_ = static_cast<Severita>((static_cast<int>(severita_) + verso + 4) % 4);
  if (corsa_) { corsa_->gara->severita(severita_); if (corsa_->duello) corsa_->duello->lui.severita(severita_); }
  scrivi_opzioni();
}
void Gioco::scrivi_opzioni() const {
  if (opzioni_.empty()) return;
  std::ostringstream f;
  f << "vita " << vita_ << "\ndanni " << static_cast<int>(severita_) << "\nfantasma " << static_cast<int>(contro_ == Contro::scelto ? Contro::mio : contro_) << "\ntempo " << (sorpresa_ ? 99 : static_cast<int>(cielo_.che)) << "\nora " << static_cast<int>(cielo_.ora) << '\n' << scelte_.scrivi();
  salva_file(opzioni_, f.str(), Disco::lascia);      // cambiano anche mentre si guida
}

namespace { std::uint32_t firma_di(const std::vector<std::uint8_t>& trk) { return crc32(std::string(trk.begin(), trk.end())); } }
namespace { enum Titolo { T_GARAGE, T_SUBITO, T_CAMPIONATO, T_SCUOLA, T_CANTIERE, T_REPLAY, T_CLASSIFICHE, T_REGISTRO, T_DEMO, T_IMPOSTAZIONI, T_MOD, T_ESCI, T_QUANTE }; }
namespace { enum Pausa { P_CONTINUA, P_DACCAPO, P_RIVEDI, P_FANTASMA, P_RAPPORTO, P_DANNI, P_VITA, P_ASSETTO, P_CIELO, P_RITMO, P_IMPOSTAZIONI, P_RITIRO, P_ESCI }; }
namespace { constexpr const char* VITA_DETTA[3] = {"Pubblico e animali: nessuno", "Pubblico e animali: pochi", "Pubblico e animali: tutti"}; }
void Gioco::cambia_vita(int verso) { vita_ = (vita_ + verso + 3) % 3; if (corsa_) corsa_->regia->vita().quanto = vita_; scrivi_opzioni(); }
std::vector<std::pair<std::string, int>> Gioco::voci_pausa() const {
  if (corsa_ && !corsa_->camp.empty()) {           // una tappa non si aggiusta a metà: niente cambi di danni, d'assetto o di tempo
    std::vector<std::pair<std::string, int>> v = {{"Continua", P_CONTINUA}};
    const auto i = campionati_.stagioni().find(corsa_->camp);
    if (i != campionati_.stagioni().end() && corsa_->gara->fase != Fase::arrivo && i->second.si_parte()) v.emplace_back(i->second.ripartenze < 0 ? std::string("Ricomincia") : "Ricomincia, ne hai " + std::to_string(i->second.ripartenze), P_DACCAPO);
    v.insert(v.end(), {{"Rivedi", P_RIVEDI}, {"Rapporto dei danni", P_RAPPORTO}, {VITA_DETTA[vita_], P_VITA}, {"Impostazioni", P_IMPOSTAZIONI}});
    if (corsa_->gara->fase != Fase::arrivo) { v.emplace_back(sicuro_ritiro_ ? "Sicuro? Sono zero punti" : "Ritirati", P_RITIRO); v.emplace_back("Lascia per adesso", P_ESCI); }
    return v;
  }
  if (corsa_ && corsa_->lezione) return {{"Continua", P_CONTINUA}, {"Ricomincia", P_DACCAPO}, {"Rivedi", P_RIVEDI}, {"Rapporto dei danni", P_RAPPORTO}, {VITA_DETTA[vita_], P_VITA}, {"Velocità di gioco: " + std::to_string(scelte_.di(impostazioni::V::velocita)) + "%", P_RITMO}, {"Impostazioni", P_IMPOSTAZIONI}, {"Torna alla scuola", P_ESCI}};
  std::vector<std::pair<std::string, int>> v = {{"Continua", P_CONTINUA}, {"Ricomincia", P_DACCAPO}, {"Rivedi", P_RIVEDI}};
  if (corsa_ && corsa_->regia->fantasma()) v.emplace_back(vedi_fantasma_ ? "Fantasma: sì" : "Fantasma: no", P_FANTASMA);
  v.emplace_back("Rapporto dei danni", P_RAPPORTO);
  v.emplace_back(std::string("Danni: ") + nome(severita_), P_DANNI);
  v.emplace_back(VITA_DETTA[vita_], P_VITA);
  if (!demo_ && !prova_ && corsa_ && !corsa_->da_file) { v.emplace_back("Assetto", P_ASSETTO); v.emplace_back("Ora e tempo", P_CIELO); }
  v.emplace_back("Velocità di gioco: " + std::to_string(scelte_.di(impostazioni::V::velocita)) + "%", P_RITMO);
  v.emplace_back("Impostazioni", P_IMPOSTAZIONI);
  v.emplace_back(prova_ ? "Torna al cantiere" : corsa_ && !corsa_->torna.empty() ? "Torna al campionato" : "Esci", P_ESCI);
  return v;
}

void Gioco::apri_comandi(Dove ritorno) { ritorno_ = ritorno; schermo_comandi_ = std::make_unique<SchermoComandi>(*banco_, f_); dove_ = Dove::comandi; luce_ = 0; }

void Gioco::vai(Dove d) {
  dove_ = d; luce_ = 0; voce_ = 0;
  if (d == Dove::avversario) incornicia();
}

void Gioco::incornicia() {
  cornice_ = vetrina_->scena->tavolozza();
  if (rivale_ == 0) return;
  if (const Immagine* m = album_->grande(piloti_[rivale_ - 1].id)) std::copy_n(m->rgb.begin() + PRIMO_COLORE, COLORI_RITRATTO, cornice_.rgb.begin() + PRIMO_COLORE);
}

void Gioco::parti(const std::string& pista, const std::string& a, bool demo, const std::string& pilota, const std::string& sua) {
  const int i = archivio_->trova(pista);
  if (i < 0) throw std::runtime_error("nessuna pista di nome " + pista);
  pista_ = static_cast<size_t>(i);
  const auto& v = piste_[pista_];
  anteprima(pista_);                               // per sapere che tempo può fare, lì
  lancia({Archivio::apri(v.file).trk(), v.titolo, v.chiave, a, pilota, sua, demo, false, false, {}, !v.mia && v.mod.empty(), std::exchange(demo_a_sorpresa_, false) ? sorteggia(anteprima(pista_).scenario) : sorpresa_ ? sorteggia(anteprima(pista_).scenario) : cielo_qui(), !demo && sorpresa_, "", "", false, nullptr});
}
void Gioco::lancia(const Avvio& a) {
  scrivi_corsa(); conserva();                      // quella di prima, finché si sa ancora che corsa era
  rivale_ = 0; auto_sua_ = -1;
  for (size_t i = 0; i < piloti_.size(); ++i) if (piloti_[i].id == a.pilota) rivale_ = i + 1;
  if (!a.pilota.empty() && rivale_ == 0) throw std::runtime_error("nessun avversario con la sigla " + a.pilota);
  for (size_t i = 0; i < garage_.size(); ++i) if (garage_[i].id == a.sua) auto_sua_ = static_cast<int>(i);
  for (size_t i = 0; i < garage_.size(); ++i) if (garage_[i].id == a.auto_) scelta_ = i;
  demo_ = a.demo; prova_ = a.prova; dal_via_ = !a.da_li;
  if (&a != &ultimo_) ultimo_ = a;
  rimonta();
  // l'assetto è di chi gioca, e solo per le sue corse: la dimostrazione, le prove del cantiere e gli avversari hanno l'auto di serie
  const bool sua_regolata = !a.demo && !a.prova && !a.di_serie && !assetti_mia_.di_serie();
  if (a.prova) registro_.conta("prove_pista");
  schermo_replay_.reset(); corsa_.reset();
  in_arrivo_ = a.nome;
  in_arrivo_auto_ = garage_[scelta_].nome;
  in_arrivo_contro_ = rivale_ ? "contro " + piloti_[rivale_ - 1].nome + " su " + garage_[auto_sua_ < 0 ? scelta_ : static_cast<size_t>(auto_sua_)].breve : "";
  avanzamento_.reset();
  nastri_.aspetta();                               // il fantasma potrebbe essere ancora in scrittura
  const std::string fantasma = a.pilota.empty() && !demo_ && !prova_ && a.camp.empty() && !a.lezione ? file_fantasma(con_meteo(a.chiave, a.meteo)) : "";
  vai(Dove::carico);
  const Stile* st = rivale_ ? &piloti_[rivale_ - 1] : nullptr;
  if (catalogo_->attive()) { catalogo_->rischio(garage_[scelta_].nome + " su " + a.nome); protetta_ = true; }
  const Scheda s2 = vestita(garage_[auto_sua_ < 0 ? scelta_ : static_cast<size_t>(auto_sua_)], st ? st->veste : Veste{});      // con la livrea dell'avversario
  if (!a.demo && !a.lezione && !mia_.veste.di_serie()) { registro_.conta("corse_vestite"); registro_.conta("corse_vestite/auto:" + garage_[scelta_].id); }
  arriva_ = std::async(std::launch::async, [a, s = a.demo ? garage_[scelta_] : sua_regolata ? mia_ : addosso(garage_[scelta_]), as = sua_regolata ? assetti_mia_ : Assetto{}, na = sua_regolata ? nome_assetto_ : "", k = chiave_auto(garage_[scelta_]) + (sua_regolata ? "*" : ""), s2, st, dati = strati_, ca = &f_, al = album_.get(), fantasma, garage = garage_, serie = garage_[scelta_]] {
    auto c = std::make_unique<Corsa>();
    c->chiave = a.lezione ? "" : con_meteo(a.chiave, a.meteo); c->chiave_auto = k; c->lezione = a.lezione;
    c->carta.meteo = a.meteo; c->a_sorpresa = a.sorpresa; c->camp = a.camp; c->torna = a.torna;
    Regole regole;
    regole.meteo = a.meteo; c->assetto = as; c->nome_assetto = na;
    c->pista = Pista::costruisci(a.trk, a.nome);
    c->via = Percorso::traccia(c->pista);
    if (!c->via.chiuso) c->via.via.clear();        // aperta: si guida lo stesso, ma senza cronometro né navigatore
    c->carta.seme = std::random_device{}();
    if (st) { c->duello = std::make_unique<Duello>(c->pista, c->via, s, s2, *st, c->carta.seme, regole); c->gara = &c->duello->io; }
    else { c->sola = std::make_unique<Gara>(c->pista, c->via, s, regole); c->gara = c->sola.get(); }
    if (a.da_li) c->gara->parti_da(a.dove);
    c->pilota = std::make_unique<Pilota>(c->via, c->gara->auto_.scheda(), 0.82, a.meteo);
    c->regia = std::make_unique<Regia>(c->pista, c->via, *c->gara, dati, *ca, c->duello.get(), al);
    c->ripresa = std::make_unique<Ripresa>(Campo{c->sola.get(), c->duello.get()});
    // la carta: ciò che serve a rifare la corsa altrove
    auto& q = c->carta;
    q.pista = a.chiave.empty() ? Archivio::nome_di_file(a.nome) : a.chiave; q.titolo = a.nome; q.firma = firma_di(a.trk);
    q.auto_ = s.id; q.nome_auto = s.nome; q.chiave_auto = k; q.impronta_auto = serie.impronta(); q.assetto = na;
    if (st) { q.pilota = st->id; q.nome_pilota = st->nome; q.sua = s2.id; q.nome_sua = s2.nome; q.impronta_sua = s2.impronta(); }
    q.dimostrazione = a.demo; q.versione = STUNTS_VERSIONE;
    if (!na.empty()) c->assetto_testo = scrivi_assetto(serie, {na, serie.id, "", as, {}});
    if (!s.veste.di_serie()) c->veste_testo = scrivi_veste({"", s.id, "", s.veste});
    if (!a.originale) c->trk = a.trk;
    c->da_li = a.da_li;
    if (!fantasma.empty()) try {
      const Replay r = Nastri::leggi(fantasma);
      const auto i = std::find_if(garage.begin(), garage.end(), [&](const Scheda& x) { return x.id == r.carta.auto_; });
      if (r.carta.firma != q.firma) c->nota = "la pista è cambiata: il fantasma di prima non vale più";
      else if (i != garage.end() && !r.mia.vuota()) c->regia->metti_fantasma(std::make_shared<Fantasma>(r.mia, r.carta.tempo), vestita(r.assetto.empty() ? *i : regola(*i, leggi_assetto(r.assetto, *i).a), veste_di(r)), dati, i->breve + " " + tempo_testo(r.carta.tempo));
    } catch (const std::exception&) { c->nota = "il fantasma non si legge: si corre senza"; }
    return c;
  });
}

// ---- replay e fantasma ---------------------------------------------------------------------------------------------
std::string Gioco::file_fantasma(const std::string& chiave) {
  if (chiave.empty() && contro_ != Contro::scelto) return "";
  std::error_code e;
  std::string f;
  if (contro_ == Contro::scelto && contro_pista_ == chiave) f = contro_file_;
  else if (contro_ == Contro::mio || contro_ == Contro::scelto) f = nastri_.primato(chiave, chiave_mia());
  else if (contro_ == Contro::pista) f = nastri_.migliore(chiave);
  return !f.empty() && std::filesystem::exists(f, e) ? f : "";
}

std::shared_ptr<const Replay> Gioco::componi() const {
  const Gara& g = *corsa_->gara;
  auto r = std::make_shared<Replay>();
  r->carta = corsa_->carta; r->assetto = corsa_->assetto_testo; r->veste = corsa_->veste_testo; r->trk = corsa_->trk;
  auto& q = r->carta;
  q.tempo = g.fase == Fase::arrivo ? g.tempo_finale : 0; q.penalita = g.penalita; q.massima = g.velocita_massima; q.rimesse = g.rimesse;
  if (const Duello* d = corsa_->duello.get()) { q.vinta = d->esito() == Esito::vinta; q.persa = d->esito() == Esito::persa; }
  q.data = Registro::adesso().substr(0, 16); q.durata = corsa_->ripresa->passi() * PASSO; q.impronta = corsa_->ripresa->impronta();
  r->nastro = corsa_->ripresa->nastro(); r->mia = corsa_->ripresa->mia(); r->sua = corsa_->ripresa->sua();
  return r;
}

// Dopo il traguardo il nastro va avanti ancora qualche secondo: si conserva quando si ferma, o quando si va via.
void Gioco::conserva() {
  if (!corsa_ || !corsa_->ripresa || corsa_->conservata || !vale() || corsa_->da_file || corsa_->chiave.empty() || corsa_->ripresa->aperta() || corsa_->gara->fase != Fase::arrivo || rallentata()) return;      // un tempo al rallentatore non prende il posto di uno vero
  corsa_->conservata = true;
  const auto r = componi();
  if (!nastri_.conserva(r) || corsa_->duello) return;
  // da adesso si corre contro questa
  const Fantasma* f = corsa_->regia->fantasma();
  if (contro_ == Contro::mio || (contro_ == Contro::pista && (!f || f->finale() > r->carta.tempo)))
    corsa_->regia->metti_fantasma(std::make_shared<Fantasma>(r->mia, r->carta.tempo), corsa_->gara->auto_.scheda(), strati_, corsa_->gara->auto_.scheda().breve + " " + tempo_testo(r->carta.tempo));
}

void Gioco::rivedi(std::uint32_t passo) {
  if (!corsa_ || !corsa_->ripresa || corsa_->ripresa->passi() < 60) { avviso("non c'è ancora niente da rivedere"); return; }
  if (!corsa_->da_file || !corsa_->intera) { conserva(); corsa_->intera = componi(); }
  torna_replay_ = dove_;
  SchermoReplay::Che q;
  q.titolo = corsa_->carta.titolo + ", " + corsa_->gara->auto_.scheda().breve + (corsa_->duello ? " contro " + corsa_->duello->stile().nome : "");
  q.da = passo; q.nota = corsa_->nota;
  if (nastri_.scrivibile() && !corsa_->da_li) q.salva = [this]() -> std::string {
    try {
      Replay r = *corsa_->intera;
      const std::string n = r.carta.titolo + " " + corsa_->gara->auto_.scheda().breve + (r.carta.tempo > 0 ? " " + tempo_testo(r.carta.tempo) : "");
      nastri_.salva(std::move(r), n);
      return "tenuta fra i replay: " + n;
    } catch (const std::exception& e) { return e.what(); }
  };
  visto_ = 0;
  schermo_replay_ = std::make_unique<SchermoReplay>(*corsa_->ripresa, *corsa_->regia, Campo{corsa_->sola.get(), corsa_->duello.get()}, f_, *banco_, vista_replay_, std::move(q));
  cambiata_ = true; accumulo_ = 0;
  vai(Dove::replay);
}

void Gioco::chiudi_replay(bool guida) {
  vista_replay_ = corsa_->regia->vista;
  if (guida && !corsa_->camp.empty()) { guida = false; avviso("in campionato non si torna indietro"); }
  if (guida && corsa_->ripresa->continua()) {      // ciò che veniva dopo non c'è più: è un'altra corsa
    scrivi_corsa();                                // quella guidata fin qui resta nel registro; il seguito non conta
    if (demo_) { demo_ = false; corsa_->regia->dimostrazione = false; }
    corsa_->vale = false; corsa_->conservata = true; corsa_->carta.ripresa = true; corsa_->carta.dimostrazione = false; corsa_->intera.reset();
    registrato_ = segnata_ = corsa_->gara->fase == Fase::arrivo;
    corsa_->regia->bilancio.clear(); corsa_->regia->rivedibile = true;
    corsa_->pilota->ripresa();
    if (!corsa_->lezione) aiuti_ = corsa_->gara->auto_.aiuti; else corsa_->gara->auto_.aiuti = aiuti_ora();
    corsa_->maestro.reset();
    if (corsa_->lezione) corsa_->gara->severita(severita_); else severita_ = corsa_->gara->auto_.danni.severita;
    { using impostazioni::V; scelte_.metti(V::cambio, aiuti_.cambio_automatico); scelte_.metti(V::abs, aiuti_.antibloccaggio); scelte_.metti(V::trazione, aiuti_.antislittamento); scelte_.metti(V::sterzo, aiuti_.sterzo_assistito); }
    corsa_->regia->giuria = nullptr;               // ha visto un'altra corsa: su questa non dà punti
    schermo_replay_->chiudi(); schermo_replay_.reset();
    corsa_->regia->vista = vista_; corsa_->regia->salta();
    attesa_ = 2.5; accumulo_ = 0; cambiata_ = true;
    vai(Dove::gara);
    return;
  }
  schermo_replay_->chiudi(); schermo_replay_.reset();
  corsa_->regia->vista = vista_; corsa_->regia->salta();
  cambiata_ = true; accumulo_ = 0;
  if (corsa_->da_file && corsa_->vale) { corsa_.reset(); elenco(); return; }      // era solo da guardare
  const int era = voce_;
  vai(torna_replay_);
  luce_ = 1; voce_ = era;
}

void Gioco::elenco(const std::string& file) {
  if (!schermo_elenco_) schermo_elenco_ = std::make_unique<SchermoElenco>(nastri_, f_, *banco_, servizi_);
  schermo_elenco_->rileggi(file);
  vai(Dove::elenco);
}

bool Gioco::sfida(const std::string& file) {
  try {
    const Replay r = Nastri::leggi(file);
    if (r.carta.tempo <= 0) throw std::runtime_error("non è arrivata al traguardo: non c'è un tempo da battere");
    if (std::none_of(garage_.begin(), garage_.end(), [&](const Scheda& s) { return s.id == r.carta.auto_; })) throw std::runtime_error("manca l'auto " + r.carta.nome_auto + ": forse era di una mod");
    Avvio a{r.trk, r.carta.titolo, "", r.carta.auto_, "", "", false, false, false, {}, false, r.carta.meteo, false, "", "", false, nullptr};
    for (size_t i = 0; i < piste_.size(); ++i) {   // se fra le piste c'è, il tempo conta
      if (piste_[i].chiave != r.carta.pista) continue;
      const auto trk = Archivio::apri(piste_[i].file).trk();
      if (firma_di(trk) != r.carta.firma) continue;
      a.trk = trk; a.nome = piste_[i].titolo; a.chiave = piste_[i].chiave; a.originale = !piste_[i].mia && piste_[i].mod.empty();
      pista_ = i;
    }
    if (a.trk.empty()) throw std::runtime_error("la pista " + r.carta.titolo + " non c'è, oppure non è più la stessa");
    contro_ = Contro::scelto; contro_file_ = file; contro_pista_ = con_meteo(a.chiave, a.meteo); cielo_ = a.meteo; sorpresa_ = false; vedi_fantasma_ = true;
    lancia(a);
    return true;
  } catch (const std::exception& e) { elenco(file); schermo_elenco_->di(e.what(), 8); return false; }
}

bool Gioco::guarda(const std::string& file) {
  try {
    auto r = std::make_shared<const Replay>(Nastri::leggi(file));
    const auto& q = r->carta;
    std::vector<std::uint8_t> trk = r->trk;
    if (trk.empty()) {
      for (const auto& p : piste_) if (p.chiave == q.pista && trk.empty()) { auto k = Archivio::apri(p.file).trk(); if (firma_di(k) == q.firma) trk = std::move(k); }
      if (trk.empty()) throw std::runtime_error("la pista " + q.titolo + " non c'è, oppure non è più la stessa");
    }
    const auto auto_di = [&](const std::string& id, const std::string& n) { for (const auto& s : garage_) if (s.id == id) return s; throw std::runtime_error("manca l'auto " + n + ": forse era di una mod"); };
    const Scheda serie = auto_di(q.auto_, q.nome_auto), s2_ = q.pilota.empty() ? serie : auto_di(q.sua, q.nome_sua);
    const Scheda s = vestita(r->assetto.empty() ? serie : regola(serie, leggi_assetto(r->assetto, serie).a), veste_di(*r));
    const Stile* st = nullptr;
    for (const auto& p : piloti_) if (p.id == q.pilota) st = &p;
    const Scheda s2 = vestita(s2_, st ? st->veste : Veste{});
    if (!st && !q.pilota.empty()) throw std::runtime_error("manca l'avversario " + q.nome_pilota + ": forse era di una mod");
    scrivi_corsa(); conserva();
    schermo_replay_.reset(); corsa_.reset();
    demo_ = prova_ = false; dal_via_ = true;
    in_arrivo_ = q.titolo; in_arrivo_auto_ = serie.nome; in_arrivo_contro_ = st ? "contro " + st->nome + " su " + s2.breve : "";
    avanzamento_ = std::make_shared<Avanzamento>();
    vai(Dove::carico);
    arriva_ = std::async(std::launch::async, [r, trk, s, s2, serie, st, av = avanzamento_, dati = strati_, ca = &f_, al = album_.get()] {
      auto c = std::make_unique<Corsa>();
      c->da_file = true; c->conservata = true; c->intera = r; c->carta = r->carta; c->assetto_testo = r->assetto; c->veste_testo = r->veste; c->trk = r->trk; c->nome_assetto = r->carta.assetto; c->chiave_auto = r->carta.chiave_auto;
      c->pista = Pista::costruisci(trk, r->carta.titolo);
      c->via = Percorso::traccia(c->pista);
      if (!c->via.chiuso) c->via.via.clear();
      Regole regole;
      regole.meteo = r->carta.meteo;
      if (st) { c->duello = std::make_unique<Duello>(c->pista, c->via, s, s2, *st, r->carta.seme, regole); c->gara = &c->duello->io; }
      else { c->sola = std::make_unique<Gara>(c->pista, c->via, s, regole); c->gara = c->sola.get(); }
      c->pilota = std::make_unique<Pilota>(c->via, c->gara->auto_.scheda(), 0.82, r->carta.meteo);
      c->ripresa = std::make_unique<Ripresa>(Campo{c->sola.get(), c->duello.get()});
      const bool bene = c->ripresa->ripercorri(r->nastro, r->mia, r->sua, r->carta.impronta, r->carta.tempo, [&](double fatto) { av->quanto = static_cast<float>(fatto); return !av->basta; });
      if (av->basta) return std::unique_ptr<Corsa>();
      if (!bene) c->nota = serie.impronta() != r->carta.impronta_auto ? "quest'auto da allora è cambiata: si vede dov'era, ma non i danni" : "il gioco da allora è cambiato: si vede dov'era l'auto, ma non i danni";
      c->regia = std::make_unique<Regia>(c->pista, c->via, *c->gara, dati, *ca, c->duello.get(), al);
      c->regia->rivedibile = true;
      return c;
    });
    return true;
  } catch (const std::exception& e) { elenco(file); schermo_elenco_->di(e.what(), 8); return false; }
}

bool Gioco::suona() const { return corsa_ && (dove_ == Dove::gara ? attesa_ <= 0 : dove_ == Dove::replay && schermo_replay_->suona()); }
const Gara* Gioco::seguita() const { return !corsa_ ? nullptr : corsa_->duello && corsa_->regia->segue_lui ? &corsa_->duello->lui : corsa_->gara; }
const Gara* Gioco::altra() const { return !corsa_ || !corsa_->duello ? nullptr : corsa_->regia->segue_lui ? &corsa_->duello->io : &corsa_->duello->lui; }

const Anteprima& Gioco::anteprima(size_t i) {
  Anteprima& a = anteprime_[i];
  if (a.pronta) return a;
  return a = fai_anteprima(piste_[i].file, piste_[i].titolo);
}
Anteprima fai_anteprima(const std::string& file, const std::string& titolo) {
  Anteprima a;
  a.pronta = true;
  const Pista p = Pista::costruisci(Archivio::apri(file).trk(), titolo);
  const Percorso v = Percorso::traccia(p);
  a.scenario = p.scenario; a.lunghezza = v.lunghezza; a.salti = static_cast<int>(v.salti.size()); a.difetto = v.difetto;
  a.celle.assign(p.celle.begin(), p.celle.end()); a.terreni.assign(p.terreni.begin(), p.terreni.end());
  Tipo prima = Tipo::rettilineo;
  for (const auto& q : v.via) {
    a.via.push_back({static_cast<float>(q.c.x / (LATO * CELLA)), static_cast<float>(q.c.z / (LATO * CELLA))});
    if (q.tipo != prima) {
      a.giri += q.tipo == Tipo::giro_della_morte; a.viti += q.tipo == Tipo::avvitamento; a.tubi += q.tipo == Tipo::imbocco_tubo && prima != Tipo::tubo;
      a.curve += q.tipo == Tipo::curva_stretta || q.tipo == Tipo::curva_larga || q.tipo == Tipo::curva_sopraelevata || q.tipo == Tipo::curva_viadotto;
    }
    prima = q.tipo;
  }
  return a;
}

void Gioco::passo(const Tasti& t, double dt) {
  tempo_ += dt; quadro_ms_ += (dt * 1000 - quadro_ms_) * 0.05;
  luce_ = std::min(1.0, luce_ + dt * 3.2);
  avviso_t_ = std::max(0.0, avviso_t_ - dt); nota_t_ = std::max(0.0, nota_t_ - dt);
  urto_ = 0;
  registro_.respira(dt);
  for (const auto& id : registro_.nuovi()) annunci_.metti(id);
  annunci_.passo(dt);
  sc_ = comandi::scritte(banco_->in_uso ? banco_->profilo() : nullptr);
  if (!sc_.pad) {                                  // i tasti che chi gioca si è scelto, com'è scritto sulla sua tastiera
    using impostazioni::T;
    const auto di = [&](T q, std::string& dove) { const auto& k = scelte_.tasti.di(q); const std::string& n = k[0].empty() ? k[1] : k[0]; if (n.empty()) { dove = "-"; return; } dove = impostazioni::detto(n); if (dove == n && servizi_.nome_tasto) if (const std::string s = servizi_.nome_tasto(n); !s.empty()) dove = s; };
    di(T::rimetti, sc_.rimetti); di(T::pausa, sc_.pausa); di(T::vista, sc_.vista); di(T::note, sc_.note); di(T::specchio, sc_.specchio); di(T::dati, sc_.dati); di(T::dietro, sc_.dietro); di(T::rivedi, sc_.rivedi);
    if (dove_ == Dove::gara || dove_ == Dove::pausa) di(T::danni, sc_.danni);      // nei menu la lettera resta la solita
  }
  if (!t.file.empty() && !scrive() && (dove_ == Dove::titolo || dove_ == Dove::garage || dove_ == Dove::piste || dove_ == Dove::avversario || dove_ == Dove::cantiere) && accogli(t.file)) return;
  if (!guasto_.empty() && dove_ != Dove::carico && (t.su || t.giu || t.conferma || t.indietro)) guasto_.clear();
  switch (dove_) {
    case Dove::titolo:
      if (t.su) voce_ = (voce_ + T_QUANTE - 1) % T_QUANTE;
      if (t.giu) voce_ = (voce_ + 1) % T_QUANTE;
      if (t.conferma) {
        if (voce_ == T_GARAGE) vai(Dove::garage);
        else if (voce_ == T_SUBITO) parti(piste_[pista_].nome, garage_[scelta_].id, false, rivale_ ? piloti_[rivale_ - 1].id : "", auto_sua_ < 0 ? "" : garage_[static_cast<size_t>(auto_sua_)].id);
        else if (voce_ == T_CAMPIONATO) apri_campionato();
        else if (voce_ == T_SCUOLA) apri_scuola();
        else if (voce_ == T_CLASSIFICHE) apri_classifiche();
        else if (voce_ == T_CANTIERE) costruisci();
        else if (voce_ == T_REPLAY) elenco();
        else if (voce_ == T_REGISTRO) apri_registro();
        else if (voce_ == T_DEMO) { demo_a_sorpresa_ = true; size_t p = static_cast<size_t>(tempo_ * 977) % piste_.size(); for (size_t i = 0; i < piste_.size() && piste_[p].mia; ++i) p = (p + 1) % piste_.size(); parti(piste_[p].nome, garage_[static_cast<size_t>(tempo_ * 613) % garage_.size()].id, true, piloti_.empty() ? "" : piloti_[static_cast<size_t>(tempo_ * 411) % piloti_.size()].id, garage_[static_cast<size_t>(tempo_ * 283) % garage_.size()].id); }
        else if (voce_ == T_IMPOSTAZIONI) apri_impostazioni();
        else if (voce_ == T_MOD) apri_mod();
        else dove_ = Dove::fine;
      } else if (t.indietro) dove_ = Dove::fine;
      break;
    case Dove::garage:
      if (t.sinistra) scelta_ = (scelta_ + garage_.size() - 1) % garage_.size();
      if (t.destra) scelta_ = (scelta_ + 1) % garage_.size();
      if (t.sinistra || t.destra) rimonta();
      if (t.danni) cambia_danni(1);
      if (t.battuto("A") || t.colpo(comandi::Fonte::ovest)) { apri_assetto(); break; }
      if (t.battuto("V") || t.colpo(comandi::Fonte::nord)) { apri_veste(); break; }
      if (t.conferma) vai(Dove::piste);
      else if (t.indietro) vai(Dove::titolo);
      break;
    case Dove::veste:
      if (!schermo_veste_->passo(t, dt)) { rimonta(); vai(Dove::garage); }
      break;
    case Dove::assetto:
      if (schermo_assetto_->passo(t, dt)) break;
      {
        const Assetto prima = assetti_mia_;
        rimonta();
        dove_ = ritorno_;
        if (ritorno_ == Dove::pausa && !(prima == assetti_mia_)) { lancia(ultimo_); break; }      // in corsa le gomme non si cambiano: si riparte dal via
        if (ritorno_ != Dove::pausa) vai(ritorno_);
      }
      break;
    case Dove::piste: {
      const size_t n = piste_.size();
      if (t.su) pista_ = (pista_ + n - 1) % n;
      if (t.giu) pista_ = (pista_ + 1) % n;
      if (t.sinistra) pista_ = (pista_ + n - std::min<size_t>(10, n - 1)) % n;
      if (t.destra) pista_ = (pista_ + 10) % n;
      if (t.battuto("E") || t.colpo(comandi::Fonte::nord)) { costruisci(piste_[pista_].nome); break; }
      if (t.battuto("C") || t.colpo(comandi::Fonte::ovest)) { apri_cielo(); break; }
      if (t.conferma) vai(Dove::avversario);
      else if (t.indietro) vai(Dove::garage);
      break;
    }
    case Dove::avversario: {
      const size_t n = piloti_.size() + 1;
      const int g = static_cast<int>(garage_.size());
      if (t.su) rivale_ = (rivale_ + n - 1) % n;
      if (t.giu) rivale_ = (rivale_ + 1) % n;
      if (t.su || t.giu) incornicia();
      if (!rivale_ && (t.sinistra || t.destra)) {  // da soli: contro quale fantasma
        const int quante = !contro_file_.empty() && contro_pista_ == chiave_qui() ? 4 : 3;
        contro_ = static_cast<Contro>((std::min(static_cast<int>(contro_), quante - 1) + (t.destra ? 1 : quante - 1)) % quante);
        scrivi_opzioni();
      }
      if (t.battuto("C") || t.colpo(comandi::Fonte::ovest)) { apri_cielo(); break; }
      if (rivale_ && t.sinistra) auto_sua_ = auto_sua_ < 0 ? g - 1 : auto_sua_ - 1;
      if (rivale_ && t.destra) auto_sua_ = auto_sua_ == g - 1 ? -1 : auto_sua_ + 1;
      if (t.conferma) parti(piste_[pista_].nome, garage_[scelta_].id, false, rivale_ ? piloti_[rivale_ - 1].id : "", auto_sua_ < 0 ? "" : garage_[static_cast<size_t>(auto_sua_)].id);
      else if (t.indietro) vai(Dove::piste);
      break;
    }
    case Dove::cielo: passo_cielo(t); break;
    case Dove::carico:
      if (avanzamento_ && t.indietro) avanzamento_->basta = true;
      if (arriva_.valid() && arriva_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        try { corsa_ = arriva_.get(); }
        catch (const std::exception& e) { guasto_ = std::string("Non si può partire: ") + e.what(); sicuro(); vai(prova_ ? Dove::cantiere : Dove::titolo); prova_ = false; break; }
        if (!corsa_) { elenco(); break; }          // ci si è ripensato
        registrato_ = segnata_ = false; accumulo_ = attesa_ = 0; cambiata_ = true;
        corsa_->regia->vita().quanto = vita_;
        if (corsa_->da_file) { rivedi(0); break; }
        applica();
        corsa_->gara->auto_.aiuti = aiuti_ora();
        corsa_->gara->severita(severita_);
        if (corsa_->duello) corsa_->duello->lui.severita(severita_);
        corsa_->regia->vista = vista_;
        corsa_->regia->dimostrazione = demo_;
        corsa_->regia->assetto = corsa_->nome_assetto;
        if (!prova_) corsa_->regia->migliore = primati_.di(corsa_->chiave, corsa_->chiave_auto);
        corsa_->giuria = Giuria(listino_);
        if (!corsa_->via.via.empty()) { corsa_->regia->giuria = &corsa_->giuria; corsa_->regia->soglie = soglie_spettacolo(corsa_->via, listino_); }
        if (!prova_) corsa_->regia->spettacolo_migliore = spettacoli_.di(corsa_->chiave, chiave_spettacolo()).punti;
        corsa_->regia->rivedibile = true;
        corsa_->regia->campionato = !corsa_->camp.empty();
        corsa_->regia->mostra_fantasma = vedi_fantasma_;
        if (corsa_->lezione) prepara_lezione();
        if (!corsa_->nota.empty()) { avviso(corsa_->nota); avviso_t_ = 5; corsa_->nota.clear(); }
        if (prova_) { avviso(corsa_->via.via.empty() ? "pista aperta: guida libera, Tab torna al cantiere" : "in prova: Tab torna al cantiere"); avviso_t_ = 5; }
        vai(Dove::gara);
      }
      break;
    case Dove::gara: if (protetta_ && luce_ >= 1 && corsa_->gara->tempo > 1) sicuro(); corri(t, dt); break;
    case Dove::pausa:
      if (corsa_->regia->rapporto) { if (t.danni) corsa_->regia->rapporto = (corsa_->regia->rapporto + 1) % 3; else if (t.indietro || t.conferma || t.pausa) corsa_->regia->rapporto = 0; break; }
      {
        const auto voci = voci_pausa();
        const int n = static_cast<int>(voci.size());
        if (t.su) voce_ = (voce_ + n - 1) % n;
        if (t.giu) voce_ = (voce_ + 1) % n;
        if (t.su || t.giu || t.indietro || t.pausa) sicuro_ritiro_ = false;
        const int che = voci[static_cast<size_t>(voce_)].second;
        if (che == P_DANNI && t.sinistra) cambia_danni(-1);
        if (che == P_DANNI && t.destra) cambia_danni(1);
        if (che == P_VITA && (t.sinistra || t.destra)) cambia_vita(t.destra ? 1 : -1);
        if (che == P_RITMO && (t.sinistra || t.destra)) imposta(impostazioni::V::velocita, scelte_.di(impostazioni::V::velocita) + (t.destra ? 10 : -10));
        if (t.indietro || t.pausa) dove_ = Dove::gara;
        else if (t.danni) corsa_->regia->rapporto = 1;
        else if (t.conferma) switch (che) {
          case P_CONTINUA: dove_ = Dove::gara; break;
          case P_DACCAPO: daccapo(); dove_ = Dove::gara; break;
          case P_RIVEDI: { const int era = voce_; const std::uint32_t q = corsa_->ripresa->passi(); rivedi(corsa_->gara->fase == Fase::arrivo ? 0 : q > 4800 ? q - 4800 : 0); voce_ = era; break; }
          case P_FANTASMA: vedi_fantasma_ = !vedi_fantasma_; corsa_->regia->mostra_fantasma = vedi_fantasma_; break;
          case P_RAPPORTO: corsa_->regia->rapporto = 1; break;
          case P_DANNI: cambia_danni(1); break;
          case P_VITA: cambia_vita(1); break;
          case P_ASSETTO: { const int era = voce_; apri_assetto(); voce_ = era; break; }
          case P_CIELO: { const int era = voce_; apri_cielo(); voce_ = era; break; }
          case P_RITMO: imposta(impostazioni::V::velocita, 100); break;
          case P_IMPOSTAZIONI: { const int era = voce_; apri_impostazioni(); voce_ = era; break; }
          case P_RITIRO: if (!sicuro_ritiro_) sicuro_ritiro_ = true; else { sicuro_ritiro_ = false; ritirati(); } break;
          default: lascia();
        }
      }
      break;
    case Dove::comandi: if (!schermo_comandi_->passo(t, dt)) { dove_ = ritorno_; if (dove_ == Dove::titolo) luce_ = 0; } break;
    case Dove::impostazioni: {
      using E = SchermoImpostazioni::Esito;
      const E e = schermo_impostazioni_->passo(t, dt);
      if (catalogo_->giro() != giro_mod_) ricarica();        // la lingua è una mod
      if (e == E::gamepad) apri_comandi(Dove::impostazioni);
      else if (e == E::mod) apri_mod();
      else if (e == E::esci) { if (torna_scelte_ == Dove::pausa) dove_ = Dove::pausa; else { vai(Dove::titolo); voce_ = T_IMPOSTAZIONI; } }
      break;
    }
    case Dove::cantiere: {
      const auto e = editor_->passo(t, dt);
      if (e == SchermoEditor::Esito::esci) { rileggi_piste(); if (const int i = archivio_->trova(editor_->nome()); i >= 0 && !editor_->nome().empty()) pista_ = static_cast<size_t>(i); vai(Dove::titolo); voce_ = T_CANTIERE; }
      else if (e == SchermoEditor::Esito::prova) {
        const auto& b = editor_->bozza();
        lancia({b.trk(), b.titolo.empty() ? "PROVA" : b.titolo, "", garage_[scelta_].id, "", "", false, true, editor_->da_qui(), editor_->partenza(), false, {}, false, "", "", false, nullptr});
      }
      break;
    }
    case Dove::mod: {
      const bool resta = schermo_mod_->passo(t, dt);
      if (catalogo_->giro() != giro_mod_) ricarica();        // ogni cambiamento vale subito: anche le parole di questa schermata
      if (!resta) { vai(Dove::titolo); voce_ = T_MOD; }
      break;
    }
    case Dove::elenco: {
      const auto e = schermo_elenco_->passo(t, dt);
      if (e == SchermoElenco::Esito::esci) { vai(Dove::titolo); voce_ = T_REPLAY; }
      else if (e == SchermoElenco::Esito::guarda) guarda(std::string(schermo_elenco_->file()));
      else if (e == SchermoElenco::Esito::sfida) sfida(std::string(schermo_elenco_->file()));
      break;
    }
    case Dove::replay: {
      const auto e = schermo_replay_->passo(t, dt);
      urto_ = schermo_replay_->urto();
      if (visto_ < 8 && (visto_ += dt) >= 8) registro_.conta("replay_visti");      // aprirlo e chiuderlo non è guardarlo
      if (schermo_replay_->cambiata()) cambiata_ = true;
      if (e != SchermoReplay::Esito::resta) chiudi_replay(e == SchermoReplay::Esito::riprendi);
      break;
    }
    case Dove::registro: if (!schermo_registro_->passo(t, dt)) { vai(Dove::titolo); voce_ = T_REGISTRO; } break;
    case Dove::campionato: passo_campionato(t, dt); break;
    case Dove::scuola: passo_scuola(t, dt); break;
    case Dove::classifiche: {
      const auto e = schermo_classifiche_->passo(t, dt);
      if (e == SchermoClassifiche::Esito::esci) { vai(Dove::titolo); voce_ = T_CLASSIFICHE; }
      else if (e == SchermoClassifiche::Esito::corri) { pista_ = schermo_classifiche_->pista(); if (const int i = schermo_classifiche_->auto_(); i >= 0) { scelta_ = static_cast<size_t>(i); rimonta(); } vai(Dove::avversario); }
      break;
    }
    case Dove::fine: break;
  }
}

void Gioco::daccapo() {
  if (!corsa_->camp.empty()) {                     // in campionato ricominciare costa
    Stagione* s = campionati_.stagione(corsa_->camp);
    if (!s || !s->si_parte()) { avviso("non restano ripartenze"); return; }
    s->parte(); campionati_.salva(corsa_->camp);
    corsa_->segno = 0; corsa_->regia->posto.clear(); corsa_->regia->posto_da.clear();
  }
  scrivi_corsa(); conserva();
  corsa_->giuria.da_capo(); corsa_->regia->spettacolo_primato = false;
  if (!corsa_->via.via.empty()) corsa_->regia->giuria = &corsa_->giuria;
  if (!prova_) corsa_->regia->spettacolo_migliore = spettacoli_.di(corsa_->chiave, chiave_spettacolo()).punti;
  corsa_->cronista.da_capo(); corsa_->attorno.clear(); corsa_->scritta = corsa_->primato = corsa_->batte_fantasma = false; corsa_->limatura = corsa_->col_pad = corsa_->in_corsa = 0;
  corsa_->carta.seme = std::random_device{}();
  if (corsa_->duello) corsa_->duello->ricomincia(corsa_->carta.seme); else corsa_->gara->ricomincia();
  corsa_->ripresa->da_capo();
  corsa_->carta.ripresa = false; corsa_->carta.dimostrazione = demo_; corsa_->intera.reset();
  corsa_->vale = !corsa_->da_file; corsa_->conservata = false; attesa_ = 0; corsa_->ritmo = 100; if (!prova_) corsa_->regia->migliore = primati_.di(corsa_->chiave, corsa_->chiave_auto);
  corsa_->pilota->ripresa(); corsa_->regia->azzera(); corsa_->regia->bilancio.clear();
  registrato_ = segnata_ = false;
  if (corsa_->lezione) { if (!demo_ && chiave_lezione(*corsa_->lezione) == corsa_->lezione->chiave) registro_.conta("scuola/prove"); prepara_lezione(); }
}
void Gioco::torna_titolo_scuola() { vai(Dove::titolo); voce_ = T_SCUOLA; }
void Gioco::lascia() {
  sicuro();
  scrivi_corsa(); conserva();
  if (prova_) {                                    // si torna al cantiere, col cursore dove si è lasciata l'auto
    const Gara& g = *corsa_->gara;
    const bool vale = dal_via_ && g.fase == Fase::arrivo && !corsa_->via.via.empty();
    editor_->dalla_prova(g.auto_.pos, vale ? g.tempo_finale : 0, garage_[scelta_].id);
    corsa_.reset(); prova_ = false;
    vai(Dove::cantiere);
    return;
  }
  if (corsa_->da_file) { corsa_.reset(); elenco(); return; }
  if (const std::string k = corsa_->camp.empty() ? corsa_->torna : corsa_->camp; !k.empty()) { corsa_.reset(); apri_campionato(k); return; }
  if (corsa_->lezione) { const std::string k = corsa_->lezione->chiave; corsa_.reset(); demo_ = false; apri_scuola(k); return; }
  corsa_.reset(); vai(demo_ ? Dove::titolo : Dove::avversario);
}

void Gioco::corri(const Tasti& t, double dt) {
  Duello* due = corsa_->duello.get();
  Gara& g = *corsa_->gara;
  Regia& r = *corsa_->regia;
  if (t.danni) r.rapporto = (r.rapporto + 1) % 3;
  else if (r.rapporto && t.indietro) { r.rapporto = 0; return; }
  if (prova_ && t.battuto("Tab")) { lascia(); return; }
  if ((t.mappati ? t.rivedi : t.battuto("T")) || (g.fase == Fase::arrivo && t.colpo(comandi::Fonte::nord))) {      // l'incidente da otto secondi prima, la corsa finita dall'inizio
    const std::uint32_t q = corsa_->ripresa->passi();
    rivedi(g.fase == Fase::arrivo ? 0 : q > 3840 ? q - 3840 : 0);
    return;
  }
  if ((t.mappati ? t.fantasma : t.battuto("F")) && r.fantasma()) { vedi_fantasma_ = !vedi_fantasma_; r.mostra_fantasma = vedi_fantasma_; avviso(vedi_fantasma_ ? "fantasma: sì" : "fantasma: no"); }
  if (t.pausa || (t.indietro && g.fase != Fase::arrivo)) { dove_ = Dove::pausa; voce_ = 0; return; }
  if (!corsa_->camp.empty() && g.fase == Fase::arrivo && (t.indietro || t.conferma)) {      // agli altri: se qualcuno corre ancora lo si aspetta di là
    apri_campionato(corsa_->camp); schermo_campionato_->attesa(corsa_->camp);
    return;
  }
  if (t.indietro) { lascia(); return; }
  if (corsa_->lezione && g.fase == Fase::arrivo) {
    if (t.destra && corsa_->regia->lezione.dopo) { dopo_lezione(); return; }
    if (t.conferma && demo_) { fai_lezione(std::string(corsa_->lezione->chiave)); return; }      // l'ha fatta vedere: adesso tocca a chi gioca
  }
  if (t.vista >= 0) { r.vista = t.vista < 9 ? static_cast<Vista>(t.vista % VISTE_GARA) : static_cast<Vista>((static_cast<int>(r.vista) + 1) % VISTE_GARA); vista_ = r.vista; r.azzera(); avviso(std::string("vista: ") + nome(r.vista)); if (!demo_) imposta(impostazioni::V::vista, static_cast<int>(r.vista)); }
  if (t.informazioni) imposta(impostazioni::V::strumenti, !r.informazioni);
  if (t.note) { imposta(impostazioni::V::note, !r.note); avviso(r.note ? "navigatore acceso" : "navigatore spento"); }
  if (t.specchio) imposta(impostazioni::V::specchio, !r.specchietto);
  if (t.ritmo) {
    imposta(impostazioni::V::velocita, scelte_.di(impostazioni::V::velocita) + 10 * t.ritmo);
    avviso(!corsa_->camp.empty() && scelte_.di(impostazioni::V::velocita) < 100 ? "in campionato non si rallenta" : "velocità di gioco: " + std::to_string(scelte_.di(impostazioni::V::velocita)) + "%");
  }
  auto& a = g.auto_.aiuti;
  const auto interruttore = [&](bool premuto, bool& v, const char* n) {
    if (!premuto) return;
    if (const Lezione* l = corsa_->lezione.get(); l && !demo_) {      // ciò che la lezione spegne resta spento, e non cambia le scelte di chi gioca
      if ((&v == &a.cambio_automatico && l->senza_cambio) || (&v == &a.antibloccaggio && l->senza_abs) || (&v == &a.antislittamento && l->senza_trazione) || (&v == &a.sterzo_assistito && l->senza_sterzo)) { avviso("in questa lezione si fa senza"); return; }
      bool& mia = &v == &a.cambio_automatico ? aiuti_.cambio_automatico : &v == &a.antibloccaggio ? aiuti_.antibloccaggio : &v == &a.antislittamento ? aiuti_.antislittamento : aiuti_.sterzo_assistito;
      mia = v = !v; avviso(std::string(n) + (v ? ": sì" : ": no"));
      using impostazioni::V; scelte_.metti(V::cambio, aiuti_.cambio_automatico); scelte_.metti(V::abs, aiuti_.antibloccaggio); scelte_.metti(V::trazione, aiuti_.antislittamento); scelte_.metti(V::sterzo, aiuti_.sterzo_assistito); scrivi_opzioni();
      return;
    }
    v = !v; avviso(std::string(n) + (v ? ": sì" : ": no")); if (demo_) return; aiuti_ = a; using impostazioni::V; scelte_.metti(V::cambio, a.cambio_automatico); scelte_.metti(V::abs, a.antibloccaggio); scelte_.metti(V::trazione, a.antislittamento); scelte_.metti(V::sterzo, a.sterzo_assistito); scrivi_opzioni(); };
  interruttore(t.cambio_auto, a.cambio_automatico, "cambio automatico");
  interruttore(t.abs, a.antibloccaggio, "antibloccaggio dei freni");
  interruttore(t.trazione, a.antislittamento, "controllo della trazione");
  interruttore(t.sterzo, a.sterzo_assistito, "sterzo assistito");
  if (g.fase == Fase::incidente) fermo_ += dt; else fermo_ = 0;
  if ((t.rimetti && g.fase == Fase::corsa) || (t.conferma && g.fase == Fase::incidente) || (demo_ && fermo_ > 1.6) || (scelte_.si(impostazioni::V::rimetti) && fermo_ > 2 * scelte_.di(impostazioni::V::rimetti))) { corsa_->ripresa->rimetti(); corsa_->cronista.rimessa(); corsa_->giuria.rimessa(); corsa_->pilota->ripresa(); r.azzera(); accumulo_ = 0; if (g.saltato) avviso("ripartenza oltre l'ostacolo"); else if (g.riparazione > 0.05) avviso("officina: +" + virgola(g.riparazione, 1) + " s"); }
  else if (t.conferma && g.fase == Fase::arrivo) daccapo();
  if (attesa_ > 0) {                               // si riprende da un replay: un momento per mettere le mani sul volante
    attesa_ -= dt; accumulo_ = 0;
    avviso("si guida fra " + std::to_string(static_cast<int>(std::ceil(std::max(0.01, attesa_)))));
    if (attesa_ <= 0) avviso("da qui guidi tu");
    r.avviso = avviso_; r.scritte = sc_; r.sguardo = t.sguardo;
    r.avanza(0, t.guida);
    return;
  }
  const double r_ = ritmo();                       // da qui in poi il tempo è quello della corsa: la fisica fa gli stessi passi, solo più o meno in fretta
  conta_ritmo();
  dt *= r_;
  accumulo_ = std::min(accumulo_ + dt, 0.1 * std::max(1.0, r_));
  Comandi c = t.guida;
  const Campo campo{corsa_->sola.get(), due};
  if (g.fase == Fase::corsa) { corsa_->in_corsa += dt; if (banco_->in_uso) corsa_->col_pad += dt; }
  while (accumulo_ >= PASSO) {
    accumulo_ -= PASSO;
    if (corsa_->maestro) c = due ? corsa_->maestro->guida(g, due->visto_da(due->io, due->lui)) : corsa_->maestro->guida(g);
    else if (demo_) c = due ? corsa_->pilota->guida(g.auto_, g.indice, due->visto_da(due->io, due->lui)) : corsa_->pilota->guida(g.auto_, g.indice);
    else if (g.fase == Fase::arrivo) { const Comandi p = corsa_->pilota->guida(g.auto_, g.indice); c = {0, 0.35, p.sterzo, false, 0}; }      // dopo l'arrivo l'auto si ferma da sola
    else c.sterzo = accompagna(corsa_->via, g.auto_, g.indice, t.guida.sterzo);          // nell'avvitamento le mani tengono la strada (F9 per farne a meno)
    c = corsa_->ripresa->passo(c);
    corsa_->cronista.passo(campo, c);
    corsa_->giuria.passo(campo);
    c.cambio = 0;
    urto_ = std::max(urto_, g.auto_.urto());
    // chi ha finito non aspetta: la corsa dell'avversario va avanti svelta fino al suo arrivo
    if (due && g.fase == Fase::arrivo && due->lui.fase != Fase::arrivo && due->ora - due->detto_a > 1.5 && due->lui.tempo < 1500)
      for (int k = 0; k < 11 && due->lui.fase != Fase::arrivo; ++k) { const Comandi u{0, 0.35, 0, false, 0}; corsa_->ripresa->passo(u); corsa_->cronista.passo(campo, u); }
  }
  if (g.fase == Fase::arrivo && !registrato_ && vale() && !corsa_->chiave.empty()) { registrato_ = true;
    r.spettacolo_primato = spettacoli_.segna(chiave_tempo(), chiave_spettacolo(), corsa_->giuria.totale(), medaglia(r.soglie, corsa_->giuria.totale()));
    const std::string& k = corsa_->chiave_auto;
    const std::string dove = chiave_tempo();
    const double era = primati_.di(dove, k);
    corsa_->primato = era <= 0 || g.tempo_finale < era;
    corsa_->limatura = corsa_->primato && era > 0 ? era - g.tempo_finale : 0;
    if (primati_.segna(dove, k, g.tempo_finale) && !corsa_->assetto.di_serie() && !rallentata()) assetti_.primato(garage_[scelta_], corsa_->chiave, in_arrivo_, corsa_->assetto, tempo_testo(g.tempo_finale));      // il tempo e com'era l'auto restano insieme
    r.migliore = primati_.di(dove, k);
    if (k.find_first_of("~*") == std::string::npos && dove.find('%') == std::string::npos) if (const auto i = rivali_.per_pista.find(corsa_->chiave); i != rivali_.per_pista.end()) {      // rispetto ai tempi degli avversari
      bool stessa = true, tutte = true;
      for (const auto& q : i->second) if (q.tempo > 0 && q.tempo <= g.tempo_finale) { tutte = false; if (q.auto_ == k) stessa = false; }
      if (stessa) registro_.segna("batte_tutti/pista:" + corsa_->chiave);
      if (tutte) registro_.segna("primo/pista:" + corsa_->chiave);
    }
  }
  if (!corsa_->camp.empty()) chi_e_avanti();
  if (corsa_->lezione) giudica_lezione(dt);
  segna_sfida();
  if (g.fase == Fase::arrivo && !corsa_->scritta) {
    if (const Fantasma* f = r.fantasma(); f && f->finale() > 0) corsa_->batte_fantasma = g.tempo_finale < f->finale();
    if (!due || due->esito() != Esito::in_corso) scrivi_corsa();
  } else if (va_scritta() && (da_controllo_ += dt) > 0.25) {      // gli obiettivi si guadagnano nel momento in cui succede la cosa, non al traguardo
    da_controllo_ = 0;
    const Referto q = referto();
    registro_.controlla(&q);
  }
  if (g.fase == Fase::arrivo && !corsa_->ripresa->gira()) conserva();
  r.avviso = avviso_t_ > 0 ? avviso_ : "";
  r.scritte = sc_; r.sguardo = t.sguardo;
  r.avanza(dt, c);
  for (const auto& [che, quante] : r.vita().novita()) if (va_scritta()) { registro_.conta(che, quante); corsa_->attorno[che] += quante; }
}

void Gioco::segna_sfida() {
  const Duello* due = corsa_->duello.get();
  if (!due || segnata_ || corsa_->gara->fase != Fase::arrivo || due->esito() == Esito::in_corso) return;
  segnata_ = true;
  if (vale() && !rallentata() && due->esito() != Esito::pari) sfide_.segna(chiave_pilota(due->stile()), due->esito() == Esito::vinta);
  const auto k = sfide_.di(chiave_pilota(due->stile()));
  if (vale()) corsa_->regia->bilancio = "contro " + due->stile().nome + ": " + std::to_string(k.vinte) + (k.vinte == 1 ? " vinta, " : " vinte, ") + std::to_string(k.perse) + (k.perse == 1 ? " persa" : " perse");
}

// ---- registro ------------------------------------------------------------------------------------------------------
Referto Gioco::referto() const {
  const Corsa& c = *corsa_;
  Referto r = c.cronista.referto({c.sola.get(), c.duello.get()});
  const Gara& g = *c.gara;
  const std::string q = Registro::adesso();
  r.t["quando"] = q; r.t["titolo"] = c.carta.titolo; r.t["auto"] = c.chiave_auto; r.t["nome"] = g.auto_.scheda().breve;
  if (!c.chiave.empty()) r.t["pista"] = c.carta.pista;
  if (!c.nome_assetto.empty()) r.t["assetto"] = c.nome_assetto;
  if (const Veste& v = g.auto_.scheda().veste; !v.di_serie()) { r.n["vestita"] = 1; if (const int k = v.numero("numero")) r.n["numero_porta"] = k; }
  if (const auto i = campionati_.stagioni().find(c.camp); !c.camp.empty() && i != campionati_.stagioni().end()) { r.t["campionato"] = i->second.c.titolo; r.n["campionato"] = 1; }
  if (const Duello* d = c.duello.get()) {
    r.t["pilota"] = chiave_pilota(d->stile()); r.t["rivale"] = d->stile().nome; r.t["auto_sua"] = d->lui.auto_.scheda().id;
    if (r.t["auto_sua"] == g.auto_.scheda().id) r.n["stessa_auto"] = 1;
  }
  const auto due = [&](size_t i) { return static_cast<double>((q[i] - '0') * 10 + q[i + 1] - '0'); };
  r.n["mese"] = due(5); r.n["giorno"] = due(8); r.n["ora"] = due(11);
  if (due(11) < 5) r.n["notte"] = 1;
  if (c.a_sorpresa) r.n["sorpresa"] = 1;
  { std::tm l{}; l.tm_year = static_cast<int>(due(0) * 100 + due(2)) - 1900; l.tm_mon = static_cast<int>(due(5)) - 1; l.tm_mday = static_cast<int>(due(8)); l.tm_hour = 12; std::mktime(&l); r.n["settimana"] = l.tm_wday; }
  if (c.col_pad > c.in_corsa * 0.5) r.n["pad"] = 1;
  if (!c.trk.empty() && !c.chiave.empty()) r.n["pista_mia"] = 1;
  if (!c.chiave.empty() && nucleo::valore(registro_.contatori(), "arrivi/pista:" + c.carta.pista) <= 0) r.n["prima_volta"] = 1;
  if (c.primato) r.n["primato"] = 1;
  if (listino_mod_.empty() && !c.via.via.empty()) {      // con il listino di una mod i punti non entrano nella carriera
    c.giuria.referto(r);
    if (g.fase == Fase::arrivo) r.n["medaglia"] = medaglia(c.regia->soglie, c.giuria.totale()) + 1;      // 1 bronzo, 4 platino; 0 nessuna
    if (c.regia->spettacolo_primato) r.n["primato_spettacolo"] = 1;
  }
  if (c.ritmo < 100) r.n["lento"] = c.ritmo; else if (scelte_.di(impostazioni::V::velocita) > 100) r.n["svelto"] = scelte_.di(impostazioni::V::velocita);
  for (const char* k : {"applausi", "ovazioni", "spaventi", "abbattuti"}) r.n[k] = nucleo::valore(c.attorno, k);
  r.n["specie"] = static_cast<double>(std::count_if(c.attorno.begin(), c.attorno.end(), [](const auto& k) { return k.first.rfind("avvistati/", 0) == 0; }));
  if (c.limatura > 0) r.n["limatura"] = c.limatura;
  if (c.batte_fantasma) r.n["fantasma"] = 1;
  return r;
}
void Gioco::scrivi_corsa() {
  if (!va_scritta() || corsa_->cronista.guidati() < 50) return;      // accendere e spegnere non è una corsa
  corsa_->scritta = true;
  registro_.chiudi(referto(), corsa_->cronista.telemetria());
}
void Gioco::apri_registro() {
  if (!schermo_registro_) schermo_registro_ = std::make_unique<SchermoRegistro>(registro_, *icone_, f_, *banco_, servizi_);
  schermo_registro_->nomi(garage_, piloti_, piste_);
  schermo_registro_->terre(strati_);
  schermo_registro_->apri();
  vai(Dove::registro);
}

// ---- disegno -------------------------------------------------------------------------------------------------------
void Gioco::disegna(Tela& t) {
  switch (dove_) {
    case Dove::titolo: disegna_titolo(t); break;
    case Dove::garage: disegna_garage(t); break;
    case Dove::veste: schermo_veste_->disegna(t, sc_, [this](Tela& q, const Scheda& s, const Inquadra& i, int x, int y, int w, int h) { return mostra_veste(q, s, i, x, y, w, h); }); break;
    case Dove::assetto: schermo_assetto_->disegna(t, sc_, [this](Tela& q, const Scheda& s, int x, int y, int w, int h) { mostra(q, s, x, y, w, h); }); break;
    case Dove::piste: disegna_piste(t); break;
    case Dove::avversario: disegna_avversario(t); break;
    case Dove::cielo: disegna_cielo(t); break;
    case Dove::carico: {
      t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 1.2, 0.4);
      insegna(t, f_.titolo, LARGO / 2, 190, maiuscole(in_arrivo_), f_.titolo.misura(in_arrivo_) > 420 ? 1 : 2, ARANCIO);
      f_.grande.disegna(t, LARGO / 2, 262, in_arrivo_auto_, BIANCO, Allinea::centro);
      if (!in_arrivo_contro_.empty()) f_.medio.disegna(t, LARGO / 2, 284, in_arrivo_contro_, ORO, Allinea::centro);
      if (avanzamento_) {
        const int w = static_cast<int>(300 * std::clamp(avanzamento_->quanto.load(), 0.0f, 1.0f));
        t.rettangolo(LARGO / 2 - 152, 304, 304, 10, NERO);
        for (int i = 0; i < w; ++i) t.rettangolo(LARGO / 2 - 150 + i, 306, 1, 6, tinta(ARANCIO, 6 + i * 7 / 300));
        f_.medio.disegna(t, LARGO / 2, 326, "si rifà tutta la corsa, passo per passo", SPENTO, Allinea::centro);
        f_.piccolo.disegna(t, LARGO / 2, 350, sc_.indietro + ": lascia perdere", SPENTO, Allinea::centro);
        break;
      }
      for (int i = 0; i < 12; ++i) t.disco(LARGO / 2 - 66 + i * 12, 306, 3.4, tinta(ARANCIO, static_cast<int>(tempo_ * 12) % 12 == i ? 13 : 4));
      f_.medio.disegna(t, LARGO / 2, 326, "si costruiscono strada, ombre e cielo", SPENTO, Allinea::centro);
      break;
    }
    case Dove::gara: corsa_->regia->disegna(t); break;
    case Dove::pausa: corsa_->regia->disegna(t); if (!corsa_->regia->rapporto) disegna_pausa(t); break;
    case Dove::comandi: schermo_comandi_->disegna(t); break;
    case Dove::impostazioni: schermo_impostazioni_->disegna(t, sc_); break;
    case Dove::cantiere: editor_->disegna(t); break;
    case Dove::mod: schermo_mod_->disegna(t, sc_); break;
    case Dove::elenco: schermo_elenco_->disegna(t, sc_); break;
    case Dove::replay: schermo_replay_->disegna(t, sc_); break;
    case Dove::registro: schermo_registro_->disegna(t, sc_); break;
    case Dove::campionato: schermo_campionato_->disegna(t, sc_); break;
    case Dove::scuola: schermo_scuola_->disegna(t, sc_); break;
    case Dove::classifiche: schermo_classifiche_->disegna(t, sc_); break;
    case Dove::fine: t.pulisci(0); break;
  }
  if (const int q = scelte_.di(impostazioni::V::annunci); dove_ != Dove::carico && dove_ != Dove::fine && (q == 2 || (q == 1 && dove_ != Dove::gara))) annunci_.disegna(t, registro_.obiettivi(), *icone_, f_, dove_ == Dove::gara);
  if (!guasto_.empty() && dove_ != Dove::carico && dove_ != Dove::mod) disegna_guasto(t);
  if (nota_t_ > 0) {                               // sopra a tutto, in qualunque schermata
    const int w = f_.medio.misura(nota_) + 32;
    lastra(t, (LARGO - w) / 2, 8, w, 26); f_.medio.disegna(t, LARGO / 2, 16, nota_, tinta(ARANCIO, 13), Allinea::centro);
  }
  if (scelte_.si(impostazioni::V::contaquadri) && dove_ != Dove::fine) { t.rettangolo(LARGO - 92, ALTO - 13, 92, 13, NERO); f_.piccolo.disegna(t, LARGO - 4, ALTO - 10, std::to_string(static_cast<int>(std::lround(1000 / std::max(1.0, quadro_ms_)))) + " q/s  " + virgola(quadro_ms_, 1) + " ms", tinta(VERDE, 12), Allinea::destra); }
}

void Gioco::disegna_guasto(Tela& t) {
  lastra(t, 380, 330, 556, 78);
  a_capo(t, f_.medio, 398, 344, guasto_, 520, tinta(ARANCIO, 13), 17);
}

void Gioco::disegna_titolo(Tela& t) {
  Vetrina& v = *vetrina_;
  const Carrozzeria& a = *v.auto_.at(v.quale);
  const Vec3 dove{LATO * CELLA / 2, 0, LATO * CELLA / 2};
  std::vector<Istanza> is;
  a.ferma(dove, Quat{}, is, 0.2);
  Camera c;
  const double g = 2.5 + std::sin(tempo_ * 0.13) * 0.55;
  c.campo = 48;
  c.pos = dove + Vec3{std::sin(g) * 7.0, 0.85, std::cos(g) * 7.0};
  c.q = Quat::guarda(dove + Vec3{0, 0.95, 0} - c.pos, {0, 1, 0});
  v.scena->disegna(t, c, tempo_, is, {a.ombra_ferma(dove, Quat{})});
  insegna(t, f_.titolo, LARGO / 2, 34, "STUNTS", 5, ARANCIO);
  f_.grande.disegna(t, LARGO / 2, 178, "simulatore di guida acrobatica", BIANCO, Allinea::centro, NERO);
  const char* voci[] = {"Garage e piste", "Subito in pista", "Campionato", "La scuola", "Costruisci una pista", "Replay", "Classifiche", "Registro e obiettivi", "Dimostrazione", "Impostazioni", "Mod", "Esci"};
  lastra(t, 44, 210, 290, 316);
  for (int i = 0; i < T_QUANTE; ++i) {
    if (i == voce_) t.rettangolo(52, 216 + i * 25, 274, 23, tinta(ARANCIO, 5));
    f_.grande.disegna(t, 66, 220 + i * 25, voci[i], i == voce_ ? BIANCO : CHIARO, Allinea::sinistra, NERO);
  }
  f_.piccolo.disegna(t, LARGO - 16, ALTO - 16, std::string("versione ") + STUNTS_VERSIONE, CHIARO, Allinea::destra, NERO);
  if (const size_t n = catalogo_->attive()) f_.piccolo.disegna(t, LARGO - 16, ALTO - 30, n == 1 ? "1 mod in uso" : std::to_string(n) + " mod in uso", ORO, Allinea::destra, NERO);
}

void Gioco::mostra(Tela& t, const Scheda& s, int x, int y, int w, int h) {
  Vetrina& v = *vetrina_;
  v.scegli(addosso(s), strati_);
  const Carrozzeria& a = *v.auto_.at(v.quale);
  const Vec3 dove{LATO * CELLA / 2, 0, LATO * CELLA / 2};
  std::vector<Istanza> is;
  a.ferma(dove, Quat{}, is, 0.12);
  Camera c;
  const double g = 0.9 + tempo_ * 0.16, lontano = 2.6 + s.dim.lunghezza * 1.02;
  c.x = x; c.y = y; c.w = w; c.h = h; c.campo = 48;
  c.pos = dove + Vec3{std::sin(g) * lontano, 1.05, std::cos(g) * lontano};
  c.q = Quat::guarda(dove + Vec3{0, 0.42, 0} - c.pos, {0, 1, 0});
  v.scena->disegna(t, c, tempo_, is, {a.ombra_ferma(dove, Quat{})});
}

// L'auto nella carrozzeria: da dove dice la schermata. Dal posto di guida si vede un pezzo della plancia vera, a grandezza naturale.
bool Gioco::mostra_veste(Tela& t, const Scheda& s, const Inquadra& q, int x, int y, int w, int h) {
  Vetrina& v = *vetrina_;
  const bool pronta = v.scegli(s, strati_, true, true);
  const Carrozzeria& a = *v.auto_.at(v.quale);
  const Vec3 dove{LATO * CELLA / 2, 0, LATO * CELLA / 2};
  std::vector<Istanza> is;
  Camera c;
  const auto libera = [&](Tela& u, int x0, int y0, int l, int a_) {      // le rampe dei campioni servono a chi sceglie i colori
    const auto& k = v.scena->tavolozza().foschia[0];
    for (int j = y0; j < y0 + a_; ++j) for (int i = x0; i < x0 + l; ++i) u.riga(j)[i] = k[u.riga(j)[i]];
  };
  if (q.cruscotto) {
    static Tela dentro;
    c.pos = dove + a.occhi(); c.q = Quat::guarda({0, -0.03, 1}, {0, 1, 0});
    v.scena->disegna(dentro, c, tempo_, is, {});
    Letture l;
    l.motore = tempo_ * 60; l.giri = 900; l.olio_p = 3.5; l.acqua = 84; l.olio_t = 88; l.volante = 0.42 * std::sin(tempo_ * 0.9); l.marce = static_cast<int>(s.tra.marce.size());
    const Abitacolo& p = v.cruscotto(s, strati_, f_);
    p.disegna(dentro, l);
    for (int j = 0; j < h; ++j) std::copy_n(dentro.riga(ALTO - h + j) + (LARGO - w) / 2, w, t.riga(y + j) + x);
    libera(t, x, y, w, h);
    return pronta;
  }
  a.ferma(dove, Quat{}, is, 0.16, q.fari, false, q.guidata);
  c.x = x; c.y = y; c.w = w; c.h = h; c.campo = 46;
  const Vec3 o = a.occhi();
  const double verso = q.guidata && o.x < 0 ? -1 : 1;      // chi guida si guarda dal suo lato
  const Vec3 mira = dove + (q.guidata ? Vec3{o.x, o.y - 0.06, o.z} : Vec3{q.lato, q.quota, q.avanti});
  c.pos = mira + Vec3{verso * std::sin(q.giro) * q.lontano, q.alza - q.quota, std::cos(q.giro) * q.lontano};
  c.q = Quat::guarda(mira - c.pos, {0, 1, 0});
  v.scena->disegna(t, c, tempo_, is, {a.ombra_ferma(dove, Quat{})});
  libera(t, x, y, w, h);
  return pronta;
}

void Gioco::disegna_garage(Tela& t) {
  Vetrina& v = *vetrina_;
  const Scheda& s = garage_[scelta_];
  const Carrozzeria& a = *v.auto_.at(v.quale);
  const Vec3 dove{LATO * CELLA / 2, 0, LATO * CELLA / 2};
  std::vector<Istanza> is;
  a.ferma(dove, Quat{}, is, 0.35);
  Camera c;
  const double g = 0.7 + tempo_ * 0.22, lontano = 5.4 + s.dim.lunghezza * 1.05;
  c.campo = 46;
  c.pos = dove + Vec3{std::sin(g) * lontano, 1.55, std::cos(g) * lontano};
  const Quat o = Quat::guarda(dove + Vec3{0, 0.55, 0} - c.pos, {0, 1, 0});
  c.q = o * Quat::asse({0, 1, 0}, 0.145);           // l'auto sta a sinistra, i dati a destra
  v.scena->disegna(t, c, tempo_, is, {a.ombra_ferma(dove, Quat{})});
  lastra(t, 24, 20, 520, 62);
  f_.titolo.disegna(t, 40, 26, maiuscole(s.breve), ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, 40, 60, s.nome + ", " + std::to_string(s.anno), BIANCO, Allinea::sinistra, NERO);
  if (!s.origine.empty()) f_.piccolo.disegna(t, 530, 34, "dalla mod " + nome_mod(s.origine), tinta(VERDE, 12), Allinea::destra, NERO);
  // come è fatta sotto: ciò che decide come si muove
  {
    lastra(t, 24, 88, 520, 74);
    f_.medio.disegna(t, 40, 95, "TELAIO", ORO, Allinea::sinistra, NERO);
    static const std::pair<const char*, const char*> SCHEMI[] = {{"quadrilateri", "quadrilateri"}, {"mcpherson", "montanti McPherson"}, {"bracci_obliqui", "bracci obliqui"}, {"multilink", "a cinque bracci"}, {"semiassi", "semiassi oscillanti"}, {"ponte_rigido", "ponte rigido"}};
    const auto schema = [&](int asse) { for (const auto& [k, n] : SCHEMI) if (s.geo.schema[asse] == k) return std::string(n); return s.geo.schema[asse]; };
    int tx = 40, ty = 114;
    const auto voce = [&](const char* n, const std::string& q) { f_.piccolo.disegna(t, tx, ty, n, CHIARO); f_.piccolo.disegna(t, tx + 232, ty, q, BIANCO, Allinea::destra); ty += 14; };
    voce("davanti", schema(0));
    voce("dietro", schema(1));
    voce("molle davanti e dietro", virgola(s.sos.frequenza_ant, 1) + " e " + virgola(s.sos.frequenza_post, 1) + " Hz");
    tx = 298; ty = 100;
    voce("ogni ruota pesa", std::to_string(static_cast<int>(s.geo.non_sospesa[0] + 0.5)) + " e " + std::to_string(static_cast<int>(s.geo.non_sospesa[1] + 0.5)) + " kg");
    voce("telaio, per un grado", std::to_string(static_cast<int>(s.geo.torsione * PI / 180 / 100 + 0.5) * 100) + " Nm");
    voce("scatola dello sterzo", virgola(s.rapporto_sterzo, 1) + " : 1");
    voce("servosterzo", s.servo > 0.05 ? std::to_string(static_cast<int>(s.servo * 100 + 0.5)) + "%" : "non c'è");
  }
  // com'è regolata, e come si cambia
  {
    lastra(t, 24, 168, 257, 44); lastra(t, 287, 168, 257, 44);
    const bool serie = assetti_mia_.di_serie();
    f_.medio.disegna(t, 40, 175, "ASSETTO", ORO, Allinea::sinistra, NERO);
    const std::string tasto = banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::ovest, banco_->profilo()->famiglia) : std::string("A");
    f_.piccolo.disegna(t, 270, 177, tasto + ": regola", CHIARO, Allinea::destra, NERO);
    const auto nome = [&](int x, const std::string& n, bool di_serie) { (f_.medio.misura(n) > 232 ? f_.piccolo : f_.medio).disegna(t, x, 193, n, di_serie ? BIANCO : ORO, Allinea::sinistra, NERO); };
    nome(40, nome_assetto_, serie);
    f_.medio.disegna(t, 303, 175, "CARROZZERIA", ORO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 533, 177, (banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::nord, banco_->profilo()->famiglia) : std::string("V")) + ": vestila", CHIARO, Allinea::destra, NERO);
    nome(303, nome_veste_, mia_.veste.di_serie());
  }
  const int x = 640, y = 20;
  lastra(t, x, y, 300, 420);
  int yy = y + 14;
  if (f_.medio.misura(s.motore) <= 264) f_.medio.disegna(t, x + 18, yy, s.motore, BIANCO); else f_.piccolo.disegna(t, x + 18, yy + 4, s.motore, BIANCO);      // i nomi lunghi in piccolo
  yy += 20;
  f_.piccolo.disegna(t, x + 18, yy, s.descrizione, CHIARO); yy += 22;
  double coppia = 0; for (const auto& q : s.mot.coppia) coppia = std::max(coppia, q.second);
  const double cv = s.potenza_massima() / 735.5;
  const auto riga = [&](const std::string& n, const std::string& q, double pieno, Rampa r) {
    f_.medio.disegna(t, x + 18, yy, n, CHIARO); f_.medio.disegna(t, x + 282, yy, q, BIANCO, Allinea::destra);
    t.rettangolo(x + 18, yy + 15, 264, 4, tinta(GRIGIO, 3));
    const int w = static_cast<int>(264 * std::clamp(pieno, 0.02, 1.0));
    for (int i = 0; i < w; ++i) t.rettangolo(x + 18 + i, yy + 15, 1, 4, tinta(r, 6 + i * 6 / 264));
    yy += 27;
  };
  riga("potenza", std::to_string(static_cast<int>(cv + 0.5)) + " CV a " + std::to_string(static_cast<int>(s.giri_potenza() / 50 + 0.5) * 50), cv / 850, ROSSO);
  riga("coppia", std::to_string(static_cast<int>(coppia + 0.5)) + " Nm", coppia / 850, ROSSO);
  riga("massa con pilota", std::to_string(static_cast<int>(s.massa.totale + 0.5)) + " kg", s.massa.totale / 2900, BLU);
  riga("cavalli per tonnellata", std::to_string(static_cast<int>(cv / s.massa.totale * 1000 + 0.5)), cv / s.massa.totale / 0.95, ARANCIO);
  riga("0–100 km/h", virgola(s.attese.zero_cento, 1) + " s", 2.8 / s.attese.zero_cento, VERDE);
  riga("velocità massima", std::to_string(static_cast<int>(s.attese.velocita_massima)) + " km/h", s.attese.velocita_massima / 380, VERDE);
  riga("frenata 100–0", virgola(s.attese.frenata_100, 0) + " m", 26 / s.attese.frenata_100, VERDE);
  riga("tenuta laterale", virgola(s.attese.laterale, 2) + " g", s.attese.laterale / 1.7, VERDE);
  riga("sullo sterrato", std::to_string(static_cast<int>(s.gom.sterrato * 100 + 0.5)) + "% dell'asfalto", s.gom.sterrato, ARANCIO);
  f_.medio.disegna(t, x + 18, yy, s.tra.integrale ? "trazione integrale" : "trazione posteriore", CHIARO);
  f_.medio.disegna(t, x + 282, yy, std::to_string(s.tra.marce.size()) + " marce", CHIARO, Allinea::destra); yy += 18;
  f_.piccolo.disegna(t, x + 18, yy, "gomme " + s.gom.ant, SPENTO); f_.piccolo.disegna(t, x + 18, yy + 12, "dietro " + s.gom.post, SPENTO);
  yy += 28;
  // quanto è robusta, dove e in che cosa: quattro voci, cinque tacche
  const auto tacche = [&](int xx, const char* n, double forte) { f_.piccolo.disegna(t, xx, yy, n, SPENTO); for (int i = 0; i < 5; ++i) t.rettangolo(xx + i * 11, yy + 11, 9, 4, forte > i + 0.3 ? tinta(ARANCIO, 9 + i / 2) : tinta(GRIGIO, 3)); };
  const auto regge = [](const Robustezza::Rigida& r) { return (r.a + r.b * 0.15) / 42000; };      // kN per metro a quindici centimetri dentro
  tacche(x + 18, "muso", regge(s.rob.ant)); tacche(x + 88, "fianchi", regge(s.rob.fianco)); tacche(x + 158, "coda", regge(s.rob.post)); tacche(x + 228, "ruote", (s.rob.botta_sospensione - 4) / 1.35);
  yy += 20;
  a_capo(t, f_.piccolo, x + 18, yy, s.rob.telaio, 268, SPENTO, 11);
  lastra(t, 24, ALTO - 74, LARGO - 48, 50);
  const int n = static_cast<int>(garage_.size()), vis = std::min(n, 14), passo = (LARGO - 80) / vis, da = std::clamp(static_cast<int>(scelta_) - vis / 2, 0, n - vis);      // con le mod possono essere tante: la fila scorre
  for (int i = 0; i < vis; ++i) {
    const auto k = static_cast<size_t>(da + i);
    const bool q = k == scelta_;
    if (q) t.rettangolo(36 + i * passo, ALTO - 68, passo - 6, 24, tinta(ARANCIO, 5));
    f_.medio.disegna(t, 36 + i * passo + (passo - 6) / 2, ALTO - 62, garage_[k].id, q ? BIANCO : garage_[k].origine.empty() ? SPENTO : tinta(VERDE, 10), Allinea::centro);
  }
  if (da > 0) t.poligono({{28, ALTO - 56.0}, {33, ALTO - 61.0}, {33, ALTO - 51.0}}, ORO);
  if (da + vis < n) t.poligono({{LARGO - 28.0, ALTO - 56.0}, {LARGO - 33.0, ALTO - 61.0}, {LARGO - 33.0, ALTO - 51.0}}, ORO);
  f_.piccolo.disegna(t, LARGO / 2, ALTO - 38, sc_.frecce + ": cambia auto     " + sc_.danni + ": danni " + nome(severita_) + "     " + sc_.conferma + ": scegli la pista     " + sc_.indietro + ": indietro", CHIARO, Allinea::centro);
}

void Gioco::disegna_piste(Tela& t) {
  const Anteprima& a = anteprima(pista_);
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "SCEGLI LA PISTA", ORO, Allinea::sinistra, NERO);
  lastra(t, 24, 62, 250, 420);
  const int n = static_cast<int>(piste_.size()), vis = 17, da = std::clamp(static_cast<int>(pista_) - vis / 2, 0, std::max(0, n - vis));
  for (int i = 0; i < vis && da + i < n; ++i) {
    const auto k = static_cast<size_t>(da + i);
    const auto& pi = piste_[k];
    if (k == pista_) t.rettangolo(32, 69 + i * 24, 234, 22, tinta(ARANCIO, 5));
    f_.medio.disegna(t, 44, 75 + i * 24, pi.titolo.substr(0, 20), k == pista_ ? BIANCO : pi.mia ? tinta(VERDE, 12) : !pi.mod.empty() ? tinta(ARANCIO, 12) : CHIARO);
    if (const auto m = primati_.migliore(pi.chiave); m.second > 0) f_.piccolo.disegna(t, 258, 77 + i * 24, tempo_testo(m.second), tinta(VERDE, 11), Allinea::destra);
  }
  // la pianta: terreno, celle occupate e il percorso
  const int mx = 300, my = 62, lato = 420;
  t.rettangolo(mx - 2, my - 2, lato + 4, lato + 4, tinta(GRIGIO, 5));
  const int c = lato / LATO;
  for (int z = 0; z < LATO; ++z)
    for (int x = 0; x < LATO; ++x) {
      const auto k = static_cast<size_t>(z * LATO + x);
      const int px = mx + x * c, py = my + (LATO - 1 - z) * c, te = a.terreni[k];
      const Rampa r = te == 1 ? BLU : te >= 2 && te <= 5 ? BLU : VERDE;
      const float l = te == 0 ? 4.4f : te <= 5 ? 5.0f : te == 6 ? 7.6f : 6.0f;
      for (int j = 0; j < c; ++j) for (int i = 0; i < c; ++i) t.pixel(px + i, py + j, tono(r, l + (a_caso(px + i, py + j, 9) - 0.5f) * 0.9f - (i == 0 || j == c - 1 ? 0.5f : 0.0f), px + i, py + j));
      if (a.celle[k] >= 0x97) t.rettangolo(px + 4, py + 4, 5, 5, tinta(CEMENTO, 11));
    }
  for (const int spess : {5, 3})
    for (const auto& [x, z] : a.via) t.rettangolo(mx + static_cast<int>(x * static_cast<float>(lato)) - spess / 2, my + lato - static_cast<int>(z * static_cast<float>(lato)) - spess / 2, spess, spess, spess == 5 ? NERO : tinta(GRIGIO, 13));
  if (!a.via.empty()) {
    const auto pt = [&](size_t i) { return std::pair{mx + a.via[i].first * static_cast<float>(lato), my + static_cast<float>(lato) - a.via[i].second * static_cast<float>(lato)}; };
    const auto k = static_cast<size_t>(tempo_ * 45) % a.via.size();
    t.disco(pt(0).first, pt(0).second, 6, NERO); t.disco(pt(0).first, pt(0).second, 4.6, tinta(VERDE, 12));
    t.disco(pt(k).first, pt(k).second, 5, NERO); t.disco(pt(k).first, pt(k).second, 3.8, tinta(ROSSO, 11));
  }
  lastra(t, 744, 62, 192, 420);
  int y = 76;
  const auto& questa = piste_[pista_];
  if (questa.mia) { y = a_capo(t, f_.medio, 760, y, questa.titolo, 164, BIANCO, 16); f_.piccolo.disegna(t, 760, y, questa.autore.empty() ? "costruita da te" : "di " + questa.autore, tinta(VERDE, 11)); y += 18; }
  else if (!questa.mod.empty()) { y = a_capo(t, f_.medio, 760, y, questa.titolo, 164, BIANCO, 16); if (!questa.autore.empty()) { f_.piccolo.disegna(t, 760, y, "di " + questa.autore, tinta(ARANCIO, 12)); y += 13; } f_.piccolo.disegna(t, 760, y, "mod " + nome_mod(questa.mod), tinta(ARANCIO, 12)); y += 18; }
  else if (questa.nostra) { y = a_capo(t, f_.medio, 760, y, questa.titolo, 164, BIANCO, 16); y = a_capo(t, f_.piccolo, 760, y, questa.note, 164, CHIARO, 11) + 7; }
  else { f_.grande.disegna(t, 760, y, questa.titolo, BIANCO); y += 30; }
  const auto riga = [&](const std::string& s, const std::string& q) { f_.medio.disegna(t, 760, y, s, SPENTO); f_.medio.disegna(t, 924, y, q, BIANCO, Allinea::destra); y += 22; };
  riga("scenario", nome_scenario(a.scenario));
  if (a.difetto.empty()) riga("lunghezza", virgola(a.lunghezza / 1000, 2) + " km");
  riga("curve", std::to_string(a.curve)); riga("salti", std::to_string(a.salti)); riga("giri della morte", std::to_string(a.giri)); riga("avvitamenti", std::to_string(a.viti)); riga("tubi", std::to_string(a.tubi));
  const std::string id = chiave_qui();
  if (const auto v = spettacoli_.migliore(id); v.punti > 0) { t.disco(765, y + 6, 6, NERO); t.disco(765, y + 6, 5, tinta_medaglia(v.medaglia)); f_.medio.disegna(t, 776, y, "spettacolo", SPENTO); f_.medio.disegna(t, 924, y, punti_testo(v.punti), BIANCO, Allinea::destra); y += 14; f_.piccolo.disegna(t, 924, y, v.auto_, CHIARO, Allinea::destra); y += 4; }
  y += 12;
  if (sorpresa_ || !cielo_qui().asciutto()) { f_.piccolo.disegna(t, 760, y - 10, sorpresa_ ? "tempo a sorpresa" : detto_cielo(), tinta(VETRO, 13)); y += 6; }
  f_.medio.disegna(t, 760, y, garage_[scelta_].breve, ORO); y += 20;
  f_.piccolo.disegna(t, 760, y - 4, nome_assetto_, assetti_mia_.di_serie() ? SPENTO : CHIARO); y += 9;
  const double mio = primati_.di(id, chiave_mia());
  f_.medio.disegna(t, 760, y, mio > 0 ? tempo_testo(mio) : "nessun tempo", mio > 0 ? BIANCO : SPENTO); y += 24;
  const auto primato = [&](const char* che, double tempo, const std::string& chi) { if (tempo <= 0) return; f_.piccolo.disegna(t, 760, y, che, ORO); f_.medio.disegna(t, 760, y + 11, tempo_testo(tempo) + "  " + chi, BIANCO); y += 31; };
  { const auto m = primati_.migliore(id); primato("primato", m.second, m.first); }
  { const auto m = primati_.migliore(id, Primati::Classe::assetto); primato("primato con assetto", m.second, m.first); }
  { const auto m = primati_.migliore(id, Primati::Classe::mod); primato("primato con le mod", m.second, m.first); }
  primato("tempo dell'autore", questa.tempo_autore, questa.auto_autore);
  if (!a.difetto.empty()) f_.piccolo.disegna(t, 760, 440, "percorso aperto", tinta(ROSSO, 11));
  f_.piccolo.disegna(t, LARGO / 2, 502, "su e giù: pista     sinistra e destra: dieci alla volta     " + (banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::ovest, banco_->profilo()->famiglia) : std::string("C")) + ": ora e tempo     " + (banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::nord, banco_->profilo()->famiglia) : std::string("E")) + ": cantiere     " + sc_.conferma + ": scegli l'avversario     " + sc_.indietro + ": garage", CHIARO, Allinea::centro);
}

std::string Gioco::detto_fantasma() {
  if (contro_ == Contro::nessuno) return "solo la strada e il cronometro";
  const std::string f = file_fantasma(chiave_qui());
  if (f.empty()) return "non c'è ancora: la prima corsa finita lo diventa";
  if (contro_ == Contro::mio || (contro_ == Contro::scelto && contro_pista_ != chiave_qui())) return "corre in " + tempo_testo(nastri_.tempo(f));
  const CartaReplay* c = nastri_.carta(f);
  return c ? c->nome_auto + ", " + tempo_testo(c->tempo) : "non si legge";
}

void Gioco::disegna_avversario(Tela& t) {
  // qui le rampe del mondo sono occupate dal ritratto: si dipinge solo con quelle fisse
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "SCEGLI L'AVVERSARIO", ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, LARGO - 32, 28, piste_[pista_].titolo + ", " + garage_[scelta_].breve + (sorpresa_ ? std::string(", tempo a sorpresa") : cielo_qui().solito() ? std::string() : ", " + detto_cielo()), CHIARO, Allinea::destra);
  const int n = static_cast<int>(piloti_.size()) + 1, alta = 60, vis = std::min(n, 7), da = std::clamp(static_cast<int>(rivale_) - vis / 2, 0, n - vis);
  lastra(t, 24, 62, 286, vis * alta + 8);
  if (da > 0) t.poligono({{162, 60}, {172, 60}, {167, 55}}, ORO);
  if (da + vis < n) t.poligono({{162, 492}, {172, 492}, {167, 497}}, ORO);
  for (int i = da; i < da + vis; ++i) {
    const int y = 66 + (i - da) * alta;
    const bool q = static_cast<size_t>(i) == rivale_;
    if (q) t.rettangolo(30, y, 276, alta - 2, tinta(ARANCIO, 5));
    if (i == 0) {
      f_.grande.disegna(t, 116, y + 13, "Da solo", q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
      f_.piccolo.disegna(t, 116, y + 36, "contro il cronometro", q ? CHIARO : SPENTO);
      t.anello(70, y + 30, 17, 20, q ? BIANCO : SPENTO); t.rettangolo(67, y + 5, 7, 6, q ? BIANCO : SPENTO);
      const double a = tempo_ * 1.2;
      t.linea(70, y + 30, 70 + std::sin(a) * 14, y + 30 - std::cos(a) * 14, q ? ORO : SPENTO, 2);
      continue;
    }
    const Stile& p = piloti_[static_cast<size_t>(i - 1)];
    if (const Immagine* m = album_->piccolo(p.id)) { t.rettangolo(35, y + 3, m->w, alta - 8, NERO); m->disegna(t, 35, y + 3, (m->h - (alta - 8)) / 3, alta - 8); }
    f_.medio.disegna(t, 116, y + 10, p.nome, q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 116, y + 27, p.soprannome, q ? CHIARO : SPENTO);
    if (const auto c = sfide_.di(chiave_pilota(p)); c.vinte + c.perse > 0) f_.piccolo.disegna(t, 116, y + 41, "vinte " + std::to_string(c.vinte) + "   perse " + std::to_string(c.perse), q ? BIANCO : tinta(c.vinte >= c.perse ? VERDE : ROSSO, 11));
    for (int k = 0; k < p.numero; ++k) t.rettangolo(290 - k * 7, y + 12, 5, 8, tinta(ROSSO, q ? 12 : 9));       // la forza, da uno a sei
  }
  if (rivale_ == 0) {
    lastra(t, 330, 62, 606, 428);
    insegna(t, f_.titolo, 633, 150, "DA SOLO", 3, ARANCIO);
    f_.grande.disegna(t, 633, 262, "La strada, l'auto e il cronometro.", BIANCO, Allinea::centro);
    const std::string id = chiave_qui();
    const double mio = primati_.di(id, chiave_mia());
    f_.medio.disegna(t, 633, 304, mio > 0 ? "tempo da battere " + tempo_testo(mio) : assetti_mia_.di_serie() ? "nessun tempo su questa pista con quest'auto" : "nessun tempo su questa pista con un assetto", CHIARO, Allinea::centro);
    if (!assetti_mia_.di_serie()) f_.medio.disegna(t, 633, 324, "assetto: " + nome_assetto_, ORO, Allinea::centro);
    // il fantasma
    static constexpr const char* QUALE[] = {"nessun fantasma", "la mia corsa migliore con quest'auto", "la più veloce su questa pista, con qualunque auto", "il replay scelto"};
    const Contro c = contro_ == Contro::scelto && contro_pista_ != chiave_qui() ? Contro::mio : contro_;
    lastra(t, 398, 356, 470, 96);
    f_.medio.disegna(t, 633, 366, "FANTASMA", ORO, Allinea::centro, NERO);
    const std::string s = QUALE[static_cast<size_t>(c)];
    f_.grande.disegna(t, 633, 386, s, c == Contro::nessuno ? CHIARO : BIANCO, Allinea::centro, NERO);
    const double w = f_.grande.misura(s) / 2.0 + 16;
    t.poligono({{633 - w - 9, 394.0}, {633 - w, 388.0}, {633 - w, 401.0}}, ORO); t.poligono({{633 + w + 9, 394.0}, {633 + w, 388.0}, {633 + w, 401.0}}, ORO);
    f_.medio.disegna(t, 633, 412, detto_fantasma(), CHIARO, Allinea::centro);
    f_.piccolo.disegna(t, 633, 432, "si vede in trasparenza e non si tocca: in corsa F lo toglie e lo rimette", SPENTO, Allinea::centro);
    f_.piccolo.disegna(t, LARGO / 2, 510, "su e giù: avversario     sinistra e destra: fantasma     " + sc_.conferma + ": parti     " + (banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::ovest, banco_->profilo()->famiglia) : std::string("C")) + ": ora e tempo     " + sc_.indietro + ": piste", CHIARO, Allinea::centro);
    return;
  }
  const Stile& p = piloti_[rivale_ - 1];
  const int x = 330, y = 62;
  lastra(t, x, y, 606, 428);
  const Immagine* m = album_->grande(p.id);
  const int pw = m ? m->w : 224, ph = m ? m->h : 280;
  const Livrea liv = livrea_di(p.colori, garage_[scelta_].colore);
  t.rettangolo(x + 14, y + 12, pw + 8, ph + 8, tinta(liv.rampa, static_cast<int>(liv.chiaro))); t.rettangolo(x + 17, y + 15, pw + 2, ph + 2, NERO);
  if (m) m->disegna(t, x + 18, y + 16); else t.sfuma(x + 18, y + 16, pw, ph, GRIGIO, 4, 1);
  int yy = y + ph + 34;
  f_.titolo.disegna(t, x + 18, yy, maiuscole(p.nome), ORO, Allinea::sinistra, NERO); yy += 32;
  f_.medio.disegna(t, x + 18, yy, "\"" + p.soprannome + "\", " + std::to_string(p.eta) + " anni", BIANCO); yy += 18;
  f_.medio.disegna(t, x + 18, yy, "in pista da: " + p.esperienza, CHIARO);
  const int dx = x + pw + 48, dw = x + 606 - 20 - dx;
  yy = y + 18;
  const auto barra = [&](const std::string& nome_, double v, Rampa r) {
    f_.medio.disegna(t, dx, yy, nome_, CHIARO);
    const int bx = dx + 124, bw = dw - 124, piena = static_cast<int>(bw * std::clamp(v, 0.04, 1.0));
    t.rettangolo(bx, yy + 1, bw, 9, tinta(GRIGIO, 2));
    for (int i = 0; i < piena; ++i) t.rettangolo(bx + i, yy + 1, i % 8 == 7 ? 0 : 1, 9, tinta(r, 6 + i * 7 / bw));
    yy += 21;
  };
  const auto& w = p.mph;                           // le velocità dell'originale, ognuna rispetto alla migliore dei sei
  barra("dritto", w[0] / 200, ROSSO); barra("sterrato", w[1] / 150, ARANCIO); barra("ghiaccio", w[2] / 100, VETRO);
  barra("curve strette", w[3] / 50, VERDE); barra("curve larghe", w[6] / 100, VERDE); barra("sopraelevate", w[9] / 175, VERDE);
  barra("acrobazie", (w[11] / 60 + w[12] / 50 + w[14] / 140) / 3, BLU);
  barra("costanza", p.costanza, BLU); barra("corpo a corpo", p.corpo_a_corpo, ROSA); barra("difesa", p.difesa, ROSA);
  yy += 6;
  const auto detto = [&](const std::string& a, const std::string& b, Rampa r) { f_.medio.disegna(t, dx, yy, a, tinta(r, 11)); f_.medio.disegna(t, dx + 70, yy, b, BIANCO); yy += 20; };
  detto("forte", p.forte, VERDE); detto("debole", p.debole, ROSSO);
  yy = y + ph + 34;
  const auto c = sfide_.di(chiave_pilota(p));
  f_.medio.disegna(t, dx, yy, c.vinte + c.perse ? "sfide: " + std::to_string(c.vinte) + (c.vinte == 1 ? " vinta, " : " vinte, ") + std::to_string(c.perse) + (c.perse == 1 ? " persa" : " perse") : "mai sfidato", c.vinte + c.perse ? BIANCO : SPENTO); yy += 26;
  f_.medio.disegna(t, dx, yy, "la sua auto", CHIARO); yy += 20;
  const std::string la_sua = auto_sua_ < 0 ? (assetti_mia_.di_serie() ? "come la tua, " : "la tua ma di serie, ") + garage_[scelta_].breve : garage_[static_cast<size_t>(auto_sua_)].breve;
  const int fine = dx + 26 + f_.grande.misura(la_sua);
  f_.grande.disegna(t, dx + 16, yy, la_sua, BIANCO, Allinea::sinistra, NERO);
  t.poligono({{dx + 0.0, yy + 7.0}, {dx + 9.0, yy + 1.0}, {dx + 9.0, yy + 14.0}}, ORO); t.poligono({{fine + 9.0, yy + 7.0}, {fine + 0.0, yy + 1.0}, {fine + 0.0, yy + 14.0}}, ORO);
  int riga = y + 428 - 38;
  for (const auto& r : p.profilo) { f_.medio.disegna(t, x + 18, riga, r, CHIARO); riga += 16; }
  f_.piccolo.disegna(t, LARGO / 2, 510, "su e giù: avversario     sinistra e destra: la sua auto     " + sc_.conferma + ": parti     " + (banco_->in_uso && banco_->profilo() ? comandi::scritta(comandi::Fonte::ovest, banco_->profilo()->famiglia) : std::string("C")) + ": ora e tempo     " + sc_.indietro + ": piste", CHIARO, Allinea::centro);
}

void Gioco::disegna_pausa(Tela& t) {
  for (int y = 0; y < ALTO; ++y) for (int x = 0; x < LARGO; ++x) { auto& c = t.riga(y)[x]; c = tono(static_cast<Rampa>(c >> 4), static_cast<float>(c & 15) * 0.45f, x, y); }
  const auto voci = voci_pausa();
  const int alta = 26, su = 372 - 10 - static_cast<int>(voci.size()) * alta;      // cresce verso l'alto: gli aiuti restano al loro posto
  lastra(t, 312, su - 44, 336, 440 - (su - 44));
  f_.titolo.disegna(t, LARGO / 2, su - 34, "PAUSA", ORO, Allinea::centro, NERO);
  for (int i = 0; i < static_cast<int>(voci.size()); ++i) { if (i == voce_) t.rettangolo(344, su + i * alta, 272, 24, tinta(ARANCIO, 5)); f_.grande.disegna(t, LARGO / 2, su + 5 + i * alta, voci[static_cast<size_t>(i)].first, i == voce_ ? BIANCO : CHIARO, Allinea::centro, NERO); }
  const auto& a = corsa_->gara->auto_.aiuti;
  const auto si = [](bool v) { return v ? "sì" : "no"; };
  f_.piccolo.disegna(t, LARGO / 2, 372, std::string("F6 cambio automatico: ") + si(a.cambio_automatico) + "     F7 antibloccaggio: " + si(a.antibloccaggio), CHIARO, Allinea::centro);
  f_.piccolo.disegna(t, LARGO / 2, 386, std::string("F8 trazione: ") + si(a.antislittamento) + "     F9 sterzo assistito: " + si(a.sterzo_assistito), CHIARO, Allinea::centro);
  f_.piccolo.disegna(t, LARGO / 2, 406, sc_.pad ? sc_.vista + " vista   " + sc_.rimetti + " rimetti   " + sc_.danni + " danni   " + sc_.dietro + " dietro" : "F1–F5 viste   " + sc_.rimetti + " rimetti   " + sc_.rivedi + " rivedi   " + sc_.danni + " danni   " + sc_.note + " note   " + sc_.dati + " dati", SPENTO, Allinea::centro);
  f_.piccolo.disegna(t, LARGO / 2, 420, "i tasti si scelgono in Impostazioni, pagina Comandi", SPENTO, Allinea::centro);
}
