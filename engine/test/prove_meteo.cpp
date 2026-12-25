// Il tempo e l'ora: sull'asciutto non cambia niente, sul bagnato cambia tutto e sempre allo stesso modo, e i primati non si mescolano.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <memory>
#include <thread>

#include "gioco.hpp"
#include "nucleo/cronista.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/replay.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;
using Che = Meteo::Che;
using Ora = Meteo::Ora;

namespace {
const std::vector<Scheda>& garage() { static const auto g = leggi_garage(Strati(STUNTS_DATI)); return g; }
const Scheda& auto_(const std::string& id) { return *std::find_if(garage().begin(), garage().end(), [&](const Scheda& s) { return s.id == id; }); }
struct Mondo {
  Pista pista; Percorso via;
  explicit Mondo(const std::string& nome) { for (const auto& f : Pista::elenco(STUNTS_PISTE)) if (f.find("/" + nome + ".") != std::string::npos) pista = Pista::leggi(f); via = Percorso::traccia(pista); }
};
const Mondo& mondo(const std::string& n) { static std::map<std::string, std::unique_ptr<Mondo>> m; auto& q = m[n]; if (!q) q = std::make_unique<Mondo>(n); return *q; }

struct Giro { double tempo = 0; int rimesse = 0; unsigned long long impronta = 0; Nastro nastro; Traccia mia, sua; Referto r; };
Giro corri(const std::string& pista, const std::string& a, const Meteo& m, double secondi = 420) {
  const Mondo& w = mondo(pista);
  Regole q; q.meteo = m;
  Gara g(w.pista, w.via, auto_(a), q);
  Campo c; c.sola = &g;
  Pilota p(w.via, g.auto_.scheda(), 0.82, m);
  Ripresa r(c);
  Cronista k;
  int fermo = 0;
  for (int i = 0; i < static_cast<int>(secondi / PASSO) && g.fase != Fase::arrivo; ++i) {
    if (g.fase == Fase::incidente ? ++fermo > 300 : p.si_arrende()) { r.rimetti(); k.rimessa(); p.ripresa(); fermo = 0; }
    const Comandi u = r.passo(p.guida(g.auto_, g.indice));
    k.passo(c, u);
  }
  return {g.fase == Fase::arrivo ? g.tempo_finale : 0, g.rimesse, r.impronta(), r.nastro(), r.mia(), r.sua(), k.referto(c)};
}
std::string casa(const char* n) { const auto d = std::filesystem::temp_directory_path() / (std::string("stunts_meteo_") + n); std::filesystem::remove_all(d); std::filesystem::create_directories(d); return d.string(); }
}  // namespace

TEST_CASE("meteo: sull'asciutto, a qualunque ora, la corsa è quella di sempre" VUOLE_IL_1990) {
  const auto a = corri("DEFAULT", "COUN", {});
  REQUIRE(a.tempo > 0);
  for (const Meteo m : {Meteo{Che::sereno, Ora::notte}, Meteo{Che::nebbia, Ora::alba}, Meteo{Che::nuvoloso, Ora::tramonto}}) {
    const auto b = corri("DEFAULT", "COUN", m);
    CHECK(b.impronta == a.impronta); CHECK(b.tempo == a.tempo);
  }
  CHECK(a.r.num("bagnato") == 0); CHECK(a.r.num("pozze") == 0);
}

TEST_CASE("meteo: lo stesso tempo rifà la stessa corsa, e un altro ne fa un'altra" VUOLE_IL_1990) {
  const auto secco = corri("DEFAULT", "COUN", {}), a = corri("DEFAULT", "COUN", {Che::pioggia, {}}), b = corri("DEFAULT", "COUN", {Che::pioggia, Ora::notte}), n = corri("DEFAULT", "COUN", {Che::neve, {}});
  CHECK(a.impronta == b.impronta);
  CHECK(a.impronta != secco.impronta);
  REQUIRE(a.tempo > 0); REQUIRE(n.tempo > 0);
  CHECK(a.tempo > secco.tempo + 5); CHECK(n.tempo > a.tempo);
  CHECK(a.r.testo("cielo") == "pioggia"); CHECK(b.r.testo("luce") == "notte");
  CHECK(a.r.num("bagnato") > 1500); CHECK(a.r.num("pozze") > 0); CHECK(b.r.num("al_buio") > 4000); CHECK(a.r.num("al_buio") == 0);
  const auto c = contatori(a.r);
  CHECK(valore(c, "arrivi/cielo:pioggia") == 1); CHECK(valore(c, "km_bagnato") > 1.5); CHECK(valore(contatori(b.r), "arrivi/ora:notte") == 1);
}

TEST_CASE("meteo: il replay ricorda il tempo, e sull'asciutto resta leggibile dai giochi di prima" VUOLE_IL_1990) {
  const auto a = corri("DEFAULT", "LANC", {Che::temporale, Ora::notte}, 40);
  Replay r;
  r.carta.pista = "DEFAULT"; r.carta.auto_ = r.carta.chiave_auto = "LANC"; r.carta.meteo = {Che::temporale, Ora::notte}; r.carta.impronta = a.impronta; r.nastro = a.nastro; r.mia = a.mia;
  const Replay q = Replay::leggi(r.file());
  CHECK(q.carta.meteo == r.carta.meteo); CHECK(q.carta.chiave_primato() == "DEFAULT%temporale");
  const Mondo& w = mondo(q.carta.pista);
  Regole g; g.meteo = q.carta.meteo;
  Gara dopo(w.pista, w.via, auto_("LANC"), g);
  Ripresa rip(Campo{&dopo, nullptr});
  CHECK(rip.ripercorri(q.nastro, q.mia, q.sua, q.carta.impronta, 0, [](double) { return true; }));
  const auto riga = [](const Replay& x) { return x.carta.testo(); };
  CHECK(riga(r).find("formato 2") != std::string::npos);
  r.carta.meteo = {Che::nebbia, Ora::notte};
  CHECK(riga(r).find("formato 1") != std::string::npos);
  CHECK(r.carta.chiave_primato() == "DEFAULT");
}

TEST_CASE("meteo: più acqua e più velocità, meno presa; le gomme da pioggia galleggiano più tardi") {
  const Scheda s = auto_("P962");
  const Scheda b = monta(s, {Che::temporale, {}});
  CHECK(b.gom.drena > s.gom.drena); CHECK(monta(s, {}).impronta() == s.impronta());
  double prima = 2;
  for (const double mm : {0.0, 0.2, 0.8, 1.6, 3.0}) { const double p = presa_bagnata(Fondo::asfalto, s, mm, 40, s.gom.bar[1]); CHECK(p <= prima); CHECK(p > 0); prima = p; }
  const auto via = [&](const Scheda& q) { for (double v = 5; v < 110; v += 0.5) { double g = 0; presa_bagnata(Fondo::asfalto, q, 2.5, v, q.gom.bar[1], &g); if (g > 0.3) return v; } return 999.0; };
  CHECK(via(b) > via(s) + 3);
  for (const auto& q : garage()) { const double a = presa_bagnata(Fondo::asfalto, q, 0.8, 25, q.gom.bar[1]); CHECK_MESSAGE((a > 0.2 && a < 0.95), q.id); }
  // chi ha scelto le gomme da sé se le tiene
  for (const auto& c : s.officina.scelte) for (size_t i = 1; i < c.effetti.size(); ++i) for (const auto& [che, x] : c.effetti[i]) if (che == "da_pioggia") { Assetto a; (void)x; Scheda q = s; q.reg.montate.emplace_back(c.id, 0); CHECK(monta(q, {Che::pioggia, {}}).impronta() == q.impronta()); }
}

TEST_CASE("meteo: le chiavi vanno e tornano, e dove non può nevicare non nevica") {
  for (int i = 0; i < Meteo::QUANTI; ++i) { Che c{}; CHECK(leggi(chiave(static_cast<Che>(i)), c)); CHECK(static_cast<int>(c) == i); }
  for (int i = 0; i < Meteo::ORE; ++i) { Ora o{}; CHECK(leggi(chiave(static_cast<Ora>(i)), o)); CHECK(static_cast<int>(o) == i); }
  Che c{}; CHECK_FALSE(leggi("grandine", c));
  CHECK_FALSE(Meteo{Che::neve, {}}.possibile(1)); CHECK(Meteo{Che::neve, {}}.possibile(2)); CHECK(Meteo{Che::sabbia, {}}.possibile(0));
  for (int sc = 0; sc < 5; ++sc) CHECK(Meteo{}.possibile(sc));
  CHECK(con_meteo("DEFAULT", {Che::nebbia, Ora::notte}) == "DEFAULT"); CHECK(con_meteo("", {Che::pioggia, {}}).empty());
}

TEST_CASE("meteo: nel gioco si sceglie, si ricorda, e i primati stanno a parte" VUOLE_IL_1990) {
  const std::string d = casa("gioco");
  const auto nuovo = [&] { return std::make_unique<Gioco>(STUNTS_DATI, STUNTS_PISTE, d + "/primati.txt"); };
  const auto attendi = [](Gioco& g) { for (int i = 0; i < 60000 && g.dove() == Gioco::Dove::carico; ++i) { g.passo({}, 0.02); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } };
  {
    auto g = nuovo();
    g->cielo({Che::pioggia, Ora::notte});
    g->parti("DEFAULT", "COUN", false);
    attendi(*g);
    REQUIRE(g->dove() == Gioco::Dove::gara);
    CHECK(g->seguita()->meteo() == Meteo{Che::pioggia, Ora::notte});
    CHECK(g->chiave_qui() == "DEFAULT%pioggia");
    grafica::Tela t;
    for (int i = 0; i < 40; ++i) g->passo({}, 0.05);
    g->disegna(t);
    // dalla pausa: un altro cielo vuol dire un'altra partenza
    Tasti p; p.pausa = true; g->passo(p, 0.02);
    REQUIRE(g->dove() == Gioco::Dove::pausa);
    g->apri_cielo();
    REQUIRE(g->dove() == Gioco::Dove::cielo);
    Tasti giu; giu.giu = true; g->passo(giu, 0.02);
    g->disegna(t);
    Tasti si; si.conferma = true; g->passo(si, 0.02);
    attendi(*g);
    REQUIRE(g->dove() == Gioco::Dove::gara);
    CHECK(g->seguita()->meteo() == Meteo{Che::temporale, Ora::notte});
  }
  auto g = nuovo();
  CHECK(g->cielo() == Meteo{Che::temporale, Ora::notte});
  g->cielo({Che::neve, {}});                        // ai tropici no: si corre col sereno
  g->parti("DEFAULT", "COUN", false); attendi(*g);
  CHECK(g->seguita()->meteo().asciutto());
}

TEST_CASE("meteo: la pioggia e il tuono si sentono, e a cielo sereno il suono è quello di prima") {
  const Scheda s = auto_("COUN");
  const auto forza = [&](const Suoni& m, bool scatto) { Sintesi q(s); std::vector<float> b(24000); q.riempi(b.data(), 24000, m); Suoni n = m; if (scatto) n.tuono = 1; std::fill(b.begin(), b.end(), 0.0f); q.riempi(b.data(), 24000, n); double e = 0; float picco = 0; for (const float x : b) { e += static_cast<double>(x) * x; picco = std::max(picco, std::fabs(x)); } CHECK(picco <= 1); return std::sqrt(e / 24000); };
  Suoni zitto; zitto.acceso = false;
  Suoni piove = zitto; piove.pioggia = 1;
  Suoni acqua = zitto; acqua.schizzi = 1;
  const double a = forza(zitto, false), b = forza(piove, false), c = forza(zitto, true), e = forza(acqua, false);
  CHECK(a < 0.002);
  CHECK_MESSAGE((b > 0.01 && b < 0.35), b); CHECK_MESSAGE((c > 0.03 && c < 0.5), c); CHECK_MESSAGE((e > 0.01 && e < 0.35), e);
}
