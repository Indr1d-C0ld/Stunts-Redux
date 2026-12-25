#include "grafica/plancia.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>

#include "grafica/trame.hpp"

namespace grafica {

namespace {
constexpr double LX = -0.33, LY = -0.79, LZ = 0.52;      // la luce entra dal parabrezza, un po' da sinistra
// angoli arrotondati: ogni vertice diventa un arco
Plancia::Punti arrotonda(const Plancia::Punti& p, double r) {
  if (r <= 0 || p.size() < 3) return p;
  Plancia::Punti o;
  const size_t n = p.size();
  for (size_t i = 0; i < n; ++i) {
    const auto a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n];
    const double la = std::hypot(a.first - b.first, a.second - b.second), lc = std::hypot(c.first - b.first, c.second - b.second);
    const double k = std::min({r, la * 0.48, lc * 0.48});
    if (k < 1) { o.push_back(b); continue; }
    const std::pair<double, double> u{b.first + (a.first - b.first) / la * k, b.second + (a.second - b.second) / la * k}, v{b.first + (c.first - b.first) / lc * k, b.second + (c.second - b.second) / lc * k};
    const int m = std::clamp(static_cast<int>(k / 4), 2, 7);
    for (int j = 0; j <= m; ++j) { const double s = static_cast<double>(j) / m, q = 1 - s; o.push_back({u.first * q * q + 2 * b.first * q * s + v.first * s * s, u.second * q * q + 2 * b.second * q * s + v.second * s * s}); }
  }
  return o;
}
std::uint8_t scurisci(std::uint8_t c, float quanto, int x, int y) { return tono(static_cast<std::uint8_t>(c >> 4), static_cast<float>(c & 15) - quanto, x, y); }
struct Lucido { double smusso, giu; };             // quanto lo smusso prende la luce, quanto il pezzo scurisce verso il basso
constexpr Lucido LUCIDI[] = {{3.4, 1.3}, {3.6, 1.5}, {2.4, 1.0}, {3.0, 1.0}, {4.2, 0.9}, {4.0, 1.0}, {4.6, 1.2}, {5.0, 2.2}, {2.2, 0.8}};
}  // namespace

int materia_di(const std::string& n) {
  static constexpr const char* V[] = {"plastica", "pelle", "camoscio", "crespo", "radica", "carbonio", "alluminio", "vernice", "tessuto"};
  for (size_t i = 0; i < std::size(V); ++i) if (n == V[i]) return static_cast<int>(i);
  return -1;
}

float Plancia::grana(Materia m, int x, int y) {
  const float fx = static_cast<float>(x), fy = static_cast<float>(y);
  switch (m) {
    case Materia::pelle: {                         // pori fitti, qualche ruga larga, chiazze appena più chiare
      const float g = rumore(fx / 2.3f, fy / 1.9f, 997, 11) - 0.5f, r = std::fabs(rumore(fx / 17, fy / 11, 997, 12) - 0.5f);
      return g * 1.25f - (r < 0.018f ? 0.8f : 0) + (rumore(fx / 60, fy / 34, 997, 13) - 0.5f) * 1.1f;
    }
    case Materia::camoscio: return (a_caso(x, y, 21) - 0.5f) * 0.75f + (frattale(fx / 30, fy / 17, 997, 22, 3) - 0.5f) * 2.4f;
    case Materia::crespo: { const float g = rumore(fx / 1.7f, fy / 1.6f, 997, 31); return (g - 0.5f) * 1.2f + (g > 0.86f ? 0.7f : 0); }
    case Materia::radica: {                        // onde attorno agli occhi del legno, sotto la lacca
      const float w = frattale(fx / 46, fy / 27, 997, 41, 4), o = rumore(fx / 13, fy / 10, 997, 42), v = std::sin((w * 9 + fx * 0.012f) * 6.2832f);
      const float lacca = std::sin(fx * 0.017f + fy * 0.045f + 0.8f);
      return (w - 0.5f) * 5.5f + v * 0.85f - (o > 0.80f ? (o - 0.80f) * 13 : 0) + (lacca > 0.80f ? (lacca - 0.80f) * 7.5f : 0);
    }
    case Materia::carbonio: {                      // saia: trefoli che passano sopra e sotto
      const int a = x >> 2, b = y >> 2;
      const float u = static_cast<float>(x & 3) - 1.5f, v = static_cast<float>(y & 3) - 1.5f;
      const bool sopra = ((a + b) & 3) < 2;
      return (sopra ? 1.0f - std::fabs(v) * 0.45f : -0.75f - std::fabs(u) * 0.35f) + (rumore(fx / 70, fy / 40, 997, 51) - 0.5f) * 1.6f;
    }
    case Materia::alluminio: return (a_caso(3, y, 61) - 0.5f) * 0.9f + (rumore(fx / 34, fy * 0.93f, 997, 62) - 0.5f) * 1.5f + std::sin(fx * 0.011f + 1.2f) * 0.8f;
    case Materia::vernice: { const float l = std::sin(fx * 0.013f + fy * 0.05f); return l > 0.75f ? (l - 0.75f) * 7 : 0; }
    case Materia::tessuto: return ((x >> 1) + (y >> 1)) & 1 ? 0.55f : -0.55f;
    default: return (a_caso(x >> 1, y >> 1, 71) - 0.5f) * 0.55f + (rumore(fx / 50, fy / 30, 997, 72) - 0.5f) * 0.7f;
  }
}

Plancia::Punti Plancia::curva(const Punti& p, double quanto, bool chiuso) {
  if (quanto <= 0 || p.size() < 3) return p;
  Punti r;
  const size_t n = p.size();
  for (size_t i = 0; i < n; ++i) {
    const auto& b = p[i];
    const bool capo = !chiuso && (i == 0 || i + 1 == n), fuori = b.first <= -10 || b.first >= LARGO + 10 || b.second <= -10 || b.second >= ALTO + 10;
    if (capo || fuori) { r.push_back(b); continue; }
    const auto &a = p[(i + n - 1) % n], &c = p[(i + 1) % n];
    const auto verso = [&](const std::pair<double, double>& q) { const double k = quanto * 0.5; return std::pair{b.first + (q.first - b.first) * k, b.second + (q.second - b.second) * k}; };
    const auto da = verso(a), fino = verso(c);
    const int passi = std::clamp(static_cast<int>(std::hypot(fino.first - da.first, fino.second - da.second) / 7), 2, 16);
    for (int j = 0; j <= passi; ++j) { const double t = static_cast<double>(j) / passi, u = 1 - t; r.push_back({da.first * u * u + b.first * 2 * u * t + fino.first * t * t, da.second * u * u + b.second * 2 * u * t + fino.second * t * t}); }
  }
  return r;
}

const std::vector<float>& Plancia::trama(Materia m) {
  static std::vector<float> fogli[9];
  static std::once_flag fatto[9];
  const auto k = static_cast<size_t>(m);
  std::call_once(fatto[k], [&] { fogli[k].resize(LATO * LATO); for (int y = 0; y < LATO; ++y) for (int x = 0; x < LATO; ++x) fogli[k][static_cast<size_t>(y * LATO + x)] = grana(m, x, y); });
  return fogli[k];
}

void Plancia::ombra(const std::vector<std::uint8_t>& d, int x0, int y0, int w, int h) {
  constexpr int GIU = 7;
  const auto c = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && d[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)]; };
  for (int y = 0; y < h + GIU; ++y) for (int x = -1; x < w + 4; ++x) {
    const int sx = x + x0, sy = y + y0;
    if (sx < 0 || sy < 0 || sx >= LARGO || sy >= ALTO || c(x, y)) continue;
    int k = 0;
    for (int j = 1; j <= GIU && !k; ++j) if (c(x - j / 3, y - j)) k = GIU + 1 - j;
    std::uint8_t& o = t_.riga(sy)[sx];
    if (k && o != vuoto_) o = scurisci(o, 0.45f * static_cast<float>(k), sx, sy);
  }
}

void Plancia::solido(Materia m, Rampa r, double l0, double smusso, double tondo, const Punti& grezzi, bool incavo) {
  const Punti p = arrotonda(grezzi, tondo);
  double ax = 1e9, ay = 1e9, bx = -1e9, by = -1e9, area = 0;
  for (size_t i = 0; i < p.size(); ++i) { const auto& q = p[i]; const auto& s = p[(i + 1) % p.size()]; ax = std::min(ax, q.first); ay = std::min(ay, q.second); bx = std::max(bx, q.first); by = std::max(by, q.second); area += q.first * s.second - s.first * q.second; }
  const int x0 = std::clamp(static_cast<int>(std::floor(ax)), 0, LARGO), y0 = std::clamp(static_cast<int>(std::floor(ay)), 0, ALTO), x1 = std::clamp(static_cast<int>(std::ceil(bx)) + 1, 0, LARGO), y1 = std::clamp(static_cast<int>(std::ceil(by)) + 1, 0, ALTO);
  if (x1 <= x0 || y1 <= y0) return;
  const int w = x1 - x0, h = y1 - y0;
  const size_t n = static_cast<size_t>(w) * static_cast<size_t>(h);
  std::vector<std::uint8_t> dentro(n, 0);
  { static thread_local Tela stampo; stampo.pulisci(0); stampo.poligono(p, 1); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) dentro[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = stampo.riga(y + y0)[x + x0]; }
  // per ogni punto vicino al bordo: quanto dista, e da che parte è fuori
  std::vector<float> dist(n, 1e9f), nx(n, 0), ny(n, 0);
  const double giro = area > 0 ? 1 : -1;
  for (size_t i = 0; i < p.size() && smusso > 0; ++i) {
    const auto a = p[i], b = p[(i + 1) % p.size()];
    const double ex = b.first - a.first, ey = b.second - a.second, l2 = ex * ex + ey * ey;
    if (l2 < 1e-9) continue;
    const double l = std::sqrt(l2), fx = ey / l * giro, fy = -ex / l * giro;
    for (int y = std::max(y0, static_cast<int>(std::min(a.second, b.second) - smusso) - 1); y <= std::min(y1 - 1, static_cast<int>(std::max(a.second, b.second) + smusso) + 1); ++y)
      for (int x = std::max(x0, static_cast<int>(std::min(a.first, b.first) - smusso) - 1); x <= std::min(x1 - 1, static_cast<int>(std::max(a.first, b.first) + smusso) + 1); ++x) {
        const size_t k = static_cast<size_t>(y - y0) * static_cast<size_t>(w) + static_cast<size_t>(x - x0);
        if (!dentro[k]) continue;
        const double px = x + 0.5 - a.first, py = y + 0.5 - a.second, s = std::clamp((px * ex + py * ey) / l2, 0.0, 1.0), d = std::hypot(px - ex * s, py - ey * s);
        if (d < static_cast<double>(dist[k])) { dist[k] = static_cast<float>(d); nx[k] = static_cast<float>(fx); ny[k] = static_cast<float>(fy); }
      }
  }
  if (!incavo) ombra(dentro, x0, y0, w, h);
  const Lucido lu = LUCIDI[static_cast<size_t>(m)];
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const size_t k = static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
    if (!dentro[k]) continue;
    const int sx = x + x0, sy = y + y0;
    double l = l0 + lu.giu * (0.42 - (sy + 0.5 - ay) / std::max(1.0, by - ay)) + static_cast<double>(grana(m, sx, sy));
    if (static_cast<double>(dist[k]) < smusso) {   // un quarto di tondo
      const double q = 1 - static_cast<double>(dist[k]) / smusso, s = q * 0.94, nz = std::sqrt(1 - s * s), v = incavo ? -1 : 1;
      const double luce = v * (static_cast<double>(nx[k]) * LX + static_cast<double>(ny[k]) * LY) * s + nz * LZ - LZ;
      l += luce * lu.smusso + (incavo ? -1.3 * q : 0);
      if (!incavo && dist[k] < 1.3f && ny[k] < -0.35f) l += 1.1;             // il filo di luce sullo spigolo alto
    }
    if (incavo) for (int j = 1; j < 9; ++j) if (y < j || !dentro[k - static_cast<size_t>(j) * static_cast<size_t>(w)]) { l -= 0.22 * (9 - j); break; }      // l'ombra che ci cade dentro
    t_.riga(sy)[sx] = tono(r, static_cast<float>(std::clamp(l, 0.0, 15.0)), sx, sy);
  }
}

void Plancia::cucitura(Rampa r, double l, const Punti& p) {
  double fatto = 0;
  for (size_t i = 0; i + 1 < p.size(); ++i) {
    const double dx = p[i + 1].first - p[i].first, dy = p[i + 1].second - p[i].second, lungo = std::hypot(dx, dy);
    for (double s = 0; s < lungo; s += 0.5) {
      const int x = static_cast<int>(p[i].first + dx * s / lungo), y = static_cast<int>(p[i].second + dy * s / lungo);
      const double k = std::fmod(fatto + s, 7);
      const std::uint8_t o = t_.leggi(x, y);
      if (o == vuoto_ || x < 0 || y < 0 || x >= LARGO || y >= ALTO) continue;
      t_.pixel(x, y, k < 4.5 ? tinta(r, static_cast<int>(l)) : static_cast<std::uint8_t>((o & 0xf0) | 0));
      if (k < 4.5) if (const std::uint8_t q = t_.leggi(x, y + 1); q != vuoto_ && q != tinta(r, static_cast<int>(l))) t_.pixel(x, y + 1, static_cast<std::uint8_t>((q & 0xf0) | ((q & 15) > 2 ? (q & 15) - 2 : 0)));
    }
    fatto += lungo;
  }
}

void Plancia::filo(Rampa r, double l, double sp, const Punti& p) {
  for (size_t i = 0; i + 1 < p.size(); ++i) {
    t_.linea(p[i].first, p[i].second + sp * 0.5 + 1, p[i + 1].first, p[i + 1].second + sp * 0.5 + 1, tinta(GRIGIO, 0));
    t_.linea(p[i].first, p[i].second, p[i + 1].first, p[i + 1].second, tinta(r, static_cast<int>(l) - 3), std::max(1, static_cast<int>(sp)));
    t_.linea(p[i].first, p[i].second - sp * 0.3, p[i + 1].first, p[i + 1].second - sp * 0.3, tinta(r, std::min(15, static_cast<int>(l) + 1)));
  }
}

void Plancia::tubo(Materia m, Rampa r, double l0, double raggio, const Punti& p) {
  const auto distanza = [&](double x, double y, double& ox, double& oy) {
    double meglio = 1e9;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
      const double ex = p[i + 1].first - p[i].first, ey = p[i + 1].second - p[i].second, l2 = std::max(1e-9, ex * ex + ey * ey), s = std::clamp(((x - p[i].first) * ex + (y - p[i].second) * ey) / l2, 0.0, 1.0);
      const double dx = x - p[i].first - ex * s, dy = y - p[i].second - ey * s, d = std::hypot(dx, dy);
      if (d < meglio) { meglio = d; ox = dx; oy = dy; }
    }
    return meglio;
  };
  double ax = 1e9, ay = 1e9, bx = -1e9, by = -1e9;
  for (const auto& q : p) { ax = std::min(ax, q.first); ay = std::min(ay, q.second); bx = std::max(bx, q.first); by = std::max(by, q.second); }
  const int m0 = static_cast<int>(raggio) + 9;
  for (int y = std::max(0, static_cast<int>(ay) - m0); y < std::min(ALTO, static_cast<int>(by) + m0); ++y) for (int x = std::max(0, static_cast<int>(ax) - m0); x < std::min(LARGO, static_cast<int>(bx) + m0); ++x) {
    double dx = 0, dy = 0;
    const double d = distanza(x + 0.5, y + 0.5, dx, dy);
    std::uint8_t& o = t_.riga(y)[x];
    if (d < raggio) {
      const double k = d / raggio, nz = std::sqrt(1 - k * k), a = d > 0.01 ? 1 / raggio : 0, luce = (dx * a * LX + dy * a * LY) + nz * LZ;
      o = tono(r, static_cast<float>(std::clamp(l0 + (luce - 0.4) * 5.2 + (luce > 0.90 ? 1.6 : 0) + static_cast<double>(grana(m, x, y)) * 0.6, 0.0, 15.0)), x, y);
    } else if (o != vuoto_) { double qx = 0, qy = 0; if (const double e = distanza(x - 1.5, y - 4.5, qx, qy); e < raggio + 1) o = scurisci(o, 1.8f, x, y); }
  }
}

void Plancia::scala(double cx, double cy, double raggio, Rampa r, double l) {
  for (int y = static_cast<int>(cy - raggio); y <= static_cast<int>(cy + raggio); ++y) for (int x = static_cast<int>(cx - raggio); x <= static_cast<int>(cx + raggio); ++x) {
    const double dx = (x + 0.5 - cx) / raggio, dy = (y + 0.5 - cy) / raggio, d2 = dx * dx + dy * dy;
    if (d2 < 1) t_.pixel(x, y, tono(r, static_cast<float>(std::clamp(l + (dx * LX + dy * LY) * 3.4, 0.0, 15.0)), x, y));
  }
}

void Plancia::bocchetta(Rampa r, double l, int x, int y, int w, int h, int ante) {
  const auto quadro = [](double a, double b, double c, double d) { return Punti{{a, b}, {c, b}, {c, d}, {a, d}}; };
  solido(Materia::plastica, r, l, 4 + dolce * 2, 5 + dolce * 9, quadro(x - 5, y - 5, x + w + 5, y + h + 5));
  solido(Materia::plastica, GRIGIO, 0.5, 2, 3 + dolce * 7, quadro(x, y, x + w, y + h), true);
  ante = std::clamp(ante, 1, 6);
  for (int j = 0; j < ante; ++j) {
    const int a = x + 2 + (w - 2) * j / ante, b = x + (w - 2) * (j + 1) / ante, passo = h > 26 ? 7 : 6;
    for (int q = y + 3; q + 3 < y + h; q += passo) {     // lamelle inclinate: lo spigolo prende luce, sotto è buio
      for (int i = a; i < b; ++i) { t_.pixel(i, q, tono(r, static_cast<float>(l + 2.4), i, q)); t_.pixel(i, q + 1, tono(r, static_cast<float>(l + 0.6), i, q + 1)); t_.pixel(i, q + 2, tono(r, static_cast<float>(l - 1.0), i, q + 2)); }
    }
    const int c = (a + b) / 2, m = y + h / 2;      // il cursore che le orienta
    t_.rettangolo(c - 4, m - 3, 9, 7, tinta(GRIGIO, 0)); t_.rettangolo(c - 3, m - 3, 7, 5, tinta(r, std::min(15, static_cast<int>(l) + 2))); t_.rettangolo(c - 3, m - 3, 7, 1, tinta(r, std::min(15, static_cast<int>(l) + 5)));
    if (j) t_.rettangolo(a - 2, y + 1, 2, h - 2, tinta(r, std::min(15, static_cast<int>(l) + 1)));
  }
}

void Plancia::bocca(Rampa r, double l, double x, double y, double raggio) {
  t_.disco(x + 2, y + 4, raggio + 4, tinta(GRIGIO, 0));
  scala(x, y, raggio + 4, r, l); t_.disco(x, y, raggio, tinta(GRIGIO, 0));
  for (int q = static_cast<int>(y - raggio) + 3; q < y + raggio - 2; q += 6) {
    const double m = std::sqrt(std::max(0.0, (raggio - 1) * (raggio - 1) - (q + 1 - y) * (q + 1 - y)));
    t_.linea(x - m, q, x + m, q, tinta(r, std::min(15, static_cast<int>(l) + 3))); t_.linea(x - m, q + 1, x + m, q + 1, tinta(r, static_cast<int>(l))); t_.linea(x - m, q + 2, x + m, q + 2, tinta(r, std::max(0, static_cast<int>(l) - 2)));
  }
  scala(x, y, raggio * 0.22, r, l + 1);
}

void Plancia::ghiera(const std::string& tipo, double x, double y, double r) {
  const double spessa = tipo == "incassata" ? 7 : tipo == "avvitata" ? 6 : 4;
  t_.disco(x + 1.5, y + 3, r + spessa, tinta(GRIGIO, 0));
  for (int j = static_cast<int>(y - r - spessa); j <= static_cast<int>(y + r + spessa); ++j) for (int i = static_cast<int>(x - r - spessa); i <= static_cast<int>(x + r + spessa); ++i) {
    const double dx = i + 0.5 - x, dy = j + 0.5 - y, d = std::hypot(dx, dy);
    if (d < r - 0.5 || d > r + spessa) continue;
    const double k = (d - r) / spessa, verso = (dx * LX + dy * LY) / std::max(1.0, d);
    double l;
    if (tipo == "cromata") l = 8 + verso * (k > 0.5 ? 6.5 : -5) + (std::fabs(verso) < 0.18 ? -2 : 0);
    else if (tipo == "incassata") l = 2.4 - verso * 2.6 - (1 - k) * 1.2;     // un cono che scende verso lo strumento
    else l = 3.4 + verso * (k > 0.45 ? 3.2 : -2.2);
    t_.pixel(i, j, tono(GRIGIO, static_cast<float>(std::clamp(l, 0.0, 15.0)), i, j));
  }
  if (tipo == "avvitata" && r > 18) for (const double g : {0.785, 2.356, 3.927, 5.498}) vite(x + std::sin(g) * (r + 9), y - std::cos(g) * (r + 9));
}

void Plancia::manopola(Rampa r, double l, double x, double y, double raggio, double gradi) {
  t_.disco(x + 1.5, y + 3, raggio + 1.5, tinta(GRIGIO, 0));
  scala(x, y, raggio + 1.2, r, l - 1.4);
  for (int i = 0; i < 16; ++i) { const double a = i * 0.3927; t_.pixel(static_cast<int>(x + std::sin(a) * raggio), static_cast<int>(y - std::cos(a) * raggio), tinta(GRIGIO, 1)); }
  scala(x, y, raggio * 0.74, r, l + 0.8);
  const double a = gradi * 0.0174533;
  t_.linea(x + std::sin(a) * raggio * 0.2, y - std::cos(a) * raggio * 0.2, x + std::sin(a) * raggio * 0.85, y - std::cos(a) * raggio * 0.85, tinta(GRIGIO, 14), raggio > 8 ? 2 : 1);
}

void Plancia::levetta(int x, int y, bool su) {
  t_.disco(x + 1, y + 2, 6.5, tinta(GRIGIO, 0)); scala(x, y, 6, GRIGIO, 9); t_.disco(x, y, 3.2, tinta(GRIGIO, 2));
  const int d = su ? -11 : 11;
  t_.linea(x + 3, y + 2, x + 3, y + d + 3, tinta(GRIGIO, 0), 3);
  t_.linea(x, y, x, y + d, tinta(GRIGIO, 9), 4); t_.linea(x - 1, y, x - 1, y + d, tinta(GRIGIO, 14)); scala(x, y + d, 3.6, GRIGIO, 11);
}

void Plancia::interruttore(int x, int y, int quale) {
  t_.disco(x + 1, y + 2, 7.5, tinta(GRIGIO, 0)); scala(x, y, 7, GRIGIO, 8); t_.disco(x, y, 5, tinta(GRIGIO, 1)); scala(x, y, 4.2, GRIGIO, 3);
  t_.rettangolo(x - 1, y - 1, quale % 3 == 0 ? 3 : 2, 2, tinta(GRIGIO, 13));
}

void Plancia::vite(double x, double y) {
  t_.disco(x + 0.8, y + 1.2, 3.4, tinta(GRIGIO, 1)); scala(x, y, 3.3, GRIGIO, 8.5);
  t_.linea(x - 1.6, y - 1, x + 1.6, y + 1, tinta(GRIGIO, 2));
}

void Plancia::nastro(Rampa r, double l, int x, int y, const std::string& s, const Carattere& c) {
  const int w = c.misura(s) + 8;
  t_.rettangolo(x - w / 2 + 1, y, w, 11, tinta(GRIGIO, 0)); t_.sfuma(x - w / 2, y - 1, w, 10, r, l + 0.8, l - 0.6); t_.rettangolo(x - w / 2, y - 1, w, 1, tinta(r, std::min(15, static_cast<int>(l) + 2)));
  c.disegna(t_, x, y, s, tinta(GRIGIO, l > 9 ? 1 : 15), Allinea::centro);
}

void Plancia::targhetta(Rampa r, double l, int x, int y, int w, int h, const std::string& s, const Carattere& c) {
  solido(Materia::alluminio, r, l, 2, 2, {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}});
  if (!s.empty()) c.disegna(t_, x + w / 2, y + h / 2 - 3, s, tinta(GRIGIO, l > 7 ? 1 : 13), Allinea::centro);
}

void Plancia::autoradio(const std::string& tipo, int x, int y, const Carattere& c) {
  const auto q = [](double a, double b, double w, double h) { return Punti{{a, b}, {a + w, b}, {a + w, b + h}, {a, b + h}}; };
  solido(Materia::plastica, GRIGIO, 2.2, 3 + dolce * 2, 4 + dolce * 10, q(x, y, 156, 44));
  for (const int m : {17, 139}) manopola(GRIGIO, 5, x + m, y + 23, 9, m < 80 ? -40 : 60);
  if (tipo == "cassetta") {
    t_.rettangolo(x + 34, y + 6, 88, 13, tinta(GRIGIO, 0)); t_.rettangolo(x + 34, y + 18, 88, 1, tinta(GRIGIO, 6)); t_.rettangolo(x + 36, y + 8, 84, 4, tinta(GRIGIO, 1)); t_.rettangolo(x + 58, y + 12, 40, 1, tinta(GRIGIO, 5));
    t_.rettangolo(x + 34, y + 23, 88, 8, tinta(VERDE, 2)); for (int i = 0; i < 20; ++i) t_.rettangolo(x + 37 + i * 4, y + 24, 1, i % 5 ? 2 : 4, tinta(VERDE, 9)); t_.rettangolo(x + 82, y + 23, 2, 8, tinta(ARANCIO, 11));
    for (int j = 0; j < 5; ++j) { t_.rettangolo(x + 34 + j * 18, y + 35, 15, 5, tinta(GRIGIO, 5)); t_.rettangolo(x + 34 + j * 18, y + 35, 15, 1, tinta(GRIGIO, 9)); }
  } else {
    t_.rettangolo(x + 34, y + 6, 88, 17, tinta(VERDE, 1)); c.disegna(t_, x + 54, y + 11, "FM 90.4", tinta(VERDE, 11)); t_.rettangolo(x + 34, y + 23, 88, 1, tinta(GRIGIO, 6));
    for (int j = 0; j < 6; ++j) { t_.rettangolo(x + 34 + j * 15, y + 29, 13, 8, tinta(GRIGIO, 4)); t_.rettangolo(x + 34 + j * 15, y + 29, 13, 1, tinta(GRIGIO, 8)); t_.pixel(x + 40 + j * 15, y + 33, tinta(GRIGIO, 13)); }
  }
}

void Plancia::clima(const std::string& tipo, int x, int y, const Carattere& c) {
  const auto q = [](double a, double b, double w, double h) { return Punti{{a, b}, {a + w, b}, {a + w, b + h}, {a, b + h}}; };
  solido(Materia::plastica, GRIGIO, 2.4, 3 + dolce * 2, 4 + dolce * 10, q(x, y, 128, 44));
  if (tipo == "cursori") {
    for (int j = 0; j < 3; ++j) {
      const int yy = y + 9 + j * 12, p = x + 24 + (j * 37 + 11) % 62;
      t_.rettangolo(x + 16, yy, 96, 3, tinta(GRIGIO, 0)); t_.rettangolo(x + 16, yy + 3, 96, 1, tinta(GRIGIO, 5));
      if (!j) { t_.rettangolo(x + 8, yy, 4, 3, tinta(BLU, 9)); t_.rettangolo(x + 116, yy, 4, 3, tinta(ROSSO, 9)); }
      t_.rettangolo(p + 1, yy - 2, 9, 9, tinta(GRIGIO, 0)); t_.rettangolo(p, yy - 3, 9, 8, tinta(GRIGIO, 6)); t_.rettangolo(p, yy - 3, 9, 1, tinta(GRIGIO, 11)); t_.rettangolo(p + 4, yy - 2, 1, 6, tinta(GRIGIO, 13));
    }
  } else if (tipo == "cifre") {
    t_.rettangolo(x + 10, y + 7, 46, 17, tinta(ROSSO, 1)); c.disegna(t_, x + 20, y + 12, "21.5", tinta(ROSSO, 11)); t_.rettangolo(x + 10, y + 24, 46, 1, tinta(GRIGIO, 6));
    for (int j = 0; j < 8; ++j) { const int a = x + 64 + j % 4 * 14, b = y + 7 + j / 4 * 11; t_.rettangolo(a, b, 12, 8, tinta(GRIGIO, 5)); t_.rettangolo(a, b, 12, 1, tinta(GRIGIO, 9)); t_.rettangolo(a + 5, b + 3, 2, 2, tinta(j == 2 ? VERDE : GRIGIO, 12)); }
    for (int j = 0; j < 4; ++j) { t_.rettangolo(x + 10 + j * 28, y + 32, 24, 6, tinta(GRIGIO, 4)); t_.rettangolo(x + 10 + j * 28, y + 32, 24, 1, tinta(GRIGIO, 8)); }
  } else for (int j = 0; j < 3; ++j) {
    const double a = x + 24 + j * 40;
    for (int i = 0; i < 7; ++i) { const double g = (-120 + i * 40) * 0.0174533; t_.pixel(static_cast<int>(a + std::sin(g) * 17), static_cast<int>(y + 23 - std::cos(g) * 17), tinta(!j && i > 3 ? ROSSO : !j && i < 3 ? BLU : GRIGIO, 12)); }
    manopola(GRIGIO, 4.5, a, y + 23, 12, -60 + j * 55);
  }
}

void Plancia::serratura(int x, int y) {
  t_.disco(x + 1, y + 3, 12, tinta(GRIGIO, 0)); scala(x, y, 11, GRIGIO, 6); t_.disco(x, y, 7, tinta(GRIGIO, 1));
  t_.rettangolo(x - 2, y - 7, 5, 15, tinta(GRIGIO, 11)); t_.rettangolo(x - 2, y - 7, 1, 15, tinta(GRIGIO, 14));
  solido(Materia::plastica, GRIGIO, 2, 2, 4, {{x - 7, y + 6}, {x + 8, y + 6}, {x + 7, y + 22}, {x - 6, y + 22}});
  t_.anello(x, y + 25, 3.5, 5, tinta(GRIGIO, 11)); t_.linea(x + 1, y + 29, x + 4, y + 44, tinta(LEGNO, 6), 6); t_.linea(x, y + 30, x + 2, y + 43, tinta(LEGNO, 9));
}

}  // namespace grafica
