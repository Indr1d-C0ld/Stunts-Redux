#include "grafica/testi.hpp"

#include <algorithm>
#include <fstream>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <unordered_map>

namespace grafica {
namespace {
struct Modello { std::vector<std::string> prima, dopo; std::vector<int> quale; size_t fissi = 0; };      // pezzi fissi dell'originale e della traduzione, e quale parte variabile sta in mezzo
struct Dizionario { std::unordered_map<std::string, std::string> esatte; std::vector<Modello> modelli; };
std::shared_ptr<const Dizionario> in_uso;                    // si cambia solo quando nessuno disegna
unsigned versione = 0;
std::mutex blocco;
std::string raccolta;
std::set<std::string> mancanti;

std::string rifila(const std::string& s) { const auto a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
std::string maiuscolo(std::string s) {                       // anche le accentate a due byte
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] >= 'a' && s[i] <= 'z') s[i] = static_cast<char>(s[i] - 32);
    else if (static_cast<unsigned char>(s[i]) == 0xC3 && i + 1 < s.size()) { const auto c = static_cast<unsigned char>(s[i + 1]); if (c >= 0xA0 && c != 0xB7) s[i + 1] = static_cast<char>(c - 0x20); ++i; }
  }
  return s;
}
bool ha_lettere(const std::string& s) { int n = 0; for (const char c : s) n += (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); return n > 1; }

// spezza "contro {1} su {2}" nei pezzi fissi "contro ", " su ", ""
bool pezzi(const std::string& s, std::vector<std::string>& fissi, std::vector<int>& quali) {
  std::string p;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '{' && i + 2 < s.size() && s[i + 2] == '}' && s[i + 1] >= '1' && s[i + 1] <= '9') { fissi.push_back(p); p.clear(); quali.push_back(s[i + 1] - '1'); i += 2; }
    else p += s[i];
  }
  fissi.push_back(p);
  return !quali.empty();
}
// "0–100 km/h in 5,4 s" si annota come "{1}–{2} km/h in {3} s": i numeri cambiano, la frase no
void annota(const std::string& s) {
  std::string g;
  int k = 0;
  for (size_t i = 0; i < s.size();) {
    if (s[i] < '0' || s[i] > '9' || k == 9 || (!g.empty() && g.back() == '}')) { g += s[i++]; continue; }
    size_t b = i;
    while (b < s.size() && ((s[b] >= '0' && s[b] <= '9') || ((s[b] == ',' || s[b] == '.' || s[b] == ':') && b + 1 < s.size() && s[b + 1] >= '0' && s[b + 1] <= '9'))) ++b;
    g += "{" + std::to_string(++k) + "}"; i = b;
  }
  if (ha_lettere(g) && g.find('\n') == std::string::npos) { const std::lock_guard l(blocco); mancanti.insert(g); }
}
const std::string* esatta(const Dizionario& d, const std::string& s) { const auto i = d.esatte.find(s); return i == d.esatte.end() ? nullptr : &i->second; }

std::string traduci(const Dizionario& d, const std::string& s, int giro);
bool con_modello(const Dizionario& d, const std::string& s, std::string& fuori, int giro) {
  for (const auto& m : d.modelli) {
    std::vector<std::string> v;
    size_t p = m.prima[0].size();
    if (s.compare(0, p, m.prima[0]) != 0) continue;
    bool va = true;
    for (size_t k = 1; k < m.prima.size() && va; ++k) {
      const bool ultimo = k + 1 == m.prima.size();
      size_t a;
      if (ultimo) a = s.size() >= p + m.prima[k].size() && s.compare(s.size() - m.prima[k].size(), std::string::npos, m.prima[k]) == 0 ? s.size() - m.prima[k].size() : std::string::npos;
      else a = m.prima[k].empty() ? std::string::npos : s.find(m.prima[k], p);
      if (a == std::string::npos || a <= p) { va = false; break; }             // una parte variabile non è mai vuota
      v.push_back(s.substr(p, a - p)); p = a + m.prima[k].size();
    }
    if (!va) continue;
    fuori = m.dopo[0];
    for (size_t k = 0; k < m.quale.size(); ++k) { const auto q = static_cast<size_t>(m.quale[k]); if (q < v.size()) fuori += giro < 2 ? traduci(d, v[q], giro + 1) : v[q]; fuori += m.dopo[k + 1]; }
    return true;
  }
  return false;
}
std::string traduci(const Dizionario& d, const std::string& s, int giro) {
  if (const auto* t = esatta(d, s)) return *t;
  // tre spazi separano voci indipendenti: "SU: pista     GIÙ: garage"
  if (const size_t a = s.find("   "); a != std::string::npos && s.find_first_not_of(' ') < a) {
    size_t b = a;
    while (b < s.size() && s[b] == ' ') ++b;
    if (b < s.size()) return traduci(d, s.substr(0, a), giro) + s.substr(a, b - a) + traduci(d, s.substr(b), giro);
  }
  std::string f;
  if (con_modello(d, s, f, giro)) return f;
  // le insegne sono maiuscole: valgono anche le frasi scritte normalmente
  if (ha_lettere(s) && s == maiuscolo(s)) for (const auto& [k, v] : d.esatte) if (k.size() == s.size() && maiuscolo(k) == s) return maiuscolo(v);
  if (!raccolta.empty() && !giro) annota(s);
  return s;
}
}  // namespace

std::vector<std::pair<std::string, std::string>> Testi::leggi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::vector<std::pair<std::string, std::string>> v;
  std::string riga;
  int n = 0;
  const auto guaio = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(n) + ": " + m); };
  while (std::getline(f, riga)) {
    if (++n > 20000 || riga.size() > 2000) throw guaio("troppo lungo");
    if (n == 1 && riga.rfind("\xEF\xBB\xBF", 0) == 0) riga.erase(0, 3);       // il marchio che mettono certi editor di Windows
    riga = rifila(riga);
    if (riga.empty() || riga[0] == '#') continue;
    const size_t u = riga.find(" = ");
    if (u == std::string::npos) throw guaio("attesa una riga \"originale = traduzione\"");
    const std::string a = rifila(riga.substr(0, u)), b = rifila(riga.substr(u + 3));
    if (a.empty() || b.empty()) throw guaio("manca l'originale o la traduzione");
    std::vector<std::string> pa, pb; std::vector<int> qa, qb;
    pezzi(a, pa, qa); pezzi(b, pb, qb);
    for (size_t i = 0; i < qa.size(); ++i) if (qa[i] != static_cast<int>(i)) throw guaio("nell'originale le parti variabili vanno in ordine: {1}, {2}...");
    for (size_t i = 1; i + 1 < pa.size(); ++i) if (pa[i].empty()) throw guaio("fra due parti variabili serve qualche lettera");
    for (const int q : qb) if (q >= static_cast<int>(qa.size())) throw guaio("la traduzione usa {" + std::to_string(q + 1) + "}, che nell'originale non c'è");
    if (!qa.empty()) { size_t fissi = 0; for (const auto& q : pa) fissi += q.size(); if (fissi < 2) throw guaio("troppo generica: varrebbe per qualunque frase"); }
    v.emplace_back(a, b);
  }
  return v;
}

void Testi::carica(const nucleo::Strati& dati) {
  auto d = std::make_shared<Dizionario>();
  std::vector<std::pair<std::string, Modello>> modelli;
  for (const auto& q : dati.tutti()) {
    nucleo::Strati solo(q.cartella);
    for (const auto& f : solo.elenco("testi", ".txt")) for (auto& [a, b] : leggi(f.percorso)) {
      Modello m; std::vector<int> qa;
      if (!pezzi(a, m.prima, qa)) { d->esatte[a] = b; continue; }
      pezzi(b, m.dopo, m.quale);
      for (const auto& w : m.prima) m.fissi += w.size();
      std::erase_if(modelli, [&](const auto& w) { return w.first == a; });
      modelli.emplace_back(a, std::move(m));
    }
  }
  std::stable_sort(modelli.begin(), modelli.end(), [](const auto& a, const auto& b) { return a.second.fissi > b.second.fissi; });       // prima le frasi più precise
  for (auto& m : modelli) d->modelli.push_back(std::move(m.second));
  const std::lock_guard l(blocco);
  in_uso = d->esatte.empty() && d->modelli.empty() ? nullptr : std::move(d);
  ++versione;
}
size_t Testi::quanti() { return in_uso ? in_uso->esatte.size() + in_uso->modelli.size() : 0; }

namespace { thread_local int fermo = 0; }
Testi::Fatto::Fatto() { ++fermo; }
Testi::Fatto::~Fatto() { --fermo; }

const std::string& Testi::di(const std::string& s) {
  thread_local std::unordered_map<std::string, std::string> memoria;
  thread_local unsigned mia = 0;
  if (fermo || (!in_uso && raccolta.empty())) return s;
  if (mia != versione || memoria.size() > 6000) { memoria.clear(); mia = versione; }
  if (const auto i = memoria.find(s); i != memoria.end()) return i->second;
  static const Dizionario VUOTO;
  std::string t = traduci(in_uso ? *in_uso : VUOTO, s, 0);
  return memoria.emplace(s, std::move(t)).first->second;
}

void Testi::raccogli(const std::string& file) {
  const std::lock_guard l(blocco);
  if (!file.empty()) { raccolta = file; ++versione; return; }
  if (raccolta.empty()) return;
  std::ofstream f(raccolta);
  f << "# Frasi viste e non tradotte. Scrivere la traduzione dopo l'uguale, e {1}, {2} al posto di ciò che cambia.\n";
  for (const auto& m : mancanti) f << m << " = \n";
  raccolta.clear(); mancanti.clear(); ++versione;
}

}  // namespace grafica
