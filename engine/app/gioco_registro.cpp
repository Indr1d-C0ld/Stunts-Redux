#include "gioco_registro.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
bool scrivi(const std::string& file, const std::string& dati) {                // prima accanto, poi si scambia
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f << dati; if (!f.flush()) return false; }
  fs::rename(prov, file, e);
  return !e;
}
std::string per_file(const std::string& s) {
  std::string n;
  for (const char c : s) n += (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' ? std::string(1, c) : c == '*' ? "+assetto" : c == '~' ? "+mod" : c == '@' || c == '%' ? "+" : "_";
  return n;
}
Telemetria da_file(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  if (!f) return {};
  try { return Telemetria::leggi({std::istreambuf_iterator<char>(f), {}}); } catch (const std::exception&) { return {}; }
}
void sfoltisci(const std::string& cartella, size_t quante) {      // il nome è la data: in ordine alfabetico le prime sono le più vecchie
  std::error_code e;
  std::vector<fs::path> f;
  for (fs::directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e)) if (i->path().extension() == ".csv") f.push_back(i->path());
  if (f.size() <= quante) return;
  std::sort(f.begin(), f.end());
  for (size_t i = 0; i + quante < f.size(); ++i) fs::remove(f[i], e);
}
}  // namespace

std::string Registro::adesso() {
  char b[32]; const std::time_t t = std::time(nullptr); std::tm l{};
#ifdef _WIN32
  localtime_s(&l, &t);
#else
  localtime_r(&t, &l);
#endif
  std::strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &l);
  return b;
}

Registro::Registro(std::string casa) : casa_(std::move(casa)) {
  if (casa_.empty()) { lette_ = true; return; }
  std::string r;
  { std::ifstream f(cartella() + "/obiettivi.txt");
    while (std::getline(f, r)) {                   // id TAB quando TAB pista TAB auto
      std::string p[4]; size_t k = 0;
      for (const char q : r) { if (q == '\t') { if (++k > 3) break; } else p[k] += q; }
      if (!p[0].empty()) presi_[p[0]] = {p[1], p[2], p[3]};
    } }
  std::ifstream f(cartella() + "/contatori.txt");
  if (f) {
    while (std::getline(f, r)) {
      const size_t i = r.rfind('\t');
      if (i == std::string::npos || i == 0) continue;
      try { const double v = std::stod(r.substr(i + 1)); if (std::isfinite(v)) c_[r.substr(0, i)] = v; } catch (const std::exception&) {}
    }
  } else {                                         // i conti si rifanno dalle corse; ciò che si è fatto fuori dalle corse no
    for (const auto& q : corse()) {
      somma(c_, nucleo::contatori(q));
      const auto fila = [&](const char* k, bool bene, bool conta) { if (!conta) return; auto& x = c_[std::string("adesso/") + k]; x = bene ? x + 1 : 0; auto& m = c_[std::string("max/") + k]; m = std::max(m, x); };
      fila("serie_pulita", q.arrivata() && q.num("rimesse") <= 0, true);
      fila("serie_vinte", q.num("vinta") > 0, q.num("vinta") + q.num("persa") + q.num("pari") > 0);
    }
    if (!corse_.empty()) scrivi_conti();
  }
}

const std::vector<Referto>& Registro::corse() {
  if (lette_) return corse_;
  lette_ = true;
  std::ifstream f(cartella() + "/corse.txt");
  std::string r;
  int male = 0;
  while (std::getline(f, r)) if (!r.empty()) { try { corse_.push_back(Referto::leggi(r)); } catch (const std::exception&) { ++male; } }      // una riga rovinata non porta via le altre
  if (male) guaio_ = std::to_string(male) + " righe del registro non si leggono";
  return corse_;
}

size_t Registro::presi(bool solo_del_gioco) const {      // quelli delle mod non contano per gli obiettivi sugli obiettivi: basterebbe scriverne cento facili
  size_t n = 0;
  for (const auto& o : ob_.tutti()) if (!solo_del_gioco || o.origine.empty()) for (size_t i = 0; i < o.quanti(); ++i) n += presi_.count(o.id(i));
  return n;
}

void Registro::scrivi_conti() {
  sporco_ = false; da_ = 0;
  if (casa_.empty()) return;
  std::string s;
  char b[40];
  for (const auto& [k, v] : c_) { std::snprintf(b, sizeof b, "\t%.10g\n", v); s += k + b; }
  if (!scrivi(cartella() + "/contatori.txt", s)) guaio_ = "il registro non si riesce a scrivere";
}

void Registro::chiudi(Referto r, const Telemetria& t) {
  if (r.testo("quando").empty()) r.t["quando"] = adesso();
  const bool pulita = r.arrivata() && r.num("rimesse") <= 0, duello = r.num("vinta") + r.num("persa") + r.num("pari") > 0;
  const std::string cart = cartella() + "/telemetria";
  if (!t.p.empty()) {
    std::string nome;
    for (const char c : r.testo("quando")) if (c != ':') nome += c == ' ' ? '_' : c;
    nome += "_" + per_file(r.testo("pista").empty() ? "pista" : r.testo("pista")) + "_" + per_file(r.testo("auto"));
    r.t["telemetria"] = nome;
    const std::string primato = r.num("primato") > 0 ? per_file(strada(r)) + "__" + per_file(r.testo("auto")) : "";
    if (tel_.size() > 12) tel_.clear();
    tel_[nome] = t;
    if (!primato.empty()) tel_["primati/" + primato] = t;
    if (!casa_.empty()) {
      std::erase_if(scrive_, [](const std::future<void>& s) { return !s.valid() || s.wait_for(std::chrono::seconds(0)) == std::future_status::ready; });
      scrive_.push_back(std::async(std::launch::async, [cart, nome, primato, t] {
        const std::string csv = t.csv();
        scrivi(cart + "/" + nome + ".csv", csv);
        if (!primato.empty()) scrivi(cart + "/primati/" + primato + ".csv", csv);
        sfoltisci(cart, TELEMETRIE);
      }));
    }
  }
  if (!casa_.empty()) {
    std::error_code e;
    fs::create_directories(cartella(), e);
    std::ofstream f(cartella() + "/corse.txt", std::ios::app | std::ios::binary);
    f << r.riga() << '\n';
    if (!f.flush()) guaio_ = "il registro non si riesce a scrivere";
  }
  if (lette_) corse_.push_back(r);
  somma(c_, nucleo::contatori(r));
  const auto fila = [&](const std::string& k, bool bene) { auto& x = c_["adesso/" + k]; x = bene ? x + 1 : 0; auto& m = c_["max/" + k]; m = std::max(m, x); };
  if (r.num("lento") <= 0) fila("serie_pulita", pulita);
  if (duello && r.num("lento") <= 0) fila("serie_vinte", r.num("vinta") > 0);
  // la corsa è già nei conti: le condizioni la guardano, ma non si somma di nuovo
  const bool di_mod = r.testo("auto").find('~') != std::string::npos || r.testo("pilota").find('~') != std::string::npos || r.num("lento") > 0;
  c_["obiettivi"] = static_cast<double>(presi(true));
  ob_.valuta(c_, &r, [&](const Obiettivo& o, size_t i) { if (!(di_mod && !o.serie && o.origine.empty())) prendi(o, i, &r); });
  controlla();
  scrivi_conti();
}

void Registro::conta(const std::string& k, double quanto) { c_[k] += quanto; sporco_ = true; controlla(); }
void Registro::respira(double dt) { if (sporco_ && (da_ += dt) > 2) scrivi_conti(); }
void Registro::segna(const std::string& k) { if (c_.count(k)) return; c_[k] = 1; sporco_ = true; controlla(); }

void Registro::controlla(const Referto* r) {
  if (r) {
    Contatori c = c_;
    somma(c, nucleo::contatori(*r));
    const bool di_mod = r->testo("auto").find('~') != std::string::npos || r->testo("pilota").find('~') != std::string::npos || r->num("lento") > 0;      // un'auto cambiata da una mod, o una corsa al rallentatore, non fa le imprese del gioco
    ob_.valuta(c, r, [&](const Obiettivo& o, size_t i) { if (!(di_mod && !o.serie && o.origine.empty())) prendi(o, i, r); });
    return;
  }
  for (double prima = -1; prima != c_["obiettivi"];) {            // anche averne tanti è un obiettivo: si guarda finché non cambia più niente
    prima = c_["obiettivi"] = static_cast<double>(presi(true));
    ob_.valuta(c_, nullptr, [&](const Obiettivo& o, size_t i) { prendi(o, i, nullptr); });
    c_["obiettivi"] = static_cast<double>(presi(true));
  }
}

void Registro::prendi(const Obiettivo& o, size_t i, const Referto* r) {
  const std::string id = o.id(i);
  if (presi_.count(id)) return;
  Preso p{adesso(), r ? r->testo("titolo") : "", r ? r->testo("nome") : ""};
  for (auto* s : {&p.pista, &p.auto_}) std::replace(s->begin(), s->end(), '\t', ' ');
  if (!casa_.empty()) {
    std::error_code e;
    fs::create_directories(cartella(), e);
    std::ofstream f(cartella() + "/obiettivi.txt", std::ios::app | std::ios::binary);
    f << id << '\t' << p.quando << '\t' << p.pista << '\t' << p.auto_ << '\n';
    if (!f.flush()) guaio_ = "il registro non si riesce a scrivere";
  }
  presi_[id] = std::move(p);
  nuovi_.push_back(id);
}

void Registro::eredita(const Contatori& c) { somma(c_, c); controlla(); nuovi_.clear(); scrivi_conti(); }
std::vector<std::string> Registro::nuovi() { auto v = std::move(nuovi_); nuovi_.clear(); return v; }

Telemetria Registro::telemetria(const Referto& r) {
  const std::string& n = r.testo("telemetria");
  if (n.empty() || n.find('/') != std::string::npos) return {};
  if (const auto i = tel_.find(n); i != tel_.end()) return i->second;
  return casa_.empty() ? Telemetria{} : da_file(cartella() + "/telemetria/" + n + ".csv");
}
std::string Registro::strada(const Referto& r) { Meteo m; leggi(r.testo("cielo"), m.che); return con_meteo(r.testo("pista"), m); }
Telemetria Registro::migliore(const std::string& pista, const std::string& auto_) {
  const std::string n = "primati/" + per_file(pista) + "__" + per_file(auto_);
  if (const auto i = tel_.find(n); i != tel_.end()) return i->second;
  return casa_.empty() ? Telemetria{} : da_file(cartella() + "/telemetria/" + n + ".csv");
}
