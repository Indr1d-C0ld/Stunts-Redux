#include "gioco_campionato.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

#include "gioco_archivio.hpp"
#include "grafica/regia.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
bool scrivi(const std::string& file, const std::string& dati) {
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f << dati; if (!f.flush()) return false; }
  fs::rename(prov, file, e);
  return !e;
}
std::string leggi(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
std::vector<fs::path> elenco(const std::string& cartella) {
  std::vector<fs::path> v;
  std::error_code e;
  for (fs::directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e)) if (i->path().extension() == ".txt") v.push_back(i->path());
  std::sort(v.begin(), v.end());
  return v;
}
std::string piano(std::string s) { for (auto& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' '; return s; }
}  // namespace

void Campionati::rileggi(const Strati& s) {
  guaio_.clear();
  try { c_ = leggi_campionati(s); } catch (const std::exception& e) { guaio_ = e.what(); c_ = leggi_campionati(Strati(s.base())); }      // il file di una mod non va: restano quelli del gioco
  s_.clear(); albo_.clear();
  if (casa_.empty()) return;
  for (const auto& f : elenco(cartella() + "/miei")) try {
    Campionato c = leggi_campionato(leggi(f), "mio_" + f.stem().string(), f.filename().string());
    c.mio = true;
    c_.push_back(std::move(c));
  } catch (const std::exception& e) { guaio_ = e.what(); }
  for (const auto& f : elenco(cartella() + "/in_corso")) try { Stagione q = leggi_stagione(leggi(f), f.filename().string()); s_[f.stem().string()] = std::move(q); } catch (const std::exception& e) { guaio_ = e.what(); }
  std::ifstream f(cartella() + "/albo.txt");
  std::string r;
  while (std::getline(f, r)) {
    std::vector<std::string> p(1);
    for (const char q : r) if (q == '\t') p.emplace_back(); else p.back() += q;
    if (p.size() < 11) continue;
    try { albo_.push_back({p[0], p[1], p[2], p[3], std::stoi(p[4]), std::stoi(p[5]), std::stoi(p[6]), std::stoi(p[7]), std::stoi(p[8]), std::stoi(p[9]), p[10] == "1"}); } catch (const std::exception&) {}
  }
}
int Campionati::trova(const std::string& k) const { for (size_t i = 0; i < c_.size(); ++i) if (c_[i].chiave == k) return static_cast<int>(i); return -1; }
void Campionati::iscrivi(Stagione s) { const std::string k = s.c.chiave; s_[k] = std::move(s); salva(k); }
void Campionati::salva(const std::string& k) { const auto i = s_.find(k); if (i != s_.end() && !casa_.empty() && !scrivi(cartella() + "/in_corso/" + k + ".txt", scrivi_stagione(i->second))) guaio_ = "la stagione non si riesce a salvare"; }
void Campionati::lascia(const std::string& k) { s_.erase(k); std::error_code e; if (!casa_.empty()) fs::remove(cartella() + "/in_corso/" + k + ".txt", e); }
void Campionati::archivia(const std::string& k) {
  const Stagione* s = stagione(k);
  if (!s) return;
  const Posto io = s->io();
  albo_.push_back({s->quando, k, piano(s->c.titolo), s->auto_, io.posto, static_cast<int>(s->piloti.size()) + 1, io.punti, io.vittorie, static_cast<int>(s->c.tappe.size()), io.rimesse, s->di_mod});
  if (!casa_.empty()) {
    std::error_code e;
    fs::create_directories(cartella(), e);
    const auto& a = albo_.back();
    std::ofstream f(cartella() + "/albo.txt", std::ios::app | std::ios::binary);
    f << a.quando << '\t' << a.chiave << '\t' << a.titolo << '\t' << a.auto_ << '\t' << a.posto << '\t' << a.su << '\t' << a.punti << '\t' << a.vittorie << '\t' << a.tappe << '\t' << a.rimesse << '\t' << (a.di_mod ? 1 : 0) << '\n';
    if (!f.flush()) guaio_ = "l'albo d'oro non si riesce a scrivere";
  }
  lascia(k);
}
int Campionati::migliore(const std::string& k) const { int m = 0; for (const auto& a : albo_) if (a.chiave == k && (!m || a.posto < m)) m = a.posto; return m; }
int Campionati::vinti(const std::string& k) const { int n = 0; for (const auto& a : albo_) n += a.chiave == k && a.posto == 1; return n; }
std::string Campionati::salva_mio(Campionato c) {
  std::string n = c.chiave.rfind("mio_", 0) == 0 ? c.chiave.substr(4) : "";
  if (n.empty()) {                                 // un nome nuovo: dal titolo, con un numero se è già preso
    const std::string base = Archivio::nome_di_file(c.titolo);
    n = base.empty() ? "CAMPIONATO" : base;
    for (int k = 2; trova("mio_" + n) >= 0; ++k) n = (base.empty() ? "CAMPIONATO" : base) + "_" + std::to_string(k);
  }
  c.chiave = "mio_" + n; c.mio = true; c.origine.clear();
  if (!casa_.empty() && !scrivi(cartella() + "/miei/" + n + ".txt", scrivi_campionato(c))) throw std::runtime_error("il campionato non si riesce a salvare");
  if (const int i = trova(c.chiave); i >= 0) c_[static_cast<size_t>(i)] = c; else c_.push_back(c);
  return c.chiave;
}
void Campionati::togli_mio(const std::string& k) {
  const int i = trova(k);
  if (i < 0 || !c_[static_cast<size_t>(i)].mio) return;
  std::error_code e;
  if (!casa_.empty()) {
    fs::create_directories(cartella() + "/cestino", e);
    fs::rename(cartella() + "/miei/" + k.substr(4) + ".txt", cartella() + "/cestino/" + k.substr(4) + ".txt", e);
  }
  lascia(k);
  c_.erase(c_.begin() + i);
}

// ---- la griglia ----------------------------------------------------------------------------------------------------
Griglia::Griglia(const std::vector<std::uint8_t>& trk, std::vector<Chi> chi, const Regole& r) : chi_(std::move(chi)), e_(chi_.size()) {
  struct Strada { Pista p; Percorso v; };
  auto strada = std::async(std::launch::async, [trk] { auto s = std::make_shared<Strada>(); s->p = Pista::costruisci(trk, "griglia"); s->v = Percorso::traccia(s->p); return std::shared_ptr<const Strada>(s); }).share();
  for (size_t i = 0; i < chi_.size(); ++i) lavori_.push_back(std::async(std::launch::async, [this, i, strada, r] {
    try { const auto s = strada.get(); e_[i] = corre(s->p, s->v, chi_[i].auto_, chi_[i].stile, chi_[i].seme, r, &basta_); } catch (const std::exception&) {}      // chi non riesce nemmeno a partire è ritirato
    ++fatti_;
  }));
}
Griglia::~Griglia() { basta_ = true; for (auto& f : lavori_) f.wait(); }

// ---- il giornale ---------------------------------------------------------------------------------------------------
Giornale giornale(const Stagione& s, const std::map<std::string, std::string>& nomi, const std::string& pista) {
  Giornale g;
  if (s.fatte.empty()) return g;
  const size_t t = s.fatte.size() - 1;
  const auto& r = s.fatte[t];
  const auto nome = [&](const std::string& p) { const auto i = nomi.find(p); return i == nomi.end() ? p : i->second; };
  const auto caso = [&](unsigned k, size_t n) { return static_cast<size_t>(s.seme_di(t, "giornale" + std::to_string(k))) % n; };
  const auto cl = s.classifica(), prima = s.classifica(t);
  const Risultato* io = nullptr;
  for (const auto& x : r) if (x.pilota.empty()) io = &x;
  const Meteo m = s.c.tappe[t].meteo;
  const bool vince_io = r[0].pilota.empty() && r[0].tempo > 0, finita = s.finita();
  if (finita && cl[0].pilota.empty()) g.titolo = "IL TITOLO È TUO";
  else if (finita) g.titolo = nome(cl[0].pilota) + " è campione";
  else if (r[0].tempo <= 0) g.titolo = "Nessuno al traguardo";
  else if (vince_io) { static constexpr const char* V[] = {"Una vittoria da copertina", "Davanti a tutti", "La firma è tua"}; g.titolo = V[caso(1, 3)]; }
  else if (m.che == Meteo::Che::temporale || m.che == Meteo::Che::pioggia) g.titolo = nome(r[0].pilota) + " cammina sull'acqua";
  else if (m.che == Meteo::Che::neve) g.titolo = "La neve è di " + nome(r[0].pilota);
  else if (m.ora == Meteo::Ora::notte) g.titolo = "La notte è di " + nome(r[0].pilota);
  else g.titolo = (caso(2, 2) ? "Colpo di " : "Tappa a ") + nome(r[0].pilota);
  // come si è deciso
  if (r.size() > 1 && r[0].tempo > 0 && r[1].tempo > 0) {
    const double d = r[1].tempo - r[0].tempo;
    std::string di; { char b[32]; std::snprintf(b, sizeof b, "%.1f s", d); di = b; std::replace(di.begin(), di.end(), '.', ','); }
    const std::string due = r[1].pilota.empty() ? "" : nome(r[1].pilota);
    if (vince_io) g.righe.push_back(d < 1 ? "A " + pista + " è finita in volata: " + due + " era a un soffio." : "A " + pista + " " + due + " arriva dietro di " + di + ".");
    else if (r[1].pilota.empty()) g.righe.push_back(d < 1 ? "A " + pista + " la vittoria è sfuggita per meno di un secondo." : "A " + pista + " la vittoria è sfuggita per " + di + ".");
    else g.righe.push_back(d < 1 ? "A " + pista + " meno di un secondo fra la vittoria e " + due + "." : "A " + pista + " secondo posto per " + due + ", a " + di + ".");
  }
  if (io && !vince_io) {
    if (io->tempo <= 0) g.righe.push_back("Una giornata da dimenticare: niente traguardo, niente punti.");
    else if (io->posto > 2) g.righe.push_back(io->rimesse == 0 ? "La tua corsa è stata pulita, da " + std::to_string(io->posto) + "º posto." : io->rimesse == 1 ? "Un errore ti è costato caro: " + std::to_string(io->posto) + "º posto." : std::to_string(io->rimesse) + " errori ti sono costati cari: " + std::to_string(io->posto) + "º posto.");
  }
  for (const auto& x : r) if (!x.pilota.empty() && x.tempo <= 0) { g.righe.push_back("Ritiro per " + nome(x.pilota) + ": troppi errori su questa strada."); break; }
  for (const auto& x : r) if (!x.pilota.empty() && x.tempo > 0 && x.rimesse >= 2) { g.righe.push_back("Giornata nera per " + nome(x.pilota) + ": fuori strada " + std::to_string(x.rimesse) + " volte."); break; }
  // la classifica
  if (finita) {
    const int d = cl.size() > 1 ? cl[0].punti - cl[1].punti : 0;
    if (cl[0].pilota.empty()) g.righe.push_back(d == 0 ? "A pari punti, decidono i piazzamenti." : d == 1 ? "Un punto soltanto su " + nome(cl[1].pilota) + "." : std::to_string(d) + " punti di vantaggio su " + nome(cl[1].pilota) + ".");
    else for (const auto& p : cl) if (p.pilota.empty()) g.righe.push_back("Il tuo campionato si chiude al " + std::to_string(p.posto) + "º posto, a " + std::to_string(cl[0].punti - p.punti) + " punti.");
  } else if (t > 0 && cl[0].pilota != prima[0].pilota) g.righe.push_back(cl[0].pilota.empty() ? "Da oggi la classifica la guidi tu." : nome(cl[0].pilota) + " passa in testa alla classifica.");
  else if (s.deciso()) g.righe.push_back(cl[0].pilota.empty() ? "Il titolo è già tuo, con " + std::to_string(s.c.tappe.size() - s.fatte.size()) + " tappe ancora da correre." : "Il titolo è già deciso: nessuno può più raggiungere " + nome(cl[0].pilota) + ".");
  else if (cl.size() > 1 && t > 0) {
    const int d = cl[0].punti - cl[1].punti;
    const auto tu = [&](const Posto& p) { return p.pilota.empty() ? std::string("te") : nome(p.pilota); };
    g.righe.push_back(d == 0 ? "In testa sono a pari punti " + tu(cl[0]) + " e " + tu(cl[1]) + "." : "In testa c'è " + (cl[0].pilota.empty() ? "il tuo nome" : nome(cl[0].pilota)) + ", con " + std::to_string(d) + (d == 1 ? " punto" : " punti") + " di margine.");
  }
  if (!finita && s.fatte.size() + 1 == s.c.tappe.size() && !s.deciso()) g.righe.push_back("Si decide tutto all'ultima tappa.");
  if (g.righe.size() > 5) g.righe.resize(5);
  return g;
}
