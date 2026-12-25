#include "disegno_pad.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using namespace grafica;
using namespace comandi;

namespace {
struct Forma {                                     // misure in pixel dal centro
  double corpo_w, corpo_h, corpo_y, spigolo;       // la scocca fra le impugnature
  double ix, iy, jx, jy, r0, r1;                   // impugnatura: da (ix, iy) a (jx, jy), raggi
  double fonde;                                    // quanto si fondono le parti
  double lsx, lsy, rsx, rsy, dx, dy, bx, by;       // levette, croce, tasti
  double passo;                                    // distanza dei quattro tasti dal loro centro
  float scuro;                                     // tono della plastica
};
constexpr std::array<Forma, 5> FORME{{
    {120, 64, -28, 32, 120, -8, 146, 92, 60, 34, 26, -100, -36, 50, 34, -50, 34, 100, -36, 23, 4.6f},        // xbox
    {118, 58, -34, 26, 122, -18, 142, 96, 54, 28, 16, -54, 32, 54, 32, -104, -36, 104, -36, 23, 5.4f},       // playstation
    {124, 66, -24, 34, 122, -6, 146, 88, 58, 34, 26, -102, -36, 52, 32, -52, 32, 102, -36, 23, 3.6f},        // nintendo
    {126, 62, -28, 32, 126, -10, 158, 92, 56, 34, 22, -60, 34, 60, 34, -106, -38, 106, -38, 23, 3.0f},        // muta
    {114, 58, -28, 28, 114, -10, 126, 84, 60, 36, 18, -50, 36, 50, 36, -100, -34, 100, -34, 23, 4.0f},        // logitech
}};

double morbida(double a, double b, double k) { const double h = std::clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0); return b + (a - b) * h - k * h * (1 - h); }
double distanza(const Forma& f, double x, double y) {              // negativa dentro
  x = std::fabs(x);
  const double qx = x - (f.corpo_w - f.spigolo), qy = std::fabs(y - f.corpo_y) - (f.corpo_h - f.spigolo);
  const double scatola = std::hypot(std::max(qx, 0.0), std::max(qy, 0.0)) + std::min(std::max(qx, qy), 0.0) - f.spigolo;
  const double ex = f.jx - f.ix, ey = f.jy - f.iy, h = std::clamp(((x - f.ix) * ex + (y - f.iy) * ey) / (ex * ex + ey * ey), 0.0, 1.0);
  const double mano = std::hypot(x - f.ix - ex * h, y - f.iy - ey * h) - (f.r0 + (f.r1 - f.r0) * h);
  return morbida(scatola, mano, f.fonde);
}

constexpr int W = 420, H = 290;
struct Scocca { std::vector<std::uint8_t> p; };
const Scocca& scocca(Famiglia k) {
  static std::array<Scocca, 5> tutte;
  Scocca& s = tutte[static_cast<size_t>(k)];
  if (!s.p.empty()) return s;
  s.p.assign(static_cast<size_t>(W) * H, 0);
  const Forma& f = FORME[static_cast<size_t>(k)];
  const auto alta = [&](double x, double y) {      // quota della plastica: bordo tondo, dorso appena bombato
    const double d = -distanza(f, x, y), r = 30;
    if (d <= 0) return 0.0;
    const double t = std::min(1.0, d / r);
    return 22 * std::sqrt(1 - (1 - t) * (1 - t)) + std::min(d, 70.0) * 0.09;
  };
  for (int j = 0; j < H; ++j)
    for (int i = 0; i < W; ++i) {
      const double x = i - W / 2 + 0.5, y = j - H / 2 + 0.5, d = distanza(f, x, y);
      auto& c = s.p[static_cast<size_t>(j) * W + static_cast<size_t>(i)];
      if (d > 1.2) {                               // ombra a terra
        const double o = distanza(f, x - 5, y - 9);
        if (o < 10) c = static_cast<std::uint8_t>(o < -2 || BAYER[((j & 7) << 3) | (i & 7)] < 40 - o * 4 ? 1 : 0);
        continue;
      }
      if (d > 0) { c = tinta(GRIGIO, 0); continue; }
      const double nx = alta(x - 1, y) - alta(x + 1, y), ny = alta(x, y - 1) - alta(x, y + 1), n = std::sqrt(nx * nx + ny * ny + 4);
      const double luce = (-0.42 * nx - 0.62 * ny + 0.66 * 2) / n, lucido = std::pow(std::max(0.0, (-0.30 * nx - 0.50 * ny + 0.81 * 2) / n), 26);
      double l = f.scuro + (luce - 0.62) * 6.5 + lucido * 2.6;
      const double ax = std::fabs(x);
      const bool gomma = (k == Famiglia::muta || k == Famiglia::xbox) && ax > f.ix - 10 + (y < 0 ? -y * 0.5 : 0) && y > -26 && d < -4;
      if (gomma) { const bool punta = ((i + (j / 3 % 2) * 2) % 4 == 0) && j % 3 == 0; l += punta ? 1.6 : -0.4; }             // la trama zigrinata delle impugnature
      if (k == Famiglia::playstation && std::fabs(x) < 58 && y > -74 && y < -14) l += 1.4;                                    // touchpad
      if (k == Famiglia::nintendo && ax > f.ix - 4 && y > 4) l += 0.8;
      if (std::fabs(d + 3.2) < 0.7) l += 0.9;      // la giunzione dei due gusci
      c = tono(GRIGIO, static_cast<float>(std::clamp(l, 1.0, 14.0)), i, j);
    }
  if (k == Famiglia::playstation) for (int j = -75; j <= -13; ++j) for (const int i : {-59, 59}) s.p[static_cast<size_t>(j + H / 2) * W + static_cast<size_t>(i + W / 2)] = tinta(GRIGIO, 1);
  return s;
}

// un bottone tondo: bordo, cupola, luce in alto a sinistra; premuto scende e si accende
void bottone(Tela& t, double cx, double cy, double r, Rampa rampa, double tono_, bool giu, bool lampo) {
  t.disco(cx, cy, r + 1.8, tinta(GRIGIO, lampo ? 15 : 0));
  if (giu) { rampa = ARANCIO; tono_ = 9; }
  if (lampo) t.anello(cx, cy, r + 2, r + 4.5, tinta(ARANCIO, 13));
  const int R = static_cast<int>(r + 1);
  for (int j = -R; j <= R; ++j) for (int i = -R; i <= R; ++i) {
    const double q = std::hypot(i + 0.5, j + 0.5) / r;
    if (q > 1) continue;
    const double l = tono_ + (giu ? -1.4 : 1.0) * (-(i + j) / r) * 1.3 - q * q * 1.6;
    const int x = static_cast<int>(cx) + i, y = static_cast<int>(cy) + j + (giu ? 1 : 0);
    t.pixel(x, y, tono(rampa, static_cast<float>(l), x, y));
  }
}

void leva(Tela& t, double cx, double cy, double dx, double dy, bool giu, bool lampo, bool anello_bianco, double tempo) {
  t.disco(cx, cy, 25, tinta(GRIGIO, 0));
  for (int j = -24; j <= 24; ++j) for (int i = -24; i <= 24; ++i) if (const double q = std::hypot(i, j); q < 23.5) t.pixel(static_cast<int>(cx) + i, static_cast<int>(cy) + j, tono(GRIGIO, static_cast<float>(1.2 + (i + j) * 0.05 + q * 0.05), i, j));
  if (lampo) t.anello(cx, cy, 24, 27, tinta(ARANCIO, std::fmod(tempo, 0.5) < 0.25 ? 14 : 9));
  const double x = cx + dx * 11, y = cy + dy * 11;
  t.linea(cx, cy, x, y, tinta(GRIGIO, 5), 9);
  if (anello_bianco) t.anello(x, y, 15.5, 18.5, tinta(GRIGIO, 13));
  const double r = giu ? 16 : 17.5;
  for (int j = -18; j <= 18; ++j) for (int i = -18; i <= 18; ++i) {
    const double q = std::hypot(i, j) / r;
    if (q > 1) continue;
    double l = q > 0.72 ? 5.6 - (i + j) * 0.12 : 3.4 + (i + j) * 0.10;                // bordo rialzato, incavo per il pollice
    if (q > 0.78 && (static_cast<int>(std::atan2(j, i) * 9.55 + 60) % 3) == 0) l += 1.4;
    const int px = static_cast<int>(std::lround(x)) + i, py = static_cast<int>(std::lround(y)) + j;
    t.pixel(px, py, tono(giu ? ARANCIO : GRIGIO, static_cast<float>(giu ? l + 3 : l), px, py));
  }
}

void simbolo(Tela& t, Fonte f, double cx, double cy, std::uint8_t c) {      // i quattro segni della PlayStation
  if (f == Fonte::est) t.anello(cx, cy, 4.4, 6.2, c);
  else if (f == Fonte::sud) { t.linea(cx - 5, cy - 5, cx + 4, cy + 4, c, 2); t.linea(cx + 4, cy - 5, cx - 5, cy + 4, c, 2); }
  else if (f == Fonte::ovest) { const int x = static_cast<int>(cx) - 5, y = static_cast<int>(cy) - 5; for (int k = 0; k < 2; ++k) t.cornice(x + k, y + k, 11 - 2 * k, 11 - 2 * k, c); }
  else { t.linea(cx, cy - 6, cx - 6, cy + 4, c, 2); t.linea(cx, cy - 6, cx + 5, cy + 4, c, 2); t.linea(cx - 6, cy + 4, cx + 5, cy + 4, c, 2); }
}
}  // namespace

void disegna_pad(Tela& t, const Caratteri& f, int cx, int cy, Famiglia k, const StatoPad& s, Fonte scelta, Fonte altra, double tempo) {
  const Forma& m = FORME[static_cast<size_t>(k)];
  const auto giu = [&](Fonte q) { return s.di(q) > 0.5f; };
  const auto lampo = [&](Fonte q) { return q != Fonte::nessuna && (q == scelta || q == altra) && std::fmod(tempo, 0.5) < 0.28; };
  // grilletti e dorsali, dietro la scocca
  for (int l = -1; l <= 1; l += 2) {
    const Fonte gr = l < 0 ? Fonte::lt : Fonte::rt, dor = l < 0 ? Fonte::lb : Fonte::rb;
    const int centro = static_cast<int>(std::max({std::fabs(m.dx), std::fabs(m.lsx), m.bx})) - 6;
    int cima = -H / 2;                             // dove comincia la scocca, lì sotto
    while (cima < 0 && distanza(m, centro, cima) > 0) ++cima;
    const int x = cx + l * centro - 27, y = cy + cima - 38;
    const float q = s.di(gr);
    const int scende = static_cast<int>(q * 6);
    for (int j = 0; j < 34; ++j) for (int i = 0; i < 54; ++i) {
      const double u = (i - 26.5) / 27, v = j / 34.0, largo = 0.62 + 0.38 * std::sqrt(v);
      if (std::fabs(u) > largo) continue;
      const bool bordo = std::fabs(u) > largo - 0.07 || j == 0;
      const bool pieno = 1 - v < q;                // si riempie con la corsa
      t.pixel(x + i, y + j + scende, bordo ? tinta(lampo(gr) ? ARANCIO : GRIGIO, lampo(gr) ? 14 : 1) : tono(pieno ? ARANCIO : GRIGIO, static_cast<float>((pieno ? 7 : m.scuro) + 2.4 - v * 3 - u * l * 1.2), i, j));
    }
    f.piccolo.disegna(t, x + 27, y + 5 + scende, scritta(gr, k), tinta(GRIGIO, 14), Allinea::centro);
    for (int j = 0; j < 17; ++j) for (int i = -8; i < 62; ++i) {
      const double u = (i - 26.5) / 35;
      if (std::fabs(u) > 1 - (16 - j) * 0.012) continue;
      const bool bordo = j == 0 || std::fabs(u) > 0.96 - (16 - j) * 0.012;
      t.pixel(x + i, y + 24 + j, bordo ? tinta(lampo(dor) ? ARANCIO : GRIGIO, lampo(dor) ? 14 : 0) : tono(giu(dor) ? ARANCIO : GRIGIO, static_cast<float>((giu(dor) ? 8 : m.scuro + 1) + 2 - j * 0.25), i, j));
    }
    f.piccolo.disegna(t, x + 27, y + 28, scritta(dor, k), tinta(GRIGIO, 15), Allinea::centro);
  }
  const Scocca& c = scocca(k);
  for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i) if (const auto v = c.p[static_cast<size_t>(j) * W + static_cast<size_t>(i)]) t.pixel(cx - W / 2 + i, cy - H / 2 + j, v == 1 ? tinta(GRIGIO, 0) : v);
  // croce
  {
    const double x = cx + m.dx, y = cy + m.dy;
    t.disco(x, y, 25, tinta(GRIGIO, 1)); t.anello(x, y, 23.5, 25, tinta(GRIGIO, 6));
    static constexpr std::pair<Fonte, std::pair<int, int>> BRACCI[] = {{Fonte::su, {0, -1}}, {Fonte::giu, {0, 1}}, {Fonte::sinistra, {-1, 0}}, {Fonte::destra, {1, 0}}};
    const int x0 = static_cast<int>(x), y0 = static_cast<int>(y);
    t.rettangolo(x0 - 21, y0 - 8, 42, 16, tinta(GRIGIO, 0)); t.rettangolo(x0 - 8, y0 - 21, 16, 42, tinta(GRIGIO, 0));
    for (int j = -20; j < 20; ++j) for (int i = -20; i < 20; ++i) {
      const bool or_ = std::abs(j * 2 + 1) < 14, ve = std::abs(i * 2 + 1) < 14;
      if (!or_ && !ve) continue;
      bool acceso = false;
      for (const auto& [q, d] : BRACCI) if ((d.first ? or_ && i * d.first > 5 : ve && j * d.second > 5)) acceso = giu(q);
      double l = m.scuro + 2.2 - (i + j) * 0.07 + (std::hypot(i, j) < 6 ? -1.2 : 0);
      if ((or_ && (j == -7)) || (ve && i == -7)) l += 2;
      t.pixel(x0 + i, y0 + j, tono(acceso ? ARANCIO : GRIGIO, static_cast<float>(acceso ? l + 4 : l), i, j));
    }
    for (const auto& [q, d] : BRACCI) if (lampo(q)) t.anello(x0 + d.first * 14, y0 + d.second * 14, 8, 11, tinta(ARANCIO, 14));
  }
  // i quattro tasti
  static constexpr std::pair<Fonte, std::pair<int, int>> QUATTRO[] = {{Fonte::sud, {0, 1}}, {Fonte::est, {1, 0}}, {Fonte::ovest, {-1, 0}}, {Fonte::nord, {0, -1}}};
  for (const auto& [q, d] : QUATTRO) {
    const double x = cx + m.bx + d.first * m.passo, y = cy + m.by + d.second * m.passo;
    bottone(t, x, y, 11.5, GRIGIO, k == Famiglia::nintendo ? 3.4 : 2.6, giu(q), lampo(q));
    std::uint8_t col = tinta(GRIGIO, 15);
    if (k == Famiglia::xbox || k == Famiglia::logitech) col = q == Fonte::sud ? tinta(VERDE, 13) : q == Fonte::est ? tinta(ROSSO, 12) : q == Fonte::ovest ? tinta(CIELO, 12) : tinta(ARANCIO, 14);
    if (k == Famiglia::playstation) { simbolo(t, q, x, y, giu(q) ? tinta(GRIGIO, 15) : q == Fonte::sud ? tinta(CIELO, 12) : q == Fonte::est ? tinta(ROSSO, 12) : q == Fonte::ovest ? tinta(ROSA, 12) : tinta(VERDE, 12)); continue; }
    const std::string l = scritta(q, k);
    const auto in = f.medio.ingombro(l);
    f.medio.disegna(t, static_cast<int>(x) - in.dx - in.w / 2, static_cast<int>(y) - in.dy - in.h / 2 + (giu(q) ? 1 : 0), l, giu(q) ? tinta(GRIGIO, 15) : col);
  }
  leva(t, cx + m.lsx, cy + m.lsy, s.di(Fonte::lx_piu) - s.di(Fonte::lx_meno), s.di(Fonte::ly_piu) - s.di(Fonte::ly_meno), giu(Fonte::ls), lampo(Fonte::ls) || lampo(Fonte::lx_meno) || lampo(Fonte::lx_piu) || lampo(Fonte::ly_meno) || lampo(Fonte::ly_piu), k == Famiglia::muta, tempo);
  leva(t, cx + m.rsx, cy + m.rsy, s.di(Fonte::rx_piu) - s.di(Fonte::rx_meno), s.di(Fonte::ry_piu) - s.di(Fonte::ry_meno), giu(Fonte::rs), lampo(Fonte::rs) || lampo(Fonte::rx_meno) || lampo(Fonte::rx_piu) || lampo(Fonte::ry_meno) || lampo(Fonte::ry_piu), k == Famiglia::muta, tempo);
  // i tasti di servizio e i segni di ogni marca
  const auto piccolo = [&](Fonte q, double x, double y, double r, const char* segno) {
    bottone(t, cx + x, cy + y, r, GRIGIO, m.scuro + 1.6, giu(q), lampo(q));
    if (segno[0] == '-' || segno[0] == '+') { t.rettangolo(cx + static_cast<int>(x) - 3, cy + static_cast<int>(y) - 1, 7, 2, tinta(GRIGIO, 13)); if (segno[0] == '+') t.rettangolo(cx + static_cast<int>(x) - 1, cy + static_cast<int>(y) - 3, 2, 7, tinta(GRIGIO, 13)); }
    if (segno[0] == '=') for (int i = -1; i <= 1; ++i) t.rettangolo(cx + static_cast<int>(x) - 3, cy + static_cast<int>(y) + i * 3 - 1, 7, 1, tinta(GRIGIO, 13));
    if (segno[0] == 'o') { t.cornice(cx + static_cast<int>(x) - 3, cy + static_cast<int>(y) - 2, 6, 5, tinta(GRIGIO, 13)); }
  };
  switch (k) {
    case Famiglia::muta: {
      piccolo(Fonte::back, -58, -52, 6.5, "-"); piccolo(Fonte::start, 58, -52, 6.5, "+"); piccolo(Fonte::extra, 32, -30, 6.5, "o");
      bottone(t, cx - 32, cy - 30, 6.5, GRIGIO, 4.6, false, false); f.piccolo.disegna(t, cx - 32, cy - 34, "T", tinta(GRIGIO, 12), Allinea::centro);
      bottone(t, cx, cy - 8, 9, GRIGIO, 5, giu(Fonte::home), lampo(Fonte::home)); t.linea(cx - 4, cy - 8, cx, cy - 12, tinta(GRIGIO, 14)); t.linea(cx, cy - 12, cx + 4, cy - 8, tinta(GRIGIO, 14)); t.cornice(cx - 3, cy - 8, 7, 5, tinta(GRIGIO, 14));
      f.medio.disegna(t, cx - 1, cy - 64, "GXT", tinta(GRIGIO, 9), Allinea::centro);
      for (int i = 0; i < 4; ++i) t.rettangolo(cx - 20 + i * 11, cy + 14, 7, 3, i == 2 ? tinta(ROSSO, 12) : tinta(GRIGIO, 9));
      break;
    }
    case Famiglia::playstation:
      piccolo(Fonte::back, -72, -56, 5, ""); piccolo(Fonte::start, 72, -56, 5, "="); bottone(t, cx, cy + 6, 8, GRIGIO, 4, giu(Fonte::home), lampo(Fonte::home)); f.piccolo.disegna(t, cx, cy + 2, "PS", tinta(GRIGIO, 13), Allinea::centro);
      if (giu(Fonte::touch) || lampo(Fonte::touch)) t.cornice(cx - 58, cy - 74, 116, 60, tinta(ARANCIO, 13));
      for (int i = 0; i < 3; ++i) t.rettangolo(cx - 14 + i * 12, cy - 78, 4, 2, tinta(CIELO, 11));
      break;
    case Famiglia::nintendo:
      piccolo(Fonte::back, -46, -52, 6, "-"); piccolo(Fonte::start, 46, -52, 6, "+"); piccolo(Fonte::extra, -24, -28, 5.5, "o"); piccolo(Fonte::home, 24, -28, 6.5, "o");
      for (int i = 0; i < 4; ++i) t.rettangolo(cx - 14 + i * 8, cy + 48, 4, 2, i == 0 ? tinta(VERDE, 13) : tinta(GRIGIO, 6));
      break;
    default:
      piccolo(Fonte::back, -34, -36, 6.5, "o"); piccolo(Fonte::start, 34, -36, 6.5, "="); piccolo(Fonte::extra, 0, -12, 5, "");
      bottone(t, cx, cy - 58, 12, GRIGIO, k == Famiglia::xbox ? 11 : 6, giu(Fonte::home), lampo(Fonte::home));
      if (k == Famiglia::xbox) { t.linea(cx - 6, cy - 64, cx + 5, cy - 53, tinta(GRIGIO, 4), 2); t.linea(cx + 5, cy - 64, cx - 6, cy - 53, tinta(GRIGIO, 4), 2); }
      break;
  }
}
