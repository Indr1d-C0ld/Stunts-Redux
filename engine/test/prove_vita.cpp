// Chi vive attorno alla pista: sta lontano dalla strada, nessuno si fa toccare, la corsa non se ne accorge, e in ogni scenario è gente diversa.
#include "doctest.h"
#include "originali.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "grafica/regia.hpp"
#include "nucleo/pilota.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;
using namespace grafica;
namespace fs = std::filesystem;
using Che = Meteo::Che;
using Ora = Meteo::Ora;

namespace {
const Strati& dati() { static const Strati d{std::string(STUNTS_DATI)}; return d; }
struct Prova {
  Pista p; Percorso v;
  explicit Prova(const char* nome) : p(Pista::leggi(Pista::trova(STUNTS_PISTE, nome))), v(Percorso::traccia(p)) {}
  Vita vita(Meteo m = {}) const { return Vita(p, v, Tavolozza::crea(p.scenario, "rosso", m), dati()); }
  Gara gara(Regole r = {}) const { return Gara(p, v, leggi_scheda(dati().file("auto/COUN.toml")), r); }
};
constexpr const char* PISTE[5] = {"TRY_IT", "DEFAULT", "CTRACK06", "WHAT_THE", "CTRACK07"};      // una per scenario
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_vita_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
}  // namespace

TEST_CASE("vita: i cinque elenchi si leggono e non si somigliano") {
  std::map<std::string, int> dove;
  std::set<std::string> vestiti;
  size_t quanti = 0;
  std::vector<bool> qualcuno(avvistabili().size(), false);
  for (int s = 0; s < 5; ++s) {
    const Abitanti a = Abitanti::leggi(dati().file(file_vita(s)));
    CHECK(a.gente.size() >= 9); CHECK(a.animali.size() >= 6); CHECK(a.mezzi.size() >= 3); CHECK(a.cielo.size() >= 3); CHECK_FALSE(a.barriere.empty());
    for (const auto& v : a.gente) { ++quanti; std::string k = std::to_string(static_cast<int>(v.cappello)) + "," + std::to_string(static_cast<int>(v.testa.r)) + "," + std::to_string(static_cast<int>(v.sopra)) + "," + std::to_string(static_cast<int>(v.busto.r)) + "," + std::to_string(static_cast<int>(v.sotto)) + "," + std::to_string(static_cast<int>(v.gambe.r)) + "," + std::to_string(static_cast<int>(v.porta)); vestiti.insert(k); }
    const auto v = abitano(dati(), s);
    for (size_t i = 0; i < v.size(); ++i) if (v[i]) qualcuno[i] = true;
    std::set<int> qui;
    for (const auto& b : a.animali) qui.insert(static_cast<int>(b.s));
    for (const int k : qui) ++dove[razza(static_cast<Specie>(k)).chiave];
  }
  CHECK(vestiti.size() >= quanti - 5);             // quasi nessuno si veste come in un altro scenario
  for (size_t i = 0; i < qualcuno.size(); ++i) CHECK_MESSAGE(qualcuno[i], avvistabili()[i].chiave);      // tutto ciò che sta nel taccuino si può incontrare davvero
  for (const auto& [k, n] : dove) CHECK_MESSAGE(n <= 2, k);
}

TEST_CASE("vita: un elenco sbagliato dice dove e perché") {
  Casa c;
  const auto guaio = [&](const std::string& t) { const std::string f = (c.p / "x.txt").string(); std::ofstream(f) << t; try { Abitanti::leggi(f); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  const std::string buona = "veste a sopra=giacca:rosso:8\n";
  CHECK(guaio(buona).empty());
  CHECK(guaio("folla 1\n").find("veste") != std::string::npos);
  CHECK(guaio(buona + "animale drago 1 1 2\n").find("x.txt:2: animale non conosciuto: drago") != std::string::npos);
  CHECK(guaio(buona + "veste b sopra=giacca:turchese:8\n").find("turchese") != std::string::npos);
  CHECK(guaio(buona + "folla molta\n").find("molta") != std::string::npos);
  CHECK(guaio(buona + "stormo mucca 1 1 2\n").find("non vola") != std::string::npos);
  CHECK_FALSE(guaio(buona + "animale mucca 1 5 2\n").empty());
  CHECK_FALSE(guaio(buona + "animale mucca 99999 1 2\n").empty());
  CHECK_FALSE(guaio(buona + "cielo ufo 1\n").empty());
  CHECK_FALSE(guaio(buona + "boh\n").empty());
}

TEST_CASE("vita: ognuno al suo posto, fuori dalla strada, e sempre lo stesso" VUOLE_IL_1990) {
  for (const char* nome : PISTE) {
    const Prova q(nome);
    const Vita a = q.vita(), b = q.vita();
    const auto c = a.conto(), d = b.conto();
    INFO(nome);
    CHECK(c.persone > 80); CHECK(c.commissari >= 5); CHECK(c.animali > 5); CHECK(c.mezzi >= 3); CHECK(c.velivoli >= 2); CHECK(c.gruppi >= 8);
    CHECK(a.dalla_strada() > 2.9);
    CHECK(c.persone == d.persone); CHECK(c.cose == d.cose); CHECK(c.animali == d.animali);
    const auto la = a.luoghi(), lb = b.luoghi();
    REQUIRE(la.size() == lb.size());
    for (size_t i = 0; i < la.size(); ++i) CHECK(norma(la[i] - lb[i]) == 0);
  }
}

TEST_CASE("vita: il tempo e l'ora cambiano chi c'è" VUOLE_IL_1990) {
  const Prova q("TRY_IT");
  const auto sole = q.vita().conto(), sabbia = q.vita({Che::sabbia, {}}).conto(), notte = q.vita({{}, Ora::notte}).conto();
  CHECK(sabbia.persone < sole.persone / 2);
  CHECK(sabbia.velivoli < sole.velivoli);
  CHECK(notte.persone < sole.persone); CHECK(notte.persone > 0);
  bool coyote = false, avvoltoio = false;
  for (const auto& [k, p] : q.vita({{}, Ora::notte}).creature()) { coyote |= k == "coyote"; avvoltoio |= k == "avvoltoio"; CHECK(k != "mongolfiera"); }
  CHECK(coyote); CHECK_FALSE(avvoltoio);
}

TEST_CASE("vita: un'auto lanciata sul pubblico non tocca nessuno" VUOLE_IL_1990) {
  for (const char* nome : {"DEFAULT", "CTRACK07", "WHAT_THE"}) {
    const Prova q(nome);
    Vita w = q.vita();
    const auto luoghi = w.luoghi();
    int abbattuti = 0, scansati = 0;
    for (size_t k = 0; k < luoghi.size(); k += std::max<size_t>(1, luoghi.size() / 7)) for (const double kmh : {15.0, 60.0, 130.0, 240.0}) {
      Gara g = q.gara();
      g.fase = Fase::corsa;
      const Vec3 c = luoghi[k];
      const auto& r = q.v.via[q.v.vicino(c)];
      Vec3 da = c + (r.c - c) * 1.5 + r.v * -30.0, verso = c - da;
      da.y = c.y + 0.6; verso.y = 0; verso = normale(verso);
      g.auto_.q = Quat::guarda(verso, {0, 1, 0}); g.auto_.vel = verso * (kmh / 3.6);
      w.salta(); (void)w.novita();
      const double lungo = 80, passi = lungo / (kmh / 3.6) * 60;
      double minimo = 1e9;
      for (int i = 0; i < passi; ++i) {            // dritta sul bersaglio, senza la fisica: il caso peggiore
        g.auto_.pos = da + verso * (kmh / 3.6 * i / 60.0);
        w.avanza(1.0 / 60, i / 60.0, g, nullptr);
        minimo = std::min(minimo, w.piu_vicino(g));
      }
      CHECK_MESSAGE(minimo > 0.3, (std::string(nome) + " gruppo " + std::to_string(k) + " a " + std::to_string(kmh) + ": " + std::to_string(minimo)));
      for (const auto& [che, n] : w.novita()) { abbattuti += che == "abbattuti"; scansati += che == "scansati"; }
    }
    CHECK(scansati > 20); CHECK(abbattuti > 5);
  }
}

TEST_CASE("vita: la corsa è la stessa con e senza nessuno attorno" VUOLE_IL_1990) {
  const Prova q("DEFAULT");
  const Caratteri f = Caratteri::carica(dati());
  const auto corri = [&](int quanto) {
    Gara g = q.gara();
    Pilota pil(q.v, g.auto_.scheda());
    std::unique_ptr<Regia> r;
    if (quanto >= 0) { r = std::make_unique<Regia>(q.p, q.v, g, dati(), f); r->vita().quanto = quanto; }
    for (int i = 0; i < 480 * 12; ++i) { const Comandi c = pil.guida(g.auto_, g.indice); g.passo(c); if (r && i % 8 == 7) r->avanza(8 * PASSO, c); }
    return g.impronta();
  };
  const auto sola = corri(-1);
  CHECK(corri(2) == sola); CHECK(corri(0) == sola);
}

TEST_CASE("vita: passando si raccolgono applausi e avvistamenti, e ognuno conta una volta" VUOLE_IL_1990) {
  const Prova q("CTRACK07");
  Gara g = q.gara();
  Pilota pil(q.v, g.auto_.scheda());
  const Scena s(q.p, q.v, Tavolozza::crea(q.p.scenario, "rosso", {}));
  Vita w = q.vita();
  std::map<std::string, int> n;
  Atmosfera a;
  std::vector<Istanza> is; std::vector<Ombra> om;
  size_t figure = 0;
  Ascolto forte;
  for (int i = 0; i < 480 * 60 && g.fase != Fase::arrivo; ++i) {
    g.passo(pil.guida(g.auto_, g.indice));
    if (g.fase == Fase::incidente) { g.rimetti(); pil.ripresa(); }
    if (i % 8 != 7) continue;
    w.avanza(8 * PASSO, g.cielo(), g, nullptr);
    Camera c; c.pos = g.auto_.pos + Vec3{0, 0.6, 0}; c.q = g.auto_.q;
    is.clear(); om.clear(); a.aloni.clear(); a.fari.clear();
    w.mostra(c, s, a, is, om);
    REQUIRE(a.figure);
    for (const auto& k : *a.figure) REQUIRE(k.f != nullptr);
    figure = std::max(figure, a.figure->size());
    const Ascolto o = w.ascolta(c.pos);
    forte.applauso = std::max(forte.applauso, o.applauso); forte.folla = std::max(forte.folla, o.folla);
    for (const auto& k : w.novita()) ++n[k.first];
  }
  CHECK(figure > 30); CHECK(n["applausi"] >= 5); CHECK(forte.applauso > 0.15f); CHECK(forte.folla > 0.15f);
  int specie = 0; std::map<std::string, int> quanti;
  for (const auto& [k, p] : w.creature()) ++quanti[k];
  for (const auto& [k, v] : n) if (k.rfind("avvistati/specie:", 0) == 0) { ++specie; CHECK_MESSAGE(v <= quanti[k.substr(17)], k); }
  CHECK_MESSAGE(specie >= 4, specie);
  MESSAGE("specie viste in un minuto: ", specie);
  w.quanto = 0; w.mostra({}, s, a, is, om);
  CHECK(a.figure == nullptr);
}

TEST_CASE("vita: i commissari espongono la bandiera giusta e corrono da chi si ferma" VUOLE_IL_1990) {
  const Prova q("DEFAULT");
  Vita w = q.vita();
  Gara g = q.gara();
  const auto conto = w.conto();
  REQUIRE(conto.commissari > 0);
  w.avanza(0.02, 0, g, nullptr);
  g.fase = Fase::incidente;
  double prima = 1e9, dopo = 1e9;
  for (int i = 0; i < 60 * 14; ++i) { w.avanza(1.0 / 60, i / 60.0, g, nullptr); if (i == 0) prima = w.piu_vicino(g); }
  dopo = w.piu_vicino(g);
  CHECK(dopo < prima); CHECK(dopo > 0.3);
  bool spavento = false;
  for (const auto& k : w.novita()) spavento |= k.first == "spaventi";
  CHECK(spavento);
}

TEST_CASE("vita: il pubblico e la natura si sentono, e dove non c'è nessuno il suono è quello di prima") {
  const Scheda s = leggi_scheda(dati().file("auto/COUN.toml"));
  const auto forza = [&](const Suoni& m) { Sintesi q(s); std::vector<float> b(96000); q.riempi(b.data(), 96000, m); double e = 0; float picco = 0; for (size_t i = 24000; i < b.size(); ++i) { REQUIRE(std::isfinite(b[i])); e += static_cast<double>(b[i]) * b[i]; picco = std::max(picco, std::fabs(b[i])); } CHECK(picco <= 1); return std::sqrt(e / 72000); };
  Suoni zitto; zitto.acceso = false; zitto.dentro = false;
  const double nulla = forza(zitto);
  const std::pair<const char*, float Suoni::*> V[] = {{"folla", &Suoni::folla}, {"applauso", &Suoni::applauso}, {"spavento", &Suoni::spavento}, {"trombe", &Suoni::trombe}, {"campane", &Suoni::campane}, {"elica", &Suoni::elica}, {"uccelli", &Suoni::uccelli}, {"cicale", &Suoni::cicale}, {"grilli", &Suoni::grilli}, {"mare", &Suoni::mare}, {"citta", &Suoni::citta}, {"aria", &Suoni::aria}};
  for (const auto& [nome, campo] : V) {
    Suoni m = zitto; m.*campo = 1;
    const double f = forza(m);
    
    CHECK_MESSAGE((f > nulla + 0.002 && f < 0.25), nome, " ", f);
    m.dentro = true;
    CHECK_MESSAGE(forza(m) < f, nome);             // dai vetri chiusi si sente meno
  }
}

TEST_CASE("vita: quanta gente si sceglie dalla pausa, resta scritto, e una mod può cambiare gli abitanti" VUOLE_IL_1990) {
  Casa c;
  { std::ofstream(c.p / "opzioni.txt") << "vita 0\ndanni 1\n"; }
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (c.p / "primati.txt").string());
  g.parti("DEFAULT", "COUN", false);
  while (g.dove() == Gioco::Dove::carico) { Tasti k; g.passo(k, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(3)); }
  REQUIRE(g.dove() == Gioco::Dove::gara);
  g.cambia_vita(1);
  { std::ifstream f(c.p / "opzioni.txt"); std::string k; int v = -1; f >> k >> v; CHECK(k == "vita"); CHECK(v == 1); }

  fs::create_directories(c.p / "mod/circo/vita");
  std::ofstream(c.p / "mod/circo/mod.toml") << "[mod]\nid = \"circo\"\nnome = \"Circo\"\nautore = \"prova\"\nversione = \"1.0\"\nlicenza = \"CC0\"\ndescrizione = \"serve alle prove\"\nformato = 1\n";
  const auto controlla = [&](const char* testo) { std::ofstream(c.p / "mod/circo/vita/citta.txt") << testo; Mod m; m.cartella = (c.p / "mod/circo").string(); m.carta.id = "circo"; Catalogo::controlla(m, dati()); return m; };
  const Mod buona = controlla("veste clown cappello=foulard:rosso:9 sopra=maglietta:arancio:12:fiori:blu:8\nanimale cavallo 5 2 4\ncielo mongolfiera 6\n");
  CHECK_MESSAGE(buona.errori.empty(), (buona.errori.empty() ? "" : buona.errori[0])); CHECK(buona.quante("vita") == 1);
  const Mod rotta = controlla("veste clown cappello=naso:rosso:9\n");
  REQUIRE_FALSE(rotta.errori.empty()); CHECK(rotta.errori[0].find("naso") != std::string::npos);
}
