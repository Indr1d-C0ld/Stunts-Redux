#include "grafica/tela.hpp"

#include <algorithm>
#include <cmath>

namespace grafica {

void Tela::pulisci(std::uint8_t c) { std::fill(p_.begin(), p_.end(), c); }

void Tela::rettangolo(int x, int y, int w, int h, std::uint8_t c) {
  const int x0 = std::max(x, 0), x1 = std::min(x + w, LARGO), y0 = std::max(y, 0), y1 = std::min(y + h, ALTO);
  if (x0 >= x1) return;
  for (int j = y0; j < y1; ++j) std::fill(riga(j) + x0, riga(j) + x1, c);
}
void Tela::cornice(int x, int y, int w, int h, std::uint8_t c) {
  rettangolo(x, y, w, 1, c); rettangolo(x, y + h - 1, w, 1, c); rettangolo(x, y, 1, h, c); rettangolo(x + w - 1, y, 1, h, c);
}
void Tela::linea(double x0, double y0, double x1, double y1, std::uint8_t c, int s) {
  const double dx = x1 - x0, dy = y1 - y0;
  const int n = static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy)))) + 1;
  for (int i = 0; i <= n; ++i) {
    const double f = static_cast<double>(i) / n;
    const int x = static_cast<int>(std::floor(x0 + dx * f)), y = static_cast<int>(std::floor(y0 + dy * f));
    if (s == 1) pixel(x, y, c); else rettangolo(x - (s - 1) / 2, y - (s - 1) / 2, s, s, c);
  }
}
void Tela::disco(double cx, double cy, double r, std::uint8_t c) {
  for (int y = static_cast<int>(cy - r); y <= static_cast<int>(cy + r) + 1; ++y) {
    const double d = y + 0.5 - cy, q = r * r - d * d;
    if (q <= 0) continue;
    const double w = std::sqrt(q);
    const int a = static_cast<int>(std::ceil(cx - w - 0.5)), b = static_cast<int>(std::floor(cx + w - 0.5));
    rettangolo(a, y, b - a + 1, 1, c);
  }
}
void Tela::anello(double cx, double cy, double r0, double r1, std::uint8_t c, double da, double a) {
  const bool tutto = a - da > 6.28;
  for (int y = static_cast<int>(cy - r1) - 1; y <= static_cast<int>(cy + r1) + 1; ++y)
    for (int x = static_cast<int>(cx - r1) - 1; x <= static_cast<int>(cx + r1) + 1; ++x) {
      const double dx = x + 0.5 - cx, dy = y + 0.5 - cy, r = dx * dx + dy * dy;
      if (r < r0 * r0 || r > r1 * r1) continue;
      if (!tutto) {
        double t = std::atan2(dx, -dy);
        while (t < da) t += 6.283185307;
        if (t > a) continue;
      }
      pixel(x, y, c);
    }
}
void Tela::poligono(const std::vector<std::pair<double, double>>& p, std::uint8_t c) {
  double ymin = 1e9, ymax = -1e9;
  for (const auto& q : p) { ymin = std::min(ymin, q.second); ymax = std::max(ymax, q.second); }
  std::vector<double> x;
  for (int y = std::max(0, static_cast<int>(ymin)); y <= std::min(ALTO - 1, static_cast<int>(ymax)); ++y) {
    const double yy = y + 0.5;
    x.clear();
    for (size_t i = 0; i < p.size(); ++i) {
      const auto &a = p[i], &b = p[(i + 1) % p.size()];
      if ((a.second <= yy) != (b.second <= yy)) x.push_back(a.first + (yy - a.second) / (b.second - a.second) * (b.first - a.first));
    }
    std::sort(x.begin(), x.end());
    for (size_t i = 0; i + 1 < x.size(); i += 2) {
      const int a = static_cast<int>(std::ceil(x[i] - 0.5)), b = static_cast<int>(std::ceil(x[i + 1] - 0.5));
      rettangolo(a, y, b - a, 1, c);
    }
  }
}
void Tela::sfuma(int x, int y, int w, int h, std::uint8_t rampa, double l0, double l1, bool verticale) {
  for (int j = std::max(y, 0); j < std::min(y + h, ALTO); ++j)
    for (int i = std::max(x, 0); i < std::min(x + w, LARGO); ++i) {
      const double f = verticale ? static_cast<double>(j - y) / std::max(1, h - 1) : static_cast<double>(i - x) / std::max(1, w - 1);
      riga(j)[i] = tono(rampa, static_cast<float>(l0 + (l1 - l0) * f), i, j);
    }
}
void Tela::mezzatinta(int x, int y, int w, int h, std::uint8_t c) {
  for (int j = std::max(y, 0); j < std::min(y + h, ALTO); ++j)
    for (int i = std::max(x, 0); i < std::min(x + w, LARGO); ++i)
      if ((i + j) & 1) riga(j)[i] = c;
}

}  // namespace grafica
