#include "grafica/livrea.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "grafica/corredo.hpp"
#include "grafica/trame.hpp"

namespace grafica {
namespace {
enum Quale { NESSUNA, STRISCE, SFALSATA, FILETTI, FASCIA, BICOLORE, TETTO, CUNEO, DIAGONALI, FRECCE, TRAMONTO, FULMINE, SCACCHI, FIAMME, MEZZA, TESTACODA, MIMETICA, ABBAGLIO, ESAGONI, PENNELLATE, SCHIZZI, TIGRE };
double dolce(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); }
int cella(double x) { return static_cast<int>(std::floor(x)); }
double mosso(double x, double y, std::uint32_t seme) { return rumore(static_cast<float>(x + 64), static_cast<float>(y + 64), 256, seme); }

// ---- lettere: una griglia da 4 per 6, coppie di cifre "xy" con la y in su; più tratti separati da una barra
const char* tratti(char c) {
  switch (c) {
    case '0': case 'O': return "10 30 41 45 36 16 05 01 10";
    case '1': return "04 26 20";
    case '2': return "05 16 36 45 44 00 40";
    case '3': return "05 16 36 45 44 33 13|33 42 41 30 10 01";
    case '4': return "30 36 02 42";
    case '5': return "46 06 03 33 42 41 30 10 01";
    case '6': return "45 36 16 05 01 10 30 41 42 33 03";
    case '7': return "06 46 45 10";
    case '8': return "13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33";
    case '9': return "01 10 30 41 45 36 16 05 04 13 43";
    case 'A': return "00 04 26 44 40|02 42";
    case 'B': return "03 33 44 45 36 06 00 30 41 42 33";
    case 'C': return "45 36 16 05 01 10 30 41";
    case 'D': return "00 06 26 44 42 20 00";
    case 'E': return "46 06 00 40|03 33";
    case 'F': return "46 06 00|03 33";
    case 'G': return "45 36 16 05 01 10 30 41 43 23";
    case 'H': return "00 06|40 46|03 43";
    case 'I': return "20 26";
    case 'J': return "46 41 30 10 01";
    case 'K': return "00 06|46 03 40";
    case 'L': return "06 00 40";
    case 'M': return "00 06 23 46 40";
    case 'N': return "00 06 40 46";
    case 'P': return "00 06 36 45 44 33 03";
    case 'Q': return "10 30 41 45 36 16 05 01 10|22 40";
    case 'R': return "00 06 36 45 44 33 03|23 40";
    case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01";
    case 'T': return "06 46|26 20";
    case 'U': return "06 01 10 30 41 46";
    case 'V': return "06 20 46";
    case 'W': return "06 10 24 30 46";
    case 'X': return "00 46|06 40";
    case 'Y': return "06 23 46|23 20";
    case 'Z': return "06 46 00 40";
    case '-': return "13 33";
    case '.': return "20 20";
    case '!': return "26 22|20 20";
    case '\'': return "26 24";
    case '&': return "40 05 16 26 35 01 10 20 42";
    default: return "";
  }
}
constexpr double PASSO_LETTERA = 5.7;              // una lettera e lo spazio che la segue, in quadretti
bool stretta(char c) { return c == 'I' || c == '.' || c == '!' || c == '\'' || c == '1'; }
double avanza(char c) { return c == ' ' ? 3.2 : stretta(c) ? 3.4 : PASSO_LETTERA; }
}  // namespace

double larga(const std::string& t) { double w = 0; for (const char c : t) w += avanza(c); return t.empty() ? 0 : (w - (PASSO_LETTERA - 4)) / 6; }
double dal_tratto(const std::string& t, double u, double v) {
  const double x = u * 6, y = v * 6;
  double w = 0, m = 1e9;
  for (const char c : t) {
    const double qui = x - w + (stretta(c) ? 1.15 : 0);
    w += avanza(c);
    if (qui < -1.8 || qui > 5.8) continue;
    double px = -1, py = 0;
    for (const char* q = tratti(c); *q; ++q) {
      if (*q == '|') { px = -1; continue; }
      if (*q == ' ') continue;
      const double ax = q[0] - '0', ay = q[1] - '0';
      ++q;
      if (px >= 0) { const double dx = ax - px, dy = ay - py, l = dx * dx + dy * dy, k = l > 0 ? std::clamp(((qui - px) * dx + (y - py) * dy) / l, 0.0, 1.0) : 0; m = std::min(m, std::hypot(qui - px - dx * k, y - py - dy * k)); }
      px = ax; py = ay;
    }
  }
  return m / 6;
}

int quale_livrea(const std::string& id) { const auto& v = livree(); for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return static_cast<int>(i); return -1; }
bool livrea_storta(int q) { return q == SFALSATA || q == MEZZA; }

int strato(int quale, const PuntoPelle& p) {
  using D = PuntoPelle::Dove;
  const double a = std::fabs(p.x), u = p.s / p.L, k = p.W / 1.8, y = p.y, g = p.giro;
  const bool fianco = p.dove == D::lato, su = p.dove == D::sopra, capo = p.dove == D::muso || p.dove == D::coda;
  const auto banda = [](double d, double mezza, double filo) { d = std::fabs(d); return d < mezza ? 1 : d < mezza + filo ? 2 : 0; };
  switch (quale) {
    case STRISCE: return fianco ? 0 : a > 0.055 * k && a < 0.235 * k ? 1 : a > 0.258 * k && a < 0.275 * k ? 2 : 0;
    case SFALSATA: return fianco ? 0 : p.x < -0.16 * k && p.x > -0.46 * k ? 1 : p.x < -0.50 * k && p.x > -0.55 * k ? 2 : 0;
    case FILETTI: if (su) return std::fabs(g - 0.105) < 0.009 ? 1 : std::fabs(g - 0.135) < 0.004 ? 2 : 0; return std::fabs(y - p.cintura + 0.085) < 0.011 ? 1 : std::fabs(y - p.cintura + 0.118) < 0.005 ? 2 : 0;
    case FASCIA: return su ? 0 : banda(y - (std::min(p.cintura, p.H * 0.62) - 0.17 + 0.05 * u), 0.045 + 0.035 * u, 0.018);
    case BICOLORE: { if (su) return 0; const double q = std::min(p.H * 0.42, p.cintura - 0.07); return y < q - 0.012 ? 1 : y < q + 0.006 ? 2 : 0; }
    case TETTO: return su ? (g > 0.035 ? 1 : g > 0.015 ? 2 : 0) : fianco && g > 0.02 ? 1 : 0;
    case CUNEO: { if (su) return u > 0.80 ? 1 : 0; const double q = p.cintura - 0.05 - 0.36 * u; return y > q + 0.016 ? 1 : y > q ? 2 : 0; }
    case DIAGONALI: { const double t = p.s + (p.cintura + g) * 0.55 - p.L * 0.70; return capo ? 0 : (t > 0 && t < 0.24) || (t > 0.43 && t < 0.48) ? 1 : t > 0.30 && t < 0.38 ? 2 : 0; }
    case FRECCE: {
      const double t = su ? p.s - a * 0.85 - 0.30 : fianco ? p.s - std::fabs(y - p.cintura + 0.20) * 0.9 - p.L * 0.36 : -1;
      return (t > 0 && t < 0.15) || (t > 0.48 && t < 0.52) ? 1 : t > 0.24 && t < 0.34 ? 2 : 0;
    }
    case TRAMONTO: {
      if (su || capo) { const double t = a / k; return (t > 0.03 && t < 0.09) || (t > 0.17 && t < 0.23) ? 1 : t > 0.10 && t < 0.16 ? 2 : 0; }
      const double t = (std::min(p.cintura, p.H * 0.6) - 0.10 - 0.24 * (1 - dolce((u - 0.38) / 0.45)) - y) / 0.052;
      return (t > 0 && t < 0.85) || (t > 2 && t < 2.85) ? 1 : t > 1 && t < 1.85 ? 2 : 0;
    }
    case FULMINE: { if (!fianco) return 0; const double q = u * 3.0, f = q - std::floor(q), c = std::min(p.cintura, p.H * 0.62) - 0.19 + 0.085 * (1 - 2 * f), m = 0.012 + 0.062 * (1 - std::fabs(2 * u - 0.9)); return u < 0.04 || u > 0.97 ? 0 : banda(y - c, m, 0.016); }
    case SCACCHI: { constexpr double C = 0.105; const int i = cella(p.s / C), j = cella((su ? a : g) / C) + (su ? 0 : 40); if ((i + j) & 1) return 0; const double q = a_caso(i, j, 41); return q < (u - 0.30) * 1.7 ? (a_caso(j, i, 42) < 0.16 ? 2 : 1) : 0; }
    case FIAMME: {
      if (capo) return p.dove == D::muso ? 1 : 0;
      const double w = (su ? a + 0.05 : p.cintura - y + 0.03) + 0.028 * std::sin(p.s * 6.5 + (su ? 0 : 2)), C = su ? 0.17 : 0.13;
      const int i = cella(w / C);
      const double f = std::fabs(2 * (w / C - i) - 1), lungo = p.L * (0.20 + 0.27 * a_caso(i, su ? 3 : 4, 19)), t = lungo * (1 - 0.62 * std::pow(f, 1.3)) - p.s;
      return t > 0.055 ? 1 : t > 0 ? 2 : 0;
    }
    case MEZZA: return std::fabs(p.x) < 0.013 ? 2 : p.x > 0 ? 1 : 0;
    case TESTACODA: { if (capo) return 1; const double q = (p.cintura + g) * 0.35, t0 = p.L * 0.17 - p.s + q, t1 = p.s + q - p.L * 0.90; const double t = std::max(t0, t1); return t > 0.03 ? 1 : t > 0 ? 2 : 0; }
    case MIMETICA: { const double b = su ? 1.2 + g : g; const float n = frattale(static_cast<float>(p.s * 1.9 + 9), static_cast<float>(b * 2.6 + 9), 256, 61, 3), m = frattale(static_cast<float>(p.s * 1.7 + 31), static_cast<float>(b * 2.4 + 17), 256, 97, 3); return n > 0.55f ? 1 : m > 0.57f ? 2 : 0; }
    case ABBAGLIO: {
      const double b = (su ? 1.1 + g : g) + 0.35 * p.s, z = p.s - 0.45 * g;
      const int i = cella(z / 0.62), j = cella(b / 0.46);
      const double h = a_caso(i, j, 23);
      if (h < 0.17) return 2;
      const double an = a_caso(i, j, 24) * 3.14159, t = (p.s * std::cos(an) + b * std::sin(an)) / (h < 0.6 ? 0.13 : 0.09);
      return t - std::floor(t) < 0.5 ? 1 : 0;
    }
    case ESAGONI: {
      constexpr double R = 0.085;
      const double b = (su ? 1.1 + g : g) + 4, rx = R * 1.5, ry = R * 1.7320508;
      int bi = 0, bj = 0; double m = 1e9, n = 1e9;
      const int c = cella(p.s / rx);
      for (int i = c - 1; i <= c + 2; ++i) for (int j = cella(b / ry) - 1; j <= cella(b / ry) + 2; ++j) { const double d = std::hypot(p.s - i * rx, b - (j + (i & 1) * 0.5) * ry); if (d < m) { n = m; m = d; bi = i; bj = j; } else n = std::min(n, d); }
      if (n - m < 0.018) return 0;
      const double h = a_caso(bi, bj, 71), pieno = dolce((u - 0.15) / 0.8);
      return h < pieno * 0.72 ? 1 : h > 1 - pieno * 0.22 ? 2 : 0;
    }
    case PENNELLATE: {
      if (capo) return 0;
      const double w = su ? a - 0.04 : std::min(p.cintura, p.H * 0.62) - 0.07 - y, alta = su ? 0.30 : 0.27;
      if (w < 0 || w > alta) return 0;
      const int r = cella(w / 0.0105);
      const double da = p.L * (0.08 + 0.12 * a_caso(r, su, 51) + 0.05 * mosso(r * 0.31, 3, 52)), fino = p.L * (0.70 + 0.26 * a_caso(r, su, 53));
      if (p.s < da || p.s > fino || mosso(p.s * 2.2, r * 0.6 + (su ? 40 : 0), 54) > 0.60 + 0.5 * (fino - p.s) / p.L) return 0;
      return w > alta * 0.68 ? 2 : 1;
    }
    case SCHIZZI: {
      const double b = (su ? 1.1 + g : g) + 4;
      for (const auto& [C, prob, r0, r1, seme] : {std::tuple{0.42, 0.62, 0.05, 0.15, 81u}, std::tuple{0.11, 0.30, 0.008, 0.024, 91u}})
        for (int i = cella(p.s / C) - 1; i <= cella(p.s / C) + 1; ++i) for (int j = cella(b / C) - 1; j <= cella(b / C) + 1; ++j) {
          if (a_caso(i, j, seme) > prob) continue;
          const double dx = p.s - (i + a_caso(i, j, seme + 1)) * C, dy = b - (j + a_caso(i, j, seme + 2)) * C, an = std::atan2(dy, dx);
          const double r = r0 + (r1 - r0) * a_caso(i, j, seme + 3), punte = C > 0.2 ? 1 + 0.30 * std::sin(an * 5 + i) + 0.22 * std::sin(an * 9 + j * 2) + 0.10 * std::sin(an * 17) : 1;
          if (std::hypot(dx, dy) < r * punte) return a_caso(i, j, seme + 4) < 0.38 ? 2 : 1;
        }
      return 0;
    }
    case TIGRE: {
      const double b = su ? g : g, n = mosso(p.s * 1.6, b * 3.1 + (su ? 30 : 0), 33) * 2.4 + mosso(p.s * 4, b * 5, 34) * 0.7, t = std::sin(p.s * 17 + n * 3.2);
      const double soglia = su ? 0.30 + 0.9 * std::max(0.0, 0.22 - a) * 3 : 0.22 + 1.5 * std::fabs(b + 0.24);
      return t > soglia ? 1 : 0;
    }
    default: return 0;
  }
}

}  // namespace grafica
