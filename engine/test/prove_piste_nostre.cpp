// Le sedici piste che vengono col gioco, e il gioco di chi non ha i file del 1990.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <thread>

#include "doctest.h"

#include "gioco.hpp"
#include "nucleo/bozza.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/percorso.hpp"
#include "nucleo/pilota.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
const std::string NOSTRE = std::string(STUNTS_DATI) + "/piste";
std::string leggi(const std::string& f) { std::ifstream q(f, std::ios::binary); return {std::istreambuf_iterator<char>(q), {}}; }
struct Casa { fs::path p; explicit Casa(const char* n) : p(fs::temp_directory_path() / (std::string("stunts_nostre_") + n)) { fs::remove_all(p); fs::create_directories(p / "vuota"); } ~Casa() { std::error_code e; fs::remove_all(p, e); } };
}  // namespace

TEST_CASE("le nostre piste: sedici, chiuse, senza guai, e ognuna ha un nome e due parole") {
  Archivio a("", "", std::string(STUNTS_DATI) + "/stampi", NOSTRE);
  REQUIRE(a.voci().size() == 16);
  std::set<std::string> titoli; std::set<int> scenari;
  for (const auto& v : a.voci()) {
    CAPTURE(v.nome);
    CHECK(v.nostra); CHECK_FALSE(v.mia); CHECK_FALSE(v.note.empty()); CHECK(v.titolo != v.nome); CHECK(titoli.insert(v.titolo).second);
    const Bozza b = Archivio::apri(v.file);
    for (const auto& g : b.guai()) FAIL_CHECK(g.testo);
    const Pista p = Pista::leggi(v.file);
    CHECK(Percorso::traccia(p).chiuso); scenari.insert(p.scenario);
  }
  CHECK(scenari.size() == 5);
}

TEST_CASE("le nostre piste: ogni auto le finisce con ognuno dei sei, senza rimesse") {
  const TempiRivali t = TempiRivali::leggi(std::string(STUNTS_DATI) + "/tempi/rivali.txt");
  for (const auto& f : Pista::elenco(NOSTRE)) {
    const std::string n = fs::path(f).stem().string(); CAPTURE(n);
    REQUIRE(t.per_pista.contains(n));
    CHECK(t.per_pista.at(n).size() == 66);
    for (const auto& q : t.per_pista.at(n)) { CAPTURE(q.auto_); CAPTURE(q.pilota); CHECK(q.rimesse == 0); CHECK(q.tempo > 30); }
  }
}

TEST_CASE("senza i file del 1990 il gioco parte, si corre e i campionati nostri ci sono") {
  const Casa c("gioco");
  Gioco g(STUNTS_DATI, (c.p / "vuota").string(), (c.p / "primati.txt").string());
  CHECK(g.piste().size() == 16);
  std::set<std::string> piste; for (const auto& v : g.piste()) piste.insert(v.nome);
  int buoni = 0;
  for (const auto& k : g.campionati().tutti()) buoni += std::all_of(k.tappe.begin(), k.tappe.end(), [&](const Tappa& q) { return piste.contains(q.pista); });
  CHECK(buoni == 8); CHECK(piste.contains(g.campionati().tutti().front().tappe.front().pista));      // il primo dell'elenco si può correre
  g.parti("PRIMO_GIRO", "LANC", false);
  for (int i = 0; i < 40000 && g.dove() == Gioco::Dove::carico; ++i) { g.passo({}, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  REQUIRE(g.gara());
  Pilota p(g.gara()->via(), g.scheda(), 0.82);
  for (int i = 0; i < 300 * 60 && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; k.guida = p.guida(g.gara()->auto_, g.gara()->indice); g.passo(k, 1.0 / 60); }
  CHECK(g.gara()->fase == Fase::arrivo);
}

TEST_CASE("la traduzione inglese copre piste e campionati nostri") {
  const std::string en = "\n" + leggi(std::string(STUNTS_MOD) + "/english/testi/english.txt");
  const auto c_e = [&](const std::string& s) { CAPTURE(s); CHECK(en.find("\n" + s + " = ") != std::string::npos); };
  Archivio a("", "", std::string(STUNTS_DATI) + "/stampi", NOSTRE);
  for (const auto& v : a.voci()) { c_e(v.titolo); c_e(v.note); }
  for (const auto& k : leggi_campionati(Strati(STUNTS_DATI))) { c_e(k.titolo); c_e(k.motto); }
}
