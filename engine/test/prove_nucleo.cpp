// Prove del nucleo: dati, gomma, prestazioni contro i valori pubblicati, determinismo, piste originali, giri completi.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "originali.hpp"

#include <atomic>
#include <thread>

#include "nucleo/gara.hpp"
#include "nucleo/misure.hpp"

using namespace nucleo;

static const std::string AUTO = std::string(STUNTS_DATI) + "/auto";
static const std::vector<Scheda>& garage() { static const auto g = leggi_garage(AUTO); return g; }
static const Scheda& una(const std::string& id) {
  for (const auto& s : garage()) if (s.id == id) return s;
  throw std::runtime_error(id);
}
template <class F> static void in_parallelo(size_t n, F f) {
  std::atomic<size_t> k{0};
  std::vector<std::thread> t;
  for (int i = 0; i < 6; ++i) t.emplace_back([&] { for (size_t j; (j = k++) < n;) f(j); });
  for (auto& x : t) x.join();
}

TEST_CASE("il garage ha le undici auto di Stunts, tutte diverse") {
  REQUIRE(garage().size() == 11);
  for (const auto& a : garage()) {
    CAPTURE(a.id);
    CHECK(a.massa.totale > 700);
    CHECK(a.potenza_massima() / 735.5 > 150);
    CHECK(a.tra.marce.size() >= 4);
    for (size_t i = 1; i < a.tra.marce.size(); ++i) CHECK(a.tra.marce[i] < a.tra.marce[i - 1]);
    for (const auto& b : garage()) if (a.id != b.id) CHECK(a.massa.totale / a.potenza_massima() != b.massa.totale / b.potenza_massima());
  }
}

TEST_CASE("curva della gomma: picco esatto a scorrimento 1, poi cala senza crollare") {
  CHECK(curva_gomma(0) == 0);
  CHECK(curva_gomma(1) == doctest::Approx(1).epsilon(0.002));
  for (double r = 0.05; r < 1; r += 0.05) CHECK(curva_gomma(r) > curva_gomma(r - 0.05));
  CHECK(curva_gomma(3) < 0.97);
  CHECK(curva_gomma(8) > 0.70);
}

TEST_CASE("prestazioni misurate su strada contro quelle pubblicate") {
  const auto& g = garage();
  std::vector<Misure> m(g.size());
  in_parallelo(g.size(), [&](size_t i) { m[i] = misura(g[i]); });
  for (size_t i = 0; i < g.size(); ++i) {
    const auto& a = g[i].attese;
    CAPTURE(g[i].id);
    CHECK(m[i].zero_cento == doctest::Approx(a.zero_cento).epsilon(0.21));
    CHECK(m[i].quattrocento == doctest::Approx(a.quattrocento).epsilon(0.07));
    CHECK(m[i].velocita_massima == doctest::Approx(a.velocita_massima).epsilon(0.04));
    CHECK(m[i].frenata_100 == doctest::Approx(a.frenata_100).epsilon(0.09));
    CHECK(m[i].laterale == doctest::Approx(a.laterale).epsilon(0.13));
  }
}

TEST_CASE("ferma in salita col freno a mano non scivola, in folle a motore acceso non trema") {
  Maglia m;
  const double p = 0.15;                           // pendio del 15%
  m.quadro({0, 0, 0}, {400, 0, 0}, {400, 400 * p, 400}, {0, 400 * p, 400}, Mat::asfalto);
  m.indicizza(400);
  Veicolo v(una("COUN"));
  const Vec3 n = normale({0, 1, -p});
  v.posa({200, 200 * p, 200}, Quat::guarda(normale({0, p, 1}), n));
  for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, m);
  const Vec3 a = v.pos;
  for (int i = 0; i < 480 * 5; ++i) v.passo({0, 0, 0, true, 0}, m);
  CHECK(norma(v.pos - a) < 0.10);
  CHECK(norma(v.rot) < 0.01);
}

TEST_CASE("in volo il baricentro segue la parabola") {
  const Maglia m = piazzale();
  Veicolo v(una("VETT"));
  v.posa({30000, 40, 1000}, Quat{});
  v.lancia(30);
  v.vel.y = 6;
  for (auto& r : v.ruote) r.salita = 6;              // le ruote hanno un peso loro: si lancia tutto insieme
  const double y0 = v.pos.y;
  for (int i = 0; i < 480; ++i) v.passo({}, m);
  CHECK(v.appoggi() == 0);
  CHECK(v.pos.y - y0 == doctest::Approx(6 - GRAVITA / 2).epsilon(0.05));
}

TEST_CASE("i raggi trovano la superficie più vicina") {
  Maglia m;
  m.scatola({50, 0, 50}, 10, 5, 10, Mat::muro, Mat::tetto);
  m.indicizza(100);
  Colpo c;
  REQUIRE(m.raggio({50, 20, 50}, {0, -1, 0}, 30, c));
  CHECK(c.t == doctest::Approx(15));
  CHECK(c.mat == Mat::tetto);
  REQUIRE(m.raggio({20, 2, 50}, {1, 0, 0}, 40, c));
  CHECK(c.t == doctest::Approx(20));
  CHECK(c.n.x == doctest::Approx(-1));
  CHECK_FALSE(m.raggio({20, 9, 50}, {1, 0, 0}, 40, c));
}

TEST_CASE("tutte le piste originali si chiudono" VUOLE_IL_1990) {
  const auto f = Pista::elenco(STUNTS_PISTE);
  REQUIRE(f.size() == 41);
  std::vector<std::string> aperte(f.size());
  in_parallelo(f.size(), [&](size_t i) {
    const Percorso v = Percorso::traccia(Pista::leggi(f[i]));
    if (!v.chiuso) aperte[i] = f[i] + ": " + v.difetto;
  });
  for (const auto& a : aperte) CHECK(a == "");
}

struct Giro { Fase fase; double tempo; int rimesse; unsigned long long impronta; };
static Giro giro(const std::string& pista, const std::string& id) {
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, pista));
  const Percorso v = Percorso::traccia(p);
  Pilota pil(v, una(id));
  Gara g(p, v, una(id));
  while (g.fase != Fase::arrivo && g.tempo < 400) {
    g.passo(pil.guida(g.auto_, g.indice));
    if (g.fase == Fase::incidente) { g.rimetti(); pil.ripresa(); }
  }
  return {g.fase, g.tempo, g.rimesse, g.impronta()};
}

TEST_CASE("il pilota automatico completa le piste senza rimesse, sempre allo stesso modo" VUOLE_IL_1990) {
  // vite in DEFAULT, salti in EXERCISE, giro della morte in CTRACK11, ghiaccio in CTRACK02
  const std::vector<std::pair<std::string, std::string>> prove{{"DEFAULT", "COUN"}, {"DEFAULT", "COUN"}, {"EXERCISE", "COUN"}, {"CTRACK11", "COUN"},
                                                               {"CTRACK02", "COUN"}, {"DEFAULT", "LANC"}, {"DEFAULT", "LM02"}, {"EXERCISE", "AUDI"}};
  std::vector<Giro> r(prove.size());
  in_parallelo(prove.size(), [&](size_t i) { r[i] = giro(prove[i].first, prove[i].second); });
  for (size_t i = 0; i < prove.size(); ++i) {
    CAPTURE(prove[i].first); CAPTURE(prove[i].second);
    CHECK(r[i].fase == Fase::arrivo);
    CHECK(r[i].rimesse == 0);
  }
  CHECK(r[0].impronta == r[1].impronta);
  CHECK(r[0].tempo == r[1].tempo);
}
