#include "grafica/ammaccature.hpp"

#include <atomic>

#include <algorithm>
#include <cmath>
#include <map>

#include "grafica/squadra.hpp"

namespace grafica {

using namespace nucleo;

namespace {
constexpr std::uint8_t N(Pezzo p) { return static_cast<std::uint8_t>(p); }
float rum(double a, double b, std::uint32_t seme) { return rumore(static_cast<float>(a + 64), static_cast<float>(b + 64), 256, seme); }

struct Cella { float f1, f2; int id; };            // le due celle di Voronoi più vicine: fra loro corre la crepa
Cella celle(double a, double b, std::uint32_t seme) {
  const int ia = static_cast<int>(std::floor(a)), ib = static_cast<int>(std::floor(b));
  Cella c{9, 9, 0};
  for (int i = -1; i <= 1; ++i)
    for (int j = -1; j <= 1; ++j) {
      const int x = ia + i + 512, y = ib + j + 512;
      const float dx = static_cast<float>(x - 512 + a_caso(x, y, seme) - a), dy = static_cast<float>(y - 512 + a_caso(x, y, seme + 1) - b), d = std::sqrt(dx * dx + dy * dy);
      if (d < c.f1) { c.f2 = c.f1; c.f1 = d; c.id = x * 1031 + y; } else if (d < c.f2) c.f2 = d;
    }
  return c;
}
std::uint16_t scalda(std::uint16_t c, float dl) { const int l = std::clamp(static_cast<int>(c & 255) + static_cast<int>(dl * 16), 4, 255); return static_cast<std::uint16_t>((c & 0xff00) | l); }
// che cosa c'è sotto la vernice
std::uint16_t nudo(Materia m, float d) {
  switch (m) {
    case Materia::acciaio: return texel(GRIGIO, 8.6f + d * 3);
    case Materia::alluminio: return texel(GRIGIO, 11.0f + d * 3);
    case Materia::vetroresina: return texel(GRIGIO, 12.5f + d * 2);
    case Materia::kevlar: return texel(LEGNO, 11.5f + d * 2);
    case Materia::carbonio: return texel(GRIGIO, 2.4f + d * 2);
    default: return texel(GRIGIO, 4.0f + d * 2);
  }
}
}  // namespace

Ammaccature::Ammaccature(const Modello& sana, const Mappa& m, double z0, const Scheda& s) : mappa_(m), z0_(z0), s_(s) {
  // di chi è ogni punto dei fogli: prima il disegno (vetri e luci), poi la posizione
  const Danni sano(s);
  const auto& r = s.rob;
  for (const auto& f : sana.fogli) base_.push_back(f.mip[0]);
  const auto di_vetro = [&](double x, double q, bool sopra) {
    if (!sopra) return static_cast<std::uint8_t>(N(Pezzo::vetro_s) + (x > 0));
    return q < (r.cabina[1] + r.cabina[2]) / 2 ? N(Pezzo::parabrezza) : N(Pezzo::lunotto);
  };
  id_.resize(4);
  const size_t area = static_cast<size_t>(m.w) * static_cast<size_t>(m.h);
  for (size_t f = 0; f < 2; ++f) {
    id_[f].assign(area, NESSUNO);
    const double sg = f ? -1 : 1;
    for (size_t i = 0; i < area; ++i) {
      const std::uint16_t c = base_[f][i];
      if (c == VUOTO) continue;
      const Vec3 p{sg * m.x[i], m.y[i], m.s[i]};
      const int fin = (c >> 12) & 7;
      const bool su = m.sopra[i] == 2;
      Pezzo q = sano.pannello(p, su ? Vec3{0, -1, 0} : m.sopra[i] == 1 ? Vec3{-sg, 0, 0} : Vec3{0, 1, 0});
      if (fin == CRISTALLO) q = static_cast<Pezzo>(di_vetro(p.x, p.z, su));
      else if (q == Pezzo::parabrezza || q == Pezzo::lunotto) q = p.z < r.cabina[0] + 0.15 ? Pezzo::cofano : p.z > r.cabina[3] - 0.1 ? Pezzo::cofano_post : Pezzo::tetto;
      else if (q == Pezzo::vetro_s || q == Pezzo::vetro_d) q = Pezzo::tetto;
      if (fin == FARO) q = f ? Pezzo::faro_s : Pezzo::faro_d;
      if (fin == STOP || fin == RETRO) q = f ? Pezzo::fanale_s : Pezzo::fanale_d;
      id_[f][i] = N(q);
    }
  }
  for (size_t f = 2; f < 4; ++f) {
    const auto& g = sana.fogli[f];
    id_[f].assign(base_[f].size(), NESSUNO);
    for (size_t i = 0; i < base_[f].size(); ++i) {
      const int fin = (base_[f][i] >> 12) & 7;
      const bool destra = static_cast<int>(i % static_cast<size_t>(g.w)) >= g.w / 2;
      id_[f][i] = fin == FARO ? static_cast<std::uint8_t>(N(Pezzo::faro_s) + destra) : fin == STOP || fin == RETRO ? static_cast<std::uint8_t>(N(Pezzo::fanale_s) + destra) : N(f == 2 ? Pezzo::muso : Pezzo::coda);
    }
  }
  // la maglia, più fitta: i lati lunghi si dividono a metà finché serve; due facce vicine dividono lo stesso lato e non si aprono
  struct T { std::array<VerticeM, 3> v; std::uint8_t foglio; };
  std::vector<T> a, b;
  for (const auto& t : sana.t) a.push_back({{sana.v[t.a], sana.v[t.b], sana.v[t.c]}, t.foglio});
  const auto lungo = [](const VerticeM& p, const VerticeM& q) { return std::hypot(p.x - q.x, p.y - q.y, p.z - q.z) > 0.17f; };
  const auto mezzo = [](const VerticeM& p, const VerticeM& q) {
    VerticeM k{(p.x + q.x) / 2, (p.y + q.y) / 2, (p.z + q.z) / 2, p.nx + q.nx, p.ny + q.ny, p.nz + q.nz, (p.u + q.u) / 2, (p.v + q.v) / 2};
    const float n = std::hypot(k.nx, k.ny, k.nz);
    if (n > 1e-6f) { k.nx /= n; k.ny /= n; k.nz /= n; } else { k.nx = p.nx; k.ny = p.ny; k.nz = p.nz; }
    return k;
  };
  for (int giro = 0; giro < 5; ++giro) {
    b.clear();
    bool cambiato = false;
    for (const auto& t : a) {
      if (t.foglio >= INTERNO) { b.push_back(t); continue; }
      int quali = 0;
      for (int k = 0; k < 3; ++k) if (lungo(t.v[static_cast<size_t>(k)], t.v[static_cast<size_t>((k + 1) % 3)])) quali |= 1 << k;
      if (!quali) { b.push_back(t); continue; }
      cambiato = true;
      std::array<VerticeM, 3> v = t.v;
      const auto gira = [&] { std::rotate(v.begin(), v.begin() + 1, v.end()); quali = (quali >> 1) | ((quali & 1) << 2); };
      const auto metti = [&](const VerticeM& p, const VerticeM& q, const VerticeM& w) { b.push_back({{p, q, w}, t.foglio}); };
      const int n = (quali & 1) + (quali >> 1 & 1) + (quali >> 2 & 1);
      if (n == 1) { while (!(quali & 1)) gira(); const auto k = mezzo(v[0], v[1]); metti(v[0], k, v[2]); metti(k, v[1], v[2]); }
      else if (n == 2) { while (quali != 3) gira(); const auto k = mezzo(v[0], v[1]), l = mezzo(v[1], v[2]); metti(k, v[1], l); metti(v[0], k, l); metti(v[0], l, v[2]); }
      else { const auto k = mezzo(v[0], v[1]), l = mezzo(v[1], v[2]), o = mezzo(v[2], v[0]); metti(v[0], k, o); metti(k, v[1], l); metti(o, l, v[2]); metti(k, l, o); }
    }
    a.swap(b);
    if (!cambiato) break;
  }
  const double cintura = s.dim.luce + (s.dim.altezza - s.dim.luce) * 0.5, L = s.dim.lunghezza, W = s.dim.larghezza;
  const auto accessorio = [&](const Vec3& c, std::uint16_t col) -> std::uint8_t {      // alettoni, specchi, paraurti: si riconoscono da dove stanno; le luci dal colore
    const int fin = (col >> 12) & 7;
    if (fin == FARO) return static_cast<std::uint8_t>(N(Pezzo::faro_s) + (c.x > 0));
    if (fin == STOP) return static_cast<std::uint8_t>(N(Pezzo::fanale_s) + (c.x > 0));
    if (std::fabs(c.x) > W * 0.39 && c.y > cintura - 0.10 && c.z > r.cabina[0] - 0.45 && c.z < r.cabina[1] + 0.40) return static_cast<std::uint8_t>(N(Pezzo::specchio_s) + (c.x > 0));
    if (sano.presente(Pezzo::ala_ant) && c.z < 0.62) return N(Pezzo::ala_ant);
    if (sano.presente(Pezzo::ala_post) && c.z > L * 0.80 && c.y > s.dim.altezza * 0.46) return N(Pezzo::ala_post);
    if (c.z < 0.35 && c.y < s.dim.altezza * 0.8) return N(Pezzo::muso);      // frecce tonde, cornici, paraurti
    if (c.z > L - 0.35 && c.y < s.dim.altezza * 0.8) return N(Pezzo::coda);
    return NESSUNO;
  };
  const auto leggi = [&](std::uint8_t f, double u, double v) {
    const auto& g = sana.fogli[f];
    const int x = std::clamp(static_cast<int>(u * g.w), 0, g.w - 1), y = std::clamp(static_cast<int>(v * g.h), 0, g.h - 1);
    return id_[f][static_cast<size_t>(y * g.w + x)];
  };
  std::map<std::array<int, 3>, std::vector<std::uint32_t>> chi;
  const auto chiave = [](const VerticeM& p) { return std::array<int, 3>{static_cast<int>(std::lround(p.x * 2000)), static_cast<int>(std::lround(p.y * 2000)), static_cast<int>(std::lround(p.z * 2000))}; };
  for (std::uint32_t i = 0; i < a.size(); ++i) {
    const auto& t = a[i];
    const Vec3 c{(t.v[0].x + t.v[1].x + t.v[2].x) / 3, (t.v[0].y + t.v[1].y + t.v[2].y) / 3, z0 - (t.v[0].z + t.v[1].z + t.v[2].z) / 3};
    const std::uint8_t mio = t.foglio < 4 ? leggi(t.foglio, (t.v[0].u + t.v[1].u + t.v[2].u) / 3, (t.v[0].v + t.v[1].v + t.v[2].v) / 3) : t.foglio >= INTERNO ? NESSUNO : accessorio(c, sana.fogli[4].mip[0][static_cast<size_t>(std::clamp(static_cast<int>(t.v[0].u * static_cast<float>(sana.fogli[4].w)), 0, sana.fogli[4].w - 1))]);
    faccia_.push_back(mio);
    for (const auto& v : t.v) {
      guasta_.v.push_back(v);
      sani_.push_back({v.x, v.y, z0 - v.z});
      normali_.push_back({v.nx, v.ny, v.nz});
      di_.push_back(t.foglio < 4 ? leggi(t.foglio, v.u, v.v) : mio);
      chi[chiave(v)].push_back(i);
    }
    tutti_.push_back({i * 3, i * 3 + 1, i * 3 + 2, t.foglio});
  }
  std::vector<Vec3> n(a.size());
  for (size_t i = 0; i < a.size(); ++i) { const auto& t = a[i]; const Vec3 p{t.v[0].x, t.v[0].y, t.v[0].z}, q{t.v[1].x, t.v[1].y, t.v[1].z}, w{t.v[2].x, t.v[2].y, t.v[2].z}; n[i] = cross(q - p, w - p); }
  media_.resize(sani_.size());
  inizio_.push_back(0);
  for (std::uint32_t i = 0; i < a.size(); ++i) {
    const Vec3 mia = normale(n[i]);
    for (size_t k = 0; k < 3; ++k) {
      Vec3 q{};
      for (const auto j : chi[chiave(a[i].v[k])]) if (dot(normale(n[j]), mia) > 0.80) { attorno_.push_back(j); q += n[j]; }
      inizio_.push_back(static_cast<std::uint32_t>(attorno_.size()));
      media_[i * 3 + k] = normale(q, mia);
    }
  }
  guasta_.t = tutti_;
  guasta_.fogli = sana.fogli;
  segna_vetri(guasta_);
  tutti_ = guasta_.t;
}

// Dove finisce un punto della carrozzeria. Dipende solo da dove stava: due facce vicine si piegano insieme.
Vec3 Ammaccature::sposta(const Vec3& p, std::uint8_t id) const {
  const Danni& d = *d_;
  const auto& r = s_.rob;
  const double L = s_.dim.lunghezza, W = s_.dim.larghezza, H = s_.dim.altezza, luce = s_.dim.luce, u = p.x / W;
  const auto c = [&](Zona z) { return d.schiaccia(z); };
  const auto tre = [&](Zona s, Zona m, Zona e) { const double t = limita(u / 0.34, -1, 1); return c(m) * (1 - std::fabs(t)) + (t < 0 ? c(s) : c(e)) * std::fabs(t); };
  Vec3 o = p;
  const auto accartoccia = [&](double quanto, double dentro, double lunga, double verso) {      // quanto: m di rientro; dentro: distanza dall'estremità
    if (quanto < 0.004 || dentro > lunga) return;
    quanto = std::min(quanto, lunga * 0.62);
    const double k = std::pow(1 - dentro / lunga, 1.5), onda = std::sin(PI * dentro / lunga), n1 = rum(p.x * 4, p.z * 5, 11), n2 = rum(p.x * 9, p.z * 11 + p.y * 7, 12), n3 = rum(p.y * 8, p.z * 9, 13);
    o.z += verso * quanto * k * (0.86 + 0.28 * n1);
    if (p.y > luce + (H - luce) * 0.3) o.y += quanto * (0.26 * onda * (0.3 + 1.2 * n1) + 0.20 * (n2 - 0.5)); else o.y -= quanto * 0.10 * k * n2;
    o.x += segno(p.x) * quanto * (0.10 * onda * n3 + 0.16 * (n3 - 0.5) * k) * std::min(1.0, std::fabs(p.x) * 4);
  };
  accartoccia(tre(Zona::ant_s, Zona::ant_c, Zona::ant_d), p.z, std::max(0.7, r.cabina[0]), 1);
  accartoccia(tre(Zona::post_s, Zona::post_c, Zona::post_d), L - p.z, std::max(0.6, L - r.cabina[3]), -1);
  const bool destra = p.x > 0;
  const double t = satura((p.z / L - 0.27) / 0.43), fianco = mescola(c(destra ? Zona::fianco_da : Zona::fianco_sa), c(destra ? Zona::fianco_dp : Zona::fianco_sp), t);
  if (fianco > 0.004) {
    const double fuori = satura(std::fabs(p.x) / (W / 2)), k = fuori * fuori * liscia(p.z / 0.45) * liscia((L - p.z) / 0.45) * (1 - 0.45 * satura((p.y - H * 0.55) / (H * 0.45)));
    o.x -= segno(p.x) * fianco * k * (0.72 + 0.56 * rum(p.z * 3, p.y * 4, 14)) + segno(p.x) * fianco * 0.22 * k * (rum(p.z * 10, p.y * 9, 15) - 0.5);
  }
  const double tetto = c(Zona::tetto), yc = luce + (H - luce) * 0.58;
  if (tetto > 0.004 && p.y > yc) {
    const double k = (p.y - yc) / std::max(0.1, H - yc) * liscia((p.z - r.cabina[0]) / 0.3) * liscia((r.cabina[3] - p.z) / 0.3 + 0.3);
    o.y -= std::min(tetto, (H - yc) * 0.8) * k * (0.80 + 0.40 * rum(p.x * 4, p.z * 4, 16));
  }
  for (const auto& s : d.segni()) {                // le ammaccature, una per una
    const Vec3 q = p - s.p;
    const double a = dot(q, s.verso), raggio = s.raggio + 0.10, d2 = dot(q, q) - a * a;
    if (std::fabs(a) > 0.55 || d2 > raggio * raggio || s.fondo < 0.004) continue;
    const double k = 1 - d2 / (raggio * raggio);
    o += s.verso * (s.fondo * k * k * (0.8 + 0.4 * rum(p.x * 8 + p.y * 5, p.z * 8, 17)));
  }
  if (id == NESSUNO) return o;
  const Pezzo che = static_cast<Pezzo>(id);
  const double manca = 1 - d.salute(che);
  if (id < N(Pezzo::parabrezza) && via_[id]) {     // il vano: la pelle non c'è più, si vede sotto
    if (che == Pezzo::cofano || che == Pezzo::cofano_post) {
      const double z0 = che == Pezzo::cofano ? r.muso * 0.30 : r.cabina[3], z1 = che == Pezzo::cofano ? r.cabina[0] : L - 0.10;
      o.y -= 0.12 * satura(std::min({(p.z - z0) / 0.07, (z1 - p.z) / 0.07, (W * 0.46 - std::fabs(p.x)) / 0.07}));
    } else if (che == Pezzo::muso) o.z += 0.09 * satura(1 - p.z / 0.35);
    else if (che == Pezzo::coda) o.z -= 0.09 * satura(1 - (L - p.z) / 0.35);
  } else if (manca > 0.12) {
    const double k = manca - 0.12;
    if (che == Pezzo::ala_post || che == Pezzo::ala_ant) { o.y -= k * (0.10 + 0.30 * satura(u + 0.5)) * 0.6; o.z += k * 0.08 * (rum(p.x * 3, 1, 18) - 0.2); }      // pende da un lato
    if (che == Pezzo::specchio_s || che == Pezzo::specchio_d) { o.z += k * 0.10; o.y -= k * 0.05; }
  }
  return o;
}

void Ammaccature::piega() {
  auto& sq = squadra_disegno();
  constexpr size_t BLOCCO = 512;
  const auto a_blocchi = [&](size_t n, const auto& f) { sq.esegui(static_cast<int>((n + BLOCCO - 1) / BLOCCO), [&](int b) { const size_t da = static_cast<size_t>(b) * BLOCCO; for (size_t i = da; i < std::min(n, da + BLOCCO); ++i) f(i); }); };
  a_blocchi(sani_.size(), [&](size_t i) { const Vec3 o = sposta(sani_[i], di_[i]); auto& v = guasta_.v[i]; v.x = static_cast<float>(o.x); v.y = static_cast<float>(o.y); v.z = static_cast<float>(z0_ - o.z); });
  std::vector<Vec3> n(tutti_.size());
  a_blocchi(n.size(), [&](size_t i) { const auto &p = guasta_.v[i * 3], &q = guasta_.v[i * 3 + 1], &w = guasta_.v[i * 3 + 2]; n[i] = cross(Vec3{q.x - p.x, q.y - p.y, q.z - p.z}, Vec3{w.x - p.x, w.y - p.y, w.z - p.z}); });
  a_blocchi(sani_.size(), [&](size_t i) {
    Vec3 q{};
    for (std::uint32_t k = inizio_[i]; k < inizio_[i + 1]; ++k) q += n[attorno_[k]];
    const Vec3 mia = normale(n[i / 3], media_[i]), nuova = normale(normale(q, mia) * 0.75 + mia * 0.25, mia), o = normale(normali_[i] + (nuova - media_[i]), nuova);
    auto& v = guasta_.v[i];
    v.nx = static_cast<float>(o.x); v.ny = static_cast<float>(o.y); v.nz = static_cast<float>(o.z);
  });
  guasta_.t.clear();
  const auto regge = [&](size_t i) {               // un faro tondo se ne va anche col muso che lo porta; quelli sui parafanghi restano
    const auto f = faccia_[i];
    if (sani_[i * 3].z > 0.25 && sani_[i * 3].z < s_.dim.lunghezza - 0.25) return true;
    if (f == N(Pezzo::faro_s) || f == N(Pezzo::faro_d)) return !via_[N(Pezzo::muso)];
    if (f == N(Pezzo::fanale_s) || f == N(Pezzo::fanale_d)) return !via_[N(Pezzo::coda)];
    return true;
  };
  for (size_t i = 0; i < tutti_.size(); ++i) if (tutti_[i].foglio != 4 || faccia_[i] == NESSUNO || (!via_[faccia_[i]] && regge(i))) guasta_.t.push_back(tutti_[i]);
}

// Sotto il pannello che non c'è più: telaio, tubi, e il motore se sta lì.
std::uint16_t Ammaccature::vano(std::uint8_t id, double x, double y, double s) const {
  const Pezzo che = static_cast<Pezzo>(id);
  const double a = std::fabs(x);
  const float g = a_caso(static_cast<int>(s * 90) + 100, static_cast<int>(x * 90 + y * 70) + 300, 41);
  const auto cassa = [&](double q, double w, std::uint32_t seme) { return a_caso(static_cast<int>(std::floor(q)) + 200, static_cast<int>(std::floor(w)) + 200, seme); };
  if (che == Pezzo::muso || che == Pezzo::coda) {  // traversa, radiatore o cambio dietro
    if (std::fabs(y - s_.dim.luce - 0.28) < 0.05 && a < s_.dim.larghezza * 0.40) return texel(GRIGIO, (y > s_.dim.luce + 0.30 ? 9.0f : 6.0f) + g);
    if (std::fabs(a - 0.42) < 0.035) return texel(GRIGIO, 5.0f + g);
    if (che == Pezzo::muso && a < 0.38 && y < s_.dim.luce + 0.40) return std::fmod(a + 9, 0.026) < 0.011 ? texel(GRIGIO, 5.5f) : texel(GRIGIO, 1.0f);
    return texel(GRIGIO, 0.8f + 1.4f * cassa(x * 9, y * 11, 42) + g * 0.6f);
  }
  const auto& mot = s_.rob.parti[n_di(Pezzo::motore)].dove;
  const double lontano = mot.empty() ? 9 : std::fabs(s - mot[0].z);
  const bool c_e = che == Pezzo::cofano ? !mot.empty() && mot[0].z < s_.rob.cabina[0] + 0.1 : !mot.empty() && mot[0].z > s_.rob.cabina[3] - 0.6;
  if (std::fabs(a - s_.dim.larghezza * 0.36) < 0.03) return texel(GRIGIO, 5.5f + g);                                   // longheroni
  if (c_e) {
    if (lontano < 0.36 && a > 0.10 && a < 0.27) return std::fmod(s + 9, 0.09) < 0.02 ? texel(GRIGIO, 3.0f) : texel(s_.mot.turbo ? GRIGIO : ROSSO, (a < 0.13 ? 10.5f : a > 0.24 ? 5.0f : 8.0f) + g * 0.8f);      // coperchi delle teste
    if (lontano < 0.42 && a <= 0.10) return std::fmod(s + 9, 0.12) < 0.07 ? texel(GRIGIO, 9.5f + g) : texel(GRIGIO, 3.0f);           // condotti
    if (lontano < 0.40 && a < 0.36) return texel(GRIGIO, std::fmod(s + 9, 0.12) < 0.05 ? 6.5f : 2.0f);                                 // scarichi
  } else if (std::hypot(x - 0.05, (s - (che == Pezzo::cofano ? s_.rob.cabina[0] * 0.55 : (s_.rob.cabina[3] + s_.dim.lunghezza) / 2))) < 0.26) {      // la ruota di scorta
    const double q = std::hypot(x - 0.05, s - (che == Pezzo::cofano ? s_.rob.cabina[0] * 0.55 : (s_.rob.cabina[3] + s_.dim.lunghezza) / 2));
    return q > 0.17 ? texel(GRIGIO, 1.6f + g * 0.5f) : q > 0.15 ? texel(GRIGIO, 9) : q < 0.04 ? texel(GRIGIO, 3) : texel(GRIGIO, 6.5f + g);
  }
  if (std::fabs(rum(s * 3, x * 2, 43) - 0.5) < 0.035) return texel(BLU, 6.0f);                                           // cavi e tubi
  if (std::fabs(rum(s * 2, x * 4, 44) - 0.5) < 0.03) return texel(GRIGIO, 7.5f);
  return texel(GRIGIO, 1.0f + 3.0f * cassa(s * 8, x * 9, 45) * cassa(s * 5, x * 4, 46) + g * 0.7f);
}

std::uint16_t Ammaccature::colora(std::uint16_t c, std::uint8_t id, bool sopra, double x, double y, double s, const std::vector<const Segno*>& vicini) const {
  if (c == VUOTO || id == NESSUNO) return c;
  const Pezzo che = static_cast<Pezzo>(id);
  const Danni& d = *d_;
  const auto& parte = s_.rob.parti[id];
  const float h = static_cast<float>(parte.presente ? d.salute(che) : 1), g = static_cast<float>(d.graffi(che));
  if (id < N(Pezzo::parabrezza) && via_[id]) return vano(id, x, y, s);
  float qui = 0, strofinio = 0;                    // quanto vicino è un colpo
  Vec3 centro_colpo{};
  for (const Segno* k : vicini) {
    const Vec3 q = Vec3{x, y, s} - k->p;
    const double a = dot(q, k->verso), rr = k->raggio * 1.35 + 0.06, d2 = dot(q, q) - a * a;
    if (std::fabs(a) > 0.6 || d2 > rr * rr) continue;
    const float w = static_cast<float>(1 - d2 / (rr * rr));
    const float f = w * std::min(1.0f, static_cast<float>(k->fondo) * 14);
    if (f > qui) { qui = f; centro_colpo = k->p; }
    strofinio = std::max(strofinio, w * static_cast<float>(k->striscio));
  }
  const double p1 = s, p2 = sopra ? x : id == N(Pezzo::muso) || id == N(Pezzo::coda) ? x + y : y;
  if (id >= N(Pezzo::parabrezza) && id < N(Pezzo::specchio_s)) {       // vetri e luci
    if (h > 0.97f) return c;
    const bool luce = id >= N(Pezzo::faro_s);
    const double fitta = luce ? 34 : parte.di == Materia::stratificato ? 9 + 12 * (1 - h) : 24;
    const Cella k = celle((luce ? x : p1) * fitta, (luce ? y : p2) * fitta, 21);
    if (!luce && (h <= 0.02f || via_[id])) return a_caso(k.id, 3, 22) < 0.07f ? scalda(c, 1) : VUOTO;      // dal vetro che manca si vede dentro
    if (h <= 0.02f || via_[id]) return a_caso(k.id, 3, 22) < (luce ? 0.16f : 0.07f) ? scalda(c, 1) : texel(GRIGIO, 0.6f + (luce ? 1.6f * a_caso(k.id, 5, 23) : 0.4f * a_caso(k.id, 5, 23)));
    if (k.f2 - k.f1 < (luce ? 0.10f : 0.055f) + 0.10f * (1 - h) && a_caso(k.id, 1, 24) < 1.25f - h) return texel(GRIGIO, 11.5f + 2.5f * a_caso(k.id, 2, 25));
    return h < 0.45f && !luce ? texel(GRIGIO, 7.5f + 2.6f * a_caso(k.id, 6, 26) * (1 - h), OPACO) : c;       // lo stratificato distrutto sbianca
  }
  if (h > 0.985f && g < 0.03f && qui < 0.02f && strofinio < 0.02f) return c;
  const float e = std::clamp((1 - h) * 0.75f + qui * 0.75f * std::min(1.0f, (1 - h) * 6 + 0.25f), 0.0f, 1.0f);
  std::uint16_t o = c;
  const float n = rum(p1 * 5, p2 * 6, 31);
  if (lamiera(parte.di)) {                         // si piega: grinze chiare e scure, poi la vernice salta
    const float piega = std::fabs(rum(p1 * 6 + rum(p1 * 3, p2 * 3, 32) * 1.5, p2 * 8, 33) - 0.5f);
    if (piega < 0.045f * e) o = scalda(o, -3.2f * std::min(1.0f, e * 2)); else if (piega < 0.10f * e) o = scalda(o, 2.0f * std::min(1.0f, e * 2));
    if (rum(p1 * 22, p2 * 24, 34) * 0.6f + n * 0.4f > 1.02f - 0.46f * e) o = nudo(parte.di, a_caso(static_cast<int>(p1 * 160), static_cast<int>(p2 * 160) + 400, 35) - 0.5f);
  } else {                                         // non si piega: si crepa, e perde schegge
    const Cella k = celle(p1 * 8.5, p2 * 8.5, 36);
    const float sfugge = rum(p1 * 2.4, p2 * 2.4, 37);
    if (e > 0.55f && a_caso(k.id, 4, 38) < (e - 0.55f) * 0.9f) o = texel(GRIGIO, 0.9f + a_caso(static_cast<int>(p1 * 90), static_cast<int>(p2 * 90) + 300, 39));
    else if (k.f2 - k.f1 < 0.02f + 0.11f * e && sfugge < 0.18f + e * 0.9f) o = nudo(parte.di, a_caso(k.id, 7, 40) - 0.5f);
    else if (k.f2 - k.f1 < 0.05f + 0.20f * e && sfugge < 0.10f + e * 0.8f) o = scalda(o, -1.8f);
  }
  // strisciate: corrono nel verso di marcia, a fasci
  const float gr = std::min(1.0f, g * 0.45f + strofinio * 0.9f);
  if (gr > 0.03f) {
    const float filo = rum(p1 * 1.6, p2 * 85, 47), fascio = rum(p1 * 0.9, p2 * 9, 48);
    if (filo * 0.55f + fascio * 0.45f < 0.18f + gr * 0.42f && fascio < 0.35f + gr * 0.5f) o = filo < 0.32f ? nudo(parte.di, filo * 2 - 0.4f) : scalda(o, -1.6f - 1.4f * gr);
  }
  if (e > 0.2f) o = scalda(o, -1.6f * e * n);      // lo sporco si ferma nelle pieghe
  return o;
}

void Ammaccature::dipingi() {
  const Danni& d = *d_;
  std::array<bool, 256> tocca{};
  for (std::uint8_t i = 0; i < CARROZZERIA; ++i) tocca[i] = via_[i] || d.salute(static_cast<Pezzo>(i)) < 0.985 || d.graffi(static_cast<Pezzo>(i)) > 0.03;
  std::array<bool, 256> nuovo{};                   // i pezzi che da allora sono cambiati
  for (std::uint8_t i = 0; i < PEZZI; ++i) {
    const std::array<double, 3> ora{d.salute(static_cast<Pezzo>(i)), d.graffi(static_cast<Pezzo>(i)), via_[i] ? 1.0 : 0.0};
    nuovo[i] = !dipinta_ || ora != stato_[i];
    stato_[i] = ora;
  }
  constexpr int LARGA = 32;
  const int strisce = (mappa_.w + LARGA - 1) / LARGA;
  colpi_.resize(static_cast<size_t>(2 * strisce + 2));
  std::array<std::atomic<bool>, 4> toccato{};
  squadra_disegno().esegui(2 * strisce + 2, [&](int b) {
    std::vector<const Segno*> vicini;
    std::vector<double> firma;
    const auto vicino = [&](const Segno& k) { vicini.push_back(&k); firma.insert(firma.end(), {k.p.x, k.p.y, k.p.z, k.verso.x, k.verso.y, k.verso.z, k.raggio, k.fondo, k.striscio}); };
    const auto colpi_nuovi = [&] { auto& prima = colpi_[static_cast<size_t>(b)]; const bool si = !dipinta_ || firma != prima; prima = std::move(firma); return si; };
    bool cambiato = false;
    if (b < 2 * strisce) {
      const size_t f = static_cast<size_t>(b / strisce);
      const int x0 = b % strisce * LARGA, x1 = std::min(mappa_.w, x0 + LARGA), mezza = mappa_.h / 2 * mappa_.w;
      const double sg = f ? -1 : 1, s0 = mappa_.s[static_cast<size_t>(mezza + x0)], s1 = mappa_.s[static_cast<size_t>(mezza + x1 - 1)];
      for (const auto& k : d.segni()) if (k.p.z > s0 - 0.9 && k.p.z < s1 + 0.9) vicino(k);
      const bool tutto = colpi_nuovi();
      auto& m = guasta_.fogli[f].mip[0];
      for (int y = 0; y < mappa_.h; ++y)
        for (int x = x0; x < x1; ++x) {
          const size_t i = static_cast<size_t>(y * mappa_.w + x);
          const std::uint8_t id = id_[f][i];
          if (dipinta_ && (id == NESSUNO || (!tutto && !nuovo[id]))) continue;
          m[i] = id != NESSUNO && (tocca[id] || !vicini.empty()) ? colora(base_[f][i], id, mappa_.sopra[i] == 2, sg * mappa_.x[i], mappa_.y[i], mappa_.s[i], vicini) : base_[f][i];
          cambiato = true;
        }
      if (cambiato) toccato[f] = true;
    } else {
      const size_t f = static_cast<size_t>(2 + b - 2 * strisce);
      auto& q = guasta_.fogli[f];
      const double s = f == 2 ? 0 : s_.dim.lunghezza;
      for (const auto& k : d.segni()) if (std::fabs(k.p.z - s) < 0.9) vicino(k);
      const bool tutto = colpi_nuovi();
      for (int y = 0; y < q.h; ++y)
        for (int x = 0; x < q.w; ++x) {
          const size_t i = static_cast<size_t>(y * q.w + x);
          const std::uint8_t id = id_[f][i];
          if (dipinta_ && (id == NESSUNO || (!tutto && !nuovo[id]))) continue;
          q.mip[0][i] = colora(base_[f][i], id, false, (x + 0.5) / q.w * 2.2 - 1.1, 1.1 - (y + 0.5) / q.h * 1.1, s, vicini);
          cambiato = true;
        }
      if (cambiato) toccato[f] = true;
    }
  });
  dipinta_ = true;
  squadra_disegno().esegui(4, [&](int f) { if (!toccato[static_cast<size_t>(f)]) return; auto& q = guasta_.fogli[static_cast<size_t>(f)]; q.mip.resize(1); q.mipmappe(); });
}

Modello Ammaccature::stacca(std::uint8_t id, Vec3& centro) const {
  Modello m;
  centro = {};
  std::vector<size_t> quali;
  for (size_t i = 0; i < tutti_.size(); ++i) if (faccia_[i] == id && tutti_[i].foglio < INTERNO) quali.push_back(i);
  if (quali.empty()) return m;
  for (const size_t i : quali) for (size_t k = 0; k < 3; ++k) { const auto& v = guasta_.v[i * 3 + k]; centro += Vec3{v.x, v.y, v.z} / static_cast<double>(quali.size() * 3); }
  m.fogli.push_back(guasta_.fogli[4]);
  const float tasselli = static_cast<float>(m.fogli[0].w) / 8, pelle = 0.5f / tasselli, sotto = 19.5f / tasselli;       // VERNICE e FIBRA sul foglio degli accessori
  for (const size_t i : quali) {
    const bool accessorio = tutti_[i].foglio == 4;
    for (int faccia = 0; faccia < 2; ++faccia) {   // da sopra e da sotto
      const auto b = static_cast<std::uint32_t>(m.v.size());
      for (size_t k = 0; k < 3; ++k) {
        VerticeM v = guasta_.v[i * 3 + (faccia ? 2 - k : k)];
        v.x -= static_cast<float>(centro.x); v.y -= static_cast<float>(centro.y); v.z -= static_cast<float>(centro.z);
        if (faccia) { v.nx = -v.nx; v.ny = -v.ny; v.nz = -v.nz; }
        if (!accessorio) { v.u = faccia ? sotto : pelle; v.v = 0.5f; }
        m.v.push_back(v);
      }
      m.t.push_back({b, b + 1, b + 2, 0});
      if (accessorio) break;
    }
  }
  return m;
}

// Lo stesso pannello, ma ancora appeso: tiene la sua vernice e i suoi graffi, ha un rovescio, e il modello parte dalla cerniera.
Ammaccature::Sciolto Ammaccature::sgancia(std::uint8_t id) const {
  Sciolto s;
  s.che = static_cast<Pezzo>(id);
  std::vector<size_t> quali;
  for (size_t i = 0; i < tutti_.size(); ++i) if (faccia_[i] == id && tutti_[i].foglio < INTERNO) quali.push_back(i);
  if (quali.empty()) return s;
  const bool dietro = s.che == Pezzo::cofano;                                // il cofano ha le cerniere verso i vetri, gli altri davanti
  double bordo = dietro ? 1e9 : -1e9;
  for (const size_t i : quali) for (size_t k = 0; k < 3; ++k) { const double z = guasta_.v[i * 3 + k].z; bordo = dietro ? std::min(bordo, z) : std::max(bordo, z); }
  int n = 0;
  for (const size_t i : quali) for (size_t k = 0; k < 3; ++k) if (const auto& v = guasta_.v[i * 3 + k]; std::fabs(v.z - bordo) < 0.12) { s.cerniera += Vec3{v.x, v.y, 0}; ++n; }
  s.cerniera = s.cerniera / std::max(1, n);
  s.cerniera.z = bordo;
  if (s.che == Pezzo::cofano || s.che == Pezzo::cofano_post) s.cerniera.x = 0;
  s.m.fogli = guasta_.fogli;
  const float tasselli = static_cast<float>(s.m.fogli[4].w) / 8, sotto = 19.5f / tasselli;
  for (const size_t i : quali)
    for (int faccia = 0; faccia < 2; ++faccia) {
      const auto b = static_cast<std::uint32_t>(s.m.v.size());
      for (size_t k = 0; k < 3; ++k) {
        VerticeM v = guasta_.v[i * 3 + (faccia ? 2 - k : k)];
        const float dentro = faccia ? 0.012f : 0.0f;                         // la lamiera ha uno spessore: il rovescio sta un dito più in là
        v.x -= static_cast<float>(s.cerniera.x) + v.nx * dentro; v.y -= static_cast<float>(s.cerniera.y) + v.ny * dentro; v.z -= static_cast<float>(s.cerniera.z) + v.nz * dentro;
        if (faccia) { v.nx = -v.nx; v.ny = -v.ny; v.nz = -v.nz; v.u = sotto; v.v = 0.5f; }
        s.m.v.push_back(v);
      }
      s.m.t.push_back({b, b + 1, b + 2, static_cast<std::uint8_t>(faccia ? 4 : tutti_[i].foglio)});
    }
  return s;
}

void Ammaccature::scorda(const Danni& d) {
  for (std::uint8_t i = 0; i < PEZZI; ++i) via_[i] = d.staccato(static_cast<Pezzo>(i));
  mai_ = false; vista_ = ~0u;
  volati_.clear();
}

bool Ammaccature::aggiorna(const Danni& d) {
  if (!mai_ && d.versione() == vista_) return false;
  d_ = &d;
  for (std::uint8_t i = 0; i < PEZZI; ++i) {
    const bool ora = d.staccato(static_cast<Pezzo>(i));
    if (ora && !via_[i] && !mai_ && i < CARROZZERIA && !trasparente(s_.rob.parti[i].di)) { Volato v; v.che = static_cast<Pezzo>(i); v.m = stacca(i, v.centro); if (!v.m.t.empty()) volati_.push_back(std::move(v)); }
    via_[i] = ora;
  }
  mai_ = false; vista_ = d.versione();
  piega();
  dipingi();
  sciolti_.clear();
  for (const auto& s : Sportelli{}.tutti) if (Sportelli::sciolto(d, s.chi)) if (Sciolto k = sgancia(static_cast<std::uint8_t>(s.chi)); !k.m.t.empty()) sciolti_.push_back(std::move(k));
  if (!sciolti_.empty()) {                         // sotto a un pannello che si apre c'è il vano: la scocca si rifà come se non ci fosse
    for (const auto& k : sciolti_) via_[n_di(k.che)] = true;
    piega();
    dipingi();
    for (const auto& k : sciolti_) via_[n_di(k.che)] = false;
  }
  d_ = nullptr;
  return true;
}

}  // namespace grafica
