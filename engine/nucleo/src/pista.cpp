#include "nucleo/pista.hpp"
#include "nucleo/percorso.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>

namespace nucleo {
namespace {

constexpr double C = CELLA, M = CELLA / 2, W = MEZZA_STRADA, H = PIANO, U = UNITA;
constexpr double SOPRA = 0.02;                     // la strada sta due centimetri sopra il prato
constexpr double SPONDA = 130 * UNITA;             // 7,93 m: il lato alto delle sopraelevate, 28,4 gradi
constexpr double RIALZO_GIRO = 28.0;               // m, altezza del giro della morte (l'originale in scala: 59)
constexpr double INVITO = 11.0, CURVA_INVITO = 105.0;       // m: l'ultimo tratto dei trampolini è concavo, e dà al muso la spinta che gli serve in volo

double casuale(std::uint32_t& s) {
  s ^= s << 13; s ^= s >> 17; s ^= s << 5;
  return s / 4294967296.0;
}

enum class Cima : std::uint8_t { unita, libera, dente, libera_con_invito, dente_con_invito, piana, atterraggio };   // prosegue; trampolino; trampolino basso in cima a una collina
struct Piattaforma { Vec3 capo, av; double lunga; bool scende = false; double piano = 0; };       // prolunga la strada su cui si atterra, incontro a chi salta
struct Contesto {                                          // ciò che si scopre solo guardando i vicini
  std::vector<Cima> cime;                                  // per tratto
  std::vector<double> piani;                               // per tratto: metri in piano sul bordo della prolunga, dove ne incrocia un'altra
  std::vector<bool> sotto_volo;                            // per cella
  std::vector<Piattaforma> piattaforme;
};

// Le sponde si costruiscono per ultime: solo allora si sa quali altre strade passano di lì.
struct Sponda { Vec3 a, b, ha, hb, n; double va, vb; };
struct Pilone { Vec3 base; double alto; bool gira; };
struct Struttura { std::vector<Sponda> sponde; std::vector<Pilone> piloni; };

// Costruttore: riceve geometria nel sistema locale dell'elemento e la posa ruotata a quarti di giro.
class Cantiere {
 public:
  Cantiere(Pista& p, const Contesto& ctx, Struttura& str) : p_(p), cime_(ctx.cime), piani_(ctx.piani), str_(str) {}

  Pista& p_;
  const std::vector<Cima>& cime_;                  // per tratto: come finisce la cima della rampa
  const std::vector<double>& piani_;
  Struttura& str_;
  double scala = 1;                                // le case sotto la traiettoria di un salto sono più piccole
  int quarti = 0;
  Vec3 origine;
  Tipo tipo = Tipo::rettilineo;
  Mat fondo = Mat::asfalto;
  int elemento = -1;
  double lungo = 0;                                // distanza progressiva, per la trama

  Vec3 dir(const Vec3& v) const {
    switch (quarti & 3) {
      case 1: return {v.z, v.y, -v.x};
      case 2: return {-v.x, v.y, -v.z};
      case 3: return {-v.z, v.y, v.x};
      default: return v;
    }
  }
  Vec3 pun(const Vec3& v) const { return origine + dir(v) * scala; }

  double piano() const { const size_t i = p_.tratti.size(); return i < piani_.size() ? piani_[i] : 0; }
  Cima cima() const {
    const size_t i = p_.tratti.size();
    return i < cime_.size() ? cime_[i] : Cima::unita;
  }

  struct Opzioni {
    Mat mat = Mat::asfalto;
    bool viadotto = false, sponde = false, linee = true;
    double spessore = 0.55;
    double conca = 0;                              // quanto si alzano i bordi: una gronda che riporta le ruote verso il centro
  };

  void nastro(const std::vector<Sezione>& s, Opzioni o) {
    Maglia& g = p_.maglia;
    double v = lungo;
    std::vector<std::array<std::uint32_t, 2>> righe;
    std::vector<double> prog;
    for (size_t i = 0; i < s.size(); ++i) {
      if (i) v += norma(s[i].c - s[i - 1].c);
      const Vec3 n = dir(s[i].a);
      righe.push_back({g.vertice(pun(s[i].c - s[i].d * s[i].m), n, -s[i].m, v), g.vertice(pun(s[i].c + s[i].d * s[i].m), n, s[i].m, v)});
      prog.push_back(v);
    }
    const int st = o.linee ? static_cast<int>(s[0].m * 4 + 0.5) : 0;
    if (o.conca > 0) {                             // fondo piatto al centro, parabola nel terzo esterno
      constexpr int LATI = 6;
      std::vector<std::vector<std::uint32_t>> r;
      for (size_t i = 0; i < s.size(); ++i) {
        std::vector<std::uint32_t> w;
        for (int k = -LATI; k <= LATI; ++k) {
          const double f = std::fabs(k) <= 1 ? 0.52 * k : (k < 0 ? -1 : 1) * (0.52 + 0.48 * (std::abs(k) - 1) / (LATI - 1)), x = f * s[i].m;
          const double t = std::max(0.0, (std::fabs(f) - 0.52) / 0.48), alza = o.conca * s[i].conca, pend = (f < 0 ? -1 : 1) * 2 * alza * t / (0.48 * s[i].m);
          w.push_back(g.vertice(pun(s[i].c + s[i].d * x + s[i].a * (alza * t * t)), dir(normale(s[i].a - s[i].d * pend)), x, prog[i]));
        }
        r.push_back(std::move(w));
      }
      for (size_t i = 1; i < r.size(); ++i)
        for (size_t k = 0; k + 1 < r[i].size(); ++k) {
          g.triangolo(r[i - 1][k], r[i - 1][k + 1], r[i][k + 1], o.mat, true, true, st);
          g.triangolo(r[i - 1][k], r[i][k + 1], r[i][k], o.mat, true, true, st);
        }
    } else {
      // Dove la strada si torce, un riquadro largo quanto lei non è piano: tagliato in due triangoli fa un'onda, sui raccordi sopraelevati
      // anche di 12 cm. Si divide in strisce finché l'onda resta sotto i sei millimetri: a 90 all'ora un centimetro ogni quattro metri
      // basta ad alzare una ruota. Vale anche per l'avvitamento: con ruote che hanno
      // un peso loro ogni piega della spirale è un colpo, e la strada vera di pieghe non ne ha.
      double onda = 0;
      for (size_t i = 1; i < s.size(); ++i) onda = std::max(onda, std::fabs(dot(s[i].d - s[i - 1].d, s[i].a)) * s[i].m / 2);
      const int strisce = static_cast<int>(limita(std::ceil(onda / 0.006), 1, 16));
      std::vector<std::vector<std::uint32_t>> r;
      for (size_t i = 0; i < s.size(); ++i) {
        std::vector<std::uint32_t> w{righe[i][0]};
        for (int k = 1; k < strisce; ++k) { const double x = s[i].m * (2.0 * k / strisce - 1); w.push_back(g.vertice(pun(s[i].c + s[i].d * x), dir(s[i].a), x, prog[i])); }
        w.push_back(righe[i][1]);
        r.push_back(std::move(w));
      }
      for (size_t i = 1; i < r.size(); ++i)
        for (size_t k = 0; k + 1 < r[i].size(); ++k) {
          g.triangolo(r[i - 1][k], r[i - 1][k + 1], r[i][k + 1], o.mat, true, true, st);
          g.triangolo(r[i - 1][k], r[i][k + 1], r[i][k], o.mat, true, true, st);
        }
    }
    if (o.viadotto) {
      for (size_t i = 1; i < s.size(); ++i) {
        const Sezione &a = s[i - 1], &b = s[i];
        const Vec3 ga = a.a * -o.spessore, gb = b.a * -o.spessore;
        const Vec3 al = a.c - a.d * a.m, ar = a.c + a.d * a.m, bl = b.c - b.d * b.m, br = b.c + b.d * b.m;
        g.quadro(pun(al + ga), pun(ar + ga), pun(br + gb), pun(bl + gb), Mat::impalcato, true, true);
        g.quadro(pun(al), pun(bl), pun(bl + gb), pun(al + ga), Mat::cemento, false, true);
        g.quadro(pun(ar), pun(br), pun(br + gb), pun(ar + ga), Mat::cemento, false, true);
      }
    }
    if (o.sponde) {
      for (int lato = -1; lato <= 1; lato += 2)
        for (size_t i = 1; i < s.size(); ++i) {
          const Sezione &a = s[i - 1], &b = s[i];
          const Vec3 pa = a.c + a.d * (lato * a.m) + a.a * (o.conca * a.conca), pb = b.c + b.d * (lato * b.m) + b.a * (o.conca * b.conca);
          sponda(pun(pa), pun(pb), dir(a.a) * (0.05 + 0.8 * a.conca), dir(b.a) * (0.05 + 0.8 * b.conca), prog[i - 1], prog[i], dir(a.d) * -lato);
        }
    }
  }
  void sponda(const Vec3& a, const Vec3& b, const Vec3& ha, const Vec3& hb, double va, double vb, const Vec3& n) { str_.sponde.push_back({a, b, ha, hb, n, va, vb}); }

  struct Arco { Vec3 c, d, a; double R, beta; };   // sezione curva: raggio e semiapertura
  void tubo(const std::vector<Arco>& s, Mat m, int spicchi, bool linee) {
    Maglia& g = p_.maglia;
    std::vector<std::vector<std::uint32_t>> righe;
    double v = lungo;
    for (size_t i = 0; i < s.size(); ++i) {
      if (i) v += norma(s[i].c - s[i - 1].c);
      std::vector<std::uint32_t> r;
      for (int k = 0; k <= spicchi; ++k) {
        const double th = s[i].beta * (2.0 * k / spicchi - 1);
        const Vec3 n = s[i].a * std::cos(th) - s[i].d * std::sin(th);
        r.push_back(g.vertice(pun(s[i].c + s[i].a * (s[i].R * (1 - std::cos(th))) + s[i].d * (s[i].R * std::sin(th))), dir(n), th * s[i].R, v));
      }
      righe.push_back(std::move(r));
    }
    for (size_t i = 1; i < righe.size(); ++i)
      for (size_t k = 0; k < static_cast<size_t>(spicchi); ++k) {
        const int st = linee ? 29 : 0;
        g.triangolo(righe[i - 1][k], righe[i - 1][k + 1], righe[i][k + 1], m, true, true, st);
        g.triangolo(righe[i - 1][k], righe[i][k + 1], righe[i][k], m, true, true, st);
      }
  }

  void tratto(std::vector<Sezione> s, bool alto = false) {
    for (auto& q : s) { q.c = pun(q.c); q.d = dir(q.d); q.a = dir(q.a); }
    p_.tratti.push_back({std::move(s), tipo, fondo, elemento, alto});
  }
  void scatola(double x, double y, double z, double sx, double h, double sz, Mat lati, Mat sopra, bool solido = true) {
    const bool gira = quarti & 1;
    p_.maglia.scatola(pun({x, y, z}), (gira ? sz : sx) * scala, h * scala, (gira ? sx : sz) * scala, lati, sopra, solido);
  }
  void pilone(double x, double z, double alto) {
    if (alto >= 1.5) str_.piloni.push_back({pun({x, 0, z}), alto, (quarti & 1) != 0});
  }
};

const Vec3 X{1, 0, 0}, Y{0, 1, 0};

std::vector<Sezione> retta(double x, double y, double z0 = -M, double z1 = M) {
  return {{{x, y, z0}, X, Y}, {{x, y, z1}, X, Y}};
}
// curva a sinistra da sud a ovest: centro (-cx, -cz), raggio R; sopra = fattore di sopraelevazione
std::vector<Sezione> arco(double centro, double R, double y, double inclina = 0, double passo = 2.4) {
  std::vector<Sezione> s;
  const int n = static_cast<int>(R * PI / 2 / passo) + 1;
  for (int i = 0; i <= n; ++i) {
    const double a = PI / 2 * i / n, ca = std::cos(a), sa = std::sin(a);
    const Vec3 fuori{ca, 0, sa};                   // a destra di chi curva a sinistra
    Vec3 d = fuori, su = Y;
    double yy = y;
    if (inclina > 0) {
      const double k = SPONDA * inclina / (2 * W), nn = std::sqrt(1 + k * k);
      d = (fuori + Y * k) / nn;
      su = (Y - fuori * k) / nn;
      yy += SPONDA * inclina / 2;
    }
    s.push_back({{centro + R * ca, yy, centro + R * sa}, d, su, inclina > 0 ? W * std::sqrt(1 + std::pow(SPONDA * inclina / (2 * W), 2)) : W});
  }
  return s;
}
std::vector<Sezione> specchia(std::vector<Sezione> s) {      // da curva a sinistra a curva a destra
  for (auto& q : s) {
    q.c.x = -q.c.x; q.d = {q.d.x, -q.d.y, -q.d.z}; q.a.x = -q.a.x;
  }
  return s;
}
std::vector<Sezione> esse(double verso) {                    // chicane: da x = verso·M (sud) a x = -verso·M (nord)
  const double R = (M * M + C * C) / (2 * M), amax = std::asin(C / R);
  std::vector<Sezione> s;
  const int n = 30;
  for (int i = 0; i <= n; ++i) {
    const double a = amax * i / n;
    s.push_back({{verso * (M - R * (1 - std::cos(a))), SOPRA, -C + R * std::sin(a)}, normale({std::cos(a), 0, verso * std::sin(a)}), Y});
  }
  for (int i = n - 1; i >= 0; --i) {
    const double a = amax * i / n;
    s.push_back({{-verso * (M - R * (1 - std::cos(a))), SOPRA, C - R * std::sin(a)}, normale({std::cos(a), 0, verso * std::sin(a)}), Y});
  }
  return s;
}
// L'ultimo tratto di un trampolino: senza, le ruote davanti lasciano il bordo per prime e l'auto parte in picchiata.
void invito(double t, double& y, double& m) {
  if (const double q = t - (C - INVITO); q > 0) { y += q * q / (2 * CURVA_INVITO); m += q / CURVA_INVITO; }
}
std::vector<Sezione> salita(double y0, double alto, double cima, bool con_invito = false) {
  std::vector<Sezione> s;
  const int n = 60;
  for (int i = 0; i <= n; ++i) {
    const double t = C * i / n;
    double y = profilo(t, alto, RACCORDO, cima), m = pendenza(t, alto, RACCORDO, cima);
    if (con_invito) invito(t, y, m);
    const double nn = std::sqrt(1 + m * m);
    s.push_back({{0, y0 + y, t - M}, X, {0, 1 / nn, -m / nn}});
  }
  return s;
}

// Pista d'atterraggio: una rampa che scende e la sua prolunga verso chi salta, in un solo profilo. Lasciando il bordo le ruote davanti
// cadono per prime e l'auto arriva col muso basso: su un tratto piano seguito da un dosso rimbalza, in discesa si posa.
// u: metri dal piede della rampa; la quota torna quella piena solo sul bordo della prolunga.
// Dove due salti si incrociano sullo stesso vuoto le prolunghe hanno in comune un angolo: lì (`piano` metri dal bordo) restano in piano,
// tutte e due alla stessa quota, e scendono solo dopo. Scendendo subito, ognuna dalla sua parte, l'una faceva all'altra un gradino di 44 cm.
constexpr double PROLUNGA = 30;
void atterraggio(double u, double alto, double piano, double& y, double& m) {
  const double bordo = piano > 0 ? 0 : 0.06;       // pendenza sul bordo
  const double dentro = piano > 0 ? 12 : 0, dosso = PROLUNGA - piano + dentro, inizio = C - dentro;      // il dosso comincia già sulla rampa: più dolce, chi atterra non rimbalza
  const double k = (alto - bordo * dosso / 2) / (inizio - RACCORDO / 2 + dosso / 2), q = std::min(u - inizio, dosso);
  if (u < RACCORDO) { y = k * u * u / (2 * RACCORDO); m = k * u / RACCORDO; }
  else if (q <= 0) { y = k * (u - RACCORDO / 2); m = k; }
  else { m = k - (k - bordo) * q / dosso; y = k * (inizio - RACCORDO / 2) + q * (k + m) / 2; }
}
std::vector<Sezione> salita_d_atterraggio(double y0, double alto, double piano) {
  std::vector<Sezione> s;
  for (int i = 0; i <= 60; ++i) {
    double y, m;
    atterraggio(C * i / 60, alto, piano, y, m);
    const double nn = std::sqrt(1 + m * m);
    s.push_back({{0, y0 + y, C * i / 60 - M}, X, {0, 1 / nn, -m / nn}});
  }
  return s;
}

// Trampolino basso per le rampe costruite in cima a una collina: oltre il bordo si atterra un piano più giù, e un volo da
// 13,7 m sul piano non lo regge nessuna auto vera. Qui il dente è di 3,4 m negli ultimi 34 m.
std::vector<Sezione> dente(double y0, bool con_invito) {
  constexpr double alto = 3.4, lungo = 34, piede = 12, m = alto / (lungo - piede / 2);
  std::vector<Sezione> s;
  for (int i = 0; i <= 60; ++i) {
    const double t = C * i / 60, q = t - (C - lungo);
    double y = q <= 0 ? 0 : q < piede ? m * q * q / (2 * piede) : m * (q - piede / 2), p = q <= 0 ? 0 : q < piede ? m * q / piede : m;
    if (con_invito) invito(t, y, p);
    const double nn = std::sqrt(1 + p * p);
    s.push_back({{0, y0 + y, t - M}, X, {0, 1 / nn, -p / nn}});
  }
  return s;
}

using Opz = Cantiere::Opzioni;

void giro_della_morte(Cantiere& k) {
  // Raggio variabile rho = rm (1 + e cos phi): curva dolce all'attacco, stretta in cima. Un cerchio di pari altezza
  // caricherebbe il doppio in basso.
  // Chi sale e chi scende si incrociano, visti di fianco, in mezzo alla cella: lì le due corsie devono stare a 2 SCARTO una
  // dall'altra. Lo spostamento è una curva dolce e costante sul piano (0,75 g a 95 km/h) che si raddrizza e si inverte solo
  // dentro il giro, dove il peso è triplo e l'aderenza di fianco pure.
  constexpr double e = 0.5, rm = RIALZO_GIRO / 2, mezzo = 3.7, SCARTO = 4.15, AGIO = 5;
  const double avanza = rm * e * PI, piano = C - avanza / 2, giro = 2 * PI * rm;       // avanza: quanto l'uscita è più avanti dell'ingresso
  // profilo nel piano verticale, a passi uguali di strada
  struct Punto { double z, y, f; };
  std::vector<Punto> p{{-avanza / 2, SOPRA + 0.02, 0}};
  constexpr int n = 240;
  const double ds = giro / n;
  double incrocio = 0;
  for (int i = 1; i <= n; ++i) {
    Punto q = p.back();
    const double fm = q.f + ds / 2 / (rm * (1 + e * std::cos(q.f)));
    q.f += ds / (rm * (1 + e * std::cos(fm)));
    q.z += ds * std::cos(fm); q.y += ds * std::sin(fm);
    if (incrocio == 0 && q.z >= 0) incrocio = i * ds;
    p.push_back(q);
  }
  // di traverso: accelerazione costante (con gli attacchi raccordati) sul piano, poi dritto fino all'incrocio
  constexpr int na = 40;
  const double da = piano / na;
  std::vector<double> x{0};
  double pend = 0;
  for (int i = 0; i < na; ++i) {
    const double t = (i + 0.5) * da;
    pend += liscissima(t / AGIO) * liscissima((piano - t) / AGIO) * da;
    x.push_back(x.back() + pend * da);
  }
  const double fattore = SCARTO / (x.back() + pend * incrocio);
  for (auto& q : x) q *= -fattore;
  pend *= -fattore;
  const double meta = giro / 2 - incrocio, dritto = (6 * SCARTO - 2 * meta * pend) / (4 * meta);       // pendenza in cima che azzera lì la curvatura
  const auto traverso = [&](double q) {            // q: strada dentro il giro, da 0 a metà
    if (q <= incrocio) return x.back() + pend * q;
    const double t = (q - incrocio) / meta, t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * -SCARTO + (t3 - 2 * t2 + t) * meta * pend + (t3 - t2) * meta * dritto;
  };
  std::vector<Sezione> s, su;
  for (int i = 0; i <= na; ++i) s.push_back({{x[static_cast<size_t>(i)], SOPRA + 0.02, -C + i * da}, X, Y, mezzo});
  const size_t primo = s.size() - 1;
  for (int i = 1; i <= n; ++i) {
    const auto& q = p[static_cast<size_t>(i)];
    const double l = i * ds;
    s.push_back({{l <= giro / 2 ? traverso(l) : -traverso(giro - l), q.y, q.z}, X, {0, std::cos(q.f), -std::sin(q.f)}, mezzo});
  }
  const size_t ultimo = s.size() - 1;
  for (int i = 1; i <= na; ++i) s.push_back({{-x[static_cast<size_t>(na - i)], SOPRA + 0.02, avanza / 2 + i * da}, X, Y, mezzo});
  su.assign(s.begin() + static_cast<long>(primo), s.begin() + static_cast<long>(ultimo) + 1);
  for (size_t i = 0; i < su.size(); ++i) su[i].conca = liscissima(static_cast<double>(std::min(i, su.size() - 1 - i)) / 18);      // la gronda nasce e muore piatta
  k.nastro(su, {Mat::asfalto, true, true, true, 0.35, 0.55});
  k.nastro({{{0, SOPRA, -C}, X, Y, W}, {{0, SOPRA, -C * 0.55}, X, Y, 10.5}, {{0, SOPRA, C * 0.55}, X, Y, 10.5}, {{0, SOPRA, C}, X, Y, W}}, {Mat::asfalto, false, false, false});
  for (double zz : {-16.0, 0.0, 16.0})             // tralicci di sostegno, solo da vedere
    for (double xx : {-12.5, 12.5}) k.scatola(xx, 0, zz, 0.35, RIALZO_GIRO * (zz == 0 ? 1.0 : 0.72), 0.35, Mat::traliccio, Mat::traliccio, true);
  k.tratto(s);
}

void avvitamento(Cantiere& k) {
  // Un giro intero in due celle, come nell'originale, ma disegnato come una montagna russa: a ogni punto la strada è
  // perpendicolare alla forza che sente chi passa a VPROG, quindi alle gomme resta poco da fare di lato.
  // Molti avvitamenti stanno subito dopo un tornante, dove si arriva a 45-55 km/h. Perciò i primi sette metri sono una rincorsa
  // piana, e la velocità di progetto è quella di chi arriva piano, non di chi arriva lanciato. I numeri vengono da una ricerca con
  // le auto vere, da 45 a 119 km/h, col volante e coi soli tasti: contava anche quanto a lungo restano appese a due ruote. Un
  // modello a punto materiale promuoveva forme impossibili.
  constexpr double R = 8.77, LARGO = R * 1.18, sfasa = 0.827, VPROG = 20.85, mezzo = 3.9, attacco = 0.132, piano = 0.058, SIGMA = 6.45;
  constexpr int n = 260;
  constexpr double dz = 2 * C / n;
  const auto via = [&](double z) {
    const double u = limita(((z + C) / (2 * C) - piano) / (1 - 2 * piano), 0, 1), f = 2 * PI * u - sfasa * std::sin(2 * PI * u);
    const double dolce = liscissima(u / attacco) * liscissima((1 - u) / attacco);     // tangente alla strada ai due capi
    return Vec3{LARGO * std::sin(f) * dolce, SOPRA + 0.02 + R * (1 - std::cos(f)), z};
  };
  std::vector<Vec3> p, tg, su, de;
  std::vector<double> rollio;
  for (int i = 0; i <= n; ++i) {
    const double z = -C + dz * i, h = 0.5;
    const Vec3 a = via(z - h), b = via(z), c = via(z + h);
    const double l1 = norma(b - a), l2 = norma(c - b);
    const Vec3 t = normale(c - a), curva = ((c - b) / l2 - (b - a) / l1) / ((l1 + l2) / 2);
    const double v2 = VPROG * VPROG - 2 * GRAVITA * 0.6 * b.y;           // in salita un po' di velocità se ne va
    Vec3 f = curva * v2 + Y * GRAVITA;
    const double w = liscissima((z + C) / 10) * liscissima((C - z) / 10);
    f = f * w + Y * (GRAVITA * (1 - w));
    const Vec3 u = normale(Y - t * t.y), r = cross(u, t);
    double th = std::atan2(dot(f, r), dot(f, u));
    if (i) while (th - rollio.back() > PI) th -= 2 * PI;
    if (i) while (th - rollio.back() < -PI) th += 2 * PI;
    p.push_back(b); tg.push_back(t); su.push_back(u); de.push_back(r); rollio.push_back(th);
  }
  // il rollio si liscia: meno torsione, quattro ruote a terra
  std::vector<Sezione> s;
  for (int i = 0; i <= n; ++i) {
    double somma = 0, peso = 0;
    for (int j = -140; j <= 140; ++j) {
      const double q = std::exp(-0.5 * std::pow(j * dz / SIGMA, 2));
      somma += q * rollio[static_cast<size_t>(std::clamp(i + j, 0, n))]; peso += q;
    }
    const double z = -C + dz * i, w = liscissima((z + C) / 10) * liscissima((C - z) / 10), capo = z < 0 ? rollio.front() : rollio.back();
    const double th = capo + (somma / peso - capo) * w;
    const size_t q = static_cast<size_t>(i);
    const Vec3 a = su[q] * std::cos(th) + de[q] * std::sin(th);
    s.push_back({p[q], normale(cross(a, tg[q])), a, mescola(W, mezzo, liscissima(std::min(z + C, C - z) / 22))});
  }
  k.nastro(s, {Mat::asfalto, true, true, true, 0.35});
  k.nastro({{{0, SOPRA, -C}, X, Y, W}, {{0, SOPRA, C}, X, Y, W}}, {Mat::cemento, false, false, false});
  for (int i = 1; i < 8; ++i) {                    // centine che reggono la spirale
    const size_t q = static_cast<size_t>(n * i / 8);
    const double z = s[q].c.z, x = s[q].c.x, y = s[q].c.y;
    if (y < 2.5) continue;
    const double lato = x >= 0 ? 1 : -1, xx = lato * (LARGO + 5.2);
    k.scatola(xx, 0, z, 0.3, y + 1.2, 0.3, Mat::traliccio, Mat::traliccio);
    if (s[q].a.y < 0.2) k.scatola((xx + x) / 2, y + 0.9, z, std::fabs(xx - x) / 2, 0.35, 0.25, Mat::traliccio, Mat::traliccio, false);
  }
  k.tratto(s);
}

void condotto(Cantiere& k, bool imbocco, bool ostruito) {
  std::vector<Cantiere::Arco> s;
  std::vector<Sezione> via;
  const int n = imbocco ? 48 : 4;
  for (int i = 0; i <= n; ++i) {
    const double t = static_cast<double>(i) / n, z = -M + C * t, f = imbocco ? liscissima(t) : 1.0;
    const double beta = std::max(0.02, PI * f), mezzo = mescola(W, PI * RAGGIO_TUBO, imbocco ? liscissima(t) : 1.0);
    const double R = mezzo / beta;                 // la strada si arrotola: stessa superficie, curvatura crescente
    s.push_back({{0, SOPRA, z}, X, Y, R, beta});
    via.push_back({{0, SOPRA, z}, X, Y, std::min(W, mescola(W, 4.5, f))});
  }
  k.tubo(s, Mat::tubo, 40, true);
  if (ostruito) {                                  // un blocco sul fondo: bisogna salire sulla parete
    k.scatola(0, 0, 0, 84 * U, 35 * U, 75 * U * 0.5, Mat::scacchi, Mat::giallo);
    via.clear();                                   // la via buona sale sulla parete destra e ridiscende
    for (int i = 0; i <= 40; ++i) {
      // lo spigolo del blocco sta a 45 gradi e la ruota bassa 8 gradi sotto la mezzeria: servono 62 gradi per tutta la sua lunghezza.
      // La forma è quella che ci arriva chiedendo meno aderenza, fra 44 e 58 km/h.
      const double t = i / 40.0, w = 2 * PI * t, th = std::pow(std::sin(PI * t), 2) * (0.917 - 0.205 * std::cos(w) + 0.007 * std::cos(2 * w) + 0.011 * std::cos(3 * w));
      via.push_back({{RAGGIO_TUBO * std::sin(th), SOPRA + RAGGIO_TUBO * (1 - std::cos(th)), -M + C * t}, {std::cos(th), std::sin(th), 0}, {-std::sin(th), std::cos(th), 0}, 3.0});
    }
  }
  k.tratto(via);
}

void chiocciola(Cantiere& k) {
  // entra da sud in x = -M, un giro completo a destra salendo di un piano, esce a nord in x = -M
  std::vector<Sezione> s;
  s.push_back({{-M, SOPRA, -C}, X, Y});
  const int n = 96;
  for (int i = 0; i <= n; ++i) {
    const double t = static_cast<double>(i) / n, a = 2 * PI * t;
    const Vec3 fuori{-std::cos(a), 0, std::sin(a)}, av{std::sin(a), 0, std::cos(a)};
    const double y = H * mescola(t, liscia(t), 0.5), m = H * mescola(1.0, 6 * t * (1 - t), 0.5) / (2 * PI * M);
    (void)av;
    // leggera inclinazione verso l'interno: 6 gradi
    const double inc = 0.105 * liscia(std::min(t, 1 - t) * 8);
    const Vec3 d = normale(-fuori * std::cos(inc) - Y * std::sin(inc));
    const Vec3 tang = normale(av + Y * m);
    s.push_back({fuori * M + Y * (SOPRA + y + 0.02), d, normale(cross(tang, d)), W});
  }
  s.push_back({{-M, H + SOPRA, C}, X, Y});
  k.nastro({s.begin(), s.begin() + 2}, {Mat::asfalto});
  k.nastro({s.begin() + 1, s.end()}, {Mat::asfalto, true, true, true});
  for (int i = 1; i < 12; ++i) {
    const double t = i / 12.0, a = 2 * PI * t, y = H * mescola(t, liscia(t), 0.5);
    k.scatola(-std::cos(a) * (M - W - 1.0), 0, std::sin(a) * (M - W - 1.0), 0.5, std::max(0.5, y - 0.4), 0.5, Mat::cemento, Mat::cemento);
  }
  k.pilone(-M, M * 1.5, H);
  k.tratto(s, true);
}

void casa(Cantiere& k, int quale, std::uint32_t seme) {
  switch (quale) {
    case 0:                                        // campo da tennis
      k.scatola(0, 0, 0, 9.2, 0.03, 15.2, Mat::cemento, Mat::campo_tennis, false);
      k.scatola(0, 0, 0, 6.4, 1.0, 0.05, Mat::rete, Mat::bianco, false);
      break;
    case 1:                                        // distributore
      k.scatola(6, 0, -8, 7, 4.2, 5, Mat::vetrata, Mat::tetto);
      k.scatola(-4, 0, -4, 0.25, 5.2, 0.25, Mat::metallo, Mat::metallo);
      k.scatola(-10, 0, -4, 0.25, 5.2, 0.25, Mat::metallo, Mat::metallo);
      k.scatola(-7, 5.2, -4, 6, 0.8, 4.5, Mat::rosso, Mat::bianco);
      k.scatola(-7, 0, -4, 0.5, 1.7, 0.35, Mat::rosso, Mat::bianco);
      k.scatola(-7, 0, -1.5, 0.5, 1.7, 0.35, Mat::rosso, Mat::bianco);
      break;
    case 2: {                                      // fienile con tetto a due falde
      const double a = 8, b = 11, h = 7, t = 12;
      k.scatola(0, 0, 0, a, h, b, Mat::legno_rosso, Mat::legno);
      auto& g = k.p_.maglia;
      for (int s = -1; s <= 1; s += 2)
        g.quadro(k.pun({s * (a + 0.6), h - 0.4, -b - 0.6}), k.pun({s * (a + 0.6), h - 0.4, b + 0.6}), k.pun({0, t, b + 0.6}), k.pun({0, t, -b - 0.6}), Mat::tetto, true, true);
      for (int s = -1; s <= 1; s += 2) {
        const Vec3 n = k.dir({0, 0, static_cast<double>(s)});
        const auto i = g.vertice(k.pun({-a, h, s * b}), n, 0, 0), j = g.vertice(k.pun({a, h, s * b}), n, 16, 0), l = g.vertice(k.pun({0, t, s * b}), n, 8, 5);
        g.triangolo(i, j, l, Mat::legno_rosso, true, true);
      }
      k.scatola(14, 0, 4, 2.4, 13, 2.4, Mat::metallo, Mat::metallo);
      break;
    }
    case 3: {                                      // uffici: ogni palazzo ha la sua altezza
      const double h = k.scala < 1 ? 7 : 18 + 26 * casuale(seme), l = 10 + 5 * casuale(seme), w = 10 + 5 * casuale(seme);
      k.scatola(0, 0, 0, l + 1.5, 4, w + 1.5, Mat::cemento, Mat::cemento);
      k.scatola(0, 4, 0, l, h, w, Mat::vetrata, Mat::cemento);
      k.scatola(l * 0.3, 4 + h, 0, l * 0.35, 3, w * 0.35, Mat::cemento, Mat::tetto);
      break;
    }
    case 4:                                        // mulino
      k.scatola(0, 0, 0, 3.4, 5, 3.4, Mat::mattoni, Mat::legno);
      k.scatola(0, 5, 0, 2.7, 7, 2.7, Mat::intonaco, Mat::legno);
      k.scatola(0, 12, 0, 2.9, 2.6, 2.9, Mat::legno, Mat::tetto);
      k.p_.mulini.push_back(k.pun({0, 13, -3.3}));
      k.p_.mulini.push_back(k.dir({0, 0, -1}));
      break;
    case 5:                                        // barca
      k.scatola(0, 0, 0, 8, 1.5, 2.2, Mat::bianco, Mat::legno);
      k.scatola(-1.5, 1.5, 0, 2.6, 1.6, 1.5, Mat::bianco, Mat::blu);
      k.scatola(2, 1.5, 0, 0.15, 12, 0.15, Mat::metallo, Mat::metallo);
      k.p_.maglia.quadro(k.pun({1.8, 3, 0}), k.pun({-6, 3.2, 0}), k.pun({1.0, 13, 0}), k.pun({1.8, 13.2, 0}), Mat::vela, false, true);
      break;
    default:                                       // ristorante
      k.scatola(0, 0, -7, 11, 5, 7, Mat::mattoni, Mat::tetto);
      k.scatola(0, 5, -7, 11.6, 0.7, 7.6, Mat::rosso, Mat::tetto);
      k.scatola(0, 0, 1.5, 10, 0.3, 2.5, Mat::legno, Mat::legno);
      k.scatola(-8, 0, 6, 0.2, 9, 0.2, Mat::metallo, Mat::metallo);
      k.scatola(-8, 9, 6, 2.6, 1.8, 0.3, Mat::giallo, Mat::rosso);
  }
}

// Un elemento di pista. Ritorna false se il codice non è un elemento noto.
bool elemento(Cantiere& k, std::uint8_t cod, int terreno, std::uint32_t seme) {
  static constexpr int R256 = 1, R512 = 2, R768 = 3;
  static constexpr int angoli_curva[4] = {R768, 0, R512, R256};
  static constexpr int angoli_in_giro[4] = {0, R768, R512, R256};
  auto quarto = [&](int q) { k.quarti = q; };
  Opz strada{k.fondo};
  const auto piana = [&](std::vector<Sezione> s) { k.nastro(s, strada); k.tratto(std::move(s)); };
  const auto curva = [&](bool larga) { return larga ? arco(-C, 1.5 * C, SOPRA) : arco(-M, M, SOPRA); };
  const auto fondo_di_gruppo = [&](Mat m) { k.fondo = m; strada.mat = m; };

  // le famiglie sterrate e ghiacciate ripetono quella asfaltata
  if (cod >= 0x0E && cod <= 0x17) { fondo_di_gruppo(Mat::terra); cod = static_cast<std::uint8_t>(cod - 0x0A); }
  else if (cod >= 0x18 && cod <= 0x21) { fondo_di_gruppo(Mat::ghiaccio); cod = static_cast<std::uint8_t>(cod - 0x14); }
  else if (cod >= 0x7D && cod <= 0x85) { fondo_di_gruppo(Mat::terra); cod = static_cast<std::uint8_t>(cod - 0x7D + 0x4A); }
  else if (cod >= 0x8A && cod <= 0x92) { fondo_di_gruppo(Mat::ghiaccio); cod = static_cast<std::uint8_t>(cod - 0x8A + 0x4A); }

  const auto traguardo = [&](int q) {
    quarto(q);
    k.tipo = Tipo::traguardo;
    piana(retta(0, SOPRA));
    for (double x : {-W - 0.9, W + 0.9}) k.scatola(x, 0, 0, 0.35, 7.4, 0.35, Mat::metallo, Mat::metallo);
    k.scatola(0, 6.0, 0, W + 1.3, 1.4, 0.25, Mat::scacchi, Mat::metallo);
    k.p_.traguardo = {k.pun({0, SOPRA, 0}), k.dir({0, 0, 1}), k.dir(X), W, true};
  };

  switch (cod) {
    case 0x01: case 0x86: case 0x93: fondo_di_gruppo(cod == 0x86 ? Mat::terra : cod == 0x93 ? Mat::ghiaccio : Mat::asfalto); traguardo(0); return true;
    case 0x87: case 0x94: case 0xB3: fondo_di_gruppo(cod == 0x87 ? Mat::terra : cod == 0x94 ? Mat::ghiaccio : Mat::asfalto); traguardo(R512); return true;
    case 0x88: case 0x95: case 0xB4: fondo_di_gruppo(cod == 0x88 ? Mat::terra : cod == 0x95 ? Mat::ghiaccio : Mat::asfalto); traguardo(R256); return true;
    case 0x89: case 0x96: case 0xB5: fondo_di_gruppo(cod == 0x89 ? Mat::terra : cod == 0x96 ? Mat::ghiaccio : Mat::asfalto); traguardo(R768); return true;
    case 0x04: case 0x05: {
      quarto(cod - 0x04);
      const int salite[4] = {0, R768, R512, R256};
      if (terreno >= 7 && terreno <= 10 && (salite[terreno - 7] & 1) == (k.quarti & 1)) {
        quarto(salite[terreno - 7]);
        k.tipo = Tipo::rampa;
        if (k.fondo == Mat::ghiaccio) fondo_di_gruppo(Mat::neve);      // un pendio al 27% non si sale sul ghiaccio: lì c'è neve sabbiata
        piana(salita(SOPRA, H, RACCORDO));
      } else {
        piana(retta(0, SOPRA));
      }
      return true;
    }
    case 0x06: case 0x07: case 0x08: case 0x09: quarto(angoli_curva[cod - 0x06]); k.tipo = Tipo::curva_stretta; piana(curva(false)); return true;
    case 0x0A: case 0x0B: case 0x0C: case 0x0D: quarto(angoli_curva[cod - 0x0A]); k.tipo = Tipo::curva_larga; piana(curva(true)); return true;
    case 0x22: case 0x23: case 0x63: case 0x64: case 0x65: case 0x66: case 0x67: case 0x68: {
      quarto((cod == 0x22 || cod == 0x63 || cod == 0x65 || cod == 0x67) ? 0 : R768);
      k.tipo = Tipo::viadotto;
      auto s = retta(0, H + SOPRA);
      k.nastro(s, {Mat::asfalto, true, true, true});
      k.tratto(s, true);
      if (cod == 0x22 || cod == 0x23) k.pilone(0, 0, H);
      if (cod == 0x63 || cod == 0x64) k.scatola(0, 0, 0, W - 0.3, H - 0.6, M, Mat::muro, Mat::cemento);
      if (cod == 0x65 || cod == 0x66) {            // sotto passa un'altra strada
        quarto(k.quarti + 1);
        k.tipo = Tipo::rettilineo;
        piana(retta(0, SOPRA));
      }
      return true;
    }
    case 0x24: case 0x25: case 0x26: case 0x27: case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x5F: case 0x60: case 0x61: case 0x62: {
      static constexpr int giri[4] = {R256, R768, 0, R512};
      const int base = cod < 0x28 ? 0x24 : cod < 0x40 ? 0x38 : 0x5F;
      quarto(giri[cod - base]);
      static constexpr int pendii[4] = {0, R768, R512, R256};          // 7 nord, 8 ovest, 9 sud, 10 est
      if (terreno >= 7 && terreno <= 10) {
        if (((pendii[terreno - 7] ^ k.quarti) & 1) == 0 && pendii[terreno - 7] != k.quarti) {
          // rampa opposta al pendio: è la testata di un ponte, in piano alla quota della collina (varianti C2-C5 del 1990)
          quarto(pendii[terreno - 7] + 2);
          k.tipo = Tipo::viadotto;
          auto s = retta(0, H + SOPRA);
          k.nastro(s, {Mat::asfalto, true, true, true});
          k.pilone(0, M * 0.9, H);
          k.tratto(s, true);
        } else {                                   // concorde col pendio: la strada lo segue
          k.tipo = Tipo::rampa;
          piana(salita(SOPRA, H, RACCORDO));
        }
        return true;
      }
      k.tipo = Tipo::rampa;
      const Cima q = k.cima();
      if (q == Cima::piana) { auto pari = retta(0, SOPRA); k.nastro(pari, strada); k.tratto(pari, true); return true; }     // in cima a una collina, dal lato di chi atterra: il dente sarebbe un muro
      const bool inv = q == Cima::libera_con_invito || q == Cima::dente_con_invito;
      auto s = q == Cima::atterraggio ? salita_d_atterraggio(SOPRA, H, k.piano()) : q == Cima::dente || q == Cima::dente_con_invito ? dente(SOPRA, inv) : salita(SOPRA, H, q == Cima::unita ? RACCORDO : 0.0, inv);
      k.nastro(s, {Mat::asfalto, true, true, true});
      if (base == 0x5F) {                          // rampa piena: fianchi in muratura
        for (int lato = -1; lato <= 1; lato += 2)
          for (size_t i = 6; i < s.size(); i += 6) {
            const Vec3 a = s[i - 6].c + X * (lato * (W - 0.1)), b = s[i].c + X * (lato * (W - 0.1));
            k.p_.maglia.quadro(k.pun({a.x, 0, a.z}), k.pun({b.x, 0, b.z}), k.pun(b), k.pun(a), Mat::muro, true, true);
          }
        const Vec3 f = s.back().c;
        k.p_.maglia.quadro(k.pun({-W, 0, f.z}), k.pun({W, 0, f.z}), k.pun({W, f.y - 0.5, f.z}), k.pun({-W, f.y - 0.5, f.z}), Mat::muro, true, true);
      } else {
        k.pilone(0, M * 0.35, s[41].c.y);
        k.pilone(0, M * 0.9, s[57].c.y);
      }
      if (base == 0x38)                            // ponte strallato: due antenne e i tiranti
        for (double x : {-W - 0.8, W + 0.8}) {
          k.scatola(x, 0, M * 0.55, 0.4, H + 11, 0.4, Mat::rosso, Mat::rosso);
          for (int i = 1; i <= 3; ++i)
            for (int v = -1; v <= 1; v += 2) {
              const double z = limita(M * 0.55 + v * i * 8.5, -M, M - 0.01), y = s[static_cast<size_t>((z + M) / C * 60)].c.y;
              const Vec3 a{x, H + 10.5, M * 0.55}, b{x, y + 0.8, z};
              k.p_.maglia.quadro(k.pun(a), k.pun(b), k.pun(b + Y * 0.16), k.pun(a + Y * 0.16), Mat::metallo, false, true);
            }
        }
      k.tratto(s, true);
      return true;
    }
    case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F: {
      const bool destra_alta = cod >= 0x2C;        // lban: alto a destra; rban: alto a sinistra
      quarto(cod & 3);
      k.tipo = Tipo::raccordo_sopraelevato;
      std::vector<Sezione> s;
      for (int i = 0; i <= 52; ++i) {
        const double t = i / 52.0, f = liscissima(t), kk = SPONDA * f / (2 * W) * (destra_alta ? 1 : -1), nn = std::sqrt(1 + kk * kk);
        const double fp = 30 * t * t * (1 - t) * (1 - t) / C * SPONDA / 2, tn = std::sqrt(1 + fp * fp);
        const Vec3 d{1 / nn, kk / nn, 0}, av{0, fp / tn, 1 / tn};
        s.push_back({{0, SOPRA + SPONDA * f / 2, -M + C * t}, d, normale(cross(av, d)), W * nn});
      }
      k.nastro(s, strada);
      k.tratto(s);
      return true;
    }
    case 0x30: case 0x31: case 0x32: case 0x33: {
      static constexpr int giri[4] = {R512, 0, R768, R256};
      quarto(giri[cod - 0x30]);
      k.tipo = Tipo::sopraelevata;
      const double kk = SPONDA / (2 * W), nn = std::sqrt(1 + kk * kk);
      const Vec3 d{1 / nn, kk / nn, 0}, a{-kk / nn, 1 / nn, 0};
      std::vector<Sezione> s{{{0, SOPRA + SPONDA / 2, -M}, d, a, W * nn}, {{0, SOPRA + SPONDA / 2, M}, d, a, W * nn}};
      k.nastro(s, strada);
      k.p_.maglia.quadro(k.pun({W, 0, -M}), k.pun({W, 0, M}), k.pun({W, SPONDA, M}), k.pun({W, SPONDA, -M}), Mat::muro, true, true);
      k.tratto(s);
      return true;
    }
    case 0x34: case 0x35: case 0x36: case 0x37: {
      quarto(angoli_curva[cod - 0x34]);
      k.tipo = Tipo::curva_sopraelevata;
      auto s = arco(-C, 1.5 * C, SOPRA, 1.0);
      k.nastro(s, strada);
      for (size_t i = 1; i < s.size(); ++i) {
        const Vec3 a = s[i - 1].c + s[i - 1].d * s[i - 1].m, b = s[i].c + s[i].d * s[i].m;
        k.p_.maglia.quadro(k.pun({a.x, 0, a.z}), k.pun({b.x, 0, b.z}), k.pun(b), k.pun(a), Mat::muro, true, true);
      }
      k.tratto(s);
      return true;
    }
    case 0x3C: case 0x3F: quarto(cod == 0x3F); k.tipo = Tipo::chicane; piana(esse(-1)); return true;
    case 0x3D: case 0x3E: quarto(cod == 0x3D); k.tipo = Tipo::chicane; piana(esse(1)); return true;
    case 0x40: case 0x41: quarto(cod - 0x40); k.tipo = Tipo::giro_della_morte; giro_della_morte(k); return true;
    case 0x42: case 0x43: {
      quarto(cod == 0x42 ? 0 : R768);
      k.tipo = Tipo::galleria;
      piana(retta(0, SOPRA));
      const double l = W + 0.7, h = 6.6;
      auto& g = k.p_.maglia;
      for (int s = -1; s <= 1; s += 2) {
        g.quadro(k.pun({s * l, 0, -M}), k.pun({s * l, 0, M}), k.pun({s * l, h - 1.5, M}), k.pun({s * l, h - 1.5, -M}), Mat::soffitto, true, true);
        g.quadro(k.pun({s * l, h - 1.5, -M}), k.pun({s * l, h - 1.5, M}), k.pun({s * (l - 2.2), h, M}), k.pun({s * (l - 2.2), h, -M}), Mat::soffitto, true, true);
        g.quadro(k.pun({s * (l + 7), 0, -M}), k.pun({s * (l + 7), 0, M}), k.pun({s * (l + 1), h + 1.2, M}), k.pun({s * (l + 1), h + 1.2, -M}), Mat::erba, true, true);
        for (double z : {-M, M}) g.quadro(k.pun({s * l, 0, z}), k.pun({s * (l + 7), 0, z}), k.pun({s * (l + 1), h + 1.2, z}), k.pun({s * l, h + 1.2, z}), Mat::muro, true, true);
      }
      g.quadro(k.pun({-l + 2.2, h, -M}), k.pun({-l + 2.2, h, M}), k.pun({l - 2.2, h, M}), k.pun({l - 2.2, h, -M}), Mat::soffitto, true, true);
      g.quadro(k.pun({-l - 1, h + 1.2, -M}), k.pun({-l - 1, h + 1.2, M}), k.pun({l + 1, h + 1.2, M}), k.pun({l + 1, h + 1.2, -M}), Mat::erba, true, true);
      for (double z : {-M, M}) g.quadro(k.pun({-l, h - 0.1, z}), k.pun({l, h - 0.1, z}), k.pun({l, h + 1.2, z}), k.pun({-l, h + 1.2, z}), Mat::muro, true, true);
      return true;
    }
    case 0x44: case 0x45: quarto(cod - 0x44); k.tipo = Tipo::tubo; condotto(k, false, false); return true;
    case 0x46: case 0x47: case 0x48: case 0x49: { static constexpr int g[4] = {0, R512, R768, R256}; quarto(g[cod - 0x46]); k.tipo = Tipo::imbocco_tubo; condotto(k, true, false); return true; }
    case 0x53: case 0x54: quarto(cod - 0x53); k.tipo = Tipo::tubo_ostruito; condotto(k, false, true); return true;
    case 0x4A:
      k.tipo = Tipo::incrocio;
      quarto(0); piana(retta(0, SOPRA));
      quarto(1); piana(retta(0, SOPRA + 0.004));
      return true;
    case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50: case 0x51: case 0x52: {
      const bool dx = cod >= 0x4F;
      quarto(angoli_in_giro[(cod - 0x4B) & 3]);
      k.tipo = Tipo::bivio;
      piana(retta(0, SOPRA + 0.004));
      piana(dx ? specchia(curva(false)) : curva(false));
      return true;
    }
    case 0x57: case 0x58: case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D: case 0x5E: {
      const bool dx = cod >= 0x5B;
      quarto(angoli_in_giro[(cod - 0x57) & 3]);
      k.tipo = Tipo::bivio;
      piana(retta(dx ? -M : M, SOPRA + 0.004, -C, C));
      piana(dx ? specchia(curva(true)) : curva(true));
      return true;
    }
    case 0x55: case 0x56: quarto(cod - 0x55); k.tipo = Tipo::avvitamento; avvitamento(k); return true;
    case 0x69: case 0x6A: case 0x6B: case 0x6C: {
      quarto(angoli_curva[cod - 0x69]);
      k.tipo = Tipo::curva_viadotto;
      auto s = arco(-C, 1.5 * C, H + SOPRA);
      k.nastro(s, {Mat::asfalto, true, true, true});
      for (double a : {0.15, 0.55, 0.95, 1.35}) k.scatola(-C + 1.5 * C * std::cos(a), 0, -C + 1.5 * C * std::sin(a), 0.8, H - 0.5, 0.8, Mat::cemento, Mat::cemento);
      k.tratto(s, true);
      return true;
    }
    case 0x6D: case 0x6E: case 0x6F: case 0x70: case 0x71: case 0x72: {
      const bool imbocco = cod >= 0x6F;
      static constexpr int gi[4] = {0, R256, R512, R768};
      quarto(imbocco ? gi[cod - 0x6F] : (cod == 0x6D ? 0 : R768));
      k.tipo = Tipo::autostrada;
      for (int s = -1; s <= 1; s += 2) {
        std::vector<Sezione> via;
        const int n = imbocco ? 14 : 1;
        for (int i = 0; i <= n; ++i) {
          const double t = static_cast<double>(i) / n, f = imbocco ? liscissima(t) : 1.0, fp = imbocco ? 30 * t * t * (1 - t) * (1 - t) / C : 0;
          via.push_back({{s * 2 * W * f, SOPRA + 0.002 * (s + 1), -M + C * t}, normale({1, 0, -s * 2 * W * fp}), Y});
        }
        piana(via);
      }
      if (!imbocco) {                              // spartitraffico alberato
        k.scatola(0, 0, 0, W - 0.25, 0.5, M, Mat::cemento, Mat::erba);
        k.p_.sagome.push_back({k.pun({0, 0.5, -M / 2}), 7, 11, Arredo::albero, seme});
        k.p_.sagome.push_back({k.pun({0, 0.5, M / 2}), 7, 10, Arredo::albero, seme * 7 + 1});
      } else {
        k.scatola(0, 0, M * 0.72, 2.2, 0.5, M * 0.27, Mat::cemento, Mat::erba);
      }
      return true;
    }
    case 0x73: case 0x74:
      quarto(cod == 0x73 ? 0 : R768);
      k.tipo = Tipo::slalom;
      piana(retta(0, SOPRA));
      for (int v = -1; v <= 1; v += 2) {
        k.scatola(v * 60 * U, 0, -v * 256 * U, 37 * U, 1.1, 0.7, Mat::sbarramento, Mat::sbarramento);
        k.p_.ostacoli.push_back({k.pun({v * 60 * U, SOPRA, -v * 256 * U}), 37 * U});
      }
      return true;
    case 0x75: case 0x76: case 0x77: case 0x78: quarto(angoli_in_giro[cod - 0x75]); k.tipo = Tipo::chiocciola; chiocciola(k); return true;
    case 0x79: case 0x7A: case 0x7B: case 0x7C: {
      // chiocciola speculare: si costruisce quella destra in una pista a parte e la si specchia in x
      quarto(0);
      k.tipo = Tipo::chiocciola;
      const size_t v0 = k.p_.maglia.vertici.size(), t0 = k.p_.tratti.size();
      const Vec3 o = k.origine;
      k.origine = {};
      chiocciola(k);
      k.origine = o;
      quarto(angoli_in_giro[cod - 0x79]);
      for (size_t i = v0; i < k.p_.maglia.vertici.size(); ++i) {
        auto& v = k.p_.maglia.vertici[i];
        const Vec3 p = k.pun({-v.x, v.y, v.z}), n = k.dir({-v.nx, v.ny, v.nz});
        v.x = static_cast<float>(p.x); v.y = static_cast<float>(p.y); v.z = static_cast<float>(p.z);
        v.nx = static_cast<float>(n.x); v.ny = static_cast<float>(n.y); v.nz = static_cast<float>(n.z);
        v.u = -v.u;
      }
      for (size_t i = t0; i < k.p_.tratti.size(); ++i)
        for (auto& s : k.p_.tratti[i].sez) {
          s.c = k.pun({-s.c.x, s.c.y, s.c.z});
          s.d = k.dir({s.d.x, -s.d.y, -s.d.z});
          s.a = k.dir({-s.a.x, s.a.y, s.a.z});
        }
      return true;
    }
    default: break;
  }
  if (cod == 0x97 || cod == 0x98 || cod == 0x99) {
    const Arredo a = cod == 0x97 ? Arredo::palma : cod == 0x98 ? Arredo::cactus : Arredo::albero;
    const double alti[3] = {12, 7, 15}, larghi[3] = {8, 4.4, 9.5};
    for (int i = 0; i < 3; ++i) {
      const double x = i ? (casuale(seme) - 0.5) * 34 : 0, z = i ? (casuale(seme) - 0.5) * 34 : 0, g = (0.75 + 0.4 * casuale(seme)) * k.scala;
      const Vec3 b = k.pun({x, 0, z});
      k.p_.sagome.push_back({b, larghi[cod - 0x97] * g, alti[cod - 0x97] * g, a, seme});
      k.scatola(x, 0, z, 0.28, 5, 0.28, Mat::tronco, Mat::tronco);
    }
    return true;
  }
  if (cod == 0x9A) { casa(k, 0, seme); return true; }
  if (cod >= 0x9B && cod <= 0xB2) {
    static constexpr int g[4] = {0, R512, R768, R256};
    quarto(g[(cod - 0x9B) & 3]);
    static constexpr int cosa[6] = {1, 2, 3, 4, 5, 6};
    casa(k, cosa[(cod - 0x9B) / 4], seme);
    k.scala = 1;
    return true;
  }
  return false;
}

int ingombro(std::uint8_t c) {     // bit 1: due colonne verso est; bit 0: due righe verso sud
  if ((c >= 0x0A && c <= 0x0D) || (c >= 0x14 && c <= 0x17) || (c >= 0x1E && c <= 0x21) || (c >= 0x34 && c <= 0x37) || (c >= 0x3C && c <= 0x3F) ||
      (c >= 0x57 && c <= 0x5E) || (c >= 0x69 && c <= 0x6C) || (c >= 0x75 && c <= 0x7C)) return 3;
  if (c == 0x40 || c == 0x55) return 1;
  if (c == 0x41 || c == 0x56) return 2;
  return 0;
}

double quota_a(const Pista& p, const Vec3& q) {
  const int cx = static_cast<int>(q.x / C), cz = static_cast<int>(q.z / C);
  return Pista::dentro(cx, cz) ? quota_terreno(p.terreno(cx, cz), q.x / C - cx, q.z / C - cz, nullptr) : 0;
}

void suolo(Pista& p) {
  Maglia& g = p.maglia;
  for (int cz = 0; cz < LATO; ++cz)
    for (int cx = 0; cx < LATO; ++cx) {
      const int t = p.terreno(cx, cz);
      const double x0 = cx * C, z0 = cz * C;
      const auto griglia = [&](int nx, int nz) {
        std::vector<std::uint32_t> v;
        for (int j = 0; j <= nz; ++j)
          for (int i = 0; i <= nx; ++i) {
            Vec3 n;
            const double fx = static_cast<double>(i) / nx, fz = static_cast<double>(j) / nz, y = quota_terreno(t, fx, fz, &n);
            v.push_back(g.vertice({x0 + fx * C, y, z0 + fz * C}, n, x0 + fx * C, z0 + fz * C));
          }
        for (int j = 0; j < nz; ++j)
          for (int i = 0; i < nx; ++i) {
            const size_t a = static_cast<size_t>(j) * static_cast<size_t>(nx + 1) + static_cast<size_t>(i), b = a + static_cast<size_t>(nx) + 1;
            g.triangolo(v[a], v[a + 1], v[b + 1], Mat::erba);
            g.triangolo(v[a], v[b + 1], v[b], Mat::erba);
          }
      };
      if (t == 1 || t == 0 || t == 6 || t > 18) {
        const Mat m = t == 1 ? Mat::acqua : Mat::erba;
        const double y = t == 6 ? H : 0;
        const auto a = g.vertice({x0, y, z0}, Y, x0, z0), b = g.vertice({x0 + C, y, z0}, Y, x0 + C, z0), c = g.vertice({x0 + C, y, z0 + C}, Y, x0 + C, z0 + C),
                   d = g.vertice({x0, y, z0 + C}, Y, x0, z0 + C);
        g.triangolo(a, b, c, m);
        g.triangolo(a, c, d, m);
      } else if (t >= 2 && t <= 5) {               // riva: l'acqua sta in 2 SO, 3 SE, 4 NE, 5 NO
        const auto a = g.vertice({x0, 0, z0}, Y, x0, z0), b = g.vertice({x0 + C, 0, z0}, Y, x0 + C, z0), c = g.vertice({x0 + C, 0, z0 + C}, Y, x0 + C, z0 + C),
                   d = g.vertice({x0, 0, z0 + C}, Y, x0, z0 + C);
        if (t == 2 || t == 4) {
          g.triangolo(a, b, d, t == 2 ? Mat::acqua : Mat::erba);
          g.triangolo(b, c, d, t == 4 ? Mat::acqua : Mat::erba);
        } else {
          g.triangolo(a, b, c, t == 3 ? Mat::acqua : Mat::erba);
          g.triangolo(a, c, d, t == 5 ? Mat::acqua : Mat::erba);
        }
      } else if (t <= 10) {
        const bool lungo_z = t == 7 || t == 9;
        griglia(lungo_z ? 1 : 30, lungo_z ? 30 : 1);
      } else {
        griglia(20, 20);
      }
    }
}

// Due viadotti che si incrociano alla stessa quota, o una rampa che porta su un viadotto messo di traverso: trucchi degli autori
// delle piste, possibili perché nell'originale le sponde non c'erano. Dove passa un'altra carreggiata la sponda si interrompe.
// Lo stesso vale per i piloni: dove sotto passa una strada non se ne piantano.
void posa_struttura(Pista& p, const Struttura& str) {
  struct Ingombro { Vec3 c; double r; };
  std::vector<Ingombro> dove;
  for (const Tratto& t : p.tratti) {
    const Vec3 c = (t.sez.front().c + t.sez.back().c) * 0.5;
    double r = 0;
    for (const auto& q : t.sez) r = std::max(r, norma(q.c - c) + q.m);
    dove.push_back({c, r});
  }
  const auto su_strada = [&](const Vec3& q) {
    for (size_t k = 0; k < p.tratti.size(); ++k) {
      if (norma(q - dove[k].c) > dove[k].r) continue;
      const auto& z = p.tratti[k].sez;
      for (size_t i = 1; i < z.size(); ++i) {
        const Vec3 av = z[i].c - z[i - 1].c, r = q - z[i - 1].c;
        const double f = dot(r, av) / std::max(1e-9, dot(av, av));
        if (f < 0 || f > 1 || z[i].a.y < 0.9) continue;
        const Vec3 e = r - av * f;
        const double su = dot(e, z[i].a);                          // la sponda è alta 85 cm: sporge anche se la sua strada è un po' più bassa
        if (su > -0.85 && su < 1.4 && std::fabs(dot(e, z[i].d)) < z[i].m - 0.3) return true;
      }
    }
    return false;
  };
  Maglia& g = p.maglia;
  const auto sulla_carreggiata = [&](const Pilone& q) {
    for (size_t k = 0; k < p.tratti.size(); ++k) {
      if (std::hypot(q.base.x - dove[k].c.x, q.base.z - dove[k].c.z) > dove[k].r + 1) continue;
      const auto& z = p.tratti[k].sez;
      for (size_t i = 1; i < z.size(); ++i) {
        const Vec3 av{z[i].c.x - z[i - 1].c.x, 0, z[i].c.z - z[i - 1].c.z}, r{q.base.x - z[i - 1].c.x, 0, q.base.z - z[i - 1].c.z};
        const double l2 = dot(av, av), f = l2 > 1e-6 ? dot(r, av) / l2 : 0;
        if (f < -0.02 || f > 1.02 || z[i].c.y > q.base.y + q.alto - 3) continue;       // la strada che il pilone regge non conta
        if (norma(r - av * f) < z[i].m + 1.2) return true;
      }
    }
    return false;
  };
  for (const Pilone& q : str.piloni) {
    if (sulla_carreggiata(q)) continue;
    p.maglia.scatola(q.base, 0.7, q.alto - 0.5, 0.7, Mat::cemento, Mat::cemento, true);
    p.maglia.scatola(q.base + Y * (q.alto - 1.4), q.gira ? 0.8 : 3.6, 0.9, q.gira ? 3.6 : 0.8, Mat::cemento, Mat::cemento, true);
  }
  for (const Sponda& s : str.sponde) {
    const auto pezzo = [&](double f0, double f1) {
      const Vec3 a = mescola(s.a, s.b, f0), b = mescola(s.a, s.b, f1), ha = mescola(s.ha, s.hb, f0), hb = mescola(s.ha, s.hb, f1);
      const double va = mescola(s.va, s.vb, f0), vb = mescola(s.va, s.vb, f1);
      const auto i = g.vertice(a, s.n, 0, va), j = g.vertice(b, s.n, 0, vb), k = g.vertice(b + hb, s.n, 0.85, vb), l = g.vertice(a + ha, s.n, 0.85, va);
      g.triangolo(i, j, k, Mat::guardrail, true, true);
      g.triangolo(i, k, l, Mat::guardrail, true, true);
    };
    if (s.ha.y < 0.7 * norma(s.ha)) { pezzo(0, 1); continue; }          // pareti e soffitti: nessuno le attraversa
    const int n = std::max(1, static_cast<int>(norma(s.b - s.a) / 1.5));
    int da = -1;
    for (int i = 0; i <= n; ++i) {
      const bool libera = i < n && !su_strada(mescola(s.a, s.b, (i + 0.5) / n));
      if (libera && da < 0) da = i;
      if (!libera && da >= 0) { pezzo(static_cast<double>(da) / n, static_cast<double>(i) / n); da = -1; }
    }
  }
}

void costruisci_una_volta(Pista& p, const Contesto& ctx) {
  Struttura str;
  p.maglia = {}; p.tratti.clear(); p.elementi.clear(); p.sagome.clear(); p.mulini.clear(); p.ostacoli.clear(); p.traguardo = {};
  suolo(p);
  for (int z = 0; z < LATO; ++z)
    for (int x = 0; x < LATO; ++x) {
      const std::uint8_t c = p.cella(x, z);
      if (c == 0 || c >= 0xB6) continue;
      const int t = p.terreno(x, z), f = ingombro(c);
      const double base = t == 6 ? H : 0;
      Cantiere k(p, ctx, str);
      k.origine = {(x + 0.5 + (f & 2 ? 0.5 : 0)) * C, base, (z + 0.5 - (f & 1 ? 0.5 : 0)) * C};
      k.elemento = static_cast<int>(p.elementi.size());
      if (!ctx.sotto_volo.empty() && ctx.sotto_volo[static_cast<size_t>(z * LATO + x)] && c >= 0x97) k.scala = 0.65;
      std::uint32_t seme = static_cast<std::uint32_t>(x * 7919 + z * 104729 + c * 31 + 17) | 1u;
      p.elementi.push_back({c, x, z, base});
      if (!elemento(k, c, t, seme)) p.elementi.pop_back();
    }
  for (const auto& q : ctx.piattaforme) {
    Cantiere k(p, ctx, str);
    k.quarti = std::fabs(q.av.x) > 0.5 ? (q.av.x > 0 ? 1 : 3) : (q.av.z > 0 ? 0 : 2);
    k.origine = q.capo;
    k.tipo = Tipo::viadotto;
    const double piano = q.piano;
    std::vector<Sezione> s{{{0, 0, -q.lunga}, X, Y}, {{0, 0, 0}, X, Y}};
    if (q.scende) {
      s.clear();
      const auto taglio = [&](double l) {          // l: metri dal capo
        double y, m;
        atterraggio(C + l, H, piano, y, m);
        const double nn = std::sqrt(1 + m * m);
        s.push_back({{0, y - H, -l}, X, {0, 1 / nn, m / nn}});
      };
      if (piano > 0) taglio(PROLUNGA);
      for (int i = 0; i <= 15; ++i) taglio((PROLUNGA - piano) * (1 - i / 15.0));
    }
    k.nastro(s, {Mat::asfalto, true, true, true});
    k.tratto(s, true);
    const double base = quota_a(p, q.capo - q.av * (q.lunga * 0.8));
    k.origine.y = base;
    k.pilone(0, -q.lunga * 0.8, q.capo.y - base - (q.scende ? 0.8 : 0));
  }
  posa_struttura(p, str);
  // recinzione: una rete bassa intorno al campo, che si urta
  for (int i = 0; i < LATO; ++i) {
    const double a = i * C, b = a + C, L = LATO * C;
    const auto lato = [&](Vec3 p0, Vec3 p1) { p.maglia.quadro(p0, p1, p1 + Y * 1.6, p0 + Y * 1.6, Mat::guardrail, true, true); };
    lato({a, 0, 0.4}, {b, 0, 0.4}); lato({a, 0, L - 0.4}, {b, 0, L - 0.4});
    lato({0.4, 0, a}, {0.4, 0, b}); lato({L - 0.4, 0, a}, {L - 0.4, 0, b});
  }
}

}  // namespace

double profilo(double t, double alto, double piede, double cima) {
  const double m = alto / (CELLA - piede / 2 - cima / 2);
  t = limita(t, 0, CELLA);
  if (t < piede) return m * t * t / (2 * piede);
  if (t <= CELLA - cima) return m * (t - piede / 2);
  return alto - m * (CELLA - t) * (CELLA - t) / (2 * cima);
}
double pendenza(double t, double alto, double piede, double cima) {
  const double m = alto / (CELLA - piede / 2 - cima / 2);
  t = limita(t, 0, CELLA);
  if (t < piede) return m * t / piede;
  if (t <= CELLA - cima) return m;
  return m * (CELLA - t) / cima;
}

double quota_terreno(int t, double x, double z, Vec3* n) {   // x, z in 0..1 dentro la cella
  if (t == 6) { if (n) *n = Y; return H; }
  if (t < 7 || t > 18) { if (n) *n = Y; return 0; }
  // direzione in cui si sale, a quarti di giro: 7 nord, 8 ovest, 9 sud, 10 est
  const auto P = [](double s) { return profilo(s * C, 1.0); };
  const auto D = [](double s) { return pendenza(s * C, 1.0); };
  double h, dx = 0, dz = 0;
  if (t <= 10) {
    const double s = t == 7 ? z : t == 8 ? 1 - x : t == 9 ? 1 - z : x;
    h = P(s);
    const double d = D(s);
    if (t == 7) dz = d; else if (t == 8) dx = -d; else if (t == 9) dz = -d; else dx = d;
  } else {
    const bool dentro = t >= 15;
    // angolo alto (esterni) o basso (interni): 11 NO, 12 SO, 13 SE, 14 NE; 15 SE, 16 NE, 17 NO, 18 SO
    static constexpr int ex[4] = {0, 0, 1, 1}, ez[4] = {1, 0, 0, 1}, ix[4] = {1, 1, 0, 0}, iz[4] = {0, 1, 1, 0};
    const int i = dentro ? t - 15 : t - 11;
    const int lx = dentro ? ix[i] : ex[i], lz = dentro ? iz[i] : ez[i];
    const double a = lx ? x : 1 - x, b = lz ? z : 1 - z, sa = lx ? 1.0 : -1.0, sb = lz ? 1.0 : -1.0;
    if (dentro) {
      const double pa = P(a), pb = P(b);           // vicini all'angolo basso valgono entrambi 1
      h = 1 - pa * pb; dx = -D(a) * pb * sa; dz = -D(b) * pa * sb;
    } else {
      const double pa = P(a), pb = P(b);
      h = pa * pb; dx = D(a) * pb * sa; dz = D(b) * pa * sb;
    }
  }
  if (n) *n = normale({-dx * H, 1, -dz * H});
  return h * H;
}

int Pista::ingombro(std::uint8_t c) { return nucleo::ingombro(c); }

Pista Pista::pezzo(std::uint8_t c, int terreno) {
  Pista p;
  Struttura str;
  const Contesto ctx;
  Cantiere k(p, ctx, str);
  k.elemento = 0;
  p.elementi.push_back({c, 0, 0, 0});
  if (!elemento(k, c, terreno, 12345u + c)) p.elementi.pop_back();
  posa_struttura(p, str);
  return p;
}

const char* nome(Tipo t) {
  static constexpr const char* N[] = {"rettilineo", "curva stretta", "curva larga", "chicane", "incrocio", "bivio", "traguardo", "rampa", "viadotto",
                                      "curva sul viadotto", "raccordo", "sopraelevata", "curva sopraelevata", "giro della morte", "galleria",
                                      "imbocco del tubo", "tubo", "tubo ostruito", "avvitamento", "chiocciola", "autostrada", "slalom", "volo"};
  return N[static_cast<size_t>(t)];
}

Pista Pista::costruisci(const std::vector<std::uint8_t>& d, const std::string& nome) {
  if (d.size() < 1802) throw std::runtime_error(nome + ": una pista di Stunts è di 1802 byte, qui sono " + std::to_string(d.size()));
  Pista p;
  p.nome = nome;
  p.scenario = d[900] < 5 ? d[900] : 0;
  for (int z = 0; z < LATO; ++z)
    for (int x = 0; x < LATO; ++x) {
      p.celle[static_cast<size_t>(z * LATO + x)] = d[static_cast<size_t>(z * LATO + x)];
      p.terreni[static_cast<size_t>(z * LATO + x)] = d[static_cast<size_t>(901 + (LATO - 1 - z) * LATO + x)];   // il terreno è scritto da nord a sud
    }
  costruisci_una_volta(p, {});
  // seconda passata: una rampa la cui cima non tocca nessun altro tratto diventa un trampolino, ciò che sta sotto il volo si
  // abbassa, e la strada di là si allunga incontro a chi atterra
  Contesto ctx;
  ctx.cime.assign(p.tratti.size(), Cima::unita);
  ctx.sotto_volo.assign(LATO * LATO, false);
  bool rifai = false;
  for (size_t i = 0; i < p.tratti.size(); ++i) {
    const Tratto& t = p.tratti[i];
    if (t.tipo != Tipo::rampa || !t.alto) continue;
    const Vec3 cima = t.sez.back().c, piede = t.sez.front().c, av = normale({cima.x - piede.x, 0, cima.z - piede.z});
    bool toccata = false, pari = false;
    double arrivo = 0;
    for (size_t j = 0; j < p.tratti.size() && !toccata; ++j) {
      if (j == i) continue;
      const auto& sz = p.tratti[j].sez;
      for (int verso = 0; verso < 2; ++verso) {
        const Vec3 q = verso ? sz.back().c : sz.front().c, dopo = verso ? sz[sz.size() - 2].c : sz[1].c, r = q - cima;
        if (norma(r) < 1.5) { toccata = true; break; }
        const double l = r.x * av.x + r.z * av.z;
        if (l < 3 || l > 3.1 * C || norma(Vec3{r.x, 0, r.z} - av * l) > 1.5) continue;
        if (dot(normale({dopo.x - q.x, 0, dopo.z - q.z}), av) < 0.95) continue;
        const bool stesso = std::fabs(r.y) < 1.5, sotto = piede.y > H * 0.5 && std::fabs(r.y + H) < 1.5;
        if ((stesso || sotto) && (arrivo == 0 || l < arrivo - 1 || (l < arrivo + 1 && stesso && !pari))) {
          arrivo = l; pari = stesso;
        }
      }
    }
    if (toccata) continue;
    ctx.cime[i] = arrivo > 0 && !pari ? Cima::dente : Cima::libera;
    rifai = true;
    for (double l = C / 2; l < (arrivo > 0 ? arrivo : C); l += C) {
      const int cx = static_cast<int>((cima.x + av.x * l) / C), cz = static_cast<int>((cima.z + av.z * l) / C);
      if (dentro(cx, cz)) ctx.sotto_volo[static_cast<size_t>(cz * LATO + cx)] = true;
    }
  }
  if (rifai) {
    costruisci_una_volta(p, ctx);
    {                                              // un dente in mezzo a un volo troppo lungo è la rampa d'arrivo vista dal retro
      p.maglia.indicizza(LATO * CELLA);
      const Percorso via = Percorso::traccia(p);
      bool spianate = false;
      for (const Salto& z : via.salti)
        for (size_t i = 0; z.vuoto > 100 && i < p.tratti.size() && i < ctx.cime.size(); ++i) {
          const auto& t = p.tratti[i];
          if (ctx.cime[i] != Cima::dente || norma(t.sez.front().c - via.via[z.arrivo].c) > 5) continue;
          if (dot(t.sez.front().c - t.sez.back().c, via.via[z.arrivo].v) <= 0) continue;
          ctx.cime[i] = Cima::piana; spianate = true;
        }
      if (spianate) costruisci_una_volta(p, ctx);
    }
    // terza passata, dove il percorso salta davvero: l'invito concavo sulla rampa di stacco (visto da chi arriva dall'altra parte
    // sarebbe un gradino) e la strada di là allungata di 30 m. Il vuoto di una cella chiederebbe 130 km/h, che molte rincorse
    // originali non permettono a un'auto vera; così ne restano 32 m, da 95 km/h. I salti di due o tre celle restano grandi.
    p.maglia.indicizza(LATO * CELLA);              // il percorso interroga il terreno
    const Percorso via = Percorso::traccia(p);
    bool inviti = false;
    for (const Salto& z : via.salti)
      for (size_t i = 0; i < p.tratti.size() && i < ctx.cime.size(); ++i) {
        if ((ctx.cime[i] != Cima::libera && ctx.cime[i] != Cima::dente) || norma(p.tratti[i].sez.back().c - via.via[z.stacco].c) > 4) continue;
        const Vec3 av = p.tratti[i].sez.back().c - p.tratti[i].sez.front().c;
        if (dot(av, via.via[z.stacco].v) <= 0) continue;
        ctx.cime[i] = ctx.cime[i] == Cima::libera ? Cima::libera_con_invito : Cima::dente_con_invito;
        inviti = true;
        if (z.vuoto < 45) continue;
        const Vec3 arrivo = via.via[z.arrivo].c;
        Vec3 capo;
        double vicino = 4;
        for (const Tratto& t : p.tratti)
          for (const Vec3& q : {t.sez.front().c, t.sez.back().c}) if (const double l = norma(q - arrivo); l < vicino) { vicino = l; capo = q; }
        if (vicino < 4) ctx.piattaforme.push_back({capo, normale({av.x, 0, av.z}), PROLUNGA});
      }
    // di là c'è spesso una rampa che scende: prolunga e rampa diventano una sola pista d'atterraggio. Se però nel vuoto passa un altro
    // viadotto alla stessa quota, la prolunga inclinata gli finirebbe sotto: allora resta piana e la cima si raccorda.
    // Lo stesso con un'altra prolunga: i tratti qui sopra non la contengono ancora, ma l'angolo in comune si conosce già.
    ctx.piani.assign(ctx.cime.size(), 0);
    for (auto& q : ctx.piattaforme) {
      bool incrocia = false;
      for (const auto& w : ctx.piattaforme) {
        const Vec3 da = q.capo - q.av * q.lunga, r = w.capo - w.av * (w.lunga / 2) - da;       // dal mio bordo al centro dell'altra
        if (std::fabs(dot(q.av, w.av)) > 0.5 || std::fabs(r.y) > 1.5) continue;
        const double l = dot(r, q.av), lato = std::fabs(dot(r, w.av));                         // l'altra è di traverso
        if (l > -W && l < q.lunga && lato < W + w.lunga / 2) q.piano = std::max(q.piano, l + W);
      }
      for (const Tratto& t : p.tratti)
        for (size_t i = 1; i < t.sez.size() && !incrocia; ++i)
          for (int k = 0; k <= 10; ++k) {
            const Vec3 r = mescola(t.sez[i - 1].c, t.sez[i].c, k / 10.0) - q.capo;
            const double l = -dot(r, q.av);
            incrocia |= l > 1 && l < PROLUNGA + W && std::fabs(r.y) < 6 && norma(Vec3{r.x, 0, r.z} + q.av * l) < W * 2;
          }
      for (size_t i = 0; i < p.tratti.size() && i < ctx.cime.size(); ++i)
        if (ctx.cime[i] == Cima::libera && norma(p.tratti[i].sez.back().c - q.capo) < 4) { ctx.cime[i] = incrocia ? Cima::unita : Cima::atterraggio; q.scende = !incrocia; ctx.piani[i] = q.piano; }
    }
    if (inviti) costruisci_una_volta(p, ctx);
  }
  p.maglia.indicizza(LATO * CELLA);
  return p;
}

namespace {
std::string maiuscolo(std::string s) {
  for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return s;
}
}  // namespace

std::vector<std::string> Pista::elenco(const std::string& cartella) {
  std::vector<std::string> f;
  for (size_t da = 0; da <= cartella.size();) {      // anche più cartelle, separate da "|"; quelle che non ci sono non contano
    const size_t a = std::min(cartella.find('|', da), cartella.size());
    std::error_code x;
    for (std::filesystem::directory_iterator e(cartella.substr(da, a - da), x), fine; !x && e != fine; e.increment(x))
      if (maiuscolo(e->path().extension().string()) == ".TRK") f.push_back(e->path().generic_string());
    da = a + 1;
  }
  std::sort(f.begin(), f.end(), [](const auto& a, const auto& b) { return maiuscolo(a) < maiuscolo(b); });
  return f;
}
std::string Pista::trova(const std::string& cartella, const std::string& nome) {
  for (const auto& f : elenco(cartella))
    if (maiuscolo(std::filesystem::path(f).stem().string()) == maiuscolo(nome)) return f;
  throw std::runtime_error("pista sconosciuta: " + nome);
}

Pista Pista::leggi(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::vector<std::uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  std::string n = file.substr(file.find_last_of("/\\") + 1);
  n = n.substr(0, n.find_last_of('.'));
  for (auto& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return costruisci(d, n);
}

}  // namespace nucleo
