#include "gioco_editor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <random>

#include "cornici.hpp"
#include "grafica/regia.hpp"
#include "nucleo/percorso.hpp"
#include "nucleo/pilota.hpp"

using namespace nucleo;
using namespace cornici;
using comandi::Fonte;

namespace {
constexpr const char* SCHEDE[] = {"strada", "curve", "in quota", "acrobazie", "bivi", "paesaggio", "terreno", "stampi"};
constexpr int TERRENO = 6, STAMPI = 7;
constexpr const char* FONDI[] = {"asfalto", "terra", "ghiaccio"};
enum Comando : int {
  C_SCHEDA = 0, C_SCAFFALE = 100, C_FONDO = 200, C_TESSERA = 300, C_SCENARIO = 400,
  C_GIRA = 500, C_SPECCHIA, C_PENNELLO_MENO, C_PENNELLO_PIU, C_ARREDA, C_SPOGLIA, C_LARGHE,
  C_PEZZO = 600, C_PENNA, C_GOMMA, C_PRELEVA, C_SCELTA, C_PLASTICO, C_PROVA, C_MENU,
  C_ANNULLA, C_RIPETI, C_AVVISO, C_COLLAUDO, C_SALVA, C_GRIGLIA, C_ZOOM, C_AIUTO,
  C_QUI = 1000, C_PROVA_QUI, C_COPIA, C_TAGLIA, C_INCOLLA, C_SVUOTA, C_STAMPO
};
constexpr const char* ATTREZZI[] = {"Pezzo", "Penna", "Gomma", "Preleva", "Selez.", "Plastico", "Prova", "Menu", "Annulla", "Ripeti", "Avvisi", "Collaudo", "Salva", "Griglia", "Zoom", "Aiuto"};
constexpr const char* TASTI_ATTREZZI[] = {"Tab", "W", "Canc", "I", "S", "V", "F5", "Esc", "Z", "Y", "C", "F7", "Ctrl S", "G", "+ -", "F1"};
constexpr const char* TERRE[] = {"Alza", "Scava", "Acqua", "Prosciuga", "Spiana", "Tessera"};
constexpr const char* NOTE_TERRE[] = {"Colline: il pennello alza il terreno e modella da solo pendii e spigoli.", "Abbassa le colline, sistemando i bordi.", "Laghi e fiumi: le rive in diagonale si fanno da sole.", "Toglie l'acqua.", "Riporta tutto in piano e all'asciutto.", "Una cella di terreno alla volta, com'era nell'editor del 1990. Permette anche le scarpate."};
constexpr const char* MENU[] = {"Continua a costruire", "Prova dal via", "Prova da qui", "Collaudo con tutte le auto", "Salva", "Salva con un altro nome", "Titolo, autore e note", "Apri una pista", "Nuova pista vuota", "Nuova pista a caso", "Esporta la pista", "Importa un file", "Incolla un codice", "Copia il codice", "Apri la cartella delle piste", "Aiuto", "Esci dal cantiere"};
constexpr int VOCI_MENU = 17;
std::string numero(double v, int n) { return virgola(v, n); }
bool e_sopra(std::uint8_t c) { const int m = posa_di(c).mattone; return m >= 16 && m <= 20; }           // la strada sta al primo piano
bool dentro(int x, int y, int zx, int zy, int w, int h) { return x >= zx && y >= zy && x < zx + w && y < zy + h; }
}  // namespace

SchermoEditor::SchermoEditor(Archivio& a, const Caratteri& f, const std::vector<Scheda>& garage, comandi::Banco& b, const Servizi& s) : a_(a), f_(f), garage_(garage), banco_(b), s_(s) {
  Bozza c;
  c.colle(1, 1, 1, true); segni_[0] = c.copia(0, 0, 2, 2, true);
  c = {}; c.colle(1, 1, 3, true); c.colle(1, 1, 1, false); segni_[1] = c.copia(0, 0, 2, 2, true);
  c = {}; c.acqua(2, 2, 3, true); segni_[2] = c.copia(1, 1, 3, 3, true);
  c = {}; c.acqua(2, 2, 5, true); c.acqua(2, 2, 1, false); segni_[3] = c.copia(1, 1, 3, 3, true);
  c = {}; segni_[4] = c.copia(0, 0, 2, 2, true);
  if (auto r = a_.ricoverata()) { carica(r->second, r->first); b_.segna(); di("ripresa la bozza lasciata in sospeso", 5); }
}
SchermoEditor::~SchermoEditor() { if (b_.modificata() && b_.quanti(1, 0xB5)) a_.ricovera(b_, nome_); }

Plastico& SchermoEditor::plastico() { auto& p = plastici_[b_.scenario]; if (!p) p = std::make_unique<Plastico>(b_.scenario); return *p; }

void SchermoEditor::carica(const Bozza& b, const std::string& nome) {
  b_ = b; nome_ = nome; sel_.reset(); in_mano_.reset(); viva_ = false; guaio_ = 0; prova_.reset(); quieto_ = 0;
  b_.salvata();
}
bool SchermoEditor::apri(const std::string& nome) {
  const int i = a_.trova(nome);
  if (i < 0) return false;
  const auto v = a_.voci()[static_cast<size_t>(i)];
  try {
    Bozza b = Archivio::apri(v.file);
    if (!v.mia) { b.titolo = v.titolo + ", variante"; b.autore.clear(); }
    carica(b, v.mia ? v.nome : "");
    di(v.mia ? "aperta " + v.titolo : v.titolo + " si apre come copia: l'originale non si tocca", 5);
  } catch (const std::exception& e) { di(e.what()); return false; }
  return true;
}

// ---- pezzi e cursore -----------------------------------------------------------------------------------------------
std::vector<int> SchermoEditor::scaffale() const {
  std::vector<int> v;
  if (scheda_ < TERRENO) { for (size_t i = 0; i < mattoni().size(); ++i) if (static_cast<int>(mattoni()[i].gruppo) == scheda_) v.push_back(static_cast<int>(i)); }
  else if (scheda_ == TERRENO) for (int i = 0; i < 6; ++i) v.push_back(i);
  else for (size_t i = 0; i < a_.stampi().size(); ++i) v.push_back(static_cast<int>(i));
  return v;
}
std::uint8_t SchermoEditor::codice() const {
  if (scheda_ >= TERRENO) return 0;
  const auto v = scaffale();
  Posa p{v[static_cast<size_t>(scelto_[static_cast<size_t>(scheda_)])], quarti_, fondo_};
  if (!p.codice()) p.fondo = 0;
  return p.codice();
}
Cella SchermoEditor::appoggio(std::uint8_t c) const {
  const int f = Pista::ingombro(c), w = f & 2 ? 2 : 1, h = f & 1 ? 2 : 1;
  return {std::clamp(static_cast<int>(std::floor(cx_ - (w - 1) * 0.5)), 0, LATO - w), std::clamp(static_cast<int>(std::floor(cz_ + (h - 1) * 0.5)), h - 1, LATO - 1)};
}
void SchermoEditor::scegli(int s, int q) {
  scheda_ = (s + 8) % 8;
  const int n = static_cast<int>(scaffale().size());
  scelto_[static_cast<size_t>(scheda_)] = n ? std::clamp(q, 0, n - 1) : 0;
  in_mano_.reset();
  if (scheda_ < TERRENO) attrezzo_ = Attrezzo::pezzo;
  else if (scheda_ == TERRENO) attrezzo_ = static_cast<Attrezzo>(static_cast<int>(Attrezzo::alza) + scelto_[TERRENO]);
  else if (n) { in_mano_ = a_.stampi()[static_cast<size_t>(scelto_[STAMPI])].r; attrezzo_ = Attrezzo::scelta; sel_.reset(); }
}
void SchermoEditor::gira(int q) {
  if (in_mano_) { for (int i = 0; i < (q & 3); ++i) in_mano_->gira(); return; }
  if (sel_ && attrezzo_ == Attrezzo::scelta) { di("prendi in mano la selezione (Ctrl X o Ctrl C) per girarla"); return; }
  quarti_ = (quarti_ + q) & 3;
}
void SchermoEditor::specchia() {
  if (in_mano_) { in_mano_->specchia(); return; }
  const Posa p = posa_di(specchiato(codice()));
  if (p.mattone < 0) return;
  const auto v = scaffale();
  for (size_t i = 0; i < v.size(); ++i) if (v[i] == p.mattone) scelto_[static_cast<size_t>(scheda_)] = static_cast<int>(i);
  quarti_ = p.quarti;
}
void SchermoEditor::insegui() {
  const int margine = px_, lato = px_ * LATO, x = static_cast<int>(cx_ * px_), z = static_cast<int>(cz_ * px_);
  if (x - margine < sx_) sx_ = x - margine;
  if (x + margine > sx_ + ML) sx_ = x + margine - ML;
  if (z - margine < sz_) sz_ = z - margine;
  if (z + margine > sz_ + ML) sz_ = z + margine - ML;
  sx_ = std::clamp(sx_, 0, lato - ML); sz_ = std::clamp(sz_, 0, lato - ML);
}
void SchermoEditor::ingrandisci(int v) {
  if (plastico_) { zoom_ = std::clamp(zoom_ * (v > 0 ? 1.25 : 0.8), 0.8, 9.0); return; }
  const int era = px_;
  px_ = std::clamp(v > 0 ? px_ * 2 : px_ / 2, 16, 64);
  if (px_ == era) return;
  // il punto sotto il cursore resta dov'è
  sx_ = static_cast<int>(cx_ * px_) - (static_cast<int>(cx_ * era) - sx_); sz_ = static_cast<int>(cz_ * px_) - (static_cast<int>(cz_ * era) - sz_);
  insegui();
}
std::string SchermoEditor::quota_testo(const Cella& c) const {
  const int t = b_.terreno(c.x, c.z);
  return t == 1 ? "acqua" : t >= 2 && t <= 5 ? "riva" : t == 6 ? "colle" : t >= 7 && t <= 10 ? "pendio" : t > 10 ? "spigolo" : "piano";
}
Vec3 SchermoEditor::partenza() const {
  const Cella c = qui();
  return {cx_ * CELLA, (b_.terreno(c.x, c.z) == 6 ? PIANO : 0) + (e_sopra(b_.cella(c.x, c.z)) ? PIANO : 0), cz_ * CELLA};
}

// ---- gesti ---------------------------------------------------------------------------------------------------------
void SchermoEditor::posa_qui() {
  const auto c = codice();
  const Cella a = appoggio(c);
  for (const auto& q : Bozza::impronta(c, a.x, a.z)) if (std::find(posati_.begin(), posati_.end(), q) != posati_.end()) return;       // trascinando non si calpesta ciò che si è appena posato
  std::string perche;
  if (!b_.puo(c, a.x, a.z, &perche)) { if (posati_.empty()) di(perche); return; }
  if (posati_.empty()) b_.segna();
  if (b_.posa(c, a.x, a.z)) s_.segna("pezzi_posati");
  for (const auto& q : Bozza::impronta(c, a.x, a.z)) posati_.push_back(q);
}
void SchermoEditor::terreno_qui() {
  const Cella c = qui();
  int tolti = 0;
  switch (attrezzo_) {
    case Attrezzo::alza: tolti = b_.colle(c.x, c.z, pennello_, true); break;
    case Attrezzo::scava: tolti = b_.colle(c.x, c.z, pennello_, false); break;
    case Attrezzo::acqua: tolti = b_.acqua(c.x, c.z, pennello_, true); break;
    case Attrezzo::prosciuga: tolti = b_.acqua(c.x, c.z, pennello_, false); break;
    case Attrezzo::spiana: tolti = b_.spiana(c.x, c.z, pennello_); break;
    case Attrezzo::tessera: tolti = b_.tessera(c.x, c.z, tessera_); break;
    default: break;
  }
  if (tolti) di(tolti == 1 ? "un pezzo tolto: quel terreno non lo reggeva (Z per ripensarci)" : std::to_string(tolti) + " pezzi tolti: quel terreno non li reggeva (Z per ripensarci)");
}
void SchermoEditor::comincia(bool tastiera) {
  const Cella c = qui();
  viva_ = true; da_tastiera_ = tastiera;
  posati_.clear();
  if (in_mano_) {
    const int x = std::clamp(c.x - in_mano_->w / 2, 0, std::max(0, LATO - in_mano_->w)), z = std::clamp(c.z - in_mano_->h / 2, 0, std::max(0, LATO - in_mano_->h));
    b_.segna();
    if (const int n = b_.incolla(*in_mano_, x, z)) di(std::to_string(n) + (n == 1 ? " pezzo non ci stava" : " pezzi non ci stavano"));
    if (scheda_ != STAMPI) { sel_ = {x, z, x + in_mano_->w - 1, z + in_mano_->h - 1}; in_mano_.reset(); }
    viva_ = false;
    return;
  }
  switch (attrezzo_) {
    case Attrezzo::pezzo: posa_qui(); break;
    case Attrezzo::gomma: case Attrezzo::preleva: viva_ = attrezzo_ == Attrezzo::gomma; if (viva_) { if (b_.cella(c.x, c.z)) { b_.segna(); b_.togli(c.x, c.z); posati_.push_back(c); } } else fai(C_QUI); break;
    case Attrezzo::penna: via_ = {c}; b_.segna(); break;
    case Attrezzo::scelta: sel_ = {c.x, c.z, c.x, c.z}; break;
    default: b_.segna(); terreno_qui(); posati_.push_back(c); break;
  }
}
void SchermoEditor::prosegui() {
  const Cella c = qui();
  switch (attrezzo_) {
    case Attrezzo::pezzo: posa_qui(); break;
    case Attrezzo::gomma: if (b_.cella(c.x, c.z)) { if (posati_.empty()) b_.segna(); b_.togli(c.x, c.z); posati_.push_back(c); } break;
    case Attrezzo::penna: {
      const auto prima = via_;
      while (!(via_.back() == c)) {                // un passo alla volta, prima lungo il lato più lontano
        const Cella u = via_.back();
        const int dx = c.x - u.x, dz = c.z - u.z;
        const Cella n = std::abs(dx) >= std::abs(dz) ? Cella{u.x + (dx > 0) - (dx < 0), u.z} : Cella{u.x, u.z + (dz > 0) - (dz < 0)};
        if (via_.size() > 1 && via_[via_.size() - 2] == n) via_.pop_back(); else via_.push_back(n);       // tornare indietro cancella
      }
      if (via_ == prima) break;
      b_.annulla(); b_.segna();                    // si ridisegna da capo ogni volta: si vede subito come verrà
      const int n = b_.strada(via_, fondo_, larghe_);
      if (n) di("qui la strada non passa: il terreno non lo permette", 1.5);
      break;
    }
    case Attrezzo::scelta: (*sel_)[2] = c.x; (*sel_)[3] = c.z; break;
    default: terreno_qui(); break;
  }
}
void SchermoEditor::finisci() {
  viva_ = false;
  if (attrezzo_ == Attrezzo::penna) { if (via_.size() < 2) { b_.annulla(); di("tieni premuto e trascina: la strada segue il cursore"); } else s_.segna("pezzi_posati", static_cast<double>(via_.size())); via_.clear(); }
}

// ---- comandi -------------------------------------------------------------------------------------------------------
void SchermoEditor::fai(int id) {
  if (id < C_SCAFFALE) { scegli(id, scelto_[static_cast<size_t>(id & 7)]); return; }
  if (id < C_FONDO) { scegli(scheda_, id - C_SCAFFALE); return; }
  if (id < C_TESSERA) { fondo_ = id - C_FONDO; return; }
  if (id < C_SCENARIO) { tessera_ = id - C_TESSERA; scegli(TERRENO, 5); return; }
  if (id < C_GIRA) { if (b_.scenario != id - C_SCENARIO) { b_.segna(); b_.scenario = id - C_SCENARIO; } return; }
  const auto prendi = [&](bool via) {
    if (!sel_) { di("prima seleziona una zona con lo strumento Selezione"); return; }
    const auto& s = *sel_;
    appunti_ = b_.copia(s[0], s[1], s[2], s[3], false);
    if (via) { b_.segna(); b_.cancella(s[0], s[1], s[2], s[3]); }
    in_mano_ = appunti_; sel_.reset(); if (scheda_ == STAMPI) scheda_ = 0;
    attrezzo_ = Attrezzo::scelta;
  };
  switch (id) {
    case C_GIRA: gira(1); break;
    case C_SPECCHIA: specchia(); break;
    case C_PENNELLO_MENO: pennello_ = std::max(1, pennello_ - 1); break;
    case C_PENNELLO_PIU: pennello_ = std::min(8, pennello_ + 1); break;
    case C_ARREDA: { b_.segna(); const int n = b_.arreda(std::random_device{}(), 0.6); di(std::to_string(n) + " fra alberi e costruzioni"); break; }
    case C_SPOGLIA: { b_.segna(); const int n = b_.spoglia(); di(n ? "tolti " + std::to_string(n) + " elementi di paesaggio" : "non c'era paesaggio da togliere"); break; }
    case C_LARGHE: larghe_ = !larghe_; di(larghe_ ? "la penna fa curve larghe dove può" : "la penna fa solo curve strette"); break;
    case C_PEZZO: if (scheda_ >= TERRENO) scegli(0, scelto_[0]); attrezzo_ = Attrezzo::pezzo; in_mano_.reset(); break;
    case C_PENNA: case C_GOMMA: case C_PRELEVA: case C_SCELTA: attrezzo_ = static_cast<Attrezzo>(id - C_PEZZO); in_mano_.reset(); if (scheda_ == STAMPI) scheda_ = 0; break;
    case C_QUI: {
      Cella c = qui(), te;
      if (!b_.testa(c.x, c.z, te)) { di("qui non c'è niente da prelevare"); break; }
      const Posa p = posa_di(b_.cella(te.x, te.z));
      if (p.mattone < 0) break;
      const int g = static_cast<int>(mattoni()[static_cast<size_t>(p.mattone)].gruppo);
      scheda_ = g;
      const auto v = scaffale();
      for (size_t i = 0; i < v.size(); ++i) if (v[i] == p.mattone) scelto_[static_cast<size_t>(g)] = static_cast<int>(i);
      quarti_ = p.quarti; fondo_ = p.fondo; attrezzo_ = Attrezzo::pezzo; in_mano_.reset();
      break;
    }
    case C_PLASTICO: plastico_ = !plastico_; if (plastico_ && !esame_) di("il plastico è quasi pronto"); break;
    case C_PROVA: da_qui_ = false; chiede_prova_ = true; break;
    case C_PROVA_QUI: da_qui_ = true; chiede_prova_ = true; break;
    case C_MENU: foglio_ = Foglio::menu; voce_ = 0; break;
    case C_ANNULLA: if (!b_.annulla()) di("niente da annullare"); break;
    case C_RIPETI: if (!b_.ripeti()) di("niente da ripetere"); break;
    case C_AVVISO: prossimo_avviso(); break;
    case C_COLLAUDO: collauda(); break;
    case C_SALVA: salva(false); break;
    case C_GRIGLIA: griglia_ = !griglia_; break;
    case C_ZOOM: if (px_ == 64) { px_ = 32; ingrandisci(-1); } else ingrandisci(1); break;
    case C_AIUTO: foglio_ = Foglio::aiuto; voce_ = 0; break;
    case C_COPIA: prendi(false); break;    // copia
    case C_TAGLIA: prendi(true); break;     // taglia
    case C_INCOLLA: if (appunti_) { in_mano_ = appunti_; attrezzo_ = Attrezzo::scelta; sel_.reset(); if (scheda_ == STAMPI) scheda_ = 0; } else di("non hai ancora copiato niente"); break;
    case C_SVUOTA: if (sel_) { b_.segna(); b_.cancella((*sel_)[0], (*sel_)[1], (*sel_)[2], (*sel_)[3]); } break;
    case C_STAMPO: {
      if (!sel_) { di("prima seleziona la zona da conservare"); break; }
      const Ritaglio r = b_.copia((*sel_)[0], (*sel_)[1], (*sel_)[2], (*sel_)[3], false);
      if (r.pezzi.empty()) { di("nella selezione non c'è nessun pezzo intero"); break; }
      scrivi("Che nome dai allo stampo?", "", 32, [this, r](const std::string& n) { if (n.empty()) return; di(a_.salva_stampo(r, n) ? "stampo salvato: lo trovi nella scheda stampi" : "non riesco a salvare lo stampo"); });
      break;
    }
    default: break;
  }
}
void SchermoEditor::prossimo_avviso() {
  if (guai_.empty() && esaminata() && !esame_->via->chiuso) { cx_ = std::clamp(esame_->via->fermo.x / CELLA, 0.5, LATO - 0.5); cz_ = std::clamp(esame_->via->fermo.z / CELLA, 0.5, LATO - 0.5); insegui(); di(esame_->via->difetto, 6); return; }
  if (guai_.empty()) { di(chiusa() ? "nessun avviso: la pista è a posto" : "nessun avviso"); return; }
  const Guaio& g = guai_[guaio_ % guai_.size()];
  guaio_ = (guaio_ + 1) % guai_.size();
  if (g.dove.x >= 0) { cx_ = g.dove.x + 0.5; cz_ = g.dove.z + 0.5; insegui(); }
  di(g.testo, 6);
}
void SchermoEditor::salva(bool altro) {
  if (!a_.scrivibile()) { di("qui non si può salvare"); return; }
  const auto scrivi_su = [this](const std::string& n) {
    try { a_.salva(b_, n); nome_ = Archivio::nome_di_file(n); a_.dimentica(); s_.segna("costruite/pista:" + nome_, 0); di("salvata come " + nome_ + ".TRK"); } catch (const std::exception& e) { di(e.what(), 6); }
  };
  if (!altro && !nome_.empty()) { scrivi_su(nome_); return; }
  scrivi("Titolo della pista", b_.titolo, 40, [this, scrivi_su](const std::string& n) {
    if (n.empty()) { di("senza un titolo non la salvo"); return; }
    b_.titolo = n;
    scrivi_su(a_.nome_libero(Archivio::nome_di_file(n)));
  });
}
void SchermoEditor::esporta() {
  try {
    const std::string n = !nome_.empty() ? nome_ : Archivio::nome_di_file(b_.titolo), c = a_.esporta(b_, n);
    if (s_.copia) s_.copia(b_.codice());
    if (s_.apri_cartella) s_.apri_cartella(c);
    s_.segna("condivise");
    di("esportata: " + n + ".pista, il TRK per il gioco del 1990 e il codice negli appunti", 8);
  } catch (const std::exception& e) { di(e.what(), 6); }
}
void SchermoEditor::importa_uno(const std::function<std::string()>& come) {
  try { const std::string n = come(); lascia_e([this, n] { apri(n); foglio_ = Foglio::nessuno; di("importata " + n, 5); }); } catch (const std::exception& e) { di(e.what(), 6); foglio_ = Foglio::nessuno; }
}
void SchermoEditor::incolla_codice() { const std::string t = s_.incolla ? s_.incolla() : ""; importa_uno([this, t] { return a_.importa_testo(t); }); }
void SchermoEditor::ricevi(const std::vector<std::string>& file) { if (!file.empty()) { for (size_t i = 1; i < file.size(); ++i) try { a_.importa_file(file[i]); } catch (const std::exception&) {} importa_uno([this, f = file[0]] { return a_.importa_file(f); }); } }
void SchermoEditor::scrivi(const std::string& d, const std::string& ora, size_t massimo, std::function<void(const std::string&)> poi) {
  foglio_ = Foglio::scrivi; domanda_ = d; testo_ = ora; proposto_ = !ora.empty(); massimo_ = massimo; poi_ = std::move(poi);
  if (s_.scrittura) s_.scrittura(true);
}
void SchermoEditor::chiedi(const std::string& d, std::vector<std::pair<std::string, std::function<void()>>> r) { foglio_ = Foglio::domanda; domanda_ = d; risposte_ = std::move(r); voce_ = 0; }
void SchermoEditor::lascia_e(const std::function<void()>& poi) {
  if (!b_.modificata() || !b_.quanti(1, 0xB5)) { poi(); return; }
  chiedi("La pista su cui stai lavorando ha modifiche non salvate.", {{"Torna alla pista", [] {}}, {"Salvala, poi continua", [this, poi] { if (nome_.empty()) { if (b_.titolo.empty()) b_.titolo = "Senza titolo"; nome_ = a_.nome_libero(Archivio::nome_di_file(b_.titolo)); } salva(false); if (!b_.modificata()) poi(); }}, {"Lascia perdere le modifiche", poi}});
}
void SchermoEditor::mescola() {
  b_.segna();
  b_.scenario = ricetta_[5];
  const unsigned seme = std::random_device{}();
  if (!b_.genera({seme, ricetta_[0], ricetta_[1], ricetta_[2], ricetta_[3]})) { b_.annulla(); di("non è venuta bene: riprova"); return; }
  b_.scenario = ricetta_[5];
  if (ricetta_[4]) b_.arreda(seme, ricetta_[4] * 0.33);
  sel_.reset(); in_mano_.reset();
}

// ---- esame e collaudo ----------------------------------------------------------------------------------------------
void SchermoEditor::esamina() {
  if (arriva_.valid() && arriva_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { try { esame_ = arriva_.get(); } catch (const std::exception& e) { di(e.what()); } }
  if (arriva_.valid() || viva_ || quieto_ < 0.35 || (esame_ && esame_->firma == firma_)) return;
  arriva_ = std::async(std::launch::async, [d = b_.trk(), firma = firma_, n = ++numero_, titolo = b_.titolo, s = garage_[quale_auto]] {
    auto e = std::make_shared<Esame>();
    e->firma = firma; e->numero = n;
    auto p = std::make_shared<Pista>(Pista::costruisci(d, titolo));
    auto v = std::make_shared<Percorso>(Percorso::traccia(*p));
    Tipo prima = Tipo::rettilineo;
    size_t sconnessi = 0;
    for (const auto& q : v->via) {
      if (q.tipo != prima) {
        e->giri += q.tipo == Tipo::giro_della_morte; e->viti += q.tipo == Tipo::avvitamento; e->tubi += q.tipo == Tipo::imbocco_tubo && prima != Tipo::tubo;
        e->curve += q.tipo == Tipo::curva_stretta || q.tipo == Tipo::curva_larga || q.tipo == Tipo::curva_sopraelevata || q.tipo == Tipo::curva_viadotto;
      }
      prima = q.tipo; sconnessi += q.fondo == Mat::terra || q.fondo == Mat::ghiaccio;
      const Cella c{static_cast<int>(q.c.x / CELLA), static_cast<int>(q.c.z / CELLA)};
      if (e->passa.empty() || !(e->passa.back() == c)) e->passa.push_back(c);
    }
    if (!v->via.empty()) { e->terra = static_cast<double>(sconnessi) / static_cast<double>(v->via.size()); e->stima = calcola_andatura(*v, s, 0.82).giro_stimato; }
    e->pista = std::move(p); e->via = std::move(v);
    return std::shared_ptr<const Esame>(e);
  });
}
bool SchermoEditor::collaudata() const { if (!prova_) return false; const std::lock_guard l(prova_->m); return std::all_of(prova_->righe.begin(), prova_->righe.end(), [](const Prova::Riga& r) { return r.finita; }); }
void SchermoEditor::collauda() {
  if (prova_ && prova_->firma == firma_) { foglio_ = Foglio::collaudo; return; }
  if (!esaminata()) { di("aspetto che la pista sia pronta: riprova fra un attimo"); return; }
  if (!esame_->via->chiuso) { di("il collaudo vuole una pista chiusa: " + esame_->via->difetto, 6); return; }
  prova_ = std::make_unique<Prova>();
  prova_->firma = firma_;
  for (const auto& s : garage_) prova_->righe.push_back({s.breve, s.id});
  for (int k = 0; k < 4; ++k) prova_->fili.emplace_back([p = prova_.get(), e = esame_, garage = garage_](const std::stop_token& basta) {
    for (;;) {
      size_t i;
      { const std::lock_guard l(p->m); if (p->prossima >= garage.size() || basta.stop_requested()) return; i = p->prossima++; }
      Pilota pil(*e->via, garage[i]);
      Gara g(*e->pista, *e->via, garage[i]);
      double meglio = 0, da = 0;
      std::vector<Vec3> guai;
      while (g.fase != Fase::arrivo && g.rimesse < 15 && g.tempo < std::max(600.0, e->via->lunghezza / 8)) {
        if (basta.stop_requested()) return;
        g.passo(pil.guida(g.auto_, g.indice));
        if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
        if (g.fase == Fase::incidente || (g.fase == Fase::corsa && (g.tempo - da > 20 || pil.si_arrende()))) { guai.push_back(g.auto_.pos); g.rimetti(); pil.ripresa(); da = g.tempo; }
      }
      const std::lock_guard l(p->m);
      auto& r = p->righe[i];
      r.finita = true; r.arrivata = g.fase == Fase::arrivo; r.tempo = g.tempo; r.massima = g.velocita_massima; r.rimesse = g.rimesse;
      p->guai.insert(p->guai.end(), guai.begin(), guai.end());
    }
  });
  foglio_ = Foglio::collaudo;
}
void SchermoEditor::dalla_prova(const Vec3& dove, double tempo, const std::string& a) {
  cx_ = std::clamp(dove.x / CELLA, 0.5, LATO - 0.5); cz_ = std::clamp(dove.z / CELLA, 0.5, LATO - 0.5); insegui();
  if (tempo > 0 && (b_.tempo_autore <= 0 || tempo < b_.tempo_autore)) { b_.tempo_autore = tempo; b_.auto_autore = a; if (!nome_.empty() && !b_.modificata()) salva(false); di("tempo dell'autore: " + tempo_testo(tempo) + " con la " + a, 6); }
  else di("sei tornato dove hai lasciato l'auto", 4);
}

// ---- un quadro -----------------------------------------------------------------------------------------------------
SchermoEditor::Esito SchermoEditor::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt); quieto_ += dt; ricovero_ += dt;
  chiede_prova_ = chiede_uscita_ = false;
  if (const auto f = b_.firma(); f != firma_ || (guai_.empty() && numero_ == 0)) { if (f != firma_) { quieto_ = 0; guaio_ = 0; } firma_ = f; guai_ = b_.guai(); }
  if (ricovero_ > 20) { ricovero_ = 0; if (b_.modificata() && b_.quanti(1, 0xB5)) a_.ricovera(b_, nome_); }
  esamina();
  if (!t.file.empty()) { ricevi(t.file); return Esito::resta; }
  Esito e = Esito::resta;
  if (foglio_ != Foglio::nessuno) { passo_foglio(t, dt, e); if (chiede_prova_) e = Esito::prova; if (chiede_uscita_) e = Esito::esci; if (e != Esito::resta) foglio_ = Foglio::nessuno; }
  else {
    const Cella prima = qui();
    const auto& st = banco_.stato;
    const bool pad = banco_.in_uso;
    const double lx = st.di(Fonte::lx_piu) - st.di(Fonte::lx_meno), ly = st.di(Fonte::ly_piu) - st.di(Fonte::ly_meno), rx = st.di(Fonte::rx_piu) - st.di(Fonte::rx_meno), ry = st.di(Fonte::ry_piu) - st.di(Fonte::ry_meno);
    const bool leva = pad && std::hypot(lx, ly) > 0.25;
    bool premuto = false, rilasciato = false, tastiera = false;
    // il mouse
    const auto& m = t.mouse;
    const bool su_mappa = dentro(m.x, m.y, MX, MY, ML, ML);
    if (plastico_) {
      if (su_mappa && (m.tenuto || m.destro_tenuto) && m.mosso) { giro_ -= m.dx * 0.008; alto_ = std::clamp(alto_ + m.dy * 0.006, 0.22, 1.5); }
      if (su_mappa && m.medio_tenuto && m.mosso) centro_ = centro_ + (Plastico::punto_a_terra(ML / 2, ML / 2, ML, ML, giro_, alto_, zoom_, centro_) - Plastico::punto_a_terra(ML / 2 + m.dx, ML / 2 + m.dy, ML, ML, giro_, alto_, zoom_, centro_));
      if (leva) { giro_ += lx * dt * 1.6; alto_ = std::clamp(alto_ - ly * dt * 0.9, 0.22, 1.5); }
      if (pad && std::hypot(rx, ry) > 0.25) centro_ = centro_ + (Sguardo::di(giro_, 1.4, 1).d * rx - Sguardo::di(giro_, 1.4, 1).a * ry) * (dt * 700 / zoom_);
      if (t.sinistra && !leva) giro_ += 0.12;
      if (t.destra && !leva) giro_ -= 0.12;
      if (t.su && !leva) alto_ = std::min(1.5, alto_ + 0.08);
      if (t.giu && !leva) alto_ = std::max(0.22, alto_ - 0.08);
      centro_ = {std::clamp(centro_.x, 0.0, LATO * CELLA), 0, std::clamp(centro_.z, 0.0, LATO * CELLA)};
    } else {
      if (su_mappa && (m.mosso || m.premuto || m.destro)) { cx_ = std::clamp((m.x - MX + sx_ + 0.5) / px_, 0.01, LATO - 0.01); cz_ = std::clamp((MY + ML - 1 - m.y + sz_ + 0.5) / px_, 0.01, LATO - 0.01); }
      if (su_mappa && m.medio_tenuto && m.mosso) { sx_ = std::clamp(sx_ - m.dx, 0, px_ * LATO - ML); sz_ = std::clamp(sz_ + m.dy, 0, px_ * LATO - ML); }
      if (scaffale_attivo_ && !leva) {
        const int n = static_cast<int>(scaffale().size()), q = scelto_[static_cast<size_t>(scheda_)], v = q + (t.destra ? 1 : 0) - (t.sinistra ? 1 : 0) + (t.giu ? 6 : 0) - (t.su ? 6 : 0);
        if (v != q && v >= 0 && v < n) scegli(scheda_, v);
      } else {
        if (leva) { const double k = std::pow(std::min(1.0, (std::hypot(lx, ly) - 0.2) / 0.75), 1.7) * 20 * dt * (px_ == 16 ? 1.0 : px_ == 32 ? 0.7 : 0.45) / std::hypot(lx, ly); cx_ = std::clamp(cx_ + lx * k, 0.01, LATO - 0.01); cz_ = std::clamp(cz_ - ly * k, 0.01, LATO - 0.01); insegui(); }
        else if (t.su || t.giu || t.sinistra || t.destra) {
          const int k = t.maiusc ? 5 : 1;
          cx_ = std::clamp(std::floor(cx_) + 0.5 + k * ((t.destra ? 1 : 0) - (t.sinistra ? 1 : 0)), 0.5, LATO - 0.5); cz_ = std::clamp(std::floor(cz_) + 0.5 + k * ((t.su ? 1 : 0) - (t.giu ? 1 : 0)), 0.5, LATO - 0.5);
          insegui();
        }
      }
      if (su_mappa && m.premuto) premuto = true;
      if (m.lasciato && viva_ && !da_tastiera_) rilasciato = true;
    }
    if (m.rotella && (su_mappa || plastico_)) { if (t.maiusc) gira(m.rotella > 0 ? 3 : 1); else ingrandisci(m.rotella); }
    else if (m.rotella && dentro(m.x, m.y, PX, 48, PW, 132)) { const int n = static_cast<int>(scaffale().size()), q = scelto_[static_cast<size_t>(scheda_)] - m.rotella; if (q >= 0 && q < n) scegli(scheda_, q); }
    if (m.premuto && !su_mappa) for (const auto& z : zone()) if (!z.spento && dentro(m.x, m.y, z.x, z.y, z.w, z.h)) { fai(z.id); break; }
    // tastiera e tasti del pad
    const auto k = [&](const char* n) { return t.battuto(n); };
    if (t.battuto("Return") || t.battuto("Keypad Enter")) { if (scaffale_attivo_) scaffale_attivo_ = false; else { premuto = true; tastiera = true; } }
    const bool sud = pad && st.di(Fonte::sud) > 0.5f;
    if (sud && !tenuto_) { if (scaffale_attivo_) scaffale_attivo_ = false; else premuto = true; }
    if (!sud && tenuto_ && viva_ && !da_tastiera_) rilasciato = true;
    tenuto_ = sud;
    if (t.ctrl) {
      if (k("Z")) fai(t.maiusc ? C_RIPETI : C_ANNULLA); else if (k("Y")) fai(C_RIPETI); else if (k("S")) fai(C_SALVA); else if (k("C")) fai(C_COPIA); else if (k("X")) fai(C_TAGLIA); else if (k("V")) fai(C_INCOLLA);
      else if (k("A")) { attrezzo_ = Attrezzo::scelta; in_mano_.reset(); sel_ = {0, 0, LATO - 1, LATO - 1}; } else if (k("O")) { foglio_ = Foglio::apri; voce_ = 0; } else if (k("E")) esporta(); else if (k("B")) fai(C_STAMPO);
    } else {
      static constexpr const char* NUMERI[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
      for (int i = 0; i < 8; ++i) if (k(NUMERI[i])) fai(i);
      if (k("R")) gira(t.maiusc ? 3 : 1);
      if (k("X")) specchia();
      if (k("Z")) fai(C_ANNULLA);
      if (k("Y")) fai(C_RIPETI);
      if (k("T")) fondo_ = (fondo_ + 1) % 3;
      if (k("Q")) scegli(scheda_, scelto_[static_cast<size_t>(scheda_)] - 1);
      if (k("E")) scegli(scheda_, scelto_[static_cast<size_t>(scheda_)] + 1);
      if (k("W")) fai(attrezzo_ == Attrezzo::penna ? C_PEZZO : C_PENNA);
      if (k("D")) fai(C_LARGHE);
      if (k("S")) fai(C_SCELTA);
      if (k("I")) fai(C_QUI);
      if (k("G")) fai(C_GRIGLIA);
      if (k("L")) mostra_via_ = !mostra_via_;
      if (k("V")) fai(C_PLASTICO);
      if (k("C")) fai(C_AVVISO);
      if (k("Space")) scaffale_attivo_ = !scaffale_attivo_;
      if (k("Tab")) { static constexpr int GIRO[] = {C_PEZZO, C_PENNA, C_GOMMA, C_SCELTA}; int q = 0; for (int i = 0; i < 4; ++i) if (static_cast<int>(attrezzo_) == GIRO[i] - C_PEZZO) q = i + 1; fai(GIRO[q % 4]); }
      if (k("PageUp") || k("Keypad +") || k("=")) ingrandisci(1);
      if (k("PageDown") || k("Keypad -") || k("-")) ingrandisci(-1);
      if (k("Home")) { cx_ = cz_ = 15.5; if (esame_ && esame_->pista->traguardo.valido) { cx_ = esame_->pista->traguardo.centro.x / CELLA; cz_ = esame_->pista->traguardo.centro.z / CELLA; } insegui(); }
      if (k("[") || k(",")) fai(C_PENNELLO_MENO);
      if (k("]") || k(".")) fai(C_PENNELLO_PIU);
      if (k("F1")) fai(C_AIUTO);
      if (k("F5")) fai(t.maiusc ? C_PROVA_QUI : C_PROVA);
      if (k("F6")) fai(C_PROVA_QUI);
      if (k("F7")) fai(C_COLLAUDO);
    }
    const bool via = k("Delete") || k("Backspace") || (pad && t.colpo(Fonte::ovest)) || (su_mappa && !plastico_ && m.destro);
    if (via) {
      if (in_mano_) { in_mano_.reset(); if (scheda_ == STAMPI) scegli(0, scelto_[0]); }
      else if (sel_ && !m.destro) { fai(C_SVUOTA); }
      else if (!plastico_) { const Cella c = qui(); if (b_.cella(c.x, c.z)) { b_.segna(); b_.togli(c.x, c.z); } }
    }
    if (pad) {
      if (t.colpo(Fonte::nord)) scaffale_attivo_ = !scaffale_attivo_;
      if (t.colpo(Fonte::rb)) { if (scaffale_attivo_) scegli(scheda_ + 1, scelto_[static_cast<size_t>((scheda_ + 1) & 7)]); else gira(1); }
      if (t.colpo(Fonte::lb)) { if (scaffale_attivo_) scegli(scheda_ + 7, scelto_[static_cast<size_t>((scheda_ + 7) & 7)]); else gira(3); }
      if (t.colpo(Fonte::rt)) { if (scaffale_attivo_) fondo_ = (fondo_ + 1) % 3; else fai(C_RIPETI); }
      if (t.colpo(Fonte::lt)) { if (scaffale_attivo_) specchia(); else fai(C_ANNULLA); }
      if (t.colpo(Fonte::ls)) fai(C_QUI);
      if (t.colpo(Fonte::rs)) fai(C_PLASTICO);
      if (t.colpo(Fonte::back)) { static constexpr int GIRO[] = {C_PEZZO, C_PENNA, C_GOMMA, C_SCELTA}; int q = 0; for (int i = 0; i < 4; ++i) if (static_cast<int>(attrezzo_) == GIRO[i] - C_PEZZO) q = i + 1; fai(GIRO[q % 4]); }
      if (!plastico_) { if (t.colpo(Fonte::ry_meno)) ingrandisci(1); if (t.colpo(Fonte::ry_piu)) ingrandisci(-1); if (t.colpo(Fonte::rx_piu)) scegli(scheda_, scelto_[static_cast<size_t>(scheda_)] + 1); if (t.colpo(Fonte::rx_meno)) scegli(scheda_, scelto_[static_cast<size_t>(scheda_)] - 1); }
    }
    if (t.indietro || (t.pausa && pad)) {          // si torna indietro di un passo alla volta, poi c'è il menu
      if (t.pausa) fai(C_MENU);
      else if (viva_) { finisci(); b_.annulla(); }
      else if (scaffale_attivo_) scaffale_attivo_ = false;
      else if (in_mano_) { in_mano_.reset(); if (scheda_ == STAMPI) scegli(0, scelto_[0]); }
      else if (sel_) sel_.reset();
      else if (plastico_) plastico_ = false;
      else fai(C_MENU);
      premuto = false;
    }
    if (!plastico_ && foglio_ == Foglio::nessuno) {
      if (viva_ && !(qui() == prima)) prosegui();
      if (premuto && viva_ && da_tastiera_) finisci();
      else if (premuto && !viva_) { comincia(tastiera); if (viva_ && tastiera && attrezzo_ != Attrezzo::penna && attrezzo_ != Attrezzo::scelta) viva_ = false; }
      if (rilasciato && viva_) finisci();
    } else if (viva_) finisci();
  }
  if (chiede_prova_) {
    if (!b_.quanti(1, 0xB5)) { di("prima costruisci un po' di strada"); return Esito::resta; }
    if (!da_qui_ && std::any_of(guai_.begin(), guai_.end(), [](const Guaio& g) { return g.grado == 2 && g.dove.x < 0; })) { di("per partire dal via serve un traguardo; da qui puoi provare con F6", 6); return Esito::resta; }
    if (b_.modificata()) a_.ricovera(b_, nome_);
    foglio_ = Foglio::nessuno;
    return Esito::prova;
  }
  return e;
}

void SchermoEditor::voce_menu(int v, Esito&) {
  foglio_ = Foglio::nessuno;
  switch (v) {
    case 1: fai(C_PROVA); break;
    case 2: fai(C_PROVA_QUI); break;
    case 3: collauda(); break;
    case 4: salva(false); break;
    case 5: salva(true); break;
    case 6: foglio_ = Foglio::scheda; voce_ = 0; break;
    case 7: foglio_ = Foglio::apri; voce_ = 0; break;
    case 8: lascia_e([this] { const int s = b_.scenario; Bozza n; n.scenario = s; n.autore = b_.autore; carica(n, ""); a_.dimentica(); foglio_ = Foglio::nessuno; di("foglio bianco"); }); break;
    case 9: lascia_e([this] { Bozza n; n.autore = b_.autore; ricetta_[5] = b_.scenario; carica(n, ""); mescola(); foglio_ = Foglio::caso; voce_ = 6; }); break;
    case 10: esporta(); break;
    case 11: if (s_.scegli_file) { s_.scegli_file(); di("scegli un file .TRK o .pista; puoi anche trascinarlo qui sopra", 8); } break;
    case 12: incolla_codice(); break;
    case 13: if (s_.copia) { s_.copia(b_.codice()); s_.segna("condivise"); } di("codice negli appunti: " + std::to_string(b_.codice().size()) + " caratteri, da incollare dove vuoi", 6); break;
    case 14: if (s_.apri_cartella && a_.scrivibile()) { std::error_code x; std::filesystem::create_directories(a_.cartella(), x); s_.apri_cartella(a_.cartella()); } break;
    case 15: foglio_ = Foglio::aiuto; voce_ = 0; break;
    case 16: if (b_.modificata() && b_.quanti(1, 0xB5)) a_.ricovera(b_, nome_); chiede_uscita_ = true; break;
    default: break;
  }
}
void SchermoEditor::passo_foglio(const Tasti& t, double, Esito& e) {
  const auto muovi = [&](int n) { if (t.su) voce_ = (voce_ + n - 1) % n; if (t.giu) voce_ = (voce_ + 1) % n; };
  const auto clic = [&](int y0, int passo, int n) {            // la riga sotto il mouse; vero se si è premuto
    if (!dentro(t.mouse.x, t.mouse.y, PX, y0, PW, passo * n)) return false;
    const int v = (t.mouse.y - y0) / passo;
    if (t.mouse.mosso || t.mouse.premuto) voce_ = v;
    return t.mouse.premuto;
  };
  switch (foglio_) {
    case Foglio::menu: muovi(VOCI_MENU); if (clic(62, 25, VOCI_MENU) || t.conferma) voce_menu(voce_, e); else if (t.indietro || t.pausa) foglio_ = Foglio::nessuno; break;
    case Foglio::apri: {
      const int n = static_cast<int>(a_.voci().size()), vis = 17;
      const int da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
      muovi(n);
      if (t.sinistra) voce_ = std::max(0, voce_ - 10);
      if (t.destra) voce_ = std::min(n - 1, voce_ + 10);
      if (t.mouse.rotella) voce_ = std::clamp(voce_ - t.mouse.rotella * 3, 0, n - 1);
      bool ok = t.conferma;
      if (t.mouse.premuto && dentro(t.mouse.x, t.mouse.y, PX, 62, 200, 24 * vis)) { const int v = da + (t.mouse.y - 62) / 24; if (v < n) { ok = v == voce_; voce_ = v; } }
      if (ok) { const std::string nm = a_.voci()[static_cast<size_t>(voce_)].nome; lascia_e([this, nm] { foglio_ = Foglio::nessuno; apri(nm); }); }
      else if (t.battuto("Delete") || t.colpo(Fonte::ovest)) {
        const auto v = a_.voci()[static_cast<size_t>(voce_)];
        if (!v.mia) di("le piste del gioco non si cancellano");
        else chiedi("Sposto " + v.titolo + " nel cestino? Il file resta nella cartella piste/cestino.", {{"No, tienila", [this] { foglio_ = Foglio::apri; }}, {"Sì, nel cestino", [this, v] { a_.cestina(v.nome); if (nome_ == v.nome) nome_.clear(); voce_ = 0; foglio_ = Foglio::apri; }}});
      }
      else if (t.indietro) foglio_ = Foglio::nessuno;
      break;
    }
    case Foglio::scrivi: {
      if (proposto_ && (!t.testo.empty() || (t.ctrl && t.battuto("V")) || t.battuto("Backspace") || t.battuto("Delete"))) { testo_.clear(); proposto_ = false; }
      else if (t.su || t.giu || t.sinistra || t.destra) proposto_ = false;
      for (const unsigned char c : t.testo) if (testo_.size() < massimo_ || (c & 0xC0) == 0x80) testo_ += static_cast<char>(c);
      const auto togli = [&] { while (!testo_.empty()) { const auto c = static_cast<unsigned char>(testo_.back()); testo_.pop_back(); if ((c & 0xC0) != 0x80) break; } };
      if (t.battuto("Backspace")) togli();
      if (t.ctrl && t.battuto("V") && s_.incolla) { for (const char c : s_.incolla()) if (testo_.size() < massimo_ && static_cast<unsigned char>(c) >= 32) testo_ += c; }
      if (banco_.in_uso) {                         // col solo gamepad: su e giù cambiano la lettera, destra la conferma
        static const std::string L = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
        if ((t.su || t.giu)) { if (testo_.empty()) testo_ = "A"; else { const size_t i = L.find(maiuscole(testo_.substr(testo_.size() - 1))); togli(); testo_ += L[i == std::string::npos ? 0 : (i + (t.su ? 1 : L.size() - 1)) % L.size()]; } }
        if (t.destra && testo_.size() < massimo_) testo_ += "A";
        if (t.sinistra || t.colpo(Fonte::ovest)) togli();
      }
      if (t.conferma || t.indietro) {
        if (s_.scrittura) s_.scrittura(false);
        foglio_ = Foglio::nessuno;
        while (!testo_.empty() && testo_.back() == ' ') testo_.pop_back();
        if (t.conferma) { const auto p = std::move(poi_); poi_ = nullptr; p(testo_); }
      }
      break;
    }
    case Foglio::scheda:
      muovi(4);
      if (clic(70, 40, 4) || t.conferma) {
        const auto torna = [this] { foglio_ = Foglio::scheda; b_.segna(); };
        if (voce_ == 0) scrivi("Titolo della pista", b_.titolo, 40, [this, torna](const std::string& s) { torna(); b_.titolo = s; voce_ = 0; });
        else if (voce_ == 1) scrivi("Autore: resta scritto nei file che esporti", b_.autore, 30, [this, torna](const std::string& s) { torna(); b_.autore = s; voce_ = 1; });
        else if (voce_ == 2) scrivi("Note per chi la guiderà", b_.note, 180, [this, torna](const std::string& s) { torna(); b_.note = s; voce_ = 2; });
        else foglio_ = Foglio::nessuno;
      } else if (t.indietro) foglio_ = Foglio::nessuno;
      break;
    case Foglio::caso: {
      static constexpr int QUANTI[] = {3, 4, 3, 3, 4, 5};
      muovi(8);
      const bool c = clic(70, 34, 8) || t.conferma;
      if (voce_ < 6 && (t.sinistra || t.destra || c)) { auto& r = ricetta_[static_cast<size_t>(voce_)]; r = (r + (t.sinistra ? QUANTI[voce_] - 1 : 1)) % QUANTI[voce_]; if (voce_ == 5) b_.scenario = r; }
      else if (c && voce_ == 6) mescola();
      else if (c || t.indietro) foglio_ = Foglio::nessuno;
      break;
    }
    case Foglio::collaudo: if (t.conferma || t.indietro || (t.mouse.premuto && t.mouse.x >= PX)) foglio_ = Foglio::nessuno; else if (t.battuto("C") || t.colpo(Fonte::nord)) { if (prova_) { const std::lock_guard l(prova_->m); if (!prova_->guai.empty()) { const Vec3 g = prova_->guai[guaio_++ % prova_->guai.size()]; cx_ = std::clamp(g.x / CELLA, 0.5, LATO - 0.5); cz_ = std::clamp(g.z / CELLA, 0.5, LATO - 0.5); insegui(); } } } break;
    case Foglio::aiuto: if (t.destra || t.sinistra || (t.mouse.premuto && t.mouse.x >= PX)) voce_ ^= 1; if (t.conferma || t.indietro || t.battuto("F1")) foglio_ = Foglio::nessuno; break;
    case Foglio::domanda: {
      const int n = static_cast<int>(risposte_.size());
      muovi(n);
      if (clic(150, 34, n) || t.conferma) { const auto r = risposte_[static_cast<size_t>(std::min(voce_, n - 1))].second; foglio_ = Foglio::nessuno; r(); }
      else if (t.indietro) { foglio_ = Foglio::nessuno; risposte_[0].second(); }
      break;
    }
    case Foglio::nessuno: break;
  }
}

// ---- disegno -------------------------------------------------------------------------------------------------------
std::vector<SchermoEditor::Zona> SchermoEditor::zone() const {
  std::vector<Zona> z;
  for (int i = 0; i < 8; ++i) z.push_back({PX + i * 58, MY, 57, 20, C_SCHEDA + i, SCHEDE[i], i == scheda_});
  const auto v = scaffale();
  const int scelto = scelto_[static_cast<size_t>(scheda_)];
  if (scheda_ != TERRENO) { const int da = scelto / 12 * 12; for (int i = da; i < std::min(da + 12, static_cast<int>(v.size())); ++i) z.push_back({PX + (i - da) % 6 * 78, 49 + (i - da) / 6 * 65, 76, 63, C_SCAFFALE + i, "", i == scelto && (attrezzo_ == Attrezzo::pezzo || scheda_ == STAMPI)}); }
  else {
    for (int i = 0; i < 6; ++i) z.push_back({PX + i * 78, 49, 76, 80, C_SCAFFALE + i, TERRE[i], i == scelto && attrezzo_ >= Attrezzo::alza});
    for (int i = 0; i < 19; ++i) z.push_back({PX + 2 + i * 24, 134, 23, 40, C_TESSERA + i, "", attrezzo_ == Attrezzo::tessera && i == tessera_});
  }
  if (scheda_ == TERRENO) {
    z.push_back({PX, 182, 24, 20, C_PENNELLO_MENO, "-"}); z.push_back({PX + 92, 182, 24, 20, C_PENNELLO_PIU, "+"});
    for (int i = 0; i < 5; ++i) z.push_back({PX + 126 + i * 68, 182, 66, 20, C_SCENARIO + i, nome_scenario(i), b_.scenario == i});
  } else if (scheda_ == 5) {
    z.push_back({PX, 182, 90, 20, C_GIRA, "Gira   R"});
    z.push_back({PX + 160, 182, 150, 20, C_ARREDA, "Arreda tutta la pista"}); z.push_back({PX + 316, 182, 150, 20, C_SPOGLIA, "Togli il paesaggio"});
  } else {
    const auto k = codice();
    const bool fondi = scheda_ < TERRENO && mattoni()[static_cast<size_t>(posa_di(k).mattone)].codici[1][0];
    for (int i = 0; i < 3; ++i) z.push_back({PX + i * 66, 182, 64, 20, C_FONDO + i, FONDI[i], fondo_ == i, !fondi && attrezzo_ != Attrezzo::penna});
    z.push_back({PX + 206, 182, 74, 20, C_GIRA, "Gira   R"}); z.push_back({PX + 282, 182, 84, 20, C_SPECCHIA, "Specchia   X"});
    z.push_back({PX + 368, 182, 98, 20, C_LARGHE, larghe_ ? "Penna: larghe" : "Penna: strette", attrezzo_ == Attrezzo::penna});
  }
  for (int i = 0; i < 16; ++i) {
    const int id = C_PEZZO + i;
    const bool acceso = id == C_PLASTICO ? plastico_ : id == C_GRIGLIA ? griglia_ : i < 5 && static_cast<int>(attrezzo_) == i && !(i == 0 && scheda_ >= TERRENO);
    z.push_back({PX + i % 8 * 58, 432 + i / 8 * 38, 57, 36, id, ATTREZZI[i], acceso, (id == C_ANNULLA && !b_.passi())});
  }
  return z;
}

void SchermoEditor::disegna(Tela& t) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.4, 1.2);
  t.rettangolo(MX - 1, MY - 1, ML + 2, ML + 2, tinta(GRIGIO, 0));
  disegna_mappa(t);
  // in cima: che pista è
  const std::string titolo = b_.titolo.empty() ? (nome_.empty() ? "pista nuova" : nome_) : b_.titolo;
  int x = f_.grande.disegna(t, 8, 6, titolo, BIANCO, Allinea::sinistra, NERO);
  if (b_.modificata()) x = f_.medio.disegna(t, x + 6, 8, "da salvare", tinta(ARANCIO, 11));
  if (!b_.autore.empty()) f_.piccolo.disegna(t, x + 10, 10, "di " + b_.autore, SPENTO);
  if (b_.tempo_autore > 0) f_.piccolo.disegna(t, LARGO - 8, 10, "tempo dell'autore " + tempo_testo(b_.tempo_autore) + " (" + b_.auto_autore + ")", tinta(VERDE, 11), Allinea::destra);
  if (foglio_ == Foglio::nessuno) disegna_pannello(t); else disegna_foglio(t);
  // in fondo: dov'è il cursore e che cosa fanno i tasti
  const Cella c = qui();
  std::string cosa = "colonna " + std::to_string(c.x + 1) + ", riga " + std::to_string(c.z + 1) + "   " + quota_testo(c);
  Cella te;
  if (b_.testa(c.x, c.z, te)) if (const Posa p = posa_di(b_.cella(te.x, te.z)); p.mattone >= 0) cosa += "  " + std::string(mattoni()[static_cast<size_t>(p.mattone)].nome);
  f_.piccolo.disegna(t, 8, 512, cosa, CHIARO);
  if (avviso_t_ > 0) {                             // se è lungo si prende la riga intera
    const int w = f_.medio.misura(avviso_);
    if (w > PW) t.sfuma(std::max(0, LARGO - 16 - w), 507, std::min(LARGO, w + 16), 16, GRIGIO, 2, 2);
    f_.medio.disegna(t, w > PW ? std::max(4, LARGO - 8 - w) : PX, 509, avviso_, ORO, Allinea::sinistra, NERO);
  }
  std::string aiuto;
  if (const comandi::Profilo* p = banco_.in_uso ? banco_.profilo() : nullptr) {
    const auto s = [&](Fonte q) { return comandi::scritta(q, p->famiglia); };
    aiuto = plastico_ ? "leve: gira e sposta    " + s(Fonte::rs) + ": torna alla pianta" : scaffale_attivo_ ? "croce: scegli il pezzo    " + s(Fonte::lb) + " " + s(Fonte::rb) + ": scheda    " + s(Fonte::rt) + ": fondo    " + s(Fonte::lt) + ": specchia    " + s(Fonte::sud) + ": prendilo"
        : s(Fonte::sud) + ": usa    " + s(Fonte::ovest) + ": togli    " + s(Fonte::nord) + ": pezzi    " + s(Fonte::lb) + " " + s(Fonte::rb) + ": gira    " + s(Fonte::lt) + " " + s(Fonte::rt) + ": annulla, ripeti    " + s(Fonte::ls) + ": preleva    " + s(Fonte::back) + ": attrezzo    " + s(Fonte::start) + ": menu";
  } else aiuto = plastico_ ? "trascina: gira    rotella: ingrandisci    tasto centrale: sposta    V: torna alla pianta" : scaffale_attivo_ ? "frecce: scegli il pezzo    1-8: scheda    Invio o Spazio: torna alla mappa" : "clic o Invio: usa    clic destro o Canc: togli    R: gira    Spazio: pezzi    1-8: schede    rotella: ingrandisci    F5: prova    F1: tutti i tasti";
  f_.piccolo.disegna(t, 8, 526, aiuto, SPENTO);
}

void SchermoEditor::disegna_mappa(Tela& t) {
  if (plastico_) {
    if (esame_) plastico().modellino(t, *esame_->pista, esame_->numero, MX, MY, ML, ML, giro_, alto_, zoom_, centro_);
    else t.rettangolo(MX, MY, ML, ML, tinta(GRIGIO, 1));
    if (!esaminata()) f_.medio.disegna(t, MX + ML / 2, MY + ML - 22, "si aggiorna...", ORO, Allinea::centro, NERO);
    return;
  }
  const auto f = finestra();
  plastico().pianta(t, b_, f, griglia_);
  const auto X = [&](double x) { return MX + static_cast<int>(std::floor(x * px_)) - sx_; };
  const auto Y = [&](double z) { return MY + ML - 1 - (static_cast<int>(std::floor(z * px_)) - sz_); };
  const auto punto = [&](int x, int y, std::uint8_t c) { if (dentro(x, y, MX, MY, ML, ML)) t.pixel(x, y, c); };
  const auto riquadro = [&](int x0, int z0, int x1, int z1, std::uint8_t c, bool marcia) {
    const int a = X(x0), b = X(x1 + 1) - 1, s = Y(z1 + 1) + 1, g = Y(z0);
    const int k = marcia ? static_cast<int>(tempo_ * 12) : 0;
    for (int i = a; i <= b; ++i) for (const int y : {s, g}) if (!marcia || ((i + k) & 7) < 5) punto(i, y, c); else punto(i, y, NERO);
    for (int j = s; j <= g; ++j) for (const int x : {a, b}) if (!marcia || ((j + k) & 7) < 5) punto(x, j, c); else punto(x, j, NERO);
  };
  // il giro: perle che corrono nel verso di marcia
  if (mostra_via_ && esaminata()) {
    const auto& v = esame_->via->via;
    const int n = static_cast<int>(v.size()), passo = px_ == 16 ? 32 : px_ == 32 ? 20 : 12;
    for (int i = static_cast<int>(tempo_ * 24) % passo; i < n; i += passo) { const auto& q = v[static_cast<size_t>(i)].c; const int x = X(q.x / CELLA), y = Y(q.z / CELLA); for (int j = -1; j <= 2; ++j) for (int k = -1; k <= 2; ++k) punto(x + k, y + j, (j == 2 || k == 2) ? NERO : tinta(ARANCIO, 13)); }
    if (!esame_->via->chiuso && std::fmod(tempo_, 0.8) < 0.5) { const auto& q = esame_->via->fermo; for (int r = -4; r <= 4; ++r) for (int k = 0; k < 2; ++k) { punto(X(q.x / CELLA) + r + k, Y(q.z / CELLA) + r, tinta(ROSSO, 12)); punto(X(q.x / CELLA) + r + k, Y(q.z / CELLA) - r, tinta(ROSSO, 12)); } }
  }
  if (prova_ && prova_->firma == firma_) { const std::lock_guard l(prova_->m); for (const auto& g : prova_->guai) t.anello(std::clamp(X(g.x / CELLA), MX + 5, MX + ML - 5), std::clamp(Y(g.z / CELLA), MY + 5, MY + ML - 5), 3, 5, tinta(ROSSO, 11)); }
  for (const auto& g : guai_) if (g.dove.x >= 0) {             // triangoli d'avviso
    const int x = X(g.dove.x + 0.5), y = Y(g.dove.z + 0.5);
    if (!dentro(x, y, MX + 6, MY + 6, ML - 12, ML - 12)) continue;
    for (int j = 0; j < 9; ++j) for (int i = -j / 2 - 1; i <= j / 2 + 1; ++i) punto(x + i, y - 5 + j, j == 8 || std::abs(i) == j / 2 + 1 ? NERO : tinta(g.grado == 2 ? ROSSO : ARANCIO, 12));
    for (int j = 2; j < 7; ++j) if (j != 5) punto(x, y - 5 + j, NERO);
  }
  if (sel_) { auto s = *sel_; if (s[0] > s[2]) std::swap(s[0], s[2]); if (s[1] > s[3]) std::swap(s[1], s[3]); riquadro(s[0], s[1], s[2], s[3], BIANCO, true); }
  const Cella c = qui();
  if (in_mano_) {
    const int x = std::clamp(c.x - in_mano_->w / 2, 0, std::max(0, LATO - in_mano_->w)), z = std::clamp(c.z - in_mano_->h / 2, 0, std::max(0, LATO - in_mano_->h));
    for (const auto& v : in_mano_->pezzi) { const int te = b_.terreno(x + v.x, z + v.z); plastico().fantasma(t, v.codice, te, te == 6 ? PIANO : 0, f, x + v.x, z + v.z, b_.puo(v.codice, x + v.x, z + v.z)); }
    riquadro(x, z, x + in_mano_->w - 1, z + in_mano_->h - 1, ORO, true);
  } else if (attrezzo_ == Attrezzo::pezzo && !viva_) {
    const auto k = codice();
    const Cella a = appoggio(k);
    const bool buono = b_.puo(k, a.x, a.z);
    const int te = b_.terreno(a.x, a.z), g = Pista::ingombro(k);
    if (std::fmod(tempo_, 1.2) < 0.85) plastico().fantasma(t, k, te, te == 6 ? PIANO : 0, f, a.x, a.z, buono);
    riquadro(a.x, a.z - (g & 1), a.x + (g >> 1), a.z, buono ? tinta(VERDE, 13) : tinta(ROSSO, 12), false);
  } else if (attrezzo_ >= Attrezzo::alza) {
    const int r = attrezzo_ == Attrezzo::tessera ? 1 : pennello_;
    riquadro(std::max(0, c.x - r / 2), std::max(0, c.z - r / 2), std::min(LATO - 1, c.x + (r - 1) / 2), std::min(LATO - 1, c.z + (r - 1) / 2), tinta(CIELO, 13), false);
  } else riquadro(c.x, c.z, c.x, c.z, attrezzo_ == Attrezzo::gomma ? tinta(ROSSO, 12) : attrezzo_ == Attrezzo::penna ? tinta(ARANCIO, 13) : BIANCO, false);
  // da che parte è il nord
  t.poligono({{MX + ML - 14.0, MY + 6.0}, {MX + ML - 19.0, MY + 19.0}, {MX + ML - 14.0, MY + 16.0}}, BIANCO); t.poligono({{MX + ML - 14.0, MY + 6.0}, {MX + ML - 9.0, MY + 19.0}, {MX + ML - 14.0, MY + 16.0}}, SPENTO);
  f_.piccolo.disegna(t, MX + ML - 14, MY + 22, "N", BIANCO, Allinea::centro, NERO);
}

void SchermoEditor::disegna_pannello(Tela& t) {
  const auto v = scaffale();
  for (const auto& z : zone()) {
    const bool icona = z.id >= C_SCAFFALE && z.id < C_FONDO, tess = z.id >= C_TESSERA && z.id < C_SCENARIO, attrezzo = z.id >= C_PEZZO;
    t.sfuma(z.x, z.y, z.w, z.h, z.acceso ? ARANCIO : GRIGIO, z.acceso ? 6.5 : 4.2, z.acceso ? 4.2 : 2.6);
    t.rettangolo(z.x, z.y, z.w, 1, z.acceso ? tinta(ARANCIO, 11) : tinta(GRIGIO, 6)); t.rettangolo(z.x, z.y + z.h - 1, z.w, 1, NERO);
    if (icona && z.acceso && scaffale_attivo_) t.cornice(z.x - 1, z.y - 1, z.w + 2, z.h + 2, BIANCO);
    const std::uint8_t c = z.spento ? tinta(GRIGIO, 5) : z.acceso ? BIANCO : CHIARO;
    if (icona && scheda_ < TERRENO) { Posa p{v[static_cast<size_t>(z.id - C_SCAFFALE)], quarti_, fondo_}; if (!p.codice()) p.fondo = 0; plastico().icona(t, p.codice(), z.x + 2, z.y + 2, z.w - 4, z.h - 4); }
    else if (icona && scheda_ == TERRENO) {
      const int i = z.id - C_SCAFFALE;
      if (i < 5) plastico().mini(t, segni_[static_cast<size_t>(i)], z.x + 2, z.y + 3, z.w - 4, 58); else { Ritaglio r; r.w = r.h = 2; r.terreno = {12, 13, 11, 14}; plastico().mini(t, r, z.x + 2, z.y + 3, z.w - 4, 58); }
      f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 66, z.testo, c, Allinea::centro);
    }
    else if (icona) plastico().mini(t, a_.stampi()[static_cast<size_t>(z.id - C_SCAFFALE)].r, z.x + 2, z.y + 2, z.w - 4, z.h - 4);
    else if (tess) { Ritaglio r; r.w = r.h = 1; r.terreno = {static_cast<std::uint8_t>(z.id - C_TESSERA)}; plastico().mini(t, r, z.x + 1, z.y + 4, 21, 21); f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 28, std::to_string(z.id - C_TESSERA), c, Allinea::centro); }
    else if (attrezzo) { f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 7, z.testo, c, Allinea::centro); f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 21, TASTI_ATTREZZI[z.id - C_PEZZO], z.acceso ? ORO : tinta(GRIGIO, 7), Allinea::centro); }
    else f_.piccolo.disegna(t, z.x + z.w / 2, z.y + 6, z.testo, c, Allinea::centro);
  }
  if (scheda_ == TERRENO) f_.piccolo.disegna(t, PX + 58, 188, "pennello " + std::to_string(pennello_), CHIARO, Allinea::centro);
  // che cosa si ha in mano
  lastra(t, PX, 206, PW, 122);
  std::string titolo, nota;
  const auto k = codice();
  if (in_mano_ && scheda_ != STAMPI) { plastico().mini(t, *in_mano_, PX + 6, 210, 180, 114); titolo = "Ritaglio"; nota = "Si posa con clic o Invio. R lo gira, X lo specchia, Esc lo lascia perdere."; }
  else if (scheda_ < TERRENO && attrezzo_ == Attrezzo::pezzo) {
    const Mattone& m = mattoni()[static_cast<size_t>(posa_di(k).mattone)];
    plastico().girevole(t, k, PX + 6, 210, 180, 114, tempo_ * 0.5, 0.62);
    titolo = m.nome; nota = m.nota;
    std::string perche; const Cella a = appoggio(k);
    const bool si = b_.puo(k, a.x, a.z, &perche);
    f_.piccolo.disegna(t, PX + 196, 296, si ? "qui ci sta" : perche, si ? tinta(VERDE, 12) : tinta(ROSSO, 12));
    char h[40]; std::snprintf(h, sizeof h, "codice %02X   ", k); f_.piccolo.disegna(t, PX + 196, 311, h + std::string(Pista::ingombro(k) == 3 ? "quattro celle" : Pista::ingombro(k) ? "due celle" : "una cella"), tinta(GRIGIO, 7));
  } else if (scheda_ == TERRENO && attrezzo_ >= Attrezzo::alza) { const int i = scelto_[TERRENO]; titolo = TERRE[i]; nota = NOTE_TERRE[i]; if (i < 5) plastico().mini(t, segni_[static_cast<size_t>(i)], PX + 6, 210, 180, 114); else { Ritaglio r; r.w = r.h = 1; r.terreno = {static_cast<std::uint8_t>(tessera_)}; plastico().mini(t, r, PX + 6, 210, 180, 114); } }
  else if (scheda_ == STAMPI && !a_.stampi().empty()) { const auto& s = a_.stampi()[static_cast<size_t>(scelto_[STAMPI])]; plastico().mini(t, in_mano_ ? *in_mano_ : s.r, PX + 6, 210, 180, 114); titolo = s.r.nome; nota = std::string(s.mio ? "Tuo. " : "") + "Un pezzo di pista già pronto. Per farne uno: seleziona una zona e premi Ctrl B."; }
  else if (attrezzo_ == Attrezzo::penna) { titolo = "Penna"; nota = "Tieni premuto e trascina: la strada segue il cursore, con curve, incroci e ponti sull'acqua già giusti. Tornando indietro si cancella."; plastico().icona(t, larghe_ ? 0x0B : 0x07, PX + 20, 214, 150, 106); }
  else if (attrezzo_ == Attrezzo::gomma) { titolo = "Gomma"; nota = "Toglie i pezzi interi, anche trascinando. Il clic destro fa lo stesso con ogni attrezzo."; }
  else if (attrezzo_ == Attrezzo::scelta) { titolo = "Selezione"; nota = "Trascina un riquadro. Ctrl C copia, Ctrl X taglia, Ctrl V incolla, Canc svuota, Ctrl B ne fa uno stampo, Ctrl A prende tutto."; }
  else { titolo = "Preleva"; nota = "Prende in mano il pezzo sotto il cursore, col suo verso e il suo fondo."; }
  f_.medio.disegna(t, PX + 196, 214, titolo, ORO, Allinea::sinistra, NERO);
  a_capo(t, f_.piccolo, PX + 196, 234, nota, 262, CHIARO, 13);
  // com'è la pista
  lastra(t, PX, 332, PW, 96);
  const bool fresca = esaminata();
  if (!esame_ || !fresca) f_.medio.disegna(t, PX + 14, 340, b_.quanti(1, 0x96) ? "si controlla il giro..." : "la mappa è vuota: comincia dalla penna, o dal menu con una pista a caso", SPENTO);
  else if (esame_->via->chiuso) f_.medio.disegna(t, PX + 14, 340, "la pista si chiude: si può correre", tinta(VERDE, 12));
  else a_capo(t, f_.medio, PX + 14, 340, esame_->via->difetto.empty() ? "la pista è aperta" : esame_->via->difetto, PW - 28, tinta(ROSSO, 12), 15);
  if (esame_ && fresca && esame_->via->chiuso) {
    const auto dato = [&](int c, int r, const std::string& a, const std::string& b) { f_.piccolo.disegna(t, PX + 14 + c * 152, 362 + r * 15, a, SPENTO); f_.piccolo.disegna(t, PX + 152 + c * 152, 362 + r * 15, b, BIANCO, Allinea::destra); };
    dato(0, 0, "lunghezza", numero(esame_->via->lunghezza / 1000, 2) + " km"); dato(0, 1, "curve", std::to_string(esame_->curve)); dato(0, 2, "sconnesso", std::to_string(static_cast<int>(std::lround(esame_->terra * 100))) + "%");
    dato(1, 0, "salti", std::to_string(esame_->via->salti.size())); dato(1, 1, "giri della morte", std::to_string(esame_->giri)); dato(1, 2, "avvitamenti", std::to_string(esame_->viti));
    dato(2, 0, "tubi", std::to_string(esame_->tubi)); dato(2, 1, garage_[quale_auto].id + ", circa", tempo_testo(esame_->stima * 1.12)); dato(2, 2, "pezzi", std::to_string(b_.quanti(1, 0xB5)));
  }
  if (!guai_.empty()) f_.piccolo.disegna(t, PX + 14, 412, guai_.size() == 1 ? guai_[0].testo + "   (C: vai a vedere)" : std::to_string(guai_.size()) + " avvisi, il primo: " + guai_[0].testo + "   (C: il prossimo)", tinta(ARANCIO, 11));
}

void SchermoEditor::disegna_foglio(Tela& t) {
  lastra(t, PX, MY, PW, ML);
  const auto titolo = [&](const std::string& s) { f_.grande.disegna(t, PX + 18, MY + 10, s, ORO, Allinea::sinistra, NERO); };
  const auto riga = [&](int y, int h, bool q) { if (q) t.rettangolo(PX + 8, y, PW - 16, h, tinta(ARANCIO, 5)); };
  switch (foglio_) {
    case Foglio::menu:
      titolo("IL CANTIERE");
      for (int i = 0; i < VOCI_MENU; ++i) { riga(62 + i * 25, 22, i == voce_); f_.medio.disegna(t, PX + 24, 67 + i * 25, MENU[i], i == voce_ ? BIANCO : CHIARO); }
      break;
    case Foglio::apri: {
      titolo("APRI UNA PISTA");
      const auto& v = a_.voci();
      const int n = static_cast<int>(v.size()), vis = 17, da = std::clamp(voce_ - vis / 2, 0, std::max(0, n - vis));
      for (int i = 0; i < vis && da + i < n; ++i) { const auto& q = v[static_cast<size_t>(da + i)]; if (da + i == voce_) t.rettangolo(PX + 8, 62 + i * 24, 196, 22, tinta(ARANCIO, 5)); f_.medio.disegna(t, PX + 18, 67 + i * 24, q.titolo.substr(0, 26), da + i == voce_ ? BIANCO : q.mia ? tinta(VERDE, 12) : CHIARO); }
      if (n) {
        const auto& q = v[static_cast<size_t>(voce_)];
        auto m = miniature_.find(q.file + q.chiave);
        if (m == miniature_.end()) { Ritaglio r; try { r = Archivio::apri(q.file).copia(0, 0, LATO - 1, LATO - 1, true); } catch (const std::exception&) { r.w = r.h = 1; } m = miniature_.emplace(q.file + q.chiave, r).first; }
        plastico().mini(t, m->second, PX + 214, 62, 242, 242);
        f_.medio.disegna(t, PX + 216, 316, q.titolo, ORO);
        f_.piccolo.disegna(t, PX + 216, 336, q.mia ? (q.autore.empty() ? "tua, " + q.nome + ".TRK" : "di " + q.autore + ", " + q.nome + ".TRK") : q.nostra ? "del gioco: si apre come copia" : !q.mod.empty() ? "di una mod: si apre come copia" : "originale del 1990: si apre come copia", SPENTO);
        if (q.tempo_autore > 0) f_.piccolo.disegna(t, PX + 216, 352, "tempo dell'autore " + tempo_testo(q.tempo_autore) + " (" + q.auto_autore + ")", tinta(VERDE, 11));
      }
      f_.piccolo.disegna(t, PX + 18, 488, "in verde le tue    Invio: apri    Canc: nel cestino    Esc: indietro", SPENTO);
      break;
    }
    case Foglio::scrivi: {
      titolo("SCRIVI");
      a_capo(t, f_.medio, PX + 18, 74, domanda_, PW - 36, CHIARO, 16);
      t.rettangolo(PX + 16, 120, PW - 32, 84, NERO); t.cornice(PX + 16, 120, PW - 32, 84, tinta(ARANCIO, 8));
      if (proposto_) t.rettangolo(PX + 22, 126, std::min(PW - 48, f_.medio.misura(testo_) + 4), 16, tinta(ARANCIO, 5));
      a_capo(t, f_.medio, PX + 24, 128, testo_ + (std::fmod(tempo_, 0.9) < 0.5 ? "_" : " "), PW - 52, BIANCO, 17);
      f_.piccolo.disegna(t, PX + 18, 216, banco_.in_uso ? "su e giù: lettera    destra: la prossima    sinistra: cancella" : "Invio: va bene    Esc: lascia perdere", SPENTO);
      break;
    }
    case Foglio::scheda: {
      titolo("TITOLO, AUTORE E NOTE");
      const std::string q[] = {b_.titolo, b_.autore, b_.note, ""};
      static constexpr const char* N[] = {"Titolo", "Autore", "Note", "Fatto"};
      for (int i = 0; i < 4; ++i) { riga(70 + i * 40, 36, i == voce_); f_.medio.disegna(t, PX + 22, 75 + i * 40, N[i], i == voce_ ? BIANCO : CHIARO); if (i < 3) f_.piccolo.disegna(t, PX + 90, 77 + i * 40, q[i].empty() ? "da scrivere" : q[i].size() > 60 ? q[i].substr(0, 57) + "..." : q[i], q[i].empty() ? SPENTO : ORO); }
      f_.piccolo.disegna(t, PX + 22, 250, "Restano nel file .txt accanto alla pista e nel file .pista che esporti.", SPENTO);
      break;
    }
    case Foglio::caso: {
      titolo("PISTA A CASO");
      static constexpr const char* N[] = {"Lunghezza", "Acrobazie", "Rilievi e laghi", "Terra e ghiaccio", "Alberi e case", "Scenario", "Mescola di nuovo", "Tieni questa"};
      static constexpr const char* V[5][4] = {{"corta", "media", "lunga", ""}, {"nessuna", "poche", "parecchie", "tante"}, {"piatta", "qualcuno", "molti", ""}, {"solo asfalto", "un po' di terra", "terra e ghiaccio", ""}, {"nessuno", "pochi", "un po'", "tanti"}};
      for (int i = 0; i < 8; ++i) { riga(70 + i * 34, 30, i == voce_); f_.medio.disegna(t, PX + 24, 78 + i * 34, N[i], i == voce_ ? BIANCO : i > 5 ? ORO : CHIARO); if (i < 6) f_.medio.disegna(t, PX + PW - 24, 78 + i * 34, i < 5 ? V[i][ricetta_[static_cast<size_t>(i)]] : nome_scenario(ricetta_[5]), ORO, Allinea::destra); }
      a_capo(t, f_.piccolo, PX + 24, 356, "Ogni pista è chiusa e controllata. È un punto di partenza: poi la modifichi come vuoi. Z riporta quella di prima.", PW - 48, SPENTO, 14);
      break;
    }
    case Foglio::collaudo: {
      titolo("COLLAUDO");
      f_.piccolo.disegna(t, PX + 18, 58, "Ogni auto fa un giro col pilota automatico, a sua misura, con la fisica della gara.", SPENTO);
      f_.piccolo.disegna(t, PX + 24, 78, "auto", SPENTO); f_.piccolo.disegna(t, PX + 250, 78, "tempo", SPENTO, Allinea::destra); f_.piccolo.disegna(t, PX + 340, 78, "massima", SPENTO, Allinea::destra); f_.piccolo.disegna(t, PX + 440, 78, "rimesse", SPENTO, Allinea::destra);
      if (!prova_) break;
      const std::lock_guard l(prova_->m);
      double meglio = 0; int fatte = 0, arrivate = 0, pulite = 0;
      for (const auto& r : prova_->righe) if (r.finita) { ++fatte; if (r.arrivata) { ++arrivate; pulite += r.rimesse == 0; if (meglio == 0 || r.tempo < meglio) meglio = r.tempo; } }
      int y = 96;
      for (const auto& r : prova_->righe) {
        f_.medio.disegna(t, PX + 24, y, r.nome, r.finita ? BIANCO : SPENTO);
        if (!r.finita) f_.medio.disegna(t, PX + 250, y, "...", SPENTO, Allinea::destra);
        else { f_.medio.disegna(t, PX + 250, y, r.arrivata ? tempo_testo(r.tempo) : "non arriva", !r.arrivata ? tinta(ROSSO, 12) : r.tempo <= meglio ? tinta(VERDE, 12) : BIANCO, Allinea::destra); f_.medio.disegna(t, PX + 340, y, std::to_string(static_cast<int>(r.massima)) + " km/h", CHIARO, Allinea::destra); f_.medio.disegna(t, PX + 440, y, r.rimesse ? std::to_string(r.rimesse) : "nessuna", r.rimesse ? tinta(ARANCIO, 11) : tinta(VERDE, 11), Allinea::destra); }
        y += 24;
      }
      const int n = static_cast<int>(prova_->righe.size());
      std::string s = fatte < n ? "in pista: " + std::to_string(fatte) + " su " + std::to_string(n) + " hanno finito" : arrivate == n && pulite == n ? "tutte arrivano, senza un errore" : arrivate == n ? "tutte arrivano; " + std::to_string(n - pulite) + (n - pulite == 1 ? " ha avuto" : " hanno avuto") + " bisogno d'aiuto" : std::to_string(n - arrivate) + (n - arrivate == 1 ? " auto non arriva" : " auto non arrivano");
      f_.medio.disegna(t, PX + 24, y + 12, s, ORO);
      if (!prova_->guai.empty()) f_.piccolo.disegna(t, PX + 24, y + 34, "i cerchi rossi sulla mappa dicono dove.  " + std::string(banco_.in_uso ? "" : "C: vai al prossimo"), SPENTO);
      break;
    }
    case Foglio::aiuto: {
      static constexpr const char* R[2][19][2] = {
          {{"frecce, mouse", "muovi il cursore (Maiusc: di cinque)"}, {"clic, Invio", "usa l'attrezzo; con penna e selezione, Invio comincia e finisce"}, {"clic destro, Canc", "togli"}, {"R, Maiusc R", "gira il pezzo o il ritaglio"}, {"X", "specchia: destra e sinistra si scambiano"}, {"T", "asfalto, terra, ghiaccio"}, {"1 ... 8", "le schede dei pezzi"}, {"Q, E, Spazio", "il pezzo prima, dopo; scegli con le frecce"}, {"Tab, W, S", "attrezzo, penna, selezione"}, {"D", "penna: curve larghe o strette"}, {"I", "preleva il pezzo sotto il cursore"}, {"virgola, punto", "pennello del terreno più piccolo, più grande"}, {"Z, Y", "annulla, ripeti (cinquecento passi)"}, {"rotella, Pag su e giù", "ingrandisci e rimpicciolisci"}, {"tasto centrale", "sposta la mappa"}, {"V", "il plastico in tre dimensioni"}, {"G, L, Home", "griglia, giro, vai al traguardo"}, {"C", "porta al prossimo avviso"}, {"Esc", "un passo indietro, poi il menu"}},
          {{"F5", "prova dal via"}, {"F6", "prova da dove sta il cursore"}, {"F7", "collaudo con tutte le auto"}, {"Ctrl S", "salva"}, {"Ctrl O", "apri"}, {"Ctrl E", "esporta"}, {"Ctrl C, X, V", "copia, taglia, incolla la selezione"}, {"Ctrl A", "seleziona tutto"}, {"Ctrl B", "conserva la selezione come stampo"}, {"trascina un file", "importa piste .TRK e .pista"}, {"", ""}, {"col gamepad", ""}, {"leva sinistra, croce", "muovi il cursore"}, {"leva destra", "pezzo prima e dopo, ingrandimento"}, {"tasto in basso", "usa; tenuto premuto, trascina"}, {"a sinistra, in alto", "togli; apri lo scaffale dei pezzi"}, {"dorsali e grilletti", "gira; annulla e ripeti"}, {"premi le leve", "preleva; plastico"}, {"select, start", "attrezzo; menu"}}};
      titolo(voce_ ? "AIUTO, 2 DI 2" : "AIUTO, 1 DI 2");
      for (int i = 0; i < 19; ++i) { f_.piccolo.disegna(t, PX + 20, 64 + i * 22, R[voce_][i][0], ORO); f_.piccolo.disegna(t, PX + 140, 64 + i * 22, R[voce_][i][1], CHIARO); }
      f_.piccolo.disegna(t, PX + 20, 488, "sinistra e destra: l'altra pagina    Esc: chiudi", SPENTO);
      break;
    }
    case Foglio::domanda:
      titolo("UN MOMENTO");
      a_capo(t, f_.medio, PX + 18, 74, domanda_, PW - 36, CHIARO, 17);
      for (int i = 0; i < static_cast<int>(risposte_.size()); ++i) { riga(150 + i * 34, 30, i == voce_); f_.medio.disegna(t, PX + 24, 158 + i * 34, risposte_[static_cast<size_t>(i)].first, i == voce_ ? BIANCO : CHIARO); }
      break;
    case Foglio::nessuno: break;
  }
}
