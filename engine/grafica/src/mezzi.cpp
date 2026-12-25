#include "grafica/mezzi.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

namespace grafica {

using namespace nucleo;

namespace {
constexpr float PX = 32;                           // pixel per metro
constexpr std::pair<const char*, const char*> NOMI[MEZZI] = {{"ambulanza", "Ambulanza"}, {"autopompa", "Autopompa"}, {"attrezzi", "Carro attrezzi"}, {"tv", "Furgone della televisione"}, {"gelati", "Furgone dei gelati"},
                                                              {"pickup", "Pickup"}, {"corriera", "Corriera"}, {"taxi", "Taxi"}, {"trattore", "Trattore"}, {"roulotte", "Roulotte"}};
struct Tinta { Rampa r; float l; Finitura f = LUCIDO; };
struct Riquadro { char vista; float a0, b0, a1, b1; Tinta t; };      // vista: l lato (z, y), s sopra (x, z), d davanti, r dietro (x, y)
struct Parola { char vista; float a, b, alto; const char* testo; Tinta t; };
struct Blocco { std::vector<std::pair<float, float>> p; float x0, x1; };      // un profilo convesso (z, y) tirato in larghezza
struct Ruota_ { float z, r, x, l; };
struct Disegno_ {
  std::vector<Blocco> b;
  std::vector<Ruota_> ruote;
  Tinta base;
  std::vector<Riquadro> q;
  std::vector<Parola> s;
  Vec3 luce;
};
Blocco cassa(float z0, float z1, float y0, float y1, float x) { return {{{z0, y0}, {z1, y0}, {z1, y1}, {z0, y1}}, -x, x}; }

const char* glifo(char c) {                        // tre per cinque
  switch (c) {
    case 'A': return ".#.#.#####.##.#"; case 'B': return "##.#.###.#.###."; case 'C': return ".###..#..#...##"; case 'D': return "##.#.##.##.###."; case 'E': return "####..##.#..###"; case 'F': return "####..##.#..#..";
    case 'G': return ".###..#.##.#.##"; case 'I': return "###.#..#..#.###"; case 'L': return "#..#..#..#..###"; case 'M': return "#.#####.##.##.#"; case 'N': return "##.#.##.##.##.#"; case 'O': return "####.##.##.####";
    case 'P': return "##.#.###.#..#.."; case 'R': return "##.#.###.#.##.#"; case 'S': return ".###...#...###."; case 'T': return "###.#..#..#..#."; case 'U': return "#.##.##.##.####"; case 'V': return "#.##.##.##.#.#."; case 'X': return "#.##.#.#.#.##.#";
    case 'Z': return "###..#.#.#..###"; case '1': return ".#.##..#..#.###"; case '5': return "####..##...###."; case '8': return "####.#####.####"; case '3': return "##...#.#...###."; default: return "...............";
  }
}

struct Officina {
  Modello m;
  float lungo = 0, largo = 0, alto = 0;            // del foglio
  void dipingi(int f, float w, float h, const std::function<std::uint16_t(float, float, int, int)>& p) {
    Foglio& g = m.fogli[static_cast<size_t>(f)];
    g.w = std::max(8, static_cast<int>(w * PX)); g.h = std::max(8, static_cast<int>(h * PX));
    g.mip.assign(1, std::vector<std::uint16_t>(static_cast<size_t>(g.w * g.h)));
    for (int y = 0; y < g.h; ++y) for (int x = 0; x < g.w; ++x) g.mip[0][static_cast<size_t>(y * g.w + x)] = p((static_cast<float>(x) + 0.5f) / static_cast<float>(g.w) * w, (static_cast<float>(y) + 0.5f) / static_cast<float>(g.h) * h, x, y);
    g.mipmappe();
  }
  // un poligono con la sua normale; il disegno si legge proiettandolo sulla vista che la guarda in faccia
  void faccia(const std::vector<Vec3>& p, Vec3 n) {
    n = normale(n);
    const double ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
    const int f = ax >= ay && ax >= az ? (n.x > 0 ? 5 : 0) : ay >= az ? 1 : n.z > 0 ? 2 : 3;
    const auto da = static_cast<std::uint32_t>(m.v.size());
    for (const Vec3& q : p) {
      double u = 0, v = 0;
      if (f == 0 || f == 5) { u = (f == 5 ? lungo / 2 - q.z : q.z + lungo / 2) / lungo; v = 1 - q.y / alto; }
      else if (f == 1) { u = (q.x + largo / 2) / largo; v = 1 - (q.z + lungo / 2) / lungo; }
      else { u = (f == 2 ? largo / 2 - q.x : q.x + largo / 2) / largo; v = 1 - q.y / alto; }
      m.v.push_back({static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.z), static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z), static_cast<float>(u), static_cast<float>(v)});
    }
    const bool dritta = dot(cross(p[1] - p[0], p[2] - p[0]), n) > 0;
    for (std::uint32_t i = 1; i + 1 < p.size(); ++i) m.t.push_back({da, da + (dritta ? i : i + 1), da + (dritta ? i + 1 : i), static_cast<std::uint8_t>(f)});
  }
  void blocco(const Blocco& b) {
    Vec3 c;
    for (const auto& q : b.p) c += Vec3{0, q.second, q.first} * (1.0 / static_cast<double>(b.p.size()));
    for (const float x : {b.x0, b.x1}) { std::vector<Vec3> p; for (const auto& q : b.p) p.push_back({x, q.second, q.first}); faccia(p, {x == b.x0 ? -1.0 : 1.0, 0, 0}); }
    for (size_t i = 0; i < b.p.size(); ++i) {
      const auto &q = b.p[i], &r = b.p[(i + 1) % b.p.size()];
      const Vec3 a{0, q.second, q.first}, e{0, r.second, r.first}, d = e - a;
      Vec3 n{0, d.z, -d.y};
      if (dot(n, (a + e) * 0.5 - c) < 0) n = -n;
      faccia({{b.x0, a.y, a.z}, {b.x1, a.y, a.z}, {b.x1, e.y, e.z}, {b.x0, e.y, e.z}}, n);
    }
  }
  void ruota(const Ruota_& r) {
    constexpr int N = 14;
    for (const float s : {-1.0f, 1.0f}) {
      const auto da = static_cast<std::uint32_t>(m.v.size());
      const float xe = s * r.x, xi = s * (r.x - r.l);
      const auto v = [&](float x, float a, float rr, float nx, float u, float w) { const float c = std::cos(a), q = std::sin(a); m.v.push_back({x, r.r + q * rr, r.z + c * rr, nx, nx != 0 ? 0 : q, nx != 0 ? 0 : c, u, w}); };
      for (int i = 0; i <= N; ++i) { const float a = static_cast<float>(i) * 2 * static_cast<float>(PI) / N; v(xe, a, r.r, s, 0.25f + 0.249f * std::cos(a), 0.5f - 0.498f * std::sin(a)); v(xe, a, r.r, 0, 0.55f, static_cast<float>(i & 1)); v(xi, a, r.r, 0, 0.95f, static_cast<float>(i & 1)); }
      v(xe, 0, 0, s, 0.25f, 0.5f);
      const auto centro = static_cast<std::uint32_t>(m.v.size() - 1);
      const auto tri = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c, const Vec3& n) { const auto P = [&](std::uint32_t i) { return Vec3{m.v[i].x, m.v[i].y, m.v[i].z}; }; if (dot(cross(P(b) - P(a), P(c) - P(a)), n) < 0) std::swap(b, c); m.t.push_back({a, b, c, 4}); };
      for (std::uint32_t i = 0; i < N; ++i) {
        const std::uint32_t a = da + i * 3, b = a + 3;
        tri(centro, a, b, {s, 0, 0});
        const Vec3 n{0, m.v[a + 1].ny, m.v[a + 1].nz};
        tri(a + 1, a + 2, b + 1, n); tri(b + 1, a + 2, b + 2, n);
      }
    }
  }
};

const Tinta NERO_{GRIGIO, 2.5f, OPACO}, VETRO_{VETRO, 4.5f, CROMO}, BIANCO_{GRIGIO, 13.5f}, CROMATO{GRIGIO, 11, CROMO};

Disegno_ progetto(Mezzo q, std::uint32_t s) {
  const float a = a_caso(static_cast<int>(s & 0xffff), 1, 501);
  Disegno_ d;
  const auto furgone = [&](float l, float w, float h, const Tinta& t) {      // un furgone col muso corto: base di quattro mezzi
    d.base = t;
    const float z = l / 2;
    d.b = {{{{-z, 0.35f}, {z, 0.35f}, {z, 0.95f}, {z - 0.55f, 1.25f}, {-z, 1.25f}}, -w, w}, {{{-z, 1.25f}, {z - 0.55f, 1.25f}, {z - 1.25f, h}, {-z, h}}, -w * 0.97f, w * 0.97f}};
    d.ruote = {{z - 0.95f, 0.36f, w - 0.02f, 0.24f}, {-z + 0.95f, 0.36f, w - 0.02f, 0.24f}};
    d.q = {{'d', -w * 0.86f, 1.32f, w * 0.86f, h - 0.12f, VETRO_}, {'s', -w * 0.86f, z - 1.18f, w * 0.86f, z - 0.62f, VETRO_}, {'d', -w, 0.35f, w, 0.55f, NERO_}, {'d', -w * 0.92f, 0.68f, -w * 0.58f, 0.90f, {GRIGIO, 13, FARO}}, {'d', w * 0.58f, 0.68f, w * 0.92f, 0.90f, {GRIGIO, 13, FARO}}, {'d', -w * 0.45f, 0.66f, w * 0.45f, 0.90f, NERO_},
           {'l', z - 1.60f, 1.35f, z - 0.98f, h - 0.32f, VETRO_}, {'l', -z, 0.35f, z, 0.47f, NERO_}, {'r', -w, 0.35f, w, 0.52f, NERO_}, {'r', -w * 0.94f, 0.70f, -w * 0.78f, 1.10f, {ROSSO, 8, STOP}}, {'r', w * 0.78f, 0.70f, w * 0.94f, 1.10f, {ROSSO, 8, STOP}}, {'r', -0.015f, 0.55f, 0.015f, h - 0.1f, NERO_}, {'l', z - 1.72f, 0.5f, z - 1.70f, h - 0.15f, NERO_}, {'l', z - 0.90f, 0.5f, z - 0.88f, 1.30f, NERO_}};
  };
  switch (q) {
    case Mezzo::ambulanza:
      furgone(5.3f, 1.0f, 2.45f, BIANCO_);
      d.b.push_back(cassa(0.85f, 1.10f, 2.45f, 2.62f, 0.62f));
      for (const char v : {'l'}) { d.q.push_back({v, -2.65f, 1.00f, 2.65f, 1.20f, {ARANCIO, 9}}); d.q.push_back({v, -1.35f, 1.42f, -0.95f, 2.22f, {ROSSO, 9}}); d.q.push_back({v, -1.55f, 1.62f, -0.75f, 2.02f, {ROSSO, 9}}); d.q.push_back({v, -0.3f, 1.55f, 0.65f, 2.10f, {GRIGIO, 10}}); }
      d.q.push_back({'r', -0.9f, 1.5f, -0.1f, 2.15f, {GRIGIO, 9}}); d.q.push_back({'r', 0.1f, 1.5f, 0.9f, 2.15f, {GRIGIO, 9}}); d.q.push_back({'r', -1, 1.0f, 1, 1.2f, {ARANCIO, 9}});
      d.q.push_back({'l', 0.85f, 2.45f, 1.10f, 2.62f, {BLU, 13, ACCESO}}); d.q.push_back({'d', -0.62f, 2.45f, 0.62f, 2.62f, {BLU, 13, ACCESO}}); d.q.push_back({'r', -0.62f, 2.45f, 0.62f, 2.62f, {BLU, 13, ACCESO}});
      d.s = {{'d', -0.70f, 1.18f, 0.18f, "AMBULANZA", {ROSSO, 8}}, {'l', -0.35f, 0.62f, 0.26f, "SOCCORSO", {ROSSO, 8}}};
      d.luce = {0, 2.55, 0.97};
      break;
    case Mezzo::autopompa:
      d.base = {ROSSO, 8.5f};
      d.b = {cassa(1.35f, 3.4f, 0.55f, 2.75f, 1.22f), cassa(-3.4f, 1.25f, 0.55f, 2.95f, 1.22f), cassa(-3.3f, 2.2f, 3.12f, 3.32f, 0.36f), cassa(2.1f, 2.4f, 2.75f, 2.95f, 1.0f)};
      d.ruote = {{2.45f, 0.50f, 1.20f, 0.32f}, {-1.95f, 0.50f, 1.20f, 0.45f}};
      d.q = {{'d', -1.08f, 1.45f, 1.08f, 2.45f, VETRO_}, {'d', -1.22f, 0.55f, 1.22f, 0.80f, BIANCO_}, {'d', -1.08f, 0.88f, -0.70f, 1.15f, {GRIGIO, 13, FARO}}, {'d', 0.70f, 0.88f, 1.08f, 1.15f, {GRIGIO, 13, FARO}}, {'d', -0.55f, 0.88f, 0.55f, 1.25f, NERO_}, {'l', 2.45f, 1.45f, 3.22f, 2.40f, VETRO_}, {'l', 1.55f, 1.45f, 2.30f, 2.40f, VETRO_},
             {'l', -3.4f, 1.18f, 3.4f, 1.34f, BIANCO_}, {'l', -3.4f, 0.55f, 3.4f, 0.66f, NERO_}, {'l', 1.25f, 0.55f, 1.35f, 2.95f, NERO_}, {'r', -1.05f, 0.8f, 1.05f, 2.7f, {GRIGIO, 9, OPACO}}, {'r', -1.2f, 0.62f, -0.95f, 0.78f, {ROSSO, 9, STOP}}, {'r', 0.95f, 0.62f, 1.2f, 0.78f, {ROSSO, 9, STOP}}, {'l', -3.3f, 3.12f, 2.2f, 3.32f, CROMATO}, {'s', -0.36f, -3.3f, 0.36f, 2.2f, {GRIGIO, 5, OPACO}},
             {'l', 2.1f, 2.75f, 2.4f, 2.95f, {BLU, 13, ACCESO}}, {'d', -1, 2.75f, 1, 2.95f, {BLU, 13, ACCESO}}, {'r', -1, 2.96f, 1, 3.0f, {BLU, 13, ACCESO}}};
      for (int i = 0; i < 4; ++i) { const float z = -3.2f + 1.1f * static_cast<float>(i); d.q.push_back({'l', z, 1.45f, z + 0.96f, 2.62f, {GRIGIO, 10, OPACO}}); for (int k = 0; k < 8; ++k) d.q.push_back({'l', z, 1.45f + 0.146f * static_cast<float>(k), z + 0.96f, 1.48f + 0.146f * static_cast<float>(k), {GRIGIO, 6, OPACO}}); }
      for (int i = 0; i < 18; ++i) d.q.push_back({'s', -0.30f, -3.2f + 0.3f * static_cast<float>(i), 0.30f, -3.12f + 0.3f * static_cast<float>(i), {GRIGIO, 12}});
      d.s = {{'l', -0.9f, 2.68f, 0.20f, "VIGILI DEL FUOCO", BIANCO_}, {'d', -0.35f, 1.30f, 0.13f, "115", BIANCO_}};
      d.luce = {0, 2.85, 2.25};
      break;
    case Mezzo::attrezzi: {
      const Tinta t = a < 0.5f ? Tinta{ARANCIO, 11} : Tinta{VERDE, 7};
      d.base = t;
      d.b = {cassa(0.6f, 2.9f, 0.50f, 1.25f, 1.05f), {{{0.6f, 1.25f}, {2.0f, 1.25f}, {1.55f, 2.10f}, {0.6f, 2.10f}}, -0.98f, 0.98f}, cassa(-2.9f, 0.55f, 0.55f, 0.95f, 1.05f), {{{-2.4f, 0.95f}, {0.1f, 0.95f}, {-0.25f, 1.25f}, {-2.75f, 2.75f}, {-2.95f, 2.65f}}, -0.13f, 0.13f}, cassa(1.0f, 1.25f, 2.10f, 2.24f, 0.55f)};
      d.ruote = {{2.15f, 0.42f, 1.03f, 0.28f}, {-1.75f, 0.42f, 1.03f, 0.40f}};
      d.q = {{'d', -0.86f, 1.32f, 0.86f, 2.0f, VETRO_}, {'s', -0.86f, 1.6f, 0.86f, 1.95f, VETRO_}, {'l', 0.78f, 1.32f, 1.52f, 1.98f, VETRO_}, {'d', -0.55f, 0.72f, 0.55f, 1.12f, CROMATO}, {'d', -0.95f, 0.78f, -0.65f, 1.06f, {GRIGIO, 13, FARO}}, {'d', 0.65f, 0.78f, 0.95f, 1.06f, {GRIGIO, 13, FARO}}, {'d', -1.05f, 0.5f, 1.05f, 0.66f, CROMATO}, {'l', -2.9f, 0.55f, 0.55f, 0.70f, NERO_}, {'l', -2.95f, 1.0f, -0.4f, 2.8f, {GRIGIO, 5, OPACO}}, {'r', -1.0f, 0.6f, -0.78f, 0.85f, {ROSSO, 9, STOP}}, {'r', 0.78f, 0.6f, 1.0f, 0.85f, {ROSSO, 9, STOP}}, {'l', 1.0f, 2.10f, 1.25f, 2.24f, {ARANCIO, 14, ACCESO}}, {'d', -0.55f, 2.10f, 0.55f, 2.24f, {ARANCIO, 14, ACCESO}}};
      d.s = {{'l', 1.35f, 0.82f, 0.22f, "TRAINO", {t.r == ARANCIO ? GRIGIO : ARANCIO, t.r == ARANCIO ? 2.0f : 13.0f}}};
      break;
    }
    case Mezzo::tv:
      furgone(5.6f, 1.02f, 2.55f, {BLU, 5});
      d.b.push_back(cassa(-1.6f, -1.3f, 2.55f, 3.4f, 0.10f)); d.b.push_back({{{-2.3f, 3.25f}, {-1.4f, 3.1f}, {-0.9f, 3.9f}, {-1.2f, 4.3f}}, -0.7f, 0.7f});
      d.q.push_back({'l', -2.8f, 1.05f, 2.8f, 1.13f, BIANCO_}); d.q.push_back({'l', -2.5f, 3.0f, -0.8f, 4.3f, {GRIGIO, 13, OPACO}}); d.q.push_back({'s', -0.8f, -2.6f, 0.8f, -0.8f, {GRIGIO, 13, OPACO}}); d.q.push_back({'d', -0.8f, 3.0f, 0.8f, 4.3f, {GRIGIO, 13, OPACO}}); d.q.push_back({'r', -0.8f, 3.0f, 0.8f, 4.3f, {GRIGIO, 11, OPACO}});
      d.s = {{'l', -0.9f, 1.45f, 0.62f, "TV 8", BIANCO_}, {'l', -0.9f, 0.62f, 0.24f, "DIRETTA", {ARANCIO, 12}}};
      break;
    case Mezzo::gelati:
      furgone(4.9f, 0.98f, 2.45f, {GRIGIO, 14});
      d.q.push_back({'l', -2.45f, 0.47f, 2.45f, 1.0f, {ROSA, 11}}); d.q.push_back({'r', -1, 0.52f, 1, 1.0f, {ROSA, 11}}); d.q.push_back({'l', -1.6f, 1.35f, 0.35f, 2.05f, {GRIGIO, 4, OPACO}}); d.q.push_back({'l', -1.7f, 1.25f, 0.45f, 1.35f, {LEGNO, 10, OPACO}});
      for (int i = 0; i < 9; ++i) d.q.push_back({'l', -1.75f + 0.25f * static_cast<float>(i), 2.05f, -1.50f + 0.25f * static_cast<float>(i), 2.28f, i & 1 ? Tinta{GRIGIO, 14, OPACO} : Tinta{ROSSO, 9, OPACO}});
      d.b.push_back({{{-0.35f, 2.45f}, {0.35f, 2.45f}, {0.16f, 2.75f}, {-0.16f, 2.75f}}, -0.16f, 0.16f}); d.b.push_back({{{-0.34f, 2.75f}, {0.34f, 2.75f}, {0.22f, 3.15f}, {-0.22f, 3.15f}}, -0.34f, 0.34f});
      d.q.push_back({'l', -0.36f, 2.45f, 0.36f, 2.75f, {LEGNO, 9, OPACO}}); d.q.push_back({'l', -0.36f, 2.75f, 0.36f, 3.2f, {ROSA, 12}}); d.q.push_back({'d', -0.36f, 2.5f, 0.36f, 3.2f, {ROSA, 12}}); d.q.push_back({'r', -0.36f, 2.5f, 0.36f, 3.2f, {ROSA, 12}});
      d.s = {{'l', -0.6f, 0.60f, 0.30f, "GELATI", {GRIGIO, 14}}};
      break;
    case Mezzo::pickup: {
      const Tinta t = a < 0.3f ? Tinta{ROSSO, 6} : a < 0.6f ? Tinta{BLU, 7} : a < 0.8f ? Tinta{CEMENTO, 11} : Tinta{VERDE, 5};
      d.base = t;
      d.b = {{{{-2.6f, 0.52f}, {2.6f, 0.52f}, {2.6f, 1.00f}, {2.45f, 1.12f}, {-2.6f, 1.12f}}, -0.98f, 0.98f}, {{{-0.45f, 1.12f}, {1.35f, 1.12f}, {0.80f, 1.78f}, {-0.35f, 1.78f}}, -0.88f, 0.88f}};
      d.ruote = {{1.70f, 0.40f, 0.97f, 0.26f}, {-1.65f, 0.40f, 0.97f, 0.26f}};
      d.q = {{'l', -0.28f, 1.18f, 0.92f, 1.68f, VETRO_}, {'l', 0.28f, 1.12f, 0.36f, 1.70f, t}, {'d', -0.78f, 1.17f, 0.78f, 1.72f, VETRO_}, {'s', -0.78f, 0.84f, 0.78f, 1.30f, VETRO_}, {'r', -0.75f, 1.2f, 0.75f, 1.68f, VETRO_}, {'d', -0.60f, 0.72f, 0.60f, 1.0f, CROMATO}, {'d', -0.92f, 0.74f, -0.66f, 0.98f, {GRIGIO, 13, FARO}}, {'d', 0.66f, 0.74f, 0.92f, 0.98f, {GRIGIO, 13, FARO}}, {'d', -0.98f, 0.52f, 0.98f, 0.66f, CROMATO}, {'r', -0.98f, 0.52f, 0.98f, 0.66f, CROMATO},
             {'r', -0.95f, 0.72f, -0.80f, 1.02f, {ROSSO, 9, STOP}}, {'r', 0.80f, 0.72f, 0.95f, 1.02f, {ROSSO, 9, STOP}}, {'s', -0.84f, -2.5f, 0.84f, -0.55f, {GRIGIO, 3, OPACO}}, {'l', -2.6f, 0.80f, 2.6f, 0.87f, {CEMENTO, 13}}, {'l', -0.47f, 0.55f, -0.45f, 1.12f, NERO_}, {'l', 0.92f, 0.55f, 0.94f, 1.12f, NERO_}};
      break;
    }
    case Mezzo::corriera: {
      const Tinta t = a < 0.5f ? Tinta{ARANCIO, 12} : Tinta{BLU, 8};
      d.base = t;
      d.b = {{{{-5.4f, 0.40f}, {5.4f, 0.40f}, {5.4f, 1.5f}, {5.15f, 3.0f}, {-5.4f, 3.0f}}, -1.25f, 1.25f}};
      d.ruote = {{3.6f, 0.50f, 1.23f, 0.32f}, {-3.0f, 0.50f, 1.23f, 0.45f}};
      d.q = {{'l', -5.4f, 0.40f, 5.4f, 0.58f, NERO_}, {'l', -5.4f, 1.15f, 5.4f, 1.28f, {GRIGIO, 14}}, {'d', -1.1f, 1.45f, 1.1f, 2.6f, VETRO_}, {'d', -0.03f, 1.45f, 0.03f, 2.6f, t}, {'d', -1.1f, 0.75f, -0.75f, 1.05f, {GRIGIO, 13, FARO}}, {'d', 0.75f, 0.75f, 1.1f, 1.05f, {GRIGIO, 13, FARO}}, {'d', -0.9f, 2.66f, 0.9f, 2.92f, NERO_}, {'r', -1.0f, 1.6f, 1.0f, 2.5f, VETRO_}, {'r', -1.2f, 0.8f, -1.0f, 1.2f, {ROSSO, 9, STOP}}, {'r', 1.0f, 0.8f, 1.2f, 1.2f, {ROSSO, 9, STOP}}, {'l', 4.25f, 0.6f, 5.0f, 2.6f, VETRO_}, {'l', 4.60f, 0.6f, 4.64f, 2.6f, t}};
      for (int i = 0; i < 8; ++i) d.q.push_back({'l', -5.2f + 1.16f * static_cast<float>(i), 1.55f, -4.16f + 1.16f * static_cast<float>(i), 2.5f, VETRO_});
      d.s = {{'d', -0.75f, 2.71f, 0.16f, "PISTA", {ARANCIO, 13, ACCESO}}, {'l', -1.6f, 0.72f, 0.30f, "TIFOSI IN GITA", {t.r == ARANCIO ? GRIGIO : ARANCIO, t.r == ARANCIO ? 2.0f : 13.0f}}};
      break;
    }
    case Mezzo::taxi:
      d.base = {ARANCIO, 12};
      d.b = {{{{-2.4f, 0.35f}, {2.4f, 0.35f}, {2.4f, 0.75f}, {2.1f, 0.92f}, {-2.3f, 0.95f}, {-2.4f, 0.85f}}, -0.92f, 0.92f}, {{{-1.55f, 0.94f}, {1.05f, 0.92f}, {0.45f, 1.45f}, {-1.05f, 1.45f}}, -0.80f, 0.80f}, cassa(-0.45f, -0.20f, 1.45f, 1.62f, 0.32f)};
      d.ruote = {{1.45f, 0.33f, 0.91f, 0.22f}, {-1.45f, 0.33f, 0.91f, 0.22f}};
      d.q = {{'l', -1.10f, 1.0f, 0.55f, 1.38f, VETRO_}, {'l', -0.26f, 0.95f, -0.18f, 1.42f, d.base}, {'d', -0.70f, 0.98f, 0.70f, 1.40f, VETRO_}, {'s', -0.70f, 0.5f, 0.70f, 1.0f, VETRO_}, {'s', -0.70f, -1.5f, 0.70f, -1.1f, VETRO_}, {'r', -0.70f, 0.98f, 0.70f, 1.40f, VETRO_}, {'d', -0.86f, 0.55f, -0.58f, 0.74f, {GRIGIO, 13, FARO}}, {'d', 0.58f, 0.55f, 0.86f, 0.74f, {GRIGIO, 13, FARO}}, {'d', -0.5f, 0.55f, 0.5f, 0.74f, CROMATO}, {'d', -0.92f, 0.35f, 0.92f, 0.48f, CROMATO}, {'r', -0.92f, 0.35f, 0.92f, 0.48f, CROMATO}, {'r', -0.88f, 0.6f, -0.6f, 0.78f, {ROSSO, 9, STOP}}, {'r', 0.6f, 0.6f, 0.88f, 0.78f, {ROSSO, 9, STOP}}, {'d', -0.32f, 1.45f, 0.32f, 1.62f, {ARANCIO, 15, ACCESO}}, {'r', -0.32f, 1.45f, 0.32f, 1.62f, {ARANCIO, 15, ACCESO}}};
      for (int i = 0; i < 26; ++i) for (int k = 0; k < 2; ++k) if ((i + k) & 1) d.q.push_back({'l', -2.0f + 0.15f * static_cast<float>(i), 0.62f + 0.075f * static_cast<float>(k), -1.85f + 0.15f * static_cast<float>(i), 0.695f + 0.075f * static_cast<float>(k), NERO_});
      d.s = {{'d', -0.20f, 1.47f, 0.12f, "TAXI", {GRIGIO, 2, ACCESO}}};
      break;
    case Mezzo::trattore: {
      const Tinta t = a < 0.4f ? Tinta{ROSSO, 8} : a < 0.75f ? Tinta{VERDE, 7} : Tinta{BLU, 7};
      d.base = t;
      d.b = {{{{0.1f, 0.75f}, {2.0f, 0.75f}, {2.0f, 1.35f}, {0.1f, 1.50f}}, -0.36f, 0.36f}, cassa(-1.5f, 0.1f, 0.65f, 1.15f, 0.42f), cassa(-1.45f, 0.05f, 2.35f, 2.45f, 0.72f), cassa(-1.42f, -1.32f, 1.15f, 2.35f, 0.62f), cassa(-0.06f, 0.02f, 1.15f, 2.35f, 0.62f), cassa(1.25f, 1.33f, 1.40f, 2.15f, 0.04f), cassa(-1.0f, -0.55f, 1.15f, 1.55f, 0.24f)};
      d.ruote = {{-0.80f, 0.78f, 0.98f, 0.42f}, {1.55f, 0.42f, 0.78f, 0.24f}};
      d.q = {{'d', -0.30f, 0.82f, 0.30f, 1.30f, NERO_}, {'d', -0.34f, 1.10f, -0.20f, 1.25f, {GRIGIO, 13, FARO}}, {'d', 0.20f, 1.10f, 0.34f, 1.25f, {GRIGIO, 13, FARO}}, {'l', 0.3f, 0.85f, 1.6f, 1.15f, NERO_}, {'l', 1.25f, 1.52f, 1.33f, 2.15f, NERO_}, {'l', -1.42f, 1.2f, -1.32f, 2.35f, NERO_}, {'l', -0.06f, 1.55f, 0.02f, 2.35f, NERO_}, {'l', -1.0f, 1.16f, -0.55f, 1.55f, NERO_}, {'d', -0.62f, 1.55f, -0.55f, 2.35f, NERO_}, {'d', 0.55f, 1.55f, 0.62f, 2.35f, NERO_}, {'d', -0.54f, 1.55f, 0.54f, 2.33f, VETRO_}, {'r', -0.54f, 1.55f, 0.54f, 2.33f, VETRO_}};
      break;
    }
    default:                                       // roulotte
      d.base = CROMATO;
      d.b = {{{{-2.6f, 0.70f}, {-2.2f, 0.45f}, {2.2f, 0.45f}, {2.6f, 0.70f}, {2.6f, 1.75f}, {2.1f, 2.45f}, {-2.1f, 2.45f}, {-2.6f, 1.75f}}, -1.05f, 1.05f}, cassa(2.55f, 3.4f, 0.45f, 0.55f, 0.06f)};
      d.ruote = {{0.45f, 0.34f, 1.02f, 0.22f}, {-0.45f, 0.34f, 1.02f, 0.22f}};
      d.q = {{'l', -1.9f, 1.35f, -0.9f, 1.95f, VETRO_}, {'l', 1.0f, 1.35f, 2.0f, 1.95f, VETRO_}, {'l', -0.1f, 0.55f, 0.7f, 2.15f, {GRIGIO, 7}}, {'l', 0.05f, 1.45f, 0.55f, 2.0f, VETRO_}, {'d', -0.7f, 1.4f, 0.7f, 1.95f, VETRO_}, {'r', -0.7f, 1.4f, 0.7f, 1.95f, VETRO_}, {'l', -2.6f, 0.95f, 2.6f, 1.05f, {ROSSO, 8}}, {'r', -0.95f, 0.8f, -0.75f, 1.0f, {ROSSO, 9, STOP}}, {'r', 0.75f, 0.8f, 0.95f, 1.0f, {ROSSO, 9, STOP}}};
      for (int i = 0; i < 9; ++i) d.q.push_back({'l', -2.4f + 0.6f * static_cast<float>(i), 0.5f, -2.385f + 0.6f * static_cast<float>(i), 2.4f, {GRIGIO, 6}});
  }
  return d;
}
}  // namespace

const char* chiave(Mezzo m) { return NOMI[static_cast<size_t>(m)].first; }
const char* nome(Mezzo m) { return NOMI[static_cast<size_t>(m)].second; }
int mezzo(const std::string& k) { for (size_t i = 0; i < MEZZI; ++i) if (k == NOMI[i].first) return static_cast<int>(i); return -1; }

std::shared_ptr<const Modellino> modellino(Mezzo che, std::uint32_t seme) {
  const Disegno_ d = progetto(che, seme);
  Officina o;
  float zz = 0, xx = 0, yy = 0;
  for (const auto& b : d.b) { xx = std::max(xx, b.x1); for (const auto& p : b.p) { zz = std::max(zz, std::fabs(p.first)); yy = std::max(yy, p.second); } }
  for (const auto& r : d.ruote) xx = std::max(xx, r.x);
  o.lungo = zz * 2; o.largo = xx * 2; o.alto = yy;
  o.m.fogli.resize(6);
  const auto vista = [&](char v, float a, float b, bool gira) {      // a, b in metri nelle coordinate della vista
    Tinta t = d.base;
    float bordo = 9;
    for (const auto& q : d.q) if (q.vista == v && a >= q.a0 && a < q.a1 && b >= q.b0 && b < q.b1) { t = q.t; bordo = std::min({a - q.a0, q.a1 - a, b - q.b0, q.b1 - b}); }
    for (const auto& p : d.s) {
      if (p.vista != v) continue;
      const float u = p.alto / 5, lungo = u * 4 * static_cast<float>(std::char_traits<char>::length(p.testo));
      const float mezzo_ = v == 'l' ? p.a : p.a + lungo / 2, x = (gira ? mezzo_ - a : a - mezzo_) + lungo / 2, y = p.b + p.alto - b;      // il testo si legge sempre da sinistra
      if (x < 0 || x >= lungo || y < 0 || y >= p.alto) continue;
      const int c = static_cast<int>(x / u), r = static_cast<int>(y / u);
      if (c % 4 < 3 && glifo(p.testo[c / 4])[r * 3 + c % 4] == '#') t = p.t;
    }
    float l = t.l;
    if (t.f != ACCESO) { if (bordo < 0.035f) l *= 0.62f; if (v != 's') l += (b / o.alto - 0.5f) * 1.2f; if (v != 's' && b < 0.9f) l -= (0.9f - b) * 1.6f * a_caso(static_cast<int>(a * 14), static_cast<int>(b * 14), seme + 3); }      // un po' di fango in basso
    return texel(t.r, l, t.f);
  };
  o.dipingi(0, o.lungo, o.alto, [&](float x, float y, int, int) { return vista('l', x - o.lungo / 2, o.alto - y, true); });
  o.dipingi(5, o.lungo, o.alto, [&](float x, float y, int, int) { return vista('l', o.lungo / 2 - x, o.alto - y, false); });
  o.dipingi(1, o.largo, o.lungo, [&](float x, float y, int, int) { return vista('s', x - o.largo / 2, o.lungo / 2 - y, false); });
  o.dipingi(2, o.largo, o.alto, [&](float x, float y, int, int) { return vista('d', o.largo / 2 - x, o.alto - y, true); });
  o.dipingi(3, o.largo, o.alto, [&](float x, float y, int, int) { return vista('r', x - o.largo / 2, o.alto - y, false); });
  o.dipingi(4, 2, 1, [&](float x, float y, int, int) {
    if (x >= 1) return texel(GRIGIO, std::fmod(y * 4, 1.0f) < 0.4f ? 2.0f : 3.4f);
    const float dx = x - 0.5f, dy = y - 0.5f, r = std::sqrt(dx * dx + dy * dy) * 2, g = std::atan2(dy, dx);
    if (r > 0.62f) return texel(GRIGIO, r > 0.94f ? 2.0f : 3.2f);
    if (r > 0.56f) return texel(GRIGIO, 11, LUCIDO);
    if (r < 0.16f) return texel(GRIGIO, 9, LUCIDO);
    return texel(che == Mezzo::trattore ? ARANCIO : GRIGIO, std::cos(g * 8) > 0.35f ? 10.0f : 5.5f);
  });
  for (const auto& b : d.b) o.blocco(b);
  for (const auto& r : d.ruote) o.ruota(r);
  auto q = std::make_shared<Modellino>();
  q->m = std::move(o.m); q->lungo = o.lungo; q->largo = o.largo; q->alto = o.alto; q->lampeggia = d.luce;
  return q;
}

}  // namespace grafica
