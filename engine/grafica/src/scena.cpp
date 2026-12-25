#include "grafica/scena.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "grafica/cielo.hpp"
#include "grafica/squadra.hpp"

namespace grafica {

using namespace nucleo;

void Foglio::mipmappe() {
  while ((w >> mip.size()) >= 8 && (h >> mip.size()) >= 8) {
    const int l = static_cast<int>(mip.size()), ww = w >> l, hh = h >> l, wp = w >> (l - 1);
    const auto& a = mip.back();
    std::vector<std::uint16_t> b(static_cast<size_t>(ww * hh));
    for (int y = 0; y < hh; ++y)
      for (int x = 0; x < ww; ++x) {
        const std::uint16_t q[4] = {a[static_cast<size_t>(2 * y * wp + 2 * x)], a[static_cast<size_t>(2 * y * wp + 2 * x + 1)],
                                    a[static_cast<size_t>((2 * y + 1) * wp + 2 * x)], a[static_cast<size_t>((2 * y + 1) * wp + 2 * x + 1)]};
        int meglio = 0, voti = 0;
        for (int i = 0; i < 4; ++i) { int c = 0; for (int j = 0; j < 4; ++j) c += (q[j] >> 8) == (q[i] >> 8); if (c > voti) { voti = c; meglio = i; } }
        if (q[meglio] == VUOTO) { b[static_cast<size_t>(y * ww + x)] = VUOTO; continue; }
        int s = 0, c = 0;
        for (int j = 0; j < 4; ++j) if ((q[j] >> 8) == (q[meglio] >> 8)) { s += q[j] & 255; ++c; }
        int tono = s / c;
        if (((q[meglio] >> 12) & 7) == LUCIDO)     // una fuga sottile non sparisce: scurisce la vernice che la copre
          for (int j = 0; j < 4; ++j) if (q[j] != VUOTO && (q[j] >> 12) == OPACO && ((q[j] >> 8) & 15) == GRIGIO && (q[j] & 255) < 48) tono = tono * 4 / 5;
        b[static_cast<size_t>(y * ww + x)] = static_cast<std::uint16_t>((q[meglio] & 0xff00) | tono);
      }
    mip.push_back(std::move(b));
  }
}

void segna_vetri(Modello& m) {
  std::vector<bool> ha;
  for (const auto& f : m.fogli) ha.push_back(std::any_of(f.mip[0].begin(), f.mip[0].end(), [](std::uint16_t c) { return c != VUOTO && ((c >> 12) & 7) == CRISTALLO; }));
  for (auto& t : m.t) {
    t.vetro = false;
    if (!ha[t.foglio]) continue;
    const auto& f = m.fogli[t.foglio];
    const auto &a = m.v[t.a], &b = m.v[t.b], &c = m.v[t.c];
    const auto dove = [](float q, int n) { return std::clamp(static_cast<int>(q * static_cast<float>(n)), 0, n - 1); };
    const int x0 = dove(std::min({a.u, b.u, c.u}), f.w), x1 = dove(std::max({a.u, b.u, c.u}), f.w), y0 = dove(std::min({a.v, b.v, c.v}), f.h), y1 = dove(std::max({a.v, b.v, c.v}), f.h);
    for (int y = y0; y <= y1 && !t.vetro; ++y) for (int x = x0; x <= x1 && !t.vetro; ++x) { const auto q = f.mip[0][static_cast<size_t>(y * f.w + x)]; t.vetro = q != VUOTO && ((q >> 12) & 7) == CRISTALLO; }
  }
}

namespace {

constexpr int ATTR = 7;
constexpr double VICINO = 0.12;                    // m, piano di taglio
constexpr int FASCIA = 12;                         // righe per fascia

enum class Pittore : std::uint8_t { mondo, figura, modello, segno, ombra };

struct Vs { double x, y, z; double a[ATTR]; };     // assi camera: x destra, y alto, z avanti

struct TriS {
  double x[3], y[3];                               // schermo, in ordine di y
  float iz, izx, izy;                              // piano di 1/z, riferito a (rx, ry)
  float at[ATTR], ax[ATTR], ay[ATTR];
  int rx, ry, y0, y1;
  float inv_dist;                                  // 1 / distanza della camera dal piano del triangolo
  float vantaggio;                                 // piccolo favore nello z-buffer per ciò che sta appoggiato su altro
  float bias;                                      // scarto dell'ombra
  float ny;                                        // mondo: quanto guarda in alto
  Pittore che;
  Mat mat;
  float mezza;                                     // mezza carreggiata per le linee, 0 se non ce ne sono
  const void* trama;
  std::uint8_t luci;                               // modello: 1 stop, 2 retro, 4 fari
  std::uint8_t rado;                               // modello: punti disegnati su 64; 0 tutti
  bool fine;                                       // modello: si tiene il dettaglio anche di sbieco
  std::uint8_t finitura;                           // modello: della vernice
  std::uint8_t giro;                               // modello: 0 tutto, 1 tutto tranne i vetri, 2 solo i vetri
};

// La luce su una vernice che non è la lucida di tutti. grana: rumore attaccato alla lamiera, da -0,5 a 0,5.
float finita(int f, float li, float luce, float riflette, float ry, float ab, float orlo, bool notte, float grana) {
  const float cielo = std::clamp((ry + 0.02f) * 5, 0.0f, 1.0f), terra = std::clamp((-ry - 0.02f) * 3.2f, 0.0f, 1.0f), buio = terra * terra * (3 - 2 * terra);
  const float specchio = 2.4f + cielo * (-1.3f + 2.4f * std::min(1.0f, ry * 1.2f)) - buio * 3.4f, base = li * (0.45f + 0.55f * luce), colpo = ab > 0.95f ? 1.0f + 4.0f * (1 - std::exp((0.95f - ab) * 32)) : 0;
  const float largo = ab > 0.35f ? (ab - 0.35f) * (ab - 0.35f) * 7.5f : 0;      // un chiarore largo, dove il sole si spande invece di specchiarsi
  switch (f) {
    case 1: return base * (1.06f - 0.30f * orlo) + largo + specchio * riflette * (0.25f + 0.70f * orlo) + grana * (1.1f + 2.2f * std::clamp(ab + 0.35f, 0.0f, 1.0f) * luce) + (ab > 0.95f ? colpo * 0.7f : 0);      // metallizzata
    case 2: return base + specchio * riflette * (0.35f + 0.60f * orlo) + largo * 0.9f + 2.4f * orlo * (1 - orlo) * 1.6f + grana * 0.5f + colpo;                                                                        // perlata
    case 3: return (12.4f - 10.5f * std::pow(orlo, 0.75f)) * (0.50f + 0.50f * luce) * (li / 8.4f) + specchio * riflette * 0.35f + grana * 0.7f + colpo * 0.9f;                                                         // cangiante
    case 4: return li * (0.40f + 0.60f * luce) + largo * 0.7f + (0.9f + cielo * 0.8f - buio * 1.7f) * riflette * (0.4f + 0.6f * orlo);                                                                                  // satinata
    case 5: return li * (0.34f + 0.66f * luce) + 0.35f * cielo * riflette;                                                                                                                                              // opaca
    default: return (notte ? 0.60f : 1.0f) * (li / 8.4f) * (ry > 0.12f ? 9.0f + 4.6f * ry : ry > -0.03f ? 14.6f : ry > -0.30f ? 2.2f - ry * 6 : 4.8f + ry * 2.5f) + colpo;                                             // cromata
  }
}

struct Lotto {                                     // l'uscita di un lavoro: triangoli e indici per fascia
  std::vector<TriS> tri;
  std::vector<std::vector<std::uint32_t>> fasce;
  void apri(int n) { tri.clear(); fasce.resize(static_cast<size_t>(n)); for (auto& f : fasce) f.clear(); }
};

struct Vista {                                     // la camera pronta all'uso
  Vec3 pos, d, a, v;
  double f, cx, cy;
  int x0, y0, x1, y1;
  Vec3 lati[4];                                    // normali dei piani laterali, in assi mondo, verso l'interno
  explicit Vista(const Camera& c) {
    pos = c.pos; d = c.q.ruota({1, 0, 0}); a = c.q.ruota({0, 1, 0}); v = c.q.ruota({0, 0, 1});
    f = c.focale(); cx = c.x + c.w / 2.0; cy = c.y + c.h * c.orizzonte;
    x0 = std::max(0, c.x); y0 = std::max(0, c.y); x1 = std::min(LARGO, c.x + c.w); y1 = std::min(ALTO, c.y + c.h);
    const double sx = (cx - x0) / f, dx = (x1 - cx) / f, su = (cy - y0) / f, giu = (y1 - cy) / f;
    lati[0] = normale(d + v * sx); lati[1] = normale(-d + v * dx); lati[2] = normale(-a + v * su); lati[3] = normale(a + v * giu);
  }
  bool vede(const Vec3& c, double r) const {
    const Vec3 q = c - pos;
    if (dot(q, v) < -r) return false;
    for (const auto& n : lati) if (dot(q, n) < -r) return false;
    return true;
  }
  Vs porta(const Vec3& p) const { const Vec3 q = p - pos; return {dot(q, d), dot(q, a), dot(q, v), {}}; }
};

// taglia sul piano vicino, proietta, prepara i piani degli attributi e distribuisce alle fasce
void emetti(Lotto& l, const Vista& w, const Vs* v, int na, TriS base) {
  Vs p[4];
  int n = 0;
  for (int i = 0; i < 3; ++i) {
    const Vs &a = v[i], &b = v[(i + 1) % 3];
    const bool ad = a.z >= VICINO, bd = b.z >= VICINO;
    if (ad) p[n++] = a;
    if (ad != bd) {
      const double t = (VICINO - a.z) / (b.z - a.z);
      Vs& q = p[n++];
      q.x = a.x + (b.x - a.x) * t; q.y = a.y + (b.y - a.y) * t; q.z = VICINO;
      for (int k = 0; k < na; ++k) q.a[k] = a.a[k] + (b.a[k] - a.a[k]) * t;
    }
  }
  if (n < 3) return;
  double sx[4], sy[4], iz[4];
  for (int i = 0; i < n; ++i) { iz[i] = 1 / p[i].z; sx[i] = w.cx + w.f * p[i].x * iz[i]; sy[i] = w.cy - w.f * p[i].y * iz[i]; }
  for (int k = 2; k < n; ++k) {
    int o[3] = {0, k - 1, k};
    const double minx = std::min({sx[o[0]], sx[o[1]], sx[o[2]]}), maxx = std::max({sx[o[0]], sx[o[1]], sx[o[2]]});
    const double miny = std::min({sy[o[0]], sy[o[1]], sy[o[2]]}), maxy = std::max({sy[o[0]], sy[o[1]], sy[o[2]]});
    if (maxx <= w.x0 || minx >= w.x1 || maxy <= w.y0 || miny >= w.y1) continue;
    const int y0 = std::max(w.y0, static_cast<int>(std::ceil(std::max(miny, -1e6) - 0.5))), y1 = std::min(w.y1, static_cast<int>(std::ceil(std::min(maxy, 1e6) - 0.5)));
    if (y0 >= y1) continue;
    const double e1x = sx[o[1]] - sx[o[0]], e1y = sy[o[1]] - sy[o[0]], e2x = sx[o[2]] - sx[o[0]], e2y = sy[o[2]] - sy[o[0]];
    const double det = e1x * e2y - e2x * e1y;
    if (std::fabs(det) < 1e-7) continue;
    TriS t = base;
    t.rx = std::clamp(static_cast<int>(std::max(minx, -1e6)), w.x0, w.x1); t.ry = y0; t.y0 = y0; t.y1 = y1;
    const double rx = t.rx + 0.5 - sx[o[0]], ry = t.ry + 0.5 - sy[o[0]];
    const auto piano = [&](double a, double b, double c, float& v0, float& dx, float& dy) {
      const double gx = ((b - a) * e2y - (c - a) * e1y) / det, gy = ((c - a) * e1x - (b - a) * e2x) / det;
      v0 = static_cast<float>(a + gx * rx + gy * ry); dx = static_cast<float>(gx); dy = static_cast<float>(gy);
    };
    piano(iz[o[0]], iz[o[1]], iz[o[2]], t.iz, t.izx, t.izy);
    for (int j = 0; j < na; ++j) piano(p[o[0]].a[j] * iz[o[0]], p[o[1]].a[j] * iz[o[1]], p[o[2]].a[j] * iz[o[2]], t.at[j], t.ax[j], t.ay[j]);
    std::sort(o, o + 3, [&](int i, int j) { return sy[i] < sy[j] || (sy[i] == sy[j] && sx[i] < sx[j]); });
    for (int i = 0; i < 3; ++i) { t.x[i] = sx[o[i]]; t.y[i] = sy[o[i]]; }
    l.tri.push_back(t);
    const auto id = static_cast<std::uint32_t>(l.tri.size() - 1);
    for (int b = (y0 - w.y0) / FASCIA; b <= (y1 - 1 - w.y0) / FASCIA; ++b) l.fasce[static_cast<size_t>(b)].push_back(id);
  }
}

}  // namespace

struct Scena::Interno {
  struct Gruppo { std::uint32_t da, a; Vec3 centro; double raggio; };
  std::vector<Vertice> v;
  std::vector<Triangolo> t;
  std::vector<Gruppo> gruppi;
  struct Pianta { Vec3 base; float largo, alto; const Figurina* fig; Vec3 lato; bool girevole; };
  std::vector<Pianta> piante;
  std::vector<std::vector<std::uint32_t>> per_cella;           // piante per cella, 30 x 30
  std::vector<Vec3> mulini;                                    // mozzo, asse
  std::vector<float> z = std::vector<float>(static_cast<size_t>(LARGO) * ALTO);
  std::vector<Lotto> lotti, lotti_auto, lotti_vetro;
  Lotto lotto_segni, lotto_ombre;
  std::vector<std::uint8_t> bagnato = std::vector<std::uint8_t>(static_cast<size_t>(LARGO) * ALTO, 0);      // 0 asciutto, fino a 127 lucido, oltre è una pozza
  std::vector<std::uint8_t> copia;
  std::vector<std::pair<float, std::uint32_t>> visti;
  // ombre: per ogni raggio di sole la quota più alta che incontra
  static constexpr int LM = 4096;
  static constexpr float MARGINE = 113;
  float passo = (static_cast<float>(LATO * CELLA) + 2 * MARGINE) / LM;
  std::vector<std::uint16_t> buio = std::vector<std::uint16_t>(static_cast<size_t>(LM) * LM, 0);      // (y + 1) * 512
  float kx = 0, kz = 0;                                        // spostamento per metro di quota
  Cielo cielo;

  void ombra_triangolo(const Vec3& a, const Vec3& b, const Vec3& c, const Figurina* f) {
    const Vec3 q[3] = {a, b, c};
    double x[3], y[3];
    for (int i = 0; i < 3; ++i) { x[i] = (q[i].x - q[i].y * kx + MARGINE) / passo - 0.5; y[i] = (q[i].z - q[i].y * kz + MARGINE) / passo - 0.5; }
    const double det = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (std::fabs(det) < 1e-9) return;
    const int x0 = std::max(0, static_cast<int>(std::ceil(std::min({x[0], x[1], x[2]})))), x1 = std::min(LM - 1, static_cast<int>(std::floor(std::max({x[0], x[1], x[2]}))));
    const int y0 = std::max(0, static_cast<int>(std::ceil(std::min({y[0], y[1], y[2]})))), y1 = std::min(LM - 1, static_cast<int>(std::floor(std::max({y[0], y[1], y[2]}))));
    for (int j = y0; j <= y1; ++j)
      for (int i = x0; i <= x1; ++i) {
        const double w1 = ((i - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (j - y[0])) / det, w2 = ((x[1] - x[0]) * (j - y[0]) - (i - x[0]) * (y[1] - y[0])) / det;
        if (w1 < 0 || w2 < 0 || w1 + w2 > 1) continue;
        if (f) {                                   // figurine: s e t dai pesi, con i vertici in ordine (0,1) (1,1) (1,0) oppure (0,1) (1,0) (0,0)
          const double s = f == nullptr ? 0 : (c.y > b.y + 1e-6 && b.y == a.y ? w1 + w2 : w1), tt = b.y == a.y ? 1 - w2 : 1 - w1 - w2;
          if (!f->leggi(static_cast<float>(s), static_cast<float>(tt), 2)) continue;
        }
        const double h = q[0].y + (q[1].y - q[0].y) * w1 + (q[2].y - q[0].y) * w2;
        auto& m = buio[static_cast<size_t>(j) * LM + static_cast<size_t>(i)];
        m = std::max(m, static_cast<std::uint16_t>(std::clamp((h + 1) * 512, 0.0, 65535.0)));
      }
  }
  bool sole(float sx, float sz, float y, float bias) const {
    const int i = static_cast<int>((sx + MARGINE) / passo), j = static_cast<int>((sz + MARGINE) / passo);
    if (i < 0 || j < 0 || i >= LM || j >= LM) return true;
    return static_cast<float>(buio[static_cast<size_t>(j) * LM + static_cast<size_t>(i)]) * (1.0f / 512) - 1 <= y + bias;
  }
};

Scena::~Scena() = default;

bool Scena::al_sole(const Vec3& p) const {
  return i_->sole(static_cast<float>(p.x - p.y * i_->kx), static_cast<float>(p.z - p.y * i_->kz), static_cast<float>(p.y), 0.4f);
}

// una lampada illumina ciò che ha davanti: tanto al centro del fascio, un poco intorno, e sempre meno lontano
struct Fascio { float x, y, z, dx, dy, dz, lx, ly, lz, forza, fino, largo, sopra, sotto, lontano; };
std::vector<Fascio> pronti(const std::vector<Faro>& fari) {
  std::vector<Fascio> r;
  const auto f = [](double v) { return static_cast<float>(v); };
  for (const Faro& q : fari)
    r.push_back({f(q.pos.x), f(q.pos.y), f(q.pos.z), f(q.dir.x), f(q.dir.y), f(q.dir.z), f(q.lato.x), f(q.lato.y), f(q.lato.z), q.forza, q.portata * 6, 1 / (q.largo * q.largo), 1 / (q.alto * q.alto), 1 / (q.alto * q.alto * 5), 1 / (q.portata * q.portata)});
  return r;
}
inline float illumina(const Fascio* f, size_t n, float x, float y, float z) {
  float t = 0;
  for (; n--; ++f) {
    const float lx = x - f->x, ly = y - f->y, lz = z - f->z, a = lx * f->dx + ly * f->dy + lz * f->dz;
    if (a < 0.1f || a > f->fino) continue;
    const float i = 1 / a, s = (lx * f->lx + ly * f->ly + lz * f->lz) * i, s2 = s * s, h2 = std::max(0.0f, (lx * lx + ly * ly + lz * lz) * i * i - 1 - s2);
    const float g = 1 + s2 * f->largo, v = 1 + h2 * (ly > a * f->dy ? f->sopra : f->sotto);
    t += f->forza / (g * g * v * v * (1 + a * a * f->lontano));
  }
  return t;
}
float Scena::fari_in(const Vec3& p) const { const auto f = pronti(aria.fari); return illumina(f.data(), f.size(), static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z)); }

void Scena::ridipingi(const Tavolozza& t) {
  tav_ = t;
  if (t.buio > 0.2f || !t.meteo.asciutto()) mix_ = miscele(t); else mix_ = {};
  vetri_ = miscele_vetro(t);
}
// il colore di sopra copre quello di sotto per k: a quarti, col retino a decidere fra un quarto e l'altro
std::uint8_t Scena::mesci(std::uint8_t sotto, std::uint8_t sopra, float k, int x, int y) const {
  const int q = static_cast<int>(k * 4 + retino(x + 1, y + 3));
  if (q <= 0 || mix_[0].empty()) return sotto;
  if (q >= 4) return sopra;
  return q == 1 ? mix_[0][static_cast<size_t>(sotto) * 256 + sopra] : q == 2 ? mix_[1][static_cast<size_t>(sotto) * 256 + sopra] : mix_[0][static_cast<size_t>(sopra) * 256 + sotto];
}

Scena::Scena(const Pista& p, const Percorso& via, const Tavolozza& tav) : i_(std::make_unique<Interno>()), tav_(tav), trame_(Trame::crea(p.scenario)) {
  ridipingi(tav);
  Interno& s = *i_;
  s.v = p.maglia.vertici;
  s.t = p.maglia.triangoli;
  s.mulini = p.mulini;
  {                                                // il mondo continua oltre la griglia: mare o prato fino all'orizzonte
    const float L = static_cast<float>(LATO * CELLA), R = 4200;
    const Mat m = p.scenario == 1 ? Mat::acqua : Mat::erba;
    const float gx[4] = {-R, 0, L, L + R};
    for (int j = 0; j < 3; ++j)
      for (int i = 0; i < 3; ++i) {
        if (i == 1 && j == 1) continue;
        const auto b = static_cast<std::uint32_t>(s.v.size());
        for (const auto& [x, z] : {std::pair{gx[i], gx[j]}, {gx[i], gx[j + 1]}, {gx[i + 1], gx[j + 1]}, {gx[i + 1], gx[j]}}) s.v.push_back({x, 0, z, 0, 1, 0, x, z});
        s.t.push_back({b, b + 1, b + 2, m, 0, 1, 0});
        s.t.push_back({b, b + 2, b + 3, m, 0, 1, 0});
      }
  }
  // gruppi: triangoli vicini, stessa cella
  const auto cella_di = [&](const Triangolo& q) {
    const float x = (s.v[q.a].x + s.v[q.b].x + s.v[q.c].x) / 3, z = (s.v[q.a].z + s.v[q.b].z + s.v[q.c].z) / 3;
    const int i = std::clamp(static_cast<int>(x / (CELLA / 2)), 0, LATO * 2 - 1), j = std::clamp(static_cast<int>(z / (CELLA / 2)), 0, LATO * 2 - 1);
    return (j / 2 * LATO + i / 2) * 4 + (j & 1) * 2 + (i & 1);
  };
  std::vector<std::pair<int, std::uint32_t>> ord(s.t.size());
  for (std::uint32_t i = 0; i < s.t.size(); ++i) ord[i] = {cella_di(s.t[i]) * 64 + static_cast<int>(s.t[i].mat), i};
  std::sort(ord.begin(), ord.end());
  std::vector<Triangolo> nuovi;
  nuovi.reserve(s.t.size());
  for (const auto& o : ord) nuovi.push_back(s.t[o.second]);
  s.t = std::move(nuovi);
  for (std::uint32_t i = 0; i < s.t.size();) {
    std::uint32_t j = i;
    Vec3 mn{1e9, 1e9, 1e9}, mx{-1e9, -1e9, -1e9};
    while (j < s.t.size() && j - i < 96 && ord[j].first / 64 == ord[i].first / 64) {
      for (const auto k : {s.t[j].a, s.t[j].b, s.t[j].c}) {
        const Vertice& q = s.v[k];
        mn = {std::min<double>(mn.x, q.x), std::min<double>(mn.y, q.y), std::min<double>(mn.z, q.z)};
        mx = {std::max<double>(mx.x, q.x), std::max<double>(mx.y, q.y), std::max<double>(mx.z, q.z)};
      }
      ++j;
    }
    s.gruppi.push_back({i, j, (mn + mx) * 0.5, norma(mx - mn) * 0.5 + 0.01});
    i = j;
  }
  // vegetazione: quella della pista, più cespugli e sassi sparsi sul prato libero, più i paletti nelle curve
  const auto pianta = [&](const Vec3& b, double largo, double alto, Fig f, std::uint32_t seme, bool girevole = true, const Vec3& lato = {1, 0, 0}) {
    s.piante.push_back({b, static_cast<float>(largo), static_cast<float>(alto), &trame_.fig[static_cast<size_t>(f)][seme % VARIANTI], lato, girevole});
  };
  for (const auto& q : p.sagome) {
    const bool cart = q.cosa == Arredo::cartello_sx || q.cosa == Arredo::cartello_dx;
    const Fig f = q.cosa == Arredo::palma ? Fig::palma : q.cosa == Arredo::cactus ? Fig::cactus : q.cosa == Arredo::albero ? Fig::albero : q.cosa == Arredo::cartello_sx ? Fig::freccia_sx : Fig::freccia_dx;
    pianta(q.base, q.largo, q.alto, f, q.seme / 3 + q.seme);
    if (cart) continue;
    for (std::uint32_t k = 0; k < 5; ++k) {        // un po' di sottobosco ai piedi
      const double a = a_caso(static_cast<int>(k), static_cast<int>(q.seme % 9973), 7) * 6.283, d = 1.5 + 5 * a_caso(static_cast<int>(k), static_cast<int>(q.seme % 9973), 8);
      pianta(q.base + Vec3{std::cos(a) * d, 0, std::sin(a) * d}, 1.9, 1.1, Fig::cespuglio, k + q.seme);
    }
  }
  struct Pianta_ { Vec3 b; double w, h; Fig f; std::uint32_t s; };
  std::vector<std::vector<Pianta_>> sparse(LATO);
  squadra_disegno().esegui(LATO, [&](int z) {
    for (int x = 0; x < LATO; ++x) {
      const bool vuota = p.cella(x, z) == 0;
      const int quante = p.scenario == 3 ? (vuota ? 7 : 3) : vuota ? 22 : 9;
      for (int k = 0; k < quante; ++k) {
        const double px = (x + a_caso(k, x * 31 + z, 1)) * CELLA, pz = (z + a_caso(k, x * 31 + z, 2)) * CELLA;
        Colpo c;
        if (!p.maglia.raggio({px, 90, pz}, {0, -1, 0}, 100, c) || c.mat != Mat::erba || c.n.y < 0.8) continue;
        const Vec3 b{px, 90 - c.t - 0.05, pz};
        const float h = a_caso(k, x * 31 + z, 3), g = 0.7f + 0.7f * a_caso(k, x * 31 + z, 4);
        const auto seme = static_cast<std::uint32_t>(h * 1000);
        if (h < 0.66f) sparse[static_cast<size_t>(z)].push_back({b, 1.8 * g, 1.1 * g, Fig::cespuglio, seme});
        else if (h < 0.90f) sparse[static_cast<size_t>(z)].push_back({b, 1.0 * g, 0.65 * g, Fig::sasso, seme});
        else if (vuota && p.scenario != 3) {       // un albero vero, lontano da ogni strada
          bool libera = true;
          for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) libera = libera && p.cella(x + i, z + j) == 0;
          if (libera) sparse[static_cast<size_t>(z)].push_back({b, (p.scenario == 0 ? 2.6 : p.scenario == 2 ? 5.5 : 7.0) * g, (p.scenario == 0 ? 4.6 : p.scenario == 2 ? 10.5 : 8.5) * g,
                                                                p.scenario == 0 ? Fig::cactus : p.scenario == 1 ? Fig::palma : Fig::albero, seme});
        }
      }
    }
  });
  for (const auto& r : sparse) for (const auto& q : r) pianta(q.b, q.w, q.h, q.f, q.s);
  for (size_t i = 0; i < via.via.size(); i += 6) {
    const PuntoVia& q = via.via[i];
    const bool curva = q.tipo == Tipo::curva_stretta || q.tipo == Tipo::curva_larga || q.tipo == Tipo::chicane;
    if (!curva || q.volo || q.a.y < 0.98) continue;
    for (const double l : {-1.0, 1.0}) {
      Colpo c;
      const Vec3 b = q.c + q.d * (l * (q.m + 0.9)) + Vec3{0, 1.5, 0};
      if (p.maglia.raggio(b, {0, -1, 0}, 3, c) && c.mat == Mat::erba) pianta(b + Vec3{0, -c.t, 0}, 0.14, 1.0, Fig::paletto, 0);
    }
  }
  s.per_cella.resize(LATO * LATO);
  for (std::uint32_t i = 0; i < s.piante.size(); ++i) {
    const auto& b = s.piante[i].base;
    s.per_cella[static_cast<size_t>(std::clamp(static_cast<int>(b.z / CELLA), 0, LATO - 1) * LATO + std::clamp(static_cast<int>(b.x / CELLA), 0, LATO - 1))].push_back(i);
  }
  // carta delle ombre
  s.kx = static_cast<float>(tav_.sole.x / tav_.sole.y); s.kz = static_cast<float>(tav_.sole.z / tav_.sole.y);
  if (tav_.coperto >= 0.5f) s.kx = s.kz = 0;       // sotto le nubi la luce viene dall'alto: e la stessa carta dice dove ci si ripara dalla pioggia
  const auto punto = [&](std::uint32_t i) { return Vec3{s.v[i].x, s.v[i].y, s.v[i].z}; };
  for (const auto& q : s.t) if (q.mat != Mat::erba && q.mat != Mat::acqua) s.ombra_triangolo(punto(q.a), punto(q.b), punto(q.c), nullptr);
  const Vec3 verso = normale({-tav_.sole.z, 0, tav_.sole.x});
  for (const auto& q : s.piante) {
    const Vec3 l = (q.girevole ? verso : q.lato) * (q.largo * 0.5), su{0, q.alto, 0};
    s.ombra_triangolo(q.base - l, q.base + l, q.base + l + su, q.fig);
    s.ombra_triangolo(q.base - l, q.base + l + su, q.base - l + su, q.fig);
  }
  s.cielo = Cielo::crea(tav_);
}

void Scena::disegna(Tela& tela, const Camera& cam, double tempo, const std::vector<Istanza>& auto_, const std::vector<Ombra>& ombre, const std::vector<Sbuffo>& sbuffi, const std::uint8_t* coperto) {
  Interno& s = *i_;
  const Vista w(cam);
  const int fasce = (w.y1 - w.y0 + FASCIA - 1) / FASCIA;
  const Vec3 sole = tav_.sole;
  const float ambiente = tav_.ambiente + aria.lampo * 0.55f, diretta = tav_.diretta / static_cast<float>(std::max(0.55, sole.y)) ;
  auto& sq = squadra_disegno();

  const bool tempi = std::getenv("STUNTS_TEMPI") != nullptr;
  std::clock_t orologio = std::clock();
  const auto segna = [&](const char* q) { if (tempi) { const auto o = std::clock(); std::fprintf(stderr, "  %s %.1f ms\n", q, 1000.0 * static_cast<double>(o - orologio) / CLOCKS_PER_SEC); orologio = o; } };

  // ---- 1. geometria del mondo ------------------------------------------------------------------------------------
  const int lavori = 40;
  // dal vicino al lontano: lo z-buffer scarta i pixel coperti prima di calcolarli
  s.visti.clear();
  for (std::uint32_t g = 0; g < s.gruppi.size(); ++g) if (w.vede(s.gruppi[g].centro, s.gruppi[g].raggio)) s.visti.push_back({static_cast<float>(norma(s.gruppi[g].centro - w.pos) - s.gruppi[g].raggio), g});
  std::sort(s.visti.begin(), s.visti.end());
  s.lotti.resize(static_cast<size_t>(lavori) + 1);
  if (aria.figure) {                               // le ombre di chi sta attorno alla pista: la sua sagoma, stesa a terra dalla parte opposta al sole
    s.lotto_ombre.apri(fasce);
    const Vec3 via_ = {-sole.x / std::max(0.25, sole.y), 0, -sole.z / std::max(0.25, sole.y)};
    const Vec3 dv = normale({w.d.x, 0, w.d.z}), verso = normale({-sole.z, 0, sole.x});
    for (const Cartone& c : *aria.figure) {
      if (c.ombra <= 0.02f) continue;
      const Vec3 piede{c.base.x + via_.x * c.terra, c.base.y - c.terra + 0.03, c.base.z + via_.z * c.terra};
      if (dot(piede - w.pos, piede - w.pos) > 90.0 * 90 || !w.vede(piede, c.alto * 2)) continue;
      const Vec3 la = (dot(verso, dv) < 0 ? -verso : verso) * (c.largo * 0.5), su = via_ * static_cast<double>(c.alto);
      const Vec3 p[4] = {piede - la, piede + la, piede + la + su, piede - la + su};
      const double st[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
      Vs q[3];
      for (int k = 0; k < 2; ++k) {
        const int id[3] = {0, k + 1, k + 2};
        for (int i = 0; i < 3; ++i) { q[i] = w.porta(p[id[i]]); q[i].a[0] = c.specchia ? 1 - st[id[i]][0] : st[id[i]][0]; q[i].a[1] = st[id[i]][1]; }
        TriS t{};
        t.che = Pittore::ombra; t.trama = c.f; t.vantaggio = 1.004f; t.bias = c.ombra; t.mezza = static_cast<float>(c.f->w) / c.largo;
        emetti(s.lotto_ombre, w, q, 2, t);
      }
    }
  }
  sq.esegui(lavori + 1, [&](int j) {
    Lotto& l = s.lotti[static_cast<size_t>(j)];
    l.apri(fasce);
    Vs q[3];
    if (j == lavori) {                             // vegetazione, cartelli e pale dei mulini
      const auto cartello = [&](const Vec3& b, const Vec3& lato, const Vec3& su, const Figurina* f, float luce = 1, bool specchia = false, bool acceso = false) {
        const Vec3 p[4] = {b - lato, b + lato, b + lato + su, b - lato + su};
        const double st[4][2] = {{0, 1}, {1, 1}, {1, 0}, {0, 0}};
        for (int k = 0; k < 2; ++k) {
          const int id[3] = {0, k + 1, k + 2};
          for (int i = 0; i < 3; ++i) { q[i] = w.porta(p[id[i]]); q[i].a[0] = specchia ? 1 - st[id[i]][0] : st[id[i]][0]; q[i].a[1] = st[id[i]][1]; }
          TriS t{};
          t.bias = 1 - luce; t.luci = acceso;
          t.che = Pittore::figura; t.trama = f; t.vantaggio = 1;
          t.mezza = static_cast<float>(f->w / (2 * norma(lato)));       // texel per metro
          emetti(l, w, q, 2, t);
        }
      };
      const Vec3 dv = normale({w.d.x, 0, w.d.z});
      for (int c = 0; c < LATO * LATO; ++c) {
        if (s.per_cella[static_cast<size_t>(c)].empty()) continue;
        const Vec3 m{(c % LATO + 0.5) * CELLA, 8, (c / LATO + 0.5) * CELLA};
        if (!w.vede(m, 60)) continue;
        for (const auto i : s.per_cella[static_cast<size_t>(c)]) {
          const auto& a = s.piante[i];
          const double dist = norma(a.base - w.pos);
          if (dist > 90 + a.alto * 260 || !w.vede(a.base + Vec3{0, a.alto * 0.5, 0}, a.alto + a.largo)) continue;
          cartello(a.base, (a.girevole ? dv : a.lato) * (a.largo * 0.5), {0, a.alto, 0}, a.fig);
        }
      }
      if (aria.figure) for (const Cartone& c : *aria.figure) if (w.vede(c.base + Vec3{0, c.alto * 0.5, 0}, c.alto + c.largo)) cartello(c.base, dv * (c.largo * 0.5), {0, c.alto, 0}, c.f, c.luce, c.specchia, c.acceso);
      for (size_t i = 0; i + 1 < s.mulini.size(); i += 2) {
        const Vec3 &c = s.mulini[i], &asse = s.mulini[i + 1];
        if (!w.vede(c, 12)) continue;
        for (int k = 0; k < 4; ++k) {
          const Quat g = Quat::asse(asse, tempo * 0.8 + k * PI / 2);
          const Vec3 su = g.ruota({0, 1, 0}), la = cross(su, asse);
          const Vec3 p[4] = {c + su * 1.2 - la * 0.2, c + su * 1.2 + la * 1.5, c + su * 9 + la * 1.5, c + su * 9 - la * 0.2};
          const double uv[4][2] = {{0, 0}, {1.7, 0}, {1.7, 7.8}, {0, 7.8}};
          const double lu = std::fabs(dot(asse, sole));
          for (int h = 0; h < 2; ++h) {
            const int id[3] = {0, h + 1, h + 2};
            for (int e = 0; e < 3; ++e) {
              q[e] = w.porta(p[id[e]]);
              q[e].a[0] = uv[id[e]][0]; q[e].a[1] = uv[id[e]][1]; q[e].a[2] = ambiente; q[e].a[3] = diretta * lu;
              q[e].a[4] = p[id[e]].x - p[id[e]].y * s.kx; q[e].a[5] = p[id[e]].z - p[id[e]].y * s.kz; q[e].a[6] = p[id[e]].y;
            }
            TriS t{};
            t.che = Pittore::mondo; t.mat = Mat::vela; t.trama = &trame_.di(Mat::vela); t.vantaggio = 1; t.bias = 2; t.inv_dist = 0.1f;
            emetti(l, w, q, 7, t);
          }
        }
      }
      return;
    }
    for (size_t g = s.visti.size() * static_cast<size_t>(j) / lavori; g < s.visti.size() * static_cast<size_t>(j + 1) / lavori; ++g) {
      const auto& r = s.gruppi[s.visti[g].second];
      for (std::uint32_t i = r.da; i < r.a; ++i) {
        const Triangolo& t = s.t[i];
        const Vertice* v[3] = {&s.v[t.a], &s.v[t.b], &s.v[t.c]};
        const Vec3 p0{v[0]->x, v[0]->y, v[0]->z}, p1{v[1]->x, v[1]->y, v[1]->z}, p2{v[2]->x, v[2]->y, v[2]->z};
        Vec3 n = cross(p1 - p0, p2 - p0);
        const double nn = norma(n);
        if (nn < 1e-9) continue;
        n = n / nn;
        double dist = dot(w.pos - p0, n);
        const double giro = dot(n, Vec3{v[0]->nx, v[0]->ny, v[0]->nz}) < 0 ? -1 : 1;       // la faccia buona è dalla parte delle normali
        const bool rovescio = dist * giro < 0;
        if (rovescio && !t.doppio) continue;
        bool avanti = false;
        for (int k = 0; k < 3; ++k) {
          const Vec3 pp{v[k]->x, v[k]->y, v[k]->z};
          q[k] = w.porta(pp);
          avanti = avanti || q[k].z > VICINO;
          Vec3 nv{v[k]->nx, v[k]->ny, v[k]->nz};
          if (rovescio) nv = -nv;
          q[k].a[0] = v[k]->u; q[k].a[1] = v[k]->v;
          q[k].a[2] = ambiente * (0.72 + 0.28 * nv.y);
          q[k].a[3] = diretta * std::max(0.0, dot(nv, sole));
          q[k].a[4] = pp.x - pp.y * s.kx; q[k].a[5] = pp.z - pp.y * s.kz; q[k].a[6] = pp.y;
        }
        if (!avanti) continue;
        TriS b{};
        b.che = Pittore::mondo; b.mat = t.mat;
        b.trama = &trame_.di(t.mat);
        const bool via = t.mat == Mat::asfalto || t.mat == Mat::terra || t.mat == Mat::ghiaccio || t.mat == Mat::neve;
        b.vantaggio = t.solido ? (via ? 1.0012f : 1.0f) : (t.mat == Mat::erba || t.mat == Mat::acqua) ? 0.9995f : 1.0022f;
        b.mezza = t.strada * 0.25f;
        b.inv_dist = static_cast<float>(1 / std::max(0.05, std::fabs(dist)));
        const double ny = std::fabs(n.y);
        b.ny = static_cast<float>(rovescio ? -giro * n.y : giro * n.y);
        b.bias = static_cast<float>(0.30 + 0.6 * std::min(4.0, std::sqrt(std::max(0.0, 1 - ny * ny)) / std::max(ny, 0.2)));
        emetti(l, w, q, 7, b);
      }
    }
  });
  contati_ = 0;
  for (const auto& l : s.lotti) contati_ += static_cast<int>(l.tri.size());

  segna("geometria");
  // ---- 2. le auto ------------------------------------------------------------------------------------------------
  s.lotti_auto.resize(auto_.size()); s.lotti_vetro.resize(auto_.size());
  sq.esegui(static_cast<int>(auto_.size()), [&](int j) {
    Lotto& l = s.lotti_auto[static_cast<size_t>(j)];
    l.apri(fasce); s.lotti_vetro[static_cast<size_t>(j)].apri(fasce);
    const Istanza& is = auto_[static_cast<size_t>(j)];
    const double luce = al_sole(is.pos + Vec3{0, 1.2, 0}) ? 1 : 0;
    std::vector<Vec3> pm(is.m->v.size()), nm(is.m->v.size());
    for (size_t i = 0; i < pm.size(); ++i) { const auto& v = is.m->v[i]; pm[i] = is.pos + is.q.ruota({v.x, v.y, v.z}); nm[i] = is.q.ruota({v.nx, v.ny, v.nz}); }
    for (const auto& t : is.m->t) {
      if (is.da_dentro && t.foglio >= INTERNO) continue;
      const std::uint32_t id[3] = {t.a, t.b, t.c};
      const Vec3 n = cross(pm[t.b] - pm[t.a], pm[t.c] - pm[t.a]);
      if (dot(w.pos - pm[t.a], n) <= 0) continue;
      Vs q[3];
      for (int k = 0; k < 3; ++k) {
        const auto& v = is.m->v[id[k]];
        q[k] = w.porta(pm[id[k]]);
        const Vec3 vista = normale(pm[id[k]] - w.pos), nn = nm[id[k]], rifl = vista - nn * (2 * dot(vista, nn));
        q[k].a[0] = v.u; q[k].a[1] = v.v;
        q[k].a[2] = ambiente * (0.70 + 0.30 * nn.y); q[k].a[3] = diretta * std::max(0.0, dot(nn, sole)) * luce;
        q[k].a[4] = rifl.y; q[k].a[5] = dot(rifl, sole) * luce; q[k].a[6] = 1 + dot(vista, nn);           // riflesso, abbaglio, bordo
      }
      TriS b{};
      b.che = Pittore::modello; b.trama = &is.m->fogli[t.foglio]; b.vantaggio = 1;
      b.luci = static_cast<std::uint8_t>((is.freni ? 1 : 0) | (is.retro ? 2 : 0) | (is.fari ? 4 : 0));
      b.rado = is.rado; b.fine = true; b.finitura = is.m->finitura;
      if (t.foglio == FODERA) b.giro = 1;
      if (t.vetro && !is.rado) { b.giro = 2; emetti(s.lotti_vetro[static_cast<size_t>(j)], w, q, 7, b); b.giro = 1; }
      emetti(l, w, q, 7, b);
    }
  });

  s.lotto_segni.apri(fasce);
  if (aria.segni)
    for (const Strisciata& g : *aria.segni) {
      if (g.forza <= 0.02f || dot(g.a - w.pos, g.a - w.pos) > 160.0 * 160 || !w.vede(g.a, 3)) continue;
      const Vec3 p[4] = {g.a - g.la, g.a + g.la, g.b + g.lb, g.b - g.lb};
      const double lungo = norma(g.b - g.a), uv[4][2] = {{-1, 0}, {1, 0}, {1, lungo}, {-1, lungo}};
      for (int h = 0; h < 2; ++h) {
        const int id[3] = {0, h + 1, h + 2};
        Vs q[3];
        for (int e = 0; e < 3; ++e) { q[e] = w.porta(p[id[e]]); q[e].a[0] = uv[id[e]][0]; q[e].a[1] = uv[id[e]][1] + g.metri; }
        TriS t{};
        t.che = Pittore::segno; t.vantaggio = 1.006f; t.mezza = g.forza;
        emetti(s.lotto_segni, w, q, 2, t);
      }
    }

  segna("auto");
  // ---- 3. pittura a fasce ----------------------------------------------------------------------------------------
  const float inv_f = static_cast<float>(1 / w.f), vis = 1 / tav_.visibilita, onda = static_cast<float>(tempo);
  const float sole_x = static_cast<float>(dot(sole, w.d)), sole_y = static_cast<float>(dot(sole, w.a)), sole_z = static_cast<float>(dot(sole, w.v)), alto_x = static_cast<float>(w.d.y),
              alto_y = static_cast<float>(w.a.y), alto_z = static_cast<float>(w.v.y);
  const auto velo = [&](std::uint8_t c, float z, int x, int y) {
    const float k = z * vis;
    if (k < 0.03f) return c;
    const float l = 16 * (1 - 1 / (1 + k * k * 0.9f + k * 0.35f)) + retino(x + 3, y + 5) - 0.5f;
    return tav_.foschia[static_cast<size_t>(l < 0 ? 0 : l > 16 ? 16 : static_cast<int>(l + 0.5f))][c];
  };
  const Clima& clima = aria.clima;
  const float* conca = conche().data();
  const float film = static_cast<float>(clima.film), zuppo = std::min(1.0f, film / 0.6f);
  const std::vector<Fascio> fasci = pronti(aria.fari);
  const Fascio* fa = fasci.data();
  const size_t nf = fasci.size();
  const bool lampade = nf > 0, piove_ = clima.film > 0 && !mix_[0].empty(), neve = clima.neve > 0, sabbia = clima.sabbia > 0, notte = tav_.buio > 0.6f;
  const float spento = notte ? 0.42f + aria.lampo * 0.5f : 1.0f, riflette = notte ? 0.38f + aria.lampo * 0.6f : tav_.coperto > 0.5f ? 0.8f : 1.0f;      // le figurine e i riflessi sulla vernice, senza il sole
  const float px_ = static_cast<float>(w.pos.x), py_ = static_cast<float>(w.pos.y), pz_ = static_cast<float>(w.pos.z);
  const auto al_punto = [&](int x, int y, float z) {   // la luce dei fari nel punto di mondo che sta sotto quel pixel
    const float rx = (static_cast<float>(x) + 0.5f - static_cast<float>(w.cx)) * inv_f * z, ry = (static_cast<float>(w.cy) - static_cast<float>(y) - 0.5f) * inv_f * z;
    return illumina(fa, nf, px_ + static_cast<float>(w.d.x) * rx + static_cast<float>(w.a.x) * ry + static_cast<float>(w.v.x) * z, py_ + static_cast<float>(w.d.y) * rx + static_cast<float>(w.a.y) * ry + static_cast<float>(w.v.y) * z,
                    pz_ + static_cast<float>(w.d.z) * rx + static_cast<float>(w.a.z) * ry + static_cast<float>(w.v.z) * z);
  };
  const auto fascia = [&](const Lotto* lotti, size_t quanti, int b) {
    const int by0 = w.y0 + b * FASCIA, by1 = std::min(w.y1, by0 + FASCIA);
    for (size_t il = 0; il < quanti; ++il) {
      const Lotto& l = lotti[il];
      for (const std::uint32_t id : l.fasce[static_cast<size_t>(b)]) {
        const TriS& t = l.tri[id];
        for (int y = std::max(by0, t.y0); y < std::min(by1, t.y1); ++y) {
          const double yy = y + 0.5;
          const auto lato = [&](int i, int j) { return t.y[j] > t.y[i] ? t.x[i] + (t.x[j] - t.x[i]) * (yy - t.y[i]) / (t.y[j] - t.y[i]) : t.x[i]; };
          double xa = lato(0, 2), xb = yy < t.y[1] ? lato(0, 1) : lato(1, 2);
          if (xa > xb) std::swap(xa, xb);
          const int x0 = std::max(w.x0, static_cast<int>(std::ceil(std::max(xa, -10.0) - 0.5))), x1 = std::min(w.x1, static_cast<int>(std::ceil(std::min(xb, 5000.0) - 0.5)));
          if (x0 >= x1) continue;
          std::uint8_t* out = tela.riga(y);
          float* zb = s.z.data() + static_cast<size_t>(y) * LARGO;
          std::uint8_t* bg = s.bagnato.data() + static_cast<size_t>(y) * LARGO;
          const float dy = static_cast<float>(y - t.ry);
          for (int x = x0; x < x1; ++x) {
            const float dx = static_cast<float>(x - t.rx);
            const float iz = t.iz + t.izx * dx + t.izy * dy, chiave = iz * t.vantaggio;
            if (chiave <= zb[x]) continue;
            const float z = 1 / iz;
            const auto at = [&](int k) { return (t.at[k] + t.ax[k] * dx + t.ay[k] * dy) * z; };
            if (t.che == Pittore::segno) {         // la gomma lasciata per terra: scurisce ciò che c'è, e non ha spessore
              if (zb[x] <= 0 || iz > zb[x] * 1.02f) continue;
              const float u = at(0), v = at(1), bordo = 1 - u * u * u * u;
              const float grana = 0.75f + 0.5f * a_caso(static_cast<int>(u * 5 + 8), static_cast<int>(v * 9), 77);
              const float k = t.mezza * bordo * (z < 25 ? grana : 1.0f) * 4.6f / (1 + z * vis * 1.4f);
              out[x] = tono(out[x] >> 4, static_cast<float>(out[x] & 15) - k, x, y);
              continue;
            }
            if (t.che == Pittore::ombra) {
              if (zb[x] <= 0 || iz > zb[x] * 1.03f || !static_cast<const Figurina*>(t.trama)->leggi(at(0), at(1), z * inv_f * t.mezza)) continue;
              out[x] = tono(out[x] >> 4, static_cast<float>(out[x] & 15) * (1 - t.bias / (1 + z * vis)), x, y);
              continue;
            }
            std::uint8_t acqua_qui = 0;
            if (t.che == Pittore::mondo) {
              float u = at(0), v = at(1);
              const float imp = z * inv_f * std::sqrt(std::max(1.0f, z * t.inv_dist));
              if (t.mat == Mat::acqua) { u += onda * 0.35f + 0.25f * std::sin(v * 0.5f + onda); v += 0.25f * std::sin(u * 0.4f + onda * 1.3f); }
              const std::uint16_t q = static_cast<const Trama*>(t.trama)->leggi(u, v, imp);
              auto ra = static_cast<std::uint8_t>(q >> 8);
              float li = static_cast<float>(q & 255) * (1.0f / 16);
              if (t.mezza > 0 && t.mat == Mat::asfalto) {
                const float au = std::fabs(u), bordo = std::fabs(au - (t.mezza - 0.42f));
                float peso = 0;
                if (bordo < 0.075f + imp * 0.5f) peso = std::min(1.0f, 0.15f / std::max(imp, 0.15f));
                else if (au < 0.07f + imp * 0.5f) {
                  const float m = v - std::floor(v * 0.125f) * 8;
                  if (imp > 2) peso = 0.05f; else if (m < 3.6f) peso = std::min(1.0f, 0.14f / std::max(imp, 0.14f));
                } else if (au > 1.0f && au < 2.6f) li -= 0.4f;                    // gommatura delle traiettorie
                if (peso > 0) { ra = GRIGIO; li += (13.2f + (li - 5.4f) * 0.5f - li) * peso; }
              }
              float luce = at(2);
              const float d = at(3);
              if (d > 0.01f) {
                const float gx = (retino(x, y) - 0.5f) * 0.36f, gz = (retino(x + 5, y + 2) - 0.5f) * 0.36f;
                if (s.sole(at(4) + gx, at(5) + gz, at(6), t.bias)) luce += d;
              }
              if (lampade) luce = std::min(1.12f, luce + illumina(fa, nf, at(4) + at(6) * s.kx, at(6), at(5) + at(6) * s.kz));
              if (neve && t.ny > 0.8f && t.mat != Mat::tubo && t.mat != Mat::acqua) {
                // imbianca tutto ciò che guarda in alto; sulla strada chi è passato ha lasciato due solchi
                float w_ = std::min(1.0f, (t.ny - 0.8f) * 10);
                if (t.mat == Mat::erba) li = li * 0.40f + 9.6f;
                else {
                  if (t.mezza > 0) { const float au = std::fabs(u), so = std::max(0.0f, 1 - std::fabs(au - 1.8f) / 0.9f); w_ *= 0.94f - 0.62f * so; }
                  if (ra != GRIGIO && w_ > 0.4f) ra = GRIGIO;
                  li += (12.9f + (li - 6) * 0.45f - li) * w_;
                }
              } else if (sabbia && t.ny > 0.6f && fondo_di(t.mat) == Fondo::asfalto) {      // lingue di sabbia che attraversano la strada col vento
                const float n = rumore((at(4) + at(6) * s.kx) * 0.35f - onda * 3.1f, (at(5) + at(6) * s.kz) * 1.1f - onda * 2.2f, 4096, 71);
                const float k = (n - 0.52f) * 5;
                if (k > retino(x, y)) { ra = SUOLO; li = 8.5f + n * 3; } else li += 0.8f;
              } else if (piove_ && t.ny > 0.05f && t.mat != Mat::acqua) {
                const Fondo f = fondo_di(t.mat);
                const float su = std::min(1.0f, t.ny);
                const float velo_ = film * su * (t.mat == Mat::tubo ? 0.12f : 1.0f), piano = std::min(1.0f, (su - 0.985f) * (1 / 0.012f));      // come acqua_in
                float mm = velo_;
                if (piano > 0 && z < 160 && t.mat != Mat::tubo) {
                  const float Y = at(6), fx = (at(4) + Y * (s.kx + 0.37f)) * 5 + 8192, fz = (at(5) + Y * (s.kz + 0.61f)) * 5 + 8192;
                  const int ix = static_cast<int>(fx), iz_ = static_cast<int>(fz);
                  const auto in = [&](int a, int c) { return conca[((c & 511) << 9) | (a & 511)]; };
                  float c;
                  if (z > 26) c = in(ix, iz_);
                  else { const float a = fx - static_cast<float>(ix), e = fz - static_cast<float>(iz_), g = in(ix, iz_), h = in(ix, iz_ + 1); const float g2 = g + (in(ix + 1, iz_) - g) * a, h2 = h + (in(ix + 1, iz_ + 1) - h) * a; c = g2 + (h2 - g2) * e; }
                  mm += piano * zuppo * c;
                }
                const float um = std::min(1.0f, mm / 0.35f), fonda = mm - velo_;
                li *= 1 - (f == Fondo::erba ? 0.10f : f == Fondo::terra ? 0.24f : 0.30f) * um;
                if (f == Fondo::asfalto || f == Fondo::duro) acqua_qui = static_cast<std::uint8_t>(fonda > 0.03f ? 128 + std::min(127.0f, 30 + fonda * 160) : 1 + um * 126);
                else if (f == Fondo::terra && fonda > 0.25f) acqua_qui = static_cast<std::uint8_t>(128 + std::min(100.0f, fonda * 80));
              }
              if (t.mat == Mat::acqua) {           // il cielo e il sole sull'acqua
                const float rx = (static_cast<float>(x) - static_cast<float>(w.cx)) * inv_f, ry = (static_cast<float>(w.cy) - static_cast<float>(y)) * inv_f, n = 1 / std::sqrt(1 + rx * rx + ry * ry);
                const float su = (rx * alto_x + ry * alto_y + alto_z) * n, h = (rx * sole_x + ry * sole_y + sole_z) * n - 2 * su * static_cast<float>(sole.y);
                li += 2.6f * (1 - std::min(1.0f, -su * 4)) + (h > 0.90f ? (h - 0.90f) * 70 * (li > 6.5f ? 1.0f : 0.25f) : 0);
              }
              if (ra == ARANCIO && li > 13.5f) luce = 1;                             // finestre e plafoniere accese
              out[x] = velo(tono(ra, li * luce, x, y), z, x, y);
            } else if (t.che == Pittore::figura) {
              const std::uint8_t c = static_cast<const Figurina*>(t.trama)->leggi(at(0), at(1), z * inv_f * t.mezza);
              if (!c) continue;
              if (t.luci) out[x] = velo(c, z, x, y);
              else if (lampade || notte) {
                const float lu = std::min(1.1f, spento + (lampade ? al_punto(x, y, z) : 0.0f));
                out[x] = velo(tono(c >> 4, static_cast<float>(c & 15) * lu, x, y), z, x, y);
              } else out[x] = t.bias > 0.02f ? velo(tono(c >> 4, static_cast<float>(c & 15) * (1 - t.bias), x, y), z, x, y) : velo(c, z, x, y);
            } else {
              if (t.rado && retino(x, y) * 64 > static_cast<float>(t.rado)) continue;
              const Foglio& f = *static_cast<const Foglio*>(t.trama);
              const float su = at(0), sv = at(1);
              const float passo_u = (std::fabs(t.ax[0] - su * t.izx) + std::fabs(t.ay[0] - su * t.izy)) * z * static_cast<float>(f.w),
                          passo_v = (std::fabs(t.ax[1] - sv * t.izx) + std::fabs(t.ay[1] - sv * t.izy)) * z * static_cast<float>(f.h);
              float pp = std::max(passo_u, passo_v) * 0.8f;
              if (t.fine) pp = std::max(std::min(passo_u, passo_v), std::max(passo_u, passo_v) * 0.4f) * 0.8f;      // una fuga dritta, sul foglio, può essere in diagonale: col dettaglio ridotto farebbe i denti
              size_t lv = 0;
              while (pp > 1.1f && lv + 1 < f.mip.size()) { pp *= 0.5f; ++lv; }
              const int fw = f.w >> lv, fh = f.h >> lv;
              const int px = std::clamp(static_cast<int>(su * static_cast<float>(fw)), 0, fw - 1), py = std::clamp(static_cast<int>(sv * static_cast<float>(fh)), 0, fh - 1);
              const std::uint16_t q = f.mip[lv][static_cast<size_t>(py * fw + px)];
              if (q == VUOTO) continue;
              auto ra = static_cast<std::uint8_t>((q >> 8) & 15);
              const int fin = (q >> 12) & 7;
              if (t.giro && (fin == CRISTALLO) != (t.giro == 2)) continue;
              float li = static_cast<float>(q & 255) * (1.0f / 16);
              const float luce = at(2) + at(3) + (lampade ? 0.9f * al_punto(x, y, z) : 0.0f);
              const float ry = at(4), ab = at(5), orlo = std::clamp(at(6), 0.0f, 1.0f);
              switch (fin) {
                case LUCIDO: {                     // vernice: il cielo sopra, l'orizzonte chiaro, la terra scura sotto
                  if (t.finitura && ra == VERNICE) { li = finita(t.finitura, li, luce, riflette, ry, ab, orlo, notte, lv == 0 ? a_caso(px, py, 7) - 0.5f : lv == 1 ? (a_caso(px, py, 7) - 0.5f) * 0.6f : 0); break; }
                  const float cielo_ = std::clamp((ry + 0.02f) * 5, 0.0f, 1.0f), terra_ = std::clamp((-ry - 0.02f) * 3.2f, 0.0f, 1.0f);
                  const float amb = 2.4f + cielo_ * (-1.3f + 2.4f * std::min(1.0f, ry * 1.2f)) - terra_ * terra_ * (3 - 2 * terra_) * 3.4f;
                  li = li * (0.45f + 0.55f * luce) + amb * riflette * (0.45f + 0.75f * orlo) + (ab > 0.95f ? 1.0f + 4.0f * (1 - std::exp((0.95f - ab) * 32)) : ab > 0.7f ? (ab - 0.7f) * 4 : 0);
                  break;
                }
                case CRISTALLO:
                  if (ra == GRIGIO || ra == ARANCIO || ra == BLU) { li = (notte ? 0.55f : 1.0f) * (ry > 0.05f ? 5.4f + 8.5f * std::min(1.0f, ry) + 2.0f * orlo : ry > -0.06f ? 11.0f : 2.6f - ry * 1.5f) + (ab > 0.95f ? 5.0f : 0.0f); break; }      // a specchio
                  li = li * (0.5f + 0.5f * luce) + (ry > 0.05f ? 1.6f + 6.5f * std::min(1.0f, ry) * (0.45f + orlo) : ry > -0.06f ? 5.0f : 0) * riflette + (ab > 0.96f ? (ab - 0.96f) * 150 : 0);
                  break;
                case CROMO: li = (notte ? 0.62f : 1.0f) * (ry > 0.1f ? 11 + 3 * ry : ry > -0.05f ? 14.5f : 3.5f - ry) + (ab > 0.93f ? 4.0f : 0.0f); break;
                case ACCESO: break;
                case STOP: li = (t.luci & 1) ? 13.0f + (li - 7) * 0.4f : (t.luci & 4) && tav_.buio > 0.2f ? 9.0f + (li - 7) * 0.5f : li * (0.5f + 0.5f * luce); break;
                case RETRO: li = (t.luci & 2) ? 15.0f : li * (0.5f + 0.5f * luce); break;
                case FARO: li = (t.luci & 4) ? 15.0f : li * (0.5f + 0.5f * luce) + (ry > 0.1f ? 2.0f : 0.0f); break;
                default: li *= 0.25f + 0.75f * luce;
              }
              if (t.rado && fin != STOP) { ra = VETRO; li = 5.5f + li * 0.62f; }
              if (t.giro == 2) {                   // di fronte si vede dentro, di taglio e nei riflessi no
                const float quanto_ = ra == CIELO ? 0.12f : ra == PRATO ? 0.56f : ra == SUOLO ? 0.80f : ra == VETRO ? 0.30f : 9.0f;      // chiari, fumé, scuri, di serie; gli altri non lasciano passare niente
                if (ra == PRATO) li *= 0.86f; else if (ra == SUOLO || ra == CHIOMA) li *= 0.70f;
                const float copre = std::clamp(quanto_ + 0.75f * orlo * orlo + (li - 6.0f) * 0.07f, ra == CIELO ? 0.06f : ra == PRATO ? 0.50f : ra == SUOLO ? 0.75f : 0.25f, 1.0f);
                const int quanto = static_cast<int>(copre * 4 + retino(x + 1, y + 3)), tn = std::clamp(static_cast<int>(li + retino(x, y)), 0, 15);
                if (quanto < 4) { if (quanto > 0) out[x] = vetri_[(static_cast<size_t>(quanto - 1) * 16 + static_cast<size_t>(tn)) * 256 + out[x]]; if (piove_) bg[x] = 0; zb[x] = chiave; continue; }
              }
              if (fin == CRISTALLO && ra != ARANCIO && ra != BLU && ra != GRIGIO && !t.rado) ra = ra == CHIOMA || ra == SUOLO ? GRIGIO : VETRO;
              out[x] = velo(tono(ra, li, x, y), z, x, y);
            }
            if (piove_) bg[x] = acqua_qui;
            zb[x] = chiave;
          }
        }
      }
    }
  };
  sq.esegui(fasce, [&](int b) {
    const int y0 = w.y0 + b * FASCIA, y1 = std::min(w.y1, y0 + FASCIA);
    for (int y = y0; y < y1; ++y) {
      float* zb = s.z.data() + static_cast<size_t>(y) * LARGO;
      std::fill_n(zb + w.x0, w.x1 - w.x0, 0.0f);
      if (coperto) { const std::uint8_t* m = coperto + static_cast<size_t>(y) * LARGO; for (int x = w.x0; x < w.x1; ++x) if (m[x]) zb[x] = 1e9f; }
    }
    if (piove_) for (int y = y0; y < y1; ++y) std::fill_n(s.bagnato.data() + static_cast<size_t>(y) * LARGO + w.x0, w.x1 - w.x0, std::uint8_t{0});
    fascia(s.lotti.data(), s.lotti.size(), b);
    fascia(&s.lotto_segni, 1, b);
    if (aria.figure) fascia(&s.lotto_ombre, 1, b);
    // ombre delle auto: ogni pixel di terreno guarda verso il sole e chiede se la scocca è in mezzo
    for (const Ombra& o : ombre) {
      const Vs c = w.porta(o.pos);
      const double r = o.mezza_l + 4;
      if (c.z < -r) continue;
      int ya = y0, yb = y1, xa = w.x0, xb = w.x1;
      if (c.z > r + 1) {
        const double k = w.f / (c.z - r);
        xa = std::max(xa, static_cast<int>(w.cx + w.f * c.x / c.z - r * k)); xb = std::min(xb, static_cast<int>(w.cx + w.f * c.x / c.z + r * k) + 1);
        ya = std::max(ya, static_cast<int>(w.cy - w.f * c.y / c.z - r * k)); yb = std::min(yb, static_cast<int>(w.cy - w.f * c.y / c.z + r * k) + 1);
      }
      const bool lux = al_sole(o.pos + Vec3{0, 1.2, 0});
      const Vec3 dd = o.q.antiruota(w.d), da = o.q.antiruota(w.a), dv = o.q.antiruota(w.v), p0 = o.q.antiruota(w.pos - o.pos), sl = o.q.antiruota(sole);
      const auto dentro = [&](const Vec3& p, double mw, double mh0, double mh1, double z0, double z1) {
        double t0 = 0, t1 = 60;
        const auto lastra = [&](double q, double d, double a, double e) {
          if (std::fabs(d) < 1e-9) return q >= a && q <= e;
          double ta = (a - q) / d, tb = (e - q) / d;
          if (ta > tb) std::swap(ta, tb);
          t0 = std::max(t0, ta); t1 = std::min(t1, tb);
          return t0 < t1;
        };
        return lastra(p.x, sl.x, -mw, mw) && lastra(p.y, sl.y, mh0, mh1) && lastra(p.z, sl.z, z0, z1);
      };
      for (int y = ya; y < yb; ++y) {
        const float* zb = s.z.data() + static_cast<size_t>(y) * LARGO;
        std::uint8_t* out = tela.riga(y);
        for (int x = xa; x < xb; ++x) {
          if (zb[x] <= 0 || zb[x] > 1e8f) continue;
          const double z = 1 / zb[x], px = (x + 0.5 - w.cx) / w.f, py = (w.cy - y - 0.5) / w.f;
          const Vec3 p = p0 + (dd * px + da * py + dv) * z;
          if (std::fabs(p.x) > 9 || std::fabs(p.z) > 11 || std::fabs(p.y) > 6) continue;
          double buio = 0;
          if (lux && (dentro(p, o.mezza_w, o.sotto, o.cintura, -o.mezza_l, o.mezza_l) || dentro(p, o.cab_w, o.cintura, o.tetto, o.cab_z0, o.cab_z1))) buio = 0.46;
          const double fx = std::max(0.0, std::fabs(p.x) - o.mezza_w * 0.80), fz = std::max(0.0, std::fabs(p.z) - o.mezza_l * 0.88), alza = std::max(0.0, o.sotto - p.y);
          const double ao = 0.62 * std::exp(-(fx * fx + fz * fz) * 7) * std::exp(-std::max(0.0, alza - 0.25) * 2.2);
          buio = std::max(buio, ao) + 0.25 * std::min(buio, ao);
          if (buio < 0.04) continue;
          const std::uint8_t c0 = out[x];
          out[x] = tono(c0 >> 4, static_cast<float>((c0 & 15) * (1 - buio)), x, y);
        }
      }
    }
    fascia(s.lotti_auto.data(), s.lotti_auto.size(), b);
  });

  segna("pittura");
  // ---- 4. cielo e sbuffi -----------------------------------------------------------------------------------------
  s.cielo.disegna(tela, s.z, w.pos, w.d, w.a, w.v, w.f, w.cx, w.cy, w.x0, w.y0, w.x1, w.y1, static_cast<int>(aria.lampo * 6));
  if (std::any_of(s.lotti_vetro.begin(), s.lotti_vetro.end(), [](const Lotto& l) { return !l.tri.empty(); })) sq.esegui(fasce, [&](int b) { fascia(s.lotti_vetro.data(), s.lotti_vetro.size(), b); });      // i vetri per ultimi: si vede attraverso, cielo compreso
  if (piove_) riflessi(tela, cam, tempo);
  segna("cielo");
  if (!sbuffi.empty()) {
    struct Sb { double x, y, r; float iz; const Sbuffo* s; };
    std::vector<Sb> v;
    for (const auto& q : sbuffi) {
      const Vs c = w.porta(q.pos);
      if (c.z < 0.6) continue;
      v.push_back({w.cx + w.f * c.x / c.z, w.cy - w.f * c.y / c.z, std::min(400.0, w.f * q.raggio / c.z), static_cast<float>(1 / c.z), &q});
    }
    std::sort(v.begin(), v.end(), [](const Sb& a, const Sb& b) { return a.iz < b.iz; });
    std::vector<float> chiaro(v.size(), 1.0f);     // la polvere e gli spruzzi di notte si vedono solo dove arriva una luce
    if (notte) for (size_t i = 0; i < v.size(); ++i) chiaro[i] = std::min(0.8f, 0.34f + 0.55f * fari_in(v[i].s->pos));
    sq.esegui(fasce, [&](int b) {
      const int y0 = w.y0 + b * FASCIA, y1 = std::min(w.y1, y0 + FASCIA);
      for (const Sb& q : v)
        for (int y = std::max(y0, static_cast<int>(q.y - q.r)); y < std::min(y1, static_cast<int>(q.y + q.r) + 1); ++y) {
          const double dy = (y + 0.5 - q.y) / q.r, m = 1 - dy * dy;
          if (m <= 0) continue;
          const double mz = std::sqrt(m) * q.r;
          for (int x = std::max(w.x0, static_cast<int>(q.x - mz)); x < std::min(w.x1, static_cast<int>(q.x + mz) + 1); ++x) {
            if (s.z[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] > q.iz * 1.02f) continue;
            const double dx = (x + 0.5 - q.x) / q.r, d = dx * dx + dy * dy;
            const float n = frattale(static_cast<float>(dx * 2.2 + 8), static_cast<float>(dy * 2.2 + 8), 64, q.s->seme, 2);
            const double cop = q.s->densita * (1 - d) * (0.35 + 1.3 * n);
            if (cop < 0.03 || (mix_[0].empty() && cop < retino(x, y))) continue;
            auto& sotto = tela.riga(y)[x];
            const std::uint8_t fumo = tono(q.s->rampa, static_cast<float>(q.s->livello + 2.6 * (n - 0.5) - dy * 2.4) * chiaro[static_cast<size_t>(&q - v.data())], x, y);
            sotto = mix_[0].empty() ? fumo : mesci(sotto, fumo, std::min(1.0f, static_cast<float>(cop)), x, y);
          }
        }
    });
  }
  precipitazioni(tela, cam, tempo);
}

// L'asfalto bagnato fa da specchio: per ogni pixel lucido si segue il raggio riflesso finché incontra qualcosa che sullo schermo c'è già,
// e se non incontra niente è cielo. Le pozze riflettono nitido, il velo d'acqua stira tutto in verticale.
void Scena::riflessi(Tela& tela, const Camera& cam, double tempo) {
  Interno& s = *i_;
  const Vista w(cam);
  s.copia.assign(tela.dati(), tela.dati() + static_cast<size_t>(LARGO) * ALTO);
  const float f = static_cast<float>(w.f), cx = static_cast<float>(w.cx), cy = static_cast<float>(w.cy), inv_f = 1 / f;
  const float dx = static_cast<float>(w.d.x), dy = static_cast<float>(w.d.y), dz = static_cast<float>(w.d.z), ax = static_cast<float>(w.a.x), ay = static_cast<float>(w.a.y), az = static_cast<float>(w.a.z),
              vx = static_cast<float>(w.v.x), vy = static_cast<float>(w.v.y), vz = static_cast<float>(w.v.z);
  const int istante = static_cast<int>(tempo * 14);
  const bool piove = aria.clima.pioggia > 0.5;
  squadra_disegno().esegui((w.y1 - w.y0 + 7) / 8, [&](int b) {
    for (int y = w.y0 + b * 8; y < std::min(w.y1, w.y0 + b * 8 + 8); ++y) {
      const std::uint8_t* bg = s.bagnato.data() + static_cast<size_t>(y) * LARGO;
      const float* zb = s.z.data() + static_cast<size_t>(y) * LARGO;
      std::uint8_t* out = tela.riga(y);
      std::uint8_t ultimo_c = 0;
      float ultimo_k = 0;
      for (int x = w.x0; x < w.x1; ++x) {
        if (!bg[x] || zb[x] <= 0 || zb[x] > 1e8f) continue;
        const bool pozza = bg[x] >= 128;
        const float z = 1 / zb[x], rx = (static_cast<float>(x) + 0.5f - cx) * inv_f, ry = (cy - static_cast<float>(y) - 0.5f) * inv_f, n = 1 / std::sqrt(1 + rx * rx + ry * ry);
        float ux = (dx * rx + ax * ry + vx) * n, uy = (dy * rx + ay * ry + vy) * n, uz = (dz * rx + az * ry + vz) * n;
        if (uy > -0.004f) continue;
        const float radente = 1 + uy, fr = radente * radente * radente * radente;
        const float lungo = z / n, px = static_cast<float>(w.pos.x) + ux * lungo, pz = static_cast<float>(w.pos.z) + uz * lungo, py = static_cast<float>(w.pos.y) + uy * lungo;
        uy = -uy;
        if (pozza) {                               // la pioggia ci fa i cerchi
          if (piove && z < 40) {
            const float onda = std::sin((rumore(px * 3.1f, pz * 3.1f, 4096, static_cast<std::uint32_t>(istante % 64)) - 0.5f) * 14);
            uy += onda * 0.05f; ux += onda * 0.03f;
          }
        } else {
          const float g = a_caso(static_cast<int>(std::floor(px * 14)), static_cast<int>(std::floor(pz * 14)), 5) - 0.5f;
          uy = std::max(0.01f, uy + g * 0.20f); ux += g * 0.02f;
        }
        if (!pozza && (x & 1) && x > w.x0 && bg[x - 1] && bg[x - 1] < 128) { if (ultimo_k > 0) out[x] = mesci(out[x], ultimo_c, ultimo_k, x, y); continue; }      // il velo d'acqua è sfocato: basta un raggio ogni due
        const float k = pozza ? std::min(0.92f, 0.34f + 0.75f * fr) * std::min(1.0f, static_cast<float>(bg[x] - 110) / 60) : (0.03f + 0.52f * fr) * static_cast<float>(bg[x]) / 127;
        ultimo_k = 0;
        if (k < 0.07f) continue;
        std::uint8_t c = 0;
        bool preso = false;
        float t = 0.35f + z * 0.02f;
        for (int i = 0, passi = pozza ? 11 : 6; i < passi; ++i, t *= pozza ? 1.62f : 2.3f) {
          const float qx = px + ux * t - static_cast<float>(w.pos.x), qy = py + uy * t - static_cast<float>(w.pos.y), qz = pz + uz * t - static_cast<float>(w.pos.z);
          const float cz = qx * vx + qy * vy + qz * vz;
          if (cz < 0.3f) break;
          const int sx = static_cast<int>(cx + f * (qx * dx + qy * dy + qz * dz) / cz), sy = static_cast<int>(cy - f * (qx * ax + qy * ay + qz * az) / cz);
          if (sx < w.x0 || sx >= w.x1 || sy < w.y0 || sy >= w.y1) break;
          const size_t id = static_cast<size_t>(sy) * LARGO + static_cast<size_t>(sx);
          const float zq = s.z[id];
          if (zq <= 0 || zq > 1e8f || s.bagnato[id]) continue;
          const float zs = 1 / zq;
          if (zs < cz && cz - zs < 0.6f + t * 0.55f) { c = s.copia[id]; preso = true; break; }
        }
        if (!preso) c = s.cielo.verso(ux, uy, uz);
        ultimo_c = c; ultimo_k = k;
        out[x] = mesci(out[x], c, k, x, y);
      }
    }
  });
}

// Pioggia, neve e sabbia: una scatola di gocce che si ripete attorno a chi guarda, ferme nel mondo. Chi corre se le vede venire incontro.
void Scena::precipitazioni(Tela& tela, const Camera& cam, double tempo) {
  Interno& s = *i_;
  const Vista w(cam);
  const Clima& c = aria.clima;
  if (mix_[0].empty()) return;
  const auto sulla = [&](int x, int y, float iz) { return x >= w.x0 && x < w.x1 && y >= w.y0 && y < w.y1 && s.z[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] < iz; };
  for (const Alone& q : aria.aloni) {              // il bagliore delle luci accese, più largo se l'aria è sporca
    const Vs p = w.porta(q.pos);
    if (p.z < 0.6) continue;
    const double x0 = w.cx + w.f * p.x / p.z, y0 = w.cy - w.f * p.y / p.z, r = std::clamp(w.f * q.raggio / p.z, 3.0, 90.0);
    const auto iz = static_cast<float>(1 / std::max(0.3, p.z - 0.45));
    if (!sulla(static_cast<int>(x0), static_cast<int>(y0), iz)) continue;
    for (int y = std::max(w.y0, static_cast<int>(y0 - r)); y < std::min(w.y1, static_cast<int>(y0 + r) + 1); ++y)
      for (int x = std::max(w.x0, static_cast<int>(x0 - r)); x < std::min(w.x1, static_cast<int>(x0 + r) + 1); ++x) {
        if (s.z[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] > 1e8f) continue;
        const double d = std::hypot(x + 0.5 - x0, y + 0.5 - y0) / r;
        if (d >= 1) continue;
        const float k = q.forza * static_cast<float>((1 - d) * (1 - d) * (d < 0.22 ? 2.2 : 1.0));
        std::uint8_t& c0 = tela.riga(y)[x];
        if (q.rampa == ROSSO) {                    // il rosso mescolato al nero passa per il marrone: qui si accendono punti di rosso puro, sempre più radi
          if (d < 0.22) c0 = tono(ROSSO, 8.0f + 4.0f * static_cast<float>(1 - d / 0.22), x, y);
          else if (k * 1.7f > retino(x, y)) c0 = tono(ROSSO, std::max(2.0f + 8.0f * k, static_cast<float>(c0 >> 4 == ROSSO ? c0 & 15 : 0)), x, y);
          continue;
        }
        c0 = mesci(c0, tinta(q.rampa, d < 0.22 ? 15 : 13), std::min(1.0f, k), x, y);
      }
  }
  if (!aria.precipita || (c.pioggia < 0.3 && c.neve <= 0 && c.sabbia <= 0)) return;
  const bool notte = tav_.buio > 0.6f;
  const float cielo_ = notte ? 0.30f + aria.lampo * 0.7f : 0.92f;
  const auto tratto = [&](const Vec3& p, const Vec3& coda, std::uint8_t rampa, float livello, float copre, int grosso) {
    Vs a = w.porta(p), b = w.porta(coda);
    if (a.z < 0.45 || b.z < 0.45) return;
    if (s.sole(static_cast<float>(p.x - p.y * s.kx), static_cast<float>(p.z - p.y * s.kz), static_cast<float>(p.y), 0.2f) == false) return;      // sotto un tetto non piove
    const double x0 = w.cx + w.f * a.x / a.z, y0 = w.cy - w.f * a.y / a.z, x1 = w.cx + w.f * b.x / b.z, y1 = w.cy - w.f * b.y / b.z;
    const double m = std::max({1.0, std::fabs(x1 - x0), std::fabs(y1 - y0)});
    if (m > 500 || std::max(x0, x1) < w.x0 || std::min(x0, x1) > w.x1 || std::max(y0, y1) < w.y0 || std::min(y0, y1) > w.y1) return;
    const float li = livello * std::min(1.0f, cielo_ + (aria.fari.empty() ? 0.0f : fari_in(p) * 0.9f)), iz = static_cast<float>(1 / a.z);
    const int n = static_cast<int>(m);
    for (int i = 0; i <= n; ++i) {
      const double q = static_cast<double>(i) / m;
      const int x = static_cast<int>(x0 + (x1 - x0) * q), y = static_cast<int>(y0 + (y1 - y0) * q);
      for (int j = 0; j < grosso * grosso; ++j) {
        const int xx = x + j % grosso, yy = y + j / grosso;
        if (sulla(xx, yy, iz)) tela.riga(yy)[xx] = mesci(tela.riga(yy)[xx], tono(rampa, li, xx, yy), copre * static_cast<float>(1 - 0.6 * q), xx, yy);
      }
    }
  };
  const auto sciame = [&](int quanti, const Vec3& v, double lato, double alto, double posa, std::uint32_t seme, auto&& f) {
    const Vec3 centro = w.pos + normale(Vec3{w.v.x, 0.001, w.v.z}) * (lato * 0.36);
    const auto avvolgi = [](double q, double m) { return q - std::floor(q / m) * m; };
    for (int i = 0; i < quanti; ++i) {
      const double hx = a_caso(i, 1, seme) * lato, hy = a_caso(i, 2, seme) * alto, hz = a_caso(i, 3, seme) * lato;
      const Vec3 p{centro.x - lato / 2 + avvolgi(hx + v.x * tempo - centro.x, lato), centro.y - alto / 2 + avvolgi(hy + v.y * tempo - centro.y, alto), centro.z - lato / 2 + avvolgi(hz + v.z * tempo - centro.z, lato)};
      f(i, p, p - (v - aria.corre) * posa);
    }
  };
  if (c.pioggia >= 0.3) {
    const double q = std::min(1.0, c.pioggia / 35);
    sciame(static_cast<int>(350 + 1900 * q), {c.vento.x, -6.5 - 2.5 * q, c.vento.z}, 22, 13, 0.016, 301, [&](int i, const Vec3& p, const Vec3& coda) { tratto(p, coda, VETRO, 12.5f, i % 3 ? 0.30f : 0.55f, 1); });
    const int schizzi = static_cast<int>(60 + 900 * q), ora = static_cast<int>(tempo * 24);      // e dove tocca rimbalza
    for (int i = 0; i < schizzi; ++i) {
      const int x = w.x0 + static_cast<int>(a_caso(i, ora, 311) * static_cast<float>(w.x1 - w.x0)), y = w.y0 + static_cast<int>(a_caso(i, ora, 312) * static_cast<float>(w.y1 - w.y0));
      const size_t id = static_cast<size_t>(std::min(y, w.y1 - 1)) * LARGO + static_cast<size_t>(std::min(x, w.x1 - 1));
      if (!s.bagnato[id] || s.z[id] <= 0 || s.z[id] > 1e8f || s.z[id] < 1.0f / 45) continue;
      const int g = std::clamp(static_cast<int>(s.z[id] * 16), 1, 5);
      const auto goccia = [&](int xx, int yy, float k) { if (sulla(xx, yy, 1e7f)) tela.riga(yy)[xx] = mesci(tela.riga(yy)[xx], tinta(VETRO, static_cast<int>(13 * cielo_)), k, xx, yy); };
      for (int j = 0; j < g; ++j) { goccia(x, y - j, 0.6f); if (g > 1) { goccia(x - 1 - j / 2, y - j, 0.35f); goccia(x + 1 + j / 2, y - j, 0.35f); } }
    }
  }
  if (c.neve > 0) sciame(2300, {c.vento.x, -1.5, c.vento.z}, 24, 12, 0.012, 321, [&](int i, const Vec3& p, const Vec3& coda) {
    const double dist = norma(p - w.pos);
    tratto(p + Vec3{std::sin(tempo * 1.7 + i) * 0.12, 0, std::cos(tempo * 1.3 + i * 2) * 0.12}, coda, GRIGIO, 15, 0.8f, dist < 3.5 ? 3 : dist < 7 ? 2 : 1);
  });
  if (c.sabbia > 0) sciame(1500, {c.vento.x, -0.4, c.vento.z}, 22, 9, 0.022, 331, [&](int i, const Vec3& p, const Vec3& coda) { tratto(p, coda, SUOLO, 11.5f, i % 2 ? 0.3f : 0.5f, 1); });
}

}  // namespace grafica
