#include "grafica/plastico.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <thread>

using namespace nucleo;

namespace grafica {
namespace {
constexpr float VUOTA = -1e9f;
const Vec3 LAMPADA = normale(Vec3{-0.50, 0.78, 0.38});        // come sulle carte: la luce viene da nord-ovest
constexpr float AMB = 0.60f, DIR = 0.50f;

void in_parallelo(int quanti, const std::function<void(int)>& f) {
  std::vector<std::jthread> t;
  for (int i = 1; i < quanti; ++i) t.emplace_back([&f, i] { f(i); });
  f(0);
}
}  // namespace

void Lastrina::misura(int ww, int hh) {
  w = ww; h = hh;
  const auto n = static_cast<size_t>(w) * static_cast<size_t>(h);
  c.assign(n, 0xffff); q.assign(n, VUOTA); l.assign(n, 1);
}

Sguardo Sguardo::di(double giro, double alto, double k) {
  // giro: da che parte sta l'occhio (0 a sud, in senso antiorario visto dall'alto); alto: quanto sopra l'orizzonte
  const double s = std::sin(giro), c = std::cos(giro), sa = std::sin(alto), ca = std::cos(alto);
  return {{c, 0, s}, {-s * sa, ca, c * sa}, {s * ca, sa, -c * ca}, k, 0, 0};
}

Plastico::Plastico(int scenario) : tav_(Tavolozza::crea(scenario, "#c0201c")), trame_(Trame::crea(scenario)) {}

void Plastico::stendi(const Maglia& m, const Sguardo& s, Lastrina& o, int da, int a, const std::vector<Vec3>& v) const {
  const float imp = static_cast<float>(1 / s.k);
  for (const auto& t : m.triangoli) {
    const Vec3 &A = v[t.a], &B = v[t.b], &D = v[t.c];
    const double ymin = std::min({A.y, B.y, D.y}), ymax = std::max({A.y, B.y, D.y});
    const int y0 = std::max(da, static_cast<int>(std::ceil(ymin - 0.5))), y1 = std::min(a - 1, static_cast<int>(std::floor(ymax - 0.5)));
    if (y0 > y1) continue;
    const double xmin = std::min({A.x, B.x, D.x}), xmax = std::max({A.x, B.x, D.x});
    const int x0 = std::max(0, static_cast<int>(std::ceil(xmin - 0.5))), x1 = std::min(o.w - 1, static_cast<int>(std::floor(xmax - 0.5)));
    if (x0 > x1) continue;
    const double area = (B.x - A.x) * (D.y - A.y) - (B.y - A.y) * (D.x - A.x);
    if (std::fabs(area) < 1e-9) continue;
    const Vertice &va = m.vertici[t.a], &vb = m.vertici[t.b], &vc = m.vertici[t.c];
    Vec3 n = normale(Vec3{va.nx + vb.nx + vc.nx, va.ny + vb.ny + vc.ny, va.nz + vb.nz + vc.nz});
    {                                              // la faccia buona è dalla parte delle normali
      const Vec3 p0{va.x, va.y, va.z}, p1{vb.x, vb.y, vb.z}, p2{vc.x, vc.y, vc.z};
      Vec3 g = cross(p1 - p0, p2 - p0);
      if (dot(g, n) < 0) g = -g;
      if (dot(g, s.v) < 0) { if (!t.doppio) continue; n = -n; }
    }
    const float luce = static_cast<float>(std::max(0.0, dot(n, LAMPADA)));
    const Trama& tr = trame_.di(t.mat);
    const bool righe = t.strada > 0 && (t.mat == Mat::asfalto || t.mat == Mat::terra || t.mat == Mat::ghiaccio);
    const float mezza = static_cast<float>(t.strada) * 0.25f;
    const double inv = 1 / area;
    const double wbx = (D.y - A.y) * inv, wby = -(D.x - A.x) * inv, wcx = -(B.y - A.y) * inv, wcy = (B.x - A.x) * inv;
    for (int y = y0; y <= y1; ++y) {
      const double dy = y + 0.5 - A.y;
      const size_t r = static_cast<size_t>(y) * static_cast<size_t>(o.w);
      for (int x = x0; x <= x1; ++x) {
        const double dx = x + 0.5 - A.x, wb = dx * wbx + dy * wby, wc = dx * wcx + dy * wcy;
        if (wb < -1e-6 || wc < -1e-6 || wb + wc > 1.000001) continue;
        const float z = static_cast<float>(A.z + (B.z - A.z) * wb + (D.z - A.z) * wc);
        const size_t i = r + static_cast<size_t>(x);
        if (z <= o.q[i]) continue;
        const float fb = static_cast<float>(wb), fc = static_cast<float>(wc);
        const float u = va.u + (vb.u - va.u) * fb + (vc.u - va.u) * fc, vv = va.v + (vb.v - va.v) * fb + (vc.v - va.v) * fc;
        std::uint16_t c = tr.leggi(u, vv, imp);
        if (righe) {
          const float au = std::fabs(u);
          const float peso = std::min(1.0f, 0.55f / std::max(0.3f, imp));
          if (std::fabs(au - (mezza - 0.42f)) < 0.09f + imp * 0.5f) c = static_cast<std::uint16_t>(GRIGIO << 8 | static_cast<int>(std::min(15.0f, 6.0f + 7.5f * peso) * 16));
          else if (t.mat == Mat::asfalto && au < 0.08f + imp * 0.5f && vv - std::floor(vv / 12) * 12 < 6) c = static_cast<std::uint16_t>(GRIGIO << 8 | static_cast<int>(std::min(15.0f, 5.5f + 7.0f * peso) * 16));
        }
        o.c[i] = c; o.q[i] = z; o.l[i] = luce;
      }
    }
  }
}

void Plastico::piante(const Pista& p, const Sguardo& s, Lastrina& o) const {
  for (const auto& g : p.sagome) {
    if (g.cosa == Arredo::cartello_sx || g.cosa == Arredo::cartello_dx) continue;
    const bool palma = g.cosa == Arredo::palma, cactus = g.cosa == Arredo::cactus;
    const double r = g.largo * (cactus ? 0.34 : 0.46), ry = cactus ? g.alto * 0.5 : palma ? g.alto * 0.16 : g.alto * 0.40;
    const Vec3 c = g.base + Vec3{0, cactus ? ry : palma ? g.alto - ry : g.alto - ry, 0};
    const auto disegna = [&](const Vec3& cc, double rx, double rr, Rampa ra, float chiaro, int modo) {
      const double px = s.cx + dot(cc, s.d) * s.k, py = s.cy - dot(cc, s.a) * s.k, pz = dot(cc, s.v);
      const double vert = std::sqrt(rr * rr * s.a.y * s.a.y + rx * rx * (1 - s.a.y * s.a.y));
      const int R = static_cast<int>(rx * s.k) + 2, V = static_cast<int>(vert * s.k) + 2;
      for (int y = static_cast<int>(py) - V; y <= static_cast<int>(py) + V; ++y) for (int x = static_cast<int>(px) - R; x <= static_cast<int>(px) + R; ++x) {
        if (x < 0 || y < 0 || x >= o.w || y >= o.h) continue;
        // punto dell'ellissoide sotto il pixel: si risolve lungo lo sguardo
        const double ax = (x + 0.5 - px) / s.k, ay = -(y + 0.5 - py) / s.k;
        const Vec3 b = s.d * ax + s.a * ay;
        const auto sc = [&](const Vec3& q) { return Vec3{q.x / rx, q.y / rr, q.z / rx}; };
        const Vec3 bb = sc(b), vv = sc(s.v);
        const double A = dot(vv, vv), B = dot(bb, vv), D = B * B - A * (dot(bb, bb) - 1);
        if (D < 0) continue;
        const double h = (-B + std::sqrt(D)) / A;
        const Vec3 q = b + s.v * h, n = normale(Vec3{q.x / (rx * rx), q.y / (rr * rr), q.z / (rx * rx)});
        if (modo == 1) { const double ang = std::atan2(q.z, q.x) * 3.5 + g.seme % 7, rag = std::hypot(q.x, q.z) / rx; if (std::fabs(std::sin(ang)) < rag * 0.62) continue; }      // le foglie della palma
        const size_t i = static_cast<size_t>(y) * static_cast<size_t>(o.w) + static_cast<size_t>(x);
        const float z = static_cast<float>(pz + h);
        if (z <= o.q[i]) continue;
        const float ruvido = (a_caso(static_cast<int>(std::floor(q.x * 1.6 + cc.x)), static_cast<int>(std::floor(q.z * 1.6 + q.y + cc.z)), 77) - 0.5f) * 3.2f;
        o.c[i] = static_cast<std::uint16_t>(ra << 8 | static_cast<int>(std::clamp(chiaro + ruvido, 0.0f, 15.9f) * 16)); o.q[i] = z; o.l[i] = static_cast<float>(std::max(0.0, dot(n, LAMPADA)));
      }
    };
    if (!cactus) disegna(g.base + Vec3{0, g.alto * 0.4, 0}, std::max(0.35, g.largo * 0.05), g.alto * 0.42, LEGNO, 6, 0);
    disegna(c, r, ry, CHIOMA, cactus ? 7.5f : 8.0f, palma ? 1 : 0);
  }
}

Lastrina Plastico::dipingi(const Pista& p, const Sguardo& s0, int w, int h) const {
  Sguardo s = s0; s.k *= 2; s.cx *= 2; s.cy *= 2;
  Lastrina g, o;
  g.misura(w * 2, h * 2); o.misura(w, h);
  std::vector<Vec3> v(p.maglia.vertici.size());
  for (size_t i = 0; i < v.size(); ++i) { const auto& q = p.maglia.vertici[i]; const Vec3 r{q.x, q.y, q.z}; v[i] = {s.cx + dot(r, s.d) * s.k, s.cy - dot(r, s.a) * s.k, dot(r, s.v)}; }
  stendi(p.maglia, s, g, 0, g.h, v);
  piante(p, s, g);
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {        // quattro in uno: vince la rampa più presente, i toni si mediano
    size_t id[4]; int pieni = 0, meglio = 0; size_t scelto = 0;
    for (int k = 0; k < 4; ++k) { const size_t i = static_cast<size_t>(y * 2 + (k >> 1)) * static_cast<size_t>(g.w) + static_cast<size_t>(x * 2 + (k & 1)); if (g.c[i] != 0xffff) id[pieni++] = i; }
    if (pieni < 2) continue;
    for (int a = 0; a < pieni; ++a) { int n = 0; for (int b = 0; b < pieni; ++b) n += (g.c[id[a]] >> 8) == (g.c[id[b]] >> 8) && std::fabs(g.q[id[a]] - g.q[id[b]]) < 4; if (n > meglio || (n == meglio && g.q[id[a]] > g.q[scelto] + 1)) { meglio = n; scelto = id[a]; } }
    float li = 0, lu = 0, qu = VUOTA; int n = 0;
    for (int a = 0; a < pieni; ++a) if ((g.c[id[a]] >> 8) == (g.c[scelto] >> 8) && std::fabs(g.q[id[a]] - g.q[scelto]) < 4) { li += static_cast<float>(g.c[id[a]] & 255); lu += g.l[id[a]]; qu = std::max(qu, g.q[id[a]]); ++n; }
    const size_t i = static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
    o.c[i] = static_cast<std::uint16_t>((g.c[scelto] & 0xff00) | static_cast<int>(li / static_cast<float>(n))); o.l[i] = lu / static_cast<float>(n); o.q[i] = qu;
  }
  return o;
}

const Lastrina& Plastico::timbro(std::uint8_t c, int terreno, int px) {
  if (terreno < 7 || terreno > 10) terreno = 0;
  const auto k = std::tuple{static_cast<int>(c), terreno, px};
  if (const auto i = timbri_.find(k); i != timbri_.end()) return i->second;
  const int f = Pista::ingombro(c), w = f & 2 ? 2 : 1, h = f & 1 ? 2 : 1;
  Sguardo s{{1, 0, 0}, {0, 0, 1}, {0, 1, 0}, px / CELLA, w * px / 2.0, h * px / 2.0};
  if (c >= 0x97 && c <= 0xB2) s.k *= px <= 16 ? 2.3 : px <= 32 ? 1.6 : 1.0;           // case e alberi, in pianta, si disegnano più grandi del vero: altrimenti sparirebbero
  return timbri_[k] = dipingi(Pista::pezzo(c, terreno), s, w * px, h * px);
}

const Plastico::Zolla& Plastico::zolla(int t, int px) {
  const auto k = std::pair{t, px};
  if (const auto i = zolle_.find(k); i != zolle_.end()) return i->second;
  Zolla z;
  for (int j = 0; j < px; ++j) for (int i = 0; i < px; ++i) {            // j verso nord
    const double x = (i + 0.5) / px, y = (j + 0.5) / px;
    Vec3 n;
    z.h.push_back(static_cast<float>(quota_terreno(t, x, y, &n)));
    z.l.push_back(static_cast<float>(std::max(0.0, dot(normale(Vec3{n.x * 3.4, n.y, n.z * 3.4}), LAMPADA)) * 1.25 - 0.19));        // rilievo calcato, come sulle carte: dall'alto le pendenze vere non si vedrebbero
    z.acqua.push_back(t == 1 || (t == 2 && x + y < 1) || (t == 3 && x > y) || (t == 4 && x + y > 1) || (t == 5 && y > x));
  }
  return zolle_[k] = std::move(z);
}

void Plastico::pianta(Tela& t, const Bozza& b, const Finestra& f, bool griglia) {
  const std::uint32_t firma = b.firma();
  if (firma != firma_ || fw_ != f.w || fh_ != f.h || fpx_ != f.px || fsx_ != f.sx || fsz_ != f.sz || fg_ != griglia || fatta_.empty()) {
    firma_ = firma; fw_ = f.w; fh_ = f.h; fpx_ = f.px; fsx_ = f.sx; fsz_ = f.sz; fg_ = griglia;
    const int px = f.px, W = f.w, H = f.h, tutto = px * LATO;
    const float mpp = static_cast<float>(CELLA / px);
    Lastrina o; o.misura(W, H);
    const auto n_di = [&](int x, int y) { return static_cast<size_t>(y) * static_cast<size_t>(W) + static_cast<size_t>(x); };
    // il suolo; y della tela verso sud
    std::array<const Zolla*, 19> zolle{};
    for (int k = 0; k < 19; ++k) zolle[static_cast<size_t>(k)] = &zolla(k, px);
    if (macchie_.empty()) for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) macchie_.push_back((rumore(static_cast<float>(x) / 8, static_cast<float>(y) / 8, 32, 5) - 0.5f) * 25.6f);
    const Trama &erba = trame_.di(Mat::erba), &onda = trame_.di(Mat::acqua);
    for (int y = 0; y < H; ++y) {
      const int wz = f.sz + H - 1 - y;
      if (wz < 0 || wz >= tutto) continue;
      for (int x = 0; x < W; ++x) {
        const int wx = f.sx + x;
        if (wx < 0 || wx >= tutto) continue;
        const Zolla& z = *zolle[static_cast<size_t>(std::min(18, b.terreno(wx / px, wz / px)))];
        const auto k = static_cast<size_t>((wz % px) * px + wx % px);
        const float mx = (static_cast<float>(wx) + 0.5f) * mpp, mz = (static_cast<float>(wz) + 0.5f) * mpp;
        const size_t i = n_di(x, y);
        const std::uint16_t q = (z.acqua[k] ? onda : erba).leggi(mx, mz, mpp * 0.5f);
        const float macchia = z.acqua[k] ? 0.0f : macchie_[(static_cast<size_t>(mz * 0.17f) & 255) * 256 + (static_cast<size_t>(mx * 0.17f) & 255)];
        o.c[i] = static_cast<std::uint16_t>((q & 0xff00) | static_cast<int>(std::clamp(static_cast<float>(q & 255) + macchia, 0.0f, 255.0f)));
        o.q[i] = z.acqua[k] ? -0.6f : z.h[k]; o.l[i] = z.l[k];
      }
    }
    std::array<bool, LATO * LATO> alte{};
    for (int cz = 0; cz < LATO; ++cz) for (int cx = 0; cx < LATO; ++cx) {
      const auto c = b.cella(cx, cz);
      if (b.terreno(cx, cz) >= 6) alte[static_cast<size_t>(cz * LATO + cx)] = true;
      if (c == 0 || c >= 0xB6 || posa_di(c).mattone < 0) continue;
      const int te = b.terreno(cx, cz), ing = Pista::ingombro(c);
      const int x0 = cx * px - f.sx, y0 = H - 1 - ((cz + 1) * px - 1 - f.sz);
      if (x0 >= W || y0 >= H || x0 + px * 2 <= 0 || y0 + px * 2 <= 0) continue;
      const Lastrina& s = timbro(c, te, px);
      const float base = te == 6 ? static_cast<float>(PIANO) : 0;
      const bool folto = c >= 0x97 && c <= 0x99;             // boschi e palmeti: girati ogni volta in un altro modo
      const unsigned caso = static_cast<unsigned>(cx * 7 + cz * 13 + cx * cz) & 3;
      for (int k = 0; k < 4; ++k) { const int ax = cx + (k & 1), az = cz - (k >> 1); if (Pista::dentro(ax, az) && ((k & 1) == 0 || (ing & 2)) && ((k >> 1) == 0 || (ing & 1))) alte[static_cast<size_t>(az * LATO + ax)] = true; }
      for (int y = 0; y < s.h; ++y) {
        const int ty = y0 + y;
        if (ty < 0 || ty >= H) continue;
        for (int x = 0; x < s.w; ++x) {
          const int tx = x0 + x;
          if (tx < 0 || tx >= W) continue;
          const size_t k = static_cast<size_t>(folto && (caso & 2) ? s.h - 1 - y : y) * static_cast<size_t>(s.w) + static_cast<size_t>(folto && (caso & 1) ? s.w - 1 - x : x);
          if (s.c[k] == 0xffff) continue;
          const size_t i = n_di(tx, ty);
          if (s.q[k] + base < o.q[i] - 1.5f) continue;
          o.c[i] = s.c[k]; o.q[i] = s.q[k] + base; o.l[i] = s.l[k];
        }
      }
    }
    fatta_.assign(static_cast<size_t>(W) * static_cast<size_t>(H), tinta(GRIGIO, 1));
    const float salita = mpp * 1.41421f * static_cast<float>(LAMPADA.y / std::hypot(LAMPADA.x, LAMPADA.z));
    const int lunghi = std::min(48, static_cast<int>(46.0f / salita) + 1);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const size_t i = n_di(x, y);
      if (o.c[i] == 0xffff) continue;
      const int wx = f.sx + x, wz = f.sz + H - 1 - y, cx = wx / px, cz = wz / px;
      const float q = o.q[i];
      bool ombra = false, vicino = false;
      for (int k = 0; k < 4 && !vicino; ++k) { const int ax = cx - (k & 1), az = cz + (k >> 1); vicino = Pista::dentro(ax, az) && alte[static_cast<size_t>(az * LATO + ax)]; }
      if (vicino) for (int s = 1; s <= lunghi; ++s) { if (x - s < 0 || y - s < 0) break; if (o.q[i - static_cast<size_t>(s) * static_cast<size_t>(W + 1)] > q + 0.6f + salita * static_cast<float>(s)) { ombra = true; break; } }
      float li = static_cast<float>(o.c[i] & 255) / 16 * (AMB + (ombra ? 0.0f : DIR * o.l[i])) + std::max(0.0f, q) * ((o.c[i] >> 8) == erba.mip[0][0] >> 8 || (o.c[i] >> 8) == PRATO || (o.c[i] >> 8) == SUOLO ? 0.10f : 0.035f);
      if (vicino && x + 1 < W && y + 1 < H && (q - o.q[i + 1] > 5 || q - o.q[i + static_cast<size_t>(W)] > 5)) li -= 2.2f;           // il ciglio di ciò che sta in alto
      if (griglia && (wx % px == 0 || wz % px == 0) && (o.c[i] >> 8) != GRIGIO) li -= px >= 32 ? 0.9f : 0.6f;
      fatta_[i] = tono(static_cast<std::uint8_t>(o.c[i] >> 8), li, x, y);
    }
  }
  for (int y = 0; y < f.h; ++y) if (f.y + y >= 0 && f.y + y < ALTO) std::copy_n(fatta_.begin() + static_cast<long>(y) * f.w, f.w, t.riga(f.y + y) + f.x);
}

void Plastico::fantasma(Tela& t, std::uint8_t c, int terreno, double base, const Finestra& f, int cx, int cz, bool buono) {
  if (!c || posa_di(c).mattone < 0) return;
  const Lastrina& s = timbro(c, terreno, f.px);
  const int x0 = f.x + cx * f.px - f.sx, y0 = f.y + f.h - 1 - ((cz + 1) * f.px - 1 - f.sz);
  for (int y = 0; y < s.h; ++y) for (int x = 0; x < s.w; ++x) {
    const int tx = x0 + x, ty = y0 + y;
    if (tx < f.x || ty < f.y || tx >= f.x + f.w || ty >= f.y + f.h) continue;
    const size_t i = static_cast<size_t>(y) * static_cast<size_t>(s.w) + static_cast<size_t>(x);
    if (s.c[i] == 0xffff) continue;
    const float li = static_cast<float>(s.c[i] & 255) / 16 * (AMB + DIR * s.l[i]) + (s.q[i] + static_cast<float>(base)) * 0.02f;
    if (!buono) { if ((x + y) & 1) t.pixel(tx, ty, tono(ROSSO, 4 + li * 0.5f, tx, ty)); }
    else t.pixel(tx, ty, tono(static_cast<std::uint8_t>(s.c[i] >> 8), li + 1.6f, tx, ty));
  }
}

Lastrina Plastico::quadro(std::uint8_t c, int w, int h, double giro, double alto) const {
  Pista p = Pista::pezzo(c, 0);
  const int f = Pista::ingombro(c);
  const double q0 = c >= 0x97 && c <= 0xB2 ? 0.29 : 0.5, sx = (f & 2 ? 1.0 : q0) * CELLA, sz = (f & 1 ? 1.0 : q0) * CELLA;          // il paesaggio su una zolla più piccola: si vede meglio
  const Mat sopra = posa_di(c).mattone >= 0 && c >= 0xAB && c <= 0xAE ? Mat::acqua : Mat::erba;
  const auto lato = [&](Vec3 a, Vec3 b, Vec3 n) { auto& m = p.maglia; const auto i = m.vertice(a, n, 0, 0), j = m.vertice(b, n, 20, 0), k = m.vertice(b - Vec3{0, 5, 0}, n, 20, 5), l = m.vertice(a - Vec3{0, 5, 0}, n, 0, 5); m.triangolo(i, j, k, Mat::tronco, false, true); m.triangolo(i, k, l, Mat::tronco, false, true); };
  const double y = -0.12;
  { auto& m = p.maglia; const Vec3 Y{0, 1, 0}; const auto i = m.vertice({-sx, y, -sz}, Y, -sx, -sz), j = m.vertice({sx, y, -sz}, Y, sx, -sz), k = m.vertice({sx, y, sz}, Y, sx, sz), l = m.vertice({-sx, y, sz}, Y, -sx, sz); m.triangolo(i, j, k, sopra); m.triangolo(i, k, l, sopra); }
  lato({-sx, y, -sz}, {sx, y, -sz}, {0, 0, -1}); lato({sx, y, -sz}, {sx, y, sz}, {1, 0, 0}); lato({sx, y, sz}, {-sx, y, sz}, {0, 0, 1}); lato({-sx, y, sz}, {-sx, y, -sz}, {-1, 0, 0});
  Sguardo s = Sguardo::di(giro, alto, 1);
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
  for (const auto& v : p.maglia.vertici) { const Vec3 q{v.x, v.y, v.z}; const double a = dot(q, s.d), b = dot(q, s.a); x0 = std::min(x0, a); x1 = std::max(x1, a); y0 = std::min(y0, b); y1 = std::max(y1, b); }
  for (const auto& g : p.sagome) y1 = std::max(y1, dot(g.base + Vec3{0, g.alto, 0}, s.a));
  s.k = std::min((w - 2) / (x1 - x0), (h - 2) / (y1 - y0));
  s.cx = w / 2.0 - (x0 + x1) / 2 * s.k; s.cy = h / 2.0 + (y0 + y1) / 2 * s.k;
  return dipingi(p, s, w, h);
}
void Plastico::posa(Tela& t, const Lastrina& o, int x0, int y0) const {
  for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) {
    const size_t i = static_cast<size_t>(y) * static_cast<size_t>(o.w) + static_cast<size_t>(x);
    if (o.c[i] == 0xffff) continue;
    const bool ciglio = (x + 1 < o.w && o.c[i + 1] != 0xffff && o.q[i] - o.q[i + 1] > 9) || (x > 0 && o.c[i - 1] != 0xffff && o.q[i] - o.q[i - 1] > 9);
    t.pixel(x0 + x, y0 + y, tono(static_cast<std::uint8_t>(o.c[i] >> 8), static_cast<float>(o.c[i] & 255) / 16 * (AMB + DIR * o.l[i]) - (ciglio ? 1.5f : 0.0f) + 0.4f, x0 + x, y0 + y));
  }
}
void Plastico::icona(Tela& t, std::uint8_t c, int x, int y, int w, int h) {
  if (posa_di(c).mattone < 0) return;
  const auto k = std::tuple{static_cast<int>(c), w, h};
  auto i = icone_.find(k);
  if (i == icone_.end()) i = icone_.emplace(k, quadro(c, w, h, 0.62, 0.68)).first;
  posa(t, i->second, x, y);
}
void Plastico::mini(Tela& t, const Ritaglio& r, int x, int y, int w, int h) {
  int px = 32;
  while (px > 2 && (r.w * px > w || r.h * px > h)) px /= 2;
  const int x0 = x + (w - r.w * px) / 2, y0 = y + (h - r.h * px) / 2;
  if (!r.terreno.empty()) for (int j = 0; j < r.h; ++j) for (int i = 0; i < r.w; ++i) {
    const Zolla& z = zolla(r.terreno[static_cast<size_t>(j * r.w + i)], px);
    for (int b = 0; b < px; ++b) for (int a = 0; a < px; ++a) { const auto k = static_cast<size_t>(b * px + a); t.pixel(x0 + i * px + a, y0 + (r.h - j) * px - 1 - b, tono(z.acqua[k] ? ACQUA : PRATO, 2.5f + z.l[k] * 4 + z.h[k] * 0.1f, a, b)); }
  }
  for (const auto& v : r.pezzi) {
    const Lastrina& s = timbro(v.codice, 0, px);
    for (int b = 0; b < s.h; ++b) for (int a = 0; a < s.w; ++a) { const size_t k = static_cast<size_t>(b) * static_cast<size_t>(s.w) + static_cast<size_t>(a); if (s.c[k] != 0xffff) t.pixel(x0 + v.x * px + a, y0 + (r.h - 1 - v.z) * px + b, tono(static_cast<std::uint8_t>(s.c[k] >> 8), static_cast<float>(s.c[k] & 255) / 16 * (AMB + DIR * s.l[k]) + 1.5f + s.q[k] * 0.03f, a, b)); }
  }
}
void Plastico::girevole(Tela& t, std::uint8_t c, int x, int y, int w, int h, double giro, double alto) { if (posa_di(c).mattone >= 0) posa(t, quadro(c, w, h, giro, alto), x, y); }

// ---- il modellino --------------------------------------------------------------------------------------------------
Vec3 Plastico::punto_a_terra(int x, int y, int w, int h, double giro, double alto, double zoom, const Vec3& centro) {
  const Sguardo s = Sguardo::di(giro, alto, w / (LATO * CELLA * 1.42) * zoom);
  const Vec3 b = s.d * ((x + 0.5 - w / 2.0) / s.k) + s.a * ((h / 2.0 - y - 0.5) / s.k);
  return centro + b - s.v * (b.y / s.v.y);
}
void Plastico::modellino(Tela& t, const Pista& p, unsigned quale, int x0, int y0, int w, int h, double giro, double alto, double zoom, const Vec3& centro) {
  constexpr double L = LATO * CELLA;
  std::vector<Vec3> v(p.maglia.vertici.size());
  const auto porta = [&](const Sguardo& s) {
    in_parallelo(4, [&](int k) { for (size_t i = v.size() * static_cast<size_t>(k) / 4; i < v.size() * static_cast<size_t>(k + 1) / 4; ++i) { const auto& q = p.maglia.vertici[i]; const Vec3 r{q.x, q.y, q.z}; v[i] = {s.cx + dot(r, s.d) * s.k, s.cy - dot(r, s.a) * s.k, dot(r, s.v)}; } });
  };
  if (quale != quale_ || quote_.empty()) {        // le quote dall'alto servono alle ombre: una volta per pista
    quale_ = quale;
    Lastrina o; o.misura(LQ, LQ);
    const Sguardo s{{1, 0, 0}, {0, 0, 1}, {0, 1, 0}, PX / CELLA, 0, static_cast<double>(LQ)};
    porta(s);
    in_parallelo(4, [&](int k) { stendi(p.maglia, s, o, LQ * k / 4, LQ * (k + 1) / 4, v); });
    quote_ = std::move(o.q);
  }
  Sguardo s = Sguardo::di(giro, alto, w / (L * 1.42) * zoom);
  s.cx = w / 2.0 - dot(centro, s.d) * s.k; s.cy = h / 2.0 + dot(centro, s.a) * s.k;
  // il piano del tavolo
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) t.pixel(x0 + x, y0 + y, tono(GRIGIO, 2.2f - 1.2f * static_cast<float>(y) / static_cast<float>(h) + (a_caso(x, y, 3) - 0.5f) * 0.5f, x, y));
  Lastrina o; o.misura(w, h);
  porta(s);
  in_parallelo(6, [&](int k) { stendi(p.maglia, s, o, h * k / 6, h * (k + 1) / 6, v); });
  piante(p, s, o);
  {                                                // la base di legno, tagliata lungo i bordi della mappa
    Maglia m;
    const auto lato = [&](Vec3 a, Vec3 b, Vec3 n) {
      for (int k = 0; k < LATO; ++k) {
        const Vec3 q0 = a + (b - a) * (static_cast<double>(k) / LATO), q1 = a + (b - a) * (static_cast<double>(k + 1) / LATO);
        const int cx = std::clamp(static_cast<int>((q0.x + q1.x) / 2 / CELLA), 0, LATO - 1), cz = std::clamp(static_cast<int>((q0.z + q1.z) / 2 / CELLA), 0, LATO - 1), te = p.terreno(cx, cz);
        const auto alt = [&](const Vec3& q) { return quota_terreno(te, std::clamp(q.x / CELLA - cx, 0.0, 1.0), std::clamp(q.z / CELLA - cz, 0.0, 1.0)); };
        for (int e = 0; e < 4; ++e) {
          const Vec3 r0 = q0 + (q1 - q0) * (e / 4.0), r1 = q0 + (q1 - q0) * ((e + 1) / 4.0);
          const double lu = k * CELLA + e * CELLA / 4;
          const auto i = m.vertice(r0 + Vec3{0, alt(r0), 0}, n, lu, 0), j = m.vertice(r1 + Vec3{0, alt(r1), 0}, n, lu + CELLA / 4, 0), c = m.vertice(r1 - Vec3{0, 34, 0}, n, lu + CELLA / 4, 34), d = m.vertice(r0 - Vec3{0, 34, 0}, n, lu, 34);
          m.triangolo(i, j, c, Mat::legno, false, true); m.triangolo(i, c, d, Mat::legno, false, true);
        }
      }
    };
    lato({0, 0, 0}, {L, 0, 0}, {0, 0, -1}); lato({L, 0, 0}, {L, 0, L}, {1, 0, 0}); lato({L, 0, L}, {0, 0, L}, {0, 0, 1}); lato({0, 0, L}, {0, 0, 0}, {-1, 0, 0});
    std::vector<Vec3> vb(m.vertici.size());
    for (size_t i = 0; i < vb.size(); ++i) { const auto& q = m.vertici[i]; const Vec3 r{q.x, q.y, q.z}; vb[i] = {s.cx + dot(r, s.d) * s.k, s.cy - dot(r, s.a) * s.k, dot(r, s.v)}; }
    stendi(m, s, o, 0, h, vb);
  }
  const double mpp = CELLA / PX, sali = mpp * 1.41421 * LAMPADA.y / std::hypot(LAMPADA.x, LAMPADA.z);
  in_parallelo(4, [&](int parte) {
    for (int y = h * parte / 4; y < h * (parte + 1) / 4; ++y) for (int x = 0; x < w; ++x) {
      const size_t i = static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
      if (o.c[i] == 0xffff) continue;
      const Vec3 q = s.d * ((x + 0.5 - s.cx) / s.k) + s.a * ((s.cy - y - 0.5) / s.k) + s.v * static_cast<double>(o.q[i]);
      const int mx = static_cast<int>(q.x / mpp), my = LQ - 1 - static_cast<int>(q.z / mpp);
      bool ombra = false;
      for (int e = 1; e <= 12 && !ombra; ++e) { const int ax = mx - e, ay = my - e; if (ax < 0 || ay < 0 || ax >= LQ || ay >= LQ) break; ombra = quote_[static_cast<size_t>(ay) * LQ + static_cast<size_t>(ax)] > q.y + 1.6 + sali * e; }
      const bool ciglio = x + 1 < w && y + 1 < h && (o.q[i] - o.q[i + 1] > 14 || o.q[i] - o.q[i + static_cast<size_t>(w)] > 14);
      const float li = static_cast<float>(o.c[i] & 255) / 16 * (AMB + (ombra ? 0.0f : DIR * o.l[i])) + static_cast<float>(std::max(0.0, q.y)) * 0.022f - (ciglio ? 1.6f : 0.0f);
      t.pixel(x0 + x, y0 + y, tono(static_cast<std::uint8_t>(o.c[i] >> 8), li, x, y));
    }
  });
}

}  // namespace grafica
