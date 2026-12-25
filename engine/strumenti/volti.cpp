// Lo scultore: modella i sei avversari come solidi a distanza (SDF), li illumina e li riduce a 256 colori.
//   volti CARTELLA [ID[,ID...]] [finezza]     scrive <ID>_grande.bmp e i tre piccoli <ID>_neutro|lieto|cupo.bmp
// Misure in centimetri: origine a metà fra gli occhi, x verso la destra di chi guarda, y in alto, z verso chi guarda.
// Le facce sono inventate da noi: non derivano dai ritratti digitalizzati del gioco del 1990 né da persone reali.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "grafica/ritratto.hpp"
#include "grafica/tavolozza.hpp"

namespace {
struct V { double x = 0, y = 0, z = 0; };
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, double k) { return {a.x * k, a.y * k, a.z * k}; }
V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double lung(V a) { return std::sqrt(dot(a, a)); }
V unit(V a) { const double l = lung(a); return l > 1e-12 ? a * (1 / l) : V{0, 0, 1}; }
V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double sat(double x) { return std::clamp(x, 0.0, 1.0); }
double liscia(double a, double b, double x) { const double t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
double mix(double a, double b, double t) { return a + (b - a) * t; }
V mix(V a, V b, double t) { return a + (b - a) * t; }
double campana(double x, double s) { return std::exp(-x * x / (s * s)); }
V rgb(std::uint32_t c) { const auto f = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); }; return {f(((c >> 16) & 255) / 255.0), f(((c >> 8) & 255) / 255.0), f((c & 255) / 255.0)}; }

double smin(double a, double b, double k) { const double h = std::max(k - std::fabs(a - b), 0.0) / k; return std::min(a, b) - h * h * k * 0.25; }
double smax(double a, double b, double k) { return -smin(-a, -b, k); }
double elli(V p, V r) { const V a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z}; const double k0 = lung(a), k1 = lung(b); return k1 < 1e-9 ? -std::min({r.x, r.y, r.z}) : k0 * (k0 - 1) / k1; }
double cono(V p, V a, V b, double ra, double rb, double* dove = nullptr) { const V ab = b - a, ap = p - a; const double t = sat(dot(ap, ab) / dot(ab, ab)); if (dove) *dove = t; return lung(ap - ab * t) - mix(ra, rb, t); }
double tratto(double x, double y, double ax, double ay, double bx, double by) { const double dx = bx - ax, dy = by - ay, t = sat(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)); return std::hypot(x - ax - dx * t, y - ay - dy * t); }

std::uint32_t mescola(std::uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
double caso(int x, int y, int z) { return mescola(static_cast<std::uint32_t>(x) * 73856093u ^ static_cast<std::uint32_t>(y) * 19349663u ^ static_cast<std::uint32_t>(z) * 83492791u) / 4294967295.0; }
double rumore(V p) {
  const int x = static_cast<int>(std::floor(p.x)), y = static_cast<int>(std::floor(p.y)), z = static_cast<int>(std::floor(p.z));
  double fx = p.x - x, fy = p.y - y, fz = p.z - z;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
  const auto l = [&](int j, int k) { return mix(caso(x, y + j, z + k), caso(x + 1, y + j, z + k), fx); };
  return mix(mix(l(0, 0), l(1, 0), fy), mix(l(0, 1), l(1, 1), fy), fz) * 2 - 1;
}
double nuvola(V p) { return rumore(p) * 0.6 + rumore(p * 2.1) * 0.3 + rumore(p * 4.3) * 0.15; }

enum Mat { NULLA, PELLE, OCCHIO, CHIOMA, TUTA, METALLO, LENTE, DENTI, GOMMA, STOFFA, BUIO };
enum Taglio { SCOMPIGLIATI, INDIETRO, RIGA, LUNGHI, ASIMMETRICI, PUNTE };

struct Volto {
  std::string id;
  int numero;
  V pelle, chioma, punta, iride, tuta, tuta2, sfondo, labbra;
  Taglio taglio;
  double largo = 1, mascella = 1, mento = 1, zigomi = 1, naso_l = 1, naso_w = 1, arco = 1, occhi = 1, apertura = 1, obliqui = 0, ciglia = 1, ciglia_alto = 0, bocca = 1, spesse = 1, orecchie = 1, collo = 1, spalle = 1;
  double lentiggini = 0, barba = 0, eta = 0, trucco = 0;
  double gira = 0.28, china = 0, piega = 0;                  // posa della testa, radianti
  bool occhialini = false, aviatore = false, occhialoni = false, baffi = false, cerotto = false, orecchino = false, bandana = false, cuffia = false;
};
struct Aria { double sorriso = 0, aperta = 0, ciglio = 0, palpebra = 1; };

struct Ciocca { V a, b; double ra, rb; };

struct Testa {
  const Volto& v;
  Aria e;
  std::vector<Ciocca> ciocche;
  double cg, sg, cc, sc, cp, sp;
  Testa(const Volto& q, Aria a) : v(q), e(a), cg(std::cos(q.gira)), sg(std::sin(q.gira)), cc(std::cos(q.china)), sc(std::sin(q.china)), cp(std::cos(q.piega)), sp(std::sin(q.piega)) { pettina(); }

  static constexpr double PERNO = -11;
  V dentro(V p) const {                             // dal mondo alla testa
    p.y -= PERNO;
    p = {p.x * cg - p.z * sg, p.y, p.x * sg + p.z * cg};
    p = {p.x, p.y * cc - p.z * sc, p.y * sc + p.z * cc};
    p = {p.x * cp + p.y * sp, -p.x * sp + p.y * cp, p.z};
    p.y += PERNO;
    return p;
  }

  double linea_labbra(double x) const { const double u = x / (2.55 * v.bocca); return -7.0 + (e.sorriso * 0.85 + 0.05) * u * u * (std::fabs(u) < 1.3 ? 1 : 1.69 / (u * u)) + e.sorriso * 0.12 * u; }
  double fuori_labbra(double x) const { return 8.62 - 0.30 * v.trucco - 0.17 * x * x - e.sorriso * 0.06 * x * x; }
  double pieno(double x) const { const double u = x / (2.55 * v.bocca); return u * u < 1 ? std::sqrt(1 - u * u) : 0; }
  double sopracciglio(double x, double y, double& lungo) const {      // distanza dalla linea del sopracciglio, e dove
    const double u = std::fabs(x) - 1.35;
    lungo = u / 3.9;
    const double arco = 2.35 + v.ciglia_alto + (0.12 - e.ciglio * 0.9) * (u - 1.2) * 0.42 - 0.16 * (u - 2.1) * (u - 2.1) * (v.trucco > 0 ? 1.0 : 0.6);
    return (y - arco) + 0.0 * x;
  }

  double pelle(V p) const {
    const double L = v.largo, x = std::fabs(p.x);
    const V q{x, p.y, p.z};
    double d = elli(p - V{0, 3.0, -1.3}, {7.25 * L, 8.4, 9.0});
    d = smin(d, elli(p - V{0, -2.9, 1.5}, {6.15 * L, 8.0, 7.0}), 2.0);
    d = smin(d, cono(q, {4.75 * v.mascella, -4.8, -0.4}, {2.7 * v.mascella, -8.9, 4.0}, 1.5, 1.5), 2.6);
    d = smin(d, elli(p - V{0, -9.55 - 0.3 * (v.mento - 1), 5.7}, {2.5 * v.mento, 1.8 * v.mento, 2.45}), 1.7);
    d = smin(d, elli(q - V{3.9 * L, -2.3 + e.sorriso * 0.35, 4.9}, {2.1, 1.7 * v.zigomi, 2.2 * v.zigomi}), 2.3);
    // arcata, orbite, tempie
    d = smin(d, cono(q, {0.9, 2.15, 7.0}, {4.6 * L, 2.0, 5.2}, 0.95 * v.arco, 0.7 * v.arco), 1.3);
    d = smax(d, -elli(q - V{3.1, -0.15, 9.1}, {1.85, 1.5, 1.9}), 1.3);
    // naso
    double n = cono(p, {0, 1.6, 7.35}, {0, -3.35 * v.naso_l, 9.75}, 0.72 * v.naso_w, 0.98 * v.naso_w);
    n = smin(n, elli(p - V{0, -3.5 * v.naso_l, 9.75}, {1.15 * v.naso_w, 0.95, 1.1}), 0.7);
    n = smin(n, elli(q - V{1.25 * v.naso_w, -3.95 * v.naso_l, 8.85}, {0.82, 0.78, 1.05}), 0.55);
    n = smax(n, -elli(q - V{0.62 * v.naso_w, -4.75 * v.naso_l, 9.35}, {0.42, 0.42, 0.62}), 0.25);
    d = smin(d, n, 1.15);
    // bocca
    d = smin(d, elli(p - V{0, -6.9, 6.3 - 0.35 * v.trucco}, {3.1 * v.bocca, 2.3, 2.15}), 1.5);
    d += 0.13 * campana(p.x, 0.42) * liscia(-6.4, -5.9, p.y) * liscia(-4.7, -5.3, p.y) * (p.z > 0);
    const double t = pieno(p.x), ll = linea_labbra(p.x), lz = fuori_labbra(p.x), sp_ = v.spesse;
    const double cuore = 0.13 * campana(x - 0.75, 0.45) - 0.16 * campana(p.x, 0.4);
    if (p.z > 0) {
      const double ap = e.aperta * t;
      const double su = std::hypot((p.y - (ll + (0.40 * sp_) * t + ap * 0.35 + cuore * t)) * 1.0, p.z - (lz - 0.36)) - 0.50 * sp_ * (0.25 + 0.75 * t);
      const double giu = std::hypot(p.y - (ll - (0.50 * sp_) * t - ap * 0.65), p.z - (lz - 0.42)) - 0.60 * sp_ * (0.2 + 0.8 * t);
      const double lati = (x - 2.6 * v.bocca) * 0.8;
      d = smin(d, std::max(su * 0.85, lati), 0.35);
      d = smin(d, std::max(giu * 0.85, lati), 0.35);
      const double taglio_ = std::max(std::hypot((p.y - ll + ap * 0.15) / (1 + ap * 5), p.z - lz - 0.12) - 0.13 - ap * 0.25, (x - 2.75 * v.bocca) * 0.8);
      d = smax(d, -taglio_, 0.12);
      if (e.aperta > 0) d = smax(d, -cavo(p), 0.10);
      d += 0.16 * campana(std::hypot(x - 2.75 * v.bocca, p.y - linea_labbra(2.7 * v.bocca)), 0.45);
      // pieghe: naso-bocca, fronte, occhi
      const double piega_ = tratto(x, p.y, 1.95 * v.naso_w, -3.6, 3.5, -6.9 + e.sorriso * 0.4);
      d += (0.05 + 0.11 * std::max(0.0, e.sorriso) + 0.13 * v.eta) * campana(piega_, 0.26);
      if (v.eta > 0) {
        for (int k = 0; k < 3; ++k) d += 0.075 * v.eta * campana(p.y - 4.2 - k * 1.05 - 0.12 * std::sin(p.x * 0.8 + k), 0.13) * liscia(5.4, 3.5, x);
        for (int k = 0; k < 3; ++k) d += 0.05 * v.eta * campana(tratto(x, p.y, 5.0, -0.1, 6.4, 0.8 - k * 0.8), 0.10);
        d += 0.08 * v.eta * campana(tratto(x, p.y, 2.0, -1.75, 4.4, -1.6), 0.22);
      }
      if (e.ciglio < 0) d += 0.10 * -e.ciglio * campana(x - 0.55, 0.16) * campana(p.y - 2.4, 0.9);
      // sopracciglia in rilievo
      double u; const double b = sopracciglio(p.x, p.y, u);
      if (u > -0.05 && u < 1.1 && v.ciglia > 0) d -= 0.15 * v.ciglia * campana(b, 0.42 * v.ciglia * (1.05 - 0.6 * sat(u))) * liscia(-0.05, 0.08, u) * liscia(1.05, 0.8, u) * (0.75 + 0.35 * rumore({p.x * 5 - p.y * 4, p.y * 1.5, 3}));
    }
    // orecchie
    const V o{x - 7.15 * L, p.y + 1.7, p.z + 1.2};
    const V oo{o.x * 0.86 - o.z * 0.5, o.y, o.x * 0.5 + o.z * 0.86};
    double r = elli(oo, V{0.85, 2.9, 1.8} * v.orecchie);
    r = smax(r, -elli(oo - V{0.9, 0.25, 0.35}, V{0.75, 1.9, 1.05} * v.orecchie), 0.3);
    d = smin(d, r, 0.6);
    // palpebre
    const V s = q - V{3.2, 0, 5.75};
    const double tl = v.obliqui * (s.x), pa = v.apertura * e.palpebra;
    const double su = 0.62 * pa - 0.30 * s.x * s.x + tl + (s.x > 0 ? 0.05 : 0), giu = -0.50 * (0.6 + 0.4 * pa) + 0.20 * s.x * s.x + tl;
    const double apre = std::max(s.y - su, giu - s.y) * 0.8;
    const double pal = smax(lung(s) - 1.44 * v.occhi, -apre, 0.10);
    d = smin(d, pal, 0.35);
    return d;
  }
  double cavo(V p) const { return elli(p - V{0, linea_labbra(p.x) - e.aperta * 0.25, 7.6}, {2.15 * v.bocca, 0.12 + e.aperta * 0.95, 2.6}); }
  double occhio(V p) const { return lung(V{std::fabs(p.x) - 3.2, p.y, p.z - 5.75}) - 1.28 * v.occhi; }

  // ---- capelli
  static double calotta(V p, double in_piu, double L) { return elli(p - V{0, 3.0, -1.4}, {7.25 * L + in_piu, 8.4 + in_piu, 9.0 + in_piu}); }
  // il bordo dei capelli non è un taglio netto: ciuffi più lunghi e più corti
  double fronte(V p, double alto, double largo_) const { return 0.30 * rumore({p.x * 2.6, p.y * 0.5, p.z * 1.2}) + 0.16 * rumore({p.x * 6.5, p.y * 1.4, 4}) + elli(p - V{0, alto - 10.0, 10.2}, {largo_, 10.0, 9.4}); }      // il vuoto della faccia
  void pettina() {
    const auto r = [&](int i, int k) { return caso(i, k, v.numero * 31); };
    const double L = v.largo;
    if (v.taglio == SCOMPIGLIATI)
      for (int i = 0; i < 210; ++i) {
        const double a = r(i, 1) * 6.2832, h = 0.18 + 0.82 * r(i, 2), s = std::sqrt(1 - h * h * 0.92);
        const V n = unit({std::sin(a) * s, h, std::cos(a) * s});
        if (n.z > 0.35 && n.y < 0.50) continue;
        const V b{n.x * 7.4 * L, 3.0 + n.y * 8.7, -1.4 + n.z * 9.2};
        // ogni ciuffo si alza e poi ricade di lato, attorno a una rosa in cima alla testa
        const V gira_ = unit(cross(n, V{0.25, 1, 0.35}));
        const V dir = unit(n * 0.55 + gira_ * (r(i, 3) < 0.7 ? 0.9 : -0.8) + V{0, n.z > 0.4 ? -0.30 : 0.05, 0.35 * n.z} + V{r(i, 4) - 0.5, r(i, 5) - 0.5, r(i, 6) - 0.5} * 0.8);
        const double l = 1.5 + 1.3 * r(i, 7);
        const V m = b + dir * l, f = m + unit(dir - n * 0.75 + V{0, -0.15, 0}) * (l * 0.9);
        ciocche.push_back({b - n * 0.4, m, 0.85, 0.62}); ciocche.push_back({m, f, 0.62, 0.06});
      }
    if (v.taglio == PUNTE)
      for (int i = 0; i < 150; ++i) {
        const double a = i * 2.39996, h = 0.20 + 0.80 * (i + 0.5) / 150, s = std::sqrt(std::max(0.0, 1 - h * h));
        const V n = unit({std::sin(a) * s, h, std::cos(a) * s});
        if (n.z > 0.45 && n.y < 0.58) continue;
        const V b{n.x * 7.3 * L, 3.0 + n.y * 8.5, -1.4 + n.z * 9.1};
        const V dir = unit(n + V{0, 0.55, 0.05} + V{r(i, 4) - 0.5, r(i, 5) - 0.5, r(i, 6) - 0.5} * 0.35);
        ciocche.push_back({b - n * 0.6, b + dir * (3.4 + 2.2 * r(i, 7)) * (0.45 + 0.55 * n.y), 0.80, 0.05});
      }
    if (v.taglio == LUNGHI) {
      for (int lato = -1; lato <= 1; lato += 2)
        for (int i = 0; i < 20; ++i) {              // onde larghe che scendono sulle spalle
          const double u = (i % 10) / 9.0, z = 4.2 - u * 11.5, fuori = i < 10 ? 0 : 1.1, fase = r(i, lato + 5) * 6.28;
          V prima{lato * (5.4 + 2.0 * std::sin(u * 2.4) + fuori * 0.5) * L, 4.6 - u, z};
          for (int k = 1; k <= 7; ++k) {
            const double g = k / 7.0;
            const V ora{lato * (6.3 + 1.3 * std::sin(u * 2.4) + fuori + 1.5 * g + 0.75 * std::sin(fase + g * 7.5)), 4.6 - u - g * (22 + 3 * r(i, 9)), z * (1 - 0.35 * g) + 0.7 * std::cos(fase * 1.3 + g * 7) + 2.2 * g};
            ciocche.push_back({prima, ora, mix(0.95, 1.15, std::sin(g * 3)), g > 0.99 ? 0.12 : mix(0.95, 1.15, std::sin(g * 3 + 0.4))});
            prima = ora;
          }
        }
      for (int i = 0; i < 9; ++i) {                 // frangia aperta in mezzo
        const double u = (i - 4) / 4.0;
        const double s = u >= 0 ? 1 : -1, w = std::fabs(u);
        const V p0{u * 2.6 + s * 0.3, 7.4 - w * 0.6, 6.5}, p1{s * (2.6 + 2.6 * w), 5.4 - w * 0.8, 7.5 - w * 1.4}, p2{s * (5.2 + 1.5 * w), 1.6 - w * 2.6 + r(i, 3), 5.6 - w * 1.4};
        ciocche.push_back({p0, p1, 0.55, 0.62}); ciocche.push_back({p1, p2, 0.62, 0.12});
      }
    }
    if (v.taglio == ASIMMETRICI) {
      for (int i = 0; i < 15; ++i) {                // il ciuffo lungo da una parte sola
        const double u = i / 14.0;
        const V a{-3.4 + 4.0 * r(i, 2), 10.6 - 0.8 * u, 4.6 - 8 * u}, m{3.6 + 3.4 * std::sqrt(u) + 0.4 * r(i, 3), 5.2 - 1.6 * r(i, 4), 6.9 - 8.6 * u}, b{4.9 + 2.6 * std::sqrt(u) + 0.6 * r(i, 5), -4.6 - 3.8 * r(i, 6), 5.4 - 7.4 * u};
        ciocche.push_back({a, m, 1.2, 1.15}); ciocche.push_back({m, b, 1.15, 0.14});
      }
    }
  }
  double chioma(V p, V& verso, double& punta) const {
    const double L = v.largo;
    punta = 0;
    double base = calotta(p, 0.5, L);
    if (base > 9 && v.taglio != LUNGHI) return base - 5;
    const auto fili = [&](V q, double f, double lento) { return rumore({q.x * f, q.y * lento, q.z * lento}) * 0.65 + rumore({q.x * f * 2.3, q.y * lento * 1.7, q.z * lento * 1.7 + 7}) * 0.35; };
    double d = 1e9;
    const auto con_ciocche = [&](double fino, double k) {
      double m = 1e9;
      for (const auto& c : ciocche) {
        const V mezzo = (c.a + c.b) * 0.5;
        const double lontano = lung(p - mezzo) - lung(c.b - c.a) * 0.5 - c.ra;
        if (lontano > m + k) continue;
        double t;
        const double w = cono(p, c.a, c.b, c.ra, c.rb, &t);
        if (w < m) { verso = unit(c.b - c.a); punta = t; }
        m = k > 0 ? smin(m, w, k) : std::min(m, w);
      }
      const V asse = verso, a1 = unit(cross(asse, {0.3, 0.2, 1})), a2 = cross(asse, a1);
      if (v.taglio == LUNGHI || v.taglio == ASIMMETRICI) {          // ciocche fuse fra loro: i fili seguono la chioma intera, senza stacchi
        const double onda = v.taglio == LUNGHI ? 0.55 * std::sin(p.y * 0.42 + p.x * 0.3) : 0;
        if (m < 1.5) m += fino * fili({(p.x + onda) * (p.x > 0 ? 1 : -1) * 0.8 + p.z * 0.9, p.y, p.z * 0.4}, 2.1, 0.12);
      } else if (m < 1.5) m += fino * fili({dot(p, a1), dot(p, asse), dot(p, a2)}, 3.4, 0.35);
      d = std::min(d, m);
    };
    switch (v.taglio) {
      case SCOMPIGLIATI: case PUNTE: {
        double b = smax(calotta(p, 0.35, L), -fronte(p, v.taglio == PUNTE ? 7.6 : 7.0, 8.2), 0.9);
        b = smax(b, -(p.y + 2.6 + (p.z < -3 ? 3.0 : 0)), 0.6);
        d = b + 0.10 * fili(p, 4, 0.5);
        verso = unit({p.x, 1, 0.4});
        const double prima = d; double pt = 0; const V vb = verso;
        d = 1e9; con_ciocche(0.10, v.taglio == PUNTE ? 0.0 : 0.45); pt = punta;
        if (prima < d) { verso = vb; pt = 0; }
        d = smin(prima, d, 0.35); punta = pt;
        break;
      }
      case INDIETRO: {                              // all'indietro, stempiati, con le ali d'argento sopra le orecchie
        double b = calotta(p, 0.75, L);
        b = smin(b, elli(V{std::fabs(p.x), p.y, p.z} - V{6.6 * L, 2.6, -2.2}, {2.0, 4.6, 5.4}), 1.2);
        const double x = std::fabs(p.x);
        b = smax(b, -fronte(p, 7.7 - 0.9 * campana(p.x, 1.6) + 0.9 * campana(x - 4.0, 1.8), 8.7), 1.3);
        b = smax(b, -(p.y + 2.2 + (p.z < -3 ? 4.0 : 0)), 0.6);
        d = b + 0.17 * fili(p, 2.2, 0.18) + 0.06 * fili(p, 7, 0.3);
        verso = unit({p.x * 0.06, p.z > 0 ? 0.35 : -0.6, -1});
        break;
      }
      case RIGA: {                                  // corti ai lati, ciuffo pettinato da una parte
        double b = smax(calotta(p, 0.45, L), -fronte(p, 7.1, 8.35), 0.8);
        b = smax(b, -(p.y + 2.4 + (p.z < -3 ? 3.5 : 0)), 0.5);
        double s = elli(p - V{0.6, 8.3, 1.4}, {6.6, 3.5, 7.2});
        s = smin(s, elli(p - V{1.6, 8.9, 5.6}, {4.6, 2.2, 2.6}), 1.2);
        s = smax(s, -(tratto(p.x, p.y, -4.0, 9.0, -4.6, 14) - 0.14), 0.25);
        d = smin(b, s, 0.8);
        const double onda = p.x * 0.55 + p.z * 0.85;
        d += (p.y > 6 ? 0.16 : 0.05) * fili({onda, p.x * 0.8 - p.z * 0.5, p.y}, 2.6, 0.22);
        verso = p.y > 6 ? unit({0.85, -0.12 * p.x, -0.5}) : V{0, -1, -0.2};
        break;
      }
      case LUNGHI: {
        double b = smax(calotta(p, 0.85, L), -fronte(p, 8.0, 7.6), 0.9);
        b = smax(b, -(p.y + 9 - (p.z > 0 ? 6 : 0)), 0.8);
        d = b + 0.14 * fili({std::atan2(p.x, p.z + 1.4) * 9, p.y, 0}, 1.2, 0.22);
        verso = unit({p.x * 0.09, -1, 0.1 * p.z});
        const double prima = d; const V vb = verso;
        d = 1e9; con_ciocche(0.30, 1.1);
        if (prima < d) verso = vb;
        d = smin(prima, d, 0.7); punta = sat((2 - p.y) / 18);
        break;
      }
      case ASIMMETRICI: {
        double b = smax(calotta(p, 0.85, L), -fronte(p, 7.6, 8.0), 0.5);
        b = smax(b, -(p.y - (p.x < 0 ? 5.2 + 0.2 * p.z : -4.0)), 0.7);      // da una parte rasati
        d = b + 0.14 * fili({p.x * 0.4 + p.z, p.x, p.y}, 2.0, 0.2);
        verso = unit({1, -0.25 * p.x, 0});
        const double prima = d; const V vb = verso; double pt = 0;
        d = 1e9; con_ciocche(0.17, 0.45); pt = punta;
        if (prima < d) { verso = vb; pt = 0; }
        d = smin(prima, d, 0.6); punta = pt * sat((3 - p.y) / 9);
        break;
      }
    }
    return d;
  }
  double baffi(V p, V& verso) const {
    const double x = std::fabs(p.x);
    double d = cono({x, p.y, (p.z - 8.9) * 0.75 + 8.9}, {0.35, -5.5, 9.15}, {3.25, -6.35 + e.sorriso * 0.3, 7.5}, 0.72, 0.22);
    d = smax(d, -(x - 0.05), 0.2) + 0.10 * rumore({x * 1.0 + p.y * 0.8, p.x * 6, p.y * 1.2});
    verso = unit({p.x > 0 ? 0.8 : -0.8, -0.55, 0});
    return d * 0.85;
  }

  // ---- accessori
  double montatura(V p) const {
    const double x = std::fabs(p.x);
    double d = 1e9;
    if (v.occhialini) {                             // tondi, di filo
      const V q{x - 3.25, p.y + 0.25, p.z - 8.15 + 0.10 * (x - 3.2)};
      d = std::hypot(std::hypot(q.x, q.y * 1.06) - 2.05, q.z) - 0.13;
      d = std::min(d, cono({x, p.y, p.z}, {0, 0.75, 8.95}, {1.35, 0.35, 8.35}, 0.13, 0.12));
      d = std::min(d, cono({x, p.y, p.z}, {5.25, 0.2, 7.85}, {7.6 * v.largo, 0.5, -0.8}, 0.13, 0.15));
    }
    if (v.aviatore) {
      const double g = goccia(x, p.y), z = p.z - (8.45 - 0.11 * (x - 1) * (x - 1) * 0.55);
      d = std::hypot(g, z) - 0.17;
      d = std::min(d, cono({x, p.y, p.z}, {0, 1.15, 8.75}, {1.2, 1.15, 8.5}, 0.14, 0.14));
      d = std::min(d, cono({x, p.y, p.z}, {0, 0.35, 8.85}, {0.95, 0.25, 8.5}, 0.12, 0.12));
      d = std::min(d, cono({x, p.y, p.z}, {5.7, 0.8, 7.1}, {7.7 * v.largo, 0.6, -0.8}, 0.16, 0.16));
    }
    if (v.orecchino) d = std::min(d, std::hypot(std::hypot(p.y + 5.35, p.z + 1.0) - 0.75, x - 7.75 * v.largo) - 0.15);
    if (v.occhialoni) for (int s = -1; s <= 1; s += 2) { const V c = p - V{s * 3.0, 6.9, 7.9}; const V q{c.x * 0.93 + s * c.z * 0.36, c.y * 0.90 - c.z * 0.44, 0}; const double z = -s * c.x * 0.36 * 0.9 + c.y * 0.40 + c.z * 0.84; d = std::min(d, std::max(std::fabs(std::hypot(q.x, q.y) - 2.35) - 0.30, std::fabs(z) - 0.75) - 0.10); }
    return d;
  }
  static double goccia(double x, double y) {        // il contorno delle lenti da aviatore: negativo dentro
    const double ax = x - 3.25, ay = y + 0.55;
    const double r = 2.25 + (ay < 0 ? 0.0 : -0.25) + 0.28 * sat(ax / 2.2) * (ay < 0 ? 1 : 0.6);
    return std::hypot(ax * 0.92 + ay * 0.10, ay * (ay > 0 ? 1.12 : 0.98)) - r;
  }
  double lente(V p) const {
    const double x = std::fabs(p.x);
    double d = 1e9;
    if (v.aviatore) { const double z = p.z - (8.45 - 0.0605 * (x - 1) * (x - 1)); d = std::max(goccia(x, p.y) + 0.05, std::fabs(z) - 0.10) * 0.8; }
    if (v.occhialoni) for (int s = -1; s <= 1; s += 2) { const V c = p - V{s * 3.0, 6.9, 7.9}; const V q{c.x * 0.93 + s * c.z * 0.36, c.y * 0.90 - c.z * 0.44, 0}; const double z = -s * c.x * 0.36 * 0.9 + c.y * 0.40 + c.z * 0.84; d = std::min(d, std::max(std::hypot(q.x, q.y) - 2.2, std::fabs(z - 0.25 + 0.05 * (q.x * q.x + q.y * q.y)) - 0.12) * 0.9); }
    return d;
  }
  double stoffa(V p) const {                        // bandana, fasce, cuffie
    double d = 1e9;
    if (v.bandana) { const double f = p.y - 7.2 - 0.12 * p.z; d = std::max(calotta(p, 1.45, v.largo) + 0.07 * std::sin(p.x * 2.2 + p.y * 3), std::fabs(f) - 1.35) * 0.9; d = std::max(d, -calotta(p, 0.6, v.largo)); }
    if (v.occhialoni) { const double f = p.y - 6.4 + 0.02 * p.z; d = std::max(std::max(calotta(p, 1.35, v.largo), std::fabs(f) - 0.75), p.z - 7.0) * 0.9; }
    if (v.cuffia) { const double x = std::fabs(p.x); d = std::min(d, std::max(std::hypot(p.y + 0.9, p.z + 1.0) - 2.9, std::fabs(x - 8.2 * v.largo) - 1.0) - 0.35); d = std::min(d, std::max(std::fabs(std::hypot(p.x, p.y - 2.2) - 9.9) - 0.28, std::fabs(p.z + 1.0) - 0.85) * 0.95); if (p.y < -0.5) d = std::max(d, std::hypot(p.y + 0.9, p.z + 1.0) - 3.3); }
    return d;
  }

  // ---- busto, in coordinate del mondo
  double busto(V p, double& che) const {
    che = 0;
    const double x = std::fabs(p.x), S = v.spalle;
    double d = elli(p - V{0, -27.0, -2.5}, {19.5 * S, 11.0, 8.6});
    d = smin(d, elli(p - V{0, -21.5, -2.5}, {11.0 * S, 7.0, 6.6}), 4.5);
    // pieghe della tuta
    d += 0.16 * nuvola({p.x * 0.35 + p.y * 0.2, p.y * 0.28, p.z * 0.3}) + 0.10 * std::sin(p.x * 0.55 + p.y * 1.0 + 1.5 * std::sin(p.x * 0.2)) * liscia(4, 12, x);
    // colletto alto, aperto davanti
    const double alto = -13.2 - 0.10 * (p.z + 1) - 1.6 * campana(p.x, 2.2) * (p.z > 0);
    const double anello = std::hypot(p.x / (6.6 * v.collo), (p.z + 1.6) / (6.5 * v.collo)) - 1;
    double c = std::max(std::fabs(anello * 6.0 - (alto - p.y) * 0.16) - 0.42, std::max(p.y - alto, -22 - p.y)) - 0.22;
    c = std::max(c, -(x - 0.12 - 0.25 * (p.y + 19) * (p.y > -19)) * (p.z > 0 ? 1 : -1));
    if (c * 0.75 < d) { che = 1; }
    d = smin(d, c * 0.75, 0.5);
    // cerniera
    const double z = std::max(std::hypot(p.x, (p.z - superficie_(p)) * 0.6) - 0.28, p.y + 18.4);
    if (z < d) { che = 2; d = z * 0.8; }
    return d;
  }
  double superficie_(V p) const { const double r = 1 - (p.y + 21.5) * (p.y + 21.5) / 49.0; return -2.5 + 6.6 * std::sqrt(std::max(0.0, r)) + 0.35; }

  struct Tocco { double d; Mat m; };
  Tocco mappa(V w) const {
    Tocco t{1e9, NULLA};
    const auto metti = [&](double d, Mat m) { if (d < t.d) t = {d, m}; };
    const V p = dentro(w);
    const double lontano = lung(p - V{0, 1, -1}) - 16;
    if (lontano > 3) t = {lontano, NULLA};
    else {
      double te = pelle(p);
      metti(te, PELLE);
      if (p.z > 3 && std::fabs(p.y) < 2.5) metti(occhio(p), OCCHIO);
      V vv; double pt;
      metti(chioma(p, vv, pt) * 0.72, CHIOMA);
      if (v.baffi) metti(baffi(p, vv), CHIOMA);
      if (e.aperta > 0) metti(std::max(elli(p - V{0, -6.6, 5.4}, {2.35, 2.2, 2.75}), std::max(-(p.y - linea_labbra(p.x) + e.aperta * 0.45), p.y + 5.6)), DENTI);
      metti(montatura(p) * 0.9, METALLO);
      metti(lente(p), LENTE);
      metti(stoffa(p), STOFFA);
      if (v.taglio == LUNGHI && w.y < -8) { }
    }
    double che;
    const double collo = std::max(cono({w.x, w.y, w.z}, {0, -7, -1.8}, {0, -22, -2.6}, 4.9 * v.collo, 5.4 * v.collo), -30 - w.y);
    if (collo < t.d) t = {t.m == PELLE ? smin(collo, t.d, 1.4) : collo, PELLE}; else if (t.m == PELLE) t.d = smin(collo, t.d, 1.4);
    if (const double b = busto(w, che); b < t.d) t = {b, TUTA};
    if (v.taglio == LUNGHI && lontano > 3) { V vv; double pt; metti(std::max(chioma(p, vv, pt), lontano - 30) * 0.72, CHIOMA); }
    return t;
  }
  V normale(V p, double h) const {
    const V a{1, -1, -1}, b{-1, -1, 1}, c{-1, 1, -1}, d{1, 1, 1};
    return unit(a * mappa(p + a * h).d + b * mappa(p + b * h).d + c * mappa(p + c * h).d + d * mappa(p + d * h).d);
  }
};

// ---- luce -----------------------------------------------------------------------------------------------------------
struct Quadro { double cx, cy, alto; };             // centro e altezza inquadrata, cm

V ambiente(V d) {                                   // ciò che si riflette in lenti e metallo: pista, cielo, box
  const double h = d.y;
  V c = h > 0 ? mix(V{0.75, 0.80, 0.88}, V{0.10, 0.22, 0.55}, sat(h * 1.6)) : mix(V{0.42, 0.36, 0.30}, V{0.05, 0.05, 0.06}, sat(-h * 2.2));
  c = mix(c, V{1.5, 1.4, 1.2}, campana(d.y - 0.42 - 0.2 * d.x, 0.10) * liscia(-0.9, -0.1, d.x) * liscia(0.6, 0.0, d.x));
  return c;
}

V colore(const Testa& T, V p, V n, V vista, Mat m, double ao, double sole_) {
  const Volto& v = T.v;
  const V chiave = unit({-0.62, 0.62, 0.72}), dietro = unit({0.80, 0.30, -0.62}), riempi = unit({0.8, 0.05, 0.6});
  const V l_chiave{2.35, 2.12, 1.82}, l_dietro = mix(V{0.9, 0.95, 1.1}, v.sfondo * 1.2, 0.45) * 1.9, l_cielo{0.36, 0.42, 0.56}, l_terra{0.24, 0.18, 0.15}, l_riempi{0.26, 0.30, 0.42};
  const V q = T.dentro(p);
  const double nk = dot(n, chiave), nd = dot(n, dietro), nr = dot(n, riempi), fr = std::pow(1 - sat(dot(n, vista)), 4);
  const V amb = mix(l_terra, l_cielo, 0.5 + 0.5 * n.y) * ao;
  const V meta = unit(chiave + vista);
  const auto lucido = [&](double esp) { return std::pow(sat(dot(n, meta)), esp) * (esp + 8) / 25 * sole_ * sat(nk * 4); };
  if (m == PELLE) {
    V a = v.pelle;
    const double x = std::fabs(q.x);
    // la pelle non è una vernice: più rossa su naso, guance e orecchie, più fredda sotto gli occhi e sulla mascella
    const double rosso = 0.55 * campana(std::hypot(x - 4.0, q.y + 2.6), 2.2) + 0.5 * campana(std::hypot(q.x, q.y + 3.6), 1.4) + 0.7 * liscia(6.6, 7.6, x) * (q.y < 2) + 0.2 * campana(std::hypot(q.x, q.y + 9.5), 1.6);
    a = mix(a, a * V{1.18, 0.72, 0.66}, sat(rosso));
    a = a * (1 + 0.06 * nuvola(q * 1.3));
    if (q.z > 0 && q.y > -12) {
      const double borsa = campana(std::hypot((x - 3.2) * 0.7, q.y + 1.35), 0.75);
      a = mix(a, a * V{0.80, 0.72, 0.80}, borsa * (0.35 + 0.4 * v.eta));
      if (v.lentiggini > 0) {
        const int i = static_cast<int>(std::floor(q.x * 2.1 + 100)), j = static_cast<int>(std::floor(q.y * 2.1 + 100));
        double s = 0;
        for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) { const double u = (i + di + caso(i + di, j + dj, 1) - 100) / 2.1, w = (j + dj + caso(i + di, j + dj, 2) - 100) / 2.1; if (caso(i + di, j + dj, 3) < 0.62) s = std::max(s, campana(std::hypot(q.x - u, q.y - w), 0.13 + 0.07 * caso(i + di, j + dj, 4))); }
        a = mix(a, a * V{0.66, 0.42, 0.30}, s * v.lentiggini * (campana(std::hypot((x - 3.0) * 0.55, q.y + 2.4), 1.7)));
      }
      if (v.barba > 0) {
        double k = std::max(liscia(-4.6, -6.6, q.y) * liscia(2.0, 3.6, x + (q.y < -8 ? 3 : 0)), std::max(campana(std::hypot(q.x * 0.36, q.y + 5.45), 0.75), campana(std::hypot(q.x * 0.55, q.y + 9.6), 1.5)));
        k = std::max(k, liscia(5.0, 6.4, x) * liscia(1.5, -2, q.y));
        const double punti = 0.55 + 0.45 * rumore({q.x * 7, q.y * 7, q.z * 7});
        a = mix(a, mix(a, v.chioma, 0.55) * V{0.72, 0.74, 0.82}, sat(k) * v.barba * punti);
      }
      // labbra
      const double t = T.pieno(q.x), ll = T.linea_labbra(q.x), ap = T.e.aperta * t;
      if (t > 0 && q.z > 5.5) {
        const double cuore = 0.13 * campana(x - 0.75, 0.45) - 0.16 * campana(q.x, 0.4);
        const double su = ll + (0.92 * v.spesse + cuore) * t + ap * 0.4, giu = ll - 1.12 * v.spesse * t - ap * 0.75;
        const double k = liscia(su + 0.10, su - 0.10, q.y) * liscia(giu - 0.14, giu + 0.14, q.y) * liscia(0, 0.3, t);
        a = mix(a, v.labbra * (1 + 0.12 * rumore({q.x * 6, 0, 1})), k * (0.55 + 0.30 * v.trucco));
        if (std::fabs(q.y - ll + ap * 0.15) < 0.10 + ap * 0.6) a = mix(a, V{0.07, 0.015, 0.015}, 0.75 * t);
      }
      if (T.e.aperta > 0 && T.cavo(q) < 0.06 && q.z < T.fuori_labbra(q.x) - 0.45) a = V{0.09, 0.02, 0.02};
      // sopracciglia
      double u; const double b = T.sopracciglio(q.x, q.y, u);
      const double larga = 0.44 * v.ciglia * (1.05 - 0.6 * sat(u)) * liscia(-0.10, 0.1, u) * liscia(1.08, 0.75, u);
      if (larga > 0.02 && q.z > 3) a = mix(a, mix(v.chioma, V{0.03, 0.02, 0.02}, 0.45), sat(1.25 * campana(b, larga)) * (0.80 + 0.20 * rumore({(q.x * (q.x > 0 ? 1 : -1)) * 4 - q.y * 5, q.y, 2})) * liscia(0.02, 0.15, larga));
      // orlo delle palpebre e trucco
      const V s{x - 3.2, q.y, q.z - 5.75};
      if (q.z > 5 && lung(s) < 1.75) {
        const double pa = v.apertura * T.e.palpebra, tl = v.obliqui * s.x, su = 0.62 * pa - 0.30 * s.x * s.x + tl + (s.x > 0 ? 0.05 : 0), giu = -0.50 * (0.6 + 0.4 * pa) + 0.20 * s.x * s.x + tl;
        const double orlo = std::max(campana(s.y - su, 0.13 + 0.09 * v.trucco), 0.5 * campana(s.y - giu, 0.09)) * liscia(1.75, 1.3, std::fabs(s.x));
        a = mix(a, V{0.045, 0.028, 0.03}, sat(orlo * (0.65 + 0.6 * v.trucco)));
        if (v.trucco > 0 && s.y > su) a = mix(a, mix(a * 0.6, v.tuta * 0.5, 0.45), 0.55 * v.trucco * liscia(1.7, 0.7, s.y - su) * campana(s.x - 0.2, 1.6));
      }
      if (v.cerotto) {                              // sullo zigomo, con la garza
        const double cx = q.x + 4.3, cy = q.y + 3.0, cu = cx * 0.92 + cy * 0.39, cv_ = -cx * 0.39 + cy * 0.92;
        if (std::fabs(cu) < 1.45 && std::fabs(cv_) < 0.52) a = std::fabs(cu) < 0.55 ? V{0.86, 0.74, 0.58} : V{0.80, 0.60, 0.42} * (std::fmod(std::fabs(cu * 5) + 0.5, 1.0) < 0.25 && std::fmod(std::fabs(cv_ * 5) + 0.5, 1.0) < 0.3 ? 0.7 : 1.0);
      }
      if (v.taglio == ASIMMETRICI && q.x < 0 && q.y > -2.5 && Testa::calotta(q, 0, v.largo) < 0.5 && q.z < 3.4 + 0.25 * (q.y - 3)) a = mix(a, v.chioma * 0.4, 0.62 + 0.25 * rumore(q * 8));
    }
    // luce avvolgente, col bordo d'ombra che vira al rosso
    const double av = 0.28;
    const V dif{sat((nk + av) / (1 + av)) * mix(1, sole_, 0.86), sat((nk + av * 0.45) / (1 + av * 0.45)) * mix(1, sole_, 0.95), sat((nk + av * 0.3) / (1 + av * 0.3)) * sole_};
    V c = a * (dif * l_chiave + amb * 1.15 + l_riempi * sat(nr) * ao) + a * l_dietro * sat(nd) * 0.65 * ao;
    const double unto = 0.55 + 0.45 * campana(q.x, 2.2);
    c = c + V{1, 0.95, 0.9} * ((lucido(22) * 0.055 + lucido(90) * 0.05) * unto) + l_dietro * fr * 0.22 * sat(nd + 0.5);
    const double lb = T.pieno(q.x) > 0 && q.z > 5.5 && std::fabs(q.y - T.linea_labbra(q.x) + 0.4) < 0.7 ? 1 : 0;
    return c + V{1, 0.92, 0.9} * (lucido(60) * 0.16 * lb);
  }
  if (m == OCCHIO) {
    const double lato = q.x > 0 ? 1 : -1;
    const V s = unit(V{q.x - lato * 3.2, q.y, q.z - 5.75});
    // lo sguardo va verso chi guarda, anche con la testa girata
    const V mira = unit({std::sin(v.gira) * -0.85, std::sin(v.china) * 0.6 + 0.02, 1});
    const double r = std::acos(std::clamp(dot(s, mira), -1.0, 1.0));
    V a = V{0.80, 0.76, 0.72} * (1 - 0.25 * sat(std::fabs(s.x) * 1.1));
    const double iri = 0.47;
    if (r < iri + 0.03) {
      const double an = std::atan2(s.y - mira.y, s.x - mira.x), raggi = 0.75 + 0.35 * rumore({std::cos(an) * 9, std::sin(an) * 9, r * 5});
      const V ir = v.iride * raggi * mix(1.35, 0.55, liscia(0.22, iri, r)) * (s.y < mira.y ? 1.35 : 0.85);
      a = mix(ir, a, liscia(iri - 0.02, iri + 0.03, r));
      a = mix(V{0.008, 0.008, 0.010}, a, liscia(0.18, 0.22, r));
    }
    const double pa = v.apertura * T.e.palpebra, ombra = liscia(0.05, 0.75, 0.62 * pa - q.y);     // la palpebra fa ombra sul bulbo
    V c = a * (l_chiave * (0.62 * sat(nk + 0.35) * mix(0.5, 1, sole_)) + amb * 1.4 + l_riempi * 0.6) * mix(0.42, 1.0, ombra);
    const V h1 = unit(mira + V{-0.20, 0.22, 0}), h2 = unit(mira + V{0.17, -0.18, 0});
    c = c + V{2.4, 2.3, 2.2} * liscia(0.125, 0.085, std::acos(std::clamp(dot(s, h1), -1.0, 1.0))) + V{0.35, 0.42, 0.55} * liscia(0.10, 0.05, std::acos(std::clamp(dot(s, h2), -1.0, 1.0)));
    return c;
  }
  if (m == CHIOMA) {
    V ta; double pt;
    if (v.baffi && q.y < -4 && q.z > 5) { T.baffi(q, ta); pt = 0; } else T.chioma(q, ta, pt);
    V a = mix(v.chioma, v.punta, v.taglio == PUNTE ? liscia(0.25, 0.7, pt) : pt * 0.8);
    a = a * (1 + 0.30 * rumore({q.x * 5 + ta.x, q.y * 0.9, q.z * 5}) + 0.18 * rumore({q.x * 11, q.y * 1.7, q.z * 11}));
    // riflesso allungato lungo il capello
    const double tl = dot(ta, meta), sp1 = std::pow(std::sqrt(std::max(0.0, 1 - tl * tl)), 60), tl2 = dot(ta, unit(dietro + vista)), sp2 = std::pow(std::sqrt(std::max(0.0, 1 - tl2 * tl2)), 24);
    V c = a * (l_chiave * (sat(nk * 0.8 + 0.2) * sole_) + amb * 1.1 + l_riempi * sat(nr) * ao * 0.8);
    c = c + mix(a * 2.2, V{0.9, 0.85, 0.8}, 0.25) * (sp1 * 0.55 * sole_ * sat(nk + 0.3)) + (a + V{0.05, 0.05, 0.06}) * l_dietro * (sp2 * sat(nd + 0.25) * 0.75);
    return c;
  }
  if (m == DENTI) return V{1.05, 0.98, 0.86} * (0.45 + 0.75 * sat(nk + 0.4)) * mix(0.45, 1, ao) * (std::fmod(std::fabs(q.x) * 1.35 + 0.02, 1.0) < 0.07 ? 0.55 : 1.0);
  if (m == LENTE) {
    const V r = n * (2 * dot(n, vista)) - vista;
    const V base = v.aviatore ? mix(V{0.030, 0.022, 0.018}, V{0.20, 0.11, 0.05}, liscia(1.2, -2.6, q.y)) : V{0.05, 0.16, 0.13};
    return base * 1.4 + ambiente(r) * (0.10 + 0.75 * fr);
  }
  if (m == METALLO) {
    const V r = n * (2 * dot(n, vista)) - vista;
    const V tinta_ = v.aviatore || v.orecchino ? V{1.0, 0.78, 0.38} : v.occhialoni ? V{0.42, 0.44, 0.48} : V{0.80, 0.82, 0.86};
    return tinta_ * (ambiente(r) * 0.75 + amb * 0.3 + l_chiave * lucido(40) * 0.4);
  }
  V a;
  double lustro = 0.03;
  if (m == STOFFA) {
    a = v.cuffia ? V{0.05, 0.05, 0.06} : v.occhialoni ? V{0.05, 0.045, 0.05} : v.tuta * 0.85;
    if (v.bandana) { const double i = std::floor(q.x * 0.9 + 50), j = std::floor((q.y - 0.12 * q.z) * 0.9 + 50); const double u = q.x * 0.9 + 50 - i - 0.5, w = (q.y - 0.12 * q.z) * 0.9 + 50 - j - 0.5; if (std::hypot(u, w) < 0.23) a = V{0.85, 0.83, 0.80}; }
    if (v.cuffia) lustro = 0.10;
  } else {
    double che; T.busto(p, che);
    a = v.tuta;
    const double x = std::fabs(p.x);
    // spalline, bande e toppe della tuta
    if (che == 1) a = v.tuta2;
    else if (che == 2) { a = V{0.30, 0.31, 0.33} * (std::fmod(std::fabs(p.y) * 2.2, 1.0) < 0.5 ? 1.6 : 0.6); lustro = 0.25; }
    else {
      const double banda = x - 10.2 - 0.32 * (p.y + 20);
      if (std::fabs(banda) < 1.25) a = v.tuta2;
      else if (std::fabs(banda) < 1.55) a = v.tuta * 0.35;
      if (std::hypot((p.x - 6.2) * 0.9, p.y + 22.6) < 1.75) a = std::hypot((p.x - 6.2) * 0.9, p.y + 22.6) < 1.5 ? mix(v.tuta2, V{0.9, 0.9, 0.88}, 0.7) : v.tuta * 0.3;
      if (std::fabs(p.x + 6.2) < 2.4 && std::fabs(p.y + 22.6) < 0.95) a = std::fabs(p.x + 6.2) < 2.15 && std::fabs(p.y + 22.6) < 0.72 ? (std::fmod(std::fabs(p.x * 1.6 + 40), 1.0) < 0.62 && std::fabs(p.y + 22.6) < 0.36 ? V{0.08, 0.08, 0.10} : V{0.88, 0.87, 0.82}) : v.tuta * 0.3;
      a = a * (0.93 + 0.07 * std::sin(p.x * 14) * std::sin(p.y * 14));
      if (v.id == "SV") lustro = 0.22;              // la sua è di pelle
    }
  }
  return a * (l_chiave * (sat(nk * 0.9 + 0.1) * sole_) + amb * 1.1 + l_riempi * sat(nr) * ao) + a * l_dietro * sat(nd) * 0.6 * ao + V{1, 1, 1} * (lucido(18) * lustro) + l_dietro * (fr * 0.10 * sat(nd + 0.4));
}

V sfondo(const Volto& v, double u, double w) {      // u, w in 0..1: bande oblique sfocate coi colori del pilota, più chiare dietro la testa
  const double o = u * 0.9 + w * 0.7;
  V c = mix(v.sfondo * 0.16, v.sfondo * 0.55, campana(std::hypot(u - 0.42, (w - 0.42) * 1.1), 0.52));
  const double b = std::fmod(o * 3.1 + 10, 1.0), f = liscia(0.0, 0.05, b) * liscia(0.42, 0.37, b);
  c = mix(c, c * 1.45 + v.tuta2 * 0.045, f * 0.8);
  const double b2 = std::fmod(o * 3.1 + 10.55, 1.0);
  c = mix(c, v.tuta2 * 0.22, liscia(0.0, 0.02, b2) * liscia(0.07, 0.05, b2) * 0.7);
  return c * mix(1.0, 0.62, liscia(0.45, 1.0, w));
}

std::vector<V> dipingi(const Volto& v, const Aria& e, const Quadro& q, int w, int h, int ss) {
  const Testa T(v, e);
  std::vector<V> im(static_cast<size_t>(w * h));
  std::atomic<int> riga{0};
  const auto lavora = [&] {
    for (int y; (y = riga++) < h;)
      for (int x = 0; x < w; ++x) {
        V somma;
        for (int j = 0; j < ss; ++j)
          for (int i = 0; i < ss; ++i) {
            const double px = (x + (i + 0.5) / ss) / w, py = (y + (j + 0.5) / ss) / h;
            const double lontano = 78;
            const V mira{q.cx + (px - 0.5) * q.alto * w / h, q.cy + (0.5 - py) * q.alto, 0}, occhio{q.cx * 0.5, q.cy + 3, lontano};
            const V dir = unit(mira - occhio);
            double t = lontano - 24;
            V c = sfondo(v, px, py);
            for (int k = 0; k < 190 && t < lontano + 22; ++k) {
              const V p = occhio + dir * t;
              const auto r = T.mappa(p);
              if (r.d < 0.004) {
                const V n = T.normale(p, r.m == CHIOMA ? 0.03 : 0.012);
                double ao = 0, peso = 1;
                for (int a = 1; a <= 5; ++a) { const double hh = 0.28 * a * a * 0.5 + 0.05; ao += (hh - T.mappa(p + n * hh).d) * peso; peso *= 0.62; }
                ao = sat(1 - 0.55 * ao);
                const V luce = unit({-0.62, 0.62, 0.72});
                double om = 1, s = 0.18;
                for (int a = 0; a < 34 && s < 22 && om > 0.01; ++a) { const double d = T.mappa(p + n * 0.05 + luce * s).d; om = std::min(om, 0.5 + 0.5 * d * 9 / s); if (om < 0) om = 0; s += std::clamp(d, 0.12, 1.6); }
                om = om * om * (3 - 2 * om);
                c = colore(T, p, n, dir * -1, r.m, ao, om);
                break;
              }
              t += r.d * 0.85;
            }
            // pellicola: spalla morbida sulle luci
            const auto f = [](double z) { z *= 0.72; return sat((z * (2.51 * z + 0.03)) / (z * (2.43 * z + 0.59) + 0.14)); };
            somma = somma + V{f(c.x), f(c.y), f(c.z)};
          }
        im[static_cast<size_t>(y * w + x)] = somma * (1.0 / (ss * ss));
      }
  };
  std::vector<std::thread> squadra;
  for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency(), 2u, 16u); ++i) squadra.emplace_back(lavora);
  for (auto& s : squadra) s.join();
  // un po' di nitidezza prima di ridurre i colori
  std::vector<V> out = im;
  for (int y = 1; y < h - 1; ++y) for (int x = 1; x < w - 1; ++x) { const auto a = [&](int i, int j) { return im[static_cast<size_t>((y + j) * w + x + i)]; }; const V m = (a(-1, 0) + a(1, 0) + a(0, -1) + a(0, 1)) * 0.25, c = a(0, 0); const V d = c + (c - m) * 0.55; out[static_cast<size_t>(y * w + x)] = {sat(d.x), sat(d.y), sat(d.z)}; }
  return out;
}

// ---- colori --------------------------------------------------------------------------------------------------------
V oklab(V c) {
  const double l = std::cbrt(0.4122214708 * c.x + 0.5363325363 * c.y + 0.0514459929 * c.z), m = std::cbrt(0.2119034982 * c.x + 0.6806995451 * c.y + 0.1073969566 * c.z), s = std::cbrt(0.0883024619 * c.x + 0.2817188376 * c.y + 0.6299787005 * c.z);
  return {0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s};
}
V da_oklab(V c) {
  const double l = std::pow(c.x + 0.3963377774 * c.y + 0.2158037573 * c.z, 3), m = std::pow(c.x - 0.1055613458 * c.y - 0.0638541728 * c.z, 3), s = std::pow(c.x - 0.0894841775 * c.y - 1.2914855480 * c.z, 3);
  return {4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s, -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s, -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s};
}
std::uint32_t intero(V c) { const auto g = [](double v) { v = sat(v); return static_cast<std::uint32_t>(std::lround((v <= 0.0031308 ? v * 12.92 : 1.055 * std::pow(v, 1 / 2.4) - 0.055) * 255)); }; return (g(c.x) << 16) | (g(c.y) << 8) | g(c.z); }
double lontani(V a, V b) { const V d = a - b; return d.x * d.x * 1.4 + d.y * d.y * 1.6 + d.z * d.z * 1.6; }

std::vector<V> scegli_colori(const std::vector<V>& im, int n) {      // medie mobili, partenza dai punti più lontani fra loro
  std::vector<V> c{im[0]};
  std::vector<double> d(im.size(), 1e9);
  while (static_cast<int>(c.size()) < n) {
    size_t piu = 0;
    for (size_t i = 0; i < im.size(); ++i) { d[i] = std::min(d[i], lontani(im[i], c.back())); if (d[i] * (0.6 + 0.4 * caso(static_cast<int>(i), 0, 5)) > d[piu] * 0.8) piu = i; }
    c.push_back(im[piu]);
  }
  for (int g = 0; g < 14; ++g) {
    std::vector<V> s(c.size()); std::vector<double> q(c.size());
    for (const V& p : im) { size_t k = 0; double m = 1e9; for (size_t j = 0; j < c.size(); ++j) if (const double e = lontani(p, c[j]); e < m) { m = e; k = j; } s[k] = s[k] + p; ++q[k]; }
    for (size_t j = 0; j < c.size(); ++j) if (q[j] > 0) c[j] = s[j] * (1 / q[j]);
  }
  std::sort(c.begin(), c.end(), [](V a, V b) { return a.x < b.x; });
  return c;
}
// diffusione dell'errore a metà forza: sfumature lisce senza rumore
std::vector<std::uint8_t> riduci(std::vector<V> im, int w, int h, const std::vector<std::pair<int, V>>& tav, double forza) {
  std::vector<std::uint8_t> out(im.size());
  for (int y = 0; y < h; ++y)
    for (int r = 0; r < w; ++r) {
      const int x = y % 2 ? w - 1 - r : r, v = y % 2 ? -1 : 1;
      const auto i = static_cast<size_t>(y * w + x);
      size_t k = 0; double m = 1e9;
      for (size_t j = 0; j < tav.size(); ++j) if (const double e = lontani(im[i], tav[j].second); e < m) { m = e; k = j; }
      out[i] = static_cast<std::uint8_t>(tav[k].first);
      const V e = (im[i] - tav[k].second) * forza;
      const auto dai = [&](int dx, int dy, double q) { if (x + dx >= 0 && x + dx < w && y + dy < h) { V& z = im[static_cast<size_t>((y + dy) * w + x + dx)]; z = z + e * q; } };
      dai(v, 0, 7.0 / 16); dai(-v, 1, 3.0 / 16); dai(0, 1, 5.0 / 16); dai(v, 1, 1.0 / 16);
    }
  return out;
}
void salva(const std::string& file, const std::vector<std::uint8_t>& p, int w, int h, const std::array<std::uint32_t, 256>& rgb_) {
  std::ofstream f(file, std::ios::binary);
  const int riga = (w + 3) / 4 * 4;
  const std::uint32_t off = 54 + 1024, dim = off + static_cast<std::uint32_t>(riga * h);
  std::uint8_t t[54]{};
  const auto p32 = [&](int o, std::uint32_t v) { for (int i = 0; i < 4; ++i) t[o + i] = static_cast<std::uint8_t>(v >> (8 * i)); };
  t[0] = 'B'; t[1] = 'M'; p32(2, dim); p32(10, off); p32(14, 40); p32(18, static_cast<std::uint32_t>(w)); p32(22, static_cast<std::uint32_t>(h)); t[26] = 1; t[28] = 8; p32(34, static_cast<std::uint32_t>(riga * h)); p32(46, 256);
  f.write(reinterpret_cast<const char*>(t), 54);
  for (const auto c : rgb_) { const char q[4] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16), 0}; f.write(q, 4); }
  std::vector<char> r(static_cast<size_t>(riga));
  for (int y = h - 1; y >= 0; --y) { std::copy_n(p.begin() + y * w, w, r.begin()); f.write(r.data(), riga); }
  if (!f) std::fprintf(stderr, "non riesco a scrivere %s\n", file.c_str());
}

std::vector<Volto> sei() {
  std::vector<Volto> r;
  { Volto v{"BR", 1, rgb(0xe8b090), rgb(0xa8481c), rgb(0xe08038), rgb(0x3c6844), rgb(0xe8b010), rgb(0x1c7a3c), rgb(0xc89018), rgb(0xc06a5c), SCOMPIGLIATI};
    v.largo = 1.03; v.mascella = 0.94; v.mento = 0.86; v.naso_l = 0.92; v.naso_w = 1.08; v.arco = 0.8; v.occhi = 1.08; v.apertura = 1.28; v.ciglia = 0.75; v.ciglia_alto = 0.55; v.orecchie = 1.22; v.collo = 0.86; v.spalle = 0.92; v.lentiggini = 1; v.gira = 0.24; v.piega = 0.06; r.push_back(v); }
  { Volto v{"OP", 2, rgb(0xdca488), rgb(0xa8acb0), rgb(0xe8eaec), rgb(0x5a7a98), rgb(0x9aa4b0), rgb(0x1c3c88), rgb(0x3c5a90), rgb(0xa86258), INDIETRO};
    v.largo = 0.97; v.mascella = 1.0; v.mento = 1.02; v.naso_l = 1.10; v.naso_w = 1.05; v.arco = 1.08; v.apertura = 0.88; v.ciglia = 1.15; v.eta = 1; v.baffi = true; v.occhialini = true; v.spesse = 0.8; v.gira = -0.30; r.push_back(v); }
  { Volto v{"JS", 3, rgb(0xc88a64), rgb(0x1c1410), rgb(0x3a2a20), rgb(0x3c2414), rgb(0xb01818), rgb(0xe0dcd4), rgb(0x902020), rgb(0x9c5648), RIGA};
    v.largo = 0.97; v.mascella = 1.12; v.mento = 1.14; v.zigomi = 1.12; v.naso_l = 1.03; v.arco = 1.2; v.apertura = 0.76; v.ciglia = 1.3; v.ciglia_alto = -0.25; v.spesse = 0.85; v.barba = 0.75; v.collo = 1.05; v.spalle = 1.06; v.gira = 0.34; v.cuffia = true; r.push_back(v); }
  { Volto v{"CC", 4, rgb(0xecb494), rgb(0xc88830), rgb(0xf4d488), rgb(0x3878b0), rgb(0xe07898), rgb(0xe8e2dc), rgb(0xd06888), rgb(0xc83c50), LUNGHI};
    v.largo = 0.94; v.mascella = 0.84; v.mento = 0.80; v.zigomi = 1.05; v.naso_l = 0.88; v.naso_w = 0.78; v.arco = 0.62; v.occhi = 1.10; v.apertura = 1.18; v.obliqui = 0.06; v.ciglia = 0.55; v.ciglia_alto = 0.35; v.bocca = 0.86; v.spesse = 0.95; v.orecchie = 0.85; v.collo = 0.78; v.spalle = 0.84; v.trucco = 0.75; v.lentiggini = 0.35; v.bandana = true; v.gira = -0.26; v.piega = -0.07; r.push_back(v); }
  { Volto v{"HW", 5, rgb(0xb07c5c), rgb(0x5c1c78), rgb(0xc060c8), rgb(0x6a4820), rgb(0x5c2470), rgb(0x40a040), rgb(0x6a3088), rgb(0x8c2848), ASIMMETRICI};
    v.largo = 0.98; v.mascella = 0.95; v.mento = 0.92; v.zigomi = 1.14; v.naso_l = 0.92; v.naso_w = 0.90; v.arco = 0.75; v.occhi = 1.05; v.apertura = 0.98; v.obliqui = 0.10; v.bocca = 0.92; v.ciglia = 0.8; v.ciglia_alto = 0.1; v.spesse = 1.05; v.orecchie = 0.9; v.collo = 0.84; v.spalle = 0.94; v.trucco = 0.9; v.cerotto = true; v.occhialoni = true; v.orecchino = true; v.gira = 0.26; v.piega = 0.08; r.push_back(v); }
  { Volto v{"SV", 6, rgb(0xd8a080), rgb(0x18120e), rgb(0xf0dc9c), rgb(0x607078), rgb(0x141418), rgb(0x8c1418), rgb(0x505864), rgb(0xa05c50), PUNTE};
    v.largo = 0.95; v.mascella = 1.06; v.mento = 1.06; v.zigomi = 1.2; v.naso_l = 1.06; v.naso_w = 0.95; v.arco = 1.1; v.apertura = 0.8; v.ciglia = 1.05; v.barba = 0.6; v.eta = 0.35; v.spesse = 0.9; v.aviatore = true; v.orecchino = true; v.gira = -0.36; v.china = 0.05; r.push_back(v); }
  return r;
}
// i volti delle mod comprese col gioco: si fanno solo chiedendoli per nome
std::vector<Volto> delle_mod() {
  std::vector<Volto> r;
  { Volto v{"PIA", 3, rgb(0xe0a88c), rgb(0xb8b4b0), rgb(0xf2efe8), rgb(0x5c4424), rgb(0x7c1c30), rgb(0xe8d8b0), rgb(0x6c8c58), rgb(0xb84850), RIGA};
    v.largo = 1.05; v.mascella = 0.92; v.mento = 0.88; v.zigomi = 1.10; v.naso_l = 1.04; v.naso_w = 1.02; v.arco = 0.74; v.occhi = 1.04; v.apertura = 1.02; v.ciglia = 0.7; v.ciglia_alto = 0.2; v.bocca = 0.96; v.orecchie = 1.05; v.collo = 0.82; v.spalle = 0.88; v.trucco = 0.35; v.eta = 1; v.occhialini = true; v.orecchino = true; v.gira = 0.27; v.piega = 0.05; r.push_back(v); }
  return r;
}
Aria aria(const std::string& id, int quale) {      // 0 neutro, 1 lieto, 2 cupo: ognuno a modo suo
  if (quale == 0) return id == "BR" ? Aria{0.45, 0.0, 0.5, 1.05} : id == "OP" ? Aria{0.05, 0, 0.1, 1} : id == "JS" ? Aria{-0.05, 0, -0.5, 0.92} : id == "CC" ? Aria{0.75, 0.0, 0.2, 1} : id == "PIA" ? Aria{0.6, 0, 0.25, 0.95} : id == "HW" ? Aria{0.55, 0, -0.35, 0.9} : Aria{0.12, 0, -0.3, 0.9};
  if (quale == 1) return id == "SV" || id == "JS" ? Aria{0.75, 0.0, -0.15, 0.9} : Aria{1.0, 0.55, 0.45, 0.92};
  return id == "SV" || id == "JS" || id == "HW" ? Aria{-0.65, 0, -1.1, 0.72} : Aria{-0.75, 0, 0.9, 0.82};
}
}  // namespace

int main(int n, char** a) {
  if (n < 2) { std::puts("volti CARTELLA [ID[,ID...]] [finezza]"); return 2; }
  const std::string quali = n > 2 ? a[2] : "", dove = a[1];
  const int ss = n > 3 ? std::atoi(a[3]) : 3;
  const auto fissa = grafica::Tavolozza::crea(0, "rosso");
  auto tutti = sei();
  for (const auto& v : delle_mod()) if (quali.find(v.id) != std::string::npos) tutti.push_back(v);
  for (const auto& v : tutti) {
    if (!quali.empty() && quali.find(v.id) == std::string::npos) continue;
    const auto lab = [](std::vector<V> im) { for (auto& p : im) p = oklab(p); return im; };
    {
      const int w = 224, h = 280;
      const auto im = lab(dipingi(v, aria(v.id, 0), {0, -4.7, 38.5}, w, h, ss));
      const auto c = scegli_colori(im, grafica::COLORI_RITRATTO);
      std::vector<std::pair<int, V>> tav;
      auto p = fissa.rgb;
      for (size_t i = 0; i < c.size(); ++i) { tav.push_back({grafica::PRIMO_COLORE + static_cast<int>(i), c[i]}); p[static_cast<size_t>(grafica::PRIMO_COLORE) + i] = intero(da_oklab(c[i])); }
      salva(dove + "/" + v.id + "_grande.bmp", riduci(im, w, h, tav, 0.7), w, h, p);
    }
    const char* N[] = {"neutro", "lieto", "cupo"};
    for (int k = 0; k < 3; ++k) {
      const int w = 72, h = 88;
      const auto im = lab(dipingi(v, aria(v.id, k), {0, -0.6, 27.5}, w, h, ss + 2));
      std::vector<std::pair<int, V>> tav;
      for (int i = 1; i < 256; ++i) { const int r = i / 16; if ((r >= grafica::CIELO && r <= grafica::ACQUA) || r == grafica::VERNICE) continue; const auto q = fissa.rgb[static_cast<size_t>(i)]; tav.push_back({i, oklab(rgb(q))}); }
      salva(dove + "/" + v.id + "_" + N[k] + ".bmp", riduci(im, w, h, tav, 0.75), w, h, fissa.rgb);
    }
    std::printf("%s fatto\n", v.id.c_str());
  }
}
