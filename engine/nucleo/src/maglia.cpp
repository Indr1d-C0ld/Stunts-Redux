#include "nucleo/maglia.hpp"

namespace nucleo {

void Maglia::quadro(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Mat m, bool solido, bool doppio) {
  const Vec3 n = normale(cross(d - a, b - a));
  const double lu = norma(b - a), lv = norma(d - a);
  const auto i = vertice(a, n, 0, 0), j = vertice(b, n, lu, 0), k = vertice(c, n, lu, lv), l = vertice(d, n, 0, lv);
  triangolo(i, j, k, m, solido, doppio);
  triangolo(i, k, l, m, solido, doppio);
}

void Maglia::scatola(const Vec3& o, double sx, double h, double sz, Mat lati, Mat sopra, bool solido) {
  const Vec3 p[4] = {{o.x - sx, o.y, o.z - sz}, {o.x + sx, o.y, o.z - sz}, {o.x + sx, o.y, o.z + sz}, {o.x - sx, o.y, o.z + sz}};
  const Vec3 su{0, h, 0};
  for (int i = 0; i < 4; ++i) {
    const Vec3 &a = p[i], &b = p[(i + 1) % 4];
    quadro(a, b, b + su, a + su, lati, solido, true);
  }
  quadro(p[0] + su, p[1] + su, p[2] + su, p[3] + su, sopra, solido, true);
}

void Maglia::indicizza(double lato_mondo) {
  lato_ = lato_mondo;
  n_ = 240;
  passo_ = lato_ / n_;
  const auto cella = [&](double v) { return static_cast<int>(limita(std::floor(v / passo_), 0, n_ - 1)); };
  std::vector<std::uint32_t> conta(static_cast<size_t>(n_) * n_ + 1, 0);
  const auto visita = [&](auto&& f) {
    for (std::uint32_t i = 0; i < triangoli.size(); ++i) {
      const auto& t = triangoli[i];
      if (!t.solido) continue;
      const Vertice &a = vertici[t.a], &b = vertici[t.b], &c = vertici[t.c];
      const int x0 = cella(std::min({a.x, b.x, c.x}) - 0.05), x1 = cella(std::max({a.x, b.x, c.x}) + 0.05);
      const int z0 = cella(std::min({a.z, b.z, c.z}) - 0.05), z1 = cella(std::max({a.z, b.z, c.z}) + 0.05);
      for (int z = z0; z <= z1; ++z)
        for (int x = x0; x <= x1; ++x) f(static_cast<size_t>(z) * n_ + x, i);
    }
  };
  visita([&](size_t c, std::uint32_t) { ++conta[c + 1]; });
  for (size_t i = 1; i < conta.size(); ++i) conta[i] += conta[i - 1];
  inizio_ = conta;
  casella_.assign(conta.back(), {});
  visita([&](size_t cl, std::uint32_t i) {
    const Vertice &a = vertici[triangoli[i].a], &b = vertici[triangoli[i].b], &c = vertici[triangoli[i].c];
    constexpr float M = 0.01f;
    casella_[conta[cl]++] = {std::min({a.x, b.x, c.x}) - M, std::min({a.y, b.y, c.y}) - M, std::min({a.z, b.z, c.z}) - M,
                             std::max({a.x, b.x, c.x}) + M, std::max({a.y, b.y, c.y}) + M, std::max({a.z, b.z, c.z}) + M, i};
  });
}

bool Maglia::raggio(const Vec3& o, const Vec3& d, double tmax, Colpo& e) const {
  const auto cella = [&](double v) { return static_cast<int>(limita(std::floor(v / passo_), 0, n_ - 1)); };
  const Vec3 f = o + d * tmax;
  const int x0 = cella(std::min(o.x, f.x)), x1 = cella(std::max(o.x, f.x));
  const int z0 = cella(std::min(o.z, f.z)), z1 = cella(std::max(o.z, f.z));
  const float rx0 = static_cast<float>(std::min(o.x, f.x)), rx1 = static_cast<float>(std::max(o.x, f.x)), ry0 = static_cast<float>(std::min(o.y, f.y)),
              ry1 = static_cast<float>(std::max(o.y, f.y)), rz0 = static_cast<float>(std::min(o.z, f.z)), rz1 = static_cast<float>(std::max(o.z, f.z));
  bool preso = false;
  double t = tmax, su = 0, sv = 0;
  std::uint32_t quale = 0;
  for (int z = z0; z <= z1; ++z)
    for (int x = x0; x <= x1; ++x) {
      const size_t c = static_cast<size_t>(z) * n_ + x;
      for (std::uint32_t k = inizio_[c]; k < inizio_[c + 1]; ++k) {
        const Scatola& w = casella_[k];
        if (rx1 < w.x0 || rx0 > w.x1 || ry1 < w.y0 || ry0 > w.y1 || rz1 < w.z0 || rz0 > w.z1) continue;
        const Triangolo& q = triangoli[w.quale];
        const Vertice &A = vertici[q.a], &B = vertici[q.b], &C = vertici[q.c];
        const Vec3 a{A.x, A.y, A.z}, e1{B.x - a.x, B.y - a.y, B.z - a.z}, e2{C.x - a.x, C.y - a.y, C.z - a.z};
        const Vec3 p = cross(d, e2);
        const double det = dot(e1, p);
        if (std::fabs(det) < 1e-9) continue;
        const Vec3 s = o - a;
        const double u = dot(s, p) / det;
        if (u < -1e-5 || u > 1 + 1e-5) continue;
        const Vec3 r = cross(s, e1);
        const double v = dot(d, r) / det;
        if (v < -1e-5 || u + v > 1 + 1e-5) continue;
        const double tt = dot(e2, r) / det;
        if (tt < 0 || tt >= t) continue;
        t = tt; su = u; sv = v; quale = w.quale; preso = true;
      }
    }
  if (preso) {
    const Triangolo& q = triangoli[quale];
    const Vertice &A = vertici[q.a], &B = vertici[q.b], &C = vertici[q.c];
    const double w = 1 - su - sv;
    Vec3 n = normale({A.nx * w + B.nx * su + C.nx * sv, A.ny * w + B.ny * su + C.ny * sv, A.nz * w + B.nz * su + C.nz * sv});
    if (dot(n, d) > 0) n = -n;
    // fra un vertice e l'altro la strada segue le normali, non la corda: un arco invece di tanti scalini (parabola per i vertici e le loro tangenti)
    const Vec3 p = o + d * t;
    const auto sporge = [&](const Vertice& k, double peso) { const Vec3 m{k.nx, k.ny, k.nz}; return -peso * dot(p - Vec3{k.x, k.y, k.z}, m) * dot(m, n); };
    e = {t, n, q.mat, limita(0.5 * (sporge(A, w) + sporge(B, su) + sporge(C, sv)), -0.06, 0.06)};
    return true;
  }
  // fuori dalla mappa il prato continua all'infinito
  if (d.y < -1e-6 && (o.x < 0 || o.z < 0 || o.x > lato_ || o.z > lato_)) {
    const double tt = -o.y / d.y;
    if (tt >= 0 && tt < tmax) { e = {tt, {0, 1, 0}, Mat::erba}; return true; }
  }
  return false;
}

}  // namespace nucleo
