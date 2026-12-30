// L'assetto: di serie non cambia un bit; ogni voce fa ciò che promette; i file si rileggono; i primati restano separati; la schermata.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_assetto.hpp"
#include "nucleo/assetto.hpp"
#include "nucleo/collaudo.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/misure.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_assetto_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
std::string leggi(const fs::path& f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
void scrivi(const fs::path& f, const std::string& s) { fs::create_directories(f.parent_path()); std::ofstream(f, std::ios::binary) << s; }
const std::vector<Scheda>& garage() { static const auto g = leggi_garage(Strati(STUNTS_DATI)); return g; }
const Scheda& auto_(const std::string& id) { return *std::find_if(garage().begin(), garage().end(), [&](const Scheda& s) { return s.id == id; }); }
ProvaAssetto prova(const Scheda& s) {
  ProvaAssetto p;
  auto a = std::async(std::launch::async, [&] { prova_assetto(s, p, 0); }), b = std::async(std::launch::async, [&] { prova_assetto(s, p, 1); });
  prova_assetto(s, p, 2); a.get(); b.get();
  return p;
}
const ProvaAssetto& serie(const std::string& id) { static std::map<std::string, ProvaAssetto> m; const auto i = m.find(id); return i != m.end() ? i->second : m[id] = prova(auto_(id)); }
Scheda con(const std::string& id, const std::map<std::string, double>& misure) { return regola(auto_(id), da_misure(auto_(id), misure)); }
}  // namespace

TEST_CASE("assetto: senza toccare niente l'auto è la stessa, bit per bit") {
  static const Maglia mondo = piazzale();
  for (const auto& s : garage()) {
    CAPTURE(s.id);
    const Scheda q = regola(s, {});
    CHECK(q.impronta() == s.impronta());
    Assetto a; a.metti("pressione_ant", 2); a.metti("pressione_ant", 0);
    CHECK(a.di_serie());
    Veicolo x(s), y(q);
    for (Veicolo* v : {&x, &y}) v->posa({30000, 0, 30000}, Quat{});
    for (int i = 0; i < 480 * 6; ++i) { const Comandi c{i < 1900 ? 1.0 : 0.0, i < 1900 ? 0.0 : 0.7, std::sin(i * 0.004) * 0.4, false, 0}; x.passo(c, mondo); y.passo(c, mondo); }
    CHECK(x.pos.x == y.pos.x); CHECK(x.pos.z == y.pos.z); CHECK(x.giri() == y.giri()); CHECK(x.bar(0) == y.bar(0));
    // e ogni voce, se si muove, dà davvero un'altra auto
    for (const auto& v : voci(s)) { CAPTURE(v.id); Assetto b; b.metti(v.id, v.a ? v.a : v.da); CHECK(regola(s, b).impronta() != s.impronta()); }
  }
}

TEST_CASE("assetto: ogni auto ha le sue voci, coi suoi campi e i suoi assetti pronti") {
  std::set<std::string> proprie, nomi;
  size_t quante = 0, pronti = 0;
  for (const auto& s : garage()) {
    CAPTURE(s.id);
    const auto v = voci(s);
    std::set<std::string> id;
    size_t sue = 0;
    for (const auto& q : v) {
      CAPTURE(q.id);
      CHECK(id.insert(q.id).second); CHECK(q.da <= 0); CHECK(q.a >= 0); CHECK(q.da < q.a); CHECK_FALSE(q.nome.empty()); CHECK_FALSE(q.piu.empty()); CHECK(voce_nota(q.id.substr(0, 7) == "marcia_" ? "marcia" : q.id) == (q.reparto != Reparto::sua));
      CHECK_FALSE(valore(s, q, q.da).empty()); CHECK(valore(s, q, q.da) != valore(s, q, q.a));
      if (!q.posizioni.empty()) { CHECK(q.da == 0); CHECK(static_cast<size_t>(q.a) + 1 == q.posizioni.size()); ++sue; proprie.insert(s.id + "/" + q.nome); CHECK_FALSE(effetti_di(s, q.id, q.a).empty()); CHECK(effetti_di(s, q.id, 0).empty()); }
    }
    CHECK(v.size() >= 18); CHECK(sue >= 2);        // nessuna è trascurata
    quante += sue;
    CHECK(s.officina.pronti.size() >= 3);
    for (const auto& p : s.officina.pronti) {
      CAPTURE(p.nome);
      std::vector<std::string> avvisi;
      const Assetto a = da_misure(s, {p.voci.begin(), p.voci.end()}, &avvisi);
      CHECK(avvisi.empty()); CHECK_FALSE(a.di_serie()); CHECK(p.nota.size() > 20); CHECK(nomi.insert(p.nome).second);
      CHECK(collauda(regola(s, a)).empty());
      ++pronti;
    }
  }
  CHECK(proprie.size() == quante); CHECK(pronti >= 33);
  // le differenze che contano
  const auto ha = [&](const char* a, const char* v) { return trova(voci(auto_(a)), v) != nullptr; };
  CHECK(ha("PMIN", "ala_ant")); CHECK(ha("P962", "marcia_1")); CHECK_FALSE(ha("COUN", "ala_ant")); CHECK_FALSE(ha("COUN", "marcia_1"));
  CHECK(ha("FGTO", "turbo")); CHECK_FALSE(ha("COUN", "turbo")); CHECK(ha("AUDI", "blocco_post")); CHECK(ha("PMIN", "incrocio")); CHECK_FALSE(ha("LANC", "incrocio"));
}

TEST_CASE("assetto: ogni voce muove ciò che dice, nel verso che dice") {
  using P = const ProvaAssetto&;
  struct Caso { const char* id; std::map<std::string, double> misure; const char* che; double (*q)(P); double almeno; };      // almeno: di quanto deve cambiare, col segno
  const auto rollio = [](P p) { return p.t.rollio; }; const auto coda = [](P p) { return (p.destra.coda + p.sinistra.coda) / 2; }; const auto massima = [](P p) { return p.m.velocita_massima; };
  const auto cento = [](P p) { return p.m.zero_cento; }; const auto cade = [](P p) { return p.tocca * 100; }; const auto freno = [](P p) { return p.freno; };
  const auto veloce = [](P p) { return p.veloce.g; }; const auto neve = [](P p) { return p.spunto_neve; }; const auto frenata = [](P p) { return p.m.frenata_100; }; const auto terra = [](P p) { return p.spunto_terra; };
  const std::vector<Caso> casi = {
      {"COUN", {{"barra", 40}}, "rollio", rollio, -0.15}, {"COUN", {{"barra", -40}}, "rollio", rollio, 0.2}, {"PMIN", {{"molle", 20}}, "rollio", rollio, -0.03},
      {"COUN", {{"barra_ant", 60}, {"barra_post", -40}}, "coda", coda, -0.15}, {"VETT", {{"barra_ant", -40}, {"barra_post", 40}}, "coda", coda, 0.15},
      {"COUN", {{"altezza", 20}}, "cade", cade, 6}, {"COUN", {{"altezza", -20}}, "cade", cade, -5}, {"LANC", {{"compressione", 40}}, "cade", cade, 3},
      {"PC04", {{"ripartizione", 5}}, "freno", freno, 4}, {"PC04", {{"ripartizione", -5}}, "freno", freno, -4},
      {"PMIN", {{"ala_ant", -3}, {"ala_post", -4}}, "massima", massima, 6}, {"PMIN", {{"ala_ant", 3}, {"ala_post", 4}}, "veloce", veloce, 0.03}, {"P962", {{"ala_post", -4}}, "massima", massima, 6},
      {"FGTO", {{"turbo", 0.1}}, "massima", massima, 2}, {"FGTO", {{"turbo", -0.1}}, "massima", massima, -2}, {"COUN", {{"alettone", 1}}, "massima", massima, -6}, {"COUN", {{"alettone", 1}}, "coda veloce", [](P p) { return p.veloce.coda; }, -0.1},
      {"VETT", {{"chiave", 1}}, "massima", massima, -30}, {"AUDI", {{"gomme_montate", 2}}, "neve", neve, -0.3}, {"JAGU", {{"finale", 10}}, "massima", massima, -10},
      {"PC04", {{"benzina", 40}}, "cento", cento, 0.05}, {"LM02", {{"pressione", -1}}, "terra", terra, -0.02}, {"LM02", {{"freni", -20}}, "frenata", frenata, 5}, {"P962", {{"barra_ant", -60}, {"barra_post", 200}, {"molle_post", 15}}, "traverso", [](P p) { return p.traverso; }, 0.3}, {"VETT", {{"barra_ant", 40}, {"barra_post", -40}}, "traverso", [](P p) { return p.traverso; }, -0.1},
  };
  for (const auto& c : casi) {
    std::vector<std::string> avvisi;
    const Assetto a = da_misure(auto_(c.id), c.misure, &avvisi);
    CAPTURE(c.id); CAPTURE(c.misure.begin()->first); CAPTURE(c.che); CAPTURE(avvisi.size());
    const double prima = c.q(serie(c.id)), dopo = c.q(prova(regola(auto_(c.id), a)));
    CAPTURE(prima); CAPTURE(dopo);
    CHECK((dopo - prima) * (c.almeno > 0 ? 1 : -1) >= std::fabs(c.almeno));
  }
  // il peso incrociato fa girare meglio da una parte e peggio dall'altra: è una regolazione da ovale
  const ProvaAssetto o = prova(con("PMIN", {{"incrocio", 2}}));
  CHECK(std::fabs(o.destra.g - o.sinistra.g) > std::fabs(serie("PMIN").destra.g - serie("PMIN").sinistra.g) + 0.003);
  // la benzina: più strada e più peso, dove sta il serbatoio
  const Scheda piena = con("COUN", {{"benzina", 40}});
  CHECK(autonomia(piena) > autonomia(auto_("COUN")) * 1.5); CHECK(piena.massa.totale > auto_("COUN").massa.totale + 25); CHECK(piena.massa.anteriore != auto_("COUN").massa.anteriore);
}

TEST_CASE("assetto: niente è gratis") {
  // per ogni auto, nessun assetto pronto è migliore della serie in tutto: qualcosa si perde sempre
  for (const auto& s : garage()) {
    const ProvaAssetto& a = serie(s.id);
    for (const auto& p : s.officina.pronti) {
      const Scheda q = regola(s, da_misure(s, {p.voci.begin(), p.voci.end()}));
      const ProvaAssetto b = prova(q);
      CAPTURE(s.id); CAPTURE(p.nome);
      const bool perde = b.m.zero_cento > a.m.zero_cento + 0.01 || b.m.velocita_massima < a.m.velocita_massima - 0.5 || b.m.frenata_100 > a.m.frenata_100 + 0.1 || b.destra.g < a.destra.g - 0.004 || b.veloce.g < a.veloce.g - 0.004 || b.terra.g < a.terra.g - 0.003 ||
                         b.spunto_terra > a.spunto_terra + 0.02 || b.spunto_neve > a.spunto_neve + 0.02 || b.t.rollio > a.t.rollio + 0.02 || b.tocca < a.tocca - 0.01 || autonomia(q) < autonomia(s) - 1 || b.t.assesta > a.t.assesta + 0.04 || b.traverso > a.traverso + 0.3;
      CHECK(perde);
      const bool vince = b.m.zero_cento < a.m.zero_cento - 0.01 || b.m.velocita_massima > a.m.velocita_massima + 0.5 || b.m.frenata_100 < a.m.frenata_100 - 0.1 || b.destra.g > a.destra.g + 0.004 || b.veloce.g > a.veloce.g + 0.004 || b.terra.g > a.terra.g + 0.003 ||
                         b.spunto_terra < a.spunto_terra - 0.02 || b.spunto_neve < a.spunto_neve - 0.02 || b.tocca > a.tocca + 0.02 || b.t.assesta < a.t.assesta - 0.04 || autonomia(q) > autonomia(s) + 1 || b.destra.coda < a.destra.coda - 0.2 || b.traverso < a.traverso - 0.3;
      CHECK((vince || q.fre.abs != s.fre.abs || q.mot.limitatore != s.mot.limitatore));
    }
  }
}

TEST_CASE("il capomeccanico: ogni consiglio cura il suo sintomo, su tutte le auto") {
  REQUIRE(consigli().size() == 10);
  std::vector<std::future<std::string>> f;
  for (const auto& s : garage()) {
    serie(s.id);
    f.push_back(std::async(std::launch::async, [&s] {
      const ProvaAssetto& a = serie(s.id);
      std::string male;
      for (const size_t i : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 8u, 9u}) {
        std::vector<std::string> fatto;
        ProvaAssetto b;
        const Scheda q = regola(s, ascolta(s, {}, consigli()[i], &fatto));
        for (int k = 0; k < 3; ++k) prova_assetto(q, b, k);
        const bool bene = i == 0   ? b.destra.coda > a.destra.coda + 0.01
                          : i == 1 ? b.destra.coda < a.destra.coda - 0.02
                          : i == 2 ? b.t.rollio < a.t.rollio - 0.05
                          : i == 3 ? b.t.assesta <= a.t.assesta
                          : i == 4 ? b.tocca > a.tocca + 0.04
                          : i == 5 ? b.spunto_terra < a.spunto_terra && b.spunto_neve < a.spunto_neve
                          : i == 6 ? b.freno > a.freno + 2
                          : i == 8 ? b.m.velocita_massima > a.m.velocita_massima + 0.3
                                   : b.m.zero_cento < a.m.zero_cento + 0.035;      // dove si pattina il motore non serve: lì non peggiora
        if (!bene || fatto.empty()) male += s.id + " " + consigli()[i].sintomo + "; ";
      }
      // al limite dei campi smette di toccare, e lo dice
      Assetto z;
      std::vector<std::string> fatto;
      for (int k = 0; k < 60; ++k) { fatto.clear(); z = ascolta(s, z, consigli()[2], &fatto); }
      if (!fatto.empty() || !(entro(s, z) == z)) male += s.id + " non si ferma; ";
      return male;
    }));
  }
  for (auto& q : f) CHECK(q.get() == "");
}

TEST_CASE("assetto: i file si rileggono uguali, e quelli strani non fanno danni") {
  std::mt19937 caso(7);
  for (const auto& s : garage()) {
    CAPTURE(s.id);
    const auto v = voci(s);
    for (int k = 0; k < 40; ++k) {
      Assetto a;
      for (const auto& q : v) if (caso() % 2) a.metti(q.id, q.da + static_cast<int>(caso() % static_cast<unsigned>(q.a - q.da + 1)));
      const auto r = leggi_assetto(scrivi_assetto(s, {"Uno \"strano\"\n", s.id, "nota\\con\tcose", a, {}}), s);
      CHECK(r.a == a); CHECK(r.avvisi.empty()); CHECK(r.nome.find('\n') == std::string::npos);
    }
  }
  const Scheda c = auto_("COUN");
  const auto errore = [&](const std::string& t) { try { leggi_assetto(t, c, "x.txt"); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(errore("auto = \"COUN\"\n[voci]\nbarra_ant = = 3\n").find("x.txt:3") != std::string::npos);
  CHECK(errore("ciao").size() > 0); CHECK(errore("").size() > 0); CHECK(errore(std::string(30000, '#')).size() > 0);
  CHECK(errore("auto = \"JAGU\"\n[voci]\n").find("JAGU") != std::string::npos);
  // fuori dai campi si riporta dentro, ciò che non esiste si salta, e lo si dice; numeri impossibili compresi
  const auto r = leggi_assetto("auto = \"COUN\"\nnome = \"x\"\n[voci]\nbarra_ant = 9999\nturbo = 1\nmarcia_1 = 3\npressione_ant = nan\nmolle_ant = inf\nalettone = 7\nbenzina = -1e300\naltezza_ant = \"alta\"\n", c);
  CHECK(r.a == entro(c, r.a)); CHECK(r.a.di("barra_ant") == trova(voci(c), "barra_ant")->a); CHECK(r.a.di("turbo") == 0); CHECK(r.a.di("alettone") <= 1); CHECK(r.a.di("pressione_ant") == 0); CHECK(r.avvisi.size() >= 6);
  CHECK(collauda(regola(c, r.a)).empty());
  Assetto z; z.metti("barra_ant", 100000); z.metti("inventata", 3); z.metti("alettone", -4);
  std::vector<std::string> avvisi;
  const Assetto e = entro(c, z, &avvisi);
  CHECK(e.di("inventata") == 0); CHECK(e.di("alettone") == 0); CHECK(avvisi.size() >= 2);
}

TEST_CASE("assetto: agli estremi di tutto le auto stanno in piedi") {
  std::vector<std::future<std::string>> f;
  for (const auto& s : garage())
    f.push_back(std::async(std::launch::async, [&s] {
      std::string male;
      std::mt19937 caso(static_cast<unsigned>(s.id[0]) * 31u + static_cast<unsigned>(s.id[1]));
      const auto v = voci(s);
      for (int k = 0; k < 10; ++k) {
        Assetto a;
        for (const auto& q : v) a.metti(q.id, k == 0 ? q.da : k == 1 ? q.a : caso() % 2 ? q.da : q.a);
        const Scheda q = regola(s, a);
        if (const auto m = collauda(q); !m.empty()) male += s.id + " " + std::to_string(k) + ": " + m + "; ";
      }
      return male;
    }));
  for (auto& q : f) CHECK(q.get() == "");
}

TEST_CASE("la scheda di un'auto: gli errori in [assetto] dicono la riga") {
  Casa c;
  const std::string base = leggi(std::string(STUNTS_DATI) + "/auto/COUN.toml");
  const size_t qui = base.find("[assetto]");
  REQUIRE(qui != std::string::npos);
  const std::string prima = base.substr(0, qui);
  const auto riga = std::to_string(1 + std::count(prima.begin(), prima.end(), '\n') + 1);
  const auto errore = [&](const std::string& t) { scrivi(c.p / "COUN.toml", prima + t); try { leggi_scheda((c.p / "COUN.toml").string()); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(errore("").empty());                       // senza [assetto] valgono i campi soliti del suo tipo
  CHECK(voci(leggi_scheda((c.p / "COUN.toml").string())).size() > 12);
  CHECK(errore("[assetto]\nbarra_ant = \"tanto\"\n").find(":" + riga) != std::string::npos);
  CHECK(errore("[assetto]\ninventata = [1, 2]\n").find(":" + riga) != std::string::npos);
  CHECK(errore("[assetto]\nbarra_ant = [10, 20]\n").find(":" + riga) != std::string::npos);      // la serie resterebbe fuori
  for (const char* q : {"[assetto]\nvelocità = [-1, 1]\n", "[assetto]\nbarra_ant = [-1, 1] è\n", "[assetto]\nbarra_ant = [-1, 1] 、\n"}) CHECK(errore(q).find(":" + riga) != std::string::npos);      // accenti fuori dalle virgolette
  CHECK(errore("[assetto]\nbarra_ant = false\n").empty());
  CHECK(trova(voci(leggi_scheda((c.p / "COUN.toml").string())), "barra_ant") == nullptr);
  CHECK_FALSE(errore("[assetto]\n[[assetto.scelta]]\nid = \"x\"\nnome = \"X\"\nnota = \"n\"\nposizioni = [\"sola\"]\n").empty());
  CHECK_FALSE(errore("[assetto]\n[[assetto.pronto]]\nnome = \"P\"\nnota = \"n\"\nvoci = { inventata = 3 }\n").empty());
}

TEST_CASE("primati: di serie, con assetto e con le mod non si mescolano") {
  Casa c;
  const std::string f = (c.p / "primati.txt").string();
  {
    Primati p(f);
    p.segna("DEFAULT", "COUN", 100); p.segna("DEFAULT", "JAGU*", 70); p.segna("DEFAULT", "COUN*", 90); p.segna("DEFAULT", "ZANZ~12345678", 60); p.segna("DEFAULT", "ZANZ~12345678*", 55);
    CHECK_FALSE(p.segna("DEFAULT", "COUN*", 95));
  }
  const Primati p(f);                              // riletti dal disco
  using C = Primati::Classe;
  CHECK(p.migliore("DEFAULT") == std::pair<std::string, double>{"COUN", 100}); CHECK(p.migliore("DEFAULT", C::assetto) == std::pair<std::string, double>{"JAGU", 70}); CHECK(p.migliore("DEFAULT", C::mod) == std::pair<std::string, double>{"ZANZ", 55});
  CHECK(p.di("DEFAULT", "COUN*") == doctest::Approx(90)); CHECK(p.migliore("ALTRA", C::assetto).second == 0);
}

namespace {
void aspetta(Gioco& g) {                           // a orologio, come in prove_rivedere: su una macchina molto carica un minuto non basta
  const auto da = std::chrono::steady_clock::now();
  const auto passati = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count(); };
  while (g.dove() == Gioco::Dove::carico && passati() < 240) { g.passo({}, 0.02); std::this_thread::sleep_for(std::chrono::milliseconds(3)); }
  if (passati() > 20) MESSAGE("attesa lunga: " << passati() << " s");
}
}  // namespace

TEST_CASE("l'assetto nel gioco: si monta, si corre, fa un primato suo e si ritrova" VUOLE_IL_1990) {
  Casa c;
  static grafica::Tela t;
  const std::string f = (c.p / "primati.txt").string();
  std::string appunti;
  Servizi s; s.copia = [&](const std::string& q) { appunti = q; }; s.incolla = [&] { return appunti; };
  Assetto montato;
  {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, f, nullptr, s, {STUNTS_MOD});
    const auto fai = [&](auto q) { Tasti k; q(k); g.passo(k, 0.05); g.disegna(t); };
    const auto batti = [&](const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); };
    const auto premi = [&](bool Tasti::*q, int n = 1) { for (int i = 0; i < n; ++i) fai([&](Tasti& k) { k.*q = true; }); };
    premi(&Tasti::conferma);
    REQUIRE(g.dove() == Gioco::Dove::garage);
    CHECK(g.chiave_mia() == g.scheda().id);
    batti("A");
    REQUIRE(g.dove() == Gioco::Dove::assetto);
    auto& a = *g.schermo_assetto();
    // tastiera: voce per voce, reparto per reparto
    CHECK(a.scelta()->id == "pressione_ant");
    premi(&Tasti::destra, 3); CHECK(a.ora().di("pressione_ant") == 3);
    fai([](Tasti& k) { k.sinistra = true; k.maiusc = true; }); CHECK(a.ora().di("pressione_ant") == -2);
    batti("Z"); CHECK(a.ora().di("pressione_ant") == 3);
    premi(&Tasti::giu); CHECK(a.scelta()->id == "pressione_post"); premi(&Tasti::su);
    batti("Tab"); CHECK(a.scelta()->id == "altezza_ant");
    premi(&Tasti::sinistra, 400); CHECK(a.ora().di("altezza_ant") == a.scelta()->da);        // al limite ci si ferma
    batti("R"); CHECK(a.ora().di("altezza_ant") == 0);
    batti("PageUp"); CHECK(a.scelta()->id == "pressione_ant");
    // i pronti, il capomeccanico, copia e incolla
    batti("P"); REQUIRE(a.foglio() == SchermoAssetto::Foglio::pronti); premi(&Tasti::conferma);
    CHECK(a.foglio() == SchermoAssetto::Foglio::voci); CHECK(a.ora() == da_misure(g.garage()[2], {g.garage()[2].officina.pronti[0].voci.begin(), g.garage()[2].officina.pronti[0].voci.end()}));
    batti("C"); REQUIRE(a.foglio() == SchermoAssetto::Foglio::consigli); premi(&Tasti::giu, 2); premi(&Tasti::conferma); CHECK_FALSE(a.avviso().empty());
    const Assetto prima = a.ora();
    fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("C"); }); CHECK(a.foglio() == SchermoAssetto::Foglio::voci); CHECK(appunti.find("[voci]") != std::string::npos);
    batti("Delete"); CHECK(a.ora().di_serie());
    fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("V"); }); CHECK(a.ora() == prima);
    const std::string buoni = appunti; appunti = "non è un assetto"; fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("V"); }); CHECK(a.ora() == prima); appunti = buoni;
    // le misure arrivano da sole, vere
    const auto fine = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (!(a.misura(true) && a.misura(false)) && std::chrono::steady_clock::now() < fine) { g.passo({}, 0.05); g.disegna(t); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
    REQUIRE(a.misura(false)); CHECK(a.misura(true)->m.zero_cento == doctest::Approx(serie("COUN").m.zero_cento)); CHECK(a.misura(false)->t.rollio != doctest::Approx(a.misura(true)->t.rollio).epsilon(0.001));
    // si salva con un nome
    batti("S"); REQUIRE(g.scrive()); fai([](Tasti& k) { k.testo = "Domenica"; }); premi(&Tasti::conferma);
    CHECK_FALSE(g.scrive()); CHECK(fs::exists(c.p / "assetti/COUN/DOMENICA.txt"));
    montato = a.ora();
    premi(&Tasti::indietro);
    CHECK(g.dove() == Gioco::Dove::garage); CHECK(g.chiave_mia() == "COUN*"); CHECK(g.assetti().nome(g.garage()[2]) == "Domenica"); CHECK(g.scheda().impronta() == regola(auto_("COUN"), montato).impronta());
    // un'altra auto è di serie; tornando si ritrova
    premi(&Tasti::destra); CHECK(g.scheda().impronta() == g.garage()[3].impronta()); CHECK(g.chiave_mia() == "FGTO"); premi(&Tasti::sinistra); CHECK(g.chiave_mia() == "COUN*");
    // in gara: io con l'assetto, lui di serie
    g.parti("EXERCISE", "COUN", false, "BR"); aspetta(g);
    REQUIRE(g.dove() == Gioco::Dove::gara);
    CHECK(g.gara()->auto_.scheda().impronta() == regola(auto_("COUN"), montato).impronta()); CHECK(g.duello()->lui.auto_.scheda().impronta() == auto_("COUN").impronta());
    // cambiandolo in pausa si riparte dal via; lasciandolo com'è no
    premi(&Tasti::pausa); premi(&Tasti::giu, 6); premi(&Tasti::conferma); REQUIRE(g.dove() == Gioco::Dove::assetto);
    premi(&Tasti::indietro); CHECK(g.dove() == Gioco::Dove::pausa);
    premi(&Tasti::conferma); REQUIRE(g.dove() == Gioco::Dove::assetto); premi(&Tasti::destra); premi(&Tasti::indietro); CHECK(g.dove() == Gioco::Dove::carico); aspetta(g);
    REQUIRE(g.dove() == Gioco::Dove::gara); CHECK(g.gara()->fase == Fase::semaforo); CHECK(g.duello() != nullptr);
    CHECK(g.assetti().nome(g.garage()[2]) == "Domenica, ritoccato");
    montato = g.assetti().su(g.garage()[2]).a;
    // la dimostrazione è di serie
    g.parti("EXERCISE", "COUN", true); aspetta(g);
    CHECK(g.gara()->auto_.scheda().impronta() == auto_("COUN").impronta());
    // e si arriva: il primato va nella sua classe, e com'era l'auto si conserva accanto
    g.parti("EXERCISE", "COUN", false); aspetta(g);
    const Pista pista = Pista::leggi(Pista::trova(STUNTS_PISTE, "EXERCISE"));
    const Percorso via = Percorso::traccia(pista);
    Pilota pil(via, g.scheda());
    for (int i = 0; i < 60 * 400 && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; k.guida = pil.guida(g.gara()->auto_, g.gara()->indice); if (g.gara()->fase == Fase::incidente) { k.conferma = true; pil.ripresa(); } g.passo(k, 1.0 / 60); }
    REQUIRE(g.gara()->fase == Fase::arrivo);
    g.passo({}, 1.0 / 60); g.disegna(t);
    CHECK(g.primati().di("EXERCISE", "COUN*") > 0); CHECK(g.primati().di("EXERCISE", "COUN") == 0);
    CHECK(fs::exists(c.p / "assetti/COUN/primati/EXERCISE.txt"));
  }
  {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, f, nullptr, s, {STUNTS_MOD});      // un'altra sera
    const Scheda& s2 = g.garage()[2];
    CHECK(g.assetti().su(s2).a == montato); CHECK(g.chiave_mia() == "COUN*");
    const auto e = g.assetti().elenco(s2);
    REQUIRE(e.size() == 5); CHECK(e[3].nome == "Domenica"); CHECK(e[4].di == Assetti::Di::primato); CHECK(e[4].a == montato); CHECK(e[4].nota.find(':') != std::string::npos);
    // si toglie, ma resta nel cestino
    const auto fai = [&](auto q) { Tasti k; q(k); g.passo(k, 0.05); g.disegna(t); };
    g.apri_assetto();
    fai([](Tasti& k) { k.battuti.push_back("P"); }); for (int i = 0; i < 3; ++i) fai([](Tasti& k) { k.giu = true; });
    fai([](Tasti& k) { k.battuti.push_back("Delete"); }); REQUIRE(g.schermo_assetto()->foglio() == SchermoAssetto::Foglio::domanda);
    fai([](Tasti& k) { k.su = true; }); fai([](Tasti& k) { k.conferma = true; });
    CHECK_FALSE(fs::exists(c.p / "assetti/COUN/DOMENICA.txt")); CHECK(fs::exists(c.p / "assetti/cestino/COUN_DOMENICA.txt")); CHECK(g.assetti().elenco(s2).size() == 4);
  }
  // un file rovinato non ferma il gioco: si riparte di serie
  scrivi(c.p / "assetti/COUN/in_uso.txt", "auto = \"COUN\"\n[voci\n");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, f, nullptr, s, {STUNTS_MOD});
  CHECK(g.chiave_mia() == "COUN");
}

TEST_CASE("la schermata dell'assetto: col mouse e col solo gamepad") {
  Casa c;
  static grafica::Tela t;
  comandi::Banco banco(std::string(STUNTS_DATI) + "/gamepad", "");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (c.p / "primati.txt").string(), &banco, {}, {STUNTS_MOD});
  const auto fai = [&](auto q) { Tasti k; q(k); g.passo(k, 0.05); g.disegna(t); };
  g.apri_assetto();
  auto& a = *g.schermo_assetto();
  // il mouse: si prende un cursore, si trascina, si lascia; una sola mossa da annullare
  const int da = a.scelta()->da, alto = a.scelta()->a;
  fai([](Tasti& k) { k.mouse.x = 206 + 158; k.mouse.y = 88; k.mouse.mosso = k.mouse.premuto = k.mouse.tenuto = true; }); CHECK(a.ora().di("pressione_ant") == alto);
  fai([](Tasti& k) { k.mouse.x = 206; k.mouse.y = 300; k.mouse.mosso = k.mouse.tenuto = true; }); CHECK(a.ora().di("pressione_ant") == da);
  fai([](Tasti& k) { k.mouse.x = 206; k.mouse.y = 300; k.mouse.mosso = k.mouse.lasciato = true; });
  fai([](Tasti& k) { k.mouse.x = 400; k.mouse.y = 300; k.mouse.mosso = true; }); CHECK(a.ora().di("pressione_ant") == da);
  fai([](Tasti& k) { k.battuti.push_back("Z"); }); CHECK(a.ora().di_serie());
  fai([](Tasti& k) { k.mouse.x = 100; k.mouse.y = 113; k.mouse.rotella = 1; }); CHECK(a.ora().di("pressione_post") == 1);
  fai([](Tasti& k) { k.mouse.x = 440; k.mouse.y = 54; k.mouse.mosso = k.mouse.premuto = k.mouse.tenuto = true; }); CHECK(a.scelta()->reparto == Reparto::sua);
  fai([](Tasti& k) { k.mouse.x = 440; k.mouse.y = 88; k.mouse.mosso = k.mouse.premuto = k.mouse.tenuto = true; }); CHECK(a.ora().di(a.scelta()->id) == 1);
  fai([](Tasti& k) { k.mouse.x = 40; k.mouse.y = 448; k.mouse.mosso = k.mouse.premuto = k.mouse.tenuto = true; }); CHECK(a.foglio() == SchermoAssetto::Foglio::pronti);
  fai([](Tasti& k) { k.mouse.x = 160; k.mouse.y = 62 + 40 + 26 + 8; k.mouse.mosso = k.mouse.premuto = true; }); CHECK(a.foglio() == SchermoAssetto::Foglio::voci); CHECK(a.ora().v.size() >= 3);
  // il gamepad da solo
  using comandi::Fonte;
  banco.in_uso = true;
  const auto pad = [&](Fonte q) { fai([&](Tasti& k) { k.pad[static_cast<size_t>(q)] = true; if (q == Fonte::sud) k.conferma = true; if (q == Fonte::est) k.indietro = true; }); };
  pad(Fonte::back); CHECK(a.ora().di_serie());
  pad(Fonte::rb); const auto r1 = a.scelta()->reparto; pad(Fonte::rb); CHECK(a.scelta()->reparto != r1); pad(Fonte::lb); CHECK(a.scelta()->reparto == r1);
  fai([](Tasti& k) { k.destra = true; }); CHECK_FALSE(a.ora().di_serie()); pad(Fonte::ovest); CHECK(a.ora().di_serie());
  pad(Fonte::rs); CHECK(a.foglio() == SchermoAssetto::Foglio::consigli); pad(Fonte::sud); CHECK_FALSE(a.ora().di_serie());
  pad(Fonte::start); REQUIRE(a.foglio() == SchermoAssetto::Foglio::scrivi); fai([](Tasti& k) { k.su = true; }); pad(Fonte::sud); CHECK(a.foglio() == SchermoAssetto::Foglio::voci);
  pad(Fonte::sud); CHECK(a.foglio() == SchermoAssetto::Foglio::azioni); pad(Fonte::est); CHECK(a.foglio() == SchermoAssetto::Foglio::voci);
  // tutte le auto, tutti i reparti, tutti i fogli: si disegnano, e niente cade
  pad(Fonte::est);
  const auto zitto = [&](auto q) { Tasti k; q(k); g.passo(k, 0.05); };
  for (size_t i = 0; i < g.garage().size(); ++i) {
    g.apri_assetto();
    for (int k = 0; k < 6; ++k) { for (int j = 0; j < 9; ++j) zitto([&](Tasti& q) { q.giu = true; q.destra = j % 2; }); pad(Fonte::rb); }
    pad(Fonte::nord); for (int j = 0; j < 5; ++j) zitto([](Tasti& q) { q.giu = true; }); pad(Fonte::est);
    pad(Fonte::rs); for (int j = 0; j < 11; ++j) zitto([](Tasti& q) { q.giu = true; }); pad(Fonte::est);
    pad(Fonte::est);
    if (g.dove() == Gioco::Dove::titolo) zitto([](Tasti& q) { q.conferma = true; });
    REQUIRE(g.dove() == Gioco::Dove::garage);
    fai([](Tasti& q) { q.destra = true; });
  }
}
