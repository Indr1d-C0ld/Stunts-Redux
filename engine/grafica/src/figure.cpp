#include "grafica/figure.hpp"

#include <algorithm>
#include <cmath>

namespace grafica {
namespace {
constexpr float PI_ = 3.14159265f, LX = -0.52f, LY = 0.70f, LZ = 0.49f;      // la luce sulle figure, come sugli alberi: da sinistra in alto
constexpr float DENSO = 46;                                                 // pixel per metro delle persone

float len(Pt a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
Pt mezzo(Pt a, Pt b, float k = 0.5f) { return a + (b - a) * k; }
// dove sta il gomito, o il ginocchio: due ossa lunghe la e lb fra a e b, piegate verso `verso`
Pt piega(Pt a, Pt b, float la, float lb, Pt verso) {
  const Pt d = b - a;
  const float n = std::max(0.01f, len(d)), m = std::min(n, (la + lb) * 0.999f);
  const float x = (la * la - lb * lb + m * m) / (2 * m), h = std::sqrt(std::max(0.0f, la * la - x * x));
  const Pt u = d * (1 / n);
  const float s = verso.x * u.x + verso.y * u.y + verso.z * u.z;
  Pt p = verso - u * s;
  const float q = len(p);
  p = q > 0.001f ? p * (1 / q) : Pt{0, 0, 1};
  return a + u * x + p * h;
}
Colore scuro(Colore c, float k) { c.l -= k; c.l2 -= k; return c; }
Colore liscio(Colore c) { c.m = Motivo::tinta; return c; }
}  // namespace

// ---- lo scultore ---------------------------------------------------------------------------------------------------
Scultore::Scultore(float largo, float alto, float densita, float giro, float china, float sotto)
    : w_(std::max(4, static_cast<int>(std::lround(largo * densita)))), h_(std::max(4, static_cast<int>(std::lround(alto * densita)))), k_(densita), cg_(std::cos(giro)), sg_(std::sin(giro)), cc_(std::cos(china)), sc_(std::sin(china)),
      piede_(static_cast<float>(h_) - sotto * densita), p_(static_cast<size_t>(w_ * h_), Punto{-1e9f, GRIGIO, 0, false}) {}

void Scultore::metti(int x, int y, float d, float nx, float ny, float nz, const Colore& c, Pt q) {
  if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
  Punto& p = p_[static_cast<size_t>(y * w_ + x)];
  if (d <= p.d) return;
  bool altro = false;
  switch (c.m) {
    case Motivo::tinta: break;
    case Motivo::righe: altro = std::fmod(q.y + 9, 0.12f) < 0.055f; break;
    case Motivo::bande: altro = std::fmod(q.x + 9, 0.10f) < 0.045f; break;
    case Motivo::scacchi: altro = (static_cast<int>(std::floor((q.x + 9) / 0.085f)) + static_cast<int>(std::floor((q.y + 9) / 0.085f)) + static_cast<int>(std::floor((q.z + 9) / 0.085f))) & 1; break;
    case Motivo::fiori: altro = a_caso(static_cast<int>(std::floor((q.x + 9) / 0.055f)), static_cast<int>(std::floor((q.y + q.z * 0.7f + 9) / 0.055f)), 5) > 0.70f; break;
    case Motivo::fasce: altro = (q.y > 1.08f && q.y < 1.14f) || (q.y > 1.24f && q.y < 1.30f) || (q.y > 0.30f && q.y < 0.36f); break;      // le strisce che riflettono
    case Motivo::macchie: altro = rumore((q.x + 9) * 3.1f, (q.y * 0.9f + q.z + 9) * 2.6f, 256, 31) > 0.56f; break;
    case Motivo::spicchi: altro = static_cast<int>(std::floor((std::atan2(q.z, q.x) + PI_) / (PI_ / 6))) & 1; break;
    case Motivo::lana: break;
    case Motivo::stelle: altro = a_caso(static_cast<int>(std::floor((q.x + 9) * 9)), static_cast<int>(std::floor((q.y + 9) * 9)), 7) > 0.8f; break;
  }
  float l = altro ? c.l2 : c.l;
  if (!c.acceso) l += (nx * LX + ny * LY + nz * LZ - 0.42f) * (3.2f + l * 0.24f);
  if (c.m == Motivo::lana) l += (a_caso(x / 2, y / 2, 11) - 0.5f) * 3.6f;
  p = {d, altro ? c.r2 : c.r, l, c.acceso};
}

void Scultore::osso(Pt a, Pt b, float ra, float rb, const Colore& c) {
  const Pt va = vista(a), vb = vista(b);
  const float dx = (vb.x - va.x) * k_, dy = (vb.y - va.y) * k_, lungo = std::sqrt(dx * dx + dy * dy);
  const int n = std::max(1, static_cast<int>(std::ceil(std::max(lungo, std::fabs(vb.z - va.z) * k_ * 0.5f) * 1.4f)));
  for (int i = 0; i <= n; ++i) {
    const float f = static_cast<float>(i) / static_cast<float>(n), r = std::max(0.55f, (ra + (rb - ra) * f) * k_), cx = static_cast<float>(w_) / 2 + (va.x + (vb.x - va.x) * f) * k_, cy = piede_ - (va.y + (vb.y - va.y) * f) * k_, cz = va.z + (vb.z - va.z) * f;
    const Pt q = mezzo(a, b, f);
    for (int y = static_cast<int>(std::floor(cy - r)); y <= static_cast<int>(std::ceil(cy + r)); ++y)
      for (int x = static_cast<int>(std::floor(cx - r)); x <= static_cast<int>(std::ceil(cx + r)); ++x) {
        const float ex = (static_cast<float>(x) + 0.5f - cx) / r, ey = (static_cast<float>(y) + 0.5f - cy) / r, e = ex * ex + ey * ey;
        if (e > 1) continue;
        const float z = std::sqrt(1 - e);
        Pt dove = q;                               // il disegno del tessuto segue la superficie, non l'osso
        const float su = ex * r / k_, av = z * r / k_;
        dove.x += -su * cg_ + av * sg_; dove.z += su * sg_ + av * cg_; dove.y -= ey * r / k_;
        metti(x, y, cz + av, ex, -ey, z, c, dove);
      }
  }
}

void Scultore::palla(Pt c, Pt r, const Colore& t, float giro, float china) {
  const float R = std::max({r.x, r.y, r.z}), cg = std::cos(giro), sg = std::sin(giro), ch = std::cos(china), sh = std::sin(china);
  const Pt vc = vista(c);
  const float cx = static_cast<float>(w_) / 2 + vc.x * k_, cy = piede_ - vc.y * k_;
  // dal quadro agli assi della figura, e da lì a quelli della palla
  const Pt ds{-cg_, 0, sg_}, dv{sg_ * cc_, sc_, cg_ * cc_}, du{-sg_ * sc_, cc_, -cg_ * sc_};
  const auto dentro = [&](Pt p) { const float x = p.x * cg - p.z * sg, z0 = p.x * sg + p.z * cg; return Pt{x / r.x, (p.y * ch + z0 * sh) / r.y, (z0 * ch - p.y * sh) / r.z}; };
  const Pt es = dentro(ds), eu = dentro(du), ev = dentro(dv);
  const float A = ev.x * ev.x + ev.y * ev.y + ev.z * ev.z;
  for (int y = static_cast<int>(std::floor(cy - R * k_)) - 1; y <= static_cast<int>(std::ceil(cy + R * k_)) + 1; ++y)
    for (int x = static_cast<int>(std::floor(cx - R * k_)) - 1; x <= static_cast<int>(std::ceil(cx + R * k_)) + 1; ++x) {
      const float s = (static_cast<float>(x) + 0.5f - cx) / k_, u = -(static_cast<float>(y) + 0.5f - cy) / k_;
      const Pt o = es * s + eu * u;
      const float B = o.x * ev.x + o.y * ev.y + o.z * ev.z, C = o.x * o.x + o.y * o.y + o.z * o.z - 1, D = B * B - A * C;
      if (D < 0) continue;
      const float v = (-B + std::sqrt(D)) / A;
      const Pt q = o + ev * v;
      // la normale, riportata nel quadro
      const Pt g{q.x / r.x, q.y / r.y, q.z / r.z};
      const float y1 = g.y * ch - g.z * sh, z1 = g.y * sh + g.z * ch;
      Pt n{g.x * cg + z1 * sg, y1, -g.x * sg + z1 * cg};
      n = n * (1 / std::max(1e-6f, len(n)));
      metti(x, y, vc.z + v, n.x * ds.x + n.z * ds.z, n.x * du.x + n.y * du.y + n.z * du.z, n.x * dv.x + n.y * dv.y + n.z * dv.z, t, c + ds * s + du * u + dv * v);
    }
}

void Scultore::telo(Pt a, Pt b, Pt c, Pt d, const Colore& t) {
  const float lungo = std::max(len(b - a), len(c - d)), largo = std::max(len(d - a), len(c - b));
  const int nu = std::max(2, static_cast<int>(lungo * k_ * 1.7f)), nv = std::max(2, static_cast<int>(largo * k_ * 1.7f));
  const Pt p = vista(b - a), q = vista(d - a);
  Pt n{p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x};
  n = n * ((n.z < 0 ? -1.0f : 1.0f) / std::max(1e-6f, len(n)));
  for (int j = 0; j <= nv; ++j)
    for (int i = 0; i <= nu; ++i) {
      const float u = static_cast<float>(i) / static_cast<float>(nu), v = static_cast<float>(j) / static_cast<float>(nv);
      const Pt m = mezzo(mezzo(a, b, u), mezzo(d, c, u), v), s = vista(m);
      metti(static_cast<int>(std::floor(static_cast<float>(w_) / 2 + s.x * k_)), static_cast<int>(std::floor(piede_ - s.y * k_)), s.z, n.x, n.y, n.z, t, {u * lungo, v * largo, 0});
    }
}

void Scultore::scatola(Pt c, Pt m, const Colore& t, float giro) {
  const float cg = std::cos(giro), sg = std::sin(giro);
  const auto pt = [&](float x, float y, float z) { return c + Pt{x * m.x * cg + z * m.z * sg, y * m.y, -x * m.x * sg + z * m.z * cg}; };
  const auto faccia = [&](Pt a, Pt b, Pt d, Pt e) {
    const Pt p = vista(b - a), q = vista(e - a), w = vista(a - c) + vista(d - c);
    Pt n{p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x};
    if (n.x * w.x + n.y * w.y + n.z * w.z < 0) n = n * -1.0f;
    if (n.z <= 0) return;
    telo(a, b, d, e, t);
  };
  for (const float s : {-1.0f, 1.0f}) {
    faccia(pt(s, -1, -1), pt(s, -1, 1), pt(s, 1, 1), pt(s, 1, -1));
    faccia(pt(-1, -1, s), pt(1, -1, s), pt(1, 1, s), pt(-1, 1, s));
    faccia(pt(-1, s, -1), pt(1, s, -1), pt(1, s, 1), pt(-1, s, 1));
  }
}

Figurina Scultore::finisci(bool contorno) const {
  Figurina f;
  f.w = w_; f.h = h_;
  std::vector<std::uint8_t> o(p_.size(), 0);
  const auto d = [&](int x, int y) { return x < 0 || y < 0 || x >= w_ || y >= h_ ? -1e9f : p_[static_cast<size_t>(y * w_ + x)].d; };
  for (int y = 0; y < h_; ++y)
    for (int x = 0; x < w_; ++x) {
      const Punto& p = p_[static_cast<size_t>(y * w_ + x)];
      if (p.d < -1e8f) continue;
      float l = p.l;
      if (contorno && !p.acceso) {                 // il contorno: più scuro dove la figura finisce, un segno leggero dove una parte passa davanti a un'altra
        const float m = std::min({d(x - 1, y), d(x + 1, y), d(x, y - 1), d(x, y + 1)});
        if (m < -1e8f) l = l * 0.55f - 0.6f; else if (std::max({d(x - 1, y), d(x + 1, y), d(x, y - 1), d(x, y + 1)}) - p.d > 0.075f) l = l * 0.74f - 0.4f;
      }
      const std::uint8_t c = tinta(p.r, static_cast<int>(std::lround(std::clamp(l, 0.0f, 15.0f))));
      o[static_cast<size_t>(y * w_ + x)] = c ? c : std::uint8_t{1};
    }
  f.mip.push_back(std::move(o));
  while ((f.w >> f.mip.size()) >= 2 && (f.h >> f.mip.size()) >= 2) {
    const int l = static_cast<int>(f.mip.size()), w = f.w >> l, h = f.h >> l, ww = f.w >> (l - 1);
    const auto& a = f.mip.back();
    std::vector<std::uint8_t> b(static_cast<size_t>(w * h), 0);
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x) {
        std::uint8_t v[4]{}; int n = 0;
        for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) if (const auto c = a[static_cast<size_t>((2 * y + j) * ww + 2 * x + i)]) v[n++] = c;
        if (n < 2) continue;
        // il tono di mezzo: a cento metri una maglia a righe deve restare di un colore suo
        for (int i = 1; i < n; ++i) for (int j = i; j > 0 && (v[j - 1] & 15) > (v[j] & 15); --j) std::swap(v[j - 1], v[j]);
        b[static_cast<size_t>(y * w + x)] = v[n / 2];
      }
    f.mip.push_back(std::move(b));
  }
  return f;
}

// ---- le persone ----------------------------------------------------------------------------------------------------
namespace {
struct Posa {                                      // una posa: dove stanno mani, piedi, bacino e testa, in un corpo alto 1,74
  Pt mano[2] = {{-0.25f, 0.86f, 0.06f}, {0.25f, 0.86f, 0.06f}};
  Pt piede[2] = {{-0.10f, 0.05f, 0}, {0.10f, 0.05f, 0}};
  Pt bacino{0, 0.94f, 0};
  float chino = 0, salto = 0, testa = 0;           // rad in avanti; m; rad della testa
  Pt gomito{0, -0.4f, -1};
  bool binocolo = false, macchina = false;
};
struct Corpo { float alto, grosso; Colore pelle, capelli; bool lunghi; };

Posa posa(Atto a, int k, Porta porta) {
  Posa p;
  const float s = k ? 1.0f : -1.0f;
  switch (a) {
    case Atto::fermo: p.bacino.x = 0.02f * s; p.mano[0] = {-0.24f, 0.88f, 0.05f + 0.02f * s}; p.testa = 0.03f * s;
      if (porta == Porta::bibita) p.mano[1] = {0.16f, k ? 1.50f : 1.16f, 0.26f};
      break;
    case Atto::guarda:                             // chi ha un binocolo lo usa, gli altri si fanno ombra con la mano
      if (porta == Porta::binocolo) { p.mano[0] = {-0.07f, 1.60f, 0.20f}; p.mano[1] = {0.07f, 1.60f, 0.20f}; p.binocolo = true; p.gomito = {0, -1, 0}; }
      else if (porta == Porta::macchina) { p.mano[0] = {-0.08f, 1.56f, 0.21f}; p.mano[1] = {0.09f, 1.56f, 0.21f}; p.macchina = true; p.gomito = {0, -1, 0}; }
      else { p.mano[1] = {0.05f, 1.69f, 0.15f}; p.gomito = {1, -0.2f, 0}; }
      break;
    case Atto::applaude: p.mano[0] = {-(k ? 0.03f : 0.15f), 1.32f, 0.33f}; p.mano[1] = {k ? 0.03f : 0.15f, 1.32f, 0.33f}; p.gomito = {0, -1, 0}; break;
    case Atto::esulta: p.salto = k ? 0.20f : 0; p.mano[0] = {-0.30f - 0.06f * s, 1.93f, 0.05f}; p.mano[1] = {0.30f + 0.06f * s, 1.93f, 0.05f}; p.gomito = {0, 0, 1};
      if (k) { p.piede[0] = {-0.13f, 0.14f, -0.10f}; p.piede[1] = {0.13f, 0.14f, -0.10f}; } else { p.bacino.y = 0.86f; }
      break;
    case Atto::saluta: p.mano[1] = {0.34f + 0.12f * s, 1.88f, 0.08f}; p.gomito = {1, -0.3f, 0}; break;
    case Atto::indica: p.mano[1] = {0.20f, 1.45f, 0.55f}; p.mano[0] = {-0.22f, 1.02f, 0.02f}; p.chino = 0.06f; break;
    case Atto::spavento: p.mano[0] = {-0.13f, 1.70f, 0.08f}; p.mano[1] = {0.13f, 1.70f, 0.08f}; p.gomito = {0, 0.2f, 1}; p.chino = -0.10f; p.piede[0].z = 0.10f; p.piede[1].z = -0.16f; break;
    case Atto::corre: {
      const float f = static_cast<float>(k) * PI_ / 2, c = std::sin(f), d = std::cos(f);
      p.chino = 0.22f; p.bacino.y = 0.90f; p.salto = 0.03f * std::fabs(d);
      p.piede[0] = {-0.09f, 0.06f + 0.22f * std::max(0.0f, d), 0.40f * c}; p.piede[1] = {0.09f, 0.06f + 0.22f * std::max(0.0f, -d), -0.40f * c};
      p.mano[0] = {-0.24f, 1.12f, -0.32f * c + 0.1f}; p.mano[1] = {0.24f, 1.12f, 0.32f * c + 0.1f};
      break;
    }
    case Atto::mostra: p.mano[0] = {-0.22f, 1.86f + 0.05f * s, 0.10f}; p.mano[1] = {0.22f, 1.86f + 0.05f * s, 0.10f}; p.gomito = {1, 0, 0}; break;      // un cartello, un palloncino, una bibita alzata
    case Atto::siede: case Atto::siede_esulta:
      p.bacino = {0, 0.46f, -0.04f}; p.piede[0] = {-0.12f, 0.05f, 0.42f}; p.piede[1] = {0.12f, 0.05f, 0.42f};
      if (a == Atto::siede) { p.mano[0] = {-0.14f, 0.60f, 0.30f}; p.mano[1] = {0.14f, 0.60f, 0.30f}; }
      else { p.mano[0] = {-0.26f - 0.05f * s, 1.46f, 0.08f}; p.mano[1] = {0.26f + 0.05f * s, 1.46f, 0.08f}; }
      break;
    case Atto::ombrello: p.mano[1] = {0.15f, 1.20f, 0.22f}; p.gomito = {0, -1, 0}; break;
    case Atto::riparo: p.bacino = {0, 0.42f, -0.08f}; p.chino = 0.65f; p.piede[0].z = 0.14f; p.mano[0] = {-0.12f, 0.98f, 0.36f}; p.mano[1] = {0.12f, 0.98f, 0.36f}; p.testa = 0.4f; break;
    case Atto::bandiera: { const float f = static_cast<float>(k) * PI_ / 2; p.mano[1] = {0.34f + 0.16f * std::cos(f), 1.62f + 0.14f * std::sin(f), 0.22f}; p.gomito = {1, -0.4f, 0}; break; }
    case Atto::spegne: p.mano[0] = {-0.10f, 1.02f, 0.40f}; p.mano[1] = {0.14f, 0.98f, 0.24f}; p.chino = 0.14f; p.piede[0].z = 0.18f; p.piede[1].z = -0.12f; break;
    case Atto::conteggio: break;
  }
  return p;
}

void persona(Scultore& q, const Vestito& v, const Corpo& b, const Posa& p0) {
  const float k = b.alto / 1.74f, g = b.grosso * (b.alto < 1.35f ? 1.12f : 1.0f);
  const bool bimbo = b.alto < 1.35f;
  Posa p = p0;
  const auto m = [&](Pt a) { return Pt{a.x * k, a.y * k + p.salto, a.z * k}; };
  // il busto si china attorno al bacino, e mani e testa con lui
  const auto china = [&](Pt a) { const float y = a.y - p.bacino.y, c = std::cos(p.chino), s = std::sin(p.chino); return Pt{a.x + p.bacino.x, p.bacino.y + y * c - a.z * s, a.z * c + y * s + p.bacino.z}; };
  const float seduta = p.bacino.y - 0.94f;
  const auto alto_ = [&](Pt a) { a.y += seduta; return china(a); };
  const Pt collo = alto_({0, 1.49f, 0}), testa = alto_({0, 1.625f, 0.02f});
  const bool lunghe = v.sopra == Sopra::camicia || v.sopra == Sopra::giacca || v.sopra == Sopra::cappotto || v.sopra == Sopra::poncho || v.sopra == Sopra::gilet;
  const bool pesante = v.sopra == Sopra::giacca || v.sopra == Sopra::cappotto || v.sopra == Sopra::poncho;
  const float gonfio = pesante ? 1.22f : 1.0f;
  const Colore pelle = b.pelle;
  // gambe
  for (int i = 0; i < 2; ++i) {
    const float s = i ? 1.0f : -1.0f;
    const Pt anca = p.bacino + Pt{0.085f * s, -0.02f, 0}, piede = p.piede[i] + Pt{0, 0.03f, 0}, gin = piega(anca, piede, 0.425f, 0.412f, {0.1f * s, 0.1f, 1});
    const bool corti = v.sotto != Sotto::pantaloni;
    q.osso(m(anca), m(gin), 0.098f * k * g, 0.074f * k * g, v.sotto == Sotto::gonna ? pelle : v.gambe);
    if (corti && v.sotto == Sotto::corti) q.osso(m(gin), m(piede), 0.062f * k * g, 0.044f * k, pelle); else q.osso(m(gin), m(piede), (corti ? 0.060f : 0.074f) * k * g, (corti ? 0.044f : 0.064f) * k, corti ? pelle : v.gambe);
    q.osso(m(piede + Pt{0, -0.035f, -0.03f}), m(piede + Pt{0, -0.045f, 0.15f}), 0.055f * k, 0.046f * k, v.scarpe);
  }
  if (v.sotto == Sotto::gonna) for (int i = 0; i <= 18; ++i) { const float f = static_cast<float>(i) / 18; const Pt c = mezzo(p.bacino + Pt{0, 0.06f, 0}, mezzo(p.piede[0], p.piede[1]) + Pt{0, seduta < -0.2f ? 0.40f : 0.42f, 0}, f); q.palla(m(c), {(0.145f + 0.085f * f) * k * g, 0.10f * k, (0.13f + 0.08f * f) * k * g}, v.gambe); }
  // busto
  const Colore busto = v.busto;
  q.osso(m(alto_({0, 1.02f, 0})), m(alto_({0, 1.30f, 0})), 0.140f * k * g * gonfio, 0.152f * k * g * gonfio, busto);
  q.osso(m(alto_({-0.095f, 1.335f, 0})), m(alto_({0, 1.385f, 0})), 0.100f * k * g * gonfio, 0.105f * k * g * gonfio, busto); q.osso(m(alto_({0, 1.385f, 0})), m(alto_({0.095f, 1.335f, 0})), 0.105f * k * g * gonfio, 0.100f * k * g * gonfio, busto);
  if (v.sopra == Sopra::gilet) { for (const float s : {-1.0f, 1.0f}) q.osso(m(alto_({0.10f * s, 1.05f, 0.05f})), m(alto_({0.11f * s, 1.38f, 0.04f})), 0.100f * k * g, 0.095f * k * g, scuro(liscio(busto), 3)); }
  if (v.sopra == Sopra::cappotto) q.osso(m(alto_({0, 1.0f, 0})), m(mezzo(p.bacino, mezzo(p.piede[0], p.piede[1]), 0.42f)), 0.150f * k * g, 0.175f * k * g, busto);
  if (v.sopra == Sopra::poncho) for (int i = 0; i <= 16; ++i) { const float f = static_cast<float>(i) / 16; q.palla(m(alto_({0, 1.44f - 0.52f * f, 0})), {(0.14f + 0.22f * f) * k, 0.07f * k, (0.12f + 0.13f * f) * k}, busto); }
  q.palla(m(p.bacino + Pt{0, 0.01f, 0}), {0.152f * k * g, 0.11f * k, 0.135f * k * g}, v.sopra == Sopra::cappotto ? busto : v.gambe);
  // testa
  q.osso(m(collo + Pt{0, -0.03f, 0}), m(testa), 0.060f * k, 0.060f * k, pelle);
  const float tk = k * (bimbo ? 1.45f : 1.18f);
  const Pt t = m(testa) + Pt{0, bimbo ? 0.05f : 0.022f, 0};
  q.palla(t, {0.082f * tk, 0.112f * tk, 0.096f * tk}, pelle, 0, p.testa);
  q.palla(t + Pt{0, -0.005f * tk, 0.098f * tk}, {0.014f * tk, 0.018f * tk, 0.018f * tk}, pelle);
  for (const float s : {-1.0f, 1.0f}) { q.palla(t + Pt{0.032f * s * tk, 0.016f * tk, 0.086f * tk}, {0.013f * tk, 0.011f * tk, 0.010f * tk}, {GRIGIO, 1}); q.palla(t + Pt{0.082f * s * tk, 0, 0}, {0.012f * tk, 0.024f * tk, 0.018f * tk}, pelle); }
  q.palla(t + Pt{0, -0.050f * tk, 0.082f * tk}, {0.024f * tk, 0.007f * tk, 0.010f * tk}, {ROSSO, 5});
  // capelli e cappello
  if (v.cappello != Cappello::elmetto && v.cappello != Cappello::foulard) {
    q.palla(t + Pt{0, 0.030f * tk, -0.022f * tk}, {0.092f * tk, 0.100f * tk, 0.092f * tk}, b.capelli);
    if (b.lunghi) { q.osso(t + Pt{0, 0.02f * tk, -0.055f * tk}, t + Pt{0, -0.17f * tk, -0.070f * tk}, 0.075f * tk, 0.050f * tk, b.capelli); }
  }
  const Pt c = t + Pt{0, 0.062f * tk, 0};
  const Colore h = v.testa;
  switch (v.cappello) {
    case Cappello::niente: break;
    case Cappello::berretto: q.palla(c + Pt{0, 0, -0.004f}, {0.097f * tk, 0.070f * tk, 0.104f * tk}, h); q.palla(c + Pt{0, -0.006f, 0.125f * tk}, {0.070f * tk, 0.014f * tk, 0.075f * tk}, scuro(h, 1.5f)); break;
    case Cappello::paglia: q.palla(c, {0.200f * tk, 0.018f * tk, 0.200f * tk}, h); q.palla(c + Pt{0, 0.030f, 0}, {0.098f * tk, 0.082f * tk, 0.102f * tk}, h); q.osso(c + Pt{-0.04f, 0.022f, 0}, c + Pt{0.04f, 0.022f, 0}, 0.075f * tk, 0.075f * tk, {h.r2, h.l2}); break;
    case Cappello::cowboy: q.palla(c, {0.215f * tk, 0.018f * tk, 0.165f * tk}, h); for (const float s : {-1.0f, 1.0f}) q.osso(c + Pt{0.185f * s * tk, 0.02f, -0.07f}, c + Pt{0.185f * s * tk, 0.02f, 0.07f}, 0.022f, 0.022f, h); q.palla(c + Pt{0, 0.050f * tk, 0}, {0.088f * tk, 0.100f * tk, 0.108f * tk}, h); q.palla(c + Pt{0, 0.022f * tk, 0}, {0.095f * tk, 0.020f * tk, 0.114f * tk}, scuro(h, 5)); break;
    case Cappello::lana: q.palla(c + Pt{0, 0, -0.006f}, {0.102f * tk, 0.098f * tk, 0.110f * tk}, h); q.palla(c + Pt{0, -0.036f * tk, 0}, {0.106f * tk, 0.024f * tk, 0.114f * tk}, {h.r2, h.l2}); q.palla(c + Pt{0, 0.108f * tk, 0}, {0.034f * tk, 0.034f * tk, 0.034f * tk}, {h.r2, h.l2}); break;
    case Cappello::coppola: q.palla(c + Pt{0, 0.010f, 0.012f}, {0.108f * tk, 0.046f * tk, 0.130f * tk}, h, 0, 0.18f); break;
    case Cappello::tirolese: q.palla(c, {0.140f * tk, 0.016f * tk, 0.150f * tk}, h); q.palla(c + Pt{0, 0.044f, 0}, {0.084f * tk, 0.084f * tk, 0.094f * tk}, h); q.osso(c + Pt{0.088f * tk, 0.03f, -0.02f}, c + Pt{0.115f * tk, 0.20f, -0.06f}, 0.014f, 0.006f, {GRIGIO, 14}); break;
    case Cappello::elmetto: q.palla(t + Pt{0, 0.034f * tk, -0.01f}, {0.118f * tk, 0.112f * tk, 0.130f * tk}, h); q.palla(c + Pt{0, -0.014f, 0.05f}, {0.110f * tk, 0.014f, 0.125f * tk}, scuro(h, 2)); break;
    case Cappello::fascia: q.palla(c + Pt{0, -0.020f, -0.004f}, {0.099f * tk, 0.022f * tk, 0.106f * tk}, h); break;
    case Cappello::foulard: q.palla(t + Pt{0, 0.024f * tk, -0.018f * tk}, {0.100f * tk, 0.112f * tk, 0.100f * tk}, h); q.palla(t + Pt{0, -0.10f * tk, -0.03f * tk}, {0.080f * tk, 0.040f * tk, 0.070f * tk}, h); break;
  }
  // braccia
  Pt mani[2];
  for (int i = 0; i < 2; ++i) {
    const float s = i ? 1.0f : -1.0f;
    const Pt spalla = alto_({0.182f * s * (0.6f + 0.4f * g), 1.375f, 0});
    Pt verso{p.gomito.x * s, p.gomito.y, p.gomito.z};
    Pt mano = alto_(p.mano[i]);
    if (const float n = len(mano - spalla); n > 0.535f) mano = spalla + (mano - spalla) * (0.535f / n);
    const Pt gom = piega(spalla, mano, 0.285f, 0.262f, verso);
    const Colore manica = v.sopra == Sopra::canotta ? pelle : v.sopra == Sopra::gilet ? Colore{GRIGIO, 13} : v.sopra == Sopra::poncho ? scuro(liscio(busto), 2) : busto;
    q.osso(m(spalla), m(v.sopra == Sopra::maglietta ? mezzo(spalla, gom, 0.62f) : gom), 0.072f * k * g * gonfio, 0.058f * k * g * gonfio, manica);
    if (!lunghe) q.osso(m(mezzo(spalla, gom, 0.5f)), m(gom), 0.052f * k * g, 0.046f * k * g, pelle);
    q.osso(m(gom), m(mano), (lunghe ? 0.056f : 0.045f) * k * gonfio, (lunghe ? 0.046f : 0.036f) * k * gonfio, lunghe ? manica : pelle);
    q.palla(m(mano), {0.046f * k, 0.050f * k, 0.046f * k}, pelle);
    mani[i] = m(mano);
  }
  if (p.binocolo) for (const float s : {-1.0f, 1.0f}) q.osso(t + Pt{0.034f * s, 0.015f, 0.10f}, t + Pt{0.040f * s, 0.015f, 0.24f}, 0.024f, 0.034f, {GRIGIO, 3});
  if (p.macchina) { q.scatola(t + Pt{0, 0.012f, 0.15f}, {0.072f, 0.048f, 0.030f}, {GRIGIO, 3}); q.osso(t + Pt{0, 0.008f, 0.17f}, t + Pt{0, 0.008f, 0.27f}, 0.034f, 0.038f, {GRIGIO, 6}); q.scatola(t + Pt{0.02f, 0.075f, 0.15f}, {0.026f, 0.020f, 0.020f}, {GRIGIO, 13}); }
  (void)mani;
}
Pt dove_mano(const Corpo& b, const Posa& p, int i) {      // dopo la china e la portata del braccio
  const float k = b.alto / 1.74f, sed = p.bacino.y - 0.94f;
  const auto su = [&](Pt a) { a.y += sed; const float y = a.y - p.bacino.y, c = std::cos(p.chino), s = std::sin(p.chino); return Pt{a.x + p.bacino.x, p.bacino.y + y * c - a.z * s, a.z * c + y * s + p.bacino.z}; };
  const Pt sp = su({0.182f * (i ? 1.0f : -1.0f), 1.375f, 0});
  Pt m = su(p.mano[i]);
  if (const float n = len(m - sp); n > 0.535f) m = sp + (m - sp) * (0.535f / n);
  return {m.x * k, m.y * k + p.salto, m.z * k};
}
// una bandiera che sventola: strisce di telo che ondeggiano
void bandiera(Scultore& q, Pt mano, Pt punta, float lunga, float alta, float fase, const Colore& c, const Colore* seconda = nullptr) {
  q.osso(mano + (mano - punta) * 0.15f, punta, 0.014f, 0.011f, {LEGNO, 9});
  const Pt asta = (mano - punta) * (1 / std::max(0.01f, len(mano - punta)));
  Pt a = punta;
  constexpr int N = 9;
  for (int i = 0; i < N; ++i) {
    const float f = static_cast<float>(i) / N, o = std::sin(fase - f * 5.2f) * 0.10f * (0.3f + f), g = std::sin(fase * 1.0f - f * 5.2f + 0.8f);
    const Pt b = a + Pt{lunga / N * 0.94f, o - 0.012f, 0.10f * g * lunga / N * 3};
    const Colore& u = seconda && ((i / 2) & 1) ? *seconda : c;
    if (c.m == Motivo::scacchi && !seconda) {
      for (int j = 0; j < 4; ++j) { const float v0 = static_cast<float>(j) / 4 * alta, v1 = v0 + alta / 4; q.telo(a + asta * v0, b + asta * v0, b + asta * v1, a + asta * v1, ((i / 2 * 1 + j) & 1) ? Colore{GRIGIO, 2} : Colore{GRIGIO, 15}); }
    } else q.telo(a, b, b + asta * alta, a + asta * alta, u);
    a = b;
  }
}
Corpo corpo_di(const Vestito& v, std::uint32_t s) {
  constexpr float PELLI[6] = {12.2f, 11.4f, 10.6f, 9.0f, 7.4f, 6.0f};
  const Colore CAPELLI[6] = {{GRIGIO, 2}, {LEGNO, 3}, {LEGNO, 5}, {LEGNO, 8}, {ARANCIO, 7}, {GRIGIO, 12}};
  const float c = a_caso(static_cast<int>(s & 0xffff), 1, 401);
  Corpo b;
  b.alto = v.alto * (0.94f + 0.12f * a_caso(static_cast<int>(s & 0xffff), 2, 401));
  b.grosso = 0.90f + 0.36f * a_caso(static_cast<int>(s & 0xffff), 3, 401) * a_caso(static_cast<int>(s & 0xffff), 4, 401);
  b.pelle = {LEGNO, PELLI[std::min(5, static_cast<int>(c * 6))]};
  b.capelli = CAPELLI[std::min(c > 0.5f ? 1 : 5, static_cast<int>(a_caso(static_cast<int>(s & 0xffff), 5, 401) * 6))];
  b.lunghi = a_caso(static_cast<int>(s & 0xffff), 6, 401) > 0.5f;
  return b;
}
template <class F> Giro ritrai(float largo, float alto, float sotto, F&& dipingi, float densita = DENSO, float china = 0.06f, bool contorno = true) {
  Giro g;
  for (size_t i = 0; i < 8; ++i) {
    Scultore q(largo, alto, densita, static_cast<float>(i) * PI_ / 4, china, sotto);
    dipingi(q);
    g[i].f = q.finisci(contorno);
    g[i].largo = static_cast<float>(g[i].f.w) / densita; g[i].alto = static_cast<float>(g[i].f.h) / densita; g[i].sotto = sotto;
  }
  return g;
}
const Colore CARTELLI[4] = {{GRIGIO, 14}, {ARANCIO, 12}, {VERNICE, 9}, {ROSA, 12}};
void in_mano(Scultore& q, const Vestito& v, const Corpo& b, const Posa& p, Atto a, int k, std::uint32_t s) {
  const Pt d = dove_mano(b, p, 1), e = dove_mano(b, p, 0);
  if (a == Atto::ombrello) {
    const Colore t[4] = {{ROSSO, 8, Motivo::spicchi, GRIGIO, 13}, {BLU, 7, Motivo::spicchi, BLU, 10}, {GRIGIO, 3}, {ARANCIO, 11, Motivo::spicchi, VERDE, 8}};
    const Pt su = d + Pt{-0.06f, 0.86f * b.alto / 1.74f + 0.05f, -0.05f};
    q.osso(d + Pt{0, -0.10f, 0}, su, 0.012f, 0.010f, {GRIGIO, 9});
    for (int i = 0; i < 20; ++i) { const float f = static_cast<float>(i) / 19; q.palla(su + Pt{0, 0.02f - 0.24f * f * f, 0}, {0.62f * std::sin(0.10f + f * 1.47f), 0.040f, 0.62f * std::sin(0.10f + f * 1.47f)}, t[s % 4]); }
    return;
  }
  if (a == Atto::bandiera && v.porta == Porta::bandiera) {
    const float f = static_cast<float>(k) * PI_ / 2;
    const Colore due = v.testa;
    bandiera(q, d, d + Pt{0.24f + 0.16f * std::cos(f), 1.02f, 0.05f}, 0.95f, 0.62f, f, {VERNICE, 9}, (s & 1) ? &due : nullptr);
    return;
  }
  if (a != Atto::mostra) return;
  if (v.porta == Porta::cartello) {
    const Pt c = mezzo(d, e) + Pt{0, 0.22f, 0.02f};
    q.scatola(c, {0.40f, 0.22f, 0.012f}, CARTELLI[s % 4]);
    for (int r = 0; r < 2; ++r)                    // scarabocchi che da lontano sembrano parole
      for (int i = 0; i < 6; ++i) if (a_caso(i, r, s) > 0.18f) q.scatola(c + Pt{0.29f - static_cast<float>(i) * 0.115f, 0.085f - 0.16f * static_cast<float>(r), 0.016f}, {0.040f, 0.042f + 0.018f * a_caso(i, r, s + 4), 0.004f}, r ? Colore{ROSSO, 7} : Colore{GRIGIO, 2});
  } else if (v.porta == Porta::palloncino) {
    const Colore t[3] = {{ROSSO, 9}, {VERNICE, 9}, {ARANCIO, 11}};
    for (int i = 0; i < 3; ++i) { const Pt c = d + Pt{(static_cast<float>(i) - 1) * 0.20f, 0.72f + 0.14f * static_cast<float>(i & 1), 0.05f * static_cast<float>(k)}; q.osso(d, c, 0.005f, 0.005f, {GRIGIO, 12}); q.palla(c, {0.12f, 0.15f, 0.12f}, t[i]); }
  } else if (v.porta == Porta::tromba) { q.osso(d, d + Pt{-0.10f, 0.02f, 0.26f}, 0.020f, 0.055f, {ROSSO, 9}); q.palla(d + Pt{0, -0.06f, 0}, {0.032f, 0.075f, 0.032f}, {GRIGIO, 13}); }
  else if (v.porta == Porta::bibita) { q.osso(d + Pt{0, -0.02f, 0.02f}, d + Pt{0, 0.09f, 0.02f}, 0.030f, 0.035f, {ROSSO, 9, Motivo::righe, GRIGIO, 14}); }
}
Pt misura(Atto a) { return a == Atto::bandiera ? Pt{3.0f, 3.2f, 0} : a == Atto::mostra ? Pt{1.5f, 3.0f, 0} : a == Atto::ombrello ? Pt{1.5f, 2.35f, 0} : a == Atto::esulta ? Pt{1.3f, 2.5f, 0} : Pt{1.3f, 2.15f, 0}; }
}  // namespace

Persona vesti(const Vestito& v, std::uint32_t seme) {
  Persona p;
  const Corpo b = corpo_di(v, seme);
  for (size_t i = 0; i < p.atti.size(); ++i) {
    const Atto a = static_cast<Atto>(i);
    if (a == Atto::spegne || (a == Atto::bandiera && v.porta != Porta::bandiera) || (a == Atto::mostra && (v.porta < Porta::cartello || v.porta == Porta::ombrello))) continue;
    for (int k = 0; k < FOTOGRAMMI[i]; ++k) {
      const Posa q = posa(a, k, v.porta);
      const Pt m = misura(a);
      p.atti[i].push_back(ritrai(m.x, m.y, 0.05f, [&](Scultore& s) { persona(s, v, b, q); in_mano(s, v, b, q, a, k, seme); }));
    }
  }
  return p;
}

Persona commissario(const Vestito& v, std::uint32_t seme, std::array<std::vector<Giro>, static_cast<size_t>(Drappo::conteggio)>& bandiere) {
  Persona p;
  const Corpo b = corpo_di(v, seme);
  for (const Atto a : {Atto::fermo, Atto::guarda, Atto::applaude, Atto::saluta, Atto::corre, Atto::spavento, Atto::riparo, Atto::ombrello, Atto::spegne})
    for (int k = 0; k < FOTOGRAMMI[static_cast<size_t>(a)]; ++k) {
      const Posa q = posa(a, k, v.porta);
      p.atti[static_cast<size_t>(a)].push_back(ritrai(a == Atto::spegne ? 1.7f : misura(a).x, misura(a).y, 0.05f, [&](Scultore& s) {
        persona(s, v, b, q); in_mano(s, v, b, q, a, k, seme);
        if (a == Atto::spegne) {                   // l'estintore: la bombola in una mano, il getto dall'altra
          const Pt d = dove_mano(b, q, 1), e = dove_mano(b, q, 0);
          s.osso(d + Pt{0.02f, -0.36f, 0}, d + Pt{0.02f, -0.06f, 0}, 0.075f, 0.075f, {ROSSO, 9}); s.osso(d + Pt{0.02f, 0, 0}, e, 0.016f, 0.016f, {GRIGIO, 2}); s.osso(e, e + Pt{0, 0, 0.14f}, 0.022f, 0.045f, {GRIGIO, 3});
        }
      }));
    }
  const Colore giallo{ARANCIO, 12.5f}, rosso{ROSSO, 9};
  for (size_t d = 0; d < bandiere.size(); ++d) {
    const Colore c = d == 0 || d == 4 ? giallo : d == 1 ? Colore{VERDE, 10} : d == 2 ? Colore{BLU, 9} : d == 3 ? Colore{GRIGIO, 15, Motivo::scacchi, GRIGIO, 2} : rosso;
    bandiere[d].clear();
    for (int k = 0; k < 4; ++k) {
      const Posa q = posa(Atto::bandiera, k, v.porta);
      bandiere[d].push_back(ritrai(3.0f, 3.2f, 0.05f, [&](Scultore& s) {
        persona(s, v, b, q);
        const float f = static_cast<float>(k) * PI_ / 2;
        const Pt m = dove_mano(b, q, 1);
        bandiera(s, m, m + Pt{0.26f + 0.22f * std::cos(f), 0.80f + 0.10f * std::sin(f), 0.08f}, 0.86f, 0.66f, f, c, d == 4 ? &rosso : nullptr);
      }));
    }
  }
  return p;
}

// ---- gli animali ---------------------------------------------------------------------------------------------------
namespace {
constexpr Razza RAZZE[SPECIE] = {
    {"cavallo", "Cavallo selvaggio", 2.0f, 1.3f, 11, 34, false, false, false}, {"bufalo", "Mucca dalle corna lunghe", 1.6f, 0.7f, 6, 20, false, false, false},
    {"coyote", "Coyote", 0.7f, 1.2f, 10, 42, false, false, true}, {"lepre", "Lepre", 0.45f, 0.9f, 10, 20, false, false, false},
    {"corridore", "Corridore della strada", 0.55f, 1.5f, 8, 22, false, false, false}, {"avvoltoio", "Avvoltoio", 0.8f, 0.4f, 9, 30, true, false, false},
    {"fenicottero", "Fenicottero", 1.4f, 0.4f, 9, 34, true, true, false}, {"gabbiano", "Gabbiano", 0.45f, 0.4f, 10, 18, true, false, false},
    {"ara", "Ara", 0.7f, 0.3f, 11, 26, true, false, false}, {"tartaruga", "Tartaruga di mare", 0.45f, 0.10f, 0.2f, 5, false, false, false},
    {"iguana", "Iguana", 0.35f, 0.25f, 3, 8, false, false, false}, {"delfino", "Delfino", 1.2f, 5, 8, 0, false, true, false},
    {"stambecco", "Stambecco", 1.2f, 0.9f, 9, 32, false, false, false}, {"mucca", "Mucca", 1.6f, 0.6f, 4, 10, false, false, false},
    {"marmotta", "Marmotta", 0.45f, 0.5f, 4, 30, false, false, false}, {"cervo", "Cervo", 1.9f, 1.1f, 11, 46, false, false, true},
    {"volpe", "Volpe", 0.55f, 1.1f, 9, 30, false, false, true}, {"sanbernardo", "San Bernardo", 0.85f, 0.9f, 5, 7, false, false, false}, {"aquila", "Aquila", 0.9f, 0.3f, 12, 60, true, false, false},
    {"piccione", "Piccione", 0.28f, 0.4f, 10, 15, true, false, false}, {"cane", "Cane", 0.6f, 1.2f, 8, 9, false, false, false},
    {"gatto", "Gatto", 0.35f, 0.7f, 8, 16, false, false, true}, {"corvo", "Corvo", 0.38f, 0.4f, 10, 17, true, false, false},
    {"pecora", "Pecora", 0.95f, 0.5f, 5, 18, false, false, false}, {"maiale", "Maiale", 0.8f, 0.5f, 5, 11, false, false, false},
    {"gallina", "Gallina", 0.42f, 0.5f, 4, 10, false, false, false}, {"oca", "Oca", 0.75f, 0.5f, 7, 13, true, false, false},
    {"cicogna", "Cicogna", 1.1f, 0.5f, 10, 32, true, false, false}, {"rondine", "Rondine", 0.2f, 0.1f, 13, 25, true, false, false}};

struct Bestia {                                    // un quadrupede in misure: m
  float lungo, garrese, grosso, zampa;             // tronco, altezza alla spalla, raggio del tronco, raggio della zampa
  float collo, alza;                               // lunghezza del collo, rad sull'orizzontale
  Pt testa;                                        // raggi: largo, alto, lungo
  float muso, orecchi, coda, coda_r;               // m
  float coda_giu;                                  // rad sotto l'orizzontale
  Colore manto, zampe, faccia, naso, fiocco;
  int corna;                                       // 0 niente, 1 lunghe di lato, 2 palchi, 3 ad arco indietro, 4 corte
  float corna_l;
  bool criniera, campana, lana, botte;
};

void quadrupede(Scultore& q, const Bestia& b, Fare a, int k) {
  const float f = static_cast<float>(k) * PI_ / 2, ossa = b.garrese - b.grosso * 0.7f;
  const bool giu = a == Fare::riposa, corre = a == Fare::corre;
  const float y = giu ? b.grosso * 0.95f : b.garrese - b.grosso + (corre ? 0.05f * b.garrese * std::sin(f) : 0), becc = corre ? 0.10f * std::cos(f) : 0;
  const float mz = b.lungo / 2;
  const auto tr = [&](float x, float dy, float z) { return Pt{x, y + dy + z * std::sin(becc), z}; };
  Colore manto = b.manto;
  if (b.lana) manto.m = Motivo::lana;
  // tronco: spalle, pancia, groppa
  q.osso(tr(0, 0, -mz * 0.72f), tr(0, 0.02f * b.garrese, mz * 0.72f), b.grosso * 0.96f, b.grosso, manto);
  q.palla(tr(0, -b.grosso * 0.12f, 0), {b.grosso * 1.02f, b.grosso * 0.98f, mz * 0.80f}, manto);
  q.palla(tr(0, b.grosso * 0.10f, mz * 0.62f), {b.grosso * 0.92f, b.grosso * 1.02f, b.grosso * 0.90f}, manto);
  // zampe
  for (int i = 0; i < 4; ++i) {
    const float s = i & 1 ? 1.0f : -1.0f, z = i < 2 ? mz * 0.70f : -mz * 0.72f;
    if (giu) { q.osso({s * b.grosso * 0.75f, b.zampa * 1.4f, z}, {s * b.grosso * 0.9f, b.zampa, z + (i < 2 ? 0.45f : 0.35f) * ossa}, b.zampa * 1.3f, b.zampa, b.zampe); continue; }
    float ap = 0, su = 0;
    if (a == Fare::cammina) { const float g = f + (i == 0 || i == 3 ? 0 : PI_); ap = 0.26f * ossa * std::sin(g); su = 0.10f * ossa * std::max(0.0f, std::cos(g)); }
    if (corre) { const float g = f + (i < 2 ? 0 : PI_ * 0.9f) + s * 0.35f; ap = 0.62f * ossa * std::sin(g); su = 0.30f * ossa * std::max(0.0f, std::cos(g)); }
    const Pt anca = tr(s * b.grosso * 0.55f, -b.grosso * 0.30f, z), piede{s * b.grosso * 0.55f, b.zampa * 0.6f + su, z + ap};
    const float l = std::max(0.02f, anca.y - 0.01f);
    const Pt gin = piega(anca, piede, l * 0.515f, l * 0.500f, {0, 0, i < 2 ? 1.0f : -1.0f});
    q.osso(anca, gin, b.zampa * (i < 2 ? 2.2f : 3.0f), b.zampa * 1.30f, liscio(b.manto));
    q.osso(gin, piede, b.zampa * 1.20f, b.zampa * 0.95f, b.zampe);
    q.osso(piede, piede + Pt{0, -b.zampa * 0.2f, b.zampa * 0.6f}, b.zampa * 1.25f, b.zampa * 1.25f, {GRIGIO, 3});
  }
  // collo e testa: chi bruca ha il muso a terra
  const float alza = a == Fare::bruca ? -0.85f + (k ? 0.06f : 0) : giu ? b.alza * 0.75f : corre ? b.alza * 0.62f : b.alza + (a == Fare::cammina ? 0.05f * std::sin(f * 2) : 0);
  const Pt base = tr(0, b.grosso * 0.38f, mz * 0.86f);
  float lungo = b.collo;
  if (a == Fare::bruca) lungo = std::max(b.collo, (base.y - b.testa.z * 1.1f) / std::sin(0.85f) * 0.92f);
  const Pt nuca = base + Pt{0, std::sin(alza) * lungo, std::cos(alza) * lungo};
  q.osso(base, nuca, b.grosso * 0.74f, std::max(b.testa.x, b.testa.y) * 0.92f, manto);
  const float ch = a == Fare::bruca ? 1.05f : 0.32f;
  const Pt dir{0, -std::sin(ch), std::cos(ch)}, t = nuca + dir * (b.testa.z * 0.35f);
  const Colore faccia = b.faccia;
  q.palla(t, b.testa, faccia, 0, ch);
  const Pt m = t + dir * (b.testa.z * 0.55f + b.muso * 0.5f);
  q.osso(t + dir * (b.testa.z * 0.4f), m, b.testa.y * 0.62f, b.testa.y * 0.50f, faccia);
  q.palla(m + dir * (b.testa.y * 0.25f), {b.testa.y * 0.46f, b.testa.y * 0.42f, b.testa.y * 0.32f}, b.naso);
  const Pt su{0, std::cos(ch), std::sin(ch)};
  for (const float s : {-1.0f, 1.0f}) {
    q.palla(t + su * (b.testa.y * 0.28f) + dir * (b.testa.z * 0.42f) + Pt{s * b.testa.x * 0.84f, 0, 0}, {b.testa.x * 0.20f, b.testa.x * 0.22f, b.testa.x * 0.20f}, {GRIGIO, 1});
    const Pt o = t + su * (b.testa.y * 0.80f) - dir * (b.testa.z * 0.45f) + Pt{s * b.testa.x * 0.62f, 0, 0};
    const bool lepre = b.orecchi > b.testa.z * 1.1f;
    q.osso(o, o + (lepre ? Pt{s * 0.2f, corre ? 0.4f : 1.0f, corre ? -0.9f : -0.12f} : b.corna || b.campana || b.lana ? Pt{s * 1.0f, 0.10f, -0.1f} : Pt{s * 0.35f, 1, 0}) * b.orecchi, b.orecchi * (lepre ? 0.16f : 0.34f), b.orecchi * 0.14f, faccia);
    const Pt c = t + su * (b.testa.y * 0.85f) - dir * (b.testa.z * 0.20f) + Pt{s * b.testa.x * 0.45f, 0, 0};
    const Colore osso{CEMENTO, 11}, palco{LEGNO, 8};
    if (b.corna == 1) { const Pt e = c + Pt{s * b.corna_l * 0.72f, b.corna_l * 0.05f, 0.02f}; q.osso(c, e, 0.045f, 0.034f, osso); q.osso(e, e + Pt{s * b.corna_l * 0.26f, b.corna_l * 0.34f, 0.04f}, 0.034f, 0.010f, osso); }
    if (b.corna == 4) q.osso(c, c + Pt{s * b.corna_l * 0.6f, b.corna_l * 0.8f, 0.05f}, 0.030f, 0.012f, osso);
    if (b.corna == 3) { Pt a0 = c; for (int i = 1; i <= 9; ++i) { const float g = static_cast<float>(i) / 9 * 2.3f; const Pt e = c + Pt{s * (0.02f + 0.13f * g), std::sin(g) * b.corna_l * 0.62f, -(1 - std::cos(g)) * b.corna_l * 0.44f}; q.osso(a0, e, 0.042f - 0.003f * static_cast<float>(i), 0.040f - 0.003f * static_cast<float>(i), {LEGNO, i & 1 ? 8.0f : 5.5f}); a0 = e; } }
    if (b.corna == 2) {
      const Pt g1 = c + Pt{s * b.corna_l * 0.30f, b.corna_l * 0.38f, -b.corna_l * 0.20f}, g2 = g1 + Pt{s * b.corna_l * 0.16f, b.corna_l * 0.40f, b.corna_l * 0.10f}, g3 = g2 + Pt{-s * b.corna_l * 0.08f, b.corna_l * 0.30f, b.corna_l * 0.08f};
      q.osso(c, g1, 0.026f, 0.022f, palco); q.osso(g1, g2, 0.022f, 0.018f, palco); q.osso(g2, g3, 0.018f, 0.008f, palco);
      for (const Pt& p : {mezzo(c, g1, 0.4f), g1, g2}) q.osso(p, p + Pt{s * 0.04f, b.corna_l * 0.20f, b.corna_l * 0.24f}, 0.017f, 0.007f, palco);
    }
  }
  if (b.criniera) for (int i = 0; i < 6; ++i) { const Pt p = mezzo(base, nuca, static_cast<float>(i) / 5) + Pt{0, b.grosso * 0.32f, -b.grosso * 0.30f}; q.osso(p, p + Pt{0, corre ? 0.06f : -0.16f, corre ? -0.24f : -0.05f}, 0.055f, 0.030f, b.fiocco); }
  if (b.campana) { const Pt p = mezzo(base, nuca, 0.55f) + Pt{0, -b.grosso * 0.62f, 0.05f}; q.osso(p, p + Pt{0, -0.10f, 0}, 0.05f, 0.075f, {ARANCIO, 10}); }
  if (b.botte) { const Pt p = mezzo(base, nuca, 0.7f) + Pt{0, -b.grosso * 0.80f, 0.08f}; q.osso(p + Pt{-0.08f, 0, 0}, p + Pt{0.08f, 0, 0}, 0.065f, 0.065f, {LEGNO, 7, Motivo::bande, GRIGIO, 9}); }
  // coda
  const Pt c0 = tr(0, b.grosso * 0.45f, -mz * 0.98f);
  const float cg = corre ? b.coda_giu * 0.35f : b.coda_giu, on = 0.18f * std::sin(f);
  const Pt c1 = c0 + Pt{on * b.coda, -std::sin(cg) * b.coda * 0.6f, -std::cos(cg) * b.coda * 0.6f}, c2 = c1 + Pt{on * b.coda, -std::sin(cg * 1.15f) * b.coda * 0.4f, -std::cos(cg * 1.15f) * b.coda * 0.4f};
  q.osso(c0, c1, b.coda_r, b.coda_r * 1.05f, liscio(b.manto)); q.osso(c1, c2, b.coda_r * 1.2f, b.coda_r * 0.7f, b.fiocco);
}

struct Pennuto { float corpo, alto, zampa, collo, ala, becco; Colore piume, ali, testa, gambe, becco_c; bool ciuffo, coda_lunga; Colore punta; };
void uccello(Scultore& q, const Pennuto& b, Fare a, int k) {
  const float f = static_cast<float>(k) * PI_ / 2;
  const bool aria = a == Fare::vola || a == Fare::plana;
  const float y = aria ? b.ala * 0.55f + 0.05f : b.zampa + b.alto;
  const float ch = aria ? 0.05f : -0.28f;
  const Pt c{0, y, 0};
  q.palla(c, {b.alto * 0.86f, b.alto, b.corpo}, b.piume, 0, ch);
  const Pt coda = c + Pt{0, aria ? 0.0f : -b.corpo * 0.18f, -b.corpo * 0.85f};
  q.osso(coda, coda + Pt{0, aria ? 0.0f : -b.corpo * 0.15f, -b.corpo * (b.coda_lunga ? 1.7f : 0.65f)}, b.alto * 0.45f, b.alto * (b.coda_lunga ? 0.14f : 0.36f), b.ali);
  const Pt spalla = c + Pt{0, b.alto * 0.35f, b.corpo * 0.62f};
  const bool giu = a == Fare::bruca;
  const Pt testa = aria ? spalla + Pt{0, b.collo * 0.18f, b.collo * 0.98f} : giu ? spalla + Pt{0, -std::min(b.collo + b.zampa * 0.5f, y - 0.04f) * (k ? 1.0f : 0.92f), b.corpo * 0.6f + b.collo * 0.25f} : spalla + Pt{0, b.collo * 0.96f, b.collo * 0.26f + (a == Fare::cammina ? 0.03f * std::sin(f * 2) : 0)};
  const float rt = std::max(0.022f, b.alto * 0.42f);
  if (!aria && b.collo > b.corpo * 1.1f && !giu) { const Pt g = mezzo(spalla, testa) + Pt{0, 0, -b.collo * 0.16f}; q.osso(spalla, g, rt * 0.9f, rt * 0.62f, b.piume); q.osso(g, testa, rt * 0.62f, rt * 0.62f, b.testa); }
  else q.osso(spalla, testa, std::max(rt * 0.75f, b.alto * 0.40f), rt * 0.75f, b.testa);
  q.palla(testa, {rt, rt, rt * 1.25f}, b.testa);
  q.osso(testa + Pt{0, -rt * 0.1f, rt}, testa + Pt{0, -rt * 0.5f - (giu ? b.becco * 0.7f : 0), rt + b.becco}, rt * 0.42f, rt * 0.10f, b.becco_c);
  for (const float s : {-1.0f, 1.0f}) q.palla(testa + Pt{s * rt * 0.8f, rt * 0.2f, rt * 0.5f}, {rt * 0.22f, rt * 0.22f, rt * 0.22f}, {GRIGIO, 0});
  if (b.ciuffo) q.osso(testa + Pt{0, rt * 0.8f, 0}, testa + Pt{0, rt * 1.6f, -rt * 1.2f}, rt * 0.4f, rt * 0.2f, b.ciuffo && b.becco_c.r == ARANCIO && b.testa.r == GRIGIO ? Colore{ROSSO, 8} : b.ali);
  if (aria) {
    const float su = a == Fare::plana ? 0.14f : 0.72f * std::cos(f), g = a == Fare::plana ? 0.10f : 0.55f * std::cos(f - 0.9f);
    for (const float s : {-1.0f, 1.0f}) {
      const Pt r = c + Pt{s * b.alto * 0.6f, b.alto * 0.4f, b.corpo * 0.25f}, m = r + Pt{s * b.ala * 0.24f * std::cos(su), b.ala * 0.24f * std::sin(su), b.corpo * 0.12f}, e = m + Pt{s * b.ala * 0.28f * std::cos(g), b.ala * 0.28f * std::sin(g), -b.corpo * 0.25f};
      const float l = b.corpo * 0.95f;
      q.telo(r, m, m + Pt{0, 0, -l}, r + Pt{0, 0, -l}, b.ali); q.telo(m, e, e + Pt{0, 0, -l * 0.35f}, m + Pt{0, 0, -l}, b.punta);
      q.osso(r, m, b.alto * 0.16f, b.alto * 0.12f, b.ali); q.osso(m, e, b.alto * 0.12f, b.alto * 0.05f, b.punta);
    }
    if (b.zampa > 0.3f) for (const float s : {-1.0f, 1.0f}) q.osso(c + Pt{s * 0.03f, -b.alto * 0.4f, -b.corpo * 0.5f}, c + Pt{s * 0.03f, -b.alto * 0.3f, -b.corpo * 0.6f - b.zampa * 0.8f}, 0.013f, 0.011f, b.gambe);
    return;
  }
  for (const float s : {-1.0f, 1.0f}) {            // ali chiuse e zampe
    q.palla(c + Pt{s * b.alto * 0.62f, b.alto * 0.12f, -b.corpo * 0.12f}, {b.alto * 0.34f, b.alto * 0.74f, b.corpo * 0.88f}, b.ali, 0, ch);
    q.palla(c + Pt{s * b.alto * 0.50f, -b.corpo * 0.12f, -b.corpo * 0.80f}, {b.alto * 0.22f, b.alto * 0.34f, b.corpo * 0.40f}, b.punta, 0, ch);
    const float ap = a == Fare::cammina || a == Fare::corre ? std::sin(f + (s > 0 ? PI_ : 0)) * b.zampa * (a == Fare::corre ? 0.8f : 0.45f) : 0;
    const Pt an = c + Pt{s * b.alto * 0.35f, -b.alto * 0.7f, 0}, pi{s * b.alto * 0.35f, 0.01f, ap};
    const Pt gi = piega(an, pi, (an.y) * 0.54f, an.y * 0.54f, {0, 0, -1});
    q.osso(an, gi, std::max(0.010f, b.alto * 0.10f), 0.010f, b.gambe); q.osso(gi, pi, 0.010f, 0.010f, b.gambe); q.osso(pi, pi + Pt{0, 0, b.alto * 0.42f}, 0.012f, 0.010f, b.gambe);
  }
}

Bestia bestia(Specie s, std::uint32_t seme) {
  const float c = a_caso(static_cast<int>(seme & 0xffff), 9, 402);
  const Colore nero{GRIGIO, 2.5f}, bianco{GRIGIO, 14};
  switch (s) {
    case Specie::cavallo: { const Colore m = c < 0.3f ? Colore{LEGNO, 6} : c < 0.55f ? Colore{LEGNO, 9} : c < 0.75f ? Colore{GRIGIO, 12} : c < 0.9f ? Colore{GRIGIO, 3} : Colore{LEGNO, 6, Motivo::macchie, GRIGIO, 14};
      return {1.32f, 1.52f, 0.30f, 0.045f, 0.62f, 0.85f, {0.125f, 0.160f, 0.27f}, 0.24f, 0.14f, 0.75f, 0.045f, 1.25f, m, scuro(liscio(m), 1.5f), liscio(m), {GRIGIO, 4}, c < 0.55f ? nero : Colore{GRIGIO, 6}, 0, 0, true, false, false, false}; }
    case Specie::bufalo: { const Colore m = c < 0.5f ? Colore{LEGNO, 7, Motivo::macchie, GRIGIO, 14} : Colore{LEGNO, 5, Motivo::macchie, CEMENTO, 13};
      return {1.55f, 1.40f, 0.36f, 0.055f, 0.36f, 0.25f, {0.14f, 0.16f, 0.24f}, 0.18f, 0.16f, 0.85f, 0.025f, 1.5f, m, liscio(m), liscio(m), {ROSA, 10}, nero, 1, 0.95f, false, false, false, false}; }
    case Specie::mucca: { const Colore m = c < 0.45f ? Colore{GRIGIO, 14, Motivo::macchie, GRIGIO, 2.5f} : c < 0.8f ? Colore{LEGNO, 9, Motivo::macchie, GRIGIO, 14} : Colore{LEGNO, 7};
      return {1.55f, 1.42f, 0.38f, 0.055f, 0.36f, 0.25f, {0.14f, 0.16f, 0.24f}, 0.18f, 0.17f, 0.85f, 0.022f, 1.5f, m, {m.r, m.l - 1}, liscio(m), {ROSA, 11}, nero, 4, 0.20f, false, true, false, false}; }
    case Specie::coyote: return {0.72f, 0.60f, 0.135f, 0.022f, 0.24f, 0.55f, {0.075f, 0.075f, 0.11f}, 0.12f, 0.12f, 0.42f, 0.050f, 0.95f, {CEMENTO, 8, Motivo::macchie, LEGNO, 8}, {LEGNO, 8}, {CEMENTO, 9}, nero, {GRIGIO, 4}, 0, 0, false, false, false, false};
    case Specie::volpe: return {0.60f, 0.42f, 0.105f, 0.018f, 0.18f, 0.50f, {0.066f, 0.062f, 0.09f}, 0.10f, 0.10f, 0.44f, 0.060f, 0.55f, {ARANCIO, 7}, {GRIGIO, 2.5f}, {ARANCIO, 7.5f}, nero, bianco, 0, 0, false, false, false, false};
    case Specie::lepre: return {0.36f, 0.26f, 0.085f, 0.018f, 0.09f, 0.75f, {0.048f, 0.052f, 0.066f}, 0.035f, 0.17f, 0.07f, 0.030f, -0.4f, {CEMENTO, 8}, {CEMENTO, 9}, {CEMENTO, 8}, {GRIGIO, 4}, bianco, 0, 0, false, false, false, false};
    case Specie::marmotta: return {0.42f, 0.24f, 0.115f, 0.024f, 0.07f, 0.50f, {0.060f, 0.060f, 0.075f}, 0.03f, 0.04f, 0.18f, 0.035f, 0.5f, {LEGNO, 7.5f}, {LEGNO, 6}, {LEGNO, 6}, {GRIGIO, 3}, {LEGNO, 4}, 0, 0, false, false, false, false};
    case Specie::stambecco: return {0.98f, 0.94f, 0.215f, 0.036f, 0.30f, 0.80f, {0.085f, 0.095f, 0.14f}, 0.10f, 0.12f, 0.15f, 0.030f, 0.6f, {LEGNO, 8}, {LEGNO, 5}, {LEGNO, 9}, {GRIGIO, 5}, {GRIGIO, 4}, 3, 0.72f, false, false, false, false};
    case Specie::cervo: return {1.18f, 1.24f, 0.225f, 0.034f, 0.55f, 0.95f, {0.085f, 0.095f, 0.16f}, 0.15f, 0.17f, 0.13f, 0.035f, 0.9f, {LEGNO, 7.5f}, {LEGNO, 6}, {LEGNO, 8}, nero, {CEMENTO, 13}, c < 0.55f ? 2 : 0, 0.85f, false, false, false, false};
    case Specie::sanbernardo: return {0.82f, 0.74f, 0.185f, 0.040f, 0.20f, 0.65f, {0.12f, 0.115f, 0.13f}, 0.08f, 0.11f, 0.42f, 0.045f, 0.5f, {GRIGIO, 14, Motivo::macchie, LEGNO, 7}, bianco, {LEGNO, 6}, nero, bianco, 0, 0, false, false, false, true};
    case Specie::cane: { const Colore m = c < 0.3f ? Colore{GRIGIO, 3, Motivo::macchie, GRIGIO, 14} : c < 0.6f ? Colore{LEGNO, 9} : c < 0.8f ? Colore{GRIGIO, 13, Motivo::macchie, GRIGIO, 2} : Colore{LEGNO, 5};
      return {0.62f, 0.52f, 0.125f, 0.024f, 0.19f, 0.75f, {0.075f, 0.080f, 0.10f}, 0.09f, 0.09f, 0.32f, 0.022f, -0.6f, m, {m.r, m.l}, liscio(m), nero, {m.r, m.l}, 0, 0, false, false, false, false}; }
    case Specie::gatto: { const Colore m = c < 0.3f ? Colore{GRIGIO, 2.5f} : c < 0.6f ? Colore{ARANCIO, 7, Motivo::bande, ARANCIO, 10} : Colore{GRIGIO, 8, Motivo::macchie, GRIGIO, 13};
      return {0.36f, 0.27f, 0.070f, 0.014f, 0.09f, 0.70f, {0.052f, 0.050f, 0.050f}, 0.018f, 0.055f, 0.32f, 0.014f, -1.0f, m, liscio(m), liscio(m), {ROSA, 9}, liscio(m), 0, 0, false, false, false, false}; }
    case Specie::maiale: return {0.98f, 0.66f, 0.255f, 0.040f, 0.12f, 0.10f, {0.13f, 0.13f, 0.17f}, 0.11f, 0.12f, 0.12f, 0.014f, -0.5f, c < 0.75f ? Colore{ROSA, 12} : Colore{ROSA, 12, Motivo::macchie, GRIGIO, 3}, {ROSA, 11}, {ROSA, 12}, {ROSA, 9}, {ROSA, 10}, 0, 0, false, false, false, false};
    default: { const Colore m = c < 0.9f ? Colore{CEMENTO, 13} : Colore{GRIGIO, 3};      // pecora
      return {0.82f, 0.74f, 0.235f, 0.028f, 0.18f, 0.55f, {0.075f, 0.085f, 0.12f}, 0.09f, 0.11f, 0.14f, 0.045f, 1.2f, m, {GRIGIO, 3}, {GRIGIO, c < 0.9f ? 3.0f : 5.0f}, {GRIGIO, 2}, m, 0, 0, false, false, true, false}; }
  }
}
Pennuto pennuto(Specie s, std::uint32_t seme) {
  const float c = a_caso(static_cast<int>(seme & 0xffff), 9, 403);
  const Colore nero{GRIGIO, 2.5f}, bianco{GRIGIO, 14}, giallo{ARANCIO, 11};
  switch (s) {
    case Specie::corridore: return {0.17f, 0.085f, 0.20f, 0.17f, 0.5f, 0.09f, {CEMENTO, 9, Motivo::macchie, LEGNO, 4}, {LEGNO, 4, Motivo::righe, CEMENTO, 11}, {LEGNO, 5}, {CEMENTO, 8}, {GRIGIO, 5}, true, true, {LEGNO, 4}};
    case Specie::avvoltoio: return {0.32f, 0.17f, 0.22f, 0.16f, 2.3f, 0.07f, {LEGNO, 2.5f}, {LEGNO, 2.5f}, {ROSSO, 7}, {CEMENTO, 8}, {CEMENTO, 13}, false, false, {GRIGIO, 5}};
    case Specie::fenicottero: return {0.27f, 0.135f, 0.62f, 0.60f, 1.5f, 0.10f, {ROSA, 11.5f}, {ROSA, 10}, {ROSA, 12}, {ROSA, 9}, {GRIGIO, 3}, false, false, nero};
    case Specie::gabbiano: return {0.20f, 0.085f, 0.08f, 0.08f, 1.3f, 0.06f, bianco, {GRIGIO, 10}, bianco, giallo, giallo, false, false, nero};
    case Specie::ara: { const bool r = c < 0.55f; return {0.20f, 0.090f, 0.07f, 0.07f, 1.0f, 0.055f, r ? Colore{ROSSO, 9} : Colore{ARANCIO, 12}, r ? Colore{BLU, 8} : Colore{BLU, 10}, r ? Colore{ROSSO, 9} : Colore{BLU, 9}, {GRIGIO, 5}, {GRIGIO, r ? 13.0f : 3.0f}, false, true, r ? Colore{ARANCIO, 11} : Colore{BLU, 7}}; }
    case Specie::aquila: return {0.36f, 0.16f, 0.14f, 0.12f, 2.1f, 0.08f, {LEGNO, 4}, {LEGNO, 5}, {LEGNO, 8}, giallo, giallo, false, false, {LEGNO, 3}};
    case Specie::piccione: { const Colore p = c < 0.7f ? Colore{GRIGIO, 8} : c < 0.88f ? Colore{GRIGIO, 13} : Colore{LEGNO, 7}; return {0.135f, 0.065f, 0.045f, 0.065f, 0.66f, 0.025f, p, {p.r, p.l + 1.5f, Motivo::righe, GRIGIO, 3}, c < 0.7f ? Colore{VERDE, 5} : p, {ROSSO, 9}, {GRIGIO, 4}, false, false, {GRIGIO, 4}}; }
    case Specie::corvo: return {0.20f, 0.080f, 0.07f, 0.07f, 0.95f, 0.06f, nero, {BLU, 1.5f}, nero, nero, {GRIGIO, 3}, false, false, nero};
    case Specie::gallina: { const Colore p = c < 0.5f ? Colore{LEGNO, 7} : c < 0.85f ? bianco : nero; return {0.165f, 0.120f, 0.09f, 0.13f, 0.5f, 0.035f, p, scuro(p, 1.5f), p, giallo, giallo, true, false, scuro(p, 3)}; }
    case Specie::oca: return {0.28f, 0.140f, 0.12f, 0.36f, 1.5f, 0.08f, bianco, {GRIGIO, 13}, bianco, {ARANCIO, 8}, {ARANCIO, 8}, false, false, {GRIGIO, 11}};
    case Specie::cicogna: return {0.30f, 0.135f, 0.46f, 0.36f, 1.9f, 0.19f, bianco, bianco, bianco, {ROSSO, 9}, {ROSSO, 9}, false, false, nero};
    default: return {0.075f, 0.030f, 0.02f, 0.03f, 0.34f, 0.012f, bianco, {BLU, 3}, {BLU, 3}, nero, nero, false, true, {BLU, 2}};      // rondine
  }
}
void strisciante(Scultore& q, Specie s, Fare a, int k) {
  const float f = static_cast<float>(k) * PI_ / 2, mv = a == Fare::cammina || a == Fare::corre ? 1.0f : 0.0f;
  if (s == Specie::tartaruga) {
    const Colore g{VERDE, 4.5f, Motivo::scacchi, LEGNO, 6}, p{VERDE, 7};
    q.palla({0, 0.16f, 0}, {0.36f, 0.20f, 0.46f}, g); q.palla({0, 0.09f, 0}, {0.37f, 0.06f, 0.48f}, {CEMENTO, 11});
    q.osso({0, 0.14f, 0.42f}, {0, 0.20f, 0.60f}, 0.055f, 0.065f, p); q.palla({0, 0.21f, 0.64f}, {0.065f, 0.060f, 0.09f}, p);
    for (const float x : {-1.0f, 1.0f}) { const float o = mv * 0.14f * std::sin(f + (x > 0 ? PI_ : 0)); q.palla({x * 0.42f, 0.06f, 0.24f + o}, {0.24f, 0.030f, 0.09f}, p, x * 0.5f); q.palla({x * 0.30f, 0.05f, -0.40f - o * 0.5f}, {0.13f, 0.025f, 0.08f}, p, -x * 0.6f); q.palla({x * 0.05f, 0.235f, 0.68f}, {0.014f, 0.014f, 0.014f}, {GRIGIO, 0}); }
    return;
  }
  const Colore v{VERDE, 7, Motivo::macchie, VERDE, 9}, z{VERDE, 6};      // iguana
  const float on = 0.05f * std::sin(f) * mv;
  q.osso({0, 0.12f, -0.22f}, {0, 0.14f, 0.22f}, 0.075f, 0.085f, v); q.osso({0, 0.15f, 0.22f}, {0, 0.24f, 0.36f}, 0.060f, 0.050f, v); q.osso({0, 0.245f, 0.36f}, {0, 0.225f, 0.48f}, 0.052f, 0.030f, v);
  q.palla({0, 0.16f, 0.36f}, {0.018f, 0.075f, 0.06f}, {ARANCIO, 9});
  Pt c{0, 0.11f, -0.24f}; for (int i = 1; i <= 6; ++i) { const Pt e{0.09f * std::sin(static_cast<float>(i) * 0.9f) + on * static_cast<float>(i), 0.11f - 0.014f * static_cast<float>(i), -0.24f - 0.13f * static_cast<float>(i)}; q.osso(c, e, 0.060f - 0.008f * static_cast<float>(i - 1), 0.060f - 0.008f * static_cast<float>(i), i & 1 ? v : Colore{LEGNO, 5}); c = e; }
  for (int i = 0; i < 9; ++i) { const float zz = 0.34f - 0.075f * static_cast<float>(i), yy = 0.215f + (i < 2 ? 0.08f - 0.03f * static_cast<float>(i) : 0); q.osso({0, yy, zz}, {0, yy + 0.055f, zz - 0.03f}, 0.013f, 0.006f, {ARANCIO, 8}); }
  for (const float x : {-1.0f, 1.0f}) for (const float zz : {-0.17f, 0.17f}) { const float o = 0.06f * mv * std::sin(f + (x * zz > 0 ? PI_ : 0)); q.osso({x * 0.06f, 0.11f, zz}, {x * 0.16f, 0.09f, zz + 0.02f}, 0.030f, 0.024f, z); q.osso({x * 0.16f, 0.09f, zz + 0.02f}, {x * 0.18f, 0.02f, zz + 0.05f + o}, 0.024f, 0.022f, z); }
}
void delfino(Scultore& q, int k) {                 // il balzo: sale, si inarca, scende
  const Colore d{BLU, 4.5f}, p{GRIGIO, 13};
  const float ch = 0.75f - 0.5f * static_cast<float>(k), c = std::cos(ch), s = std::sin(ch), y = 0.9f;
  const auto m = [&](float yy, float z) { const float u = yy - z * z * 0.10f; return Pt{0, y + u * c + z * s, z * c - u * s}; };
  for (int i = 0; i < 12; ++i) { const float z = -1.05f + static_cast<float>(i) * 0.18f, r = 0.25f * std::sqrt(std::max(0.02f, 1 - (z - 0.1f) * (z - 0.1f) / 1.45f)); q.osso(m(0, z), m(0, z + 0.18f), r, r, d); q.osso(m(-0.07f, z), m(-0.07f, z + 0.16f), r * 0.88f, r * 0.88f, p); q.osso(m(0.05f, z), m(0.05f, z + 0.16f), r * 0.94f, r * 0.94f, d); }
  q.osso(m(-0.02f, 1.05f), m(-0.05f, 1.38f), 0.095f, 0.045f, d); q.osso(m(0.22f, -0.05f), m(0.48f, -0.26f), 0.075f, 0.020f, d);
  for (const float x : {-1.0f, 1.0f}) { q.osso(m(0, -1.05f), m(0.02f, -1.26f) + Pt{x * 0.30f, 0, 0}, 0.070f, 0.020f, d); q.osso(m(-0.10f, 0.42f) + Pt{x * 0.18f, 0, 0}, m(-0.30f, 0.16f) + Pt{x * 0.40f, 0, 0}, 0.055f, 0.020f, d); q.palla(m(0.04f, 0.98f) + Pt{x * 0.13f, 0, 0}, {0.022f, 0.022f, 0.022f}, {GRIGIO, 0}); }
}
}  // namespace

const Razza& razza(Specie s) { return RAZZE[static_cast<size_t>(s)]; }
int specie(const std::string& k) { for (size_t i = 0; i < SPECIE; ++i) if (k == RAZZE[i].chiave) return static_cast<int>(i); return -1; }

Animale alleva(Specie s, std::uint32_t seme) {
  Animale a;
  const auto fai = [&](Fare f, float largo, float alto, float densita, auto&& dipingi) {
    for (int k = 0; k < PASSI_FARE[static_cast<size_t>(f)]; ++k) a.atti[static_cast<size_t>(f)].push_back(ritrai(largo, alto, 0.05f, [&](Scultore& q) { dipingi(q, f, k); }, densita));
  };
  if (s == Specie::delfino) { for (int k = 0; k < 4; ++k) a.atti[static_cast<size_t>(Fare::vola)].push_back(ritrai(3.2f, 2.6f, 0.5f, [&](Scultore& q) { delfino(q, k); }, 30)); return a; }
  if (s == Specie::tartaruga || s == Specie::iguana) { for (const Fare f : {Fare::fermo, Fare::cammina, Fare::corre}) fai(f, s == Specie::iguana ? 1.9f : 1.6f, 0.62f, 60, [&](Scultore& q, Fare ff, int k) { strisciante(q, s, ff, k); }); return a; }
  const bool ucc = razza(s).vola || s == Specie::corridore || s == Specie::gallina;
  if (ucc) {
    const Pennuto p = pennuto(s, seme);
    const float d = std::clamp(26 / std::max(p.corpo, 0.10f), 40.0f, 170.0f), h = p.zampa + p.alto * 2 + p.collo + 0.16f, l = 2.5f * p.corpo * (p.coda_lunga ? 1.6f : 1.1f) + p.collo * 1.3f + p.becco * 2;
    for (const Fare f : {Fare::fermo, Fare::bruca, Fare::cammina, Fare::corre}) fai(f, l, h, d, [&](Scultore& q, Fare ff, int k) { uccello(q, p, ff, k); });
    if (razza(s).vola || s == Specie::gallina) for (const Fare f : {Fare::vola, Fare::plana}) fai(f, std::max(p.ala * 1.25f, l * 1.5f), p.ala * 1.1f + 0.1f, std::min(d, 72 / p.ala), [&](Scultore& q, Fare ff, int k) { uccello(q, p, ff, k); });
    return a;
  }
  const Bestia b = bestia(s, seme);
  const float l = (b.lungo + b.collo + b.testa.z + b.muso + b.coda * 0.7f) * 1.28f, h = b.garrese + (b.collo * std::sin(b.alza) + b.testa.y * 2.2f) + (b.corna == 2 ? b.corna_l * 1.1f : b.corna == 3 ? b.corna_l * 0.6f : b.orecchi) + 0.12f, d = std::clamp(84 / std::max(l, 0.5f), 30.0f, 90.0f);
  for (const Fare f : {Fare::fermo, Fare::bruca, Fare::cammina, Fare::corre, Fare::riposa}) fai(f, std::max(l, b.corna == 1 ? b.corna_l * 2.4f : 0), h, d, [&](Scultore& q, Fare ff, int k) { quadrupede(q, b, ff, k); });
  return a;
}

// ---- le cose -------------------------------------------------------------------------------------------------------
namespace {
// lettere di tre per cinque, per striscioni e cartelloni; le insegne sono di ditte che non esistono
const char* lettera(char c) {
  switch (c) {
    case 'A': return ".#.#.#####.##.#"; case 'B': return "##.#.###.#.###."; case 'C': return "####..#..#..###"; case 'D': return "##.#.##.##.###."; case 'E': return "####..##.#..###"; case 'F': return "####..##.#..#.."; case 'G': return "####..#.##.####"; case 'H': return "#.##.#####.##.#";
    case 'I': return "###.#..#..#.###"; case 'L': return "#..#..#..#..###"; case 'M': return "#.#####.##.##.#"; case 'N': return "##.#.##.##.##.#"; case 'O': return "####.##.##.####"; case 'P': return "####.#####..#.."; case 'R': return "##.#.###.#.##.#"; case 'S': return "####..###..####";
    case 'T': return "###.#..#..#..#."; case 'U': return "#.##.##.##.####"; case 'V': return "#.##.##.##.#.#."; case 'X': return "#.##.#.#.#.##.#"; case 'Z': return "###..#.#.#..###"; case '!': return ".#..#..#.....#."; default: return "...............";
  }
}
constexpr const char* INSEGNE[] = {"MELCHIOR", "OLIO VOLPE", "GOMME ORSA", "TURBOLA", "CAFFE ZENO", "RADIO LUNA", "FRENI NOVA"};
void scrivi(Scultore& q, const std::string& w, float y, float largo, float alto, float z, const Colore& c) {      // dritta da davanti
  const float u = largo / (static_cast<float>(w.size()) * 4 - 1), v = alto / 5;
  for (size_t i = 0; i < w.size(); ++i) { const char* g = lettera(w[i]); for (size_t j = 0; g[j]; ++j) if (g[j] == '#') q.scatola({largo / 2 - u * (static_cast<float>(i * 4 + j % 3) + 0.5f), y + v * (2 - static_cast<float>(j / 3)), z}, {u * 0.52f, v * 0.52f, 0.004f}, c); }
}
constexpr Arnese ARNESI[COSE] = {{"balla", "balla di paglia", 0.55f, true}, {"cono", "cono", 0.2f, true}, {"transenna", "transenna", 0.9f, true}, {"gomme", "pila di gomme", 0.4f, true}, {"ombrellone", "ombrellone", 0.4f, true},
                                 {"sdraio", "sedia pieghevole", 0.35f, true}, {"tenda", "tenda", 1.6f, false}, {"falo", "falò", 0.8f, false}, {"faro", "torre faro", 0.4f, false}, {"striscione", "striscione", 2.0f, false}, {"cassette", "pila di cassette", 0.5f, true}, {"bidone", "bidone", 0.35f, true}};
constexpr Velivolo VELIVOLI[VOLI] = {{"mongolfiera", "Mongolfiera", 24, 2.2f, true, false}, {"dirigibile", "Dirigibile", 20, 9, true, true}, {"aereo", "Aereo con striscione", 4, 30, true, false},
                                     {"elicottero", "Elicottero della televisione", 5, 22, false, true}, {"parapendio", "Parapendio", 7, 8, true, false}, {"aquilone", "Aquilone", 2, 0, false, false}};
}  // namespace
const Arnese& arnese(Cosa c) { return ARNESI[static_cast<size_t>(c)]; }
int cosa(const std::string& k) { for (size_t i = 0; i < COSE; ++i) if (k == ARNESI[i].chiave) return static_cast<int>(i); return -1; }
const Velivolo& velivolo(Volo v) { return VELIVOLI[static_cast<size_t>(v)]; }
int volo(const std::string& k) { for (size_t i = 0; i < VOLI; ++i) if (k == VELIVOLI[i].chiave) return static_cast<int>(i); return -1; }

std::vector<Giro> foggia(Cosa c, int scenario, std::uint32_t s) {
  std::vector<Giro> r;
  const float a = a_caso(static_cast<int>(s & 0xffff), 3, 404);
  const Colore vivi[5] = {{ROSSO, 9, Motivo::spicchi, GRIGIO, 14}, {BLU, 9, Motivo::spicchi, GRIGIO, 14}, {ARANCIO, 12, Motivo::spicchi, ROSSO, 9}, {VERDE, 9, Motivo::spicchi, GRIGIO, 14}, {ROSA, 11, Motivo::spicchi, ARANCIO, 13}};
  const Colore v = vivi[static_cast<size_t>(a * 4.99f)];
  switch (c) {
    case Cosa::balla:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.5f, 1.05f, 0.05f, [&](Scultore& q) {
        const float h = g ? 0.45f : 0.24f, l = g ? 0.24f : 0.45f;
        q.scatola({0, h, 0}, {l, h, 0.27f}, {ARANCIO, 10, Motivo::lana}); q.scatola({0, h, 0}, {l * 1.01f, h * 0.10f, 0.275f}, {SUOLO, 7});
        for (int i = 0; i < 26; ++i) { const float x = (a_caso(i, 1, s) - 0.5f) * 2 * l, y = a_caso(i, 2, s) * h * 2, z = a_caso(i, 3, s) < 0.5f ? -0.28f : 0.28f; q.osso({x, y, z}, {x + (a_caso(i, 4, s) - 0.5f) * 0.16f, y + (a_caso(i, 5, s) - 0.5f) * 0.10f, z * 1.12f}, 0.006f, 0.006f, {ARANCIO, 12.5f}); }
        for (const float x : {-0.5f, 0.5f}) q.scatola({x * l, h, 0}, {0.012f, h * 1.012f, 0.276f}, {ROSSO, 6});
      }, 56));
      break;
    case Cosa::cono:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.0f, 0.8f, 0.04f, [&](Scultore& q) {
        const Pt p = g ? Pt{0, 0.13f, -0.3f} : Pt{0, 0.02f, 0}, d = g ? Pt{0, 0.06f, 0.62f} : Pt{0, 0.66f, 0};
        if (g) q.scatola(p, {0.18f, 0.16f, 0.018f}, {GRIGIO, 3}); else q.scatola({0, 0.02f, 0}, {0.19f, 0.02f, 0.19f}, {GRIGIO, 3});
        for (int i = 0; i < 6; ++i) { const float f0 = static_cast<float>(i) / 6, f1 = static_cast<float>(i + 1) / 6; q.osso(p + d * f0, p + d * f1, 0.145f - 0.115f * f0, 0.145f - 0.115f * f1, i == 2 || i == 4 ? Colore{GRIGIO, 14} : Colore{ARANCIO, 7}); }
      }, 72));
      break;
    case Cosa::transenna:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(2.4f, 1.3f, 0.05f, [&](Scultore& q) {
        const Colore m{GRIGIO, 10};
        const auto p = [&](float x, float y) { return g ? Pt{x, 0.05f, y - 0.5f} : Pt{x, y, 0}; };
        q.osso(p(-1.08f, 0.18f), p(-1.08f, 1.08f), 0.022f, 0.022f, m); q.osso(p(1.08f, 0.18f), p(1.08f, 1.08f), 0.022f, 0.022f, m); q.osso(p(-1.08f, 1.08f), p(1.08f, 1.08f), 0.024f, 0.024f, m); q.osso(p(-1.08f, 0.20f), p(1.08f, 0.20f), 0.020f, 0.020f, m);
        for (int i = 1; i < 14; ++i) { const float x = -1.08f + 2.16f * static_cast<float>(i) / 14; q.osso(p(x, 0.2f), p(x, 1.07f), 0.009f, 0.009f, m); }
        if (!g) { for (const float x : {-0.8f, 0.8f}) q.osso({x, 0.03f, -0.28f}, {x, 0.03f, 0.28f}, 0.020f, 0.020f, m); q.scatola({0, 0.72f, 0.03f}, {0.92f, 0.24f, 0.006f}, {a < 0.33f ? ROSSO : a < 0.66f ? BLU : VERDE, 8}); scrivi(q, INSEGNE[(s / 5 + static_cast<std::uint32_t>(scenario)) % std::size(INSEGNE)], 0.72f, 1.68f, 0.26f, 0.04f, {GRIGIO, 15}); }
      }, 48));
      break;
    case Cosa::gomme:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.6f, 1.15f, 0.05f, [&](Scultore& q) {
        for (int i = 0; i < 4; ++i) { const Pt p = g ? Pt{(static_cast<float>(i) - 1.5f) * 0.36f, 0.12f + (i == 2 ? 0.16f : 0), (i & 1) ? 0.12f : -0.10f} : Pt{0.02f * static_cast<float>(i & 1), 0.12f + 0.22f * static_cast<float>(i), 0}; for (int k = 0; k < 16; ++k) { const float t = static_cast<float>(k) * PI_ / 8, u = t + PI_ / 8; q.osso(p + Pt{std::cos(t) * 0.23f, 0, std::sin(t) * 0.23f}, p + Pt{std::cos(u) * 0.23f, 0, std::sin(u) * 0.23f}, 0.10f, 0.10f, i & 1 ? Colore{GRIGIO, 13} : (s & 1) ? Colore{ROSSO, 8} : Colore{GRIGIO, 4}); } }
      }, 48));
      break;
    case Cosa::ombrellone:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(2.8f, 2.6f, 0.05f, [&](Scultore& q) {
        if (!g) { q.osso({0, 0, 0}, {0, 2.3f, 0}, 0.025f, 0.022f, {GRIGIO, 13}); for (int i = 0; i < 26; ++i) { const float f = static_cast<float>(i) / 25; q.palla({0, 2.34f - 0.46f * f * f, 0}, {0.05f + 1.15f * f, 0.028f, 0.05f + 1.15f * f}, v); } }
        else { q.osso({0, 0.9f, -0.2f}, {0, 0.1f, 1.1f}, 0.025f, 0.022f, {GRIGIO, 13}); q.palla({0, 0.72f, -0.35f}, {1.1f, 0.72f, 0.24f}, v, 0, 0.5f); }
      }, 40));
      break;
    case Cosa::sdraio:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.2f, 1.05f, 0.05f, [&](Scultore& q) {
        const Colore t{v.r, v.l, Motivo::bande, GRIGIO, 14}, m{GRIGIO, 11};
        if (g) { q.telo({-0.25f, 0.06f, -0.4f}, {0.25f, 0.06f, -0.4f}, {0.25f, 0.16f, 0.3f}, {-0.25f, 0.16f, 0.3f}, t); q.osso({-0.3f, 0.05f, -0.4f}, {0.3f, 0.2f, 0.4f}, 0.016f, 0.016f, m); return; }
        q.telo({-0.25f, 0.42f, 0.22f}, {0.25f, 0.42f, 0.22f}, {0.25f, 0.38f, -0.18f}, {-0.25f, 0.38f, -0.18f}, t); q.telo({-0.25f, 0.38f, -0.18f}, {0.25f, 0.38f, -0.18f}, {0.25f, 0.92f, -0.30f}, {-0.25f, 0.92f, -0.30f}, t);
        for (const float x : {-0.27f, 0.27f}) { q.osso({x, 0, -0.26f}, {x, 0.60f, 0.22f}, 0.014f, 0.014f, m); q.osso({x, 0, 0.24f}, {x, 0.92f, -0.30f}, 0.014f, 0.014f, m); q.osso({x, 0.60f, -0.22f}, {x, 0.60f, 0.24f}, 0.022f, 0.022f, {LEGNO, 8}); }
      }, 64));
      break;
    case Cosa::tenda:
      r.push_back(ritrai(4.0f, 2.2f, 0.05f, [&](Scultore& q) {
        const Colore t = a < 0.35f ? Colore{ARANCIO, 9} : a < 0.7f ? Colore{BLU, 8} : Colore{VERDE, 7};
        for (int i = 0; i < 12; ++i) { const float z0 = -1.2f + 0.2f * static_cast<float>(i), k0 = 1 - 0.10f * std::fabs(z0); for (const float x : {-1.0f, 1.0f}) q.telo({0, 1.55f * k0, z0}, {0, 1.55f * k0, z0 + 0.21f}, {x * 1.15f, 0.02f, z0 + 0.21f}, {x * 1.15f, 0.02f, z0}, i & 3 ? t : scuro(t, 1.2f)); }
        for (const float x : {-1.0f, 1.0f}) q.telo({0, 1.36f, 1.20f}, {x * 0.10f, 1.2f, 1.20f}, {x * 1.12f, 0.02f, 1.20f}, {x * 0.35f, 0.02f, 1.20f}, scuro(t, 1.5f));
        q.telo({0, 1.36f, 1.17f}, {0.38f, 0.02f, 1.17f}, {-0.38f, 0.02f, 1.17f}, {0, 1.3f, 1.17f}, {GRIGIO, 1}); q.osso({0, 0, 1.22f}, {0, 1.5f, 1.22f}, 0.02f, 0.02f, {LEGNO, 9});
        for (const float x : {-1.0f, 1.0f}) q.osso({0, 1.4f, x * 1.2f}, {0, 0.02f, x * 1.8f}, 0.006f, 0.006f, {GRIGIO, 13});
      }, 40));
      break;
    case Cosa::falo:
      for (int k = 0; k < 4; ++k) r.push_back(ritrai(1.8f, 1.8f, 0.05f, [&](Scultore& q) {
        for (int i = 0; i < 9; ++i) { const float t = static_cast<float>(i) * PI_ / 4.5f; q.palla({std::cos(t) * 0.52f, 0.07f, std::sin(t) * 0.52f}, {0.12f, 0.09f, 0.12f}, {CEMENTO, 6}); }
        for (int i = 0; i < 5; ++i) { const float t = static_cast<float>(i) * 1.257f; q.osso({std::cos(t) * 0.36f, 0.06f, std::sin(t) * 0.36f}, {-std::cos(t) * 0.05f, 0.42f, -std::sin(t) * 0.05f}, 0.055f, 0.045f, {LEGNO, 3}); }
        for (int i = 0; i < 11; ++i) { const float t = a_caso(i, k, 21) * 6.28f, d = 0.24f * a_caso(i, k, 22), h = 0.45f + 0.80f * a_caso(i, k, 23) * (1 - d * 2); q.osso({std::cos(t) * d, 0.16f, std::sin(t) * d}, {std::cos(t) * d * 0.4f + (a_caso(i, k, 24) - 0.5f) * 0.2f, h, std::sin(t) * d * 0.4f}, 0.11f, 0.015f, {ARANCIO, i % 3 ? 11.0f : 14.0f, Motivo::tinta, GRIGIO, 0, true}); }
        q.palla({0, 0.26f, 0}, {0.15f, 0.18f, 0.15f}, {ARANCIO, 15, Motivo::tinta, GRIGIO, 0, true});
      }, 44, 0.06f, true));
      break;
    case Cosa::faro:
      r.push_back(ritrai(3.0f, 9.0f, 0.05f, [&](Scultore& q) {
        const Colore m{GRIGIO, 8};
        q.scatola({0, 0.35f, 0}, {0.6f, 0.35f, 0.9f}, {ARANCIO, 9}); q.osso({-0.2f, 0.6f, 0}, {-0.08f, 8, 0}, 0.045f, 0.035f, m); q.osso({0.2f, 0.6f, 0}, {0.08f, 8, 0}, 0.045f, 0.035f, m);
        for (int i = 0; i < 12; ++i) { const float y = 0.8f + 0.6f * static_cast<float>(i), x = 0.19f - 0.009f * static_cast<float>(i); q.osso({i & 1 ? x : -x, y, 0}, {i & 1 ? -x : x, y + 0.6f, 0}, 0.018f, 0.018f, m); }
        q.osso({-1.1f, 8.1f, 0}, {1.1f, 8.1f, 0}, 0.05f, 0.05f, m);
        for (int i = 0; i < 4; ++i) { const float x = -0.99f + 0.66f * static_cast<float>(i); q.scatola({x, 8.42f, 0.02f}, {0.25f, 0.21f, 0.12f}, {GRIGIO, 4}); q.scatola({x, 8.40f, 0.15f}, {0.21f, 0.17f, 0.02f}, {GRIGIO, 14.5f, Motivo::tinta, GRIGIO, 0, true}); }
      }, 22));
      break;
    case Cosa::striscione:
      r.push_back(ritrai(5.0f, 2.1f, 0.05f, [&](Scultore& q) {
        const Colore t = a < 0.25f ? Colore{ROSSO, 8} : a < 0.5f ? Colore{BLU, 8} : a < 0.75f ? Colore{ARANCIO, 11} : Colore{VERNICE, 9};
        for (const float x : {-2.3f, 2.3f}) q.osso({x, 0, 0}, {x, 1.95f, 0}, 0.03f, 0.03f, {GRIGIO, 11});
        for (int i = 0; i < 12; ++i) { const float x0 = -2.28f + 0.38f * static_cast<float>(i), z0 = 0.05f * std::sin(static_cast<float>(i) * 1.1f), z1 = 0.05f * std::sin(static_cast<float>(i + 1) * 1.1f); q.telo({x0, 0.72f, z0}, {x0 + 0.38f, 0.72f, z1}, {x0 + 0.38f, 1.80f, z1}, {x0, 1.80f, z0}, t); }
        // le lettere, dritte da davanti: STUNTS, oppure un nome di pilota inventato
        static const char* const SCRITTE[5] = {"STUNTS", "FORZA!", "VAI!!!", "GO GO GO", "BRAVO!"};
        const std::string w = SCRITTE[(s / 7 + static_cast<std::uint32_t>(scenario)) % 5];
        const float u = 4.2f / (static_cast<float>(w.size()) * 4);
        for (size_t i = 0; i < w.size(); ++i) { const std::string g = lettera(w[i]); for (size_t j = 0; j < 15 && j < g.size(); ++j) if (g[j] == '#') for (const float z : {0.075f}) q.scatola({2.1f - u * (static_cast<float>(i) * 4 + static_cast<float>(j % 3) + 0.5f), 1.62f - 0.155f * static_cast<float>(j / 3), z}, {u * 0.5f, 0.078f, 0.004f}, t.r == ARANCIO ? Colore{ROSSO, 5} : Colore{GRIGIO, 15}); }
      }, 40));
      break;
    case Cosa::cassette:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.7f, 1.2f, 0.05f, [&](Scultore& q) {
        for (int i = 0; i < 3; ++i) { const Pt p = g ? Pt{(static_cast<float>(i) - 1) * 0.5f, 0.17f, i == 1 ? 0.2f : -0.1f} : Pt{0.03f * static_cast<float>(i - 1), 0.17f + 0.33f * static_cast<float>(i), 0}; q.scatola(p, {0.30f, 0.16f, 0.22f}, {LEGNO, 9, Motivo::righe, LEGNO, 5}, g ? static_cast<float>(i) : 0); for (int j = 0; j < 8; ++j) q.palla(p + Pt{-0.21f + 0.14f * static_cast<float>(j % 4), 0.17f, j < 4 ? -0.09f : 0.09f}, {0.065f, 0.06f, 0.065f}, a < 0.4f ? Colore{ROSSO, 9} : a < 0.7f ? Colore{ARANCIO, 9} : Colore{VERDE, 9}); }
      }, 50));
      break;
    default:
      for (int g = 0; g < 2; ++g) r.push_back(ritrai(1.2f, 1.1f, 0.05f, [&](Scultore& q) {
        const Colore t = a < 0.5f ? Colore{BLU, 7} : Colore{ROSSO, 7};
        const Pt x = g ? Pt{-0.44f, 0.28f, 0} : Pt{0, 0.06f, 0}, y = g ? Pt{0.44f, 0.28f, 0} : Pt{0, 0.86f, 0};
        for (int i = 0; i < 9; ++i) q.osso(mezzo(x, y, static_cast<float>(i) / 9), mezzo(x, y, static_cast<float>(i + 1) / 9), i % 4 == 0 ? 0.295f : 0.28f, i % 4 == 0 ? 0.295f : 0.28f, i % 4 == 0 ? scuro(t, 1.5f) : t);
      }, 56));
  }
  return r;
}

std::vector<Giro> velo(Volo v, std::uint32_t s) {
  std::vector<Giro> r;
  const float a = a_caso(static_cast<int>(s & 0xffff), 5, 405);
  switch (v) {
    case Volo::mongolfiera: {
      const Colore t[6] = {{ROSSO, 9, Motivo::spicchi, ARANCIO, 12}, {BLU, 8, Motivo::spicchi, GRIGIO, 14}, {VERDE, 8, Motivo::spicchi, ARANCIO, 12}, {ROSA, 10, Motivo::spicchi, BLU, 7}, {ARANCIO, 11, Motivo::spicchi, ROSSO, 7}, {VERNICE, 9, Motivo::spicchi, GRIGIO, 14}};
      const Colore c = t[std::min<size_t>(5, static_cast<size_t>(a * 6))];
      r.push_back(ritrai(19, 25, 0.3f, [&](Scultore& q) {
        q.palla({0, 15.6f, 0}, {8.4f, 8.6f, 8.4f}, c);
        for (int i = 0; i < 14; ++i) { const float f = static_cast<float>(i) / 13, ra = 7.35f - 5.5f * f * (0.7f + 0.3f * f); q.palla({0, 11.4f - 6.0f * f, 0}, {ra, 0.55f, ra}, c); }
        q.palla({0, 15.9f, 0}, {8.55f, 0.85f, 8.55f}, {GRIGIO, 14, Motivo::spicchi, c.r, c.l - 2});
        for (int i = 0; i < 4; ++i) { const float x = i & 1 ? 0.7f : -0.7f, z = i & 2 ? 0.7f : -0.7f; q.osso({x, 1.4f, z}, {x * 2.2f, 5.3f, z * 2.2f}, 0.04f, 0.04f, {GRIGIO, 3}); }
        q.scatola({0, 0.9f, 0}, {0.85f, 0.65f, 0.85f}, {LEGNO, 7}); q.scatola({0, 1.5f, 0}, {0.92f, 0.10f, 0.92f}, {LEGNO, 4}); q.palla({0, 3.6f, 0}, {0.35f, 0.9f, 0.35f}, {ARANCIO, 14, Motivo::tinta, GRIGIO, 0, true});
        for (const float x : {-0.35f, 0.4f}) q.palla({x, 1.95f, 0}, {0.22f, 0.45f, 0.22f}, {LEGNO, 9});
      }, 7.4f, -0.25f));
      break;
    }
    case Volo::dirigibile:
      r.push_back(ritrai(66, 22, 0.5f, [&](Scultore& q) {
        q.palla({0, 11, 0}, {7.6f, 7.6f, 29}, {GRIGIO, 13}); q.palla({0, 11, 0}, {7.68f, 2.4f, 27.6f}, {ROSSO, 8}); q.scatola({0, 2.6f, 5}, {1.5f, 1.3f, 5.5f}, {BLU, 6}); q.scatola({0, 3.0f, 5.2f}, {1.55f, 0.5f, 5.0f}, {VETRO, 12});
        for (int i = 0; i < 4; ++i) { const float t = PI_ / 4 + static_cast<float>(i) * PI_ / 2; const Pt d{std::cos(t), std::sin(t), 0}; q.telo(Pt{0, 11, -18} + d * 5, Pt{0, 11, -28} + d * 2, Pt{0, 11, -30} + d * 9.5f, Pt{0, 11, -23} + d * 9.5f, {ROSSO, 8}); }
        for (const float x : {-1.0f, 1.0f}) for (int i = 0; i < 6; ++i) q.scatola({x * 7.3f, 13.2f, 11.5f - 4.4f * static_cast<float>(i)}, {0.5f, 1.1f, 1.5f}, {BLU, 6});
      }, 2.9f, -0.30f));
      break;
    case Volo::aereo:                              // un biplano, con dietro lo striscione
      r.push_back(ritrai(44, 7, 0.3f, [&](Scultore& q) {
        const Colore t = a < 0.5f ? Colore{ROSSO, 8} : Colore{ARANCIO, 11};
        const float z = 13;
        q.osso({0, 3, z - 3.4f}, {0, 3, z + 2.2f}, 0.30f, 0.62f, t); q.osso({0, 3, z + 2.2f}, {0, 3, z + 3.0f}, 0.62f, 0.45f, {GRIGIO, 5}); q.scatola({0, 2.55f, z + 1}, {4.6f, 0.07f, 0.65f}, t); q.scatola({0, 4.3f, z + 1.2f}, {4.9f, 0.07f, 0.7f}, t);
        for (const float x : {-3.4f, 3.4f}) for (const float y : {0.6f, 1.5f}) q.osso({x, 2.6f, z + y}, {x, 4.25f, z + y}, 0.05f, 0.05f, {LEGNO, 5});
        q.scatola({0, 3.1f, z - 3.4f}, {1.5f, 0.06f, 0.5f}, t); q.scatola({0, 3.8f, z - 3.5f}, {0.06f, 0.8f, 0.5f}, {GRIGIO, 14}); q.palla({0, 3, z + 3.1f}, {1.1f, 1.1f, 0.05f}, {GRIGIO, 9}); q.palla({0, 3.7f, z + 0.1f}, {0.25f, 0.28f, 0.28f}, {LEGNO, 6});
        q.osso({0, 3, z - 3.8f}, {0, 3, z - 8}, 0.03f, 0.03f, {GRIGIO, 3});
        for (int i = 0; i < 13; ++i) { const float z0 = z - 8 - 1.6f * static_cast<float>(i), o = 0.25f * std::sin(static_cast<float>(i)), o1 = 0.25f * std::sin(static_cast<float>(i) + 1); q.telo({o, 2.0f, z0}, {o1, 2.0f, z0 - 1.6f}, {o1, 4.1f, z0 - 1.6f}, {o, 4.1f, z0}, {GRIGIO, 15}); if (i > 0 && i < 12) for (const float x : {-0.08f, 0.08f}) q.scatola({o + x, 3.05f + (i & 1 ? 0.12f : -0.05f), z0 - 0.8f}, {0.02f, 0.62f, i % 3 ? 0.42f : 0.26f}, {ROSSO, 6}); }
      }, 4.6f, -0.18f));
      break;
    case Volo::elicottero:
      for (int k = 0; k < 2; ++k) r.push_back(ritrai(13, 5.2f, 0.2f, [&](Scultore& q) {
        const Colore t{BLU, 6}, b{GRIGIO, 14};
        q.palla({0, 1.9f, 1.4f}, {0.85f, 0.95f, 1.7f}, t); q.palla({0, 2.05f, 2.2f}, {0.80f, 0.75f, 1.2f}, {VETRO, 11}); q.osso({0, 2.3f, 0}, {0, 2.7f, -5.0f}, 0.42f, 0.13f, t); q.palla({0, 1.55f, 1.2f}, {0.87f, 0.25f, 1.6f}, b);
        q.telo({0, 2.6f, -4.7f}, {0, 2.7f, -5.5f}, {0, 4.0f, -5.8f}, {0, 3.9f, -5.2f}, b); q.palla({0.15f, 2.8f, -5.2f}, {0.04f, 0.75f, 0.75f}, {GRIGIO, 9}); q.osso({0, 2.8f, 0.8f}, {0, 3.4f, 0.8f}, 0.12f, 0.10f, {GRIGIO, 5});
        for (const float x : {-0.75f, 0.75f}) { q.osso({x, 0.35f, -0.5f}, {x, 0.35f, 2.8f}, 0.05f, 0.05f, {GRIGIO, 4}); q.osso({x, 0.35f, 0.3f}, {x * 0.6f, 1.3f, 0.6f}, 0.04f, 0.04f, {GRIGIO, 4}); q.osso({x, 0.35f, 2}, {x * 0.6f, 1.3f, 1.8f}, 0.04f, 0.04f, {GRIGIO, 4}); }
        const float g = k ? 0.5f : 1.9f; for (const float x : {-1.0f, 1.0f}) q.osso({0, 3.42f, 0.8f}, {x * 5.6f * std::cos(g), 3.42f, 0.8f + x * 5.6f * std::sin(g)}, 0.09f, 0.09f, {GRIGIO, 6});
        q.palla({0.55f, 1.05f, 2.4f}, {0.26f, 0.26f, 0.30f}, {GRIGIO, 2});
      }, 13, -0.22f));
      break;
    case Volo::parapendio:
      r.push_back(ritrai(11, 8.4f, 0.2f, [&](Scultore& q) {
        const Colore t[4] = {{ARANCIO, 11}, {ROSSO, 9}, {VERDE, 9}, {BLU, 10}};
        Pt p{-4.6f, 5.4f, 0};
        for (int i = 1; i <= 14; ++i) { const float g = -1.02f + 2.04f * static_cast<float>(i) / 14; const Pt e{std::sin(g) * 5.4f, 2.65f + std::cos(g) * 5.2f, 0}; const Colore c = t[(static_cast<size_t>(a * 3.99f) + static_cast<size_t>(i / 5)) % 4]; q.telo(p + Pt{0, 0, 0.9f}, e + Pt{0, 0, 0.9f}, e + Pt{0, 0.05f, -1.3f}, p + Pt{0, 0.05f, -1.3f}, c); q.osso(p + Pt{0, 0, 0.8f}, e + Pt{0, 0, 0.8f}, 0.17f, 0.17f, scuro(c, 1)); if (i % 2 == 0) q.osso(e, {e.x > 0 ? 0.25f : -0.25f, 1.5f, 0}, 0.012f, 0.012f, {GRIGIO, 5}); p = e; }
        q.palla({0, 1.0f, 0}, {0.26f, 0.42f, 0.35f}, {BLU, 6}); q.palla({0, 1.6f, 0}, {0.17f, 0.19f, 0.18f}, {ROSSO, 9}); for (const float x : {-0.12f, 0.12f}) q.osso({x, 0.75f, 0.2f}, {x, 0.55f, 0.85f}, 0.09f, 0.07f, {GRIGIO, 4}); for (const float x : {-0.25f, 0.25f}) q.osso({x, 1.3f, 0}, {x * 1.6f, 1.95f, 0}, 0.06f, 0.05f, {BLU, 6});
      }, 14, -0.20f));
      break;
    default:
      r.push_back(ritrai(2.2f, 5.0f, 0.1f, [&](Scultore& q) {
        const Colore t = a < 0.5f ? Colore{ROSSO, 9} : Colore{ROSA, 11}, u = a < 0.5f ? Colore{ARANCIO, 12} : Colore{BLU, 9};
        const Pt su{0, 4.9f, 0}, giu{0, 2.7f, 0}, sx{-0.8f, 4.1f, 0.1f}, dx{0.8f, 4.1f, 0.1f}, c{0, 4.1f, 0};
        q.telo(su, dx, c, c, t); q.telo(su, sx, c, c, u); q.telo(giu, dx, c, c, u); q.telo(giu, sx, c, c, t);
        Pt p = giu; for (int i = 1; i <= 7; ++i) { const Pt e{0.22f * std::sin(static_cast<float>(i) * 1.1f), 2.7f - 0.35f * static_cast<float>(i), 0}; q.osso(p, e, 0.012f, 0.012f, {GRIGIO, 12}); q.palla(e, {0.13f, 0.05f, 0.03f}, i & 1 ? t : u); p = e; }
      }, 26, -0.1f));
  }
  return r;
}

// ---- parole dei file -----------------------------------------------------------------------------------------------
namespace {
template <size_t N> int cerca(const char* const (&v)[N], const std::string& n) { for (size_t i = 0; i < N; ++i) if (n == v[i]) return static_cast<int>(i); return -1; }
}  // namespace
int rampa_di(const std::string& n) {
  static constexpr std::pair<const char*, Rampa> R[] = {{"grigio", GRIGIO}, {"rosso", ROSSO}, {"arancio", ARANCIO}, {"blu", BLU}, {"verde", VERDE}, {"legno", LEGNO}, {"cemento", CEMENTO}, {"vetro", VETRO}, {"rosa", ROSA}, {"tifo", VERNICE}, {"prato", PRATO}, {"suolo", SUOLO}, {"chioma", CHIOMA}, {"roccia", ROCCIA}};
  for (const auto& [k, r] : R) if (n == k) return r;
  return -1;
}
int cappello_di(const std::string& n) { static const char* const V[] = {"niente", "berretto", "paglia", "cowboy", "lana", "coppola", "tirolese", "elmetto", "fascia", "foulard"}; return cerca(V, n); }
int sopra_di(const std::string& n) { static const char* const V[] = {"canotta", "maglietta", "camicia", "giacca", "cappotto", "poncho", "gilet"}; return cerca(V, n); }
int sotto_di(const std::string& n) { static const char* const V[] = {"pantaloni", "corti", "gonna"}; return cerca(V, n); }
int porta_di(const std::string& n) { static const char* const V[] = {"niente", "binocolo", "macchina", "bandiera", "cartello", "ombrello", "tromba", "palloncino", "bibita"}; return cerca(V, n); }
int motivo_di(const std::string& n) { static const char* const V[] = {"tinta", "righe", "bande", "scacchi", "fiori", "fasce", "macchie", "spicchi", "lana", "stelle"}; return cerca(V, n); }

}  // namespace grafica
