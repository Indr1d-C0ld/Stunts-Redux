#include "nucleo/bozza.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>

namespace nucleo {
namespace {
constexpr double C = CELLA;
using Q = std::array<std::uint8_t, 4>;
constexpr Q NO{0, 0, 0, 0};
constexpr Q piu(Q q, int n) { for (auto& c : q) c = static_cast<std::uint8_t>(c + n); return q; }
constexpr Q STRETTA{0x07, 0x09, 0x08, 0x06}, LARGA{0x0B, 0x0D, 0x0C, 0x0A}, BIVIO_S{0x4B, 0x4E, 0x4D, 0x4C}, BIVIO_D{0x4F, 0x52, 0x51, 0x50}, CASA{0x9B, 0x9E, 0x9C, 0x9D};
constexpr std::uint8_t PIANO_ = 1, PENDIO = 2, ACQUA_ = 4;

struct Casuale {                                   // sempre la stessa pista dallo stesso seme, su ogni macchina
  std::uint32_t s;
  std::uint32_t n() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  int fino(int k) { return static_cast<int>(n() % static_cast<unsigned>(std::max(1, k))); }
  double u() { return n() / 4294967296.0; }
};
constexpr int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};           // nord, est, sud, ovest
bool paesaggio(std::uint8_t c) { return c >= 0x97 && c <= 0xB2; }
bool e_strada(std::uint8_t c) { return c > 0 && c < 0x97 ? true : c >= 0xB3 && c <= 0xB5; }
bool e_traguardo(std::uint8_t c) { return c == 0x01 || (c >= 0x86 && c <= 0x89) || (c >= 0x93 && c <= 0x96) || (c >= 0xB3 && c <= 0xB5); }
// i quattro angoli di una cella di colle, bit: 1 SO, 2 SE, 4 NE, 8 NO
constexpr int angoli(int t) { constexpr int A[19] = {0, 0, 0, 0, 0, 0, 15, 12, 9, 3, 6, 8, 1, 2, 4, 13, 11, 7, 14}; return t >= 0 && t < 19 ? A[t] : 0; }
int da_angoli(int m) { for (int t = 6; t < 19; ++t) if (angoli(t) == m) return t; return m == 0 ? 0 : -1; }
}  // namespace

const char* nome(Gruppo g) { static constexpr const char* N[] = {"strada", "curve", "in quota", "acrobazie", "bivi", "paesaggio"}; return N[static_cast<size_t>(g)]; }

const std::vector<Mattone>& mattoni() {
  using G = Gruppo;
  static const std::vector<Mattone> M = {
      {"Rettilineo", "Va in piano, sul colle e sui pendii presi dritti.", G::strada, {{{4, 5, 4, 5}, {0x0E, 0x0F, 0x0E, 0x0F}, {0x18, 0x19, 0x18, 0x19}}}, PIANO_ | PENDIO, 0, 0},
      {"Traguardo", "Uno solo per pista. Si parte nel verso della freccia.", G::strada, {{{0x01, 0xB4, 0xB3, 0xB5}, {0x86, 0x88, 0x87, 0x89}, {0x93, 0x95, 0x94, 0x96}}}, PIANO_, 1, 0},
      {"Slalom", "Due sbarramenti sfalsati: prima a destra, poi a sinistra.", G::strada, {{{0x73, 0x74, 0x73, 0x74}, NO, NO}}, PIANO_, 2, 0},
      {"Imbocco dell'autostrada", "Una strada che diventa due, con lo spartitraffico.", G::strada, {{{0x6F, 0x70, 0x71, 0x72}, NO, NO}}, PIANO_, 3, 0},
      {"Autostrada", "Due carreggiate: va fra due imbocchi.", G::strada, {{{0x6D, 0x6E, 0x6D, 0x6E}, NO, NO}}, PIANO_, 4, 0},
      {"Curva stretta", "Una cella: raggio di 31 metri.", G::curve, {{STRETTA, piu(STRETTA, 0x0A), piu(STRETTA, 0x14)}}, PIANO_, 5, 1},
      {"Curva larga", "Quattro celle: raggio di 94 metri.", G::curve, {{LARGA, piu(LARGA, 0x0A), piu(LARGA, 0x14)}}, PIANO_, 6, 1},
      {"Curva sopraelevata", "Parabolica: vuole un raccordo prima e uno dopo.", G::curve, {{{0x35, 0x37, 0x36, 0x34}, NO, NO}}, PIANO_, 7, 1},
      {"Raccordo, alto a sinistra", "Dal piano alla sopraelevata: prepara una curva a destra.", G::curve, {{{0x28, 0x29, 0x2A, 0x2B}, NO, NO}}, PIANO_, 9, 0},
      {"Raccordo, alto a destra", "Dal piano alla sopraelevata: prepara una curva a sinistra.", G::curve, {{{0x2C, 0x2D, 0x2E, 0x2F}, NO, NO}}, PIANO_, 8, 0},
      {"Rettilineo sopraelevato", "Fra due raccordi o due paraboliche.", G::curve, {{{0x31, 0x33, 0x30, 0x32}, NO, NO}}, PIANO_, 10, 2},
      {"Chicane a destra", "Una esse: esce una cella più a destra.", G::curve, {{{0x3C, 0x3F, 0x3C, 0x3F}, NO, NO}}, PIANO_, 12, 0},
      {"Chicane a sinistra", "Una esse: esce una cella più a sinistra.", G::curve, {{{0x3E, 0x3D, 0x3E, 0x3D}, NO, NO}}, PIANO_, 11, 0},
      {"Rampa", "Sale di un piano. Senza niente dopo, è un trampolino.", G::quota, {{{0x26, 0x24, 0x27, 0x25}, NO, NO}}, PIANO_ | PENDIO, 13, 0},
      {"Rampa strallata", "La stessa rampa, con antenne e tiranti.", G::quota, {{{0x3A, 0x38, 0x3B, 0x39}, NO, NO}}, PIANO_ | PENDIO, 14, 0},
      {"Rampa murata", "La stessa rampa, piena sotto.", G::quota, {{{0x61, 0x5F, 0x62, 0x60}, NO, NO}}, PIANO_, 15, 0},
      {"Viadotto", "Strada al primo piano. Sull'acqua è l'unica che regge.", G::quota, {{{0x22, 0x23, 0x22, 0x23}, NO, NO}}, PIANO_ | ACQUA_, 16, 0},
      {"Viadotto senza pilone", "Per lasciare libero ciò che sta sotto.", G::quota, {{{0x67, 0x68, 0x67, 0x68}, NO, NO}}, PIANO_ | ACQUA_, 17, 0},
      {"Viadotto murato", "Pieno fino a terra.", G::quota, {{{0x63, 0x64, 0x63, 0x64}, NO, NO}}, PIANO_, 18, 0},
      {"Viadotto sopra una strada", "Sotto ne passa un'altra, di traverso.", G::quota, {{{0x65, 0x66, 0x65, 0x66}, NO, NO}}, PIANO_, 19, 0},
      {"Curva in quota", "Quattro celle al primo piano, anche sull'acqua.", G::quota, {{{0x6A, 0x6C, 0x6B, 0x69}, NO, NO}}, PIANO_ | ACQUA_, 20, 1},
      {"Chiocciola a destra", "Un giro completo salendo di un piano.", G::quota, {{{0x75, 0x78, 0x77, 0x76}, NO, NO}}, PIANO_, 22, 0},
      {"Chiocciola a sinistra", "Un giro completo salendo di un piano.", G::quota, {{{0x79, 0x7C, 0x7B, 0x7A}, NO, NO}}, PIANO_, 21, 0},
      {"Giro della morte", "Vuole slancio: almeno tre celle dritte prima.", G::acrobazie, {{{0x40, 0x41, 0x40, 0x41}, NO, NO}}, PIANO_, 23, 0},
      {"Avvitamento", "La strada gira su se stessa. Prima, un rettilineo lungo.", G::acrobazie, {{{0x55, 0x56, 0x55, 0x56}, NO, NO}}, PIANO_, 24, 0},
      {"Imbocco del tubo", "Da strada a tubo. Ne serve uno anche per uscire.", G::acrobazie, {{{0x46, 0x49, 0x47, 0x48}, NO, NO}}, PIANO_, 25, 0},
      {"Tubo", "Si può correre anche sulle pareti.", G::acrobazie, {{{0x44, 0x45, 0x44, 0x45}, NO, NO}}, PIANO_, 26, 0},
      {"Tubo ostruito", "Un blocco in mezzo: si passa sulla parete.", G::acrobazie, {{{0x53, 0x54, 0x53, 0x54}, NO, NO}}, PIANO_, 27, 0},
      {"Galleria", "Un rettilineo coperto.", G::acrobazie, {{{0x42, 0x43, 0x42, 0x43}, NO, NO}}, PIANO_, 28, 0},
      {"Incrocio", "Due strade che si tagliano: si va sempre dritti.", G::bivi, {{{0x4A, 0x4A, 0x4A, 0x4A}, {0x7D, 0x7D, 0x7D, 0x7D}, {0x8A, 0x8A, 0x8A, 0x8A}}}, PIANO_, 29, 0},
      {"Bivio stretto a sinistra", "Dritto o a sinistra, in una cella.", G::bivi, {{BIVIO_S, piu(BIVIO_S, 0x33), piu(BIVIO_S, 0x40)}}, PIANO_, 31, 0},
      {"Bivio stretto a destra", "Dritto o a destra, in una cella.", G::bivi, {{BIVIO_D, piu(BIVIO_D, 0x33), piu(BIVIO_D, 0x40)}}, PIANO_, 30, 0},
      {"Bivio largo a sinistra", "Dritto o a sinistra, in quattro celle.", G::bivi, {{{0x57, 0x5A, 0x59, 0x58}, NO, NO}}, PIANO_, 33, 0},
      {"Bivio largo a destra", "Dritto o a destra, in quattro celle.", G::bivi, {{{0x5B, 0x5E, 0x5D, 0x5C}, NO, NO}}, PIANO_, 32, 0},
      {"Palme", "", G::paesaggio, {{{0x97, 0x97, 0x97, 0x97}, NO, NO}}, PIANO_, 34, 0},
      {"Cactus", "", G::paesaggio, {{{0x98, 0x98, 0x98, 0x98}, NO, NO}}, PIANO_, 35, 0},
      {"Alberi", "", G::paesaggio, {{{0x99, 0x99, 0x99, 0x99}, NO, NO}}, PIANO_, 36, 0},
      {"Campo da tennis", "", G::paesaggio, {{{0x9A, 0x9A, 0x9A, 0x9A}, NO, NO}}, PIANO_, 37, 0},
      {"Distributore", "", G::paesaggio, {{CASA, NO, NO}}, PIANO_, 38, 0},
      {"Fienile", "", G::paesaggio, {{piu(CASA, 4), NO, NO}}, PIANO_, 39, 0},
      {"Palazzo di uffici", "Ogni palazzo ha la sua altezza.", G::paesaggio, {{piu(CASA, 8), NO, NO}}, PIANO_, 40, 0},
      {"Mulino a vento", "Le pale girano.", G::paesaggio, {{piu(CASA, 12), NO, NO}}, PIANO_, 41, 0},
      {"Barca", "Sull'acqua, o tirata in secca.", G::paesaggio, {{piu(CASA, 16), NO, NO}}, PIANO_ | ACQUA_, 42, 0},
      {"Ristorante", "", G::paesaggio, {{piu(CASA, 20), NO, NO}}, PIANO_, 43, 0},
  };
  return M;
}

std::uint8_t Posa::codice() const { return mattone < 0 ? std::uint8_t{0} : mattoni()[static_cast<size_t>(mattone)].codici[static_cast<size_t>(fondo)][static_cast<size_t>(quarti & 3)]; }

Posa posa_di(std::uint8_t c) {
  static const auto TAVOLA = [] {
    std::array<Posa, 256> t{};
    const auto& m = mattoni();
    for (size_t i = 0; i < m.size(); ++i) for (int f = 0; f < 3; ++f) for (int q = 3; q >= 0; --q) if (const auto k = m[i].codici[static_cast<size_t>(f)][static_cast<size_t>(q)]) t[k] = {static_cast<int>(i), q, f};
    return t;
  }();
  return c ? TAVOLA[c] : Posa{};
}
std::uint8_t girato(std::uint8_t c, int quarti) { Posa p = posa_di(c); if (p.mattone < 0) return c; p.quarti = (p.quarti + quarti) & 3; return p.codice(); }
std::uint8_t specchiato(std::uint8_t c) {
  Posa p = posa_di(c);
  if (p.mattone < 0) return c;
  const Mattone& m = mattoni()[static_cast<size_t>(p.mattone)];
  p.mattone = m.specchio;
  p.quarti = ((m.regola == 0 ? 0 : m.regola == 1 ? 3 : 2) - p.quarti + 4) & 3;
  return p.codice();
}
int terreno_girato(int t, int quarti) {
  static constexpr int G[19] = {0, 1, 5, 2, 3, 4, 6, 10, 7, 8, 9, 14, 11, 12, 13, 18, 15, 16, 17};
  if (t < 0 || t > 18) return t;
  for (int i = 0; i < (quarti & 3); ++i) t = G[t];
  return t;
}
int terreno_specchiato(int t) { static constexpr int S[19] = {0, 1, 3, 2, 5, 4, 6, 7, 10, 9, 8, 14, 13, 12, 11, 18, 17, 16, 15}; return t < 0 || t > 18 ? t : S[t]; }

const std::vector<Bocca>& bocche(std::uint8_t c, int terreno) {
  thread_local std::map<int, std::vector<Bocca>> memoria;
  if (terreno < 7 || terreno > 10) terreno = 0;    // solo il pendio cambia la forma della strada
  const int chiave = c * 32 + terreno;
  if (const auto i = memoria.find(chiave); i != memoria.end()) return i->second;
  std::vector<Bocca> b;
  if (e_strada(c)) {
    const Pista p = Pista::pezzo(c, terreno);
    const int f = Pista::ingombro(c);
    const Vec3 o{(f & 2 ? 1.0 : 0.5) * C, 0, (f & 1 ? 0.0 : 0.5) * C};
    for (const Tratto& t : p.tratti)
      for (const bool capo : {true, false}) {
        const auto& s = capo ? t.sez.front() : t.sez.back();
        const Vec3 v = normale(cross(s.d, s.a));
        b.push_back({s.c + o, capo ? -v : v, t.alto, capo ? -s.d.y : s.d.y});
      }
  }
  return memoria[chiave] = std::move(b);
}

// ---- ritagli -------------------------------------------------------------------------------------------------------
namespace {
// dove finisce la cella principale di un pezzo quando la sua impronta cambia posto: quella a nord-ovest
Cella principale(const std::vector<Cella>& v) { Cella m = v[0]; for (const auto& c : v) { m.x = std::min(m.x, c.x); m.z = std::max(m.z, c.z); } return m; }
}  // namespace
void Ritaglio::gira() {
  for (auto& v : pezzi) {
    auto celle = Bozza::impronta(v.codice, v.x, v.z);
    for (auto& c : celle) c = {c.z, w - 1 - c.x};
    const Cella m = principale(celle);
    v = {girato(v.codice, 1), m.x, m.z};
  }
  if (!terreno.empty()) {
    std::vector<std::uint8_t> t(terreno.size());
    for (int z = 0; z < h; ++z) for (int x = 0; x < w; ++x) t[static_cast<size_t>((w - 1 - x) * h + z)] = static_cast<std::uint8_t>(terreno_girato(terreno[static_cast<size_t>(z * w + x)], 1));
    terreno = std::move(t);
  }
  std::swap(w, h);
}
void Ritaglio::specchia() {
  for (auto& v : pezzi) {
    auto celle = Bozza::impronta(v.codice, v.x, v.z);
    for (auto& c : celle) c.x = w - 1 - c.x;
    const Cella m = principale(celle);
    v = {specchiato(v.codice), m.x, m.z};
  }
  if (!terreno.empty()) for (int z = 0; z < h; ++z) {
    const auto r = terreno.begin() + z * w;
    std::reverse(r, r + w);
    for (int x = 0; x < w; ++x) r[x] = static_cast<std::uint8_t>(terreno_specchiato(r[x]));
  }
}
std::string Ritaglio::testo() const {
  std::ostringstream o;
  o << "stampo " << nome << "\nmisure " << w << ' ' << h << '\n';
  for (const auto& v : pezzi) o << "pezzo " << std::hex << static_cast<int>(v.codice) << std::dec << ' ' << v.x << ' ' << v.z << '\n';
  if (!terreno.empty()) { o << "terreno"; for (const auto t : terreno) o << ' ' << static_cast<int>(t); o << '\n'; }
  return o.str();
}
bool Ritaglio::leggi(const std::string& testo, Ritaglio& r) {
  r = {};
  std::istringstream f(testo);
  std::string riga;
  while (std::getline(f, riga)) {
    if (!riga.empty() && riga.back() == '\r') riga.pop_back();
    if (riga.empty() || riga[0] == '#') continue;
    std::istringstream l(riga);
    std::string k; l >> k;
    if (k == "stampo") { std::getline(l >> std::ws, r.nome); }
    else if (k == "misure") { l >> r.w >> r.h; if (!l || r.w < 1 || r.h < 1 || r.w > LATO || r.h > LATO) return false; }
    else if (k == "pezzo") {
      int c = 0, x = 0, z = 0; l >> std::hex >> c >> std::dec >> x >> z;
      if (!l || c < 1 || c > 0xB5 || posa_di(static_cast<std::uint8_t>(c)).mattone < 0) return false;
      for (const auto& q : Bozza::impronta(static_cast<std::uint8_t>(c), x, z)) if (q.x < 0 || q.z < 0 || q.x >= r.w || q.z >= r.h) return false;
      r.pezzi.push_back({static_cast<std::uint8_t>(c), x, z});
    }
    else if (k == "terreno") { int t = 0; while (l >> t) { if (t < 0 || t > 18) return false; r.terreno.push_back(static_cast<std::uint8_t>(t)); } if (r.terreno.size() != static_cast<size_t>(r.w * r.h)) return false; }
  }
  return r.w > 0 && (!r.pezzi.empty() || !r.terreno.empty());
}

// ---- file e codice -------------------------------------------------------------------------------------------------
Bozza Bozza::da_trk(const std::vector<std::uint8_t>& d) {
  if (d.size() < 1802) throw std::runtime_error("una pista di Stunts è di 1802 byte, qui sono " + std::to_string(d.size()));
  Bozza b;
  b.scenario = d[900] < 5 ? d[900] : 0;
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) {
    b.celle[n_di(x, z)] = d[n_di(x, z)];
    const auto t = d[static_cast<size_t>(901 + (LATO - 1 - z) * LATO + x)];
    b.terreni[n_di(x, z)] = t > 18 ? std::uint8_t{0} : t;
  }
  return b;
}
std::vector<std::uint8_t> Bozza::trk() const {
  std::vector<std::uint8_t> d(1802, 0);
  d[900] = static_cast<std::uint8_t>(scenario);
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) { d[n_di(x, z)] = celle[n_di(x, z)]; d[static_cast<size_t>(901 + (LATO - 1 - z) * LATO + x)] = terreni[n_di(x, z)]; }
  return d;
}

namespace {
std::uint32_t crc(const std::vector<std::uint8_t>& d, size_t n) {
  std::uint32_t c = ~0u;
  for (size_t i = 0; i < n; ++i) { c ^= d[i]; for (int k = 0; k < 8; ++k) c = c & 1 ? (c >> 1) ^ 0xEDB88320u : c >> 1; }
  return ~c;
}
constexpr char ALFABETO[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
constexpr const char* MARCA = "STUNTS1.";
// Un codificatore aritmetico adattivo, un bit alla volta: ogni cella si prevede guardando quella a ovest e quella a sud.
struct Stima { std::uint16_t p[8][256]; Stima() { for (auto& c : p) std::fill(std::begin(c), std::end(c), std::uint16_t{1024}); } };        // su 2048
struct Scrive {
  std::vector<std::uint8_t> o;
  std::uint64_t basso = 0; std::uint32_t largo = ~0u; std::uint8_t tasca = 0; std::uint64_t quanti = 1;
  void versa() {
    if (static_cast<std::uint32_t>(basso) < 0xFF000000u || (basso >> 32)) {
      const auto riporto = static_cast<std::uint8_t>(basso >> 32);
      do { o.push_back(static_cast<std::uint8_t>(tasca + riporto)); tasca = 0xFF; } while (--quanti);
      tasca = static_cast<std::uint8_t>(basso >> 24);
    }
    ++quanti; basso = (basso & 0x00FFFFFFu) << 8;
  }
  void bit(std::uint16_t& p, int b) {
    const std::uint32_t t = (largo >> 11) * p;
    if (b) { basso += t; largo -= t; p = static_cast<std::uint16_t>(p - (p >> 4)); } else { largo = t; p = static_cast<std::uint16_t>(p + ((2048 - p) >> 4)); }
    while (largo < (1u << 24)) { largo <<= 8; versa(); }
  }
  void byte(std::uint16_t* p, int v) { for (int m = 1, i = 7; i >= 0; --i) { const int b = (v >> i) & 1; bit(p[m], b); m = m * 2 + b; } }
  void fine() { for (int i = 0; i < 5; ++i) versa(); while (o.size() > 1 && o.back() == 0) o.pop_back(); }
};
struct Legge {
  const std::vector<std::uint8_t>& d; size_t i, fine;
  std::uint32_t codice = 0, largo = ~0u;
  std::uint32_t uno() { return i < fine ? d[i++] : 0u; }                  // gli zeri in fondo non si scrivono
  Legge(const std::vector<std::uint8_t>& v, size_t da, size_t a) : d(v), i(da), fine(a) { for (int k = 0; k < 5; ++k) codice = codice << 8 | uno(); }
  int bit(std::uint16_t& p) {
    const std::uint32_t t = (largo >> 11) * p;
    int b = 0;
    if (codice >= t) { codice -= t; largo -= t; p = static_cast<std::uint16_t>(p - (p >> 4)); b = 1; } else { largo = t; p = static_cast<std::uint16_t>(p + ((2048 - p) >> 4)); }
    while (largo < (1u << 24)) { largo <<= 8; codice = codice << 8 | uno(); }
    return b;
  }
  int byte(std::uint16_t* p) { int m = 1; while (m < 256) m = m * 2 + bit(p[m]); return m - 256; }
};
int vicini(const std::uint8_t* d, int k, bool suolo) {
  const auto classe = [&](int v) { return suolo ? (v == 0 ? 0 : v == 1 ? 1 : v == 6 ? 2 : 3) : v == 0 ? 0 : v < 0x97 ? 1 : v < 0xFD ? 2 : 3; };
  const int o = k % LATO ? classe(d[k - 1]) : 0, s = k >= LATO ? classe(d[k - LATO]) : 0;
  return o * 2 + (s != 0);
}
std::string pulito(std::string s, size_t massimo) {                                          // niente a capo né caratteri di controllo, e non si taglia una lettera accentata a metà
  for (auto& c : s) if (static_cast<unsigned char>(c) < 32 || c == 127) c = ' ';
  if (s.size() > massimo) { while (massimo > 0 && (static_cast<unsigned char>(s[massimo]) & 0xC0) == 0x80) --massimo; s.resize(massimo); }
  return s;
}
}  // namespace

std::uint32_t Bozza::firma() const { const auto d = trk(); return crc(d, d.size()); }

std::string Bozza::codice() const {
  // scenario, titolo, autore, celle e terreno compressi, quattro byte di controllo; tutto in base 64
  std::vector<std::uint8_t> d{static_cast<std::uint8_t>(scenario)};
  for (const auto& t : {pulito(titolo, 60), pulito(autore, 40)}) { d.push_back(static_cast<std::uint8_t>(t.size())); d.insert(d.end(), t.begin(), t.end()); }
  Scrive w;
  for (const bool suolo : {false, true}) {
    const auto stima = std::make_unique<Stima>();
    const std::uint8_t* q = suolo ? terreni.data() : celle.data();
    for (int k = 0; k < LATO * LATO; ++k) w.byte(stima->p[vicini(q, k, suolo)], q[k]);
  }
  w.fine();
  d.insert(d.end(), w.o.begin(), w.o.end());
  const auto c = crc(d, d.size());
  for (int i = 0; i < 4; ++i) d.push_back(static_cast<std::uint8_t>(c >> (8 * i)));
  std::string o = MARCA;
  for (size_t i = 0; i < d.size(); i += 3) {
    const unsigned v = static_cast<unsigned>(d[i] << 16) | (i + 1 < d.size() ? static_cast<unsigned>(d[i + 1] << 8) : 0u) | (i + 2 < d.size() ? d[i + 2] : 0u);
    const int quante = i + 2 < d.size() ? 4 : i + 1 < d.size() ? 3 : 2;
    for (int k = 0; k < quante; ++k) o += ALFABETO[(v >> (18 - 6 * k)) & 63];
  }
  return o;
}
bool Bozza::da_codice(const std::string& testo, Bozza& b) {
  const size_t m = testo.find(MARCA);
  if (m == std::string::npos) return false;
  std::vector<std::uint8_t> d;
  unsigned v = 0; int bit = 0;
  for (size_t i = m + 8; i < testo.size(); ++i) {
    const char c = testo[i];
    if (c == '\n' || c == '\r') continue;          // i messaggi vanno a capo dove vogliono
    const char* q = c ? std::find(ALFABETO, ALFABETO + 64, c) : ALFABETO + 64;
    if (q == ALFABETO + 64) break;
    v = (v << 6) | static_cast<unsigned>(q - ALFABETO); bit += 6;
    if (bit >= 8) { bit -= 8; d.push_back(static_cast<std::uint8_t>(v >> bit)); v &= (1u << bit) - 1; }
    if (d.size() > 3000) return false;
  }
  // dopo il codice può seguire altro testo attaccato: si prova dalla fine finché il controllo torna
  for (size_t n = d.size(); n > 10; --n) {
    std::uint32_t c = 0;
    for (int i = 0; i < 4; ++i) c |= static_cast<std::uint32_t>(d[n - 4 + static_cast<size_t>(i)]) << (8 * i);
    if (crc(d, n - 4) != c) continue;
    Bozza r;
    r.scenario = d[0] < 5 ? d[0] : 0;
    size_t i = 1;
    for (std::string* t : {&r.titolo, &r.autore}) { const size_t l = d[i++]; if (i + l >= n - 4) return false; *t = pulito(std::string(d.begin() + static_cast<long>(i), d.begin() + static_cast<long>(i + l)), 60); i += l; }
    Legge l(d, i, n - 4);
    for (const bool suolo : {false, true}) {
      const auto stima = std::make_unique<Stima>();
      std::uint8_t* q = suolo ? r.terreni.data() : r.celle.data();
      for (int k = 0; k < LATO * LATO; ++k) q[k] = static_cast<std::uint8_t>(l.byte(stima->p[vicini(q, k, suolo)]));
    }
    for (auto& t : r.terreni) if (t > 18) t = 0;
    b = std::move(r);
    return true;
  }
  return false;
}
std::string Bozza::scheda() const {
  std::ostringstream o;
  o << "titolo " << pulito(titolo, 60) << "\nautore " << pulito(autore, 40) << '\n';
  { std::istringstream n(note); std::string r; while (std::getline(n, r)) o << "note " << pulito(r, 200) << '\n'; }
  if (tempo_autore > 0) o << "tempo " << std::to_string(tempo_autore) << ' ' << auto_autore << '\n';
  return o.str();
}
void Bozza::leggi_scheda(const std::string& testo) {
  Bozza b;
  if (da_codice(testo, b)) { celle = b.celle; terreni = b.terreni; scenario = b.scenario; titolo = b.titolo; autore = b.autore; }
  std::istringstream f(testo);
  std::string riga;
  note.clear();
  while (std::getline(f, riga)) {
    if (!riga.empty() && riga.back() == '\r') riga.pop_back();
    const size_t t = riga.find(' ');
    if (t == std::string::npos) continue;
    const std::string k = riga.substr(0, t), v = riga.substr(t + 1);
    if (k == "titolo") titolo = pulito(v, 60); else if (k == "autore") autore = pulito(v, 40); else if (k == "note") note += (note.empty() ? "" : "\n") + pulito(v, 200);
    else if (k == "tempo") { std::istringstream l(v); double s = 0; std::string a; l >> s >> a; if (s > 0 && s < 1e5) { tempo_autore = s; auto_autore = pulito(a, 8); } }
  }
}

// ---- posa ----------------------------------------------------------------------------------------------------------
std::vector<Cella> Bozza::impronta(std::uint8_t c, int x, int z) {
  const int f = c < 0xB6 ? Pista::ingombro(c) : 0;
  std::vector<Cella> v{{x, z}};
  if (f & 2) v.push_back({x + 1, z});
  if (f & 1) v.push_back({x, z - 1});
  if (f == 3) v.push_back({x + 1, z - 1});
  return v;
}
bool Bozza::testa(int x, int z, Cella& t) const {
  const auto c = cella(x, z);
  if (c == 0) return false;
  t = c == 0xFF ? Cella{x - 1, z} : c == 0xFE ? Cella{x, z + 1} : c == 0xFD ? Cella{x - 1, z + 1} : Cella{x, z};
  if (c < 0xFD) return true;
  const auto k = cella(t.x, t.z);
  if (k > 0 && k < 0xFD) for (const auto& q : impronta(k, t.x, t.z)) if (q == Cella{x, z}) return true;
  t = {x, z};                                      // un riempitivo orfano, come se ne trovano nelle piste ritoccate a mano
  return true;
}
bool Bozza::ci_sta(std::uint8_t c, int x, int z) const {
  const Posa p = posa_di(c);
  if (p.mattone < 0) return false;
  const std::uint8_t dove = mattoni()[static_cast<size_t>(p.mattone)].dove;
  int primo = -1;
  for (const auto& q : impronta(c, x, z)) {
    if (!Pista::dentro(q.x, q.z)) return false;
    const int t = terreno(q.x, q.z);
    const bool bagnata = t >= 1 && t <= 5, colle_ = t == 6, pendio = t >= 7 && t <= 10;
    if (t > 10) return false;
    if (pendio && !((dove & PENDIO) && (t & 1) == (p.quarti & 1 ? 0 : 1))) return false;       // 7 e 9 salgono a nord e a sud
    if (bagnata && !(dove & ACQUA_)) return false;
    if (!bagnata && !(dove & PIANO_)) return false;
    const int livello = pendio ? 2 : colle_ ? 1 : 0;
    if (primo < 0) primo = livello; else if (primo != livello) return false;
  }
  return true;
}
bool Bozza::puo(std::uint8_t c, int x, int z, std::string* perche) const {
  const auto no = [&](const char* s) { if (perche) *perche = s; return false; };
  const Posa p = posa_di(c);
  if (p.mattone < 0) return no("questo pezzo non esiste");
  bool acqua_ = false, pendio = false, spigolo = false;
  for (const auto& q : impronta(c, x, z)) {
    if (!Pista::dentro(q.x, q.z)) return no("esce dalla mappa");
    const int t = terreno(q.x, q.z);
    acqua_ |= t >= 1 && t <= 5; pendio |= t >= 7 && t <= 10; spigolo |= t > 10;
  }
  if (ci_sta(c, x, z)) return true;
  if (spigolo) return no("sugli spigoli delle colline non si posa niente");
  if (pendio) return no("sui pendii vanno solo rettilinei e rampe, presi dritti");
  if (acqua_) return no("sull'acqua reggono solo viadotti, curve in quota e barche");
  return no("il terreno sotto non è tutto alla stessa quota");
}
int Bozza::quanti(std::uint8_t da, std::uint8_t a) const { return static_cast<int>(std::count_if(celle.begin(), celle.end(), [&](std::uint8_t c) { return c >= da && c <= a; })); }

void Bozza::segna() { prima_.push_back(stato()); if (prima_.size() > 500) prima_.pop_front(); dopo_.clear(); modificata_ = true; }
bool Bozza::annulla() { if (prima_.empty()) return false; dopo_.push_back(stato()); torna(prima_.back()); prima_.pop_back(); return true; }
bool Bozza::ripeti() { if (dopo_.empty()) return false; prima_.push_back(stato()); torna(dopo_.back()); dopo_.pop_back(); return true; }

void Bozza::metti(std::uint8_t c, int x, int z) {
  const auto v = impronta(c, x, z);
  for (const auto& q : v) togli(q.x, q.z);
  for (const auto& q : v) celle[n_di(q.x, q.z)] = q == Cella{x, z} ? c : q.x == x ? std::uint8_t{0xFE} : q.z == z ? std::uint8_t{0xFF} : std::uint8_t{0xFD};
}
bool Bozza::posa(std::uint8_t c, int x, int z, std::string* perche) {
  if (!puo(c, x, z, perche)) return false;
  if (e_traguardo(c)) for (int j = 0; j < LATO; ++j) for (int i = 0; i < LATO; ++i) if (e_traguardo(cella(i, j)) && !(i == x && j == z)) {      // il traguardo si sposta: dov'era resta la strada
    const Posa v = posa_di(cella(i, j));
    celle[n_di(i, j)] = Posa{0, v.quarti, v.fondo}.codice();
  }
  metti(c, x, z);
  return true;
}
bool Bozza::togli(int x, int z) {
  Cella t;
  if (!Pista::dentro(x, z) || !testa(x, z, t)) return false;
  for (const auto& q : impronta(cella(t.x, t.z), t.x, t.z)) if (Pista::dentro(q.x, q.z)) celle[n_di(q.x, q.z)] = 0;
  celle[n_di(x, z)] = 0;
  return true;
}
int Bozza::sgombera() {
  int n = 0;
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) { const auto c = cella(x, z); if (c > 0 && c < 0xB6 && !ci_sta(c, x, z)) { togli(x, z); ++n; } }
  return n;
}

// ---- penna ---------------------------------------------------------------------------------------------------------
namespace {
int verso(const Cella& a, const Cella& b) { for (int d = 0; d < 4; ++d) if (a.x + DX[d] == b.x && a.z + DZ[d] == b.z) return d; return -1; }
int verso_di(const Vec3& v) { return std::fabs(v.x) > std::fabs(v.z) ? (v.x > 0 ? 1 : 3) : (v.z > 0 ? 0 : 2); }
// il quarto di giro di una curva che unisce due lati
int quarto_di(int mattone, int a, int b) {
  for (int q = 0; q < 4; ++q) {
    const auto& v = bocche(Posa{mattone, q, 0}.codice(), 0);
    if (v.size() == 2 && ((verso_di(v[0].v) == a && verso_di(v[1].v) == b) || (verso_di(v[0].v) == b && verso_di(v[1].v) == a))) return q;
  }
  return 0;
}
}  // namespace

int Bozza::strada(const std::vector<Cella>& giro, int fondo, bool larghe) {
  int fallite = 0;
  std::vector<Cella> via = giro;
  const bool chiusa = via.size() > 4 && via.front() == via.back();       // si torna da dove si è partiti: niente capi
  if (chiusa) via.pop_back();
  const auto base = celle;
  const auto era = [&](const Cella& c) { return Pista::dentro(c.x, c.z) ? base[n_di(c.x, c.z)] : std::uint8_t{0}; };
  const auto bagnata = [&](const Cella& c) { const int t = terreno(c.x, c.z); return t >= 1 && t <= 5; };
  const size_t n = via.size();
  std::vector<std::uint8_t> fatte(n, 0);           // 1 rettilineo, 2 curva
  std::set<std::pair<int, int>> passate;
  for (size_t i = 0; i < n; ++i) {
    const Cella c = via[i];
    if (!Pista::dentro(c.x, c.z)) { ++fallite; continue; }
    const bool ha_prima = chiusa || i > 0, ha_dopo = chiusa || i + 1 < n;
    const Cella prima = via[(i + n - 1) % n], dopo = via[(i + 1) % n];
    const int da = ha_prima ? verso(c, prima) : -1, a = ha_dopo ? verso(c, dopo) : -1;
    if (da < 0 && a < 0) { if (!e_strada(era(c)) && era(c) < 0xFD && puo(Posa{0, 0, fondo}.codice(), c.x, c.z)) metti(Posa{0, 0, fondo}.codice(), c.x, c.z); continue; }
    const bool capo = !ha_prima || !ha_dopo;
    if (capo && (e_strada(era(c)) || era(c) >= 0xFD)) { passate.insert({c.x, c.z}); continue; }      // si parte da una strada che c'è già, o ci si arriva: non si tocca
    const int d1 = da < 0 ? (a + 2) & 3 : da, d2 = a < 0 ? (da + 2) & 3 : a;
    const bool dritto = ((d1 + 2) & 3) == d2;
    if (dritto) {
      const int q = d2 & 1;
      std::uint8_t k = Posa{0, q, fondo}.codice();
      if (bagnata(c)) k = Posa{16, q, 0}.codice();
      else if (ha_dopo && bagnata(dopo) && !(ha_prima && bagnata(prima))) k = Posa{14, d2, 0}.codice();             // davanti c'è l'acqua: si sale su un ponte
      else if (ha_prima && bagnata(prima)) k = Posa{14, d1, 0}.codice();                                                                 // e di là si scende
      else {
        const Posa sotto = posa_di(cella(c.x, c.z));
        const bool taglia = sotto.mattone == 0 && (sotto.quarti & 1) != q;
        if ((taglia || sotto.mattone == 29) && ci_sta(0x4A, c.x, c.z)) k = Posa{29, 0, sotto.fondo}.codice();
        else if (sotto.mattone == 16 && (sotto.quarti & 1) != q) k = Posa{19, sotto.quarti, 0}.codice();                               // sotto un viadotto si passa
        else if (sotto.mattone == 19 && (sotto.quarti & 1) != q) k = cella(c.x, c.z);
      }
      if (puo(k, c.x, c.z)) { metti(k, c.x, c.z); fatte[i] = k == Posa{0, q, fondo}.codice() ? 1 : 0; } else ++fallite;
    } else {
      const std::uint8_t k = Posa{5, quarto_di(5, d1, d2), fondo}.codice();
      if (passate.count({c.x, c.z}) || !puo(k, c.x, c.z)) ++fallite; else { metti(k, c.x, c.z); fatte[i] = 2; }
    }
    passate.insert({c.x, c.z});
  }
  if (larghe) for (size_t i = chiusa ? 0 : 1; i + (chiusa ? 0 : 1) < n; ++i) {
    const size_t i0 = (i + n - 1) % n, i2 = (i + 1) % n;
    if (fatte[i] != 2 || fatte[i0] != 1 || fatte[i2] != 1) continue;
    const Cella p = via[i0], c = via[i], s = via[i2], dentro{p.x + s.x - c.x, p.z + s.z - c.z};
    if (!Pista::dentro(dentro.x, dentro.z) || (era(dentro) != 0 && !paesaggio(era(dentro)))) continue;
    if (passate.count({dentro.x, dentro.z})) continue;
    const int q = quarto_di(6, verso(c, p), verso(c, s));
    const std::uint8_t k = Posa{6, q, fondo}.codice();
    const Cella m = principale({p, c, s, dentro});
    if (!puo(k, m.x, m.z)) continue;
    metti(k, m.x, m.z);
    fatte[i0] = fatte[i] = fatte[i2] = 3;
    passate.insert({dentro.x, dentro.z});
  }
  return fallite;
}

// ---- terreno -------------------------------------------------------------------------------------------------------
int Bozza::colle(int x, int z, int raggio, bool su) {
  std::array<std::uint8_t, (LATO + 1) * (LATO + 1)> v{};         // vertici alti
  const auto n = [](int i, int j) { return static_cast<size_t>(j * (LATO + 1) + i); };
  for (int j = 0; j < LATO; ++j) for (int i = 0; i < LATO; ++i) { const int m = angoli(terreno(i, j)); if (m & 1) v[n(i, j)] = 1; if (m & 2) v[n(i + 1, j)] = 1; if (m & 4) v[n(i + 1, j + 1)] = 1; if (m & 8) v[n(i, j + 1)] = 1; }
  const int da = raggio / 2, a = (raggio - 1) / 2;
  const auto entro = [](int k) { return std::clamp(k, 0, LATO); };
  for (int j = entro(z - da); j <= entro(z + a + 1); ++j) for (int i = entro(x - da); i <= entro(x + a + 1); ++i) v[n(i, j)] = su ? 1 : 0;
  for (bool ancora = true; ancora;) {              // due angoli alti opposti non hanno una forma: si completa, alzando o abbassando
    ancora = false;
    for (int j = 0; j < LATO; ++j) for (int i = 0; i < LATO; ++i) {
      const int m = v[n(i, j)] | v[n(i + 1, j)] << 1 | v[n(i + 1, j + 1)] << 2 | v[n(i, j + 1)] << 3;
      if (m != 5 && m != 10) continue;
      ancora = true;
      if (su) v[n(i, j)] = v[n(i + 1, j)] = v[n(i + 1, j + 1)] = v[n(i, j + 1)] = 1; else v[n(i, j)] = v[n(i + 1, j)] = v[n(i + 1, j + 1)] = v[n(i, j + 1)] = 0;
    }
  }
  for (int j = 0; j < LATO; ++j) for (int i = 0; i < LATO; ++i) {
    const int m = v[n(i, j)] | v[n(i + 1, j)] << 1 | v[n(i + 1, j + 1)] << 2 | v[n(i, j + 1)] << 3;
    auto& t = terreni[n_di(i, j)];
    if (angoli(t) == m) continue;                  // le scarpate delle piste originali, lontano da qui, restano com'erano
    t = static_cast<std::uint8_t>(std::max(0, da_angoli(m)));
  }
  return sgombera();
}
int Bozza::acqua(int x, int z, int raggio, bool su) {
  const int da = raggio / 2, a = (raggio - 1) / 2;
  if (su) for (int j = z - da; j <= z + a; ++j) for (int i = x - da; i <= x + a; ++i) if (Pista::dentro(i, j) && angoli(terreno(i, j))) colle(i, j, 1, false);
  for (int j = z - da; j <= z + a; ++j) for (int i = x - da; i <= x + a; ++i) if (Pista::dentro(i, j)) { auto& t = terreni[n_di(i, j)]; if (su) t = 1; else if (t <= 5) t = 0; }
  const auto w = [&](int i, int j) { const int t = Pista::dentro(i, j) ? terreno(i, j) : 1; return t >= 1 && t <= 5; };
  for (int j = z - da - 1; j <= z + a + 1; ++j) for (int i = x - da - 1; i <= x + a + 1; ++i) {
    if (!Pista::dentro(i, j) || !w(i, j)) continue;
    const bool N = w(i, j + 1), E = w(i + 1, j), S = w(i, j - 1), O = w(i - 1, j);
    int t = 1;                                     // un angolo del lago con due lati a terra diventa riva in diagonale
    if (S && O && !N && !E && w(i - 1, j - 1)) t = 2; else if (S && E && !N && !O && w(i + 1, j - 1)) t = 3; else if (N && E && !S && !O && w(i + 1, j + 1)) t = 4; else if (N && O && !S && !E && w(i - 1, j + 1)) t = 5;
    terreni[n_di(i, j)] = static_cast<std::uint8_t>(t);
  }
  return sgombera();
}
int Bozza::spiana(int x, int z, int raggio) { return colle(x, z, raggio, false) + acqua(x, z, raggio, false); }

int Bozza::tessera(int x, int z, int tipo) { if (!Pista::dentro(x, z) || tipo < 0 || tipo > 18) return 0; terreni[n_di(x, z)] = static_cast<std::uint8_t>(tipo); return sgombera(); }

// ---- paesaggio -----------------------------------------------------------------------------------------------------
int Bozza::spoglia() { int n = 0; for (auto& c : celle) if (paesaggio(c)) { c = 0; ++n; } return n; }
int Bozza::arreda(unsigned seme, double densita) {
  Casuale r{seme * 2654435761u | 1u};
  for (int i = 0; i < 8; ++i) r.n();
  std::array<int, LATO * LATO> lontano{};
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) {
    int m = 99;
    for (int j = -4; j <= 4; ++j) for (int i = -4; i <= 4; ++i) { const auto c = cella(x + i, z + j); if (e_strada(c) || c >= 0xFD) m = std::min(m, std::max(std::abs(i), std::abs(j))); }
    lontano[n_di(x, z)] = m;
  }
  int n = 0;
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) {
    if (cella(x, z)) continue;
    const int t = terreno(x, z), l = lontano[n_di(x, z)];
    const double caso = r.u(), quale = r.u();
    const int q = r.fino(4);
    if (t == 1) { if (caso < densita * 0.12) { metti(Posa{42, q, 0}.codice(), x, z); ++n; } continue; }
    if (t != 0 && t != 6) continue;
    if (caso > densita * (l <= 1 ? 0.55 : l <= 3 ? 0.40 : 0.14)) continue;
    int m;                                         // ogni scenario ha la sua gente
    switch (scenario) {
      case 0: m = quale < 0.80 ? 35 : quale < 0.88 ? 38 : quale < 0.94 ? 43 : 41; break;
      case 1: m = quale < 0.76 ? 34 : quale < 0.84 ? 37 : quale < 0.94 ? 43 : 38; break;
      case 2: m = quale < 0.86 ? 36 : quale < 0.94 ? 39 : 43; break;
      case 3: m = quale < 0.70 ? 40 : quale < 0.80 ? 36 : quale < 0.88 ? 38 : quale < 0.95 ? 43 : 37; break;
      default: m = quale < 0.66 ? 36 : quale < 0.84 ? 39 : quale < 0.95 ? 41 : 38; break;
    }
    metti(Posa{m, q, 0}.codice(), x, z); ++n;
  }
  return n;
}
void Bozza::svuota(bool anche_terreno) { celle.fill(0); if (anche_terreno) terreni.fill(0); }

// ---- selezione -----------------------------------------------------------------------------------------------------
Ritaglio Bozza::copia(int x0, int z0, int x1, int z1, bool con_terreno) const {
  if (x0 > x1) std::swap(x0, x1);
  if (z0 > z1) std::swap(z0, z1);
  x0 = std::max(0, x0); z0 = std::max(0, z0); x1 = std::min(LATO - 1, x1); z1 = std::min(LATO - 1, z1);
  Ritaglio r;
  r.w = x1 - x0 + 1; r.h = z1 - z0 + 1;
  for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) {
    const auto c = cella(x, z);
    if (c > 0 && c < 0xB6 && posa_di(c).mattone >= 0) {
      const auto v = impronta(c, x, z);
      if (std::all_of(v.begin(), v.end(), [&](const Cella& q) { return q.x >= x0 && q.x <= x1 && q.z >= z0 && q.z <= z1; })) r.pezzi.push_back({c, x - x0, z - z0});
    }
    if (con_terreno) r.terreno.push_back(static_cast<std::uint8_t>(terreno(x, z)));
  }
  return r;
}
int Bozza::incolla(const Ritaglio& r, int x, int z) {
  int fuori = 0;
  if (!r.terreno.empty()) { for (int j = 0; j < r.h; ++j) for (int i = 0; i < r.w; ++i) if (Pista::dentro(x + i, z + j)) { togli(x + i, z + j); terreni[n_di(x + i, z + j)] = r.terreno[static_cast<size_t>(j * r.w + i)]; } sgombera(); }
  for (const auto& v : r.pezzi) if (!posa(v.codice, x + v.x, z + v.z)) ++fuori;
  return fuori;
}
void Bozza::cancella(int x0, int z0, int x1, int z1) { for (int z = std::min(z0, z1); z <= std::max(z0, z1); ++z) for (int x = std::min(x0, x1); x <= std::max(x0, x1); ++x) togli(x, z); }
bool Bozza::sposta(int dx, int dz) {
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) if (cella(x, z) && !Pista::dentro(x + dx, z + dz)) return false;
  const Stato s = stato();
  celle.fill(0); terreni.fill(0);
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) if (Pista::dentro(x + dx, z + dz)) { celle[n_di(x + dx, z + dz)] = s.c[n_di(x, z)]; terreni[n_di(x + dx, z + dz)] = s.t[n_di(x, z)]; }
  return true;
}

// ---- controllo immediato -------------------------------------------------------------------------------------------
std::vector<Guaio> Bozza::guai() const {
  std::vector<Guaio> g;
  int traguardi = 0;
  struct Capo { Bocca b; Cella di; size_t pezzo; };
  std::vector<Capo> capi;
  std::vector<std::vector<size_t>> vicino(static_cast<size_t>(LATO) * LATO);
  size_t pezzi = 0;
  for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) {
    const auto c = cella(x, z);
    if (c == 0) continue;
    if (c >= 0xB6 || posa_di(c).mattone < 0) { Cella t; if (c < 0xFD || (testa(x, z, t) && t == Cella{x, z})) g.push_back({{x, z}, 1, "una cella rovinata: cancellala"}); continue; }
    if (e_traguardo(c) && ++traguardi > 1) g.push_back({{x, z}, 2, "c'è più di un traguardo"});
    if (!ci_sta(c, x, z)) g.push_back({{x, z}, 1, std::string(mattoni()[static_cast<size_t>(posa_di(c).mattone)].nome) + ": il terreno non è adatto"});
    const double base = terreno(x, z) == 6 ? PIANO : 0;
    for (Bocca b : bocche(c, terreno(x, z))) {
      b.p = b.p + Vec3{x * C, base, z * C};
      const int cx = std::clamp(static_cast<int>(b.p.x / C), 0, LATO - 1), cz = std::clamp(static_cast<int>(b.p.z / C), 0, LATO - 1);
      vicino[n_di(cx, cz)].push_back(capi.size());
      capi.push_back({b, {x, z}, pezzi});
    }
    ++pezzi;
  }
  if (!traguardi) g.push_back({{-1, -1}, 2, "manca il traguardo"});
  std::set<std::pair<int, int>> dette;
  for (size_t i = 0; i < capi.size(); ++i) {
    const Capo& a = capi[i];
    bool storta = false;                           // c'è una strada, ma inclinata in un altro modo
    const auto cerca = [&](const Vec3& dove, double alto_min, double alto_max) {
      const int cx = static_cast<int>(dove.x / C), cz = static_cast<int>(dove.z / C);
      for (int j = cz - 1; j <= cz + 1; ++j) for (int k = cx - 1; k <= cx + 1; ++k) {
        if (!Pista::dentro(k, j)) continue;
        for (const size_t o : vicino[n_di(k, j)]) {
          if (capi[o].pezzo == a.pezzo) continue;
          const Vec3 r = capi[o].b.p - dove;
          if (std::hypot(r.x, r.z) < 1.5 && r.y >= alto_min && r.y <= alto_max && dot(normale(Vec3{capi[o].b.v.x, 0, capi[o].b.v.z}), normale(Vec3{a.b.v.x, 0, a.b.v.z})) < -0.95) { if (std::fabs(capi[o].b.piega + a.b.piega) < 0.15) return true; storta = true; }
        }
      }
      return false;
    };
    if (cerca(a.b.p, -1.2, 1.2)) continue;
    const Vec3 av = normale(Vec3{a.b.v.x, 0, a.b.v.z});
    bool salta = false;
    if (a.b.alto && a.b.p.y > PIANO * 0.5) for (int k = 1; k <= 3 && !salta; ++k) salta = cerca(a.b.p + av * (k * C), -4.5 - (a.b.p.y > PIANO * 1.5 ? PIANO : 0), 1.5) || cerca(a.b.p + av * (k * C) + Vec3{0, -PIANO, 0}, -1.5, 1.5);
    if (salta) continue;
    if (!dette.insert({a.di.x, a.di.z}).second) continue;
    const auto c = cella(a.di.x, a.di.z);
    g.push_back({a.di, 1, std::string(mattoni()[static_cast<size_t>(posa_di(c).mattone)].nome) + (storta && std::fabs(a.b.piega) > 0.1 ? ": la strada vicina è inclinata in un altro modo" : storta ? ": manca il raccordo con la sopraelevata" : std::fabs(a.b.piega) > 0.1 ? ": manca il raccordo con il piano" : a.b.alto && a.b.p.y > PIANO * 0.5 ? ": di là del salto non c'è niente" : ": la strada finisce qui")});
  }
  return g;
}

// ---- una pista a caso ----------------------------------------------------------------------------------------------
bool Bozza::genera(const Ricetta& ric) {
  Casuale r{ric.seme * 2246822519u | 1u};
  for (int i = 0; i < 8; ++i) r.n();
  for (int prova = 0; prova < 200; ++prova) {
    // si fa crescere una macchia di quadri senza buchi: il suo contorno è un giro chiuso che non si incrocia mai
    const int s = ric.lunghezza == 0 ? 5 + r.fino(2) : 4 + r.fino(3), k = (LATO - 3) / s;
    const int quadri = ric.lunghezza == 0 ? 2 + r.fino(3) : ric.lunghezza == 1 ? 6 + r.fino(5) : k * k / 2 + r.fino(4);
    std::vector<std::uint8_t> m(static_cast<size_t>((k + 2) * (k + 2)), 0);
    const auto in = [&](int i, int j) -> std::uint8_t& { return m[static_cast<size_t>((j + 1) * (k + 2) + i + 1)]; };
    std::vector<Cella> presi{{r.fino(k), r.fino(k)}};
    in(presi[0].x, presi[0].z) = 1;
    for (int g = 0; g < 3000 && static_cast<int>(presi.size()) < quadri; ++g) {
      const Cella da = presi[static_cast<size_t>(r.fino(static_cast<int>(presi.size())))];
      const int d = r.fino(4), x = da.x + DX[d], z = da.z + DZ[d];
      if (x < 0 || z < 0 || x >= k || z >= k || in(x, z)) continue;
      static constexpr int GX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, GZ[8] = {1, 1, 0, -1, -1, -1, 0, 1};
      int salti = 0;
      for (int i = 0; i < 8; ++i) salti += in(x + GX[i], z + GZ[i]) != in(x + GX[(i + 1) % 8], z + GZ[(i + 1) % 8]);
      if (salti != 2) continue;                    // chiuderebbe un buco, o toccherebbe solo di spigolo
      in(x, z) = 1; presi.push_back({x, z});
    }
    if (static_cast<int>(presi.size()) < std::min(quadri, 2)) continue;
    // il contorno, in senso orario, da un vertice all'altro della griglia
    const int ox = 1 + r.fino(LATO - 2 - k * s), oz = 1 + r.fino(LATO - 2 - k * s);
    Cella p{99, 99};
    for (const auto& q : presi) if (q.z < p.z || (q.z == p.z && q.x < p.x)) p = q;      // il più in basso: il suo lato ovest sale
    std::vector<Cella> via;
    Cella v = p; int d = 0;
    do {
      for (int i = 0; i < s; ++i) via.push_back({ox + v.x * s + DX[d] * i, oz + v.z * s + DZ[d] * i});
      v = {v.x + DX[d], v.z + DZ[d]};
      const auto dentro_a = [&](int e, int lato) {             // il quadro davanti a destra o a sinistra di chi esce verso e
        const int x = e == 0 ? v.x + (lato > 0 ? 0 : -1) : e == 2 ? v.x + (lato > 0 ? -1 : 0) : e == 1 ? v.x : v.x - 1;
        const int z = e == 0 ? v.z : e == 2 ? v.z - 1 : e == 1 ? v.z + (lato > 0 ? -1 : 0) : v.z + (lato > 0 ? 0 : -1);
        return in(x, z) != 0;
      };
      if (dentro_a(d, -1)) d = (d + 3) & 3; else if (!dentro_a(d, 1)) d = (d + 1) & 3;
    } while (!(v == p && d == 0) && via.size() < 900);
    if (via.size() >= 900 || via.size() < 16) continue;
    if (r.fino(2)) std::reverse(via.begin(), via.end());
    const size_t n = via.size();
    const auto a = [&](size_t i) { return via[i % n]; };
    std::vector<bool> angolo(n);
    for (size_t i = 0; i < n; ++i) angolo[i] = verso(a(i + n - 1), a(i)) != verso(a(i), a(i + 1));
    svuota(true);
    // le curve: strette, larghe o paraboliche coi loro raccordi
    std::vector<bool> presa(n, false);
    const auto lungo = [&](size_t i, int passo) { int l = 0; for (size_t j = (i + n + static_cast<size_t>(passo + static_cast<int>(n))) % n; !angolo[j] && l < 60; j = (j + n + static_cast<size_t>(passo + static_cast<int>(n))) % n) ++l; return l; };
    for (size_t i = 0; i < n; ++i) if (angolo[i]) {
      const Cella c = a(i), prima = a(i + n - 1), dopo = a(i + 1), dentro_{prima.x + dopo.x - c.x, prima.z + dopo.z - c.z};
      const int d1 = verso(c, prima), d2 = verso(c, dopo), corto = std::min(lungo(i, -1), lungo(i, 1));
      const Cella nw = principale({c, prima, dopo, dentro_});
      const int tipo = r.fino(10);
      if (corto >= 5 && ric.acrobazie > 0 && tipo < 3) {
        const int entra = verso(prima, c), esce = verso(c, dopo);
        const bool destra = ((entra + 1) & 3) == esce;             // curva a destra: il lato alto è a sinistra
        metti(Posa{7, quarto_di(7, d1, d2), 0}.codice(), nw.x, nw.z);
        const Cella x1 = a(i + n - 2), x2 = a(i + 2);
        metti(Posa{destra ? 8 : 9, entra, 0}.codice(), x1.x, x1.z);
        metti(Posa{destra ? 9 : 8, (esce + 2) & 3, 0}.codice(), x2.x, x2.z);           // visto da fuori verso la curva, il lato si scambia
        for (size_t j = i + n - 2; j <= i + n + 2; ++j) presa[j % n] = true;
      } else if (corto >= 2 && tipo < 8) { metti(Posa{6, quarto_di(6, d1, d2), 0}.codice(), nw.x, nw.z); for (size_t j = i + n - 1; j <= i + n + 1; ++j) presa[j % n] = true; }
      else { metti(Posa{5, quarto_di(5, d1, d2), 0}.codice(), c.x, c.z); presa[i] = true; }
    }
    // i rettilinei: tratti liberi, dal più lungo; nel primo sta il traguardo
    struct Dritto { size_t da; int l; int v; };
    std::vector<Dritto> dritti;
    for (size_t i = 0; i < n; ++i) if (!presa[i] && presa[(i + n - 1) % n]) { int l = 0; while (!presa[(i + static_cast<size_t>(l)) % n]) ++l; dritti.push_back({i, l, verso(a(i), a(i + 1))}); }
    std::sort(dritti.begin(), dritti.end(), [](const Dritto& x, const Dritto& y) { return x.l != y.l ? x.l > y.l : x.da < y.da; });
    if (dritti.empty() || dritti[0].l < 3) continue;
    for (size_t t = 0; t < dritti.size(); ++t) {
      const Dritto& q = dritti[t];
      const auto metti_in = [&](int i, int mattone, int quarti, int fondo = 0) { const Cella c = a(q.da + static_cast<size_t>(i)); metti(Posa{mattone, quarti, fondo}.codice(), c.x, c.z); };
      int fondo = 0;
      if (ric.fondi && t > 0 && r.fino(6) < ric.fondi) fondo = ric.fondi > 1 && r.fino(3) == 0 ? 2 : 1;
      for (int i = 0; i < q.l; ++i) metti_in(i, 0, q.v & 1, fondo);
      int i = 0;
      if (t == 0) { metti_in(1, 1, q.v); i = 3; }  // un po' di strada prima e dopo il via
      if (fondo) continue;
      // le acrobazie vogliono slancio prima e respiro dopo
      const int due = q.v == 1 || q.v == 2 ? 0 : 1;          // i pezzi da due celle si contano dalla più a nord o a ovest
      static constexpr int DOVE[4][8] = {{}, {2, 5, 6, 7, 2, 5, 6, 0}, {0, 1, 2, 3, 5, 6, 7, 3}, {0, 1, 2, 3, 4, 5, 7, 3}};
      while (ric.acrobazie > 0 && i + 3 < q.l) {
        const int resta = q.l - i;
        if (r.fino(10) >= 5 + ric.acrobazie * 2) { i += 2; continue; }
        const int cosa = DOVE[ric.acrobazie][r.fino(8)];
        if (cosa <= 1 && resta >= 6) { metti_in(i + 2, 13, q.v); { const Cella c = a(q.da + static_cast<size_t>(i + 3)); togli(c.x, c.z); } metti_in(i + 4, 13, (q.v + 2) & 3); i += 7; }                 // salto
        else if (cosa == 2 && resta >= 5) { const int l = std::min(resta - 3, 1 + r.fino(3)); metti_in(i + 1, 14, q.v); for (int j = 0; j < l; ++j) metti_in(i + 2 + j, 16, q.v & 1); metti_in(i + 2 + l, 14, (q.v + 2) & 3); i += l + 4; }   // viadotto
        else if (cosa == 3 && resta >= 6) { const Cella c = a(q.da + static_cast<size_t>(i + 3 + due)); metti(Posa{23, q.v & 1, 0}.codice(), c.x, c.z); i += 7; }                                             // giro della morte
        else if (cosa == 4 && resta >= 7) { const Cella c = a(q.da + static_cast<size_t>(i + 4 + due)); metti(Posa{24, q.v & 1, 0}.codice(), c.x, c.z); i += 8; }                                             // avvitamento
        else if (cosa == 5 && resta >= 5) { const int l = std::min(resta - 3, 1 + r.fino(3)); metti_in(i + 1, 25, q.v); for (int j = 0; j < l; ++j) metti_in(i + 2 + j, j == 1 && l > 2 && ric.acrobazie > 2 ? 27 : 26, q.v & 1); metti_in(i + 2 + l, 25, (q.v + 2) & 3); i += l + 4; }   // tubo
        else if (cosa == 6) { metti_in(i + 1, 28, q.v & 1); if (r.fino(2)) metti_in(i + 2, 28, q.v & 1); i += 4; }                       // galleria
        else if (cosa == 7 && resta >= 5) { metti_in(i + 2, 2, q.v & 1); i += 5; }                                                    // slalom
        else i += 2;
      }
    }
    // rilievi e laghi lontano dalla strada
    std::array<bool, LATO * LATO> libera{};
    for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) { bool l = true; for (int j = -2; j <= 2 && l; ++j) for (int i = -2; i <= 2; ++i) if (cella(x + i, z + j)) { l = false; break; } libera[n_di(x, z)] = l; }
    for (int g = 0; g < ric.rilievi * 5; ++g) {
      int x = r.fino(LATO), z = r.fino(LATO);
      const bool lago = r.fino(3) == 0;
      for (int passo = 0; passo < 14; ++passo) { if (Pista::dentro(x, z) && libera[n_di(x, z)]) { if (lago) acqua(x, z, 1, true); else if (terreno(x, z) == 0 || angoli(terreno(x, z))) colle(x, z, 1, true); } const int e = r.fino(4); x += DX[e]; z += DZ[e]; }
    }
    if (std::any_of(celle.begin(), celle.end(), e_traguardo) && std::none_of(guai().begin(), guai().end(), [](const Guaio&) { return true; })) return true;
  }
  return false;
}

}  // namespace nucleo
