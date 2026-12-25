// La carrozzeria come la usa chi gioca: dal garage, coi tasti; ciò che finisce nella sua cartella; e la veste in corsa, nei replay e nelle mod.
#include "doctest.h"
#include "originali.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "gioco_veste.hpp"

using namespace nucleo;
namespace fs = std::filesystem;
using comandi::Fonte;

namespace {
struct Casa { fs::path p; Casa() { static int n = 0; p = fs::temp_directory_path() / ("stunts_prove_vestire_" + std::to_string(reinterpret_cast<std::uintptr_t>(&n)) + "_" + std::to_string(n++)); fs::create_directories(p); } ~Casa() { std::error_code e; fs::remove_all(p, e); } std::string primati() const { return (p / "primati.txt").string(); } };
grafica::Tela& tela() { static grafica::Tela t; return t; }
struct Mano {
  Gioco& g;
  template <class F> void fai(F f) { Tasti k; f(k); g.passo(k, 1.0 / 60); }
  void batti(const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); g.disegna(tela()); }
  void conferma() { fai([](Tasti& k) { k.conferma = true; }); g.disegna(tela()); }
  void indietro() { fai([](Tasti& k) { k.indietro = true; }); }
  void scrivi(const char* s) { fai([&](Tasti& k) { k.testo = s; }); }
  void aspetta() { for (int i = 0; i < 40000 && g.dove() == Gioco::Dove::carico; ++i) { fai([](Tasti&) {}); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } }
  SchermoVeste& apri() { while (g.dove() != Gioco::Dove::garage) conferma(); batti("V"); REQUIRE(g.dove() == Gioco::Dove::veste); return *g.schermo_veste(); }
};
size_t file_in(const fs::path& p) { std::error_code e; size_t n = 0; for (const auto& f : fs::directory_iterator(p, e)) n += f.is_regular_file(); return n; }
}  // namespace

TEST_CASE("carrozzeria: si veste, si annulla, si salva, si copia e si ritrova la volta dopo") {
  Casa c;
  std::string appunti, id;
  Veste mia;
  {
    Servizi s; s.copia = [&](const std::string& x) { appunti = x; }; s.incolla = [&] { return appunti; };
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati(), nullptr, s);
    Mano m{g};
    SchermoVeste& v = m.apri();
    id = v.in_mostra().id;
    CHECK(v.ora().di_serie());
    REQUIRE(v.scegli("tinta")); v.metti("tinta", "#336699");
    REQUIRE(v.scegli("livrea")); v.metti("livrea", "strisce");
    CHECK(v.ora().v.size() == 2);
    m.batti("Z"); CHECK(v.ora().v.size() == 1); CHECK(v.ora().di("tinta") == "#336699");
    v.metti("livrea", "tigre");
    m.batti("S"); REQUIRE(v.scrive()); m.scrivi("Notte: a/b"); m.conferma();      // un nome che un file non può avere
    CHECK(file_in(c.p / "vesti" / id) >= 1);
    mia = v.ora();
    m.fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("C"); });
    CHECK(appunti.find("tigre") != std::string::npos);
    m.batti("Delete"); CHECK(v.ora().di_serie());
    m.fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("V"); });
    CHECK(v.ora() == mia);
    appunti = "non è una veste"; m.fai([](Tasti& k) { k.ctrl = true; k.battuti.push_back("V"); }); CHECK(v.ora() == mia); CHECK_FALSE(v.avviso().empty());
    for (int i = 0; i < 6; ++i) { m.batti("C"); CHECK_FALSE(v.ora().di_serie()); }      // a sorpresa
    for (int i = 0; i < 6; ++i) m.batti("Z");
    CHECK(v.ora() == mia);
    auto& r = g.registro().contatori();
    CHECK(r.at("a_sorpresa") == 6); CHECK(r.at("vestite/auto:" + id) == 1); CHECK(r.count("livree/livrea:tigre") == 1); CHECK(r.count("tinte_proprie") == 1);
    m.indietro(); CHECK(g.dove() == Gioco::Dove::garage);
  }
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g};
  SchermoVeste& v = m.apri();
  CHECK(v.in_mostra().id == id); CHECK(v.ora() == mia);
  for (int i = 0; i < 60; ++i) { m.fai([&](Tasti& k) { k.pad[static_cast<size_t>(i % comandi::FONTI)] = true; k.giu = i % 3 == 0; k.destra = i % 3 == 1; k.conferma = i % 7 == 0; }); if (g.dove() != Gioco::Dove::veste) break; g.disegna(tela()); }      // tasti a caso: non cade
}

TEST_CASE("carrozzeria: in corsa la veste c'è, gli avversari hanno la loro, e la fisica è la stessa" VUOLE_IL_1990) {
  Casa c;
  const auto corsa = [&](const Veste& a, bool in_due) {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
    Mano m{g};
    const Scheda s = leggi_scheda(std::string(STUNTS_DATI) + "/auto/VETT.toml");
    g.vesti().indossa(s, a);
    g.parti("DEFAULT", "VETT", false, in_due ? "BR" : "", in_due ? "LANC" : ""); m.aspetta(); REQUIRE(g.gara());
    CHECK(g.gara()->auto_.scheda().veste == a);
    if (in_due) CHECK(g.duello()->lui.auto_.scheda().veste.di("numero") == "1");
    for (int i = 0; i < 60 * 14; ++i) m.fai([](Tasti& k) { k.guida.gas = 1; });
    g.disegna(tela());
    return g.gara()->impronta();
  };
  const Veste a = veste_da_parole("tinta=#ff8800 livrea=fiamme numero=44 cerchi=che_non_c_e");      // un cerchio che qui non c'è: si corre con quello di serie
  CHECK(corsa({}, false) == corsa(a, false));
  corsa(a, true);                                  // in due il seme dell'avversario cambia ogni volta: si guarda solo che le vesti ci siano
}

TEST_CASE("carrozzeria: il replay si ricorda com'era vestita, anche se poi si cambia" VUOLE_IL_1990) {
  Casa c;
  const Veste mia = veste_da_parole("tinta=#ff8800 livrea=fiamme numero=44"), poi = veste_da_parole("livrea=tigre");
  const Scheda s = leggi_scheda(std::string(STUNTS_DATI) + "/auto/COUN.toml");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g};
  g.vesti().indossa(s, mia);
  g.parti("EXERCISE", "COUN", false); m.aspetta();
  Pilota p(g.gara()->via(), g.scheda(), 0.78);
  for (int i = 0; i < 60 * 400 && g.gara()->fase != Fase::arrivo; ++i) m.fai([&](Tasti& k) { k.guida = p.guida(g.gara()->auto_, g.gara()->indice); if (g.gara()->fase == Fase::incidente || p.si_arrende()) { k.rimetti = true; p = Pilota(g.gara()->via(), g.scheda(), 0.78); } });
  REQUIRE(g.gara()->fase == Fase::arrivo);
  for (int i = 0; i < 60 * 9; ++i) m.fai([](Tasti&) {});
  m.fai([](Tasti& k) { k.pad[static_cast<size_t>(Fonte::nord)] = true; }); REQUIRE(g.dove() == Gioco::Dove::replay);
  m.batti("S"); g.nastri().aspetta();
  std::string file;
  for (const auto& f : fs::directory_iterator(c.p / "replay")) if (f.path().extension() == ".replay") file = f.path().string();
  REQUIRE_FALSE(file.empty());
  const auto rileggi = [](const std::string& f) { std::ifstream i(f, std::ios::binary); return Replay::leggi(std::string(std::istreambuf_iterator<char>(i), {})); };
  Replay r = rileggi(file);
  CHECK(leggi_veste(r.veste, "qui").a == mia);
  CHECK(Replay::leggi(r.file()).veste == r.veste);
  CHECK(g.registro().contatori().at("corse_vestite") == 1);
  g.vesti().indossa(s, poi);
  r.veste = "robaccia"; CHECK_NOTHROW(Replay::leggi(r.file()));      // una veste che non si legge non toglie il replay
}

TEST_CASE("carrozzeria: il corredo di una mod si controlla davvero") {
  Casa c;
  fs::create_directories(c.p / "m/vesti");
  std::ofstream(c.p / "m/mod.toml") << "[mod]\nid = \"abiti\"\nnome = \"Abiti\"\nautore = \"prova\"\nversione = \"1.0\"\nlicenza = \"CC0\"\ndescrizione = \"serve alle prove\"\nformato = 1\n";
  const auto prova = [&](const std::string& testo) {
    std::ofstream(c.p / "m/vesti/COUN.txt") << testo;
    Mod m; m.cartella = (c.p / "m").string(); m.carta.id = "abiti";
    Catalogo::controlla(m, Strati{std::string(STUNTS_DATI)});
    return m;
  };
  const std::string buono = [] { std::ifstream f(std::string(STUNTS_DATI) + "/vesti/COUN.txt"); return std::string(std::istreambuf_iterator<char>(f), {}); }();
  const Mod si = prova(buono);
  CHECK(si.errori.empty()); CHECK(si.quante("veste") == 1);
  const Mod no = prova(buono + "\nlivrea brutta | brutta\nlato COLORE_CHE_NON_C_E 0 0 1 0 1 1\n");
  REQUIRE_FALSE(no.errori.empty()); CHECK(no.errori[0].find("COUN.txt") != std::string::npos);
}
