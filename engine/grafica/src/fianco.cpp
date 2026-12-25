#include "grafica/fianco.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "grafica/squadra.hpp"
#include "grafica/trame.hpp"

namespace grafica {

using namespace nucleo;

namespace {
constexpr int LATO = Plancia::LATO;
int specchiato(double v) { const int i = static_cast<int>(std::floor(v)) & (2 * LATO - 1); return i < LATO ? i : 2 * LATO - 1 - i; }

struct Matita {                                    // proietta e riempie poligoni convessi nello spazio dell'auto, con l'occhio nell'origine
  Tela& t;
  Quat q;
  double f = LARGO / 2.0 / std::tan(80 * PI / 360), cy = 0.46 * ALTO;

  static std::vector<Vec3> taglia(const std::vector<Vec3>& p) {                // via quello che sta dietro l'occhio
    constexpr double VICINO = 0.05;
    std::vector<Vec3> r;
    for (size_t i = 0; i < p.size(); ++i) {
      const Vec3 &a = p[i], &b = p[(i + 1) % p.size()];
      if (a.z >= VICINO) r.push_back(a);
      if ((a.z >= VICINO) != (b.z >= VICINO)) r.push_back(a + (b - a) * ((VICINO - a.z) / (b.z - a.z)));
    }
    return r;
  }
  void faccia(const std::vector<Vec3>& p, Rampa r, double sopra, double sotto, double grana = 0.35) const { stendi(p, r, sopra, sotto, grana, nullptr); }
  void faccia(const std::vector<Vec3>& p, Rampa r, double sopra, double sotto, Materia m) const { stendi(p, r, sopra, sotto, 0, &Plancia::trama(m), m == Materia::carbonio || m == Materia::tessuto || m == Materia::crespo); }
  void stendi(std::vector<Vec3> p, Rampa r, double sopra, double sotto, double grana, const std::vector<float>* tr, bool fitta = false) const {
    const Vec3 n = p.size() > 2 ? cross(p[1] - p[0], p[2] - p[0]) : Vec3{};
    const double nd = dot(n, p[0]), nn = std::max(1e-9, norma(n));            // la trama sta sulla superficie: girando la testa non scivola
    const int asse = std::fabs(n.x) >= std::fabs(n.y) && std::fabs(n.x) >= std::fabs(n.z) ? 0 : std::fabs(n.y) >= std::fabs(n.z) ? 1 : 2;
    double alto = -1e9, basso = 1e9;               // sulle pareti la luce cala con l'altezza vera, così due pezzi accostati combaciano
    for (const auto& v : p) { alto = std::max(alto, v.y); basso = std::min(basso, v.y); }
    const bool parete = asse != 1 && alto - basso > 0.02;
    const Vec3 dx = q.ruota({1 / f, 0, 0});
    for (auto& v : p) v = q.antiruota(v);
    p = taglia(p);
    if (p.size() < 3) return;
    double y0 = 1e9, y1 = -1e9;
    for (auto& v : p) { v = {LARGO / 2.0 + f * v.x / v.z, cy - f * v.y / v.z, 0}; y0 = std::min(y0, v.y); y1 = std::max(y1, v.y); }
    const int su = std::max(0, static_cast<int>(std::ceil(y0 - 0.5))), giu = std::min(ALTO, static_cast<int>(std::ceil(y1 - 0.5)));
    const auto strisce = [&](int da, int fino) {
    for (int y = da; y < fino; ++y) {
      double a = 1e9, b = -1e9;
      const double c = y + 0.5;
      for (size_t i = 0; i < p.size(); ++i) {
        const Vec3 &u = p[i], &v = p[(i + 1) % p.size()];
        if ((u.y <= c) == (v.y <= c)) continue;
        const double x = u.x + (v.x - u.x) * (c - u.y) / (v.y - u.y);
        a = std::min(a, x); b = std::max(b, x);
      }
      const double l = sopra + (sotto - sopra) * (c - y0) / std::max(1.0, y1 - y0);
      auto* o = t.riga(y);
      const int x0 = std::max(0, static_cast<int>(std::ceil(a - 0.5))), x1 = static_cast<int>(std::min<double>(LARGO, std::ceil(b - 0.5)));
      if (!tr) { for (int x = x0; x < x1; ++x) o[x] = tono(r, static_cast<float>(l + grana * (a_caso(x, y, 3) - 0.5) * 1.6), x, y); continue; }
      Vec3 d = q.ruota({(x0 + 0.5 - LARGO / 2.0) / f, (cy - c) / f, 1});
      for (int x = x0; x < x1; ++x, d = d + dx) {
        const double k = dot(n, d), s = std::fabs(k) > 1e-9 ? nd / k * 620 : 0;                  // 620 punti di trama per metro
        const double u = (asse == 0 ? d.z : d.x) * s, v = (asse == 1 ? d.z : d.y) * s;
        double g, ll = l;
        if (parete) ll = sopra + (sotto - sopra) * std::clamp((alto - d.y * s / 620) / (alto - basso), 0.0, 1.0);
        if (fitta) {                               // le trame regolari si ripetono senza specchiarsi, e da lontano o di taglio sfumano invece di sfarfallare
          const double lontano = std::fabs(nd / k), quanto = std::clamp(1.15 * std::fabs(k) / nn / std::max(0.05, lontano), 0.0, 1.0);
          g = static_cast<double>((*tr)[static_cast<size_t>((static_cast<int>(std::floor(v)) & (LATO - 1)) * LATO + (static_cast<int>(std::floor(u)) & (LATO - 1)))]) * quanto * quanto;
        } else g = static_cast<double>((*tr)[static_cast<size_t>(specchiato(v) * LATO + specchiato(u))]);
        o[x] = tono(r, static_cast<float>(std::clamp(ll + g, 0.0, 15.0)), x, y);
      }
    }
    };
    constexpr int PARTI = 8;
    if (giu - su < 60) strisce(su, giu);
    else squadra_disegno().esegui(PARTI, [&](int k) { strisce(su + (giu - su) * k / PARTI, su + (giu - su) * (k + 1) / PARTI); });
  }
  // gli stessi angoli tondi della plancia, nello spazio
  static std::vector<Vec3> curva(const std::vector<Vec3>& p, double quanto) {
    if (quanto <= 0) return p;
    std::vector<Vec3> r;
    const size_t n = p.size();
    for (size_t i = 0; i < n; ++i) {
      const Vec3 &b0 = p[i], da = b0 + (p[(i + n - 1) % n] - b0) * (quanto * 0.5), fino = b0 + (p[(i + 1) % n] - b0) * (quanto * 0.5);
      for (int j = 0; j <= 6; ++j) { const double k = j / 6.0, u = 1 - k; r.push_back(da * (u * u) + b0 * (2 * u * k) + fino * (k * k)); }
    }
    return r;
  }
  void contorno(const std::vector<Vec3>& p, Rampa r, int livello, int spessore) const { for (size_t i = 0; i < p.size(); ++i) riga(p[i], p[(i + 1) % p.size()], r, livello, spessore); }
  void cucito(const std::vector<Vec3>& p, Rampa r, double l) const { for (size_t i = 0; i < p.size(); ++i) cucitura(p[i], p[(i + 1) % p.size()], r, l); }
  // l'angolo di un'apertura si riempie fino a un arco: a e b dicono dove l'arco comincia e finisce
  void raccordo(const Vec3& c, const Vec3& a, const Vec3& b, Rampa r, double l, Materia m) const {
    Vec3 prima = a;
    for (int j = 1; j <= 8; ++j) { const double k = j / 8.0, u = 1 - k; const Vec3 q0 = a * (u * u) + c * (2 * u * k) + b * (k * k); faccia({c, prima, q0}, r, l, l, m); riga(prima, q0, GRIGIO, 0, 2); prima = q0; }
  }
  void cucitura(const Vec3& a, const Vec3& b, Rampa r, double l) const {      // punti da 7 mm, con il solco sotto
    const double lungo = norma(b - a); const Vec3 v = (b - a) * (1 / std::max(1e-6, lungo));
    riga(a, b, GRIGIO, 1, 1);
    for (double s = 0; s < lungo; s += 0.012) riga(a + v * s, a + v * std::min(lungo, s + 0.0075), r, static_cast<int>(l), 1);
  }
  // un tondo appoggiato alla portiera (piano x = costante): a corone, dalla più larga alla più piccola
  void tondo(const Vec3& c, double raggio, Rampa r, double sopra, double sotto) const {
    std::vector<Vec3> p; for (int i = 0; i < 20; ++i) p.push_back(c + Vec3{0, std::sin(i * PI / 10) * raggio, std::cos(i * PI / 10) * raggio});
    faccia(p, r, sopra, sotto, 0.1);
  }
  void riga(Vec3 a, Vec3 b, Rampa r, int livello, int spessore = 1) const {
    const auto p = taglia({q.antiruota(a), q.antiruota(b)});
    if (p.size() < 2) return;
    t.linea(LARGO / 2.0 + f * p[0].x / p[0].z, cy - f * p[0].y / p[0].z, LARGO / 2.0 + f * p[1].x / p[1].z, cy - f * p[1].y / p[1].z, tinta(r, livello), spessore);
  }
  void rivetto(const Vec3& a) const {
    const Vec3 p = q.antiruota(a);
    if (p.z < 0.1) return;
    const double x = LARGO / 2.0 + f * p.x / p.z, y = cy - f * p.y / p.z, r = std::clamp(f * 0.004 / p.z, 1.0, 3.6);
    t.disco(x + 0.6, y + 0.9, r + 0.6, tinta(GRIGIO, 1)); t.disco(x, y, r, tinta(GRIGIO, 8)); t.pixel(static_cast<int>(x - r * 0.3), static_cast<int>(y - r * 0.3), tinta(GRIGIO, 14));
  }
  // uno specchietto: cielo sopra, la striscia della campagna e la strada che scappa via
  void specchio(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) const {                 // in alto da a a b, in basso da d a c
    const auto su = [](const Vec3& p, const Vec3& s, double u) { return p + (s - p) * u; };
    faccia({a, b, su(b, c, 0.52), su(a, d, 0.52)}, CIELO, 9, 13, 0);
    faccia({su(a, d, 0.50), su(b, c, 0.50), c, d}, VERDE, 5, 7, 0.5);
    faccia({su(su(a, d, 0.52), su(b, c, 0.52), 0.40), su(su(a, d, 0.52), su(b, c, 0.52), 0.46), su(d, c, 0.9), su(d, c, 0.12)}, GRIGIO, 8, 5, 0.5);
    riga(a, b, GRIGIO, 14, 1);
  }
  void punto(const Vec3& a, double raggio, std::uint8_t c) const {
    const Vec3 p = q.antiruota(a);
    if (p.z > 0.1) t.disco(LARGO / 2.0 + f * p.x / p.z, cy - f * p.y / p.z, std::max(1.0, f * raggio / p.z), c);
  }
};
}  // namespace

double Fianco::angolo(double s) { return std::fabs(s) > 2.4 ? s : std::copysign(std::max(0.95, std::fabs(s)), s); }

void Fianco::disegna(Tela& t, const Vec3& occhio, double sguardo) const {
  const Matita m{t, Quat::asse({0, 1, 0}, angolo(sguardo)) * Quat::asse({1, 0, 0}, china(sguardo))};
  const double lato = sguardo < 0 ? -1 : 1, B = tipo != Tipo::aperto && sguardo < 0 ? soglia * 0.86 : soglia, T = tetto, A = avanti, D = dietro;
  if (tipo == Tipo::aperto) {                      // monoposto: il bordo della vasca, il muso e la fiancata, il retrovisore sul suo stelo
    const double x0 = lato * 0.30 - occhio.x, x1 = lato * 0.50 - occhio.x, x2 = lato * 0.95 - occhio.x;
    m.faccia({{x1, B - 0.20, A - 0.35}, {x2, B - 0.26, A - 0.45}, {x2, B - 0.26, -1.2}, {x1, B - 0.20, -1.2}}, materia, chiaro + 1, chiaro - 0.5, pelle);
    m.riga({x2, B - 0.26, A - 0.45}, {x2, B - 0.26, -1.2}, inserto, static_cast<int>(chiaro_inserto), 2);
    m.faccia({{x1, B - 0.03, 1.5}, {x1, B - 0.03, -1.2}, {x1, B - 0.20, -1.2}, {x1, B - 0.20, 1.5}}, materia, chiaro, chiaro - 2, pelle);
    m.faccia({{x0, B, 1.4}, {x1, B - 0.03, 1.5}, {x1, B - 0.03, -1.2}, {x0, B, -1.2}}, materia, chiaro + 3, chiaro + 2, pelle);
    m.faccia({{x0, B, 1.4}, {x0, B, -1.2}, {x0, B - 0.6, -1.2}, {x0, B - 0.6, 1.4}}, GRIGIO, 3.6, 2, pelle_inserto);
    m.riga({x0, B, 1.4}, {x0, B, -1.2}, GRIGIO, 6, 5);
    for (double z = 0.9; z > -0.8; z -= 0.16) m.rivetto({x1 - lato * 0.04, B - 0.024, z});
    m.riga({x1 - lato * 0.03, B - 0.02, 0.48}, {x1 + lato * 0.05, B + 0.09, 0.50}, GRIGIO, 3, 5);
    m.faccia({{x1 - lato * 0.06, B + 0.15, 0.5}, {x1 + lato * 0.13, B + 0.15, 0.5}, {x1 + lato * 0.13, B + 0.06, 0.5}, {x1 - lato * 0.06, B + 0.06, 0.5}}, materia, chiaro + 1, chiaro - 1);
    m.specchio({x1 - lato * 0.05, B + 0.14, 0.49}, {x1 + lato * 0.12, B + 0.14, 0.49}, {x1 + lato * 0.12, B + 0.07, 0.49}, {x1 - lato * 0.05, B + 0.07, 0.49});
    return;
  }
  const bool gara = tipo == Tipo::corsa;
  const double X = lato * (larghezza / 2 - 0.10) - occhio.x, Y = lato * (larghezza / 2 - 0.30) - occhio.x, sx = -larghezza / 2 + 0.1 - occhio.x, dx = larghezza / 2 - 0.1 - occhio.x;
  const double fondo = B - 0.80;
  const Rampa r = materia, tr = cielo;
  const double kc = chiaro_cielo < 0 ? chiaro : chiaro_cielo;
  // il retrovisore, di là dal vetro
  m.faccia({{X - lato * 0.02, B + 0.15, A - 0.10}, {X + lato * 0.22, B + 0.14, A - 0.10}, {X + lato * 0.22, B + 0.01, A - 0.10}, {X - lato * 0.02, B, A - 0.10}}, gara ? r : GRIGIO, 2.4, 1);
  m.specchio({X, B + 0.135, A - 0.105}, {X + lato * 0.205, B + 0.127, A - 0.105}, {X + lato * 0.205, B + 0.022, A - 0.105}, {X, B + 0.015, A - 0.105});
  // padiglione e fascia del parabrezza
  const double za = A - 0.46;                      // dove il montante tocca il tetto
  m.faccia({{lato < 0 ? Y : sx, T, za}, {lato < 0 ? dx : Y, T, za}, {lato < 0 ? dx : Y, T + 0.02, D - 1.2}, {lato < 0 ? Y : sx, T + 0.02, D - 1.2}}, tr, kc + 1.2, kc + 0.2, panno);
  m.riga({sx + 0.2, T, za}, {dx - 0.2, T, za}, GRIGIO, 0, 3);
  // montanti: quello del parabrezza, quello dietro la portiera e la fiancata che segue
  m.faccia({{X, B, A + 0.10}, {X, B, A - 0.03}, {Y, T, za - 0.08}, {Y, T, za + 0.02}}, tr, kc + 0.4, kc - 0.8, panno);
  m.riga({X, B, A - 0.03}, {Y, T, za - 0.08}, GRIGIO, 0, 3);
  const double fine = posteriore ? D - 0.18 : D - 1.2;
  m.faccia({{X, B, D + 0.05}, {X, B, fine}, {Y, T, fine}, {Y, T, D + 0.02}}, tr, kc + 0.8, kc - 0.8, panno);
  if (posteriore) m.faccia({{X, B, D - 0.75}, {X, B, D - 1.2}, {Y, T, D - 1.2}, {Y, T, D - 0.62}}, tr, kc + 0.6, kc - 0.8, panno);
  m.riga({X, B, D + 0.05}, {Y, T, D + 0.02}, GRIGIO, 0, 3);
  m.riga({Y, T, za}, {Y, T, D - 1.2}, GRIGIO, 0, 5); m.riga({Y - lato * 0.01, T - 0.004, za}, {Y - lato * 0.01, T - 0.004, D - 1.2}, GRIGIO, 6, 1);
  if (morbido > 0.05) {                            // gli angoli del finestrino
    const Vec3 as{X, B, A - 0.03}, at{Y, T, za - 0.08}, ds{X, B, D + 0.05}, dt{Y, T, D + 0.02};
    const auto verso = [&](const Vec3& c, const Vec3& o, double quanto) { return c + (o - c) * (quanto * morbido); };
    m.raccordo(at, verso(at, as, 0.30), verso(at, dt, 0.26), tr, kc, panno); m.raccordo(dt, verso(dt, at, 0.24), verso(dt, ds, 0.46), tr, kc, panno);
    m.raccordo(ds, verso(ds, dt, 0.30), verso(ds, as, 0.13), tr, kc - 0.4, panno); m.raccordo(as, verso(as, at, 0.12), verso(as, ds, 0.10), tr, kc - 0.4, panno);
  }
  for (int k = 0; k < 3; ++k) m.riga({lato < 0 ? Y : sx + 0.1, T + 0.012, za - 0.22 - k * 0.30}, {lato < 0 ? dx - 0.1 : Y, T + 0.012, za - 0.22 - k * 0.30}, tr, std::max(0, static_cast<int>(kc) - 2), 1);      // le stecche del cielo
  if (!gara) { m.cucitura({X, B, A - 0.015}, {Y, T, za - 0.065}, tr, kc + 3); m.riga({X - lato * 0.02, B + 0.05, D - 0.05}, {Y - lato * 0.02, T - 0.08, D - 0.10}, GRIGIO, 1, 14); m.riga({X - lato * 0.02, B + 0.05, D - 0.05}, {Y - lato * 0.02, T - 0.08, D - 0.10}, GRIGIO, 3, 9); m.punto({Y - lato * 0.02, T - 0.08, D - 0.10}, 0.022, tinta(GRIGIO, 6)); }      // la cintura
  if (gara) {                                      // finestrino scorrevole in plastica: telaio, guida e pomolo
    const auto su = [&](double z, double u) { return Vec3{X + (Y - X) * u, B + (T - B) * u, z}; };
    m.riga(su(A * 0.50, 0.12), su(A * 0.50, 0.80), GRIGIO, 9, 2); m.riga(su(A * 0.50, 0.80), su(D + 0.10, 0.80), GRIGIO, 9, 2); m.riga(su(A * 0.50, 0.12), su(D + 0.10, 0.12), GRIGIO, 9, 2); m.riga(su(0.05, 0.12), su(0.05, 0.80), GRIGIO, 5, 3);
    m.punto(su(0.09, 0.2), 0.014, tinta(GRIGIO, 1));
  } else if (lato > 0) m.riga({Y - 0.07, T + 0.004, 0.10}, {Y - 0.07, T + 0.004, -0.12}, GRIGIO, static_cast<int>(chiaro) + 4, 4);      // la maniglia per chi sta accanto
  // la plancia vista di taglio
  m.faccia({{sx, B, A - 0.14}, {dx, B, A - 0.14}, {dx, B - 0.01, A + 0.6}, {sx, B - 0.01, A + 0.6}}, panno == Materia::tessuto ? GRIGIO : cielo, panno == Materia::tessuto ? 3.4 : kc, panno == Materia::tessuto ? 5 : kc + 1.6, pelle);
  m.faccia({{sx, B, A - 0.14}, {dx, B, A - 0.14}, {dx, fondo, A - 0.05}, {sx, fondo, A - 0.05}}, r, chiaro + 0.4, chiaro - 1.6, pelle);
  if (!gara) { m.cucitura({sx, B - 0.022, A - 0.142}, {dx, B - 0.022, A - 0.142}, filo, chiaro_filo); const double g0 = lato > 0 ? X - 0.62 : X + 0.24, g1 = g0 + 0.36;      // il cassetto
    m.contorno(Matita::curva({{g0, B - 0.18, A - 0.125}, {g1, B - 0.18, A - 0.125}, {g1, B - 0.36, A - 0.10}, {g0, B - 0.36, A - 0.10}}, 0.15 + morbido * 0.5), GRIGIO, 0, 2); m.riga({g0 + 0.15, B - 0.205, A - 0.125}, {g0 + 0.21, B - 0.205, A - 0.125}, GRIGIO, 10, 4); }
  m.riga({sx, B, A - 0.14}, {dx, B, A - 0.14}, GRIGIO, static_cast<int>(chiaro) + 4, 2);
  { const double xb = X - lato * 0.13; for (int i = 0; i < 4; ++i) m.riga({xb - 0.07, B - 0.07 - i * 0.022, A - 0.135}, {xb + 0.07, B - 0.07 - i * 0.022, A - 0.135}, GRIGIO, i % 2 ? 6 : 0, 3); }      // bocchetta
  // la portiera
  m.faccia({{X, B, A - 0.02}, {X, B, D - 0.02}, {X, fondo, D - 0.02}, {X, fondo, A - 0.02}}, r, chiaro + 1.2, chiaro - 1.4, pelle);
  m.faccia({{X, B - 0.005, D - 0.02}, {X, B - 0.005, D - 1.2}, {X, fondo, D - 1.2}, {X, fondo, D - 0.02}}, tr, kc + 0.4, kc - 1.6, panno);
  m.riga({X, B, D - 0.02}, {X, fondo, D - 0.02}, GRIGIO, 0, 2);
  const double x = X - lato * 0.005, b = X - lato * 0.075;
  if (gara) {
    m.faccia(Matita::curva({{x, B - 0.12, A - 0.2}, {x, B - 0.12, D + 0.1}, {x, B - 0.46, D + 0.1}, {x, B - 0.46, A - 0.2}}, morbido * 0.6), inserto, chiaro_inserto, chiaro_inserto - 1.4, pelle_inserto);
    for (double z = D + 0.03; z < A - 0.08; z += 0.075) for (const double y : {B - 0.05, B - 0.53}) m.rivetto({x, y, z});
    m.riga({x, B - 0.10, 0.05}, {x - lato * 0.03, B - 0.21, 0.09}, ROSSO, 9, 9); m.riga({x - lato * 0.03, B - 0.21, 0.09}, {x, B - 0.31, 0.14}, ROSSO, 7, 9);               // la cinghia che fa da maniglia
    m.riga({x, B - 0.09, A - 0.24}, {x, B - 0.44, D + 0.14}, GRIGIO, static_cast<int>(chiaro) + 2, 3);
  } else {
    const double c0 = A - 0.2 - 0.06 * morbido, c1 = D + 0.06, ax = x - lato * 0.012;
    // l'inserto: nelle auto tese un rettangolo, nelle altre scende verso dietro come il bracciolo
    const double cala = 0.07 * morbido;
    const auto forma = [&](double o) { return Matita::curva({{x, B - 0.13 + o, c0 + o}, {x, B - 0.13 - cala * 0.4 + o, (c0 + c1) / 2}, {x, B - 0.13 - cala + o, c1 - o}, {x, B - 0.50 - o, c1 - o}, {x, B - 0.50 - o, c0 + o}}, 0.12 + morbido * 0.78); };
    m.faccia(forma(0), inserto, chiaro_inserto + 0.6, chiaro_inserto - 1.2, pelle_inserto);
    if (sedile == Sedile::costine) for (double z = c1 + 0.08 + 0.06 * morbido; z < c0 - 0.04 - 0.06 * morbido; z += 0.085) { m.riga({x, B - 0.138 - cala, z}, {x, B - 0.232, z}, inserto, std::max(0, static_cast<int>(chiaro_inserto) - 3), 2); m.riga({x, B - 0.138 - cala, z - 0.006}, {x, B - 0.232, z - 0.006}, inserto, static_cast<int>(chiaro_inserto) + 2, 1); }      // trapunta come il sedile
    m.contorno(forma(0), GRIGIO, 1, 2); m.cucito(forma(0.012), filo, chiaro_filo);
    if (radica) {                                  // la lista di legno sotto il davanzale, tra due fili cromati
      m.faccia({{x, B - 0.056, A - 0.06}, {x, B - 0.056, D}, {x, B - 0.112, D}, {x, B - 0.112, A - 0.06}}, LEGNO, 6, 4.6, Materia::radica);
      m.riga({x, B - 0.056, A - 0.06}, {x, B - 0.056, D}, GRIGIO, 12, 1); m.riga({x, B - 0.112, A - 0.06}, {x, B - 0.112, D}, GRIGIO, 11, 1);
    }
    if (altoparlante) {
      const Vec3 o{ax, B - 0.42, A - 0.32};
      m.tondo(o, 0.080, GRIGIO, 4.5, 2); m.tondo(o, 0.070, GRIGIO, 1, 2);
      for (int fy = -5; fy <= 5; ++fy) for (int fz = -5; fz <= 5; ++fz) if (fy * fy + fz * fz < 27) m.punto(o + Vec3{0, fy * 0.0115, fz * 0.0115}, 0.0028, tinta(GRIGIO, 5));
    }
    if (tasca) {                                   // la tasca elasticizzata in basso
      m.faccia(Matita::curva({{b + lato * 0.02, B - 0.54, c0 - 0.24}, {b + lato * 0.02, B - 0.54, c1 + 0.04}, {x, B - 0.72, c1 + 0.04}, {x, B - 0.72, c0 - 0.24}}, morbido * 0.5), r, chiaro + 0.8, chiaro - 1.6, pelle);
      m.riga({b + lato * 0.02, B - 0.54, c0 - 0.24}, {b + lato * 0.02, B - 0.54, c1 + 0.04}, GRIGIO, 0, 4); m.cucitura({b + lato * 0.02, B - 0.553, c0 - 0.24}, {b + lato * 0.02, B - 0.553, c1 + 0.04}, filo, chiaro_filo);
    }
    if (maniglione) {                              // il maniglione obliquo che chiude la portiera
      const Vec3 u{b, B - 0.15, A - 0.26}, v{b, B - 0.33, D + 0.20};
      m.riga({x, B - 0.17, A - 0.26}, u, GRIGIO, 2, 9); m.riga({x, B - 0.35, D + 0.20}, v, GRIGIO, 2, 9); m.riga(u, v, GRIGIO, 1, 17); m.riga(u, v, r, static_cast<int>(chiaro) + 1, 13); m.riga(u + Vec3{0, 0.007, 0}, v + Vec3{0, 0.007, 0}, r, static_cast<int>(chiaro) + 4, 3);
    } else {
      m.faccia(Matita::curva({{X, B - 0.24, A - 0.30}, {X, B - 0.24, D + 0.08}, {b, B - 0.24, D + 0.08}, {b, B - 0.24, A - 0.36}}, morbido * 0.8), r, chiaro + 2.6, chiaro + 1.8, pelle);      // bracciolo
      m.faccia(Matita::curva({{b, B - 0.24, A - 0.36}, {b, B - 0.24, D + 0.08}, {b, B - 0.32, D + 0.08}, {b, B - 0.31, A - 0.32}}, morbido * 0.7), r, chiaro + 1, chiaro - 1.4, pelle);
      m.cucitura({b, B - 0.252, A - 0.355}, {b, B - 0.252, D + 0.08}, filo, chiaro_filo);
      if (alzavetri) for (int k = 0; k < 2; ++k) { const double z = A - 0.42 - k * 0.055; m.faccia({{b + lato * 0.012, B - 0.236, z}, {b + lato * 0.012, B - 0.236, z - 0.04}, {b + lato * 0.045, B - 0.236, z - 0.04}, {b + lato * 0.045, B - 0.236, z}}, GRIGIO, 1.6, 1, 0); m.riga({b + lato * 0.02, B - 0.232, z - 0.02}, {b + lato * 0.038, B - 0.232, z - 0.02}, GRIGIO, 9, 3); }
    }
    if (cinghia) { m.riga({ax, B - 0.17, 0.12}, {ax - lato * 0.03, B - 0.23, 0.0}, GRIGIO, 1, 15); m.riga({ax - lato * 0.03, B - 0.23, 0.0}, {ax, B - 0.17, -0.12}, GRIGIO, 1, 15); m.riga({ax, B - 0.17, 0.12}, {ax - lato * 0.03, B - 0.23, 0.0}, r, static_cast<int>(chiaro) + 2, 11); m.riga({ax - lato * 0.03, B - 0.23, 0.0}, {ax, B - 0.17, -0.12}, r, static_cast<int>(chiaro) + 1, 11); }
    if (manovella) {                               // la manovella del vetro: disco, braccio, pomolo
      const Vec3 o{ax, B - 0.36, A - 0.44}, e{ax - lato * 0.03, B - 0.43, A - 0.52};
      m.tondo(o, 0.034, GRIGIO, 4, 1.5); m.tondo(o, 0.020, GRIGIO, 11, 6); m.riga(o, e, GRIGIO, 1, 9); m.riga(o, e, GRIGIO, 11, 5); m.punto(e, 0.017, tinta(GRIGIO, 1)); m.punto(e + Vec3{0, 0.004, 0.003}, 0.010, tinta(GRIGIO, 4));
    }
    const double my = radica ? B - 0.122 : B - 0.05 - 0.055 * morbido;
    m.faccia(Matita::curva({{ax, my, A - 0.26}, {ax, my, A - 0.38}, {ax, my - 0.044, A - 0.38}, {ax, my - 0.044, A - 0.26}}, 0.25 + morbido * 0.75), GRIGIO, 1, 0, 0);               // maniglia cromata nella sua vaschetta
    m.riga({ax, my - 0.045, A - 0.26}, {ax, my - 0.045, A - 0.38}, GRIGIO, 7, 1);
    m.riga({ax - lato * 0.01, my - 0.018, A - 0.27}, {ax - lato * 0.02, my - 0.022, A - 0.365}, GRIGIO, 6, 6); m.riga({ax - lato * 0.01, my - 0.016, A - 0.27}, {ax - lato * 0.02, my - 0.020, A - 0.365}, GRIGIO, 14, 2);
  }
  m.faccia({{X, B, A - 0.03}, {X, B, D - 1.2}, {X - lato * 0.045, B - 0.006, D - 1.2}, {X - lato * 0.045, B - 0.006, A - 0.06}}, r, chiaro + 3, chiaro + 2.2, pelle);
  if (!gara) {                                     // il davanzale imbottito: tre falde che girano verso il basso
    const double g = 0.045 + 0.03 * morbido, h = 0.035 + 0.035 * morbido;
    Vec3 u{X - lato * 0.045, B - 0.006, 0};
    for (int k = 1; k <= 4; ++k) { const double a = k * PI / 8; const Vec3 v{X - lato * (0.045 + (g - 0.045) * std::sin(a)), B - 0.006 - h * (1 - std::cos(a)), 0}; m.faccia({{u.x, u.y, A - 0.06}, {u.x, u.y, D - 1.2}, {v.x, v.y, D - 1.2}, {v.x, v.y, A - 0.06}}, r, chiaro + 2.4 - k * 0.55, chiaro + 2.4 - k * 0.55, pelle); u = v; }
    m.riga({u.x, u.y, A - 0.08}, {u.x, u.y, D - 1.2}, GRIGIO, 1, 1);
  }
  if (!gara && morbido > 0.5) {                    // la plancia gira e diventa portiera
    const double R = 0.10 * morbido, z1 = A - 0.13, cx = X - lato * R, cz = z1 - R;
    Vec3 u{cx, 0, z1};
    for (int k = 1; k <= 8; ++k) {
      const double a = k * PI / 16; const Vec3 v{cx + lato * R * std::sin(a), 0, cz + R * std::cos(a)}; const double l = chiaro + 0.4 + 0.8 * k / 8, sotto = chiaro - 1.6 + 0.2 * k / 8;
      m.faccia({{u.x, B, u.z}, {v.x, B, v.z}, {v.x, fondo, v.z}, {u.x, fondo, u.z}}, r, l, sotto, pelle); m.faccia({{X, B + 0.001, z1}, {u.x, B + 0.001, u.z}, {v.x, B + 0.001, v.z}}, r, chiaro + 2.4, chiaro + 2.4, pelle);
      m.cucitura({u.x, B - 0.022, u.z}, {v.x, B - 0.022, v.z}, filo, chiaro_filo); u = v;
    }
  }
  if (!gara) m.cucitura({X - lato * 0.038, B - 0.004, A - 0.08}, {X - lato * 0.038, B - 0.004, D - 1.2}, filo, chiaro_filo);      // il davanzale
  m.riga({X, B, A - 0.03}, {X, B, D - 1.2}, GRIGIO, 0, 2);
  if (!gara) m.riga({X - lato * 0.02, B - 0.004, D + 0.13}, {X - lato * 0.02, B + 0.022, D + 0.13}, GRIGIO, 9, 4);      // il pomolo della sicura
  // accanto: il sedile di chi viaggia con noi, o le scatole di chi corre
  if (lato < 0) return;
  const double c = -2 * occhio.x, z0 = -0.14;
  if (gara) {
    m.faccia({{c - 0.24, B - 0.22, 0.30}, {c + 0.20, B - 0.22, 0.30}, {c + 0.20, B - 0.22, -0.40}, {c - 0.24, B - 0.22, -0.40}}, GRIGIO, 6, 4.6);
    m.faccia({{c - 0.24, B - 0.22, 0.30}, {c - 0.24, B - 0.22, -0.40}, {c - 0.24, fondo, -0.40}, {c - 0.24, fondo, 0.30}}, GRIGIO, 4, 2);
    for (int i = 0; i < 3; ++i) m.riga({c - 0.242, B - 0.28 - i * 0.05, 0.26}, {c - 0.242, B - 0.28 - i * 0.05, -0.36}, i == 1 ? ARANCIO : GRIGIO, i == 1 ? 9 : 7, 3);        // i cavi
    m.faccia({{c - 0.16, B - 0.13, 0.20}, {c - 0.16, B - 0.13, -0.18}, {c - 0.16, B - 0.22, -0.18}, {c - 0.16, B - 0.22, 0.20}}, ROSSO, 9, 5, 0.1);      // l'estintore
    m.riga({c - 0.162, B - 0.145, 0.19}, {c - 0.162, B - 0.145, -0.17}, ROSSO, 13, 1); m.riga({c - 0.165, B - 0.13, 0.05}, {c - 0.165, B - 0.22, 0.05}, GRIGIO, 9, 4);
    return;
  }
  const Rampa cu = inserto;
  const double l = chiaro_inserto;
  const Materia pm = pelle_inserto;
  const double so = 0.2 + morbido * 0.6;           // quanto sono tonde le spalle
  const auto schiena = [&](double u, double v) { return Vec3{c + u, -0.68 + (0.52 * v), z0 - 0.17 * v + 0.004}; };          // sullo schienale: u di traverso, v da sotto a sopra
  const auto seduta = [&](double u, double v) { return Vec3{c + u, -0.68 + 0.06 * v + 0.003, z0 + (0.42 - z0) * v}; };
  m.faccia(Matita::curva({{c - 0.25, -0.62, 0.42}, {c + 0.25, -0.62, 0.42}, {c + 0.25, -0.68, z0}, {c - 0.25, -0.68, z0}}, so * 0.4), cu, l + 1.4, l, pm);
  m.faccia({{c - 0.25, -0.62, 0.42}, {c - 0.25, -0.68, z0}, {c - 0.25, -0.9, z0}, {c - 0.25, -0.9, 0.42}}, cu, l - 0.6, l - 2, pm);
  m.faccia({{c - 0.25, -0.16, z0 - 0.17}, {c - 0.19, -0.08, z0 - 0.18}, {c - 0.19, -0.08, z0 - 0.30}, {c - 0.25, -0.16, z0 - 0.32}, {c - 0.25, -0.68, z0 - 0.18}, {c - 0.25, -0.68, z0}}, cu, l - 0.4, l - 2, pm);
  const std::vector<Vec3> sagoma = Matita::curva({{c - 0.24, -0.30, z0 - 0.12}, {c - 0.25, -0.15, z0 - 0.17}, {c - 0.17, -0.07, z0 - 0.18}, {c + 0.17, -0.07, z0 - 0.18}, {c + 0.25, -0.15, z0 - 0.17}, {c + 0.24, -0.30, z0 - 0.12}, {c + 0.21, -0.48, z0 - 0.06}, {c + 0.26, -0.68, z0}, {c - 0.26, -0.68, z0}, {c - 0.21, -0.48, z0 - 0.06}}, so);
  m.faccia(sagoma, cu, l + 1.6, l - 0.4, pm); m.contorno(sagoma, cu, std::max(0, static_cast<int>(l) - 2), 1);
  // il centro, tra i fianchetti
  const bool panno_suo = sedile == Sedile::corsa;
  const Rampa cc = panno_suo ? filo : cu;
  const double lc = panno_suo ? chiaro_filo - 2 : l - 1;
  m.faccia(Matita::curva({schiena(-0.15, 0.96), schiena(0.15, 0.96), schiena(0.16, 0), schiena(-0.16, 0)}, so * 0.6), cc, lc + 1.2, lc - 0.6, panno_suo ? Materia::tessuto : pm);
  m.faccia(Matita::curva({seduta(-0.16, 1), seduta(0.16, 1), seduta(0.16, 0), seduta(-0.16, 0)}, so * 0.5), cc, lc + 1.4, lc, panno_suo ? Materia::tessuto : pm);
  const auto solco = [&](const Vec3& da, const Vec3& fin, const Vec3& scosta) { m.riga(da, fin, cc, std::max(0, static_cast<int>(lc) - 3), 2); m.riga(da + scosta, fin + scosta, cc, static_cast<int>(lc) + 3, 1); };
  if (sedile == Sedile::costine) for (int k = -2; k <= 2; ++k) { solco(schiena(k * 0.053, 0.94), schiena(k * 0.053, 0.02), {-0.006, 0, 0}); solco(seduta(k * 0.053, 0.98), seduta(k * 0.053, 0.05), {-0.006, 0, 0}); }
  if (sedile == Sedile::quadri) for (int k = 1; k < 8; ++k) { solco(schiena(-0.155, k * 0.12), schiena(0.155, k * 0.12), {0, -0.006, 0}); solco(seduta(-0.155, k * 0.12), seduta(0.155, k * 0.12), {0, 0, -0.006}); }
  for (const double u : {-0.165, 0.165}) { m.cucitura(schiena(u, 0.96 - so * 0.12), schiena(u, 0.01), filo, chiaro_filo); m.cucitura(seduta(u, 1), seduta(u, 0.02), filo, chiaro_filo); }
  if (sedile == Sedile::corsa) {                   // guscio da corsa: poggiatesta a finestra e passaggi delle cinture
    m.faccia(Matita::curva({{c - 0.13, 0.08, z0 - 0.19}, {c + 0.13, 0.08, z0 - 0.19}, {c + 0.17, -0.09, z0 - 0.18}, {c - 0.17, -0.09, z0 - 0.18}}, so), cu, l + 1.6, l, pm);
    m.faccia(Matita::curva({{c - 0.085, 0.045, z0 - 0.186}, {c + 0.085, 0.045, z0 - 0.186}, {c + 0.10, -0.035, z0 - 0.178}, {c - 0.10, -0.035, z0 - 0.178}}, 0.8), GRIGIO, 1, 2, 0.1);
    for (const double u : {-0.07, 0.07}) m.riga(schiena(u - 0.03, 0.90), schiena(u + 0.03, 0.90), GRIGIO, 0, 6);
  } else {
    for (const double u : {-0.06, 0.06}) m.riga({c + u, -0.05, z0 - 0.21}, {c + u, -0.10, z0 - 0.21}, GRIGIO, 10, 5);
    m.faccia(Matita::curva({{c - 0.12, 0.06, z0 - 0.19}, {c + 0.12, 0.06, z0 - 0.19}, {c + 0.14, -0.06, z0 - 0.18}, {c - 0.14, -0.06, z0 - 0.18}}, so), cu, l + 2, l + 0.4, pm);                                    // poggiatesta
    m.faccia(Matita::curva({{c - 0.115, 0.05, z0 - 0.19}, {c - 0.115, 0.04, z0 - 0.27}, {c - 0.135, -0.05, z0 - 0.27}, {c - 0.135, -0.05, z0 - 0.18}}, so * 0.6), cu, l - 0.2, l - 1.4, pm);
    m.cucitura({c - 0.105 + so * 0.05, 0.045 - so * 0.02, z0 - 0.186}, {c + 0.105 - so * 0.05, 0.045 - so * 0.02, z0 - 0.186}, filo, chiaro_filo);
  }
}

}  // namespace grafica
