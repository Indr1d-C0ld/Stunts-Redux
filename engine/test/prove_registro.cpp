// Obiettivi, registro e statistiche: i dati sono sani, i conti tornano, niente si perde e niente si conta due volte.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_annunci.hpp"
#include "gioco_mod.hpp"
#include "gioco_registro.hpp"
#include "gioco_schermo_registro.hpp"
#include "nucleo/pilota.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_reg_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
  std::string casa() const { return p.string() + "/"; }
};
Referto corsa(const std::string& pista, const std::string& auto_, double tempo, std::map<std::string, double> altro = {}) {
  Referto r;
  r.t = {{"pista", pista}, {"titolo", pista}, {"auto", auto_}, {"nome", auto_}};
  r.n = std::move(altro);
  r.n["metri"] = 4000; r.n["guida"] = 120; r.n["percorso"] = tempo > 0 ? 100 : 40;
  if (tempo > 0) { r.n["arrivo"] = 1; r.n["tempo"] = tempo; }
  return r;
}
Telemetria finta() { Telemetria t; for (int i = 0; i < 50; ++i) { Telemetria::Punto p{}; p.metri = static_cast<float>(i) * 10; p.tempo = static_cast<float>(i) * 0.5f; p.kmh = 72; t.p.push_back(p); } return t; }
void vivi(Gioco& g, double s) { for (int i = 0; i < static_cast<int>(s * 60); ++i) { Tasti k; g.passo(k, 1.0 / 60); } }
void aspetta(Gioco& g) { while (g.dove() == Gioco::Dove::carico) { Tasti k; g.passo(k, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(3)); } }
}  // namespace

TEST_CASE("obiettivi: quelli del gioco sono sani, ognuno con la sua icona") {
  const Strati dati{std::string(STUNTS_DATI)};
  const Obiettivi ob(dati);
  grafica::Icone ic(dati);
  CHECK(ob.traguardi() > 400);
  std::set<std::string> id, nomi, disegni;
  for (const auto& o : ob.tutti()) {
    REQUIRE(ob.categoria(o.categoria));
    const auto& c = *ob.categoria(o.categoria);
    CHECK(grafica::Medaglia::forma_nota(c.forma)); CHECK(grafica::Medaglia::trama_nota(c.trama)); CHECK(grafica::Medaglia::rampa(c.smalto) >= 0);
    for (size_t i = 0; i < o.quanti(); ++i) {
      CHECK_MESSAGE(id.insert(o.id(i)).second, o.id(i));
      CHECK_MESSAGE(nomi.insert(o.nomi[i]).second, o.nomi[i]);
      CHECK_MESSAGE(ic.difetto(o.icone[i]).empty(), (o.id(i) + ": " + ic.difetto(o.icone[i])));
      CHECK_MESSAGE(disegni.insert(o.icone[i] + "|" + c.forma + c.smalto).second, o.id(i));
      CHECK(o.descrizione(i).find("{n}") == std::string::npos);
    }
  }
}

TEST_CASE("obiettivi: serie, imprese, condizioni e file sbagliati") {
  Casa c;
  const auto prova = [&](const std::string& s) { std::ofstream(c.p / "o.txt") << s; Obiettivi::prova((c.p / "o.txt").string()); };
  const std::string CAT = "categoria a | A | tondo | raggi | blu\n";
  CHECK_NOTHROW(prova(CAT + "impresa x\nse arrivo = 1 e auto = COUN|FGTO\nnome X\ndice Y\nicona ruota\n"));
  for (const char* s : {"impresa x\nse arrivo 1\nnome X\ndice Y\nicona ruota\n", "impresa x\nnome X\ndice Y\nicona ruota\n", "serie x\nconta km\ngradi 1 2 2 3\nnomi A|B|C|D\ndice {n}\nicone a|b|c|d\n", "serie x\nconta km\ngradi 1 2 3\nnomi A|B|C|D\ndice {n}\nicone a|b|c|d\n", "pippo\n", "impresa X!\n"}) CHECK_THROWS(prova(CAT + s));
  CHECK_THROWS(prova(""));
  Condizione q; q.campo = "auto"; q.op = "="; q.scritta = true; q.testi = {"COUN"};
  for (const char* a : {"COUN", "COUN*", "COUN~1234", "COUN~1234*"}) { const Referto r = corsa("P", a, 60); CHECK(q.vale(&r, {})); }
  const Referto altra = corsa("P", "FGTO", 60); CHECK_FALSE(q.vale(&altra, {})); CHECK_FALSE(q.vale(nullptr, {}));
}

TEST_CASE("registro: scrive, rilegge, rifà i conti da zero, e un file rovinato non porta via il resto") {
  Casa c;
  const Strati dati{std::string(STUNTS_DATI)};
  Contatori prima;
  size_t presi = 0;
  {
    Registro r(c.casa()); r.obiettivi(Obiettivi(dati));
    r.chiudi(corsa("DEFAULT", "COUN", 100, {{"primato", 1}, {"vmax", 205}}), finta());
    r.chiudi(corsa("DEFAULT", "COUN*", 0), finta());
    r.chiudi(corsa("ZETA", "FGTO", 90, {{"vinta", 1}, {"duello", 1}}), finta());
    CHECK(valore(r.contatori(), "corse") == 3); CHECK(valore(r.contatori(), "arrivi") == 2); CHECK(valore(r.contatori(), "arrivi/pista:*") == 2);
    CHECK(valore(r.contatori(), "km") == doctest::Approx(12)); CHECK(valore(r.contatori(), "max/vmax") == 205); CHECK(valore(r.contatori(), "max/serie_vinte") == 1);
    CHECK(r.preso("velocita#1")); CHECK_FALSE(r.nuovi().empty()); CHECK(r.nuovi().empty());
    CHECK(r.telemetria(r.corse()[0]).p.size() == 50); CHECK(r.migliore("DEFAULT", "COUN").p.size() == 50); CHECK(r.migliore("DEFAULT", "COUN*").p.empty());
    prima = r.contatori(); presi = r.presi();
    r.aspetta();
  }
  {
    Registro r(c.casa()); r.obiettivi(Obiettivi(dati)); r.controlla();
    CHECK(r.corse().size() == 3); CHECK(r.presi() == presi); CHECK(r.nuovi().empty());      // già presi: non si festeggiano due volte
    CHECK(r.contatori().size() == prima.size()); for (const auto& [k, v] : prima) CHECK_MESSAGE(valore(r.contatori(), k) == doctest::Approx(v), k);
    CHECK(r.telemetria(r.corse()[0]).p.size() == 50); CHECK(r.migliore("DEFAULT", "COUN").p.size() == 50);
  }
  fs::remove(c.p / "registro/contatori.txt");
  std::ofstream(c.p / "registro/corse.txt", std::ios::app) << "questa riga non vuol dire niente\n";
  {
    Registro r(c.casa()); r.obiettivi(Obiettivi(dati)); r.controlla();
    CHECK(r.corse().size() == 3); CHECK_FALSE(r.guaio().empty());
    for (const auto& [k, v] : prima) CHECK_MESSAGE(valore(r.contatori(), k) == doctest::Approx(v), k);
  }
}

TEST_CASE("registro: ciò che si guarda in corsa non si conta due volte") {
  Registro r(""); r.obiettivi(Obiettivi(Strati{std::string(STUNTS_DATI)}));
  Referto q = corsa("DEFAULT", "COUN", 0, {{"salti", 5}});
  for (int i = 0; i < 100; ++i) r.controlla(&q);
  CHECK(valore(r.contatori(), "salti") == 0);
  r.chiudi(q, {});
  CHECK(valore(r.contatori(), "salti") == 5); CHECK(valore(r.contatori(), "corse") == 1);
}

TEST_CASE("registro: le corse con un'auto di una mod hanno conti loro") {
  Registro r(""); r.obiettivi(Obiettivi(Strati{std::string(STUNTS_DATI)}));
  r.chiudi(corsa("DEFAULT", "COUN~abcd", 30, {{"primato", 1}, {"vmax", 900}, {"intatta", 1}, {"senza_aiuti", 1}, {"volo", 9}}), {});
  CHECK(valore(r.contatori(), "corse") == 0); CHECK(valore(r.contatori(), "corse_mod") == 1); CHECK(valore(r.contatori(), "km_mod/auto:COUN") == doctest::Approx(4));
  CHECK_FALSE(r.preso("velocita#1")); CHECK_FALSE(r.preso("airone")); CHECK_FALSE(r.preso("perfezione"));
}

TEST_CASE("mod: obiettivi e icone si controllano, si aggiungono e se ne vanno") {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.casa() + "primati.txt", nullptr, {}, {STUNTS_MOD});
  const size_t prima = g.registro().obiettivi().traguardi();
  const int i = g.catalogo().trova("zanzara"); REQUIRE(i >= 0);
  CHECK(g.catalogo().mod()[static_cast<size_t>(i)].errori.empty()); CHECK(g.catalogo().mod()[static_cast<size_t>(i)].quante("obiettivi") == 1);
  g.catalogo().accendi(static_cast<size_t>(i), true); g.ricarica();
  CHECK(g.registro().obiettivi().traguardi() == prima + 7);
  g.catalogo().accendi(static_cast<size_t>(i), false); g.ricarica();
  CHECK(g.registro().obiettivi().traguardi() == prima);
  // una che nomina un disegno inesistente resta fuori
  fs::create_directories(c.p / "mod/rotta/obiettivi");
  std::ofstream(c.p / "mod/rotta/mod.toml") << "[mod]\nid = \"rotta\"\nnome = \"Rotta\"\nautore = \"prova\"\nversione = \"1.0\"\nlicenza = \"CC0\"\ndescrizione = \"serve alle prove\"\nformato = 1\n";
  std::ofstream(c.p / "mod/rotta/obiettivi/o.txt") << "categoria r | R | tondo | raggi | blu\nimpresa x\nse arrivo = 1\nnome X\ndice Y\nicona unicorno\n";
  Mod m; m.cartella = (c.p / "mod/rotta").string(); m.carta.id = "rotta";
  Catalogo::controlla(m, Strati{std::string(STUNTS_DATI)});
  REQUIRE_FALSE(m.errori.empty()); CHECK(m.errori[0].find("unicorno") != std::string::npos);
}

TEST_CASE("fanfare: si sentono, non saturano, e più vale il metallo più durano") {
  size_t prima = 0;
  for (int g = 0; g < 4; ++g) {
    const auto s = squillo(g);
    float m = 0; for (const float v : s) { REQUIRE(std::isfinite(v)); m = std::max(m, std::fabs(v)); }
    CHECK(m > 0.4f); CHECK(m < 0.6f); CHECK(std::fabs(s.front()) < 0.01f); CHECK(std::fabs(s.back()) < 0.01f); CHECK(s.size() > prima); prima = s.size();
  }
}

TEST_CASE("una corsa vera entra nel registro una volta sola; prova, dimostrazione e replay no" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.casa() + "primati.txt", nullptr, {}, {});
  static grafica::Tela t;
  auto& r = g.registro();
  g.parti("CLEANER", "JAGU", true); aspetta(g); vivi(g, 25);      // la dimostrazione
  { Tasti k; k.indietro = true; g.passo(k, 1.0 / 60); }
  CHECK(r.corse().empty());
  g.parti("CLEANER", "JAGU", false); aspetta(g);
  Pilota p(g.gara()->via(), g.scheda(), 0.8);
  const auto guida = [&](double s) { for (int i = 0; i < static_cast<int>(s * 60) && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; k.guida = p.guida(g.gara()->auto_, g.gara()->indice); if (g.gara()->fase == Fase::incidente || p.si_arrende()) { k.conferma = k.rimetti = true; p.ripresa(); } g.passo(k, 1.0 / 60); } };
  guida(12);
  CHECK(r.corse().empty()); CHECK(r.preso("scatto#1")); CHECK_FALSE(g.annunci().vuoti());      // lo si sa subito, non al traguardo
  g.disegna(t);
  { Tasti k; k.pausa = true; g.passo(k, 1.0 / 60); }
  { Tasti k; k.giu = true; g.passo(k, 1.0 / 60); }
  { Tasti k; k.conferma = true; g.passo(k, 1.0 / 60); }      // si ricomincia: quella lasciata resta scritta
  REQUIRE(r.corse().size() == 1); CHECK_FALSE(r.corse()[0].arrivata());
  p = Pilota(g.gara()->via(), g.scheda(), 0.8);
  guida(400);
  REQUIRE(g.gara()->fase == Fase::arrivo);
  vivi(g, 1);
  REQUIRE(r.corse().size() == 2);
  const Referto& q = r.corse()[1];
  CHECK(q.arrivata()); CHECK(q.num("tempo") == doctest::Approx(g.gara()->tempo_finale)); CHECK(q.num("primato") == 1); CHECK(q.testo("pista") == "CLEANER"); CHECK(q.testo("auto") == "JAGU");
  CHECK_FALSE(r.telemetria(q).p.empty()); CHECK(valore(r.contatori(), "corse") == 2); CHECK(valore(r.contatori(), "arrivi/pista:CLEANER") == 1);
  { Tasti k; k.indietro = true; g.passo(k, 1.0 / 60); }
  while (g.dove() != Gioco::Dove::titolo) { Tasti k; k.indietro = true; g.passo(k, 1.0 / 60); }
  CHECK(r.corse().size() == 2);
  // la schermata: tastiera, mouse e gamepad arrivano dappertutto senza cadere
  const auto fai = [&](auto f) { Tasti k; f(k); g.passo(k, 0.05); g.disegna(t); };
  for (int i = 0; i < 6; ++i) fai([](Tasti& k) { k.giu = true; });
  fai([](Tasti& k) { k.conferma = true; });
  REQUIRE(g.dove() == Gioco::Dove::registro);
  auto& s = *g.schermo_registro();
  CHECK_FALSE(s.scelto().empty());
  std::mt19937 caso(7);
  for (int giro = 0; giro < SchermoRegistro::PAGINE; ++giro) {
    CHECK(s.pagina() == giro);
    for (int i = 0; i < 120; ++i) fai([&](Tasti& k) { switch (caso() % 8) { case 0: k.su = true; break; case 1: case 2: k.giu = true; break; case 3: k.sinistra = true; break; case 4: k.destra = true; break; case 5: k.mouse.premuto = true; k.mouse.x = static_cast<int>(caso() % 960); k.mouse.y = 60 + static_cast<int>(caso() % 480); break; case 6: k.mouse.rotella = static_cast<int>(caso() % 5) - 2; break; default: k.battuti.push_back(caso() % 2 ? "V" : "F"); } });
    fai([](Tasti& k) { k.battuti.push_back("Tab"); });
  }
  s.pagina(SchermoRegistro::corse); fai([](Tasti&) {});
  CHECK(r.corse().size() == 2);
  s.pagina(SchermoRegistro::statistiche); fai([](Tasti& k) { k.indietro = true; });
  CHECK(g.dove() == Gioco::Dove::titolo);
}

TEST_CASE("registro: la prima volta contano i primati e le sfide di prima, senza notizie a cascata") {
  Casa c;
  { Primati p(c.casa() + "primati.txt"); p.segna("DEFAULT", "COUN", 150); p.segna("ZETA", "FGTO*", 99); p.segna("ZETA", "COUN~aa", 10); }
  { Sfide s(c.casa() + "sfide.txt"); s.segna("SV", true); s.segna("SV", false); }
  for (int volta = 0; volta < 2; ++volta) {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.casa() + "primati.txt", nullptr, {}, {});
    const auto& k = g.registro().contatori();
    CHECK(valore(k, "arrivi") == 2); CHECK(valore(k, "arrivi/pista:*") == 2); CHECK(valore(k, "arrivi/auto:FGTO") == 1); CHECK(valore(k, "vinte/pilota:SV") == 1); CHECK(valore(k, "perse") == 1);
    vivi(g, 0.2); CHECK(g.annunci().vuoti());
  }
}
