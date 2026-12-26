// La schermata delle mod, seconda parte: il menu Altro (opzioni, gruppi, ricerca, cestino) e lo studio dei file del gioco.
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "cornici.hpp"
#include "gioco_schermo_mod.hpp"
#include "grafica/tavolozza.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;
namespace fs = std::filesystem;

namespace {
struct Genere { const char *titolo, *cartella, *est, *guida; };
constexpr Genere GENERI[] = {{"Da dove si comincia", "", "", "inizio"}, {"Auto", "auto", ".toml", "auto"}, {"Carrozzerie", "forme", ".txt", "forme"}, {"Tinte e livree", "vesti", ".txt", "vesti"}, {"Posti di guida", "cruscotti", ".txt", "cruscotti"},
                             {"Avversari", "piloti", ".toml", "piloti"}, {"Ritratti", "piloti/ritratti", ".bmp", "ritratti"}, {"Piste", "piste", ".TRK", "piste"}, {"Stampi del cantiere", "stampi", ".txt", "stampi"}, {"Campionati", "campionati", ".txt", "campionati"},
                             {"Obiettivi", "obiettivi", ".txt", "obiettivi"}, {"Disegni delle icone", "icone", ".txt", "icone"}, {"Colori e luce", "scenari", ".txt", "scenari"}, {"Chi vive attorno alla pista", "vita", ".txt", "vita"}, {"Spettacolo", "spettacolo", ".txt", "spettacolo"}, {"La scuola", "scuola", ".txt", "scuola"}, {"Parole", "testi", ".txt", "testi"},
                             {"Gamepad", "gamepad", ".txt", "gamepad"}, {"Caratteri", "caratteri", ".fnt", "caratteri"}};
constexpr int GENERI_N = static_cast<int>(std::size(GENERI)), RIGHE = 17, SX = 24, SY = 62, SW = 290, PX = 324, PW = 612, SH = 420;
std::string minuscolo(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
std::string giorno(long long s) {
  const std::time_t t = static_cast<std::time_t>(s);
  std::tm m{};
#ifdef _WIN32
  localtime_s(&m, &t);
#else
  localtime_r(&t, &m);
#endif
  char b[32]; std::strftime(b, sizeof b, "%d/%m/%Y %H:%M", &m);
  return b;
}
}  // namespace

// ---- il menu Altro -------------------------------------------------------------------------------------------------
void SchermoMod::apri(const std::string& titolo, std::function<std::vector<Voce>()> voci) { pila_.push_back({titolo, std::move(voci), voce_}); voce_ = 0; foglio_ = Foglio::elenco; }
void SchermoMod::riparti(const std::string& id) { scegli(id); i_ = std::min(i_, c_.mod().empty() ? 0 : c_.mod().size() - 1); figura_di_ = "?"; }

std::vector<size_t> SchermoMod::visibili() const {
  std::vector<size_t> v;
  const std::string q = minuscolo(cerca_);
  for (size_t i = 0; i < c_.mod().size(); ++i) {
    const Mod& m = c_.mod()[i];
    if ((filtro_ == 1 && !m.attiva) || (filtro_ == 2 && m.accesa) || (filtro_ == 3 && m.errori.empty() && !(m.accesa && !m.attiva) && m.avvisi.empty()) || (filtro_ == 4 && m.compresa)) continue;
    std::string s = m.carta.id + "\n" + m.carta.nome + "\n" + m.carta.autore + "\n" + m.carta.descrizione + "\n" + m.riassunto();
    for (const auto& c : m.cose) s += "\n" + c.nome + "\n" + c.titolo;
    if (q.empty() || minuscolo(s).find(q) != std::string::npos) v.push_back(i);
  }
  return v;
}
void SchermoMod::cerca() {
  const Foglio torna = foglio_;
  scrivi("Cerca nelle mod: nome, autore, contenuto", cerca_, 30, [this](const std::string& s) { cerca_ = s; pila_.clear(); foglio_ = Foglio::lista; voce_ = 0; const auto v = visibili(); if (!s.empty()) di(v.empty() ? "nessuna mod così" : v.size() == 1 ? "una sola" : std::to_string(v.size()) + " mod"); if (!v.empty()) i_ = v.front(); guarda(); }, torna);
}

void SchermoMod::altro() {
  apri("Altro", [this] {
    std::vector<Voce> v;
    const auto& m = c_.mod();
    const size_t n = i_ < m.size() ? m[i_].carta.opzioni.size() : 0;
    v.push_back({"Opzioni di questa mod", n ? std::to_string(n) : "nessuna", n ? "Le scelte che chi ha fatto " + m[i_].carta.nome + " lascia a chi la usa." : "La mod scelta non ne ha. Chi ne scrive una può dichiararle in mod.toml, nelle sezioni [opzioni].", n ? std::function<void()>([this] { opzioni(); }) : nullptr, nullptr});
    v.push_back({"Studia il gioco", "", "Tutti i file con cui è fatto il gioco, da leggere qui, con la spiegazione di ognuno. Da qui si copiano in una mod per cambiarli.", [this] { studia(); }, nullptr});
    v.push_back({"Gruppi", std::to_string(c_.gruppi().size()), "Insiemi di mod con il loro ordine: se ne salva uno per ogni modo di giocare e si passa dall'uno all'altro in un colpo.", [this] { gruppi(); }, nullptr});
    v.push_back({"Mostra", std::array{"tutte", "in uso", "spente", "da sistemare", "solo le mie"}[static_cast<size_t>(filtro_)], "Quali mod compaiono nell'elenco.", nullptr, [this](int k) { filtro_ = (filtro_ + k + 5) % 5; }});
    v.push_back({"Cerca", cerca_.empty() ? "" : cerca_, "Per nome, autore, descrizione o contenuto: anche il nome di un'auto o di una pista.", [this] { cerca(); }, nullptr});
    v.push_back({"Cestino", std::to_string(c_.cestino().size()), "Le mod tolte e le versioni sostituite: si possono riprendere.", [this] { cestino(); }, nullptr});
    v.push_back({"Rileggi tutto", "", "Ricontrolla ogni mod da capo. Di solito non serve: il gioco si accorge da solo dei file cambiati.", [this] { const std::string id = i_ < c_.mod().size() ? c_.mod()[i_].carta.id : ""; c_.rileggi(); riparti(id); di("riletto tutto"); }, nullptr});
    return v;
  });
}

void SchermoMod::opzioni() {
  if (i_ >= c_.mod().size()) return;
  const std::string id = c_.mod()[i_].carta.id;
  apri(c_.mod()[i_].carta.nome, [this, id] {
    std::vector<Voce> v;
    const int i = c_.trova(id);
    if (i < 0) return v;
    const Mod& m = c_.mod()[static_cast<size_t>(i)];
    for (size_t o = 0; o < m.carta.opzioni.size(); ++o) {
      const auto& q = m.carta.opzioni[o];
      v.push_back({q.nome, q.scelte[static_cast<size_t>(m.scelte[o])], q.spiega, nullptr, [this, id, o](int k) { if (const int j = c_.trova(id); j >= 0) c_.scegli_opzione(static_cast<size_t>(j), o, c_.mod()[static_cast<size_t>(j)].scelte[o] + k); }});
    }
    return v;
  });
}

void SchermoMod::gruppi() {
  apri("Gruppi di mod", [this] {
    std::vector<Voce> v;
    v.push_back({"Salva com'è adesso", "", "Segna quali mod sono accese e in che ordine. Con il nome di un gruppo che c'è già, lo riscrive.", [this] {
      if (!c_.scrivibile()) { di("qui non si può salvare"); return; }
      scrivi("Come si chiama questo gruppo", "Gruppo " + std::to_string(c_.gruppi().size() + 1), 30, [this](const std::string& s) { prova([&] { if (c_.salva_gruppo(s)) di(s + ": salvato"); }); }, Foglio::elenco);
    }, nullptr});
    for (size_t g = 0; g < c_.gruppi().size(); ++g) {
      const auto& q = c_.gruppi()[g];
      std::string s; size_t n = 0;
      for (const auto& [id, si] : q.mod) if (si) { ++n; if (n <= 5) { const int i = c_.trova(id); s += (s.empty() ? "" : ", ") + (i < 0 ? id : c_.mod()[static_cast<size_t>(i)].carta.nome); } }
      if (n > 5) s += "...";
      v.push_back({q.nome, std::to_string(n) + " accese", s.empty() ? "Tutte spente." : s, [this, g, nome = q.nome] {
        apri(nome, [this, g, nome] {
          std::vector<Voce> w;
          w.push_back({"Usa questo gruppo", "", "Accende le sue mod, nel suo ordine, e spegne le altre.", [this, g] { const std::string id = i_ < c_.mod().size() ? c_.mod()[i_].carta.id : ""; const std::string detto = c_.usa_gruppo(g); riparti(id); pila_.clear(); foglio_ = Foglio::lista; voce_ = 0; guarda(); di(detto, 7); }, nullptr});
          w.push_back({"Riscrivilo com'è adesso", "", "Le mod accese in questo momento prendono il posto di quelle del gruppo.", [this, nome] { prova([&] { c_.salva_gruppo(nome); di(nome + ": riscritto"); }); }, nullptr});
          w.push_back({"Togli il gruppo", "", "Si perde solo l'elenco: le mod restano dove sono.", [this, g] { prova([&] { c_.togli_gruppo(g); }); voce_ = pila_.back().dov_era; pila_.pop_back(); di("tolto"); }, nullptr});
          return w;
        });
      }, nullptr});
    }
    return v;
  });
}

void SchermoMod::cestino() {
  apri("Cestino", [this] {
    std::vector<Voce> v;
    for (const auto& b : c_.cestino()) v.push_back({b.nome + " " + b.versione, b.quando ? giorno(b.quando) : "", "Invio la riprende: torna fra le mod, spenta, com'era.", [this, b] { prova([&] { const std::string id = c_.riprendi(b); riparti(id); di(b.nome + " è di nuovo fra le mod", 6); }); }, nullptr});
    if (v.empty()) v.push_back({"Vuoto", "", "Qui finiscono le mod tolte e le versioni sostituite da una più nuova.", nullptr, nullptr});
    return v;
  });
}

void SchermoMod::copia(const std::string& file) {
  if (!c_.scrivibile()) { di("qui non si può salvare"); return; }
  studio_torna_ = true;
  apri("Copia " + file, [this, file] {
    std::vector<Voce> v;
    const auto fatto = [this, file](const std::string& dentro, const std::string& nome) { prova([&] { const std::string id = c_.crea({dentro, nome, autore_, "file", file}); pila_.clear(); studio_torna_ = false; foglio_ = Foglio::lista; voce_ = 0; filtro_ = 0; cerca_.clear(); riparti(id); guarda(); di("copiato: il file da cambiare è " + c_.mod()[i_].cartella + "/" + file, 12); }); };
    v.push_back({"In una mod nuova", "", "La copia prende il posto dell'originale finché la mod è accesa. Il gioco non si tocca: spenta la mod, tutto torna com'era.", [this, fatto] { scrivi("Come si chiama la mod nuova", "La mia mod", 40, [fatto](const std::string& s) { fatto("", s); }, Foglio::elenco); }, nullptr});
    for (const auto& m : c_.mod()) if (!m.compresa && m.errori.empty()) v.push_back({"In " + m.carta.nome, m.carta.versione, "Accanto a quello che c'è già.", [fatto, id = m.carta.id] { fatto(id, ""); }, nullptr});
    return v;
  });
}

// ---- studiare il gioco ---------------------------------------------------------------------------------------------
void SchermoMod::studia(int genere) { pila_.clear(); foglio_ = Foglio::studia; genere_ = std::clamp(genere, 0, GENERI_N - 1); aperto_ = -1; riga_ = 0; file_.clear(); pagina_di_.clear(); leggi_pagina(); }

void SchermoMod::leggi_pagina() {
  const Genere& g = GENERI[genere_];
  const bool guida = aperto_ < 0;
  const std::string chi = guida ? std::string("guida/") + g.guida + ".txt" : file_[static_cast<size_t>(aperto_)].file;
  if (chi == pagina_di_) return;
  pagina_di_ = chi; riga_ = 0; pagina_.clear(); figura_.clear(); figura_di_ = "?"; tav_ = base_;
  std::string s;
  const std::string file = guida ? c_.strati().file(chi) : file_[static_cast<size_t>(aperto_)].percorso;
  if (file.empty()) s = testo_scenario(numero_scenario(file_[static_cast<size_t>(aperto_)].nome));
  else {
    if (chi.ends_with(".bmp")) { mostra_figura(file); s = Testi::di("Un'immagine BMP a 256 colori. Si cambia con un programma di disegno che la salvi nello stesso formato e nelle stesse misure."); }
    else { std::ifstream f(file, std::ios::binary); s.resize(400000); f.read(s.data(), static_cast<std::streamsize>(s.size())); s.resize(static_cast<size_t>(std::max<std::streamsize>(0, f.gcount()))); }
    if (chi.ends_with(".fnt")) s = Testi::di("Un carattere disegnato pixel per pixel: non è un testo. Com'è fatto lo dice la guida, docs/MOD.md, alla voce Caratteri.");
    else if (s.find('\0') != std::string::npos) s = Testi::di("Una pista nel formato del gioco del 1990: non è un testo. Si apre e si cambia nel cantiere, che la salva come .pista: quello è un testo.");
  }
  if (s.empty()) s = Testi::di("Questa pagina non c'è.");
  const Carattere& f = guida ? f_.medio : f_.piccolo;
  const int largo = PW - 40;
  const Testi::Fatto fatto;                        // da qui in poi è il contenuto del file: si misura com'è
  std::string riga;
  const auto metti = [&] {                         // spezza ciò che non ci sta, tenendo il rientro
    size_t r = 0; while (r < riga.size() && riga[r] == ' ') ++r;
    const std::string rientro = riga.substr(0, std::min<size_t>(r, 12));
    if (f.misura(riga) <= largo) { pagina_.push_back(riga); riga.clear(); return; }
    std::string ora = rientro, parola;
    for (size_t i = r; i <= riga.size(); ++i) {
      if (i < riga.size() && riga[i] != ' ') { parola += riga[i]; continue; }
      const std::string p = ora == rientro ? ora + parola : ora + " " + parola;
      if (f.misura(p) > largo && ora != rientro) { pagina_.push_back(ora); ora = rientro + (guida ? "" : "  ") + parola; } else ora = p;
      parola.clear();
    }
    pagina_.push_back(ora); riga.clear();
  };
  for (const char c : s) { if (pagina_.size() > 20000) break; if (c == '\n') metti(); else if (c == '\t') riga += "  "; else if (static_cast<unsigned char>(c) >= 32) riga += c; }
  if (!riga.empty()) metti();
}

void SchermoMod::passo_studia(const Tasti& t) {
  const int n = aperto_ < 0 ? GENERI_N : static_cast<int>(file_.size());
  int& q = aperto_ < 0 ? genere_ : aperto_;
  const int da = std::clamp(q - RIGHE / 2, 0, std::max(0, n - RIGHE));
  const auto sopra = [&](int x, int y, int w, int h) { return t.mouse.x >= x && t.mouse.x < x + w && t.mouse.y >= y && t.mouse.y < y + h; };
  bool apri_ = t.conferma || t.destra;
  if (t.su) q = (q + n - 1) % n;
  if (t.giu) q = (q + 1) % n;
  if (t.mouse.rotella) { if (sopra(PX, SY, PW, SH)) riga_ -= t.mouse.rotella * 3; else q = std::clamp(q - t.mouse.rotella, 0, n - 1); }
  if (t.mouse.premuto) for (int i = 0; i < RIGHE && da + i < n; ++i) if (sopra(SX, SY + 6 + i * 24, SW, 24)) { apri_ = q == da + i || aperto_ < 0; q = da + i; }
  const int vista = aperto_ < 0 ? (SH - 44) / 17 : (SH - 44 - (figura_.empty() ? 0 : 192)) / 12;
  if (t.battuto("PageDown") || t.colpo(Fonte::rb)) riga_ += vista - 2;
  if (t.battuto("PageUp") || t.colpo(Fonte::lb)) riga_ -= vista - 2;
  if (t.battuto("Home")) riga_ = 0;
  if (t.battuto("End")) riga_ = 1 << 20;
  if (t.indietro || t.sinistra) {
    if (aperto_ >= 0) { aperto_ = -1; file_.clear(); }
    else if (t.indietro) { foglio_ = Foglio::lista; voce_ = 0; pagina_di_.clear(); figura_di_ = "?"; guarda(); return; }
  } else if (apri_ && aperto_ >= 0) { if (!t.destra) copia(file_[static_cast<size_t>(aperto_)].file); }
  else if (apri_ && GENERI[genere_].cartella[0]) {
    const Genere& g = GENERI[genere_];
    file_.clear();
    const std::string c = g.cartella;
    if (c == "scenari") for (const char* k : {"deserto", "tropicale", "alpino", "citta", "campagna"}) { const std::string r = c + "/" + k + ".txt"; file_.push_back({k, r, c_.strati().ha(r) ? c_.strati().file(r) : "", c_.strati().di(r)}); }
    else for (const auto& f : c_.strati().elenco(c, g.est)) file_.push_back({f.nome, c + "/" + fs::path(f.percorso).filename().string(), f.percorso, f.di});
    if (file_.empty()) di("il gioco non ne ha: la pagina qui accanto dice come si scrive"); else aperto_ = 0;
  }
  leggi_pagina();
  riga_ = std::clamp(riga_, 0, std::max(0, static_cast<int>(pagina_.size()) - vista));
}

void SchermoMod::disegna_figura(Tela& t, int fx, int fy) const {
  t.rettangolo(fx - 2, fy - 2, 324, 184, NERO); t.cornice(fx - 1, fy - 1, 322, 182, tinta(GRIGIO, 6));
  for (int j = 0; j < 180; ++j) std::copy_n(figura_.begin() + static_cast<std::ptrdiff_t>(j) * 320, 320, t.riga(fy + j) + fx);
}

void SchermoMod::disegna_studia(Tela& t, const Scritte&) {
  lastra(t, SX, SY, SW, SH);
  const int n = aperto_ < 0 ? GENERI_N : static_cast<int>(file_.size()), q = aperto_ < 0 ? genere_ : aperto_, da = std::clamp(q - RIGHE / 2, 0, std::max(0, n - RIGHE));
  for (int i = 0; i < RIGHE && da + i < n; ++i) {
    const int y = SY + 6 + i * 24;
    const bool qui = da + i == q;
    if (qui) t.rettangolo(SX + 6, y, SW - 10, 23, tinta(ARANCIO, 5));
    if (aperto_ < 0) { f_.medio.disegna(t, SX + 14, y + 6, GENERI[da + i].titolo, qui ? BIANCO : CHIARO); continue; }
    const auto& f = file_[static_cast<size_t>(da + i)];
    std::string dice;                              // accanto alla sigla, di chi si tratta
    if (GENERI[genere_].cartella == std::string("piloti")) { for (const auto& p : piloti_) if (p.id == f.nome) dice = p.nome; }
    else if (GENERI[genere_].est != std::string(".bmp")) for (const auto& s : garage_) if (s.id == f.nome) dice = s.breve;
    const Testi::Fatto fatto;
    f_.medio.disegna(t, SX + 14, y + 6, f.nome, qui ? BIANCO : CHIARO);
    f_.piccolo.disegna(t, SX + SW - 14, y + 8, !f.di.empty() ? f.di : dice, !f.di.empty() ? ORO : qui ? CHIARO : SPENTO, Allinea::destra);
  }
  if (da > 0) t.poligono({{SX + 141.0, SY + 5.0}, {SX + 149.0, SY + 5.0}, {SX + 145.0, SY + 2.0}}, ORO);
  if (da + RIGHE < n) t.poligono({{SX + 141.0, SY + SH - 4.0}, {SX + 149.0, SY + SH - 4.0}, {SX + 145.0, SY + SH - 1.0}}, ORO);
  lastra(t, PX, SY, PW, SH);
  const bool guida = aperto_ < 0;
  if (guida) f_.grande.disegna(t, PX + 16, SY + 12, GENERI[genere_].titolo, ORO, Allinea::sinistra, NERO);
  const Testi::Fatto fatto;                        // il contenuto dei file non si traduce: si legge com'è
  if (!guida) f_.grande.disegna(t, PX + 16, SY + 12, pagina_di_, ORO, Allinea::sinistra, NERO);
  int y = SY + 38;
  if (!figura_.empty() && !guida) { disegna_figura(t, PX + 146, y + 4); y += 196; }
  const int passo_ = guida ? 17 : 12, vista = (SY + SH - 6 - y) / passo_, tante = static_cast<int>(pagina_.size());
  const int prima = std::clamp(riga_, 0, std::max(0, tante - vista));
  for (int i = 0; i < vista && prima + i < tante; ++i) {
    const std::string& s = pagina_[static_cast<size_t>(prima + i)];
    size_t r = 0; while (r < s.size() && s[r] == ' ') ++r;
    const char c = r < s.size() ? s[r] : ' ';
    if (guida) f_.medio.disegna(t, PX + 16, y + i * passo_, c == '=' ? s.substr(std::min(s.size(), r + 2)) : s, c == '=' ? ORO : s.starts_with("  ") ? tinta(VERDE, 12) : CHIARO);
    else f_.piccolo.disegna(t, PX + 16, y + i * passo_, s, c == '#' ? tinta(VERDE, 9) : c == '[' ? ORO : CHIARO);
  }
  if (tante > vista) {                             // a che punto si è
    const int alto = SH - 16, h = std::max(12, alto * vista / tante), p = (alto - h) * prima / std::max(1, tante - vista);
    t.rettangolo(PX + PW - 9, SY + 8, 3, alto, tinta(GRIGIO, 1)); t.rettangolo(PX + PW - 9, SY + 8 + p, 3, h, tinta(ARANCIO, 9));
  }
}
