#include "nucleo/veste.hpp"

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

#include "nucleo/scheda.hpp"

namespace nucleo {
namespace {
constexpr size_t MASSIMO = 24, VOCI = 60;          // lettere di un valore, e voci di una veste
bool buona(const std::string& k) { return !k.empty() && k.size() <= 32 && std::all_of(k.begin(), k.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.'; }); }
std::string pulito(const std::string& s) {         // niente a capo né caratteri di comando, e corto
  std::string r;
  for (const char c : s) if (static_cast<unsigned char>(c) >= 32 && c != 127) r += c;
  while (!r.empty() && r.back() == ' ') r.pop_back();
  while (!r.empty() && r.front() == ' ') r.erase(0, 1);
  if (r.size() > MASSIMO) { r.resize(MASSIMO); while (!r.empty() && (static_cast<unsigned char>(r.back()) & 0xC0) == 0x80) r.pop_back(); if (!r.empty() && static_cast<unsigned char>(r.back()) >= 0xC0) r.pop_back(); }
  return r;
}
}  // namespace

const std::string& Veste::di(const std::string& voce) const { static const std::string niente; const auto i = v.find(voce); return i == v.end() ? niente : i->second; }
int Veste::numero(const std::string& voce) const { return std::clamp(std::atoi(di(voce).c_str()), 0, 9999); }
void Veste::metti(const std::string& voce, const std::string& valore) {
  const std::string q = pulito(valore);
  if (q.empty() || !buona(voce)) v.erase(voce); else if (v.size() < VOCI || v.count(voce)) v[voce] = q;
}
std::string Veste::chiave(bool con_tinta) const {
  std::string s;
  for (const auto& [k, q] : v) if (con_tinta || (k != "tinta" && k != "riflesso")) s += k + "=" + q + ";";
  return s;
}

std::string scrivi_veste(const VesteScritta& q) {
  std::string s = "# Una veste di Stunts. Si può copiare, mandare e incollare: cambia solo come si vede l'auto.\n";
  const auto metti = [&](const std::string& k, const std::string& v) { if (!v.empty()) s += k + " " + v + "\n"; };
  metti("auto", q.auto_); metti("nome", pulito(q.nome));
  std::string nota;
  for (const char c : q.nota) nota += static_cast<unsigned char>(c) < 32 ? ' ' : c;
  metti("nota", nota.substr(0, 160));
  for (const auto& [k, v] : q.a.v) metti(k, v);
  return s;
}

VesteScritta leggi_veste(const std::string& testo, const std::string& dove) {
  VesteScritta q;
  std::istringstream f(testo.substr(0, 20000));
  std::string l;
  int righe = 0;
  while (std::getline(f, l)) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    if (const auto a = l.find_first_not_of(" \t"); a == std::string::npos || l[a] == '#') continue; else l.erase(0, a);
    const size_t k = l.find_first_of(" \t");
    const std::string n = l.substr(0, k), v = k == std::string::npos ? "" : l.substr(k + 1);
    ++righe;
    if (n == "auto") q.auto_ = pulito(v); else if (n == "nome") q.nome = pulito(v); else if (n == "nota") q.nota = v.substr(0, 160);
    else if (buona(n)) q.a.metti(n, v);
  }
  if (!righe || (q.auto_.empty() && q.nome.empty())) throw std::runtime_error(dove + " non c'è una veste");
  return q;
}

Veste veste_da_parole(const std::string& s) {
  Veste a;
  std::istringstream i(s);
  std::string t;
  while (i >> t) if (const auto u = t.find('='); u != std::string::npos) { std::string v = t.substr(u + 1); std::replace(v.begin(), v.end(), '_', ' '); a.metti(t.substr(0, u), v); }
  return a;
}

Scheda vestita(Scheda s, const Veste& v) {
  s.veste = v;
  if (s.colore_serie.empty()) s.colore_serie = s.colore;
  // il colore della carrozzeria porta con sé la finitura: "rosso/metallizzata" oppure "#102030/cangiante/#a0ff20"
  std::string c = v.di("tinta").empty() ? s.colore_serie : v.di("tinta");
  if (!v.di("finitura").empty()) c += "/" + v.di("finitura") + (v.di("riflesso").empty() ? "" : "/" + v.di("riflesso"));
  s.colore = c;
  return s;
}

}  // namespace nucleo
