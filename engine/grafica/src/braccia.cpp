#include "grafica/braccia.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "grafica/squadra.hpp"
#include "grafica/trame.hpp"
#include "nucleo/mate.hpp"

namespace grafica {

using nucleo::Vec3;
using nucleo::dot;
using nucleo::mescola;
using nucleo::norma;
using nucleo::normale;
using nucleo::PI;

namespace {
constexpr float VUOTO_Z = -1e6f;
enum Parte : std::uint8_t { NIENTE, DORSO, INDICE, MEDIO, ANULARE, MIGNOLO, POLLICE, POLSINO, MANICA, POLSO };       // POLSO: pelle scoperta

struct Fuso { Vec3 a, b; double ra, rb; Parte parte; double s0 = 0, s1 = 1; };
struct Posa { std::array<Vec3, 4> n, i, m, u; Vec3 p0, p1, p2, polso, verso; };       // nocche, falangi, pollice, polso e direzione dell'avambraccio

double dolce(double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); }

// la mano chiusa sulla corona. `l`: +1 destra, −1 sinistra; tutto in centimetri sullo schermo, y in giù
Posa sul_volante(const Presa& q, int l) {
  const double k = 1 / Braccia::scala, g = l * 53 * PI / 180 + std::clamp(q.angolo, -1.45, 1.45);
  const Vec3 e{std::sin(g), -std::cos(g), 0}, t = Vec3{std::cos(g), std::sin(g), 0} * -l, z{0, 0, 1};
  const Vec3 h = Vec3{q.cx * k, q.cy * k, 0} + e * (q.r * k);
  Posa p;
  static const double T[4] = {2.95, 1.05, -0.85, -2.55}, NE[4] = {3.05, 3.40, 3.20, 2.65}, NZ[4] = {1.5, 1.35, 1.55, 2.0};
  for (size_t j = 0; j < 4; ++j) {
    const double corto = j == 3 ? 0.86 : 1;
    p.n[j] = h + e * NE[j] + t * T[j] + z * NZ[j];
    p.i[j] = h + e * (2.55 * corto + 0.1) + t * (T[j] + 0.10) + z * -2.35;
    p.m[j] = h + e * 0.15 + t * (T[j] + 0.22) + z * -3.0;
    p.u[j] = h + e * -1.95 * corto + t * (T[j] + 0.30) + z * -1.95;
  }
  p.p0 = h + e * 0.95 + t * 1.5 + z * 3.05;
  p.p1 = h + e * -0.05 + t * 4.25 + z * 2.62;
  p.p2 = h + e * -0.55 + t * 6.35 + z * 2.10;
  const Vec3 centro = (p.n[0] + p.n[1] + p.n[2] + p.n[3]) * 0.25, gomito{(q.cx + l * 262) * k, 700 * k, 25};
  p.verso = normale(gomito - centro);
  p.polso = centro + p.verso * 8.0 + e * -0.5;
  return p;
}

// la destra sul pomo del cambio, palmo in giù
Posa sulla_leva(const Presa& q) {
  const double k = 1 / Braccia::scala;
  const Vec3 pomo{q.leva_x * k, q.leva_y * k, 0}, gomito{q.leva_x * k + 7.5, 830 * k, 21};
  const Vec3 su = normale(Vec3{pomo.x - gomito.x, pomo.y - gomito.y, 0}), di{-su.y, su.x, 0};      // verso le dita; verso il mignolo
  Posa p;
  static const double T[4] = {-2.75, -0.95, 0.90, 2.60}, L[4] = {1.5, 1.95, 1.7, 1.0};
  for (size_t j = 0; j < 4; ++j) {
    p.n[j] = pomo + su * L[j] + di * T[j] + Vec3{0, 0, 2.7};
    p.i[j] = pomo + su * (L[j] + 2.5) + di * (T[j] * 0.86) + Vec3{0, 0, 0.7};
    p.m[j] = pomo + su * (L[j] + 2.5) + di * (T[j] * 0.72) + Vec3{0, 0, -1.7};
    p.u[j] = pomo + su * (L[j] + 1.0) + di * (T[j] * 0.62) + Vec3{0, 0, -3.1};
  }
  p.p0 = pomo + su * -2.0 + di * -2.5 + Vec3{0, 0, 2.3};
  p.p1 = pomo + su * 0.3 + di * -3.6 + Vec3{0, 0, 1.1};
  p.p2 = pomo + su * 2.3 + di * -3.0 + Vec3{0, 0, -0.1};
  const Vec3 centro = (p.n[0] + p.n[1] + p.n[2] + p.n[3]) * 0.25;
  p.verso = normale(gomito - centro);
  p.polso = pomo + su * -5.9 + Vec3{0, 0, 4.6};
  return p;
}

Posa fra(const Posa& a, const Posa& b, double u) {
  if (u <= 0) return a;
  Posa p;
  const Vec3 alza{0, -1.2 * std::sin(u * PI), 3.2 * std::sin(u * PI)};       // la mano si stacca, passa davanti e si posa
  const auto f = [&](const Vec3& x, const Vec3& y) { return mescola(x, y, u) + alza; };
  for (size_t j = 0; j < 4; ++j) { p.n[j] = f(a.n[j], b.n[j]); p.i[j] = f(a.i[j], b.i[j]); p.m[j] = f(a.m[j], b.m[j]); p.u[j] = f(a.u[j], b.u[j]); }
  p.p0 = f(a.p0, b.p0); p.p1 = f(a.p1, b.p1); p.p2 = f(a.p2, b.p2); p.polso = f(a.polso, b.polso);
  p.verso = normale(mescola(a.verso, b.verso, u));
  return p;
}

void fusi(std::vector<Fuso>& f, const Posa& p, const Abito& a) {
  static const double R[4] = {0.98, 1.02, 0.97, 0.86};
  // dalle parti lontane alle vicine: conta solo per le fusioni
  for (size_t j = 0; j < 4; ++j) {
    const auto parte = static_cast<Parte>(INDICE + j);
    f.push_back({p.m[j], p.u[j], R[j] * 0.92, R[j] * 0.80, parte, 2, 3});
    f.push_back({p.i[j], p.m[j], R[j] * 0.98, R[j] * 0.92, parte, 1, 2});
    f.push_back({p.n[j], p.i[j], R[j] * 1.10, R[j], parte, 0, 1});
  }
  for (size_t j = 0; j < 4; ++j) f.push_back({p.polso + (p.n[j] - p.n[1]) * 0.42, p.n[j], 1.75, R[j] * 1.22, DORSO});
  f.push_back({p.polso, (p.n[2] + p.n[3]) * 0.5 + Vec3{0, 0, 0.4}, 2.0, 1.35, DORSO});
  f.push_back({p.polso + (p.p0 - p.polso) * 0.12, p.p0, 1.85, 1.38, DORSO});                  // il monte del pollice
  f.push_back({p.p0, p.p1, 1.24, 1.05, POLLICE, 0, 1});
  f.push_back({p.p1, p.p2, 1.05, 0.84, POLLICE, 1, 2});
  const Vec3 v = p.verso;
  if (a.corsa) {                                   // il guanto da corsa copre il polso, sopra la manica
    f.push_back({p.polso - v * 0.6, p.polso + v * 6.2, 2.45, 3.45, POLSINO, 0, 6.8});
    f.push_back({p.polso + v * 5.0, p.polso + v * 38.0, 3.15, 6.4, MANICA, 5, 38});
  } else {                                         // guanto corto: si vede il polso, poi il polsino della giacca
    f.push_back({p.polso - v * 0.8, p.polso + v * 1.5, 2.30, 2.42, POLSINO, 0, 2.3});
    f.push_back({p.polso + v * 1.0, p.polso + v * 5.0, 2.18, 2.45, POLSO, 0, 4});
    f.push_back({p.polso + v * 4.2, p.polso + v * 38.0, 3.25, 6.8, MANICA, 4, 38});
  }
}

// quanto si fondono due pezzi vicini (cm); 0: resta lo spigolo
float fusione(std::uint8_t a, std::uint8_t b) {
  if (a == b) return a == DORSO ? 0.75f : 0.28f;
  const auto dito = [](std::uint8_t p) { return p >= INDICE && p <= MIGNOLO; };
  if ((a == DORSO && dito(b)) || (b == DORSO && dito(a))) return 0.42f;
  if ((a == DORSO && b == POLLICE) || (b == DORSO && a == POLLICE)) return 0.55f;
  return 0;
}
}  // namespace

Braccia::Braccia() : fondo_(static_cast<size_t>(LARGO) * ALTO, VUOTO_Z), g_(static_cast<size_t>(LARGO) * ALTO) {}
void Braccia::sgombra() { std::fill(fondo_.begin(), fondo_.end(), VUOTO_Z); }

void Braccia::disegna(Tela& t, const Presa& q, const Abito& abito, const std::uint8_t* plancia) {
  std::vector<Fuso> tutti;
  Posa sx = sul_volante(q, -1), dx = sul_volante(q, 1);
  if (q.alla_leva > 0) dx = fra(dx, sulla_leva(q), dolce(q.alla_leva));
  fusi(tutti, sx, abito);
  const size_t meta = tutti.size();
  fusi(tutti, dx, abito);
  const double S = scala, TAGLIO = 0.16;           // chi guarda sta un po' più in alto: ciò che è vicino scende
  const Vec3 scossa{q.scossa_x, q.scossa_y, 0};
  int x0 = LARGO, x1 = -1, y0 = ALTO, y1 = -1;
  struct Quadro { int x0, y0, x1, y1; };
  std::vector<Quadro> dove(tutti.size());
  std::vector<Fuso> px(tutti);                     // in pixel, con la prospettiva
  for (size_t i = 0; i < tutti.size(); ++i) {
    Fuso& f = px[i];
    const auto proietta = [&](const Vec3& p, double& r) {
      const double v = 1 + std::max(-0.1, p.z * 0.0105);                                  // più vicino, più grande
      const Vec3 c{p.x * S, (p.y + p.z * TAGLIO) * S, p.z * S};
      r *= S * v;
      return c + scossa;
    };
    f.a = proietta(f.a, f.ra); f.b = proietta(f.b, f.rb);
    Quadro& b = dove[i];
    b.x0 = std::max(0, static_cast<int>(std::min(f.a.x - f.ra, f.b.x - f.rb)) - 1); b.x1 = std::min(LARGO - 1, static_cast<int>(std::max(f.a.x + f.ra, f.b.x + f.rb)) + 1);
    b.y0 = std::max(0, static_cast<int>(std::min(f.a.y - f.ra, f.b.y - f.rb)) - 1); b.y1 = std::min(ALTO - 1, static_cast<int>(std::max(f.a.y + f.ra, f.b.y + f.rb)) + 1);
    if (b.x0 > b.x1 || b.y0 > b.y1) continue;
    x0 = std::min(x0, b.x0); x1 = std::max(x1, b.x1); y0 = std::min(y0, b.y0); y1 = std::max(y1, b.y1);
  }
  if (x1 < x0 || y1 < y0) return;
  x0 = std::max(0, x0 - 4); y0 = std::max(0, y0 - 4); x1 = std::min(LARGO - 1, x1 + 14); y1 = std::min(ALTO - 1, y1 + 18);
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x) g_[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] = {VUOTO_Z, 0, 0, 1, 0, NIENTE, 0};

  const int FASCE = 10, alte = (y1 - y0) / FASCE + 1;
  // superficie di ogni fuso: la sfera che scorre fra i due capi, presa nel punto più vicino a chi guarda
  squadra_disegno().esegui(FASCE, [&](int fascia) {
    const int ya = y0 + fascia * alte, yb = std::min(y1, ya + alte - 1);
    for (size_t i = 0; i < px.size(); ++i) {
      const Fuso& f = px[i];
      const Quadro& b = dove[i];
      const Vec3 d = f.b - f.a;
      const double dr = f.rb - f.ra, A = d.x * d.x + d.y * d.y - dr * dr;
      for (int y = std::max(b.y0, ya); y <= std::min(b.y1, yb); ++y)
        for (int x = b.x0; x <= b.x1; ++x) {
          const double ox = x + 0.5 - f.a.x, oy = y + 0.5 - f.a.y;
          double s = 0, z = -1e9;
          const auto prova = [&](double u) {
            const double r = f.ra + u * dr, ax = ox - u * d.x, ay = oy - u * d.y, w = r * r - ax * ax - ay * ay;
            if (w < 0) return;
            if (const double h = f.a.z + u * d.z + std::sqrt(w); h > z) { z = h; s = u; }
          };
          if (A > 1) {
            const double B = ox * d.x + oy * d.y + f.ra * dr, Q = f.ra * f.ra - ox * ox - oy * oy + B * B / A;
            if (Q <= 0) continue;
            prova(std::clamp(B / A + d.z * std::sqrt(Q / (A * (A + d.z * d.z))), 0.0, 1.0));
            if (z < -1e8) { prova(0); prova(1); }
          } else for (int j = 0; j < 7; ++j) prova(j / 6.0);
          if (z < -1e8) continue;
          const size_t k = static_cast<size_t>(y) * LARGO + static_cast<size_t>(x);
          const float zc = static_cast<float>(z / S);
          if (zc <= fondo_[k]) continue;
          Punto& p = g_[k];
          const float fus = p.parte ? fusione(p.parte, f.parte) : 0;
          if (zc <= p.z - fus) continue;
          const double r = f.ra + s * dr;
          const float nx = static_cast<float>((ox - s * d.x) / r), ny = static_cast<float>((oy - s * d.y) / r), nz = static_cast<float>((z - f.a.z - s * d.z) / r);
          const auto chi = static_cast<std::uint8_t>(i);
          if (fus > 0 && zc < p.z + fus) {
            const float h = std::clamp(0.5f + 0.5f * (zc - p.z) / fus, 0.0f, 1.0f);
            p.nx += (nx - p.nx) * h; p.ny += (ny - p.ny) * h; p.nz += (nz - p.nz) * h;
            p.z = p.z + (zc - p.z) * h + fus * h * (1 - h);
            if (h > 0.5f) { p.s = static_cast<float>(s); p.fuso = chi; p.parte = f.parte; }
          } else p = {zc, nx, ny, nz, static_cast<float>(s), f.parte, chi};
        }
    }
  });

  // l'ombra delle braccia sulla plancia e sul volante, in basso a destra come la luce del parabrezza
  for (int y = y1; y >= y0; --y)
    for (int x = x1; x >= x0; --x) {
      const size_t k = static_cast<size_t>(y) * LARGO + static_cast<size_t>(x);
      if (g_[k].parte || (!plancia[k] && fondo_[k] < -1e5f)) continue;
      const auto copre = [&](int a, int b) { return x - a >= x0 && y - b >= y0 && g_[k - static_cast<size_t>(b) * LARGO - static_cast<size_t>(a)].parte != NIENTE; };
      const int scuro = copre(4, 7) ? 2 : copre(8, 13) && ((x + y) & 1) ? 1 : 0;
      if (scuro) { std::uint8_t& c = t.riga(y)[x]; c = static_cast<std::uint8_t>((c & 0xf0) | std::max(0, (c & 15) - scuro)); }
    }

  const Vec3 luce = normale(Vec3{-0.30, -0.80, 0.52});
  const auto a_quota = [&](int x, int y) { return x < x0 || x > x1 || y < y0 || y > y1 ? VUOTO_Z : std::max(g_[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)].z, fondo_[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)]); };
  // il dorso di ogni mano: origine al polso, lungo verso le nocche, largo verso l'indice; serve a disegnare il guanto
  struct Dorso { Vec3 o, lungo, largo; double l; const Posa* p; } mani[2];
  for (int m = 0; m < 2; ++m) {
    const Posa& q2 = m ? dx : sx;
    const Vec3 centro = (q2.n[0] + q2.n[1] + q2.n[2] + q2.n[3]) * 0.25, a = centro - q2.polso;
    const Vec3 lu = normale(a), la = normale((q2.n[0] - q2.n[3]) - lu * dot(q2.n[0] - q2.n[3], lu));
    mani[m] = {q2.polso, lu, la, norma(a), &q2};
  }
  squadra_disegno().esegui(FASCE, [&](int fascia) {
  for (int y = y0 + fascia * alte; y <= std::min(y1, y0 + (fascia + 1) * alte - 1); ++y)
    for (int x = x0; x <= x1; ++x) {
      const size_t k = static_cast<size_t>(y) * LARGO + static_cast<size_t>(x);
      const Punto& p = g_[k];
      if (!p.parte) continue;
      Vec3 n = normale(Vec3{p.nx, p.ny, p.nz});
      const Fuso &fu = px[p.fuso], &vero = tutti[p.fuso];
      const Vec3 asse = normale(fu.b - fu.a), cresta = normale(Vec3{0, 0, 1} - asse * asse.z, {0, -1, 0});       // `f`: angolo attorno all'asse, dalla cresta che guarda chi guida
      const double s = vero.s0 + (vero.s1 - vero.s0) * p.s, f = std::atan2(dot(n, nucleo::cross(asse, cresta)), dot(n, cresta));
      const Dorso& ma = mani[p.fuso >= meta];
      const Vec3 qui = Vec3{(x + 0.5 - q.scossa_x) / S, (y + 0.5 - q.scossa_y) / S - p.z * TAGLIO, p.z} - ma.o;
      const double lungo = dot(qui, ma.lungo) / ma.l, largo = dot(qui, ma.largo);       // 0 polso, 1 nocche; cm, l'indice di là
      Rampa ra = abito.guanto;
      double base = abito.chiaro_guanto, corsa = 5.2, lucido = 0.0, dritto = 0;      // `corsa`: ampiezza fra ombra e luce
      const double grana = a_caso(x - static_cast<int>(q.scossa_x), y, 21) - 0.5;
      switch (p.parte) {
        case MANICA: {
          ra = abito.manica; base = abito.chiaro_manica; corsa = 5.6;
          // pieghe: di traverso, più fitte e profonde vicino al polso, che si spostano girando attorno al braccio
          const double fondo_piega = std::exp(-(s - 5) / 14) * 0.55 + 0.16;
          const double w = std::sin(s * 1.55 + 1.3 * std::sin(f * 1.7 + s * 0.31) + 0.8 * std::sin(s * 0.63));
          n = normale(n + Vec3{0.1, -0.9, 0.2} * (w * fondo_piega));
          dritto = w < -0.72 ? -0.9 * fondo_piega * 2 : 0;
          if (abito.corsa) {
            if (std::fabs(f - 0.55) < 0.20) { ra = abito.fascia; base = abito.chiaro_fascia; }
            else if (std::fabs(f - 0.55) < 0.27) { ra = abito.dettaglio; base = abito.chiaro_dettaglio; }
            if (std::fabs(std::fabs(f - 0.55) - 0.31) < 0.018 && static_cast<int>(s * 3.2) % 2 == 0) dritto += 1.6;     // la cucitura della fascia
          } else {
            if (s < 6.4) { const double coste = std::sin(f * 26); base += 0.4; dritto = coste > 0.2 ? 0.7 : -0.9; if (s > 6.1) dritto = -1.8; }      // polsino a coste
            else if (std::fabs(f + 0.75) < 0.022) dritto -= 1.5;
            dritto += ((x + 2 * y) & 3) == 0 ? 0.35 : 0;                                 // la trama del tessuto
          }
          break;
        }
        case POLSINO:
          if (abito.corsa) {                       // guanto lungo: fascetta con la chiusura e bordo rifinito
            corsa = 5.0;
            if (s > 6.1) { ra = abito.fascia; base = abito.chiaro_fascia; }
            else if (s > 1.5 && s < 3.3) {
              ra = abito.dettaglio; base = abito.chiaro_dettaglio;
              if (s < 1.68 || s > 3.12) dritto = -1.8;
              if (f > 0.1 && f < 0.75) { ra = abito.fascia; base = abito.chiaro_fascia; if (f < 0.15 || f > 0.70) dritto = -2; }        // la linguetta
            } else dritto = std::sin(s * 5.5 + f * 2) * 0.5;
          } else {                                 // cinturino con l'automatico
            corsa = 4.6; lucido = 0.5; base += 0.3;
            if (s < 0.35 || s > 2.0) dritto = -1.5;
            const double bx = (s - 1.2) * 1.0, by = f * 2.2;
            if (const double b2 = bx * bx + by * by; b2 < 0.20) { ra = LEGNO; base = 11; corsa = 6; lucido = 2.5; } else if (b2 < 0.32) dritto = -2.2;
          }
          break;
        case POLSO: ra = LEGNO; base = 10.6; corsa = 4.6; dritto = std::sin(f * 9 + s) * 0.18; break;
        default: {
          const bool dito = p.parte >= INDICE && p.parte <= POLLICE, sopra = n.z > -0.1;
          double nocca = 9;                        // cm dalla nocca più vicina, contati sul dorso
          for (const Vec3& c : ma.p->n) nocca = std::min(nocca, std::hypot((dot(c - ma.o, ma.lungo) / ma.l - lungo) * ma.l * 0.8, dot(c - ma.o, ma.largo) - largo));
          lucido = abito.corsa ? 0.25 : 1.6;
          if (abito.corsa) {
            corsa = 5.0;
            if (p.parte != POLLICE && sopra && lungo > 0.70 && (!dito || s < 0.5)) {                       // il rinforzo imbottito sulle nocche
              ra = abito.dettaglio; base = abito.chiaro_dettaglio;
              if (lungo < 0.745) dritto = -2.2; else if (nocca > 0.62) dritto = -0.8; else dritto = 0.5;
            } else if (!dito && sopra && lungo > 0.12 && std::fabs(largo) < 2.4) {                          // dorso trapuntato a rombi
              const double u = lungo * ma.l * 0.9 + largo, v = lungo * ma.l * 0.9 - largo;
              if (std::fabs(std::fmod(u + 40, 1.3) - 0.65) < 0.09 || std::fabs(std::fmod(v + 40, 1.3) - 0.65) < 0.09) dritto = -1.3;
            } else if (dito && s > 0.55 && std::fabs(std::fabs(f) - 0.62) < 0.07) dritto = static_cast<int>(s * 14) % 2 ? -1.6 : -0.4;           // cuciture lungo le dita
            dritto += grana * 0.5;
          } else {
            corsa = 5.2;
            const auto pelle = [&](double orlo) {  // un'apertura: dentro la pelle della mano, attorno il bordo cucito
              if (orlo < 0.80) { ra = LEGNO; base = 10.8; corsa = 4.4; lucido = 0.2; dritto = orlo > 0.62 ? -1.4 : 0; }
              else dritto = orlo < 0.92 ? -2.0 : 1.1;
            };
            const double apertura = std::hypot((lungo - 0.33) / 0.25, largo / 1.25);
            if (!dito && sopra && apertura < 1.12) pelle(apertura);
            else if (sopra && p.parte != POLLICE && nocca < 0.60) pelle(nocca / 0.56);
            else if (dito && p.parte != POLLICE && s > 0.30 && s < 0.95 && std::fabs(f) < 0.75 && std::fabs(std::fmod(s * 7 + 9, 1.0) - 0.5) < 0.24 && std::fabs(std::fmod(f * 4.4 + 40.5, 1.0) - 0.5) < 0.26) dritto = -2.4;     // la foratura
            else if (!dito && sopra && lungo > 0.62) for (const double c : {-0.95, 0.10, 1.10}) if (std::fabs(largo - c) < 0.075) dritto = static_cast<int>(lungo * 40) % 2 ? -1.8 : -0.6;        // le tre cuciture
            if (dito && std::fabs(s - std::round(s)) < 0.10 && s > 0.5) dritto -= 0.7;                     // grinze dove il dito piega
          }
        }
      }
      const double nl = std::max(0.0, dot(n, luce)), alto = std::max(0.0, -n.y), verso = std::max(0.0, n.z);
      double v = base + corsa * (nl * 0.95 + alto * 0.22 + verso * 0.14 - 0.62) + dritto + grana * 0.35;
      if (lucido > 0) { const Vec3 h = normale(luce + Vec3{0, 0, 1}); const double c0 = std::max(0.0, dot(n, h)), c2 = c0 * c0, c4 = c2 * c2, c8 = c4 * c4; v += lucido * 2.6 * c8 * c8 * c2; }
      // occlusione: chi ha vicino qualcosa di più alto sta in ombra
      double chiuso = 0;
      static constexpr int D[8][2] = {{-3, 0}, {3, 0}, {0, -3}, {0, 3}, {-6, -4}, {6, -4}, {-5, 5}, {5, 5}};
      for (const auto& o : D) if (const float zz = a_quota(x + o[0], y + o[1]); zz > p.z + 0.12f) chiuso += std::min(1.0, (zz - p.z) * 0.9);
      v -= chiuso * 0.42;
      // contorno: scuro verso l'ombra, appena accennato verso la luce
      double bordo = 0;
      for (const auto& [ox, oy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
        const int a = x + ox, b = y + oy;
        if (a < x0 || a > x1 || b < y0 || b > y1) continue;
        const Punto& w = g_[static_cast<size_t>(b) * LARGO + static_cast<size_t>(a)];
        if (w.parte == NIENTE || w.z < p.z - 1.1f) bordo = std::max(bordo, oy < 0 || ox < 0 ? 1.7 : 3.0);
        else if (w.parte != p.parte && fusione(w.parte, p.parte) <= 0 && w.z > p.z) bordo = std::max(bordo, 2.6);
      }
      v -= bordo;
      t.riga(y)[x] = tono(ra, static_cast<float>(std::clamp(v, 0.4, 14.6)), x, y);
    }
  });
}

}  // namespace grafica
