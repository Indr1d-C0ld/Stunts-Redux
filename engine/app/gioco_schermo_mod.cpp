#include "gioco_schermo_mod.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "cornici.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
enum Bottone { B_ACCENDI = 1, B_INSTALLA, B_CREA, B_ESPORTA, B_TOGLI, B_CARTELLA, B_SU, B_GIU, B_ALTRO, B_ESCI, B_VOCE = 100, B_RIGA = 1000 };
constexpr const char* TIPI[][2] = {{"auto", "Un'auto"}, {"pilota", "Un avversario"}, {"pista", "Una mia pista"}, {"scenario", "I colori di uno scenario"}, {"vita", "Chi vive in uno scenario"}, {"testi", "Le parole del gioco"}, {"niente", "Vuota, faccio io"}};
constexpr const char* SCENARI[] = {"deserto", "tropicale", "alpino", "citta", "campagna"};
constexpr const char* FILTRI[] = {"tutte", "in uso", "spente", "da sistemare", "solo le mie"};
constexpr int FW = 320, FH = 180, RIGHE = 11, RX = 366, RY = 62, RW = 570, RH = 392;

// Riduce una figura a 320x180 e a novantasei colori: taglia la nuvola dei colori a metà, dove è più larga, finché bastano.
void riduci(const Immagine& m, std::vector<std::uint8_t>& p, std::array<std::uint32_t, COLORI_RITRATTO>& rgb) {
  std::vector<std::array<int, 3>> c(static_cast<size_t>(FW) * FH);
  const double k = std::max(m.w / static_cast<double>(FW), m.h / static_cast<double>(FH));
  const double x0 = (m.w - FW * k) / 2, y0 = (m.h - FH * k) / 2;
  for (int y = 0; y < FH; ++y) for (int x = 0; x < FW; ++x) {
    long s[3]{}, n = 0;
    const int a0 = static_cast<int>(x0 + x * k), a1 = std::max(a0 + 1, static_cast<int>(x0 + (x + 1) * k)), b0 = static_cast<int>(y0 + y * k), b1 = std::max(b0 + 1, static_cast<int>(y0 + (y + 1) * k));
    for (int j = b0; j < b1; ++j) for (int i = a0; i < a1; ++i) if (i >= 0 && j >= 0 && i < m.w && j < m.h) { const auto q = m.rgb[m.p[static_cast<size_t>(j) * static_cast<size_t>(m.w) + static_cast<size_t>(i)]]; s[0] += q >> 16 & 255; s[1] += q >> 8 & 255; s[2] += q & 255; ++n; }
    if (n) c[static_cast<size_t>(y * FW + x)] = {static_cast<int>(s[0] / n), static_cast<int>(s[1] / n), static_cast<int>(s[2] / n)};
  }
  std::vector<std::vector<std::uint32_t>> scatole(1);
  for (std::uint32_t i = 0; i < c.size(); ++i) scatole[0].push_back(i);
  const auto larga = [&](const std::vector<std::uint32_t>& s) {
    std::pair<int, size_t> meglio{-1, 0};
    for (size_t a = 0; a < 3; ++a) { int lo = 255, hi = 0; for (const auto i : s) { lo = std::min(lo, c[i][a]); hi = std::max(hi, c[i][a]); } const int w = (hi - lo) * (a == 1 ? 5 : a == 0 ? 4 : 3); if (w > meglio.first) meglio = {w, a}; }
    return meglio;
  };
  std::vector<std::pair<int, size_t>> l{larga(scatole[0])};
  while (scatole.size() < COLORI_RITRATTO) {
    size_t q = 0; double peso = 0;
    for (size_t i = 0; i < scatole.size(); ++i) if (const double w = l[i].first * std::sqrt(static_cast<double>(scatole[i].size())); w > peso && scatole[i].size() > 1) { peso = w; q = i; }
    if (peso <= 0) break;
    auto& s = scatole[q];
    const size_t asse = l[q].second, m2 = s.size() / 2;
    std::nth_element(s.begin(), s.begin() + static_cast<std::ptrdiff_t>(m2), s.end(), [&](auto a, auto b) { return c[a][asse] < c[b][asse]; });
    std::vector<std::uint32_t> altra(s.begin() + static_cast<std::ptrdiff_t>(m2), s.end());
    s.resize(m2);
    l[q] = larga(s); l.push_back(larga(altra));
    scatole.push_back(std::move(altra));
  }
  rgb.fill(0); p.assign(c.size(), 0);
  for (size_t q = 0; q < scatole.size(); ++q) {
    long s[3]{};
    for (const auto i : scatole[q]) { for (size_t a = 0; a < 3; ++a) s[a] += c[i][a]; p[i] = static_cast<std::uint8_t>(PRIMO_COLORE + q); }
    const long n = std::max<long>(1, static_cast<long>(scatole[q].size()));
    rgb[q] = static_cast<std::uint32_t>(s[0] / n << 16 | s[1] / n << 8 | s[2] / n);
  }
}
std::string taglia(const Carattere& f, std::string s, int largo) {
  s = Testi::di(s);
  const Testi::Fatto fatto;
  if (f.misura(s) <= largo) return s;
  while (!s.empty() && f.misura(s + "...") > largo) { do s.pop_back(); while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80); if (!s.empty() && static_cast<unsigned char>(s.back()) >= 0xC0) s.pop_back(); }
  return s + "...";
}
std::string peso(size_t b) { return b < 1024 ? std::to_string(b) + " byte" : b < 1024 * 1024 ? std::to_string((b + 512) / 1024) + " kB" : virgola(static_cast<double>(b) / 1048576, 1) + " MB"; }
void interruttore(Tela& t, int x, int y, const Mod& m) {     // una levetta: a destra e verde se è in uso, rossa se qualcosa non va, arancio se è ferma
  const Rampa r = !m.errori.empty() ? ROSSO : m.attiva ? VERDE : m.accesa ? ARANCIO : GRIGIO;
  t.rettangolo(x, y, 26, 13, NERO); t.sfuma(x + 1, y + 1, 24, 11, r, m.accesa || !m.errori.empty() ? 7.5 : 3, m.accesa || !m.errori.empty() ? 5 : 2);
  const int px = m.accesa ? x + 14 : x + 1;
  t.sfuma(px, y + 1, 11, 11, GRIGIO, 13, 8); t.rettangolo(px + 5, y + 3, 1, 7, tinta(GRIGIO, 5));
}
}  // namespace

SchermoMod::SchermoMod(Catalogo& c, const Caratteri& f, const std::vector<Scheda>& garage, const std::vector<Stile>& piloti, const Archivio& a, comandi::Banco& b, const Servizi& s)
    : c_(c), f_(f), garage_(garage), piloti_(piloti), a_(a), banco_(b), s_(s) {
  for (const auto& m : c_.mod()) if (!m.compresa && !m.carta.autore.empty()) autore_ = m.carta.autore;
  if (!c_.prudenza().empty()) di(c_.prudenza(), 14);
}

void SchermoMod::cornice(const Tavolozza& base) { base_ = tav_ = base; figura_di_.clear(); guarda(); }

void SchermoMod::prova(const std::function<void()>& che) { try { che(); } catch (const std::exception& e) { di(e.what(), 9); } }

void SchermoMod::guarda() {
  const std::string di_ = i_ < c_.mod().size() ? c_.mod()[i_].cartella : "";
  const std::string file = di_ + "/anteprima.bmp";
  std::error_code e;
  if (di_ == figura_di_) return;
  figura_di_ = di_; figura_.clear(); tav_ = base_;
  if (di_.empty() || !std::filesystem::is_regular_file(file, e)) return;
  mostra_figura(file);
}
void SchermoMod::mostra_figura(const std::string& file) {
  try {
    const Immagine m = Immagine::bmp(file);
    std::array<std::uint32_t, COLORI_RITRATTO> rgb{};
    riduci(m, figura_, rgb);
    std::copy(rgb.begin(), rgb.end(), tav_.rgb.begin() + PRIMO_COLORE);
  } catch (const std::exception&) { figura_.clear(); }
}

void SchermoMod::ricevi(const std::string& file) {
  prova([&] {
    if (esame_) { c_.annulla(*esame_); esame_.reset(); }
    esame_ = c_.esamina(file);
    foglio_ = Foglio::esame; voce_ = 0; scorri_ = 0;
  });
}
void SchermoMod::chiudi_esame(bool installa, bool accesa) {
  if (!esame_) { foglio_ = Foglio::lista; return; }
  const auto e = std::move(*esame_);
  esame_.reset(); foglio_ = Foglio::lista; voce_ = 0; scorri_ = 0;
  if (!installa) { c_.annulla(e); return; }
  prova([&] { const std::string id = c_.installa(e, accesa); scegli(id); figura_di_ = "?"; guarda(); const Mod& m = c_.mod()[i_]; di(m.carta.nome + " " + m.carta.versione + (e.prima.empty() ? " installata" : " al posto della " + e.prima + ", che è nel cestino") + (m.accesa && !m.attiva ? ", ma è ferma: " + m.perche : ""), 7); });
}

std::vector<std::pair<std::string, std::string>> SchermoMod::fonti() const {
  std::vector<std::pair<std::string, std::string>> v;
  const std::string t = TIPI[tipo_][0];
  if (t == "auto") for (const auto& s : garage_) v.emplace_back(s.id, s.nome);
  else if (t == "pilota") for (const auto& p : piloti_) v.emplace_back(p.id, p.nome);
  else if (t == "pista") { for (const auto& p : a_.voci()) if (p.mia) v.emplace_back(p.file, p.titolo); }
  else if (t == "scenario" || t == "vita") for (int i = 0; i < 5; ++i) v.emplace_back(SCENARI[i], nome_scenario(i));
  return v;
}
std::vector<std::string> SchermoMod::dove() const { std::vector<std::string> v{""}; for (const auto& m : c_.mod()) if (!m.compresa && m.errori.empty()) v.push_back(m.carta.id); return v; }
void SchermoMod::apri_crea() { foglio_ = Foglio::crea; voce_ = 0; tipo_ = da_ = dove_ = 0; nome_ = "La mia auto"; }

void SchermoMod::scrivi(const std::string& domanda, const std::string& ora, size_t massimo, std::function<void(const std::string&)> poi, Foglio torna) {
  foglio_ = Foglio::scrivi; domanda_ = domanda; testo_ = ora; massimo_ = massimo; poi_ = std::move(poi); torna_ = torna; intatto_ = !ora.empty();
  if (s_.scrittura) s_.scrittura(true);
}

void SchermoMod::fai(int id) {
  const auto& v = c_.mod();
  if (id >= B_RIGA) { i_ = std::min(v.size() - 1, static_cast<size_t>(id - B_RIGA)); scorri_ = 0; return; }
  if (id == B_ALTRO) { altro(); return; }
  if (id == B_INSTALLA) { if (s_.scegli_mod) s_.scegli_mod(); else di("trascinare il file sulla finestra del gioco"); return; }
  if (id == B_CREA) { if (c_.scrivibile()) apri_crea(); else di("qui non si può salvare"); return; }
  if (id == B_CARTELLA) { const std::string d = i_ < v.size() && !v[i_].compresa ? v[i_].cartella : c_.cartella(); std::error_code e; std::filesystem::create_directories(c_.cartella(), e); if (s_.apri_cartella && !d.empty()) s_.apri_cartella(d); di(d); return; }
  if (i_ >= v.size()) return;
  switch (id) {
    case B_ACCENDI: figura_di_ = "?"; di(c_.accendi(i_, !v[i_].accesa), 6); break;
    case B_SU: if (i_) { c_.sposta(i_, -1); --i_; } break;
    case B_GIU: if (i_ + 1 < v.size()) { c_.sposta(i_, 1); ++i_; } break;
    case B_ESPORTA: prova([&] { const std::string f = c_.esporta(i_); s_.segna("condivise"); if (s_.apri_cartella) s_.apri_cartella(std::filesystem::path(f).parent_path().string()); di("pronta da dare a chi si vuole: " + f, 9); }); break;
    case B_TOGLI:
      if (v[i_].compresa) { di("è compresa col gioco: si può solo spegnere"); break; }
      foglio_ = Foglio::domanda; voce_ = 1; domanda_ = "Togliere " + v[i_].carta.nome + "? Finisce nel cestino, dentro la cartella delle mod: da lì si può riprendere.";
      risposte_ = {{"Sì, nel cestino", [this] { prova([&] { const std::string n = c_.mod()[i_].carta.nome; if (c_.cestina(i_)) di(n + " è nel cestino"); i_ = std::min(i_, c_.mod().empty() ? 0 : c_.mod().size() - 1); }); }}, {"No, resta", [] {}}};
      break;
    default: break;
  }
}

std::vector<SchermoMod::Zona> SchermoMod::bottoni(const Scritte& sc) const {
  std::vector<Zona> z;
  const auto& v = c_.mod();
  const bool c = i_ < v.size(), pad = sc.pad;
  const auto fam = [&](Fonte f) { return banco_.profilo() ? comandi::scritta(f, banco_.profilo()->famiglia) : std::string("?"); };
  int x = 24;
  const auto metti = [&](int id, const std::string& tasto, const std::string& testo, bool ok = true) { const std::string s = tasto + " " + testo; const int w = f_.medio.misura(s) + 18; z.push_back({x, 462, w, 26, id, s, !ok}); x += w + 5; };
  metti(B_ACCENDI, sc.conferma, c && v[i_].accesa ? "spegni" : "accendi", c);
  metti(B_INSTALLA, pad ? fam(Fonte::ovest) : "I", "installa");
  metti(B_CREA, pad ? fam(Fonte::nord) : "N", "crea");
  metti(B_ESPORTA, pad ? fam(Fonte::rs) : "E", "esporta", c && v[i_].errori.empty());
  metti(B_SU, pad ? fam(Fonte::lb) : "PagSu", "prima", c && i_ > 0);
  metti(B_GIU, pad ? fam(Fonte::rb) : "PagGiù", "dopo", c && i_ + 1 < v.size());
  metti(B_CARTELLA, pad ? fam(Fonte::ls) : "O", "cartella");
  metti(B_TOGLI, pad ? fam(Fonte::back) : "Canc", "togli", c && !v[i_].compresa);
  metti(B_ALTRO, pad ? fam(Fonte::start) : "Tab", "altro");
  return z;
}

bool SchermoMod::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt); controllo_ += dt;
  if (!t.file.empty() && foglio_ != Foglio::scrivi) { ricevi(t.file.front()); return true; }
  const bool punta = t.mouse.mosso || t.mouse.premuto;
  const auto sopra = [&](int x, int y, int w, int h) { return t.mouse.x >= x && t.mouse.x < x + w && t.mouse.y >= y && t.mouse.y < y + h; };
  // righe di un foglio: si scelgono con frecce o mouse; vero se confermate
  const auto righe = [&](int n, int x, int y, int w, int passo_) {
    if (t.su) voce_ = (voce_ + n - 1) % n;
    if (t.giu) voce_ = (voce_ + 1) % n;
    bool clic = false;
    if (punta) for (int i = 0; i < n; ++i) if (sopra(x, y + i * passo_, w, passo_)) { voce_ = i; clic = t.mouse.premuto; }
    return clic || t.conferma;
  };
  switch (foglio_) {
    case Foglio::lista: {
      const auto& v = c_.mod();
      const auto vis = visibili();
      const auto vai = [&](int di_quanto) { if (vis.empty()) return; const auto q = std::find(vis.begin(), vis.end(), i_); const int n = static_cast<int>(vis.size()), k = q == vis.end() ? 0 : (static_cast<int>(q - vis.begin()) + di_quanto + n) % n; i_ = vis[static_cast<size_t>(k)]; scorri_ = 0; };
      if (!vis.empty() && std::find(vis.begin(), vis.end(), i_) == vis.end()) vai(0);
      if (controllo_ > 1.2) {                      // chi sta scrivendo una mod salva il file e torna qui: è già riletto
        controllo_ = 0;
        if (c_.cambiati_i_file()) { const std::string id = i_ < v.size() ? v[i_].carta.id : ""; c_.rileggi(); scegli(id); i_ = std::min(i_, v.empty() ? 0 : v.size() - 1); figura_di_ = "?"; di("i file sono cambiati: riletti"); }
      }
      if (t.battuto("F5")) { const std::string id = i_ < v.size() ? v[i_].carta.id : ""; c_.rileggi(); scegli(id); i_ = std::min(i_, v.empty() ? 0 : v.size() - 1); figura_di_ = "?"; di("riletto tutto"); }
      if (t.battuto("PageUp") || t.colpo(Fonte::lb) || (t.maiusc && t.su)) fai(B_SU);
      else if (t.battuto("PageDown") || t.colpo(Fonte::rb) || (t.maiusc && t.giu)) fai(B_GIU);
      else if (t.su) vai(-1);
      else if (t.giu) vai(1);
      if (t.sinistra) scorri_ = std::max(0, scorri_ - 4);
      if (t.destra) scorri_ += 4;
      if (t.mouse.rotella) { if (sopra(RX, RY, RW, RH)) scorri_ = std::max(0, scorri_ - t.mouse.rotella * 2); else vai(t.mouse.rotella > 0 ? -1 : 1); }
      if (t.mouse.premuto) {
        const int n = static_cast<int>(vis.size()), qui = static_cast<int>(std::find(vis.begin(), vis.end(), i_) - vis.begin()), da = std::clamp(qui - RIGHE / 2, 0, std::max(0, n - RIGHE));
        for (int i = 0; i < RIGHE && da + i < n; ++i) if (sopra(30, 68 + i * 35, 320, 33)) { const auto k = vis[static_cast<size_t>(da + i)]; const bool leva = t.mouse.x < 68; i_ = k; scorri_ = 0; if (leva) fai(B_ACCENDI); break; }
        for (const auto& z : bottoni(Scritte{})) if (sopra(z.x, z.y, z.w, z.h) && !z.spenta) { fai(z.id); break; }
      }
      if (t.conferma) fai(B_ACCENDI);
      else if (t.battuto("I") || t.colpo(Fonte::ovest)) fai(B_INSTALLA);
      else if (t.battuto("N") || t.colpo(Fonte::nord)) fai(B_CREA);
      else if (t.battuto("E") || t.colpo(Fonte::rs)) fai(B_ESPORTA);
      else if (t.battuto("O") || t.colpo(Fonte::ls)) fai(B_CARTELLA);
      else if (t.battuto("Delete") || t.colpo(Fonte::back)) fai(B_TOGLI);
      else if (t.battuto("Tab") || t.colpo(Fonte::start)) fai(B_ALTRO);
      else if (t.battuto("F")) cerca();
      else if (t.indietro) { if (cerca_.empty() && !filtro_) return false; cerca_.clear(); filtro_ = 0; di("di nuovo tutte"); }
      guarda();
      break;
    }
    case Foglio::esame: {
      const bool sana = esame_->mod.errori.empty();
      if (t.mouse.rotella) scorri_ = std::max(0, scorri_ - t.mouse.rotella * 2);
      if (t.sinistra) scorri_ = std::max(0, scorri_ - 4);
      if (t.destra) scorri_ += 4;
      if (t.indietro) { chiudi_esame(false, false); break; }
      if (righe(3, 206, 384, 548, 26)) { if (voce_ == 2) chiudi_esame(false, false); else if (voce_ == 0 && !sana) di("ha degli errori: si può installare spenta, e correggerla"); else chiudi_esame(true, voce_ == 0); }
      break;
    }
    case Foglio::crea: {
      const auto f = fonti(); const auto d = dove();
      const int verso = t.destra ? 1 : t.sinistra ? -1 : 0;
      const bool ok = righe(6, 206, 128, 548, 34);
      const auto gira = [&](int& q, int n) { if (n > 0) q = (q + n + (verso ? verso : 1)) % n; };
      if (t.indietro) { foglio_ = Foglio::lista; voce_ = 0; break; }
      if (!verso && !ok) break;
      if (voce_ == 0) { gira(tipo_, static_cast<int>(std::size(TIPI))); da_ = 0; static constexpr const char* N[] = {"La mia auto", "Il mio rivale", "Le mie piste", "I miei colori", "I miei abitanti", "Le mie parole", "La mia mod"}; if (std::any_of(std::begin(N), std::end(N), [&](const char* q) { return nome_ == q; })) nome_ = N[tipo_]; }
      else if (voce_ == 1) gira(da_, static_cast<int>(f.size()));
      else if (voce_ == 2) gira(dove_, static_cast<int>(d.size()));
      else if (voce_ == 3 && ok) scrivi("Come si chiama", nome_, 40, [this](const std::string& s) { if (!s.empty()) nome_ = s; voce_ = 3; }, Foglio::crea);
      else if (voce_ == 4 && ok) scrivi("Chi l'ha fatta: resta scritto nella mod", autore_, 40, [this](const std::string& s) { autore_ = s; voce_ = 4; }, Foglio::crea);
      else if (voce_ == 5 && ok) {
        const std::string tipo = TIPI[tipo_][0];
        if (f.empty() && (tipo == "auto" || tipo == "pilota" || tipo == "pista" || tipo == "scenario")) { di("non c'è niente da cui partire: prima serve una pista fatta nel cantiere"); break; }
        prova([&] {
          const std::string id = c_.crea({d[static_cast<size_t>(dove_)], nome_, autore_, tipo, f.empty() ? "" : f[static_cast<size_t>(da_)].first});
          scegli(id); foglio_ = Foglio::lista; voce_ = 0;
          di("fatta: i file da cambiare sono in " + c_.mod()[i_].cartella, 10);
        });
      }
      break;
    }
    case Foglio::scrivi: {
      const auto togli = [&] { while (!testo_.empty() && (static_cast<unsigned char>(testo_.back()) & 0xC0) == 0x80) testo_.pop_back(); if (!testo_.empty()) testo_.pop_back(); };
      if (!t.testo.empty()) { if (intatto_) testo_.clear(); intatto_ = false; if (testo_.size() + t.testo.size() <= massimo_) testo_ += t.testo; }
      if (t.battuto("Backspace")) { intatto_ = false; togli(); }
      if (banco_.in_uso) {                         // col solo gamepad: su e giù cambiano la lettera, destra la conferma
        static const std::string L = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
        if (t.su || t.giu) { intatto_ = false; if (testo_.empty()) testo_ = "A"; else { const size_t i = L.find(maiuscole(testo_.substr(testo_.size() - 1))); togli(); testo_ += L[i == std::string::npos ? 0 : (i + (t.su ? 1 : L.size() - 1)) % L.size()]; } }
        if (t.destra && testo_.size() < massimo_) testo_ += "A";
        if (t.sinistra || t.colpo(Fonte::ovest)) togli();
      }
      if (t.conferma || t.indietro) {
        if (s_.scrittura) s_.scrittura(false);
        foglio_ = torna_;
        while (!testo_.empty() && testo_.back() == ' ') testo_.pop_back();
        if (t.conferma) { const auto p = std::move(poi_); poi_ = nullptr; p(testo_); }
      }
      break;
    }
    case Foglio::domanda:
      if (t.indietro) { foglio_ = Foglio::lista; voce_ = 0; break; }
      if (righe(static_cast<int>(risposte_.size()), 206, 280, 548, 30)) { const auto f = risposte_[static_cast<size_t>(voce_)].second; foglio_ = Foglio::lista; voce_ = 0; f(); guarda(); }
      break;
    case Foglio::elenco: {
      if (pila_.empty()) { foglio_ = Foglio::lista; break; }
      const auto v = pila_.back().voci();
      const auto indietro = [&] { voce_ = pila_.back().dov_era; pila_.pop_back(); if (!pila_.empty()) return; if (studio_torna_) { studio_torna_ = false; foglio_ = Foglio::studia; } else { foglio_ = Foglio::lista; voce_ = 0; guarda(); } };
      if (t.indietro) { indietro(); break; }
      if (v.empty()) break;
      const int n = static_cast<int>(v.size());
      voce_ = std::clamp(voce_, 0, n - 1);
      if (t.mouse.rotella) voce_ = std::clamp(voce_ - t.mouse.rotella, 0, n - 1);
      const int da = std::clamp(voce_ - 5, 0, std::max(0, n - 11));
      bool ok = t.conferma;
      if (t.su) voce_ = (voce_ + n - 1) % n;
      if (t.giu) voce_ = (voce_ + 1) % n;
      if (punta) for (int i = 0; i < 11 && da + i < n; ++i) if (sopra(206, 122 + i * 24, 548, 24)) { voce_ = da + i; ok |= t.mouse.premuto; }
      const auto& q = v[static_cast<size_t>(voce_)];
      if (q.gira && (t.sinistra || t.destra || ok)) q.gira(t.sinistra ? -1 : 1);
      else if (q.fai && ok) q.fai();
      break;
    }
    case Foglio::studia: passo_studia(t); break;
  }
  return true;
}

// ---- disegno -------------------------------------------------------------------------------------------------------
void SchermoMod::disegna(Tela& t, const Scritte& sc) {
  // le caselle dei colori del mondo sono dell'anteprima: qui si dipinge solo con le rampe fisse
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "MOD", ORO, Allinea::sinistra, NERO);
  const size_t n = c_.mod().size(), a = c_.attive();
  f_.medio.disegna(t, LARGO - 32, 28, !cerca_.empty() ? "cerco: " + cerca_ : filtro_ ? std::string(FILTRI[filtro_]) : n ? std::to_string(a) + (a == 1 ? " in uso su " : " in uso su ") + std::to_string(n) : "nessuna mod", CHIARO, Allinea::destra);
  if (foglio_ == Foglio::studia) disegna_studia(t, sc); else disegna_lista(t, sc);
  if (foglio_ != Foglio::lista && foglio_ != Foglio::studia) disegna_foglio(t, sc);
  if (avviso_t_ > 0) {
    const int w = std::min(LARGO - 48, std::max(260, f_.medio.misura(avviso_) + 32));
    const bool due = f_.medio.misura(avviso_) + 32 > LARGO - 48;
    t.rettangolo((LARGO - w) / 2 - 1, 493 - (due ? 16 : 0), w + 2, due ? 42 : 26, NERO); t.sfuma((LARGO - w) / 2, 494 - (due ? 16 : 0), w, due ? 40 : 24, ARANCIO, 6, 4);
    if (due) a_capo(t, f_.medio, (LARGO - w) / 2 + 14, 484, avviso_, w - 28, BIANCO, 16); else f_.medio.disegna(t, LARGO / 2, 501, avviso_, BIANCO, Allinea::centro);
  } else f_.piccolo.disegna(t, LARGO / 2, 502, foglio_ == Foglio::studia ? sc.frecce + ": scegli     " + sc.conferma + (aperto_ < 0 ? ": apri" : ": copia in una mod") + "     " + (sc.pad ? "" : "PagSu PagGiù: scorri     ") + sc.indietro + ": indietro" : foglio_ == Foglio::lista ? "la più in basso vince sulle altre     le auto e i piloti cambiati hanno i loro primati, a parte     " + sc.indietro + ": indietro" : sc.frecce + ": scegli e cambia     " + sc.conferma + ": conferma     " + sc.indietro + ": lascia perdere", CHIARO, Allinea::centro);
}

void SchermoMod::disegna_lista(Tela& t, const Scritte& sc) {
  lastra(t, 24, RY, 330, RH);
  const auto& v = c_.mod();
  const auto vis = visibili();
  const int n = static_cast<int>(vis.size()), da = std::clamp(static_cast<int>(std::find(vis.begin(), vis.end(), i_) - vis.begin()) - RIGHE / 2, 0, std::max(0, n - RIGHE));
  for (int i = 0; i < RIGHE && da + i < n; ++i) {
    const auto k = vis[static_cast<size_t>(da + i)];
    const Mod& m = v[k];
    const int y = 68 + i * 35;
    if (k == i_) t.rettangolo(30, y, 320, 33, tinta(ARANCIO, 5));
    interruttore(t, 38, y + 10, m);
    f_.medio.disegna(t, 74, y + 5, taglia(f_.medio, m.carta.nome, 208), k == i_ ? BIANCO : m.attiva ? CHIARO : SPENTO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 74, y + 20, taglia(f_.piccolo, !m.errori.empty() ? "rovinata: " + std::to_string(m.errori.size()) + (m.errori.size() == 1 ? " errore" : " errori") : m.accesa && !m.attiva ? "ferma: " + m.perche : m.riassunto(), 268), !m.errori.empty() ? tinta(ROSSO, 12) : m.accesa && !m.attiva ? tinta(ARANCIO, 11) : k == i_ ? CHIARO : SPENTO);
    f_.piccolo.disegna(t, 342, y + 7, m.nuova ? "nuova" : m.compresa ? "del gioco" : m.carta.versione, m.nuova ? tinta(VERDE, 12) : k == i_ ? CHIARO : SPENTO, Allinea::destra);
  }
  if (da > 0) t.poligono({{182, 66}, {190, 66}, {186, 63}}, ORO);
  if (da + RIGHE < n) t.poligono({{182, 450}, {190, 450}, {186, 453}}, ORO);
  if (!n && !v.empty()) a_capo(t, f_.medio, 44, 84, "Nessuna mod così. " + sc.indietro + ": di nuovo tutte.", 290, CHIARO, 18);
  else if (!n) a_capo(t, f_.medio, 44, 84, "Qui compaiono le mod: auto, piloti, piste, colori e parole fatti da altri o da te. Per installarne una basta trascinare il suo file sulla finestra.", 290, CHIARO, 18);
  lastra(t, RX, RY, RW, RH);
  if (i_ < v.size() && n) disegna_carta(t, v[i_], RX, RY, RW, RH, true);
  for (const auto& z : bottoni(sc)) { t.rettangolo(z.x, z.y, z.w, z.h, NERO); t.sfuma(z.x + 1, z.y + 1, z.w - 2, z.h - 2, GRIGIO, z.spenta ? 2.2 : 4.6, z.spenta ? 1.6 : 2.8); f_.medio.disegna(t, z.x + z.w / 2, z.y + 8, z.testo, z.spenta ? tinta(GRIGIO, 5) : CHIARO, Allinea::centro); }
}

void SchermoMod::disegna_carta(Tela& t, const Mod& m, int x, int y, int w, int h, bool figura) {
  const int fondo = y + h - 8;
  f_.grande.disegna(t, x + 16, y + 12, taglia(f_.grande, m.carta.nome, w - 32), ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, x + 16, y + 34, taglia(f_.medio, (m.carta.versione.empty() ? std::string() : "versione " + m.carta.versione + "   ") + (m.carta.autore.empty() ? "" : "di " + m.carta.autore + "   ") + m.carta.licenza, w - 32), CHIARO);
  int yy = y + 56, largo = w - 32;
  const bool c_e = figura && !figura_.empty();
  if (c_e) {
    const int fx = x + w - FW - 14, fy = y + 56;
    disegna_figura(t, fx, fy);
    largo = w - FW - 44;
  }
  // ciò che c'è da dire, riga per riga; se non ci sta tutto si scorre
  struct Riga { std::string s; std::uint8_t c; bool piccola; int salto; };
  std::vector<Riga> r;
  const auto avvolgi = [&](const std::string& frase, std::uint8_t c, bool piccola, int l, int salto) {
    const Carattere& f = piccola ? f_.piccolo : f_.medio;
    const std::string s = Testi::di(frase);
    const Testi::Fatto fatto;
    std::string riga, parola; bool prima = true;
    const auto chiudi = [&] { r.push_back({riga, c, piccola, prima ? salto : 0}); prima = false; riga.clear(); };
    for (size_t i = 0; i <= s.size(); ++i) {
      if (i < s.size() && s[i] != ' ' && s[i] != '\n') { parola += s[i]; continue; }
      const std::string p = riga.empty() ? parola : riga + " " + parola;
      if (!riga.empty() && f.misura(p) > l) { chiudi(); riga = parola; } else riga = p;
      parola.clear();
      if (i < s.size() && s[i] == '\n') chiudi();
    }
    if (!riga.empty()) chiudi();
  };
  if (!m.perche.empty() && (m.accesa || !figura) && m.errori.empty()) avvolgi((figura ? "Ferma: " : "Attenzione: ") + m.perche, tinta(ARANCIO, 12), false, largo, 0);
  for (const auto& e : m.errori) avvolgi(e, tinta(ROSSO, 12), true, largo, 3);
  if (!m.carta.descrizione.empty()) avvolgi(m.carta.descrizione, BIANCO, false, largo, m.errori.empty() ? 0 : 8);
  bool primo = true;
  for (const auto& c : m.cose) {
    if (c.tipo == "ritratto" || c.tipo == "forma" || c.tipo == "cruscotto") if (c.copre.empty()) continue;             // accompagnano un'auto o un pilota nuovi: si è già detto
    static const std::pair<const char*, const char*> CHE[] = {{"auto", "auto"}, {"forma", "carrozzeria"}, {"cruscotto", "cruscotto"}, {"pilota", "pilota"}, {"ritratto", "ritratto"}, {"pista", "pista"}, {"stampo", "stampo"}, {"gamepad", "gamepad"}, {"scenario", "scenario"}, {"vita", "abitanti"}, {"testi", "parole"}, {"veste", "vesti"}, {"carattere", "carattere"}};
    std::string che = c.tipo;
    for (const auto& [a, b] : CHE) if (c.tipo == a) che = b;
    avvolgi(che + "  " + c.titolo + (c.copre.empty() ? "" : c.copre == "il gioco" ? ", al posto di quello del gioco" : ", al posto di quello di " + c.copre) + (c.coperta.empty() ? "" : "; ma adesso vale quello di " + c.coperta), !c.coperta.empty() ? SPENTO : c.copre.empty() ? CHIARO : tinta(ARANCIO, 11), true, largo, primo ? 8 : 2);
    primo = false;
  }
  for (size_t o = 0; o < m.carta.opzioni.size(); ++o) { const auto& q = m.carta.opzioni[o]; avvolgi("opzione  " + q.nome + ": " + q.scelte[o < m.scelte.size() ? static_cast<size_t>(m.scelte[o]) : 0], tinta(VERDE, 12), true, largo, 6); }
  for (const auto& [id, ve] : m.carta.richiede) avvolgi("richiede " + id + " " + ve, c_.trova(id) >= 0 ? CHIARO : tinta(ROSSO, 12), true, largo, 6);
  for (const auto& id : m.carta.esclude) avvolgi("non va insieme a " + id, CHIARO, true, largo, 6);
  for (const auto& a : m.avvisi) avvolgi("avviso: " + a, tinta(ARANCIO, 10), true, largo, 6);
  if (m.file) avvolgi(std::to_string(m.file) + " file, " + peso(m.byte), SPENTO, true, largo, 8);
  int alto = 0; std::vector<int> ys;
  for (const auto& q : r) { alto += q.salto; ys.push_back(alto); alto += q.piccola ? 12 : 16; }
  const int vista = fondo - yy;
  int da = 0;
  if (alto > vista) { while (da < scorri_ && da < static_cast<int>(r.size()) - 1 && alto - ys[static_cast<size_t>(da)] > vista - 14) ++da; scorri_ = std::min(scorri_, da); } else scorri_ = 0;
  for (size_t i = static_cast<size_t>(da); i < r.size(); ++i) {
    const int q = yy + ys[i] - ys[static_cast<size_t>(da)];
    if (q + 12 > fondo - (alto - ys[static_cast<size_t>(da)] > vista ? 10 : 0)) { f_.piccolo.disegna(t, x + 16, fondo - 8, "destra e sinistra: continua", SPENTO); break; }
    const Testi::Fatto fatto;
    (r[i].piccola ? f_.piccolo : f_.medio).disegna(t, x + 16, q, r[i].s, r[i].c);
  }
}

void SchermoMod::disegna_foglio(Tela& t, const Scritte& sc) {
  for (int y = RY; y < 490; ++y) for (int x = 0; x < LARGO; ++x) { auto& c = t.riga(y)[x]; if (c >> 4 > ACQUA || c >> 4 == GRIGIO) c = tono(static_cast<Rampa>(c >> 4), static_cast<float>(c & 15) * 0.4f, x, y); else c = tinta(GRIGIO, 2); }
  const auto riga = [&](int y, int h, bool q) { if (q) t.rettangolo(206, y, 548, h - 2, tinta(ARANCIO, 5)); };
  lastra(t, 196, 74, 568, 396);
  switch (foglio_) {
    case Foglio::esame: {
      const Mod& m = esame_->mod;
      f_.medio.disegna(t, 212, 86, esame_->prima.empty() ? "UNA MOD DA INSTALLARE" : "AL POSTO DELLA VERSIONE " + esame_->prima, tinta(VERDE, 12));
      Mod q = m;
      for (const auto& l : esame_->lasciati) q.avvisi.push_back("lasciato fuori " + l);
      disegna_carta(t, q, 196, 96, 568, 274, false);
      t.rettangolo(212, 374, 536, 1, tinta(GRIGIO, 5));
      const std::string v[] = {esame_->prima.empty() ? "Installa e accendi" : "Aggiorna e accendi", m.errori.empty() ? "Installa, ma lasciala spenta" : "Installa spenta, per correggerla", "Lascia perdere"};
      for (int i = 0; i < 3; ++i) { riga(384 + i * 26, 26, i == voce_); f_.medio.disegna(t, 222, 391 + i * 26, v[i], i == 0 && !m.errori.empty() ? tinta(GRIGIO, 5) : i == voce_ ? BIANCO : CHIARO); }
      f_.piccolo.disegna(t, 748, 88, "sono solo dati: nessun programma viene eseguito", SPENTO, Allinea::destra);
      break;
    }
    case Foglio::crea: {
      f_.grande.disegna(t, 216, 90, "Una mod nuova", ORO, Allinea::sinistra, NERO);
      const auto f = fonti(); const auto d = dove();
      const std::string qui = d[static_cast<size_t>(dove_)];
      const std::string tipo = TIPI[tipo_][0];
      const std::string v[6][2] = {{"Che cosa", TIPI[tipo_][1]}, {tipo == "auto" || tipo == "pilota" ? "Partendo da" : "Quale", f.empty() ? (tipo == "pista" ? "nessuna: prima si costruisce nel cantiere" : "-") : f[static_cast<size_t>(da_)].second}, {"Dove", qui.empty() ? "in una mod nuova" : "dentro " + c_.mod()[static_cast<size_t>(c_.trova(qui))].carta.nome},
                                  {"Nome", nome_}, {"Autore", autore_.empty() ? "chi gioca" : autore_}, {"Crea", ""}};
      for (int i = 0; i < 6; ++i) {
        const int y = 128 + i * 34;
        riga(y, 34, i == voce_);
        if (i == 5) { f_.grande.disegna(t, 480, y + 8, v[i][0], i == voce_ ? BIANCO : ORO, Allinea::centro, NERO); continue; }
        f_.medio.disegna(t, 222, y + 11, v[i][0], i == voce_ ? BIANCO : SPENTO);
        const std::string s = taglia(f_.medio, v[i][1], 350);
        f_.medio.disegna(t, 350, y + 11, s, BIANCO);
        if (i == voce_ && i < 3) { t.poligono({{336.0, y + 16.0}, {343.0, y + 11.0}, {343.0, y + 22.0}}, ORO); const double x = 356 + f_.medio.misura(s); t.poligono({{x + 7, y + 16.0}, {x, y + 11.0}, {x, y + 22.0}}, ORO); }
      }
      static constexpr const char* AIUTO[] = {"Una copia intera di un'auto, con un codice suo: scheda, carrozzeria e cruscotto, tre file di testo da cambiare. Ha i suoi primati e può sfidare tutti.",
                                              "Una copia di un avversario: quanto osa nelle curve, quanto sbaglia, che cosa dice alla radio, e i suoi quattro ritratti.",
                                              "Una pista fatta nel cantiere, pronta da dare agli altri insieme al resto.",
                                              "I colori di prato, cielo, rocce e acqua, la luce, le nubi, le stelle: cambiano tutte le piste di quello scenario.",
                                              "Una riga per ogni frase del gioco: per tradurlo in un'altra lingua, o solo per cambiare una parola.",
                                              "Solo la carta d'identità: il resto si aggiunge dalla cartella, come spiega la guida."};
      a_capo(t, f_.medio, 222, 348, AIUTO[tipo_], 520, CHIARO, 17);
      a_capo(t, f_.piccolo, 222, 420, "Dopo averla creata si apre la sua cartella e si cambiano i file con un editor di testo: tornando qui il gioco li ha già riletti, e se c'è un errore dice in che riga.", 520, SPENTO, 13);
      break;
    }
    case Foglio::scrivi:
      f_.grande.disegna(t, 216, 180, domanda_, ORO, Allinea::sinistra, NERO);
      t.rettangolo(216, 214, 528, 40, NERO); t.cornice(216, 214, 528, 40, tinta(GRIGIO, 6));
      if (intatto_) t.rettangolo(228, 224, f_.grande.misura(testo_) + 4, 20, tinta(BLU, 6));
      f_.grande.disegna(t, 230, 227, testo_ + (std::fmod(tempo_, 0.9) < 0.5 ? "_" : ""), BIANCO);
      f_.piccolo.disegna(t, 216, 266, sc.pad ? "su e giù cambiano la lettera, destra ne aggiunge una, sinistra la toglie" : "si scrive con la tastiera", SPENTO);
      break;
    case Foglio::elenco: {
      if (pila_.empty()) break;
      const auto v = pila_.back().voci();
      const int n = static_cast<int>(v.size()), q = std::clamp(voce_, 0, std::max(0, n - 1)), da = std::clamp(q - 5, 0, std::max(0, n - 11));
      f_.grande.disegna(t, 216, 90, taglia(f_.grande, pila_.back().titolo, 520), ORO, Allinea::sinistra, NERO);
      for (int i = 0; i < 11 && da + i < n; ++i) {
        const auto& w = v[static_cast<size_t>(da + i)];
        const bool qui = da + i == q, morta = !w.fai && !w.gira;
        const int y = 122 + i * 24;
        riga(y, 24, qui);
        f_.medio.disegna(t, 222, y + 6, taglia(f_.medio, w.testo, 300), qui ? BIANCO : morta ? SPENTO : CHIARO);
        const std::string s = taglia(f_.medio, w.valore, 200);
        f_.medio.disegna(t, 736, y + 6, s, qui ? BIANCO : SPENTO, Allinea::destra);
        if (qui && w.gira) { const double x = 730 - f_.medio.misura(s); t.poligono({{x - 7, y + 11.0}, {x, y + 6.0}, {x, y + 17.0}}, ORO); t.poligono({{749, y + 11.0}, {742, y + 6.0}, {742, y + 17.0}}, ORO); }
      }
      if (da > 0) t.poligono({{476, 121}, {484, 121}, {480, 117}}, ORO);
      if (da + 11 < n) t.poligono({{476, 388}, {484, 388}, {480, 392}}, ORO);
      if (n) a_capo(t, f_.medio, 222, 402, v[static_cast<size_t>(q)].spiega, 520, CHIARO, 17);
      break;
    }
    case Foglio::domanda:
      a_capo(t, f_.medio, 222, 190, domanda_, 520, BIANCO, 18);
      for (size_t i = 0; i < risposte_.size(); ++i) { const int y = 280 + static_cast<int>(i) * 30; riga(y, 30, static_cast<int>(i) == voce_); f_.medio.disegna(t, 222, y + 9, risposte_[i].first, static_cast<int>(i) == voce_ ? BIANCO : CHIARO); }
      break;
    default: break;
  }
}
