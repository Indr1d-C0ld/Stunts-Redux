// L'auto che si muove a pezzi: molle, ruote con un peso loro, sterzo, telaio che si torce, fondo ruvido, pannelli appesi.
#include "doctest.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>

#include "nucleo/misure.hpp"
#include "nucleo/rilievo.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
Scheda auto_di(const char* n) { return leggi_scheda(std::string(STUNTS_DATI) + "/auto/" + n + ".toml"); }
const Maglia& piano() { static const Maglia m = piazzale(); return m; }
Veicolo ferma(const Scheda& s) {
  Veicolo v(s);
  v.posa({30000, 0, 20000}, Quat{});
  for (int i = 0; i < 960; ++i) v.passo({0, 0, 0, true, 0}, piano());
  return v;
}
double muso(const Veicolo& v) { return std::asin(limita(v.avanti().y, -1, 1)) * 180 / PI; }
constexpr const char* TUTTE[] = {"ANSX", "AUDI", "COUN", "FGTO", "JAGU", "LANC", "LM02", "P962", "PC04", "PMIN", "VETT"};
}  // namespace

TEST_CASE("telaio: da ferma ogni ruota porta il suo peso e la molla sta al riposo") {
  for (const char* n : TUTTE) {
    INFO(std::string(n));
    const Veicolo v = ferma(auto_di(n));
    double tutto = 0;
    for (int i = 0; i < 4; ++i) {
      const Ruota& r = v.ruote[static_cast<size_t>(i)];
      tutto += r.carico;
      CHECK(r.carico == doctest::Approx(v.carico_fermo(i)).epsilon(0.06));
      CHECK(r.corsa == doctest::Approx(v.riposo(i)).epsilon(0.12));
      CHECK(r.schiaccia > 0.004);
      CHECK(r.schiaccia < 0.05);
    }
    CHECK(tutto == doctest::Approx(v.massa() * GRAVITA).epsilon(0.03));
    CHECK(norma(v.vel) < 0.02);
  }
}

TEST_CASE("telaio: una caduta non restituisce mai più di quello che ha preso, e l'auto si ferma") {
  for (const char* n : {"AUDI", "COUN", "LM02", "PMIN"})
    for (const double alta : {0.3, 1.0, 2.5}) {
      INFO(std::string(n)); CAPTURE(alta);
      Veicolo v = ferma(auto_di(n));
      const double y0 = v.pos.y;
      v.pos.y += alta;
      double su = 0;
      bool toccato = false;
      for (int i = 0; i < 480 * 5; ++i) {
        v.passo({}, piano());
        toccato = toccato || v.appoggi() >= 2;
        if (toccato && v.vel.y > 0) su = std::max(su, v.pos.y - y0);
      }
      CHECK(toccato);
      CHECK(su < 0.02 + alta * 0.35);
      CHECK(std::fabs(v.vel.y) < 0.03);
      CHECK(v.pos.y == doctest::Approx(y0).epsilon(0.05));
      CHECK(v.appoggi() == 4);
    }
}

TEST_CASE("telaio: la scocca risponde ai comandi sulle sue molle") {
  for (const char* n : TUTTE) {
    INFO(std::string(n));
    const Scheda s = auto_di(n);
    Veicolo v = ferma(s);
    v.aiuti = {};
    v.lancia(25);
    for (int i = 0; i < 480; ++i) v.passo({0.3, 0, 0, false, 0}, piano());
    Veicolo curva = v, frena = v;
    for (int i = 0; i < 480; ++i) { curva.passo({0.3, 0, 0.35, false, 0}, piano()); if (i < 240) frena.passo({0, 0.6, 0, false, 0}, piano()); }
    CHECK(curva.g_auto().x > 0.2);                                         // gira a destra
    CHECK(curva.ruote[0].corsa > curva.ruote[1].corsa + 0.002);            // e si corica a sinistra
    CHECK(curva.ruote[0].carico > curva.ruote[1].carico * 1.2);
    CHECK(std::fabs(curva.torsione) > 1e-6);
    CHECK(std::fabs(curva.fatica()) > 0.8);                                // le gomme tirano le mani
    // appoggiandosi, la ruota esterna recupera campanatura rispetto alla scocca
    const double prima = -v.ruote[0].inclina, dopo = -curva.ruote[0].inclina;
    if (s.geo.recupero[0] > 0.1) CHECK(std::fabs(prima - dopo) > 1e-4);
    CHECK(frena.ruote[0].corsa > frena.riposo(0));                         // in frenata si abbassa davanti
    CHECK(frena.ruote[0].corsa - frena.riposo(0) > frena.ruote[2].corsa - frena.riposo(2));
    CHECK(muso(frena) < muso(v) + 0.05);
  }
}

TEST_CASE("telaio: ogni auto ha il suo carattere") {
  const Telaio lm = misura_telaio(auto_di("LM02")), pm = misura_telaio(auto_di("PMIN")), la = misura_telaio(auto_di("LANC")), vt = misura_telaio(auto_di("VETT"));
  CHECK(lm.rollio > pm.rollio * 2.5);                                      // la fuoristrada si corica, la monoposto no
  CHECK(la.rollio > vt.rollio * 1.3);
  for (const Telaio* t : {&lm, &pm, &la, &vt}) {
    CHECK(t->sottosterzo > 0);
    CHECK(t->salto_ruota[0] > 8);
    CHECK(t->salto_ruota[0] < 20);
    CHECK(t->ballo[1] > t->ballo[0] * 1.5);                                // la terra fa ballare le ruote, l'erba di più
    CHECK(t->ballo[2] > t->ballo[1]);
    CHECK(t->scossa[2] > t->scossa[0]);
    CHECK(t->assesta < 2.5);
  }
}

TEST_CASE("telaio: lo sterzo insegue le mani, non le precede") {
  Veicolo v = ferma(auto_di("ANSX"));
  v.lancia(20);
  for (int i = 0; i < 240; ++i) v.passo({0.2, 0, 0, false, 0}, piano());
  for (int i = 0; i < 5; ++i) v.passo({0.2, 0, 0.3, false, 0}, piano());
  const double subito = v.cremagliera;
  for (int i = 0; i < 240; ++i) v.passo({0.2, 0, 0.3, false, 0}, piano());
  CHECK(subito > 0);
  CHECK(subito < v.cremagliera * 0.6);
  CHECK(v.ruote[0].punta != doctest::Approx(v.ruote[1].punta).epsilon(1e-6));        // convergenza e corsa: le due ruote non guardano nello stesso punto
}

TEST_CASE("telaio: in volo i pedali muovono il muso") {
  const auto vola = [&](double gas, double freno) {
    Veicolo v = ferma(auto_di("COUN"));
    v.lancia(25);
    v.pos.y += 40;
    for (int i = 0; i < 720; ++i) v.passo({gas, freno, 0, false, 0}, piano());
    return muso(v);
  };
  const double niente = vola(0, 0), gas = vola(1, 0), freno = vola(0, 1);
  CHECK(gas > niente + 0.3);
  CHECK(freno < niente - 0.5);
}

TEST_CASE("telaio: due corse uguali sono uguali fino all'ultimo bit") {
  const Scheda s = auto_di("AUDI");
  const auto corri = [&] {
    Veicolo v = ferma(s);
    v.lancia(22);
    const Maglia terra = piazzale(60000, Mat::terra);
    for (int i = 0; i < 1440; ++i) v.passo({0.5, i > 1000 ? 0.4 : 0, 0.3 * std::sin(i * 0.01), false, 0}, terra);
    Impronta h;
    v.impronta(h);
    return h;
  };
  const Impronta a = corri(), b = corri();
  CHECK(a.valore() == b.valore());
}

TEST_CASE("telaio: il rilievo del fondo è fisso, continuo e della misura giusta") {
  double somma = 0, due = 0, salto = 0;
  constexpr int N = 40000;
  double prima = rilievo({0, 0, 0});
  for (int i = 1; i <= N; ++i) {
    const Vec3 p{i * 0.02, 0, i * 0.013};
    const double r = rilievo(p);
    CHECK_FALSE(r != rilievo(p));
    somma += r; due += r * r;
    salto = std::max(salto, std::fabs(r - prima));
    prima = r;
  }
  CHECK(std::fabs(somma / N) < 0.35);
  CHECK(std::sqrt(due / N) == doctest::Approx(1).epsilon(0.35));
  CHECK(salto < 0.25);
  CHECK(ruvido(Fondo::asfalto) < ruvido(Fondo::terra));
  CHECK(ruvido(Fondo::terra) < ruvido(Fondo::erba));
}

TEST_CASE("telaio: una mod senza geometria prende quella della sua categoria, una sbagliata viene spiegata") {
  const fs::path d = fs::temp_directory_path() / ("stunts_telaio_" + std::to_string(std::random_device{}()));
  fs::create_directories(d);
  std::ifstream f(std::string(STUNTS_DATI) + "/auto/LANC.toml", std::ios::binary);
  const std::string intero{std::istreambuf_iterator<char>(f), {}};
  const auto prova = [&](const std::string& t) { std::ofstream(d / "X.toml", std::ios::binary) << t; return leggi_scheda((d / "X.toml").string()); };
  const size_t a = intero.find("[geometria]"), b = intero.find("\n[", a + 1);
  REQUIRE(a != std::string::npos);
  REQUIRE(b != std::string::npos);
  const Scheda nuda = prova(intero.substr(0, a) + intero.substr(b + 1));
  CHECK(nuda.geo.gomma[0] > 1e5);
  CHECK(nuda.geo.non_sospesa[0] > 15);
  CHECK(nuda.geo.torsione > 1e5);
  CHECK(nuda.impronta() != auto_di("LANC").impronta());                    // altra fisica, altri primati
  const Veicolo v = ferma(nuda);
  CHECK(v.appoggi() == 4);
  const auto cambia = [&](const std::string& chiave, const std::string& nuovo) { const size_t i = intero.find("\n" + chiave, a); REQUIRE(i != std::string::npos); const size_t e = intero.find('\n', i + 1); return intero.substr(0, i + 1) + nuovo + intero.substr(e); };
  for (const auto& [k, q] : {std::pair<std::string, std::string>{"gomma", "gomma = [5, 200]"}, {"torsione", "torsione = -3"}, {"campanatura", "campanatura = [40, 0]"}}) {
    CAPTURE(k);
    try { prova(cambia(k, q)); FAIL("doveva essere rifiutata"); } catch (const std::runtime_error& e) { CHECK(std::string(e.what()).find(k) != std::string::npos); }
  }
  std::error_code e;
  fs::remove_all(d, e);
}

TEST_CASE("telaio: un cofano senza serratura si alza col vento, una portiera si apre in curva") {
  Danni d(auto_di("VETT"));
  Sportelli s;
  const auto corri = [&](Vec3 g, double v, double quanto) { double su = 0; for (int i = 0; i < quanto * 480; ++i) { s.passo(d, g, v, PASSO); su = std::max(su, s.tutti[0].angolo); } return su; };
  CHECK(corri({0, 1, 0}, 60, 1) == 0);                                     // sana: chiusa a qualunque velocità
  d.rompi(Pezzo::cofano, 0.4);
  d.rompi(Pezzo::porta_s, 0.4);
  CHECK(corri({0, 1, 0}, 5, 1) == 0);                                      // piano piano resta giù per il suo peso
  CHECK(s.tutti[0].libero);
  CHECK(corri({0, 1, 0}, 45, 1) > 0.1);                                    // il vento lo alza, e il gancio lo ferma
  CHECK(s.tutti[0].angolo <= 0.24 + 1e-9);
  corri({0.8, 1, 0}, 20, 0.6);
  CHECK(s.tutti[2].angolo > 0.1);                                          // girando a destra la portiera sinistra si apre
  CHECK(s.tutti[3].angolo == 0);
  corri({0, 1, 0}, 60, 3);
  CHECK(s.tutti[2].angolo < 0.12);                                         // e l'aria la richiude
  d.nuova();
  s.passo(d, {0, 1, 0}, 60, PASSO);
  CHECK(s.tutti[0].angolo == 0);
}
