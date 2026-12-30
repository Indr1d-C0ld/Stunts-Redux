#include "nucleo/replay.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

#include "nucleo/pacco.hpp"

namespace nucleo {
namespace {
const Pacco::Limiti LIMITI{12, 24u << 20, 48u << 20};
std::string riga(std::string s) {                  // una voce sta in una riga sola, e non è lunga
  for (auto& c : s) if (static_cast<unsigned char>(c) < 32) c = ' ';
  if (s.size() > 160) { s.resize(160); while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back(); if (!s.empty() && static_cast<unsigned char>(s.back()) >= 0xC0) s.pop_back(); }
  return s;
}
const std::string* voce(const Pacco& p, const std::string& nome) { for (const auto& v : p.voci) if (v.nome == nome) return &v.dati; return nullptr; }
Pacco apri(const std::string& byte, const std::string& solo = "") {
  try { return Pacco::apri(byte, LIMITI, solo); } catch (const std::exception&) { throw std::runtime_error("non è un replay, oppure è rovinato"); }
}
CartaReplay carta_di(const Pacco& p) {
  const std::string* t = voce(p, "gara.txt");
  if (!t) throw std::runtime_error("non è un replay: manca gara.txt");
  CartaReplay c = CartaReplay::leggi(*t);
  c.con_pista = voce(p, "pista.trk") != nullptr;
  return c;
}
}  // namespace

std::string CartaReplay::testo() const {
  std::string s = "# Una gara di Stunts, registrata. Trascina il file sulla finestra del gioco per rivederla.\n";
  char b[64];
  const auto metti = [&](const char* k, const std::string& v) { if (!v.empty()) s += std::string(k) + " " + riga(v) + "\n"; };
  const auto numero = [&](const char* k, double v) { std::snprintf(b, sizeof b, "%.3f", v); for (char* c = b; *c; ++c) if (*c == ',') *c = '.'; metti(k, b); };
  metti("formato", std::to_string(meteo.asciutto() ? 1 : FORMATO)); metti("versione", versione);
  metti("nome", nome); metti("data", data);
  metti("pista", pista); metti("titolo", titolo);
  std::snprintf(b, sizeof b, "%08x", firma); metti("firma", b);
  metti("auto", auto_); metti("nome_auto", nome_auto); metti("chiave_auto", chiave_auto); metti("impronta_auto", impronta_auto); metti("assetto", assetto);
  if (!pilota.empty()) { metti("pilota", pilota); metti("nome_pilota", nome_pilota); metti("auto_sua", sua); metti("nome_auto_sua", nome_sua); metti("impronta_auto_sua", impronta_sua); metti("seme", std::to_string(seme)); metti("esito", vinta ? "vinta" : persa ? "persa" : "nessuno"); }
  numero("tempo", tempo); numero("penalita", penalita); numero("massima", massima); metti("rimesse", std::to_string(rimesse)); numero("durata", durata);
  if (meteo.che != Meteo::Che::sereno) metti("tempo_che_fa", nucleo::chiave(meteo.che));
  if (meteo.ora != Meteo::Ora::solita) metti("ora", nucleo::chiave(meteo.ora));
  if (ripresa) metti("ripresa", "1");
  if (dimostrazione) metti("dimostrazione", "1");
  std::snprintf(b, sizeof b, "%016llx", impronta); metti("impronta", b);
  return s;
}

CartaReplay CartaReplay::leggi(const std::string& testo) {
  CartaReplay c;
  std::istringstream f(testo.substr(0, 20000));
  std::string l;
  int formato = 0;
  const auto numero = [](const std::string& v, double a, double b) {              // col punto, qualunque sia la lingua del sistema
    std::istringstream q(v); q.imbue(std::locale::classic());
    double x = 0; if (!(q >> x) || !(x >= a && x <= b)) throw std::runtime_error("un numero del replay non ha senso: " + v.substr(0, 40));
    return x;
  };
  while (std::getline(f, l)) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    if (l.empty() || l[0] == '#') continue;
    const size_t k = l.find(' ');
    if (k == std::string::npos) continue;
    const std::string n = l.substr(0, k), v = riga(l.substr(k + 1));
    if (n == "formato") formato = static_cast<int>(numero(v, 0, 1e6)); else if (n == "versione") c.versione = v; else if (n == "nome") c.nome = v; else if (n == "data") c.data = v;
    else if (n == "pista") c.pista = chiave_pista(v); else if (n == "titolo") c.titolo = v; else if (n == "firma") c.firma = static_cast<std::uint32_t>(std::strtoul(v.c_str(), nullptr, 16));
    else if (n == "auto") c.auto_ = v; else if (n == "nome_auto") c.nome_auto = v; else if (n == "chiave_auto") c.chiave_auto = v; else if (n == "impronta_auto") c.impronta_auto = v; else if (n == "assetto") c.assetto = v;
    else if (n == "pilota") c.pilota = v; else if (n == "nome_pilota") c.nome_pilota = v; else if (n == "auto_sua") c.sua = v; else if (n == "nome_auto_sua") c.nome_sua = v; else if (n == "impronta_auto_sua") c.impronta_sua = v;
    else if (n == "seme") c.seme = static_cast<unsigned>(std::strtoul(v.c_str(), nullptr, 10)); else if (n == "esito") { c.vinta = v == "vinta"; c.persa = v == "persa"; }
    else if (n == "tempo") c.tempo = numero(v, 0, 1e5); else if (n == "penalita") c.penalita = numero(v, 0, 1e5); else if (n == "massima") c.massima = numero(v, -2000, 2000); else if (n == "rimesse") c.rimesse = static_cast<int>(numero(v, 0, 1e6)); else if (n == "durata") c.durata = numero(v, 0, 1e5);
    else if (n == "tempo_che_fa") { if (!nucleo::leggi(v, c.meteo.che)) throw std::runtime_error("non so che tempo è: " + v.substr(0, 30)); } else if (n == "ora") nucleo::leggi(v, c.meteo.ora);
    else if (n == "ripresa") c.ripresa = v == "1"; else if (n == "dimostrazione") c.dimostrazione = v == "1"; else if (n == "impronta") c.impronta = std::strtoull(v.c_str(), nullptr, 16);
  }
  if (formato == 0 || c.pista.empty() || c.auto_.empty()) throw std::runtime_error("non è un replay: gara.txt non dice pista e auto");
  if (formato > FORMATO) throw std::runtime_error("questo replay è di una versione più nuova del gioco");
  if (c.titolo.empty()) c.titolo = c.pista;
  if (c.nome_auto.empty()) c.nome_auto = c.auto_;
  if (c.chiave_auto.empty()) c.chiave_auto = c.auto_;
  return c;
}

std::string Replay::file() const {
  Pacco p;
  p.voci.push_back({"gara.txt", carta.testo()});
  if (!assetto.empty()) p.voci.push_back({"assetto.txt", assetto});
  if (!veste.empty()) p.voci.push_back({"veste.txt", veste});
  p.voci.push_back({"comandi.bin", nastro.byte()});
  p.voci.push_back({"traccia.bin", mia.byte()});
  if (!sua.vuota()) p.voci.push_back({"avversario.bin", sua.byte()});
  if (!trk.empty()) p.voci.push_back({"pista.trk", {trk.begin(), trk.end()}});
  return p.zip();
}

Replay Replay::leggi(const std::string& byte) {
  const Pacco p = apri(byte);
  Replay r;
  r.carta = carta_di(p);
  const std::string *c = voce(p, "comandi.bin"), *t = voce(p, "traccia.bin");
  if (!c || !t) throw std::runtime_error("al replay manca un pezzo");
  r.nastro = Nastro::leggi(*c);
  r.mia = Traccia::leggi(*t);
  if (r.mia.vuota()) throw std::runtime_error("il replay è vuoto");
  if (const auto* s = voce(p, "avversario.bin")) r.sua = Traccia::leggi(*s);
  if (r.carta.pilota.empty() != r.sua.vuota()) throw std::runtime_error("al replay manca un pezzo");
  if (const auto* a = voce(p, "assetto.txt")) r.assetto = *a;
  if (const auto* a = voce(p, "veste.txt"); a && a->size() < 20000) r.veste = *a;
  if (const auto* k = voce(p, "pista.trk")) { if (k->size() != 1802) throw std::runtime_error("la pista del replay è rovinata"); r.trk.assign(k->begin(), k->end()); }
  return r;
}
CartaReplay Replay::solo_carta(const std::string& byte) { return carta_di(apri(byte, "gara.txt")); }

}  // namespace nucleo
