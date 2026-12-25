#include "grafica/trame.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

#include "grafica/squadra.hpp"
#include "grafica/tela.hpp"

namespace grafica {

using nucleo::Mat;

float a_caso(int x, int y, std::uint32_t s) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  return static_cast<float>(h & 0xffffff) / 16777216.0f;
}
float rumore(float x, float y, int p, std::uint32_t s) {
  const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
  float fx = x - static_cast<float>(xi), fy = y - static_cast<float>(yi);
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  const auto h = [&](int a, int b) { return a_caso(((a % p) + p) % p, ((b % p) + p) % p, s); };
  const float a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
  return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}
float frattale(float x, float y, int p, std::uint32_t s, int n) {
  float t = 0, k = 0.5f, tot = 0;
  for (int i = 0; i < n; ++i) { t += rumore(x, y, p, s + static_cast<std::uint32_t>(i) * 71u) * k; tot += k; x *= 2; y *= 2; p *= 2; k *= 0.5f; }
  return t / tot;
}

namespace {

struct Tex { Rampa r; float l; };
using Ricetta = std::function<Tex(int, int)>;

Trama fai(int bit, float densita, const Ricetta& f) {
  Trama t;
  t.bit = bit; t.densita = densita;
  const int n = 1 << bit;
  t.mip.emplace_back(static_cast<size_t>(n) * static_cast<size_t>(n));
  squadra_disegno().esegui(n, [&](int y) {
    for (int x = 0; x < n; ++x) {
      const Tex q = f(x, y);
      t.mip[0][static_cast<size_t>(y * n + x)] = static_cast<std::uint16_t>((q.r << 8) | static_cast<int>(std::clamp(q.l * 16, 0.0f, 255.0f)));
    }
  });
  for (int l = 1; l <= bit; ++l) {                 // la rampa più frequente vince, il livello è la media di chi la porta
    const int m = n >> l;
    const auto& a = t.mip.back();
    std::vector<std::uint16_t> b(static_cast<size_t>(m) * static_cast<size_t>(m));
    for (int y = 0; y < m; ++y)
      for (int x = 0; x < m; ++x) {
        const std::uint16_t q[4] = {a[static_cast<size_t>(2 * y * 2 * m + 2 * x)], a[static_cast<size_t>(2 * y * 2 * m + 2 * x + 1)],
                                    a[static_cast<size_t>((2 * y + 1) * 2 * m + 2 * x)], a[static_cast<size_t>((2 * y + 1) * 2 * m + 2 * x + 1)]};
        int meglio = 0, voti = 0;
        for (int i = 0; i < 4; ++i) { int c = 0; for (int j = 0; j < 4; ++j) c += (q[j] >> 8) == (q[i] >> 8); if (c > voti) { voti = c; meglio = i; } }
        int s = 0, c = 0;
        for (int j = 0; j < 4; ++j) if ((q[j] >> 8) == (q[meglio] >> 8)) { s += q[j] & 255; ++c; }
        b[static_cast<size_t>(y * m + x)] = static_cast<std::uint16_t>((q[meglio] & 0xff00) | (s / c));
      }
    t.mip.push_back(std::move(b));
  }
  return t;
}

float bordo(int x, int passo, int spessore) { const int m = ((x % passo) + passo) % passo; return m < spessore ? 1.0f : 0.0f; }

// distanza dal più vicino confine fra celle di Voronoi: per crepe e pietre
float crepa(float x, float y, int p, std::uint32_t s) {
  const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
  float d1 = 9, d2 = 9;
  for (int j = -1; j <= 1; ++j)
    for (int i = -1; i <= 1; ++i) {
      const int a = ((xi + i) % p + p) % p, b = ((yi + j) % p + p) % p;
      const float px = static_cast<float>(xi + i) + a_caso(a, b, s), py = static_cast<float>(yi + j) + a_caso(a, b, s + 9);
      const float d = std::sqrt((px - x) * (px - x) + (py - y) * (py - y));
      if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
  return d2 - d1;
}

// ---- figurine ----------------------------------------------------------------------------------------------------
struct Quadro {
  int w, h;
  std::vector<std::uint8_t> p;
  Quadro(int ww, int hh) : w(ww), h(hh), p(static_cast<size_t>(ww * hh), 0) {}
  void metti(int x, int y, std::uint8_t c) { if (x >= 0 && y >= 0 && x < w && y < h) p[static_cast<size_t>(y * w + x)] = c ? c : std::uint8_t{1}; }
  std::uint8_t a(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h ? p[static_cast<size_t>(y * w + x)] : std::uint8_t{0}; }
};
Figurina finita(const Quadro& q) {
  Figurina f;
  f.w = q.w; f.h = q.h;
  f.mip.push_back(q.p);
  while ((f.w >> f.mip.size()) >= 2 && (f.h >> f.mip.size()) >= 2) {
    const int l = static_cast<int>(f.mip.size()), w = f.w >> l, h = f.h >> l, ww = f.w >> (l - 1);
    const auto& a = f.mip.back();
    std::vector<std::uint8_t> b(static_cast<size_t>(w * h), 0);
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) {
        std::uint8_t v[4]{}; int n = 0;
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) if (const auto c = a[static_cast<size_t>((2 * y + j) * ww + 2 * x + i)]) v[n++] = c;
        if (n >= 2) { for (int i = 1; i < n; ++i) for (int j = i; j > 0 && v[j - 1] > v[j]; --j) std::swap(v[j - 1], v[j]); b[static_cast<size_t>(y * w + x)] = v[n / 2]; }
      }
    f.mip.push_back(std::move(b));
  }
  return f;
}
constexpr float LX = -0.55f, LY = -0.70f, LZ = 0.46f;       // luce sulle figurine: da sinistra in alto

void tronco(Quadro& q, float x0, float y0, float x1, float y1, float r0, float r1, Rampa ra, float base, std::uint32_t s) {
  const int n = static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0)) * 2) + 2;
  for (int i = 0; i <= n; ++i) {
    const float f = static_cast<float>(i) / static_cast<float>(n), x = x0 + (x1 - x0) * f, y = y0 + (y1 - y0) * f, r = r0 + (r1 - r0) * f;
    for (int k = static_cast<int>(std::floor(-r)); k <= static_cast<int>(std::ceil(r)); ++k) {
      const float t = static_cast<float>(k) / std::max(r, 0.6f);
      if (std::fabs(t) > 1.05f) continue;
      const int px = static_cast<int>(x) + k, py = static_cast<int>(y);
      q.metti(px, py, tono(ra, base - t * 3.2f + (a_caso(px, py / 3, s) - 0.5f) * 3, px, py));
    }
  }
}
void ciuffo(Quadro& q, float cx, float cy, float rx, float ry, Rampa ra, float base, float forza, std::uint32_t s) {
  for (int y = static_cast<int>(cy - ry * 1.25f); y <= static_cast<int>(cy + ry * 1.25f); ++y)
    for (int x = static_cast<int>(cx - rx * 1.25f); x <= static_cast<int>(cx + rx * 1.25f); ++x) {
      const float dx = (static_cast<float>(x) - cx) / rx, dy = (static_cast<float>(y) - cy) / ry;
      const float bordo_ = 1 + (a_caso(x / 2, y / 2, s) - 0.5f) * 0.42f + (a_caso(x, y, s + 3) - 0.5f) * 0.25f;
      const float d = (dx * dx + dy * dy) / (bordo_ * bordo_);
      if (d > 1) continue;
      const float nz = std::sqrt(1 - d), n = dx * LX + dy * LY + nz * LZ;
      const float foglia = (a_caso(x / 2, y / 2, s + 5) - 0.5f) * 3.4f + (a_caso(x, y, s + 6) - 0.5f) * 1.6f;
      q.metti(x, y, tono(ra, base + n * forza + foglia, x, y));
    }
}

Figurina albero(int scenario, std::uint32_t s) {
  if (scenario == 2) {                             // abete: palchi spioventi con la neve sulle punte
    Quadro q(96, 176);
    tronco(q, 48, 175, 48, 90, 3.4f, 1.6f, LEGNO, 6, s);
    const int palchi = 11;
    for (int k = palchi - 1; k >= 0; --k) {
      const float t = static_cast<float>(k) / (palchi - 1), y0 = 6 + t * 138, larga = 5 + 38 * std::pow(t, 0.85f), alta = 13 + 15 * t;
      for (int x = static_cast<int>(-larga); x <= static_cast<int>(larga); ++x) {
        const float u = std::fabs(static_cast<float>(x)) / larga;
        const float orlo = alta * (0.55f + 0.45f * u) + (a_caso(x / 2, k, s) - 0.4f) * 9;
        const float cima = alta * u * 0.62f;
        for (int y = static_cast<int>(cima); y < static_cast<int>(orlo); ++y) {
          const float v = (static_cast<float>(y) - cima) / std::max(1.0f, orlo - cima);
          const int px = 48 + x, py = static_cast<int>(y0) + y;
          const float l = 8.2f - 6.5f * v - static_cast<float>(x) / larga * 2.2f + (a_caso(px, py / 2, s + 4) - 0.5f) * 4;
          const bool neve = v < 0.16f && a_caso(px / 2, k, s + 8) > 0.45f;
          q.metti(px, py, neve ? tono(GRIGIO, 13.5f - static_cast<float>(x) / larga * 1.5f, px, py) : tono(CHIOMA, l, px, py));
        }
      }
    }
    return finita(q);
  }
  Quadro q(144, 168);
  tronco(q, 72, 167, 70, 84, 6.0f, 3.6f, LEGNO, 6.5f, s);
  for (int i = 0; i < 6; ++i) {
    const float a = a_caso(i, 1, s) * 2 - 1;
    tronco(q, 71, 112.0f - static_cast<float>(i) * 6, 72 + a * 46, 78 - a_caso(i, 2, s) * 34, 2.6f, 1.0f, LEGNO, 5.5f, s + 1);
  }
  struct C { float x, y, r; };
  std::vector<C> c;
  for (int i = 0; i < 34; ++i) {
    const float a = a_caso(i, 3, s) * 6.283f, d = std::sqrt(a_caso(i, 4, s));
    c.push_back({72 + std::cos(a) * d * 48, 60 + std::sin(a) * d * 38, 13 + a_caso(i, 5, s) * 11});
  }
  std::sort(c.begin(), c.end(), [](const C& a, const C& b) { return a.y - a.r * 0.4f > b.y - b.r * 0.4f; });
  for (size_t i = 0; i < c.size(); ++i) {
    const float alto = (100 - c[i].y) / 80;        // i ciuffi alti prendono più sole
    ciuffo(q, c[i].x, c[i].y, c[i].r * 1.15f, c[i].r * 0.86f, CHIOMA, 3.2f + alto * 2.8f, 6.0f, s + static_cast<std::uint32_t>(i) * 13);
  }
  return finita(q);
}

Figurina palma(std::uint32_t s) {
  Quadro q(136, 176);
  const float piega = (a_caso(1, 1, s) - 0.5f) * 44;
  float px = 68 + piega, py = 175;
  for (int i = 1; i <= 26; ++i) {
    const float f = static_cast<float>(i) / 26, x = 68 + piega * (1 - f) * (1 - f), y = 175 - f * 125;
    tronco(q, px, py, x, y, 4.4f - f * 1.7f, 4.3f - f * 1.7f, LEGNO, (i & 1) ? 8.5f : 6.2f, s);
    px = x; py = y;
  }
  const int fronde = 13;
  for (int giro = 0; giro < 2; ++giro)
    for (int i = 0; i < fronde; ++i) {
      if ((i & 1) != giro) continue;
      const float a = -3.55f + static_cast<float>(i) / (fronde - 1) * 3.96f + (a_caso(i, 7, s) - 0.5f) * 0.25f, lunga = 50 + a_caso(i, 8, s) * 16;
      float x = px, y = py, vx = std::cos(a), vy = std::sin(a);
      for (int k = 0; k < static_cast<int>(lunga); ++k) {
        const float t = static_cast<float>(k) / lunga;
        x += vx; y += vy; vy += 0.030f + t * 0.018f; vx *= 0.995f;
        const float foglia = 13 * std::sin(std::min(1.0f, t * 1.5f + 0.12f) * 2.6f);
        for (int l = -1; l <= 1; l += 2)
          for (int j = 0; j < static_cast<int>(foglia); ++j) {
            if (((k + j / 3) % 3) == 2) continue;       // i denti della foglia
            const float jj = static_cast<float>(j), qx = x + static_cast<float>(l) * jj * 0.35f * std::fabs(vy) + vx * jj * 0.30f, qy = y + jj * 0.62f * (l > 0 ? 1.0f : 0.5f) + (l < 0 ? -jj * 0.28f : 0);
            const float lu = 8.8f - jj * 0.42f - (vy > 0.4f ? 2.0f : 0.0f) + (l < 0 ? 2.4f : 0.0f) - vx * 1.4f + static_cast<float>(giro) * 1.4f;
            q.metti(static_cast<int>(qx), static_cast<int>(qy), tono(CHIOMA, lu, static_cast<int>(qx), static_cast<int>(qy)));
          }
        q.metti(static_cast<int>(x), static_cast<int>(y), tinta(CHIOMA, 12));
      }
    }
  for (int i = 0; i < 4; ++i) ciuffo(q, px - 5 + static_cast<float>(i) * 3.4f, py + 5 + a_caso(i, 9, s) * 3, 3.2f, 3.4f, LEGNO, 5, 5, s + 40);
  return finita(q);
}

void colonna(Quadro& q, float x, float y0, float y1, float r, std::uint32_t s) {
  for (int y = static_cast<int>(y1 - r); y <= static_cast<int>(y0); ++y)
    for (int k = static_cast<int>(-r); k <= static_cast<int>(r); ++k) {
      const float t = static_cast<float>(k) / r, cima = y1 + r * (1 - std::sqrt(std::max(0.0f, 1 - t * t))) - r;
      if (static_cast<float>(y) < cima) continue;
      const int px = static_cast<int>(x) + k;
      const float coste = std::cos(std::asin(std::clamp(t, -1.0f, 1.0f)) * 9) * 1.7f;
      const bool spina = a_caso(px, y / 3, s) > 0.93f;
      q.metti(px, y, spina ? tinta(CHIOMA, 14) : tono(CHIOMA, 7.4f - t * 4.2f + coste, px, y));
    }
}
Figurina cactus(std::uint32_t s) {
  Quadro q(80, 144);
  colonna(q, 40, 143, 14 + a_caso(0, 0, s) * 16, 9.5f, s);
  for (int l = -1; l <= 1; l += 2) {
    if (a_caso(l + 2, 1, s) < 0.18f) continue;
    const float y = 78 - a_caso(l + 2, 2, s) * 22, su = y - 24 - a_caso(l + 2, 3, s) * 26, x = 40 + static_cast<float>(l) * 25;
    for (int k = 0; k <= 25; ++k)
      for (int j = -6; j <= 6; ++j) {
        const int px = 40 + l * k, py = static_cast<int>(y) + j + (k > 19 ? -(k - 19) / 2 : 0);
        q.metti(px, py, tono(CHIOMA, 6.8f - static_cast<float>(j) * 0.6f + ((j + 6) % 4 == 0 ? -1.6f : 0.6f), px, py));
      }
    colonna(q, x, y + 5, su, 6.6f, s + static_cast<std::uint32_t>(l + 3));
  }
  return finita(q);
}
Figurina cespuglio(int scenario, std::uint32_t s) {
  Quadro q(64, 40);
  if (scenario == 0) {                             // sterpo secco
    for (int i = 0; i < 40; ++i) {
      const float a = -3.0f + a_caso(i, 1, s) * 2.86f, l = 14 + a_caso(i, 2, s) * 22;
      float x = 32, y = 39;
      for (int k = 0; k < static_cast<int>(l); ++k) { x += std::cos(a) * 0.95f; y += std::sin(a) * 0.9f; q.metti(static_cast<int>(x), static_cast<int>(y), tinta(i % 3 ? SUOLO : CHIOMA, 6 + static_cast<int>(static_cast<float>(k) / l * 6) + (i & 1))); }
    }
    return finita(q);
  }
  for (int i = 0; i < 9; ++i) ciuffo(q, 12 + a_caso(i, 1, s) * 40, 30 - a_caso(i, 2, s) * 14, 9 + a_caso(i, 3, s) * 5, 8 + a_caso(i, 4, s) * 3, CHIOMA, 4.0f + static_cast<float>(i) * 0.25f, 6, s + static_cast<std::uint32_t>(i) * 7);
  if (scenario == 1 || scenario == 4)
    for (int i = 0; i < 14; ++i) { const int x = 8 + static_cast<int>(a_caso(i, 6, s) * 48), y = 8 + static_cast<int>(a_caso(i, 7, s) * 24); if (q.a(x, y)) q.metti(x, y, tinta(scenario == 1 ? ROSA : ARANCIO, 12 + (i & 1) * 2)); }
  return finita(q);
}
Figurina sasso(std::uint32_t s) {
  Quadro q(48, 32);
  for (int y = 4; y < 32; ++y)
    for (int x = 0; x < 48; ++x) {
      const float dx = (static_cast<float>(x) - 24) / (20 + (rumore(static_cast<float>(x) / 7, static_cast<float>(y) / 7, 99, s) - 0.5f) * 9), dy = (static_cast<float>(y) - 31) / (22 + (rumore(static_cast<float>(x) / 9, 3, 99, s + 1) - 0.5f) * 12);
      const float d = dx * dx + dy * dy;
      if (d > 1) continue;
      const float faccia = std::floor(rumore(static_cast<float>(x) / 9, static_cast<float>(y) / 8, 99, s + 2) * 5);
      q.metti(x, y, tono(CEMENTO, 7.5f + (dx * LX + dy * LY) * 4.5f + faccia - 2 + (a_caso(x, y, s) - 0.5f) * 1.4f, x, y));
    }
  return finita(q);
}
Figurina paletto() {
  Quadro q(8, 64);
  for (int y = 2; y < 64; ++y)
    for (int x = 1; x < 7; ++x) {
      const bool cat = y > 12 && y < 20 && x > 1 && x < 6;
      q.metti(x, y, cat ? tinta(ROSSO, 11 + (x == 2)) : (y > 8 && y < 24) ? tinta(GRIGIO, 3) : tinta(GRIGIO, 14 - x));
    }
  return finita(q);
}
Figurina freccia(bool destra) {
  Quadro q(64, 56);
  for (int y = 0; y < 56; ++y)
    for (int x = 0; x < 64; ++x) {
      if (y >= 34) { if (x == 12 || x == 13 || x == 50 || x == 51) q.metti(x, y, tinta(GRIGIO, x & 1 ? 7 : 10)); continue; }
      const int xx = destra ? x : 63 - x, k = (xx - std::abs(y - 17) + 64) % 32;
      const bool orlo = x < 2 || x > 61 || y < 2 || y > 31;
      q.metti(x, y, orlo ? tinta(GRIGIO, 14) : k < 15 ? tinta(ROSSO, 10 - y / 12) : tinta(GRIGIO, 15 - y / 14));
    }
  return finita(q);
}

}  // namespace

Trame Trame::crea(int sc) {
  Trame t;
  const auto metti = [&](Mat m, Trama q) { t.mat[static_cast<size_t>(m)] = std::move(q); };
  const auto fx = [](int v, float k) { return static_cast<float>(v) * k; };

  metti(Mat::asfalto, fai(8, 16, [&](int x, int y) -> Tex {
    float l = 6.5f + (frattale(fx(x, 1 / 32.f), fx(y, 1 / 32.f), 8, 11, 3) - 0.5f) * 1.8f;
    const float h = a_caso(x, y, 12);
    l += (h - 0.5f) * 1.0f;
    if (h > 0.988f) l += 1.5f; else if (h < 0.015f) l -= 1.4f;
    const float c = crepa(fx(x, 1 / 64.f) + rumore(fx(x, 1 / 8.f), fx(y, 1 / 8.f), 32, 14) * 0.12f, fx(y, 1 / 64.f) + rumore(fx(x, 1 / 8.f), fx(y, 1 / 8.f), 32, 15) * 0.12f, 4, 13);
    if (c < 0.014f && rumore(fx(x, 1 / 48.f), fx(y, 1 / 48.f), 5, 16) > 0.5f) l -= 2.0f;
    if (x > 150 && x < 214 && y > 30 && y < 84) { l -= 0.9f; if (x == 151 || x == 213 || y == 31 || y == 83) l -= 1.8f; }     // rappezzo
    return {GRIGIO, l};
  }));
  metti(Mat::terra, fai(8, 16, [&](int x, int y) -> Tex {
    float l = 7.6f + (frattale(fx(x, 1 / 32.f), fx(y, 1 / 64.f), 8, 21, 4) - 0.5f) * 5.0f + (a_caso(x, y, 22) - 0.5f) * 1.5f;
    const float cx = std::floor(fx(x, 1 / 8.f)), cy = std::floor(fx(y, 1 / 8.f));
    const float r = a_caso(static_cast<int>(cx), static_cast<int>(cy), 23);
    if (r > 0.80f) {                               // sassi: luce sopra, ombra sotto
      const float dx = fx(x, 1.f) - cx * 8 - 4 + r * 2 - 1, dy = fx(y, 1.f) - cy * 8 - 4, d = dx * dx + dy * dy * 1.6f, R = 2 + r * 4;
      if (d < R) return {CEMENTO, 9.5f - dx * 0.8f + dy * 0.9f};
      if (d < R + 4 && dy < 0) l -= 2.2f;
    }
    return {SUOLO, l};
  }));
  metti(Mat::ghiaccio, fai(8, 12, [&](int x, int y) -> Tex {
    float l = 12.2f + (frattale(fx(x, 1 / 32.f), fx(y, 1 / 32.f), 8, 31, 3) - 0.5f) * 4.0f + (a_caso(x, y, 32) - 0.5f) * 0.7f;
    const float c = crepa(fx(x, 1 / 42.67f), fx(y, 1 / 42.67f), 6, 33);
    if (c < 0.025f) return {GRIGIO, 15};
    if (c < 0.05f) l -= 1.6f;
    if (a_caso(x, y, 34) > 0.985f) return {GRIGIO, 15};
    return {VETRO, l};
  }));
  metti(Mat::neve, fai(8, 12, [&](int x, int y) -> Tex {
    const float l = 13.4f + (frattale(fx(x, 1 / 16.f), fx(y, 1 / 32.f), 16, 41, 3) - 0.5f) * 4.0f, h = a_caso(x, y, 42);
    if (h > 0.95f) return {SUOLO, 6 + h * 4};
    return {rumore(fx(x, 1 / 24.f), fx(y, 1 / 24.f), 11, 43) > 0.62f ? VETRO : GRIGIO, l};
  }));
  metti(Mat::erba, fai(9, 10, [&](int x, int y) -> Tex {
    const float a = frattale(fx(x, 1 / 64.f), fx(y, 1 / 64.f), 8, 51, 4), h = a_caso(x, y, 52);
    float l = 7.0f + (a - 0.5f) * 3.2f + (rumore(fx(x, 1 / 8.f), fx(y, 1 / 8.f), 64, 58) - 0.5f) * 2.6f + (h - 0.5f) * 1.6f;
    if (sc == 0) {                                 // sabbia: increspature del vento, sassi, qualche ciuffo
      const float onda = std::sin((fx(y, 1.f) + (rumore(fx(x, 1 / 32.f), fx(y, 1 / 32.f), 16, 53) - 0.5f) * 46) * 6.2832f / 12.8f);
      l = 9.0f + (a - 0.5f) * 3.5f + onda * 0.95f + (h - 0.5f) * 0.9f;
      if (h > 0.9965f) return {CEMENTO, 6};
      if (rumore(fx(x, 1 / 20.48f), fx(y, 1 / 20.48f), 25, 54) > 0.86f && a_caso(x, y / 2, 55) > 0.55f) return {CHIOMA, 6 + h * 5};
      return {PRATO, l};
    }
    const int ty = y / 5, tx = (x + (ty & 1) * 2) / 4;       // ciuffi: punta chiara, piede scuro
    const float c = a_caso(tx, ty, 56);
    const int k = y % 5;
    if (c > 0.42f && ((x + (ty & 1) * 2) % 4) == static_cast<int>(c * 40) % 4) l += k < 2 ? -1.7f : 1.9f;
    if (sc == 4) {                                 // campi: file di spighe
      const float fila = std::sin(fx(x, 6.2832f / 8));
      l = 8.4f + (a - 0.5f) * 4 + fila * 1.1f + (h - 0.5f) * 1.8f;
      if (h > 0.992f) return {ROSSO, 9};
    }
    if (sc == 1 && h > 0.9955f) return {h > 0.9978f ? ROSA : ARANCIO, 12};
    if (sc == 2) { if (h > 0.997f) return {GRIGIO, 13}; if (rumore(fx(x, 1 / 42.67f), fx(y, 1 / 42.67f), 12, 57) > 0.84f) return {CEMENTO, 7 + h * 3}; }
    if (sc == 3) l -= 0.6f;
    return {PRATO, l};
  }));
  metti(Mat::acqua, fai(8, 4, [&](int x, int y) -> Tex {
    // onde corte: creste sottili e allungate, cavi scuri
    const float a = frattale(fx(x, 1 / 32.f), fx(y, 1 / 16.f), 8, 61, 3);
    const float c = 1 - std::fabs(rumore(fx(x, 1 / 16.f) + a * 1.5f, fx(y, 1 / 5.33f), 48, 62) * 2 - 1);
    const float m = rumore(fx(x, 1 / 10.67f), fx(y, 1 / 8.f), 32, 63);
    return {ACQUA, 6.2f + (a - 0.5f) * 5.0f + (c > 0.86f && m > 0.45f ? 2.6f : c < 0.25f ? -0.9f : 0.0f)};
  }));
  t.onde = t.di(Mat::acqua);
  metti(Mat::cemento, fai(8, 16, [&](int x, int y) -> Tex {
    float l = 8.6f + (frattale(fx(x, 1 / 32.f), fx(y, 1 / 32.f), 8, 71, 3) - 0.5f) * 3.0f + (a_caso(x, y, 72) - 0.5f) * 0.9f;
    if (bordo(x, 64, 1) + bordo(y, 64, 1) > 0) l -= 2.6f; else if (bordo(x - 1, 64, 1) + bordo(y - 1, 64, 1) > 0) l += 1.2f;
    if (rumore(fx(x, 1 / 6.f), fx(y, 1 / 64.f), 43, 73) > 0.74f) l -= 1.3f;       // colature
    return {CEMENTO, l};
  }));
  metti(Mat::impalcato, fai(7, 16, [&](int x, int y) -> Tex {
    const int m = x % 32;
    const float l = 4.4f + (m < 5 ? 2.4f : m == 5 ? -1.8f : 0.0f) + (y % 64 < 3 ? 1.6f : 0) + (a_caso(x, y, 74) - 0.5f) * 0.8f;
    return {CEMENTO, l};
  }));
  metti(Mat::muro, fai(7, 16, [&](int x, int y) -> Tex {     // conci di pietra
    const int r = y / 8, xx = (x + (r & 1) * 8) % 16, yy = y % 8, id = (x + (r & 1) * 8) / 16;
    float l = 7.6f + (a_caso(id % 8, r, 75) - 0.5f) * 3.2f + (a_caso(x, y, 76) - 0.5f) * 1.4f;
    if (xx == 0 || yy == 0) l = 3.6f; else if (yy == 7) l += 1.5f; else if (xx == 15 || yy == 1) l -= 1.0f;
    return {CEMENTO, l};
  }));
  metti(Mat::soffitto, fai(7, 8, [&](int x, int y) -> Tex {
    if (y % 64 < 8 && x % 32 > 12 && x % 32 < 20) return {ARANCIO, 14.5f};        // plafoniere
    float l = 6.0f + (a_caso(x, y, 77) - 0.5f) * 0.8f - ((x % 16 == 0 || y % 16 == 0) ? 2.0f : 0.0f);
    const int d = std::min(y % 64, 64 - y % 64);
    l += std::max(0.0f, 3.5f - static_cast<float>(d) * 0.18f);
    return {CEMENTO, l};
  }));
  metti(Mat::tubo, fai(7, 8, [&](int x, int y) -> Tex {
    float l = 8.4f + (a_caso(x, y, 78) - 0.5f) * 0.7f + (rumore(fx(x, 1 / 16.f), fx(y, 1 / 16.f), 8, 79) - 0.5f) * 1.6f;
    const int m = y % 32;
    if (m == 0) l = 3.6f; else if (m == 1) l += 2.6f; else if (m == 31) l -= 1.6f;
    if ((m == 4 || m == 27) && x % 8 == 3) l += 2.8f;            // bulloni
    if (x % 32 == 0) l -= 1.8f;
    return {VETRO, l};
  }));
  metti(Mat::sbarramento, fai(6, 32, [&](int x, int y) -> Tex { return {((x + y) / 14) & 1 ? ROSSO : GRIGIO, ((x + y) / 14) & 1 ? 9.0f : 14.0f}; }));
  metti(Mat::traliccio, fai(6, 32, [&](int x, int y) -> Tex { return {ARANCIO, 7.6f + ((x + y) % 21 < 3 || (x - y + 64) % 21 < 3 ? 2.0f : 0.0f) - (y % 32 < 2 ? 2.4f : 0.0f)}; }));
  metti(Mat::intonaco, fai(7, 16, [&](int x, int y) -> Tex { return {CEMENTO, 12.4f + (frattale(fx(x, 1 / 32.f), fx(y, 1 / 32.f), 4, 81, 3) - 0.5f) * 3 + (a_caso(x, y, 82) - 0.5f) * 0.6f}; }));
  metti(Mat::mattoni, fai(7, 32, [&](int x, int y) -> Tex {
    const int r = y / 4, xx = (x + (r & 1) * 4) % 8;
    if (y % 4 == 0 || xx == 0) return {CEMENTO, 7};
    return {a_caso((x + (r & 1) * 4) / 8 % 16, r, 83) > 0.7f ? LEGNO : ROSSO, 6.6f + (a_caso((x + (r & 1) * 4) / 8 % 16, r, 84) - 0.5f) * 3 + (y % 4 == 3 ? 0.9f : 0)};
  }));
  metti(Mat::vetrata, fai(8, 8, [&](int x, int y) -> Tex {   // finestre larghe 2 m, piani di 4 m
    const int cx = x / 16, cy = y / 32, xx = x % 16, yy = y % 32;
    if (yy < 7 || xx < 2) return {CEMENTO, 8.6f + (yy == 6 ? 2.2f : 0.0f) - (yy == 0 ? 2.0f : 0.0f) - (xx == 1 ? 1.6f : 0.0f)};
    const float a = a_caso(cx, cy, 85);
    if (a < (sc == 3 ? 0.30f : 0.08f)) return {ARANCIO, 11.0f + a * 9 + (yy > 26 ? 1.5f : 0.0f) - (xx == 8 ? 4.0f : 0.0f)};
    if (xx == 8) return {GRIGIO, 4};
    return {VETRO, 4.5f + fx(yy, 0.16f) + a * 3 + (((x + y * 2) / 9) % 5 == 0 ? 2.2f : 0.0f)};
  }));
  metti(Mat::tetto, fai(7, 16, [&](int x, int y) -> Tex {
    const int r = y / 6, xx = (x + (r & 1) * 4) % 8;
    return {sc == 3 ? CEMENTO : LEGNO, 6.6f + (y % 6 == 0 ? -2.6f : y % 6 == 5 ? 1.6f : 0.0f) + (xx == 0 ? -1.2f : 0.0f) + (a_caso(x / 8, r, 86) - 0.5f) * 1.8f};
  }));
  const auto assi = [&](Rampa r, float base) { return fai(7, 16, [&, r, base](int x, int y) -> Tex {
    const int a = x / 5;
    return {r, base + (a_caso(a, 0, 87) - 0.5f) * 2.0f + (x % 5 == 0 ? -2.8f : 0.0f) + (rumore(fx(x, 0.8f), fx(y, 1 / 16.f), 102, 88) - 0.5f) * 2.4f};
  }); };
  metti(Mat::legno, assi(LEGNO, 8.4f));
  metti(Mat::legno_rosso, assi(ROSSO, 7.0f));
  metti(Mat::metallo, fai(6, 32, [&](int x, int y) -> Tex { return {GRIGIO, 9.4f + std::sin(fx(x, 6.2832f / 8)) * 1.7f + (a_caso(x, y, 89) - 0.5f) * 0.5f}; }));
  const auto pieno = [&](Rampa r, float base) { return fai(6, 8, [&, r, base](int x, int y) -> Tex { return {r, base + (rumore(fx(x, 1 / 8.f), fx(y, 1 / 8.f), 8, 90) - 0.5f) * 1.2f - (y % 32 == 0 ? 1.4f : 0.0f)}; }); };
  metti(Mat::bianco, pieno(GRIGIO, 14));
  metti(Mat::rosso, pieno(ROSSO, 9));
  metti(Mat::giallo, pieno(ARANCIO, 11.5f));
  metti(Mat::blu, pieno(BLU, 8));
  metti(Mat::scacchi, fai(6, 16, [&](int x, int y) -> Tex { return {GRIGIO, ((x / 8) ^ (y / 8)) & 1 ? 14.5f : 1.8f}; }));
  metti(Mat::tronco, pieno(LEGNO, 6));
  metti(Mat::campo_tennis, fai(8, 8, [&](int x, int y) -> Tex {
    const int a = std::min(x % 64, 64 - x % 64), b = std::min(y % 128, 128 - y % 128);
    return {a < 1 || b < 1 ? GRIGIO : SUOLO, a < 1 || b < 1 ? 14.0f : 7.6f + (a_caso(x, y, 91) - 0.5f) * 1.4f};
  }));
  metti(Mat::rete, fai(6, 32, [&](int x, int y) -> Tex { return {GRIGIO, x % 4 == 0 || y % 4 == 0 ? 11.0f : 3.0f}; }));
  metti(Mat::vela, fai(7, 8, [&](int x, int y) -> Tex { return {y % 48 > 20 && y % 48 < 28 ? BLU : GRIGIO, y % 48 > 20 && y % 48 < 28 ? 9.0f : 14.4f - (x % 16 == 0 ? 1.2f : 0.0f)}; }));
  metti(Mat::guardrail, pieno(GRIGIO, 10));
  for (Mat m : {Mat::fronda, Mat::chioma, Mat::cactus}) metti(m, pieno(CHIOMA, 7));

  for (std::uint32_t i = 0; i < VARIANTI; ++i) {
    const auto f = [&](Fig q) -> Figurina& { return t.fig[static_cast<size_t>(q)][i]; };
    f(Fig::albero) = albero(sc, 100 + i * 17);
    f(Fig::palma) = palma(200 + i * 17);
    f(Fig::cactus) = cactus(300 + i * 17);
    f(Fig::cespuglio) = cespuglio(sc, 400 + i * 17);
    f(Fig::sasso) = sasso(500 + i * 17);
    f(Fig::paletto) = paletto();
    f(Fig::freccia_sx) = freccia(false);
    f(Fig::freccia_dx) = freccia(true);
  }
  return t;
}

}  // namespace grafica
