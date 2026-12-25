#include "nucleo/stile.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#include "nucleo/mate.hpp"
#include "toml.hpp"

namespace nucleo {
namespace {
// il migliore dei sei in ogni voce: è Skid, tranne dove tutti fanno uguale
constexpr std::array<double, 16> MIGLIORE = {200, 150, 100, 50, 30, 20, 100, 80, 40, 175, 115, 60, 50, 150, 140, 50};
size_t di_fondo(Mat m) { return m == Mat::terra ? 1 : m == Mat::ghiaccio || m == Mat::neve ? 2 : 0; }
}  // namespace

double sorte(unsigned seme, unsigned a, unsigned b) {
  std::uint32_t h = seme * 2654435761u ^ (a * 2246822519u + 0x9e3779b9u) ^ (b * 3266489917u + 0x85ebca6bu);
  h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
  return static_cast<double>(h) / 2147483647.5 - 1;
}

size_t Stile::voce(Tipo t, Mat fondo) {
  switch (t) {
    case Tipo::curva_stretta: return 3 + di_fondo(fondo);
    case Tipo::curva_larga: case Tipo::curva_viadotto: return 6 + di_fondo(fondo);
    case Tipo::curva_sopraelevata: return 9;
    case Tipo::rampa: return 10;
    case Tipo::slalom: return 11;
    case Tipo::chiocciola: return 12;
    case Tipo::chicane: case Tipo::autostrada: return 13;
    case Tipo::giro_della_morte: return 14;
    case Tipo::tubo: case Tipo::imbocco_tubo: case Tipo::tubo_ostruito: case Tipo::avvitamento: return 15;
    default: return di_fondo(fondo);
  }
}

double Stile::impegno(Tipo t, Mat fondo) const {
  const size_t k = voce(t, fondo);
  // sul dritto contano il tetto e il piede; nelle acrobazie serve velocità, e chi ha paura non può averne di meno
  if (k < 3 || k == 10 || k >= 14) return 1;
  return std::pow(mph[k] / MIGLIORE[k], 0.75);
}

double Stile::tetto(Mat fondo, double massima_auto) const {
  // le nostre strade sono più corte e più tortuose di quelle disegnate per il motore del 1990: 0,72 riporta le velocità alla stessa scala
  return mph[di_fondo(fondo)] * 1.609344 * 0.72 * std::sqrt(massima_auto / 295) / 3.6;
}

const std::string& Stile::battuta(const std::string& quando, unsigned quale) const {
  static const std::string niente;
  const auto v = voci.find(quando);
  return v == voci.end() || v->second.empty() ? niente : v->second[quale % v->second.size()];
}

Stile leggi_stile(const std::string& f) {
  toml::table t;
  try {
    t = toml::parse_file(f);
  } catch (const toml::parse_error& e) {
    throw std::runtime_error(f + ":" + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
  }
  const auto guaio = [&](const toml::node* q, const std::string& m) { return std::runtime_error(f + (q ? ":" + std::to_string(q->source().begin.line) : std::string()) + ": " + m); };
  const auto manca = [&](const char* a, const char* b) { const auto* q = t[a][b].node(); return guaio(q ? q : t.get(a), std::string(q ? "ha il tipo sbagliato [" : "manca [") + a + "] " + b); };
  const auto n = [&](const char* a, const char* b, double da = 0, double fino = 1) {
    const auto v = t[a][b].value<double>();
    if (!v) throw manca(a, b);
    if (!(*v >= da && *v <= fino)) { char m[96]; std::snprintf(m, sizeof m, " = %.6g: deve stare fra %.6g e %.6g", *v, da, fino); throw guaio(t[a][b].node(), std::string("[") + a + "] " + b + m); }
    return *v;
  };
  const auto buono = [&](const toml::node* q, const std::string& v, size_t massimo) { if (v.empty() || v.size() > massimo) throw guaio(q, "un testo va da 1 a " + std::to_string(massimo) + " lettere"); for (const char c : v) if (static_cast<unsigned char>(c) < 32) throw guaio(q, "un testo contiene caratteri che non si vedono"); return v; };
  const auto s = [&](const char* a, const char* b, size_t massimo = 64) { const auto v = t[a][b].value<std::string>(); if (!v) throw manca(a, b); return buono(t[a][b].node(), *v, massimo); };
  const auto testi = [&](const char* a, const char* b, size_t massimo = 160) {
    std::vector<std::string> r;
    if (const auto* v = t[a][b].as_array()) for (const auto& x : *v) { const auto q = x.value<std::string>(); if (!q) throw guaio(&x, std::string("[") + a + "] " + b + ": solo testi fra virgolette"); r.push_back(buono(&x, *q, massimo)); }
    if (r.empty() || r.size() > 40) throw manca(a, b);
    return r;
  };
  Stile p;
  p.id = s("identita", "id"); p.nome = s("identita", "nome"); p.soprannome = s("identita", "soprannome"); p.esperienza = s("identita", "esperienza");
  p.forte = s("identita", "forte"); p.debole = s("identita", "debole");
  if (p.id.size() > 8 || !std::all_of(p.id.begin(), p.id.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); })) throw guaio(t["identita"]["id"].node(), "[identita] id: da 1 a 8 lettere maiuscole o cifre");
  p.numero = static_cast<int>(n("identita", "numero", 1, 9)); p.eta = static_cast<int>(n("identita", "eta", 14, 120));
  p.profilo = testi("identita", "profilo"); p.colori = testi("identita", "colori");
  size_t k = 0;
  for (const char* c : {"rettilineo", "curva_stretta", "curva_larga"}) {
    const auto* v = t["originale"][c].as_array();
    if (!v || v->size() != 3) throw manca("originale", c);
    for (const auto& x : *v) p.mph[k++] = x.value_or(0.0);
  }
  for (const char* c : {"parabolica", "rampa", "slalom", "chiocciola", "chicane", "giro_della_morte", "tubo"}) p.mph[k++] = n("originale", c, 1, 250);
  for (const double v : p.mph) if (!(v >= 1 && v <= 250)) throw guaio(t.get("originale"), "[originale]: una velocità è fuori da 1..250 miglia orarie");
  p.margine = n("guida", "margine", 0.4, 1.1); p.costanza = n("guida", "costanza"); p.reazione = n("guida", "reazione", 0.05, 3);
  p.corpo_a_corpo = n("guida", "corpo_a_corpo"); p.difesa = n("guida", "difesa");
  if (t.get("veste")) {                            // facoltativa: [veste] voci = "livrea=strisce seconda=nero numero=6"
    p.veste = veste_da_parole(s("veste", "voci", 400));
    p.veste.metti("tinta", ""); p.veste.metti("riflesso", "");      // il colore lo decidono i suoi colori, e quello di chi gioca
  }
  for (const char* c : {"via", "sorpassa", "superato", "contatto", "incidente", "vince", "perde"}) p.voci[c] = testi("voci", c);
  return p;
}

std::vector<Stile> leggi_piloti(const std::string& cartella) {
  std::vector<Stile> v;
  for (const auto& e : std::filesystem::directory_iterator(cartella)) if (e.path().extension() == ".toml") v.push_back(leggi_stile(e.path().string()));
  std::sort(v.begin(), v.end(), [](const Stile& a, const Stile& b) { return a.numero < b.numero; });
  return v;
}

std::vector<Stile> leggi_piloti(const Strati& dati) {
  std::vector<Stile> v;
  for (const auto& f : dati.elenco("piloti", ".toml")) { v.push_back(leggi_stile(f.percorso)); v.back().origine = f.di; }
  std::stable_sort(v.begin(), v.end(), [](const Stile& a, const Stile& b) { return a.numero < b.numero; });
  return v;
}

std::string Stile::impronta() const {
  std::string d;
  char b[32];
  for (const double v : mph) { std::snprintf(b, sizeof b, "%.9g ", v); d += b; }
  for (const double v : {margine, costanza, reazione, corpo_a_corpo, difesa}) { std::snprintf(b, sizeof b, "%.9g ", v); d += b; }
  return impronta_breve(d);
}

}  // namespace nucleo
