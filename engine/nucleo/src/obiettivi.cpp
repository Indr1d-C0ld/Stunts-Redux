#include "nucleo/obiettivi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace nucleo {
namespace {
std::string pulita(std::string s) {
  while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back();
  const size_t i = s.find_first_not_of(" \t");
  return i == std::string::npos ? "" : s.substr(i);
}
std::vector<std::string> pezzi(const std::string& s, char fra) {
  std::vector<std::string> v;
  std::istringstream f(s);
  std::string x;
  while (std::getline(f, x, fra)) v.push_back(pulita(x));
  return v;
}
bool sigla(const std::string& s) {
  if (s.empty() || s.size() > 40) return false;
  for (const char c : s) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
  return true;
}
double numero(const std::string& s, const std::string& che) {
  char* fine = nullptr;
  const double v = std::strtod(s.c_str(), &fine);
  if (s.empty() || *fine || !std::isfinite(v)) throw std::runtime_error(che + ": \"" + s.substr(0, 24) + "\" non è un numero");
  return v;
}
// "arrivo = 1 e volo >= 3 e auto = COUN|FGTO"
std::vector<Condizione> condizioni(const std::string& testo) {
  std::vector<Condizione> v;
  std::string s = testo;
  for (size_t i; !(s = pulita(s)).empty();) {
    i = s.find(" e ");
    const std::string una = pulita(s.substr(0, i));
    s = i == std::string::npos ? "" : s.substr(i + 3);
    std::istringstream f(una);
    Condizione c;
    std::string val;
    if (!(f >> c.campo >> c.op) || !std::getline(f, val) || (val = pulita(val)).empty()) throw std::runtime_error("condizione non capita: \"" + una.substr(0, 60) + "\"; si scrive: volo >= 3");
    if (c.op != "=" && c.op != "!=" && c.op != "<" && c.op != ">" && c.op != "<=" && c.op != ">=") throw std::runtime_error("\"" + c.op.substr(0, 8) + "\": si può scrivere = != < > <= >=");
    if (c.campo[0] == '@') { c.carriera = true; c.campo.erase(0, 1); if (c.campo.empty()) throw std::runtime_error("dopo la @ serve il nome di un contatore"); }
    char* fine = nullptr;
    c.n = std::strtod(val.c_str(), &fine);
    if (*fine) {                                   // non è un numero: si confrontano parole
      if (c.carriera || (c.op != "=" && c.op != "!=")) throw std::runtime_error(c.campo + ": \"" + val.substr(0, 24) + "\" non è un numero");
      c.scritta = true; c.testi = pezzi(val, '|');
    }
    v.push_back(std::move(c));
    if (v.size() > 12) throw std::runtime_error("al massimo 12 condizioni");
  }
  if (v.empty()) throw std::runtime_error("manca la condizione");
  return v;
}
}  // namespace

bool Condizione::vale(const Referto* r, const Contatori& c) const {
  if (!carriera && !r) return false;
  if (scritta) {
    std::string t = r->testo(campo);
    if (campo == "auto" && !t.empty() && t.back() == '*') t.pop_back();      // l'assetto non cambia che auto è
    if (campo == "auto" || campo == "pilota" || campo == "auto_sua") t = t.substr(0, t.find('~'));      // e nemmeno la versione di una mod
    return (std::find(testi.begin(), testi.end(), t) != testi.end()) == (op == "=");
  }
  const double v = carriera ? valore(c, campo) : r->num(campo);
  if (op == "=") return std::fabs(v - n) < 1e-9;
  if (op == "!=") return std::fabs(v - n) >= 1e-9;
  if (op == "<") return v < n;
  if (op == ">") return v > n;
  if (op == "<=") return v <= n + 1e-9;
  return v >= n - 1e-9;
}

std::string Obiettivo::numero(double v) const {
  char b[40];
  const int k = cifre > 0 ? cifre : v < 10 && std::fabs(v - std::round(v)) > 0.05 ? 1 : 0;
  std::snprintf(b, sizeof b, "%.*f", k, sotto || k > 0 ? v : std::floor(v + 1e-9));
  std::string s = b;
  for (auto& c : s) if (c == '.') c = ',';
  const size_t fine = s.find(',') == std::string::npos ? s.size() : s.find(',');
  if (fine > 4) for (size_t i = fine; i > 3; ) { i -= 3; if (i > 0) s.insert(i, "."); }      // 12.000: sotto le cinque cifre il punto non aiuta
  return s;
}
std::string Obiettivo::descrizione(size_t i) const {
  if (!serie) return dice;
  if (!uno.empty() && std::fabs(gradi[i] - 1) < 1e-9) return uno;
  std::string s = dice;
  if (const size_t k = s.find("{n}"); k != std::string::npos) s.replace(k, 3, numero(gradi[i]));
  return s;
}

void Obiettivi::leggi(const std::string& file, const std::string& origine) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::string riga;
  int n = 0, inizio = 0;
  Obiettivo o;
  bool aperto = false;
  std::string ultima;
  const auto chiudi = [&] {
    if (!aperto) return;
    aperto = false;
    const auto guaio = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(inizio) + ": " + o.chiave + ": " + m); };
    if (o.categoria.empty()) throw guaio("prima serve una riga \"categoria\"");
    if (o.nomi.size() != o.quanti()) throw guaio(o.serie ? "servono quattro nomi, separati da |" : "manca il nome");
    if (o.icone.size() != o.quanti()) throw guaio(o.serie ? "servono quattro icone, separate da |" : "manca l'icona");
    for (const auto& x : o.nomi) if (x.empty() || x.size() > 60) throw guaio("un nome va da 1 a 60 lettere");
    if (o.dice.empty()) throw guaio("manca la riga \"dice\"");
    if (o.serie) {
      if (o.conta.empty()) throw guaio("manca la riga \"conta\"");
      if (o.gradi.size() != 4) throw guaio("servono quattro gradi");
      o.sotto = o.gradi[3] < o.gradi[0];
      for (size_t i = 1; i < 4; ++i) if (o.sotto ? o.gradi[i] >= o.gradi[i - 1] : o.gradi[i] <= o.gradi[i - 1]) throw guaio("i gradi devono andare tutti nello stesso verso");
      if (o.gradi[3] <= 0 || o.gradi[0] <= 0) throw guaio("i gradi sono maggiori di zero");
    } else if (o.se.empty()) throw guaio("manca la riga \"se\"");
    if (!origine.empty()) o.chiave = origine + "/" + o.chiave;
    o.origine = origine;
    if (const int i = trova(o.chiave); i >= 0) o_[static_cast<size_t>(i)] = o; else o_.push_back(o);
  };
  while (std::getline(f, riga)) {
    ++n;
    try {
      if (n > 20000 || riga.size() > 2000) throw std::runtime_error("troppo lungo");
      riga = pulita(riga);
      if (riga.empty() || riga[0] == '#') continue;
      const size_t i = riga.find(' ');
      const std::string k = riga.substr(0, i), v = i == std::string::npos ? "" : pulita(riga.substr(i + 1));
      if (k == "categoria") {                      // categoria CHIAVE | Titolo | forma | trama | smalto
        chiudi();
        const auto p = pezzi(v, '|');
        if (p.empty() || !sigla(p[0])) throw std::runtime_error("una categoria si scrive: categoria chiave | Titolo | forma | trama | smalto");
        ultima = p[0];
        auto c = std::find_if(c_.begin(), c_.end(), [&](const Categoria& x) { return x.chiave == p[0]; });
        if (p.size() == 1) { if (c == c_.end() && origine.empty()) throw std::runtime_error("la categoria " + p[0] + " non c'è"); continue; }
        if (p.size() != 5) throw std::runtime_error("una categoria si scrive: categoria chiave | Titolo | forma | trama | smalto");
        const Categoria q{p[0], p[1], p[2], p[3], p[4], origine};
        if (c == c_.end()) c_.push_back(q); else *c = q;
      } else if (k == "serie" || k == "impresa") {
        chiudi();
        if (!sigla(v)) throw std::runtime_error("dopo \"" + k + "\" serve una sigla: minuscole, cifre e trattini bassi");
        o = {}; o.chiave = v; o.serie = k == "serie"; o.categoria = ultima; aperto = true; inizio = n;
      } else if (!aperto) throw std::runtime_error("prima serve una riga \"serie\" o \"impresa\"");
      else if (k == "conta") o.conta = v;
      else if (k == "gradi") { std::istringstream g(v); std::string x; o.gradi.clear(); while (g >> x) o.gradi.push_back(numero(x, "gradi")); }
      else if (k == "nomi" || k == "nome") o.nomi = k == "nome" ? std::vector<std::string>{v} : pezzi(v, '|');
      else if (k == "icone" || k == "icona") o.icone = k == "icona" ? std::vector<std::string>{v} : pezzi(v, '|');
      else if (k == "dice") o.dice = v;
      else if (k == "uno") o.uno = v;
      else if (k == "unita") o.unita = v;
      else if (k == "cifre") o.cifre = static_cast<int>(limita(numero(v, "cifre"), 0, 3));
      else if (k == "se") { if (o.serie) throw std::runtime_error("una serie conta, non ha condizioni"); o.se = condizioni(v); }
      else if (k == "metallo") { static const std::vector<std::string> M = {"bronzo", "argento", "oro", "platino"}; const auto m = std::find(M.begin(), M.end(), v); if (m == M.end()) throw std::runtime_error("metallo: bronzo, argento, oro o platino"); o.grado = static_cast<int>(m - M.begin()); }
      else throw std::runtime_error("parola non capita: " + k.substr(0, 24));
    } catch (const std::runtime_error& e) {
      if (std::string(e.what()).rfind(file, 0) == 0) throw;
      throw std::runtime_error(file + ":" + std::to_string(n) + ": " + e.what());
    }
  }
  chiudi();
}

Obiettivi::Obiettivi(const Strati& dati) {
  for (const auto& s : dati.tutti()) {
    std::vector<std::string> f;
    std::error_code e;
    for (std::filesystem::directory_iterator i(s.cartella + "/obiettivi", e), fine; !e && i != fine; i.increment(e)) if (i->path().extension() == ".txt") f.push_back(i->path().string());
    std::sort(f.begin(), f.end());
    for (const auto& q : f) leggi(q, s.id);
  }
  for (const auto& o : o_) if (!categoria(o.categoria)) c_.push_back({o.categoria, o.categoria, "tondo", "raggi", "blu", o.origine});      // una mod può nominarne una senza descriverla
}
void Obiettivi::prova(const std::string& file, const std::string& origine) { Obiettivi o; o.leggi(file, origine.empty() ? "prova" : origine); if (o.o_.empty() && o.c_.empty()) throw std::runtime_error(file + ": non c'è nessun obiettivo"); }

int Obiettivi::trova(const std::string& k) const { for (size_t i = 0; i < o_.size(); ++i) if (o_[i].chiave == k) return static_cast<int>(i); return -1; }
const Categoria* Obiettivi::categoria(const std::string& k) const { for (const auto& c : c_) if (c.chiave == k) return &c; return nullptr; }

void Obiettivi::valuta(const Contatori& c, const Referto* r, const std::function<void(const Obiettivo&, size_t)>& preso) const {
  for (const auto& o : o_) {
    if (o.serie) {
      const double v = valore(c, o.conta);
      if (v > 0) for (size_t i = 0; i < 4; ++i) if (raggiunto(o, i, v)) preso(o, i);
    } else if (std::all_of(o.se.begin(), o.se.end(), [&](const Condizione& q) { return q.vale(r, c); })) preso(o, 0);
  }
}

}  // namespace nucleo
