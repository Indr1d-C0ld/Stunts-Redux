#pragma once
// Vettori, quaternioni e piccole funzioni del nucleo. Tutto in double e in unità SI.
// Assi del mondo: x est, y alto, z nord. Assi dell'auto: x destra, y alto, z avanti.
#include <algorithm>
#include <cmath>

namespace nucleo {

inline constexpr double PI = 3.14159265358979323846;
inline constexpr double GRAVITA = 9.81;

struct Vec3 {
  double x = 0, y = 0, z = 0;
  constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  constexpr Vec3 operator-() const { return {-x, -y, -z}; }
  constexpr Vec3 operator*(double k) const { return {x * k, y * k, z * k}; }
  constexpr Vec3 operator/(double k) const { return {x / k, y / k, z / k}; }
  constexpr Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
  constexpr Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
  constexpr Vec3& operator*=(double k) { x *= k; y *= k; z *= k; return *this; }
};
constexpr double dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Vec3 cross(const Vec3& a, const Vec3& b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double norma(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 normale(const Vec3& a, const Vec3& riserva = {0, 1, 0}) {
  const double n = norma(a);
  return n > 1e-12 ? a / n : riserva;
}
constexpr Vec3 mescola(const Vec3& a, const Vec3& b, double t) { return a + (b - a) * t; }
constexpr double mescola(double a, double b, double t) { return a + (b - a) * t; }
constexpr double limita(double v, double a, double b) { return v < a ? a : (v > b ? b : v); }
constexpr double satura(double v) { return limita(v, 0.0, 1.0); }
constexpr double liscia(double t) { t = satura(t); return t * t * (3 - 2 * t); }                          // C1
constexpr double liscissima(double t) { t = satura(t); return t * t * t * (t * (t * 6 - 15) + 10); }      // C2
constexpr double segno(double v) { return v < 0 ? -1.0 : 1.0; }

struct Quat {
  double w = 1, x = 0, y = 0, z = 0;
  static Quat asse(const Vec3& a, double ang) {
    const double s = std::sin(ang / 2);
    return {std::cos(ang / 2), a.x * s, a.y * s, a.z * s};
  }
  constexpr Quat operator*(const Quat& o) const {
    return {w * o.w - x * o.x - y * o.y - z * o.z, w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x, w * o.z + x * o.y - y * o.x + z * o.w};
  }
  constexpr Quat coniugato() const { return {w, -x, -y, -z}; }
  void normalizza() {
    const double n = std::sqrt(w * w + x * x + y * y + z * z);
    w /= n; x /= n; y /= n; z /= n;
  }
  constexpr Vec3 ruota(const Vec3& v) const {
    const Vec3 q{x, y, z};
    const Vec3 t = cross(q, v) * 2.0;
    return v + t * w + cross(q, t);
  }
  constexpr Vec3 antiruota(const Vec3& v) const { return coniugato().ruota(v); }
  // orientamento da una terna (destra, alto, avanti) ortonormale
  static Quat terna(const Vec3& d, const Vec3& a, const Vec3& v) {
    const double tr = d.x + a.y + v.z;
    Quat q;
    if (tr > 0) {
      const double s = std::sqrt(tr + 1) * 2;
      q = {s / 4, (a.z - v.y) / s, (v.x - d.z) / s, (d.y - a.x) / s};
    } else if (d.x > a.y && d.x > v.z) {
      const double s = std::sqrt(1 + d.x - a.y - v.z) * 2;
      q = {(a.z - v.y) / s, s / 4, (a.x + d.y) / s, (v.x + d.z) / s};
    } else if (a.y > v.z) {
      const double s = std::sqrt(1 + a.y - d.x - v.z) * 2;
      q = {(v.x - d.z) / s, (a.x + d.y) / s, s / 4, (v.y + a.z) / s};
    } else {
      const double s = std::sqrt(1 + v.z - d.x - a.y) * 2;
      q = {(d.y - a.x) / s, (v.x + d.z) / s, (v.y + a.z) / s, s / 4};
    }
    q.normalizza();
    return q;
  }
  // guarda verso `avanti` tenendo `alto` il più possibile
  static Quat guarda(const Vec3& avanti, const Vec3& alto) {
    const Vec3 v = normale(avanti, {0, 0, 1});
    const Vec3 d = normale(cross(alto, v), {1, 0, 0});
    return terna(d, cross(v, d), v);
  }
};

// impronta FNV-1a: serve a dire se due corse sono identiche al bit
class Impronta {
 public:
  void aggiungi(double v) {
    const auto* p = reinterpret_cast<const unsigned char*>(&v);
    for (unsigned i = 0; i < sizeof v; ++i) { h_ ^= p[i]; h_ *= 1099511628211ULL; }
  }
  unsigned long long valore() const { return h_; }

 private:
  unsigned long long h_ = 14695981039346656037ULL;
};

}  // namespace nucleo
